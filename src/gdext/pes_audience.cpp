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
#include <set>

#include "gdext/pes_mesh.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/inflate.hpp"
#include "pes/old_stadium.hpp"
#include "pes/audience.hpp"
#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/gani.hpp"
#include "pes/skl.hpp"
#include "pes/uniform.hpp"

namespace godot {
namespace {

constexpr const char* kShader = "res://shaders/pes_audience.gdshader";
constexpr const char* kModelPack = "Asset/model/bg/common/audi/#Win/audi_model.fpk";
constexpr const char* kLowPack = "Asset/model/bg/common/audi/#Win/audiLow_model.fpk";
constexpr const char* kLowModel = "au_Low.fmdl";
constexpr const char* kTextureDir = "Asset/model/bg/common/audi/sourceimages/#windx11/au_";
constexpr const char* kKitTextureDir = "Asset/model/character/uniform/texture/#windx11/";
constexpr const char* kUniColor = "common/character0/model/character/uniform/team/UniColor.bin";
constexpr const char* kMotions = "common/mob/audience_BB/motion/";
constexpr int kLayout = 0;  // the support column PES's exhibition match had in the capture; 1 is the one with an away section
constexpr const char* kSkeleton = "common/mob/audience_BB/skeleton/mob_high_skeletons.hkx";
constexpr int kBones = 16, kTexelsPerBone = 3;
constexpr int kColumnRows = 8192;  // the pose texture's height; further frames go into further columns
constexpr double kMotionFps = 60.0;  // APPROX: the rate PES's crowd motions play at is not read
// PES's crowd models: 25 of a seated group and 14 of a standing one, per side; everybody of one model is in
// one pose. Orders 0-11 of a set are seated graphs, 12-15 standing ones.
constexpr int kSeatedModels = 25, kStandingModels = 14, kSideSlots = kSeatedModels + kStandingModels;
constexpr int kSeatedOrders = 12, kStandingOrders = 4;

constexpr int kBodies = 14;  // audi_model.fpk's: six for summer, six for winter, two for rain
constexpr const char* kAnimeSets = "common/mob/audience_BB/animeSet/audi_animeset.bin";
constexpr const char* kTransitions = "common/mob/audience_BB/transitionTable/audi_transition.bin";
constexpr const char* kControl = "common/mob/control/mob_anime_control.xml";
constexpr const char* kIdle = "idole";
// PES's distance levels (docs/re/pes-re-crowd-lod.md): a man's size on a picture 1280 wide is that of the box (-1..1)^3, s =
// size x 640 x P00 / depth; below kFarSize, level = 1 + 5 t^2 with t from kFarSize down to kNearSize, at most 6.
constexpr int kLevels = 7, kBodyLevels = 3, kLowLevels = kLevels - kBodyLevels;  // the last four draw au_Low's bodies
constexpr double kBoxSize = 3.4641016, kHalfWidth_px = 640.0;
constexpr double kFarSize = 200.0, kNearSize = 30.0, kLevelSteps = 5.0;  // CrowdRenderingSettings in a match
// Each drawn mesh and the levels it serves: the full body, its lighter one (levels 1 and 2 are 854 and 808 triangles; the
// larger stands for both), the four low bodies.
struct Band { int from, to; };
constexpr Band kBands[] = {{0, 0}, {1, 2}, {3, 3}, {4, 4}, {5, 5}, {6, 6}};
constexpr int kBandCount = int(std::size(kBands)), kBodyBands = 2;
// Depth along the view where a level begins, for P00 = 1.
double LevelDepth(int level) {
  if (level <= 0) return 0.0;
  const double t = std::sqrt((level - 1) / kLevelSteps);
  return kBoxSize * kHalfWidth_px / (kFarSize - (kFarSize - kNearSize) * t);
}
// A node is skipped by its distance from the eye, which is at least a man's depth and at most this much more (to the corner
// of a picture up to 60 degrees high). The shader takes each man by his own depth.
constexpr double kDistancePerDepth = 1.6;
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

// One motion's frames appended to `rows`, then the same frames mirrored: a row a frame, each bone's skinning
// matrix as three RGBA texels. Returns the frames, 0 when the motion is not to be read.
int BakeClip(const pes::PesVfs& vfs, const std::string& name, const std::vector<Bone>& bones, int hip,
             const std::array<int, kBones>& mirror, std::vector<float>& rows) {
  std::string err;
  const auto blob = vfs.Read(kMotions + name + ".gani", &err);
  if (!blob) return 0;
  const auto g = pes::ParseGani(*blob, &err);
  size_t units = 0;
  for (const auto& b : bones) units = std::max(units, size_t(b.unit) + 1);
  if (!g || g->units.size() < units || g->frameCount == 0 || g->units[bones[hip].unit].segments.size() < 2) return 0;
  constexpr size_t kRowFloats = kBones * kTexelsPerBone * 4;
  const size_t start = rows.size(), frames = g->frameCount;
  rows.resize(start + 2 * frames * kRowFloats);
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
        float* plain = &rows[start + f * kRowFloats + b * kTexelsPerBone * 4];
        // The mirror image: the other side's bone, reflected in x (au00 is bound symmetrically).
        float* other = &rows[start + (frames + f) * kRowFloats + mirror[b] * kTexelsPerBone * 4];
        for (int r = 0; r < kTexelsPerBone; ++r) {
          const float v[4] = {float(m.rows[r].x), float(m.rows[r].y), float(m.rows[r].z), float(o[r])};
          for (int c = 0; c < 4; ++c) {
            plain[r * 4 + c] = v[c];
            other[r * 4 + c] = (r == 0) != (c == 0) ? -v[c] : v[c];
          }
        }
      }
  }
  return int(frames);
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

// The teams' colours of the clothes palette's row 15: two a side, `kits` as build() takes them.
PackedVector4Array Row15(const pes::PesVfs& vfs, const PackedInt32Array& kits) {
  std::string err;
  const auto table = vfs.Read(kUniColor, &err);
  PackedVector4Array out;
  for (int side = 0; side < 2; ++side) {
    const auto colours = table ? pes::AudienceTeamColours(*table, kits[2 * side]) : std::nullopt;
    if (!colours) UtilityFunctions::push_warning("PES crowd: no team colours for team ", kits[2 * side], " in ", String(kUniColor));
    for (int c = 0; c < 2; ++c) {
      const std::array<uint8_t, 3> rgb = colours ? (*colours)[c] : std::array<uint8_t, 3>{255, 255, 255};
      out.push_back(Vector4(rgb[0] / 255.0f, rgb[1] / 255.0f, rgb[2] / 255.0f, 1.0f));
    }
  }
  return out;
}

// The kit textures of the shirts, `kits` as build() takes them. PES's AudienceTextureCompositor (0x141a9c2f0) puts
// each side's worn kit into the first cell and, in the second, the file named like it with "p2" for "p1".
void SetKits(const pes::PesVfs& vfs, const Ref<PesLibrary>& library, const Ref<ShaderMaterial>& material,
             const PackedInt32Array& kits) {
  std::string err;
  const auto table = vfs.Read(pes::kUniformParameterPath, &err);
  const auto uniforms = table ? pes::ParseUniformTable(*table, &err) : std::nullopt;
  if (!uniforms) {
    UtilityFunctions::push_warning("PES crowd's shirts unreadable: ", String(err.c_str()));
    return;
  }
  const char* sides[2] = {"kit_home", "kit_away"};
  for (int side = 0; side < 2; ++side) {
    const auto kit = pes::ResolveKitConfig(vfs, *uniforms, kits[2 * side], kits[2 * side + 1], false, &err);
    if (!kit) {
      UtilityFunctions::push_warning("PES crowd's shirts unreadable: ", String(err.c_str()));
      continue;
    }
    std::string second = kit->kit.kitFile;
    if (const size_t at = second.find("p1"); at != std::string::npos) second.replace(at, 2, "p2");
    const auto path = [](const std::string& file) { return String(kKitTextureDir) + file.c_str() + ".ftex"; };
    const bool hasSecond = vfs.Exists(path(second).utf8().get_data());
    material->set_shader_parameter(sides[side], library->load_texture(path(kit->kit.kitFile)));
    material->set_shader_parameter(String(sides[side]) + "_second",
                                   library->load_texture(path(hasSecond ? second : kit->kit.kitFile)));
  }
}

}  // namespace

