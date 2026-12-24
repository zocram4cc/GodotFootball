#include "gdext/pes_model.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <string_view>
#include <unordered_map>

#include "gdext/pes_mesh.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/pack_rules.hpp"
#include "pes/stadium.hpp"

namespace godot {
namespace {

constexpr std::string_view FMDL_EXT = ".fmdl";
constexpr const char* BLIN_SHADER = "res://shaders/pes_blin.gdshader";
constexpr const char* CONSTANT_SHADER = "res://shaders/pes_constant.gdshader";
constexpr const char* CONSTANT_BLEND_SHADER = "res://shaders/pes_constant_blend.gdshader";
constexpr const char* GOAL_NET_SHADER = "res://shaders/pes_goalnet.gdshader";
constexpr const char* GOAL_NET_PICTURE = "Asset/model/bg/common/goal/sourceimages/x_netPat00.png";
constexpr const char* GLOSS_ROLE = "SpecularMap_Tex_LIN";
constexpr const char* PITCH_SHADER = "res://shaders/pes_pitch.gdshader";
constexpr const char* GGX_DECAL_SHADER = "res://shaders/pes_ggx_decal.gdshader";
constexpr const char* BLIN_DECAL_SHADER = "res://shaders/pes_blin_decal.gdshader";
constexpr const char* TEXANIM_SHADER = "res://shaders/pes_texanim.gdshader";
constexpr const char* TEXANIM_TECHNIQUE = "fox3DDF_GGX_TexAnim_NC";
constexpr const char* BASE_ROLE = "Base_Tex_SRGB";
constexpr const char* PRESET_PARAM = "MatParamIndex_0";
constexpr int NO_FACE = 0;  // static models have no face folder to fall back on

// Fox technique -> shader. ConstantSRGB is unlit; "_Solid" is the opaque
// variant. fox3DDC_GGX and fox3DDC_Blin are Deferred_Decal techniques (the
// pitch lines and scratch); the other fox3DD* techniques still draw as Blin
// until their disassembly is mapped (ponytail).
const char* ShaderFor(const std::string& technique) {
  if (technique == "pes3DDF_Pitch2020") return PITCH_SHADER;
  if (technique.starts_with("pes3DFW_Goalnet_Tess")) return GOAL_NET_SHADER;
  if (technique == "fox3DFW_ConstantSRGB_NDR_Solid" || technique == "fox3DFW_Constant_NDR") return CONSTANT_SHADER;
  if (technique == "fox3DDC_GGX") return GGX_DECAL_SHADER;
  if (technique == "fox3DDC_Blin") return BLIN_DECAL_SHADER;
  if (technique == "fox3DFW_ConstantSRGB_NDR" || technique == "fox3DFW_Constant_NDR") return CONSTANT_BLEND_SHADER;
  if (technique == TEXANIM_TECHNIQUE) return TEXANIM_SHADER;
  if (technique.rfind("fox3DD", 0) == 0) return BLIN_SHADER;
  return nullptr;
}

bool EndsWith(std::string_view s, std::string_view tail) {
  return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// A baked-cloth mesh: each vertex's joint goes into UV2.x for the shader, and the bounds take in the whole motion.
void AddTexAnim(const pes::FmdlMesh& mesh, const pes::FmdlMaterial& fm, Array* arrays, AABB* bounds) {
  constexpr float JOINT_REACH_M = 0.1f;  // a vertex from its joint
  PackedVector2Array joints;
  for (const auto& j : mesh.joints) joints.push_back(Vector2(j[0], 0));
  (*arrays)[Mesh::ARRAY_TEX_UV2] = joints;
  for (const auto& [name, v] : fm.params) {
    if (name == "PositionBase") bounds->position = Vector3(v.x, v.y, v.z);
    if (name == "PositionScale") bounds->size = Vector3(v.x, v.y, v.z);
  }
  *bounds = bounds->grow(JOINT_REACH_M);
}

class StaticBuild {
 public:
  explicit StaticBuild(const pes::PesVfs& vfs) : vfs_(vfs), resolver_(vfs, NO_FACE) {}

  Ref<ShaderMaterial> Material(const pes::Fmdl& m, const pes::FmdlMaterial& fm) {
    const char* shaderPath = ShaderFor(fm.technique);
    if (!shaderPath) {
      UtilityFunctions::push_warning("PES technique without a shader, drawn as Blin: ", ToGd(fm.technique));
      shaderPath = BLIN_SHADER;
    }
    Ref<ShaderMaterial> mat;
    mat.instantiate();
    mat->set_name(ToGd(fm.name));
    mat->set_shader(ResourceLoader::get_singleton()->load(shaderPath));  // cached by the loader
    for (const auto& [name, v] : fm.params) mat->set_shader_parameter(ToGd(name), Vector4(v.x, v.y, v.z, v.w));
    for (const auto& [name, v] : fm.params)
      if (name == PRESET_PARAM) SetMaterialPreset(vfs_, mat.ptr(), int(v.x));
    for (const auto& [role, ti] : fm.textures) {
      if (ti < 0 || ti >= int(m.textures.size())) continue;
      const auto* t = Texture(m.textures[ti]);
      if (!t) continue;
      mat->set_shader_parameter(ToGd(role), t->tex);
      mat->set_shader_parameter(ToGd("has_" + role), true);
      if (role == BASE_ROLE) mat->set_shader_parameter("alpha_tested", t->hasAlpha);
    }
    if (shaderPath == GOAL_NET_SHADER) PaintNet(mat);
    return mat;
  }

 private:
  struct Loaded {
    Ref<godot::Texture> tex;
    bool hasAlpha;
  };
  // PES lays one of fifteen pictures over the whole net in place of the gloss map its model names (0x141A32A20).
  // ponytail: always the first, as in the captured match (SceneGoalnetNode +0x1F0); the number would have to come with the frame.
  void PaintNet(const Ref<ShaderMaterial>& mat) {
    std::string err;
    const auto file = vfs_.Read(GOAL_NET_PICTURE, &err);
    PackedByteArray bytes;
    if (file) bytes.resize(int64_t(file->size())), std::copy(file->begin(), file->end(), bytes.ptrw());
    Ref<Image> image;
    image.instantiate();
    if (!file || image->load_png_from_buffer(bytes) != OK) {
      UtilityFunctions::push_warning("PES net picture not readable: ", GOAL_NET_PICTURE);
      mat->set_shader_parameter(GLOSS_ROLE, Variant());
      return;
    }
    image->generate_mipmaps();
    mat->set_shader_parameter(GLOSS_ROLE, ImageTexture::create_from_image(image));
  }

  const Loaded* Texture(const pes::FmdlTexture& t) {
    const std::string path = resolver_.Resolve(t);
    if (path.empty()) {
      UtilityFunctions::push_warning("PES texture not found: ", ToGd(t.directory + t.filename));
      return nullptr;
    }
    auto it = cache_.find(path);
    if (it != cache_.end()) return it->second ? &*it->second : nullptr;
    auto& slot = cache_[path];
    std::string err;
    Ref<godot::Texture> tex = LoadPesTexture(vfs_, path, &err);
    if (tex.is_null()) {
      UtilityFunctions::push_warning("PES texture unreadable: ", ToGd(path), " (", ToGd(err), ")");
      return nullptr;
    }
    bool hasAlpha = false;
    if (Ref<Texture2D> t2 = tex; t2.is_valid()) {
      Ref<Image> img = t2->get_image();
      if (img.is_valid()) {
        if (img->is_compressed()) img->decompress();
        hasAlpha = img->detect_alpha() != Image::ALPHA_NONE;
      }
    }
    slot = Loaded{tex, hasAlpha};
    return &*slot;
  }

  const pes::PesVfs& vfs_;
  pes::TextureResolver resolver_;
  std::unordered_map<std::string, std::optional<Loaded>> cache_;  // by VFS path
};

// Two meshes of one unlit material may differ in the two-sided flag: the two-sided ones get a copy.
Ref<ShaderMaterial> ForMesh(const Ref<ShaderMaterial>& mat, const pes::FmdlMaterial& fm, const pes::FmdlMesh& mesh) {
  if (!(mesh.alphaFlags & pes::FmdlMesh::TWO_SIDED) || fm.technique.rfind("fox3DFW_Constant", 0) != 0) return mat;
  Ref<ShaderMaterial> copy = mat->duplicate();
  copy->set_shader_parameter("two_sided", true);
  return copy;
}

// Every fmdl of a pack (or only `want` when set) as one Node3D per fmdl, named
// after the fmdl and holding its meshes as MeshInstance3Ds, so a caller can
// place a stadium member by name and reuse the rest.
Node3D* MeshMembers(StaticBuild& build, const pes::FpkArchive& fpk, std::span<const uint8_t> pack,
                    const std::string& name, const std::string& want = std::string()) {
  Node3D* root = memnew(Node3D);
  root->set_name(ToGd(name));
  std::string err;
  bool built = false;
  for (const auto& e : fpk.entries) {
    if (!EndsWith(e.path, FMDL_EXT) || (!want.empty() && !EndsWith(e.path, want))) continue;
    auto m = pes::ParseFmdl(pack.subspan(e.offset, e.size), &err);
    if (!m) {
      UtilityFunctions::push_warning("PES model unreadable: ", ToGd(e.path), " (", ToGd(err), ")");
      continue;
    }
    std::vector<Ref<ShaderMaterial>> materials;
    for (const auto& fm : m->materials) materials.push_back(build.Material(*m, fm));
    Node3D* group = memnew(Node3D);
    group->set_name(ToGd(e.path.substr(e.path.find_last_of('/') + 1)));
    group->set_meta("pes_member", ToGd(e.path));
    for (const auto& mesh : m->meshes) {
      if (mesh.indices.empty()) continue;
      Ref<ArrayMesh> am;
      am.instantiate();
      Array arrays = FmdlSurfaceArrays(mesh);
      if (mesh.materialIndex >= 0 && mesh.materialIndex < int(m->materials.size()) && mesh.joints.size() == mesh.pos.size() &&
          m->materials[mesh.materialIndex].technique == TEXANIM_TECHNIQUE) {
        AABB bounds;
        AddTexAnim(mesh, m->materials[mesh.materialIndex], &arrays, &bounds);
        am->set_custom_aabb(bounds);
      }
      am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);
      if (mesh.materialIndex >= 0 && mesh.materialIndex < int(materials.size()))
        am->surface_set_material(0, ForMesh(materials[mesh.materialIndex], m->materials[mesh.materialIndex], mesh));
      MeshInstance3D* mi = memnew(MeshInstance3D);
      mi->set_mesh(am);
      // Stands and roofs are one-sided and still stop the sun from behind (PES's stadium 21 frame).
      mi->set_cast_shadows_setting(mesh.shadowFlags & pes::FmdlMesh::CASTS_NO_SHADOW
                                       ? GeometryInstance3D::SHADOW_CASTING_SETTING_OFF
                                       : GeometryInstance3D::SHADOW_CASTING_SETTING_DOUBLE_SIDED);
      group->add_child(mi);
      built = true;
    }
    root->add_child(group);
  }
  if (!built) {
    memdelete(root);
    return nullptr;
  }
  return root;
}

}  // namespace

void PesModelBuilder::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build_model", "library", "fpk_path", "member"), &PesModelBuilder::build_model);
  ClassDB::bind_method(D_METHOD("build_stadium", "library", "stadium_id", "weather"), &PesModelBuilder::build_stadium);
}

