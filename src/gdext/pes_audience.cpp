#include "gdext/pes_audience.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/multi_mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>

#include "gdext/pes_mesh.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/audience.hpp"
#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/gani.hpp"
#include "pes/skl.hpp"

namespace godot {
namespace {

constexpr const char* kShader = "res://shaders/pes_audience.gdshader";
constexpr const char* kModelPack = "Asset/model/bg/common/audi/#Win/audi_model.fpk";
constexpr const char* kTextures = "Asset/model/bg/common/audi/sourceimages/#windx11/au_h_";
constexpr const char* kMotions = "common/mob/audience_BB/motion/audi_G4_";
constexpr int kLayout = 0;  // the support column PES's exhibition match had in the capture; 1 is the one with an away section
constexpr const char* kSkeleton = "common/mob/audience_BB/skeleton/mob_high_skeletons.hkx";
constexpr int kBones = 16, kTexelsPerBone = 3, kClipNumbers = 20;
constexpr float kNear_m = 30.0f;  // the full mesh up to here (PES's own switch distance is in its CrowdRenderingSettings, not read)
constexpr float kPosToMetres = 1.0f / 16384.0f;  // crowd gani vectors, read off PES's posed bones

// One au00.skl bone against PES's Havok skeleton: a crowd motion's units are that skeleton's bones, and
// a unit's rotation turns the bone from the Havok pose, so the model's own bind is turned there first.
struct Bone {
  int unit = -1;     // Havok bone index
  Quaternion fit;    // Havok reference rotation x inverse au00 bind rotation, both in model space
  Vector3 bind;      // au00 bind position
  int parent = -1;   // au00
};

std::optional<std::vector<Bone>> CrowdBones(const std::vector<pes::SklBone>& skl, const std::vector<pes::HavokBone>& havok) {
  std::vector<Quaternion> pose(havok.size());
  for (size_t i = 0; i < havok.size(); ++i) {
    const Quaternion q = Quaternion(havok[i].rotation.x, havok[i].rotation.y, havok[i].rotation.z, havok[i].rotation.w).normalized();
    pose[i] = havok[i].parent < 0 ? q : pose[havok[i].parent] * q;
  }
  std::vector<Bone> out;
  for (const auto& b : skl) {
    Bone bone;
    for (size_t i = 0; i < havok.size(); ++i)
      if (havok[i].name == b.name) bone.unit = int(i);
    if (bone.unit < 0) return std::nullopt;
    Basis bind;
    for (int r = 0; r < 3; ++r) bind.rows[r] = Vector3(b.matrix[4 * r], b.matrix[4 * r + 1], b.matrix[4 * r + 2]);
    bone.fit = pose[bone.unit] * bind.orthonormalized().get_rotation_quaternion().inverse();
    const pes::Vec3 p = b.Position();
    bone.bind = Vector3(p.x, p.y, p.z);
    bone.parent = b.parent;
    out.push_back(bone);
  }
  return out;
}

Quaternion KeyQuat(const pes::GaniSegment& s, float frame) {
  size_t i = 0;
  while (i + 1 < s.frames.size() && float(s.frames[i + 1]) <= frame) ++i;
  const auto q = [&](size_t k) { return Quaternion(s.quats[k].x, s.quats[k].y, s.quats[k].z, s.quats[k].w).normalized(); };
  if (i + 1 >= s.frames.size()) return q(i);
  const float t = (frame - float(s.frames[i])) / float(s.frames[i + 1] - s.frames[i]);
  return q(i).slerp(q(i + 1), std::clamp(t, 0.0f, 1.0f));
}

// The hip's key at `frame`, linear between keys.
Vector3 KeyPos(const pes::GaniSegment& s, float frame) {
  size_t i = 0;
  while (i + 1 < s.frames.size() && float(s.frames[i + 1]) <= frame) ++i;
  const auto v = [&](size_t k) { return Vector3(s.vecs[k].x, s.vecs[k].y, s.vecs[k].z) * kPosToMetres; };
  if (i + 1 >= s.frames.size()) return v(i);
  const float t = (frame - float(s.frames[i])) / float(s.frames[i + 1] - s.frames[i]);
  return v(i).lerp(v(i + 1), std::clamp(t, 0.0f, 1.0f));
}

// Every looping motion `audi_G4_<kind>NN_loop` appended to `rows`: one row per frame, each bone's
// skinning matrix as three RGBA texels. Returns (first row, frames) per clip.
std::vector<Vector2i> BakeClips(const pes::PesVfs& vfs, const char* kind, const std::vector<Bone>& bones,
                                int hip, std::vector<float>& rows) {
  std::vector<Vector2i> clips;
  for (int n = 1; n <= kClipNumbers; ++n) {
    char path[128];
    std::snprintf(path, sizeof path, "%s%s%02d_loop.gani", kMotions, kind, n);
    std::string err;
    const auto blob = vfs.Read(path, &err);
    if (!blob) continue;
    const auto g = pes::ParseGani(*blob, &err);
    size_t units = 0;
    for (const auto& b : bones) units = std::max(units, size_t(b.unit) + 1);
    if (!g || g->units.size() < units || g->frameCount == 0 || g->units[bones[hip].unit].segments.size() < 2) continue;
    clips.emplace_back(int(rows.size() / (kBones * kTexelsPerBone * 4)), int(g->frameCount));
    for (uint32_t f = 0; f < g->frameCount; ++f) {
      Quaternion rot[kBones];
      Vector3 pos[kBones];
      for (int b = 0; b < kBones; ++b)
        rot[b] = KeyQuat(g->units[bones[b].unit].segments[0], float(f)) * bones[b].fit;
      // The hip's unit also carries its place; every other joint hangs on its parent, and au00's second
      // root (the belly) on the hip.
      pos[hip] = KeyPos(g->units[bones[hip].unit].segments[1], float(f));
      for (int b = 0; b < kBones; ++b) {
        if (b == hip) continue;
        const int p = bones[b].parent < 0 ? hip : bones[b].parent;
        pos[b] = pos[p] + rot[p].xform(bones[b].bind - bones[p].bind);
      }
      for (int b = 0; b < kBones; ++b) {
        const Basis m(rot[b]);
        const Vector3 o = pos[b] - m.xform(bones[b].bind);
        for (int r = 0; r < kTexelsPerBone; ++r) {
          rows.push_back(float(m.rows[r].x));
          rows.push_back(float(m.rows[r].y));
          rows.push_back(float(m.rows[r].z));
          rows.push_back(float(o[r]));
        }
      }
    }
  }
  return clips;
}

// One of a spectator model's meshes; CUSTOM0/1 carry au00.skl bone indices and weights. PES's fmdls
// hold the body more than once: a full one and lighter ones, which are its distance levels.
Ref<ArrayMesh> SpectatorMesh(const pes::Fmdl& m, const pes::FmdlMesh& mesh, const std::vector<pes::SklBone>& skl) {
  std::vector<int> bone(m.bones.size(), 0);
  for (size_t i = 0; i < m.bones.size(); ++i)
    for (int b = 0; b < int(skl.size()); ++b)
      if (skl[b].name == m.bones[i].name) bone[i] = b;
  PackedFloat32Array joints, weights;
  for (size_t v = 0; v < mesh.pos.size(); ++v) {
    const pes::Vec4 w = v < mesh.weights.size() ? mesh.weights[v] : pes::Vec4{1, 0, 0, 0};
    for (const float x : {w.x, w.y, w.z, w.w}) weights.push_back(x);
    for (int k = 0; k < 4; ++k) {
      const int local = v < mesh.joints.size() ? mesh.joints[v][k] : 0;
      const int fmdlBone = local < int(mesh.boneGroup.size()) ? mesh.boneGroup[local] : 0;
      joints.push_back(float(fmdlBone < int(bone.size()) ? bone[fmdlBone] : 0));
    }
  }
  // The sheet mapped below the atlas (v > 1) is a card PES's crowd holds up in a choreography only.
  const auto held = [&](uint32_t v) { return mesh.uv0[v].y > 1.0f; };
  Array arrays = FmdlSurfaceArrays(mesh);
  PackedInt32Array idx;
  for (size_t t = 0; t + 2 < mesh.indices.size(); t += 3)
    if (!held(mesh.indices[t]) && !held(mesh.indices[t + 1]) && !held(mesh.indices[t + 2]))
      for (int k = 0; k < 3; ++k) idx.push_back(int(mesh.indices[t + k]));
  arrays[Mesh::ARRAY_INDEX] = idx;
  arrays[Mesh::ARRAY_TEX_UV2] = Variant();
  arrays[Mesh::ARRAY_CUSTOM0] = joints;
  arrays[Mesh::ARRAY_CUSTOM1] = weights;
  const uint64_t format = (uint64_t(Mesh::ARRAY_CUSTOM_RGBA_FLOAT) << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT) |
                          (uint64_t(Mesh::ARRAY_CUSTOM_RGBA_FLOAT) << Mesh::ARRAY_FORMAT_CUSTOM1_SHIFT);
  Ref<ArrayMesh> am;
  am.instantiate();
  am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays, TypedArray<Array>(), Dictionary(), format);
  return am;
}

}  // namespace

