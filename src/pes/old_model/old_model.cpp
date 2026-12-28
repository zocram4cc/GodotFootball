// A .model and its .mtl as the engine's Fmdl (docs/re/pes-old-model.md). The re-bind to another rest pose is what
// 4cc-studio's model_convert/src/skeletons/retarget.rs does (MIT or Apache-2.0); no code was copied.
#include "pes/old_model/old_model.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>

#include "pes/inflate.hpp"
#include "pes/old_model/model_file.hpp"
#include "pes/old_model/mtl.hpp"
#include "rig/rig.hpp"
#include "rig/rig_names.hpp"

namespace pes {
namespace {

using oldmodel::Matrix34;

// A rest pose counts as another one beyond this, in metres and per rotation element: the games' own files differ by
// under 1 mm where their poses agree.
constexpr float SAME_POSE = 3e-3f;
constexpr float AT_ORIGIN = 1e-3f;
constexpr std::string_view STATIC_BONE = "static";  // the engine's bone that nothing poses
constexpr std::string_view FACE_BONE_PREFIX = "skf_";
constexpr std::string_view HEAD_BONE = "sk_head";

// PES15's bones that PES21 has no name for, onto the bone that takes their weight (4cc-studio's skeletons/fold.rs).
constexpr std::pair<std::string_view, std::string_view> RENAMED[] = {
    {"dsk_belly", "sk_belly"},
    {"dsk_chest", "sk_chest"},
    {"tip_belly", "sk_belly"},
    {"tip_chest", "sk_chest"},
    {"dsk_upperarm_b_l", "dsk_upperarm_l"}, {"dsk_upperarm_b_r", "dsk_upperarm_r"},
    {"dsk_upperarm_m_l", "dsk_upperarm_l"}, {"dsk_upperarm_m_r", "dsk_upperarm_r"},
    {"dsk_upperarm_t_l", "dsk_upperarm_l"}, {"dsk_upperarm_t_r", "dsk_upperarm_r"},
};

// The joint the engine skins a bone with (pesrig::ResolveBone), by PES's name: the bone itself for a joint of the
// rig, the joint it hangs on for a helper or a face bone; empty for a name the rig has no place for.
std::string SkinningJoint(const std::string& bone) {
  static const pesrig::Rig names = [] {
    pesrig::Rig rig;
    for (const pesrig::NodeName& node : pesrig::RigNodeNames()) rig.bones.push_back({.gfName = node.gfName, .pesBone = node.pesBone});
    return rig;
  }();
  const auto id = pesrig::ResolveBone(names, bone, nullptr);
  return id ? names.bones[size_t(*id)].pesBone : std::string();
}

float Dot(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 Cross(const Vec3& a, const Vec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 Sub(const Vec3& a, const Vec3& b) { return a + b * -1.0f; }
Vec3 Unit(const Vec3& v) {
  const float length = std::sqrt(Dot(v, v));
  return length > 0 ? v * (1.0f / length) : v;
}

// m applied to a point (w = 1) or a direction (w = 0).
Vec3 Apply(const Matrix34& m, const Vec3& v, float w) {
  return {m[0] * v.x + m[1] * v.y + m[2] * v.z + m[3] * w, m[4] * v.x + m[5] * v.y + m[6] * v.z + m[7] * w,
          m[8] * v.x + m[9] * v.y + m[10] * v.z + m[11] * w};
}

Matrix34 Multiply(const Matrix34& a, const Matrix34& b) {
  Matrix34 out{};
  for (int r = 0; r < 3; ++r)
    for (int c = 0; c < 4; ++c) {
      float v = c == 3 ? a[4 * r + 3] : 0.0f;
      for (int k = 0; k < 3; ++k) v += a[4 * r + k] * b[4 * k + c];
      out[4 * r + c] = v;
    }
  return out;
}

// The bone's rest matrix from the file's inverse bind; none when it cannot be inverted.
std::optional<Matrix34> Invert(const Matrix34& m) {
  const Vec3 x{m[0], m[1], m[2]}, y{m[4], m[5], m[6]}, z{m[8], m[9], m[10]};
  const Vec3 cx = Cross(y, z), cy = Cross(z, x), cz = Cross(x, y);
  const float det = Dot(x, cx);
  if (!std::isfinite(det) || std::fabs(det) < 1e-9f) return std::nullopt;
  const float s = 1.0f / det;
  Matrix34 out{cx.x * s, cy.x * s, cz.x * s, 0, cx.y * s, cy.y * s, cz.y * s, 0, cx.z * s, cy.z * s, cz.z * s, 0};
  const Vec3 t = Apply(out, {m[3], m[7], m[11]}, 0);
  out[3] = -t.x, out[7] = -t.y, out[11] = -t.z;
  return out;
}

bool SamePose(const Matrix34& a, const Matrix34& b) {
  for (size_t i = 0; i < a.size(); ++i)
    if (std::fabs(a[i] - b[i]) > SAME_POSE) return false;
  return true;
}

struct Skeleton {
  std::vector<FmdlBone> bones;
  // Per bone of the model: what carries its vertices from the model's rest pose into PES21's, where the two differ.
  std::vector<std::optional<Matrix34>> moves;
};

// Every joint of the rig that the model and pes21Pose both have tells, by its two matrices, whether the model was made
// in another pose. A helper, a face bone or a bone PES21 has not goes with the joint the engine skins it with, keeping
// its own place on it.
std::optional<Skeleton> Repose(const std::vector<oldmodel::Bone>& bones, std::span<const SklBone> pose, std::string* error) {
  const auto inModel = [&](std::string_view name) {
    const auto it = std::find_if(bones.begin(), bones.end(), [&](const oldmodel::Bone& b) { return b.name == name; });
    return it == bones.end() ? -1 : int(it - bones.begin());
  };
  const auto inPose = [&](std::string_view name) -> const SklBone* {
    const auto it = std::find_if(pose.begin(), pose.end(), [&](const SklBone& b) { return b.name == name; });
    return it == pose.end() ? nullptr : &*it;
  };
  std::vector<Matrix34> rest(bones.size());
  for (size_t i = 0; i < bones.size(); ++i) {
    const auto inverted = Invert(bones[i].inverseBind);
    if (!inverted) {
      *error = "the matrix of bone " + bones[i].name + " cannot be inverted";
      return std::nullopt;
    }
    rest[i] = *inverted;
  }

  Skeleton out;
  out.bones.resize(bones.size());
  out.moves.resize(bones.size());
  std::vector<int> parent(bones.size(), -1);
  for (size_t i = 0; i < bones.size(); ++i) {
    FmdlBone& bone = out.bones[i];
    bone.name = bones[i].name;
    bone.worldPos = {rest[i][3], rest[i][7], rest[i][11]};
    const std::string joint = SkinningJoint(bone.name);
    if (const int j = joint.empty() ? -1 : inModel(joint); j >= 0) {
      if (const SklBone* target = inPose(joint); target && !SamePose(rest[size_t(j)], target->matrix)) {
        out.moves[i] = Multiply(target->matrix, bones[size_t(j)].inverseBind);
        bone.worldPos = Apply(*out.moves[i], bone.worldPos, 1);
      }
      if (size_t(j) != i) parent[i] = j;
    }
    // A name no PES skeleton has, placed at the man's feet: what 4cc models weigh the parts that stay still to
    // ("static", "sk_static", "dsk_static", ...). The builder keeps `static` still.
    // ponytail: PES17's own rule for a bone its skeleton lacks is not read.
    if (joint.empty() && !inPose(bone.name) && !bone.name.starts_with(FACE_BONE_PREFIX) &&
        Dot(bone.worldPos, bone.worldPos) < AT_ORIGIN * AT_ORIGIN)
      bone.name = STATIC_BONE;
    for (const auto& [from, to] : RENAMED)
      if (bone.name == from) bone.name = to;
  }
  for (size_t i = 0; i < out.bones.size(); ++i) {
    FmdlBone& bone = out.bones[i];
    bone.parent = parent[i];
    bone.localPos = parent[i] < 0 ? bone.worldPos : Sub(bone.worldPos, out.bones[size_t(parent[i])].worldPos);
  }
  return out;
}

// Moves the vertices of `mesh` with its re-posed bones: each by the blend of its bones' moves.
void Rebind(FmdlMesh& mesh, const std::vector<std::optional<Matrix34>>& moves) {
  if (std::none_of(mesh.boneGroup.begin(), mesh.boneGroup.end(), [&](int b) { return moves[size_t(b)].has_value(); })) return;
  for (size_t v = 0; v < mesh.pos.size() && v < mesh.joints.size(); ++v) {
    const float weights[4] = {mesh.weights[v].x, mesh.weights[v].y, mesh.weights[v].z, mesh.weights[v].w};
    float total = 0;
    bool moved = false;
    for (int k = 0; k < 4; ++k) {
      if (weights[k] <= 0 || mesh.joints[v][k] >= mesh.boneGroup.size()) continue;
      total += weights[k];
      moved |= moves[size_t(mesh.boneGroup[mesh.joints[v][k]])].has_value();
    }
    if (!moved) continue;
    const auto blend = [&](const Vec3& from, float w) {
      Vec3 sum;
      for (int k = 0; k < 4; ++k) {
        if (weights[k] <= 0 || mesh.joints[v][k] >= mesh.boneGroup.size()) continue;
        const auto& move = moves[size_t(mesh.boneGroup[mesh.joints[v][k]])];
        sum = sum + (move ? Apply(*move, from, w) : from) * (weights[k] / total);
      }
      return sum;
    };
    mesh.pos[v] = blend(mesh.pos[v], 1);
    if (v < mesh.nrm.size()) mesh.nrm[v] = Unit(blend(mesh.nrm[v], 0));
    if (v < mesh.tan.size()) {
      const Vec3 t = Unit(blend({mesh.tan[v].x, mesh.tan[v].y, mesh.tan[v].z}, 0));
      mesh.tan[v] = {t.x, t.y, t.z, mesh.tan[v].w};
    }
  }
}

// PES21's tangent frame: xyz along +u, and w such that w * cross(n, t) runs against +v (measured on the install's
// fmdls). A .model's vector along u is field 16 where it has one (Konami's own: field 15 runs against v there), else
// field 15 (what the 4cc exporter writes).
std::vector<Vec4> Tangents(const oldmodel::Mesh& mesh) {
  const std::vector<Vec3>& along = mesh.bitangent.empty() ? mesh.tangent : mesh.bitangent;
  if (along.size() != mesh.pos.size() || mesh.nrm.size() != mesh.pos.size() || mesh.uv0.size() != mesh.pos.size()) return {};
  std::vector<Vec3> v(mesh.pos.size());  // dP/dv at each vertex, summed over its faces
  for (size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
    const uint32_t a = mesh.indices[f], b = mesh.indices[f + 1], c = mesh.indices[f + 2];
    const Vec3 e1 = Sub(mesh.pos[b], mesh.pos[a]), e2 = Sub(mesh.pos[c], mesh.pos[a]);
    const float u1 = mesh.uv0[b].x - mesh.uv0[a].x, v1 = mesh.uv0[b].y - mesh.uv0[a].y;
    const float u2 = mesh.uv0[c].x - mesh.uv0[a].x, v2 = mesh.uv0[c].y - mesh.uv0[a].y;
    const float det = u1 * v2 - u2 * v1;
    if (det == 0) continue;
    const Vec3 dv = Unit(Sub(e2 * u1, e1 * u2) * (1.0f / det));
    v[a] = v[a] + dv, v[b] = v[b] + dv, v[c] = v[c] + dv;
  }
  std::vector<Vec4> out(mesh.pos.size());
  for (size_t i = 0; i < out.size(); ++i)
    out[i] = {along[i].x, along[i].y, along[i].z, Dot(Cross(mesh.nrm[i], along[i]), v[i]) > 0 ? -1.0f : 1.0f};
  return out;
}

FmdlTexture SplitPath(const std::string& path) {
  const size_t name = path.find_last_of('/') + 1;  // 0 without a slash
  return {path.substr(0, name), path.substr(name)};
}

int TextureIndex(std::vector<FmdlTexture>& textures, const std::string& path) {
  FmdlTexture texture = SplitPath(path);
  const auto it = std::find_if(textures.begin(), textures.end(), [&](const FmdlTexture& t) {
    return t.directory == texture.directory && t.filename == texture.filename;
  });
  if (it != textures.end()) return int(it - textures.begin());
  textures.push_back(std::move(texture));
  return int(textures.size()) - 1;
}

}  // namespace

std::optional<Fmdl> ParseOldModel(std::span<const uint8_t> model, std::span<const uint8_t> mtl,
                                  std::span<const SklBone> pes21Pose, std::string* error) {
  const auto modelData = UnwrapWesys(model, ".model", error);
  if (!modelData) return std::nullopt;
  const auto mtlData = UnwrapWesys(mtl, ".mtl", error);
  if (!mtlData) return std::nullopt;
  auto file = oldmodel::ReadModelFile(*modelData, error);
  if (!file) return std::nullopt;
  const auto materials = oldmodel::ReadMtl({reinterpret_cast<const char*>(mtlData->data()), mtlData->size()}, error);
  if (!materials) return std::nullopt;
  auto skeleton = Repose(file->bones, pes21Pose, error);
  if (!skeleton) return std::nullopt;

  Fmdl out;
  out.bones = std::move(skeleton->bones);
  std::vector<const oldmodel::MtlMaterial*> used;  // per material of the model, its .mtl entry
  for (const std::string& name : file->materials) {
    const auto it = std::find_if(materials->begin(), materials->end(),
                                 [&](const oldmodel::MtlMaterial& m) { return m.material.name == name; });
    used.push_back(it == materials->end() ? nullptr : &*it);
    FmdlMaterial& material = out.materials.emplace_back();
    if (!used.back()) {
      material.name = name;
      continue;
    }
    material = used.back()->material;
    for (const auto& [role, path] : used.back()->textures)
      material.textures.emplace_back(role, TextureIndex(out.textures, path));
  }

  for (oldmodel::Mesh& source : file->meshes) {
    const oldmodel::MtlMaterial* material = used[size_t(source.material)];
    // Nothing to draw: no faces, or a material the .mtl leaves out, as the 4cc packs hide a part (their face.xml names
    // an empty set for the face they replace). INF: that PES17 draws nothing there is not read in its program.
    if (!material || source.indices.empty()) continue;
    FmdlMesh& mesh = out.meshes.emplace_back();
    mesh.materialIndex = source.material;
    mesh.alphaFlags = material->alphaFlags;
    mesh.shadowFlags = material->shadowFlags;
    mesh.tan = Tangents(source);
    mesh.boneGroup = std::move(source.boneGroup);
    mesh.pos = std::move(source.pos);
    mesh.nrm = std::move(source.nrm);
    mesh.uv0 = std::move(source.uv0);
    mesh.uv1 = std::move(source.uv1);
    mesh.uv2 = std::move(source.uv2);
    mesh.joints = std::move(source.joints);
    mesh.weights = std::move(source.weights);
    mesh.indices = std::move(source.indices);
    // A .model's faces turn the other way than an .fmdl's.
    for (size_t f = 0; f + 2 < mesh.indices.size(); f += 3) std::swap(mesh.indices[f + 1], mesh.indices[f + 2]);
    Rebind(mesh, skeleton->moves);
  }
  return out;
}

void HangOnHead(Fmdl& model, std::span<const SklBone> pes21Pose) {
  const auto head = std::find_if(pes21Pose.begin(), pes21Pose.end(), [](const SklBone& b) { return b.name == HEAD_BONE; });
  if (head == pes21Pose.end()) return;
  for (FmdlMesh& mesh : model.meshes) {
    if (!mesh.boneGroup.empty()) continue;
    auto bone = std::find_if(model.bones.begin(), model.bones.end(), [](const FmdlBone& b) { return b.name == HEAD_BONE; });
    if (bone == model.bones.end())
      bone = model.bones.insert(bone, {std::string(HEAD_BONE), -1, head->Position(), head->Position()});
    mesh.boneGroup = {int(bone - model.bones.begin())};
    mesh.joints.assign(mesh.pos.size(), {0, 0, 0, 0});
    mesh.weights.assign(mesh.pos.size(), {1, 0, 0, 0});
    for (Vec3& p : mesh.pos) p = Apply(head->matrix, p, 1);
    for (Vec3& n : mesh.nrm) n = Apply(head->matrix, n, 0);
    for (Vec4& t : mesh.tan) {
      const Vec3 turned = Apply(head->matrix, {t.x, t.y, t.z}, 0);
      t = {turned.x, turned.y, turned.z, t.w};
    }
  }
}

}  // namespace pes