void PesAudienceBuilder::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build", "library", "stadium_id", "season", "weather", "kits"),
                       &PesAudienceBuilder::build);
  ClassDB::bind_method(D_METHOD("view", "p00"), &PesAudienceBuilder::view);
  ClassDB::bind_method(D_METHOD("update", "seconds"), &PesAudienceBuilder::update);
  ClassDB::bind_method(D_METHOD("cue", "name"), &PesAudienceBuilder::cue);
}

Node3D* PesAudienceBuilder::build(const Ref<PesLibrary>& library, int stadium_id, int season, int weather,
                                  const PackedInt32Array& kits) {
  if (library.is_null() || kits.size() < 4) return nullptr;
  const auto& vfs = library->vfs();
  std::string err;
  char path[128];
  std::snprintf(path, sizeof path, "Asset/model/bg/st%03d/audi/#Win/audiarea_st%03d.fpk", stadium_id, stadium_id);

  const int old = vfs.OldStadium();
  const auto areaPack = vfs.Read(old ? pes::OldAudienceArea(old) : path, &err);
  const auto modelPack = vfs.Read(kModelPack, &err);
  if (!areaPack || !modelPack) return nullptr;
  const auto areaFpk = old ? std::optional<pes::FpkArchive>(std::in_place) : pes::FpkArchive::Parse(*areaPack, &err);
  const auto modelFpk = pes::FpkArchive::Parse(*modelPack, &err);
  if (!areaFpk || !modelFpk) return nullptr;
  std::optional<std::vector<pes::AudienceRow>> rows;
  if (const auto area = old ? pes::UnwrapWesys(*areaPack, "audiarea", &err) : std::nullopt) rows = pes::ParseAudienceArea(*area, &err);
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
  if (meshes.size() != kBodies) {
    UtilityFunctions::push_warning("PES crowd's bodies unreadable: ", String(kModelPack), " ", String(err.c_str()));
    return nullptr;
  }
  // au_Low's four bodies, the fuller first: levels 3 to 6.
  std::vector<Ref<ArrayMesh>> low;
  const auto lowPack = vfs.Read(kLowPack, &err);
  const auto lowFpk = lowPack ? pes::FpkArchive::Parse(*lowPack, &err) : std::nullopt;
  if (lowFpk)
    for (const auto& e : lowFpk->entries) {
      if (!e.path.ends_with(kLowModel)) continue;
      if (const auto m = pes::ParseFmdl(std::span(*lowPack).subspan(e.offset, e.size), &err)) {
        std::vector<const pes::FmdlMesh*> by;
        for (const auto& mesh : m->meshes)
          if (!mesh.indices.empty()) by.push_back(&mesh);
        std::sort(by.begin(), by.end(), [](const auto* a, const auto* b) { return a->indices.size() > b->indices.size(); });
        for (const auto* mesh : by) low.push_back(SpectatorMesh(*m, *mesh, *skl));
      }
    }
  if (low.size() != kLowLevels) {
    UtilityFunctions::push_warning("PES crowd's low bodies unreadable: ", String(kLowPack), " ", String(err.c_str()));
    return nullptr;
  }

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
  std::array<int, kBones> mirror{};
  for (int b = 0; b < kBones; ++b) {
    std::string other = (*skl)[b].name;
    if (other.ends_with("_l") || other.ends_with("_r")) other.back() = other.back() == 'l' ? 'r' : 'l';
    mirror[b] = b;
    for (int o = 0; o < kBones; ++o)
      if ((*skl)[o].name == other) mirror[b] = o;
  }
  const auto setPack = vfs.Read(kAnimeSets, &err), graphPack = vfs.Read(kTransitions, &err);
  if (!setPack || !graphPack) return nullptr;
  const auto setFiles = pes::ParseAnimePack(*setPack, &err), graphFiles = pes::ParseAnimePack(*graphPack, &err);
  if (!setFiles || !graphFiles) {
    UtilityFunctions::push_warning("PES crowd anime sets unreadable: ", String(err.c_str()));
    return nullptr;
  }
  std::vector<float> texels;
  std::map<std::string, int> clips;  // by motion name
  lengths_.clear(), first_.clear();
  const auto controlXml = vfs.Read(kControl, &err);
  if (!controlXml) return nullptr;
  control_ = pes::ParseAnimeControl(std::string(controlXml->begin(), controlXml->end()));
  std::set<std::string> names = {kIdle};
  for (const auto& [cue, sides] : control_)
    for (const auto& name : sides)
      if (!name.empty()) names.insert(name);
  sets_.clear();
  for (const std::string& set : names) {
    const auto file = setFiles->find(set + ".xml");
    if (file == setFiles->end()) continue;
    const auto orders = pes::ParseAnimeSet(file->second);
    if (orders.size() < kSeatedOrders + kStandingOrders) continue;
    for (const auto& order : orders) {
      Graph graph;
      graph.blendFrames = order.blendFrames;
      if (const auto x = graphFiles->find(order.transition + ".xml"); x != graphFiles->end())
        graph.nodes = pes::ParseTransition(x->second);
      for (const auto& node : graph.nodes) {
        if (node.clip.empty()) {
          graph.clips.push_back(-1);
          continue;
        }
        auto it = clips.find(node.clip);
        if (it == clips.end()) {
          const int row = int(texels.size() / (kBones * kTexelsPerBone * 4));
          const int frames = BakeClip(vfs, node.clip, *bones, hip, mirror, texels);
          it = clips.emplace(node.clip, frames ? int(lengths_.size()) : -1).first;
          if (frames) lengths_.push_back(frames), first_.push_back(row);
        }
        graph.clips.push_back(it->second);
      }
      sets_[set].push_back(std::move(graph));
    }
  }
  if (lengths_.empty() || !sets_.contains(kIdle)) return nullptr;

  constexpr int kWidth = kBones * kTexelsPerBone;
  const int frames = int(texels.size() / (kWidth * 4)), columns = (frames + kColumnRows - 1) / kColumnRows;
  PackedByteArray bytes;
  bytes.resize(int64_t(columns) * kWidth * kColumnRows * 4 * int64_t(sizeof(float)));
  bytes.fill(0);
  for (int row = 0; row < frames; ++row)
    std::memcpy(bytes.ptrw() + (size_t(row % kColumnRows) * columns + row / kColumnRows) * kWidth * 4 * sizeof(float),
                &texels[size_t(row) * kWidth * 4], kWidth * 4 * sizeof(float));
  const Ref<Image> poses = Image::create_from_data(columns * kWidth, kColumnRows, false, Image::FORMAT_RGBAF, bytes);

  slots_.assign(2 * kSideSlots, Slot());
  now_ = 0;
  for (int i = 0; i < int(slots_.size()); ++i) {
    Slot& slot = slots_[i];
    const int model = i % kSideSlots;
    slot.order = model < kSeatedModels ? model % kSeatedOrders
                                       : kSeatedOrders + (model - kSeatedModels) % kStandingOrders;
    slot.player.seed = uint32_t(i + 1) * 2654435761u | 1u;
    slot.set = slot.wanted = &sets_.at(kIdle);
    const Graph& g = (*slot.set)[slot.order];
    slot.player.Play(g.nodes, g.clips, lengths_, -double(slot.player.seed % 1200), 0);  // not all at their graph's start
  }

  Ref<ShaderMaterial> material;
  material.instantiate();
  material->set_shader(ResourceLoader::get_singleton()->load(kShader));
  material->set_shader_parameter("poses", ImageTexture::create_from_image(poses));
  const auto texture = [&](const Ref<ShaderMaterial>& of, const char* uniform, const String& file) {
    of->set_shader_parameter(uniform, library->load_texture(String(kTextureDir) + file + ".ftex"));
  };
  texture(material, "face_atlas", "h_face_bsm");
  texture(material, "clothes_mask", "h_mask_nomip_rgba32");
  // au_Low's mask is read through PES's point sampler, the full body's through its linear one.
  texture(material, "palette", "h_col_bsm_rgba32");
  texture(material, "surface", "h_srm");
  texture(material, "bumps", "h_nrm");
  SetMaterialPreset(vfs, material.ptr(), preset);
  SetKits(vfs, library, material, kits);
  material->set_shader_parameter("team_colours", Row15(vfs, kits));
  materials_.clear();
  for (int b = 0; b < kBandCount; ++b) {
    Ref<ShaderMaterial> of = CopyMaterial(material);
    of->set_shader_parameter("level_from", kBands[b].from);
    of->set_shader_parameter("level_to", kBands[b].to);
    if (b >= kBodyBands) {
      of->set_shader_parameter("low_body", true);
      // ponytail: au_l_mask_ns and _nw, the national teams' as their names say, are not used: no match here tells.
      texture(of, "low_mask", season == 1 ? "l_mask_w_alp_nomip_rgba32" : "l_mask_s_alp_nomip_rgba32");
      texture(of, "palette", "l_col_bsm_rgba32");
      texture(of, "surface", "l_srm");
      texture(of, "bumps", "l_nrm");
    }
    materials_.push_back(of);
  }
  update(0);
  for (const auto& levels : meshes)
    for (int b = 0; b < kBodyBands; ++b) levels[b]->surface_set_material(0, materials_[b]);
  for (int b = kBodyBands; b < kBandCount; ++b) low[b - kBodyBands]->surface_set_material(0, materials_[b]);

  const auto seats = pes::AudienceSeatsOf(*rows, kLayout, {.winter = season == 1, .rain = weather != 0});
  std::map<std::pair<int, int>, std::vector<const pes::AudienceSeat*>> groups;  // (block of rows, body)
  for (const auto& s : seats) groups[{s.block, s.body}].push_back(&s);

  Node3D* root = memnew(Node3D);
  root->set_name("Audience");
  nodes_.clear();
  p00_ = 0;
  struct Man { Transform3D at; Color custom, colour; };
  std::map<int, Vector2i> stands;  // of a block of rows: its tier, as a stand's kind, and its side
  for (const auto& row : *rows) stands.emplace(row.block, Vector2i(row.tier, row.side));
  std::map<int, Node3D*> parts;  // by block: what is shown and hidden as one
  const auto add = [&](int band, const Ref<ArrayMesh>& mesh, const std::vector<Man>& men, int block) {
    Ref<MultiMesh> mm;
    mm.instantiate();
    mm->set_transform_format(MultiMesh::TRANSFORM_3D);
    mm->set_use_colors(true);
    mm->set_use_custom_data(true);
    mm->set_mesh(mesh);
    mm->set_instance_count(int(men.size()));
    AABB box(men.front().at.origin, Vector3());
    for (int i = 0; i < int(men.size()); ++i) {
      mm->set_instance_transform(i, men[i].at);
      mm->set_instance_custom_data(i, men[i].custom);
      mm->set_instance_color(i, men[i].colour);
      box.expand_to(men[i].at.origin);
    }
    MultiMeshInstance3D* mi = memnew(MultiMeshInstance3D);
    mi->set_multimesh(mm);
    mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    mi->set_extra_cull_margin(1.0);  // arms raised in a goal motion reach past the bind pose's box
    Node3D*& part = parts[block];
    if (!part) {
      part = memnew(Node3D);
      part->set_meta("pes_stand", stands[block]);
      root->add_child(part);
    }
    part->add_child(mi);
    nodes_.push_back({mi->get_instance_id(), band, box.size.length() * 0.5f});
  };
  // The full bodies by square of a block of rows and by body, the low one by square: there is one for all. A square is what the card can leave out as one,
  // for being outside the picture or at another distance; a block can be a whole side of the stadium.
  // The full bodies' are larger: few of them are near enough, and there are a dozen bodies to a square.
  constexpr float kSquare_m = 12.0f, kBodySquare_m = 24.0f;
  using Square = std::array<int, 3>;  // block of rows, and where in it
  const auto square_of = [](int block, const Vector3& at, float side_m) {
    return Square{block, int(std::floor(at.x / side_m)), int(std::floor(at.z / side_m))};
  };
  std::map<Square, std::vector<Man>> squares;
  uint32_t phase = 0;
  for (const auto& [key, group] : groups) {
    std::map<Square, std::vector<Man>> men;
    for (const pes::AudienceSeat* at : group) {
      const pes::AudienceSeat& s = *at;
      const uint32_t pick = (++phase * 2654435761u) >> 16;  // which of the group's models he is
      const int slot = (s.away ? kSideSlots : 0) +
                       (s.standing ? kSeatedModels + int(pick % kStandingModels) : int(pick % kSeatedModels));
      const Vector3 place(s.pos.x, s.pos.y, s.pos.z);
      men[square_of(key.first, place, kBodySquare_m)].push_back({Transform3D(Basis(Vector3(0, 1, 0), s.yaw), place),
                     Color(s.man.face, s.man.clothes, s.man.colour, float(slot)),
                     Color(s.man.teamColour, s.man.shirt, s.away, float(s.body))});
    }
    for (const auto& [square, here] : men) {
      for (int b = 0; b < kBodyBands; ++b) add(b, meshes[key.second][b], here, key.first);
      for (const Man& man : here) squares[square_of(key.first, man.at.origin, kSquare_m)].push_back(man);
    }
  }
  for (const auto& [square, men] : squares)
    for (int b = kBodyBands; b < kBandCount; ++b) add(b, low[b - kBodyBands], men, square[0]);
  root->set_meta("people", int64_t(seats.size()));
  return root;
}