void PesAudienceBuilder::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build", "library", "stadium_id", "team_colours"), &PesAudienceBuilder::build);
}

Node3D* PesAudienceBuilder::build(const Ref<PesLibrary>& library, int stadium_id, const PackedColorArray& team_colours) const {
  if (library.is_null() || team_colours.size() < 4) return nullptr;
  const auto& vfs = library->vfs();
  std::string err;
  char path[128];
  std::snprintf(path, sizeof path, "Asset/model/bg/st%03d/audi/#Win/audiarea_st%03d.fpk", stadium_id, stadium_id);

  const auto areaPack = vfs.Read(path, &err);
  const auto modelPack = vfs.Read(kModelPack, &err);
  if (!areaPack || !modelPack) return nullptr;
  const auto areaFpk = pes::FpkArchive::Parse(*areaPack, &err);
  const auto modelFpk = pes::FpkArchive::Parse(*modelPack, &err);
  if (!areaFpk || !modelFpk) return nullptr;
  std::optional<std::vector<pes::AudienceRow>> rows;
  for (const auto& e : areaFpk->entries)
    if (e.path.ends_with("audiarea.bin"))
      rows = pes::ParseAudienceArea(std::span(*areaPack).subspan(e.offset, e.size), &err);
  if (!rows) {
    UtilityFunctions::push_warning("PES crowd unreadable: ", String(path), " ", String(err.c_str()));
    return nullptr;
  }

  std::optional<std::vector<pes::SklBone>> skl;
  for (const auto& e : modelFpk->entries)
    if (e.path.ends_with(".skl")) skl = pes::ParseSkl(std::span(*modelPack).subspan(e.offset, e.size), &err);
  if (!skl || skl->size() != kBones) return nullptr;
  std::vector<std::array<Ref<ArrayMesh>, 2>> meshes;  // per model: near, far
  int preset = 0;  // the crowd material's row of PES's preset table
  for (const auto& e : modelFpk->entries) {
    if (!e.path.ends_with(".fmdl")) continue;
    if (const auto m = pes::ParseFmdl(std::span(*modelPack).subspan(e.offset, e.size), &err))
    {
      for (const auto& fm : m->materials)
        for (const auto& [name, v] : fm.params)
          if (name == "MatParamIndex_0") preset = int(v.x);
      std::vector<const pes::FmdlMesh*> by;
      for (const auto& mesh : m->meshes)
        if (!mesh.indices.empty()) by.push_back(&mesh);
      std::sort(by.begin(), by.end(), [](const auto* a, const auto* b) { return a->pos.size() > b->pos.size(); });
      if (!by.empty()) meshes.push_back({SpectatorMesh(*m, *by[0], *skl), SpectatorMesh(*m, *by[std::min<size_t>(1, by.size() - 1)], *skl)});
    }
  }
  if (meshes.empty()) return nullptr;

  const auto hkx = vfs.Read(kSkeleton, &err);
  std::optional<std::vector<pes::HavokBone>> havok;
  if (hkx) havok = pes::ParseHavokSkeleton(*hkx, &err);
  std::optional<std::vector<Bone>> bones;
  if (havok) bones = CrowdBones(*skl, *havok);
  int hip = -1;
  for (int b = 0; b < kBones; ++b)
    if ((*skl)[b].name == "sk_root_hip") hip = b;
  if (!bones || hip < 0) {
    UtilityFunctions::push_warning("PES crowd skeleton unreadable: ", String(kSkeleton), " ", String(err.c_str()));
    return nullptr;
  }
  std::vector<float> texels;
  const auto idle = BakeClips(vfs, "sit_idle", *bones, hip, texels);
  const auto goal = BakeClips(vfs, "stand_goal", *bones, hip, texels);
  if (idle.empty() || goal.empty()) return nullptr;
  PackedByteArray bytes;
  bytes.resize(int64_t(texels.size() * sizeof(float)));
  std::memcpy(bytes.ptrw(), texels.data(), texels.size() * sizeof(float));
  const Ref<Image> poses = Image::create_from_data(kBones * kTexelsPerBone, int(texels.size() / (kBones * kTexelsPerBone * 4)),
                                                   false, Image::FORMAT_RGBAF, bytes);

  Ref<ShaderMaterial> material;
  material.instantiate();
  material->set_shader(ResourceLoader::get_singleton()->load(kShader));
  material->set_shader_parameter("poses", ImageTexture::create_from_image(poses));
  const auto texture = [&](const char* uniform, const char* file) {
    material->set_shader_parameter(uniform, library->load_texture(String(kTextures) + file + ".ftex"));
  };
  texture("face_atlas", "face_bsm");
  texture("clothes_mask", "mask_nomip_rgba32");
  texture("palette", "col_bsm_rgba32");
  texture("surface", "srm");
  texture("bumps", "nrm");
  SetMaterialPreset(vfs, material.ptr(), preset);
  material->set_shader_parameter("team_colours", team_colours);
  PackedVector2Array idleClips, goalClips;
  for (const auto& c : idle) idleClips.push_back(Vector2(c.x, c.y));
  for (const auto& c : goal) goalClips.push_back(Vector2(c.x, c.y));
  material->set_shader_parameter("idle_clips", idleClips);
  material->set_shader_parameter("idle_count", idleClips.size());
  material->set_shader_parameter("goal_clips", goalClips);
  material->set_shader_parameter("goal_count", goalClips.size());
  for (const auto& levels : meshes)
    for (const auto& mesh : levels) mesh->surface_set_material(0, material);

  const auto seats = pes::AudienceSeatsOf(*rows, kLayout, int(meshes.size()));
  std::map<std::pair<int, int>, std::vector<const pes::AudienceSeat*>> groups;  // (block of rows, model)
  for (const auto& s : seats) groups[{s.block, s.model}].push_back(&s);

  Node3D* root = memnew(Node3D);
  root->set_name("Audience");
  uint32_t phase = 0;
  for (const auto& [key, group] : groups) {
    const uint32_t before = phase;
    for (int level = 0; level < 2; ++level) {
      phase = before;
      Ref<MultiMesh> mm;
      mm.instantiate();
      mm->set_transform_format(MultiMesh::TRANSFORM_3D);
      mm->set_use_colors(true);
      mm->set_use_custom_data(true);
      mm->set_mesh(meshes[key.second][level]);
      mm->set_instance_count(int(group.size()));
      for (int i = 0; i < int(group.size()); ++i) {
        const pes::AudienceSeat& s = *group[i];
        mm->set_instance_transform(i, Transform3D(Basis(Vector3(0, 1, 0), s.yaw), Vector3(s.pos.x, s.pos.y, s.pos.z)));
        mm->set_instance_custom_data(i, Color(s.face, s.clothes, s.colour, float((++phase * 2654435761u) >> 16)));
        mm->set_instance_color(i, Color(s.teamColour, s.shirt, s.away, 1));
      }
      MultiMeshInstance3D* mi = memnew(MultiMeshInstance3D);
      mi->set_multimesh(mm);
      mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
      mi->set_extra_cull_margin(1.0);  // arms raised in a goal motion reach past the bind pose's box
      if (level == 0)
        mi->set_visibility_range_end(kNear_m);
      else
        mi->set_visibility_range_begin(kNear_m);
      root->add_child(mi);
    }
  }
  root->set_meta("material", material);
  root->set_meta("people", int64_t(seats.size()));
  return root;
}

}  // namespace godot