Node3D* PesModelBuilder::build_model(const Ref<PesLibrary>& library, const String& fpk_path, const String& member) const {
  if (library.is_null()) return nullptr;
  const auto& vfs = library->vfs();
  std::string err;
  const std::string packPath = FromGd(fpk_path), want = FromGd(member);
  auto pack = vfs.Read(packPath, &err);
  if (!pack) return nullptr;
  auto fpk = pes::FpkArchive::Parse(*pack, &err);
  if (!fpk) {
    UtilityFunctions::push_error("PES pack unreadable: ", fpk_path, " (", ToGd(err), ")");
    return nullptr;
  }
  StaticBuild build(vfs);
  return MeshMembers(build, *fpk, *pack, packPath.substr(packPath.find_last_of('/') + 1), want);
}

Node3D* PesModelBuilder::build_stadium(const Ref<PesLibrary>& library, int stadium_id, int weather) const {
  if (library.is_null()) return nullptr;
  std::string err;
  const auto models = pes::LoadStadiumScene(library->vfs(), stadium_id, weather, &err);
  if (!models) {
    UtilityFunctions::push_error("PES stadium not readable: ", ToGd(err));
    return nullptr;
  }
  Node3D* root = memnew(Node3D);
  root->set_name("Stadium" + String::num_int64(stadium_id, 3));
  // Each .fpk pack is read and meshed once, then every placement of one of its
  // members re-uses that mesh tree: the st002 scene pack is 130 MB on disk and
  // two of its members are placed, and every material in it loads its textures
  // through StaticBuild's cache.
  std::unordered_map<std::string, Node3D*> meshed;  // pack member path -> its meshes
  for (const auto& m : *models) {
    // A MobCharacterModel carries sklFile (docs/re/pes-re-fox2-format.md 191):
    // the cornerflag rig is a skinned model PES positions at runtime, so its
    // fox2 identity transform is not where PES draws it. Placing it at the
    // identity puts a flag pole on the centre spot, which PES never draws, so
    // the class is skipped. Where PES draws it (the staff package) is an open
    // RE item: docs/re/pes-re-fox2-stadium.md 4.2, pes-re-stadium-camera.md.
    if (m.className == "MobCharacterModel") continue;
    auto it = meshed.find(m.member);
    if (it == meshed.end()) {
      auto pack = library->vfs().Read(m.fpk, &err);
      Node3D* group = nullptr;
      if (pack) {
        auto fpk = pes::FpkArchive::Parse(*pack, &err);
        if (!fpk) {
          UtilityFunctions::push_error("PES pack unreadable: ", ToGd(m.fpk), " (", ToGd(err), ")");
        } else {
          // One child per fmdl of the pack, in pack order, each named after it
          // so every placement of one member re-uses the same subtree.
          StaticBuild build(library->vfs());
          group = MeshMembers(build, *fpk, *pack, m.fpk.substr(m.fpk.find_last_of('/') + 1));
          if (group != nullptr)
            for (int i = 0; i < group->get_child_count(); ++i) {
              Node3D* c = Object::cast_to<Node3D>(group->get_child(i));
              if (c->has_meta("pes_member")) meshed[FromGd(c->get_meta("pes_member"))] = c;
            }
        }
      }
      it = meshed.emplace(m.member, group).first;
    }
    Node3D* placed = memnew(Node3D);
    if (it->second != nullptr) placed->add_child(it->second->duplicate());
    // The fox2 TransformEntity is the model's whole placement in Fox space,
    // which is Godot's space: scale, then the (x,y,z,w) rotation, then the
    // translation, composed as translation * rotation * scale.
    const pes::Transform& t = m.transform;
    const Quaternion q(t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w);
    Basis b(Basis(q).scaled(Vector3(t.scale.x, t.scale.y, t.scale.z)));
    placed->set_transform(Transform3D(b, Vector3(t.translation.x, t.translation.y, t.translation.z)));
    placed->set_meta("pes_class", ToGd(m.className));
    placed->set_meta("pes_member", ToGd(m.member));
    placed->set_meta("pes_rotation_y", q.get_euler(EULER_ORDER_YXZ).y);
    root->add_child(placed);
  }
  return root;
}

}  // namespace godot