void PesAudienceBuilder::view(double p00) {
  if (p00 <= 0 || std::abs(p00 - p00_) < 0.02 * p00_) return;  // within the margin below
  p00_ = p00;
  for (const Node& node : nodes_) {
    auto* mi = Object::cast_to<MultiMeshInstance3D>(ObjectDB::get_instance(node.id));
    if (!mi) continue;
    const Band band = kBands[node.band];
    const double begin = LevelDepth(band.from) * p00 * 0.98 - node.radius_m;
    const double end = band.to == kLevels - 1 ? 0.0 : LevelDepth(band.to + 1) * p00 * 1.02 * kDistancePerDepth + node.radius_m;
    mi->set_visibility_range_begin(float(std::max(0.0, begin)));
    mi->set_visibility_range_end(float(end));  // 0: no end
  }
}

void PesAudienceBuilder::update(double seconds) {
  if (materials_.empty()) return;
  now_ = seconds * kMotionFps;
  PackedVector3Array poses;
  for (int i = 0; i < int(slots_.size()); ++i) {
    Slot& slot = slots_[i];
    pes::AnimePlayer& p = slot.player;
    const auto take = [&](const std::vector<Graph>* set, double at) {
      const Graph& g = (*set)[slot.order];
      p.Play(g.nodes, g.clips, lengths_, at, g.blendFrames);
      slot.set = slot.wanted = set;
    };
    if (slot.wanted != slot.set && now_ >= slot.due) take(slot.wanted, now_);
    // A graph that has run out goes back to the idle set.
    if (!p.Advance((*slot.set)[slot.order].clips, lengths_, now_)) take(&sets_.at(kIdle), now_);
    if (p.clip < 0) {
      poses.push_back(Vector3());
      continue;
    }
    // Odd models play the mirror image, about half of them as in PES's buffer.
    const bool mirrored = (i % kSideSlots) & 1;
    const auto row = [&](int clip, double start) {
      const double n = lengths_[clip];
      return double(first_[clip]) + (mirrored ? n : 0.0) + std::floor(std::fmod(std::fmod(now_ - start, n) + n, n));
    };
    const double w = p.from >= 0 && p.blend > 0 ? std::clamp((now_ - p.start) / p.blend, 0.0, 1.0) : 1.0;
    const double current = row(p.clip, p.start);
    poses.push_back(Vector3(w < 1.0 ? row(p.from, p.fromStart) : current, current, w));
  }
  for (const Ref<ShaderMaterial>& material : materials_) material->set_shader_parameter("slot_pose", poses);
}

void PesAudienceBuilder::cue(const String& name) {
  constexpr double kSpreadFrames = kMotionFps;  // not all of a stand starts on the same frame
  const auto it = control_.find(name.utf8().get_data());
  if (it == control_.end()) return;
  for (int i = 0; i < int(slots_.size()); ++i) {
    const auto set = sets_.find(it->second[i / kSideSlots]);
    if (set == sets_.end() || slots_[i].wanted == &set->second) continue;
    slots_[i].wanted = &set->second;
    slots_[i].due = now_ + double(slots_[i].player.seed % uint32_t(kSpreadFrames));
  }
}

}  // namespace godot
