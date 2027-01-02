#include "gdext/pes_model.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/image_texture3d.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cstring>
#include <string_view>
#include <unordered_map>

#include "gdext/pes_mesh.hpp"
#include "gdext/pes_skin.hpp"
#include "gdext/pes_movie.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/ask.hpp"
#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/pack_rules.hpp"
#include "pes/skl.hpp"
#include "pes/old_model/old_model.hpp"
#include "pes/old_stadium.hpp"
#include "pes/stadium.hpp"
#include "pes/stadium_light.hpp"

namespace godot {
namespace {

constexpr std::string_view FMDL_EXT = ".fmdl";
constexpr const char* BLIN_SHADER = "res://shaders/pes_blin.gdshader";
constexpr const char* CONSTANT_SHADER = "res://shaders/pes_constant.gdshader";
constexpr const char* CONSTANT_BLEND_SHADER = "res://shaders/pes_constant_blend.gdshader";
constexpr const char* GOAL_NET_SHADER = "res://shaders/pes_goalnet.gdshader";
constexpr const char* PITCH_TECHNIQUE = "pes3DDF_Pitch2020";
constexpr const char* BILL_ROLE = "Base_Tex_SRGB_1";
// The LED boards, lit (pes3ddf_bill_analog_nrmuv.ps): the first picture, turned to the second times FadeColor outside its first tile
// or by FadeValue. ponytail: here the first picture alone; of this install's the two are one file and FadeValue is 0.
constexpr const char* ANALOG_BILL_TECHNIQUE = "pes3DDF_Bill_Analog_NrmUV";
constexpr const char* BILL_TECHNIQUE = "pes3DFW_Constant_SRGB_Bill";
constexpr const char* GOAL_NET_PICTURE = "Asset/model/bg/common/goal/sourceimages/x_netPat00.png";
constexpr const char* GLOSS_ROLE = "SpecularMap_Tex_LIN";
constexpr const char* PITCH_SHADER = "res://shaders/pes_pitch.gdshader";
constexpr const char* GGX_DECAL_SHADER = "res://shaders/pes_ggx_decal.gdshader";
constexpr const char *TWO_SIDED_METAL_SHADER = "res://shaders/pes_ggx_two_sided.gdshader", *BEHIND_CROWD_SHADER = "res://shaders/pes_ggx_behind_crowd.gdshader";
constexpr const char* GLASS_SHADER = "res://shaders/pes_glass.gdshader";
constexpr const char* CUBE_GLASS_SHADER = "res://shaders/pes_glass_cube.gdshader";
constexpr const char *GLOW_SHADER = "res://shaders/pes_glow_blend.gdshader", *ADDED_GLOW_SHADER = "res://shaders/pes_glow_add.gdshader";
constexpr const char* BLIN_DECAL_SHADER = "res://shaders/pes_blin_decal.gdshader";
constexpr const char* PITCH_PAINT_SHADER = "res://shaders/pes_pitch_paint.gdshader";
constexpr const char* TEXANIM_SHADER = "res://shaders/pes_texanim.gdshader";
constexpr const char* FILM_TECHNIQUE = "pes3DFW_Constant_SRGB_Movie";
constexpr const char* FILM_SHADER = "res://shaders/pes_board_film.gdshader";
constexpr const char* TEXANIM_TECHNIQUE = "fox3DDF_GGX_TexAnim_NC";
constexpr const char* BASE_ROLE = "Base_Tex_SRGB";
constexpr const char* PUDDLE_TECHNIQUE = "pes3DDC_Puddle_GGX";
constexpr int NO_FACE = 0;  // static models have no face folder to fall back on

bool EndsWith(std::string_view s, std::string_view tail) {
  return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}

// Fox technique -> shader. ConstantSRGB is unlit; "_Solid" is the opaque
// variant. fox3DDC_* are Deferred_Decal techniques (the pitch lines and scratch).
// The solid surfaces fox3DDF_* are two shading models, Blin and GGX (metal), with
// a layered twin of each for those that read the second texture space.
bool Contains(std::string_view s, std::string_view part) { return s.find(part) != std::string_view::npos; }

// fox3ddf_blin_4mt and _3mt. ponytail: their GGX, layered and _SubNorm combinations take the first preset everywhere.
bool PicksPreset(std::string_view technique) {
  return technique.starts_with("fox3DDF_Blin_4MT") || technique.starts_with("fox3DDF_Blin_3MT");
}

bool ReadsSecondSpace(std::string_view technique) {
  if (technique == ANALOG_BILL_TECHNIQUE) return true;  // its normal map
  return technique.starts_with("fox3DDF_") && (Contains(technique, "_Layer") || Contains(technique, "_NrmUV") ||
                                               Contains(technique, "_SubTrm") || Contains(technique, "_UVScroll"));
}

// layer_mode of pes_blin.gdshaderinc.
int LayerModeOf(std::string_view technique) {
  if (Contains(technique, "_LayerMul")) return 1;
  if (Contains(technique, "_LayerSRGBBl")) return 2;
  return Contains(technique, "_LayerBl") ? 3 : 0;
}

const char* SurfaceShader(std::string_view technique, bool two_sided) {
  const bool metal = technique.starts_with("fox3DDF_GGX");
  if (technique.starts_with("pes3DDF_WavingSurface"))
    return two_sided ? "res://shaders/pes_waving_two_sided.gdshader" : "res://shaders/pes_waving.gdshader";
  if (ReadsSecondSpace(technique)) {
    if (metal) return two_sided ? "res://shaders/pes_ggx_layered_two_sided.gdshader" : "res://shaders/pes_ggx_layered.gdshader";
    return two_sided ? "res://shaders/pes_blin_layered_two_sided.gdshader" : "res://shaders/pes_blin_layered.gdshader";
  }
  if (metal) return two_sided ? "res://shaders/pes_ggx_two_sided.gdshader" : "res://shaders/pes_ggx.gdshader";
  if (PicksPreset(technique)) return two_sided ? "res://shaders/pes_blin_4mt_two_sided.gdshader" : "res://shaders/pes_blin_4mt.gdshader";
  return two_sided ? "res://shaders/pes_blin_two_sided.gdshader" : BLIN_SHADER;
}

// The materials of an old stadium that carry their light in pictures (pes_old_stand.gdshaderinc), by their .mtl's shader.
constexpr const char *OLD_STAND_SHADER = "res://shaders/pes_old_stand.gdshader", *OLD_STAND_BLEND_SHADER = "res://shaders/pes_old_stand_blend.gdshader";
bool IsOldGround(const pes::FmdlMaterial& fm) { return fm.shader.starts_with("Field") || fm.shader.starts_with("Turf"); }
bool IsOldStand(const pes::FmdlMaterial& fm) { return fm.shader.starts_with("LightMap") || IsOldGround(fm); }

const char* ShaderFor(const std::string& technique) {
  if (technique == PITCH_TECHNIQUE) return PITCH_SHADER;
  if (technique == BILL_TECHNIQUE) return "res://shaders/pes_bill.gdshader";
  if (technique == FILM_TECHNIQUE) return FILM_SHADER;
  if (technique.starts_with("pes3DFW_Goalnet_Tess")) return GOAL_NET_SHADER;
  if (technique == "fox3DFW_ConstantSRGB_NDR_Solid" || technique == "fox3DFW_Constant_NDR") return CONSTANT_SHADER;
  if (technique.starts_with("fox3DDC_")) return Contains(technique, "_GGX") ? GGX_DECAL_SHADER : BLIN_DECAL_SHADER;
  if (technique == "pes3DDC_Puddle_GGX" || technique == "pes3DDC_Puddle") return "res://shaders/pes_puddle.gdshader";
  if (technique.starts_with("pes3DDC_Adjust")) return EndsWith(technique, "_GGX") ? GGX_DECAL_SHADER : BLIN_DECAL_SHADER;
  if (technique.starts_with("pes3DFW_Glass2") || technique.starts_with("pes3DFW_Glass3") || Contains(technique, "_GlassColor")) return GLASS_SHADER;
  if (technique == "pes3DFW_Glass" || technique == "pes3DFW_Glass_LNM" || technique == "fox3DFW_Glass_LNM") return CUBE_GLASS_SHADER;
  if (technique == "pes3DFW_ConstantSRGB_UvMatrix") return GLOW_SHADER;
  if (technique == "fox3DFW_ConstantSRGB" || technique == "fox3DFW_ConstantSRGB_UVScroll" || technique == "fox3DFW_Constant") return GLOW_SHADER;
  if (technique == "fox3DFW_Lambert") return "res://shaders/pes_lambert.gdshader";
  if (technique == "fox3DFW_ConstantSRGB_NDR" || technique == "fox3DFW_Constant_NDR" || technique == "pes3DFW_Constant_Color_NDR")
    return CONSTANT_BLEND_SHADER;
  if (technique == TEXANIM_TECHNIQUE) return TEXANIM_SHADER;
  if (technique == "fox3DDF_TempolaryAlbedoView") return "res://shaders/pes_lambert.gdshader";  // no gloss of its own
  if (technique.starts_with("fox3DD") || technique == ANALOG_BILL_TECHNIQUE || technique == "pes3DDF_Blin" || technique == "pes3DDF_Blin_LNM" ||
      technique.starts_with("pes3DDF_WavingSurface"))
    return SurfaceShader(technique, false);
  return nullptr;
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
    const char* shaderPath = IsOldStand(fm) ? OLD_STAND_SHADER : ShaderFor(fm.technique);
    if (!shaderPath) {
      UtilityFunctions::push_warning("PES technique without a shader, drawn as Blin: ", ToGd(fm.technique));
      shaderPath = BLIN_SHADER;
    } else if (Contains(fm.technique, "_AlphaMask") || Contains(fm.technique, "_Emissive")) {
      // ponytail: fox3ddf_*_decal_alphamask.ps's two masks and fox3ddf_ggx_emissive.ps's light are not drawn (19 materials).
      UtilityFunctions::push_warning("PES technique drawn without what its suffix adds: ", ToGd(fm.technique));
    }
    Ref<ShaderMaterial> mat;
    mat.instantiate();
    mat->set_name(ToGd(fm.name));
    mat->set_shader(ResourceLoader::get_singleton()->load(shaderPath));  // cached by the loader
    for (const auto& [name, v] : fm.params) mat->set_shader_parameter(ToGd(name), Vector4(v.x, v.y, v.z, v.w));
    if (IsOldStand(fm)) {
      mat->set_shader_parameter("is_ground", IsOldGround(fm));
      mat->set_shader_parameter("is_floodlit", fm.shader.find("_Night") != std::string::npos);  // in the rain by day as well
    } else SetMaterialPresets(vfs_, mat.ptr(), fm);
    mat->set_shader_parameter("micro_roughness", Contains(fm.technique, "MicroRoughness"));
    for (const auto& [role, ti] : fm.textures) {
      if (ti < 0 || ti >= int(m.textures.size())) continue;
      if (fm.technique == BILL_TECHNIQUE && resolver_.Resolve(m.textures[ti]).empty()) continue;  // a name PES fills in: HangPictures
      const auto* t = Texture(m.textures[ti]);
      if (!t) continue;
      mat->set_shader_parameter(ToGd(role), t->tex);
      mat->set_shader_parameter(ToGd("has_" + role), true);
      if (role == BILL_ROLE && fm.technique == ANALOG_BILL_TECHNIQUE) mat->set_shader_parameter(BASE_ROLE, t->tex);
      if (role == BILL_ROLE) mat->set_shader_parameter("pictures", Array::make(t->tex));  // a hoarding with a picture of its own
      if (role == BASE_ROLE) mat->set_shader_parameter("alpha_tested", t->hasAlpha);  // where the mesh asks for it: ForMesh
      if (t->hasAlpha && shaderPath == CONSTANT_SHADER)  // unlit surfaces blend by alpha
        mat->set_shader(ResourceLoader::get_singleton()->load(CONSTANT_BLEND_SHADER));
      // Blended, but with a picture nothing shows through: drawn as solid it is the same, and no longer painted over what stands before it and writes
      // no depth (stadium 14's walls over the strips of advertising on them). It comes after the lit surfaces, as in PES, and wins where it lies in one.
      if (role == BASE_ROLE && !t->hasAlpha && fm.technique == "fox3DFW_ConstantSRGB_NDR") mat->set_shader(ResourceLoader::get_singleton()->load(CONSTANT_SHADER));
    }
    if (mat->get_shader()->get_path() == CONSTANT_SHADER) mat->set_render_priority(1);
    if (shaderPath == FILM_SHADER) mat->set_render_priority(-1);  // behind every other glass and glow: a film can be the sky
    if (shaderPath == GOAL_NET_SHADER) PaintNet(mat);
    if (fm.technique == "pes3DFW_Constant_Color_NDR") mat->set_shader_parameter("self_colored", true);
    if (shaderPath == GLASS_SHADER) {
      mat->set_shader_parameter("normal_by_uv2", EndsWith(fm.technique, "_NrmUV"));
      mat->set_shader_parameter("mirrors", false);
    }
    if (shaderPath == CUBE_GLASS_SHADER) mat->set_shader_parameter("box_projected", fm.technique.starts_with("pes3DFW"));
    if (ReadsSecondSpace(fm.technique)) {
      mat->set_shader_parameter("normal_by_uv1", Contains(fm.technique, "_NrmUV"));
      mat->set_shader_parameter("layer_mode", LayerModeOf(fm.technique));
      mat->set_shader_parameter("mask_by_uv2", Contains(fm.technique, "_MaskUV"));
    }
    return mat;
  }

  // A hoarding's pictures and their times: "4cc_bill_left03_02" is entry 2 of side 2 in the pack's bill_anime.json.
  void HangPictures(const Ref<ShaderMaterial>& mat, const String& member, const Dictionary& schedule, const std::string& folder) {
    constexpr int kMostPictures = 16;  // pes_bill.gdshader's MOST_PICTURES
    const char* const SIDES[] = {"_front", "_back", "_left", "_right"};
    const PackedStringArray parts = member.get_basename().split("_");
    const Array faces = schedule.get("faceData", Array()), animations = schedule.get("animations", Array());
    for (int side = 0; side < 4 && side < int(faces.size()); ++side) {
      if (!member.contains(SIDES[side]) || !String(parts[parts.size() - 1]).is_valid_int()) continue;
      const Array pieces = Dictionary(faces[side]).get("data", Array());
      const int64_t number = parts[parts.size() - 1].to_int();
      if (number >= pieces.size()) return;
      const Dictionary piece = pieces[number];
      Array pictures;
      for (const Variant& name : Array(piece.get("texList", Array()))) {
        if (pictures.size() == kMostPictures) break;
        std::string err;
        const std::string file = FromGd(name) + "_bsm.ftex";
        auto [it, fresh] = pictures_.try_emplace(file);
        if (fresh) it->second = LoadPesTexture(vfs_, folder + file, &err);
        if (it->second.is_valid()) pictures.push_back(it->second);
      }
      if (pictures.is_empty()) return;
      mat->set_shader_parameter("picture_count", pictures.size());
      mat->set_shader_parameter("pictures", pictures);
      // An animation is how a picture comes and how it leaves. ponytail: of this install's the coming ones do not move, the leaving
      // ones scroll evenly; PES knows more kinds (scale, fade, the other direction).
      const Array used = piece.get("animeList", Array());
      const int64_t animation = used.is_empty() ? -1 : int64_t(used[0]);
      if (animation < 0 || animation >= animations.size() || Array(animations[animation]).size() != 2) return;
      const Dictionary comes = Array(animations[animation])[0], leaves = Array(animations[animation])[1];
      const Array keys = leaves.get("keys", Array());
      const double leaves_s = leaves.get("animeTime", 0.0), stands_s = double(comes.get("animeTime", 0.0)) + double(piece.get("idleTime", 0.0));
      if (stands_s <= 0) return;
      mat->set_shader_parameter("stands_s", stands_s);
      mat->set_shader_parameter("leaves_s", leaves_s);
      if (!keys.is_empty()) mat->set_shader_parameter("leaves_by", Dictionary(keys[keys.size() - 1]).get("scroll", 0.0));
      return;
    }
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
    const std::string as_written = t.directory + t.filename, path = as_written.starts_with(pes::kOldStadiumRoot) && vfs_.Exists(as_written) ? as_written : resolver_.Resolve(t);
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
      Ref<Image> img = LoadPesImage(vfs_, path, &err);  // from the file again: reading the texture back makes a thread wait a picture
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
  std::unordered_map<std::string, Ref<godot::Texture>> pictures_;  // of hoardings, by file name
};

// The Blin decals of a pitch (its paint and lines) lie on its grass and are lit with it (pes_pitch_paint.gdshader).
void LayPaintOnGrass(const std::vector<pes::FmdlMaterial>& of, const std::vector<Ref<ShaderMaterial>>& materials) {
  const auto pitch = std::ranges::find(of, PITCH_TECHNIQUE, &pes::FmdlMaterial::technique);
  if (pitch == of.end()) return;
  const Ref<ShaderMaterial>& grass = materials[size_t(pitch - of.begin())];
  for (const auto& mat : materials) {
    if (mat->get_shader()->get_path() != BLIN_DECAL_SHADER) continue;
    mat->set_shader(ResourceLoader::get_singleton()->load(PITCH_PAINT_SHADER));
    for (const char* role : {"Base_Tex_SRGB", "Base_Tex_2_SRGB", "Grain_Tex_LIN", "SlopeTable_Tex_LIN", "RepairColor",
                             "WithersParameter0", "WithersParameter1", "WithersParameter2", "WithersParameter3",
                             "WithersParameter4", "WithersParameter5"})
      mat->set_shader_parameter(String("turf_") + role, grass->get_shader_parameter(role));
  }
}

// What a mesh's own flags change in its material: it gets a copy.
Ref<ShaderMaterial> ForMesh(const Ref<ShaderMaterial>& mat, const pes::FmdlMaterial& fm, const pes::FmdlMesh& mesh) {
  if (IsOldStand(fm)) {
    Ref<ShaderMaterial> own = CopyMaterial(mat);
    own->set_shader_parameter("two_sided", bool(mesh.alphaFlags & pes::FmdlMesh::TWO_SIDED));
    own->set_shader_parameter("alpha_tested", mesh.TestsAlpha());
    if (mesh.alphaFlags & pes::FmdlMesh::BLENDED) own->set_shader(ResourceLoader::get_singleton()->load(OLD_STAND_BLEND_SHADER));
    return own;
  }
  if (fm.technique == PITCH_TECHNIQUE) {
    Ref<ShaderMaterial> own = CopyMaterial(mat);
    own->set_shader_parameter("alpha_tested", mesh.TestsAlpha());
    own->set_shader_parameter("fixed_test", mesh.TestsFixedAlpha());
    return own;
  }
  const bool two_sided = mesh.alphaFlags & pes::FmdlMesh::TWO_SIDED, added = mesh.Adds() && ShaderFor(fm.technique) == GLOW_SHADER;
  const bool surface_shader = ShaderFor(fm.technique) == SurfaceShader(fm.technique, false), see_through = mat->get_shader_parameter("alpha_tested");
  // A lit surface flagged blended (the pipes painted for a tunnel's wall) is laid over what lies behind by its alpha, as a decal is.
  if (surface_shader && see_through && (mesh.alphaFlags & pes::FmdlMesh::BLENDED)) {
    Ref<ShaderMaterial> laid = CopyMaterial(mat);
    laid->set_shader(ResourceLoader::get_singleton()->load(fm.technique.starts_with("fox3DDF_GGX") ? GGX_DECAL_SHADER : BLIN_DECAL_SHADER));
    laid->set_shader_parameter("two_sided", two_sided);
    return laid;
  }
  const bool own_test = surface_shader && see_through && (!mesh.TestsAlpha() || mesh.TestsFixedAlpha());
  if (!(two_sided || added || own_test)) return mat;
  Ref<ShaderMaterial> copy = CopyMaterial(mat);
  if (own_test) {
    copy->set_shader_parameter("alpha_tested", mesh.TestsAlpha());
    copy->set_shader_parameter("fixed_test", mesh.TestsFixedAlpha());
    if (!two_sided) return copy;
  }
  if (fm.technique != TEXANIM_TECHNIQUE && surface_shader) {
    const String surface = SurfaceShader(fm.technique, true);
    copy->set_shader(ResourceLoader::get_singleton()->load(mesh.BehindCrowd() && surface == TWO_SIDED_METAL_SHADER ? BEHIND_CROWD_SHADER : surface));
    copy->set_shader_parameter("turns_back_normal", EndsWith(fm.technique, "_NC"));
    return copy;
  }
  if (two_sided) copy->set_shader_parameter("two_sided", true);
  if (added) copy->set_shader(ResourceLoader::get_singleton()->load(ADDED_GLOW_SHADER));
  return copy;
}

// Which models of a pack take a stadium's precomputed light, and where each of their vertices does; the texture's own normals.
struct LightPlaces {
  std::unordered_map<std::string, const std::vector<pes::Vec2>*> of;  // by pack member
  Ref<ImageTexture> normals;
};

Ref<ImageTexture> TextureOf(int width, int height, Image::Format format, const PackedByteArray& pixels) {
  const Ref<Image> image = Image::create_from_data(width, height, false, format, pixels);
  return image.is_valid() ? ImageTexture::create_from_image(image) : Ref<ImageTexture>();
}

// A mesh's vertex weights onto `bones` by name, for a skeleton that lists its bones in that order.
void AddSkin(const pes::Fmdl& m, const pes::FmdlMesh& mesh, const PackedStringArray& bones, Array* arrays) {
  std::vector<int> to;
  for (const auto b : mesh.boneGroup) to.push_back(size_t(b) < m.bones.size() ? std::max<int64_t>(bones.find(ToGd(m.bones[size_t(b)].name)), 0) : 0);
  PackedInt32Array joints;
  PackedFloat32Array weights;
  for (size_t v = 0; v < mesh.pos.size(); ++v) {
    const pes::Vec4& w = mesh.weights[v];
    for (const float x : {w.x, w.y, w.z, w.w}) weights.push_back(x);
    for (const auto local : mesh.joints[v]) joints.push_back(local < to.size() ? to[local] : 0);
  }
  (*arrays)[Mesh::ARRAY_BONES] = joints;
  (*arrays)[Mesh::ARRAY_WEIGHTS] = weights;
}

// pes_bill.gdshader's `board`: what kind of board a pack holds.
int BoardOf(const std::string& pack) { return pack.starts_with("ad_") ? 1 : pack.starts_with("tv_") ? 2 : 0; }

// Every fmdl of a pack (or only `want` when set) as one Node3D per fmdl, named
// after the fmdl and holding its meshes as MeshInstance3Ds, so a caller can
// place a stadium member by name and reuse the rest. With `bones` the weighted
// meshes are skinned to a skeleton of those bones.
Node3D* MeshMembers(StaticBuild& build, const pes::FpkArchive& fpk, std::span<const uint8_t> pack,
                    const std::string& name, const std::string& want = std::string(), const LightPlaces& light = {},
                    const PackedStringArray& bones = {}) {
  Node3D* root = memnew(Node3D);
  root->set_name(ToGd(name));
  std::string err;
  bool built = false;
  Dictionary schedule;  // a pack of hoardings: which picture hangs where
  std::string pictures;
  for (const auto& e : fpk.entries)
    if (EndsWith(e.path, "/bill_anime.json")) {
      schedule = JSON::parse_string(String::utf8(reinterpret_cast<const char*>(pack.data() + e.offset), int64_t(e.size)));
      const size_t slash = e.path.find_last_of('/'), folder = e.path.find_last_of('/', slash - 1) + 1;
      pictures = "Asset/model/bg/common/bill/" + e.path.substr(folder, slash - folder) + "/sourceimages/#windx11/";
    }
  for (const auto& e : fpk.entries) {
    if (!EndsWith(e.path, FMDL_EXT) || (!want.empty() && !EndsWith(e.path, want))) continue;
    auto m = pes::ParseFmdl(pack.subspan(e.offset, e.size), &err);
    if (!m) {
      UtilityFunctions::push_warning("PES model unreadable: ", ToGd(e.path), " (", ToGd(err), ")");
      continue;
    }
    std::vector<Ref<ShaderMaterial>> materials;
    for (const auto& fm : m->materials) {
      materials.push_back(build.Material(*m, fm));
      if (fm.technique == BILL_TECHNIQUE) materials.back()->set_shader_parameter("board", BoardOf(name));
    }
    LayPaintOnGrass(m->materials, materials);
    if (!schedule.is_empty())
      for (size_t i = 0; i < materials.size(); ++i)
        if (m->materials[i].technique == BILL_TECHNIQUE)
          build.HangPictures(materials[i], ToGd(e.path.substr(e.path.find_last_of('/') + 1)), schedule, pictures);
    size_t points = 0, lit = 0;
    for (const auto& mesh : m->meshes) points += mesh.pos.size();
    const auto places = light.of.find(e.path);
    const bool takes_light = places != light.of.end() && places->second->size() == points;
    if (takes_light)
      for (const auto& mat : materials) mat->set_shader_parameter("light_normal", light.normals);
    Node3D* group = memnew(Node3D);
    group->set_name(ToGd(e.path.substr(e.path.find_last_of('/') + 1)));
    group->set_meta("pes_member", ToGd(e.path));
    for (const auto& mesh : m->meshes) {
      const size_t first = lit;
      lit += mesh.pos.size();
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
      if (!bones.is_empty() && mesh.weights.size() == mesh.pos.size() && mesh.joints.size() == mesh.pos.size())
        AddSkin(*m, mesh, bones, &arrays);
      // PES's puddle decal reads its mask by the third texture space (pes3ddf_puddle_ggx_decal's TEXCOORD2).
      if (mesh.materialIndex >= 0 && mesh.materialIndex < int(m->materials.size()) && mesh.uv2.size() == mesh.pos.size() &&
          m->materials[mesh.materialIndex].technique == PUDDLE_TECHNIQUE) {
        PackedVector2Array third;
        for (const pes::Vec2& v : mesh.uv2) third.push_back(Vector2(v.x, v.y));
        arrays[Mesh::ARRAY_TEX_UV2] = third;
      }
      if (takes_light) {
        PackedVector2Array at;
        for (size_t i = first; i < lit; ++i) at.push_back(Vector2((*places->second)[i].x, (*places->second)[i].y));
        arrays[Mesh::ARRAY_TEX_UV2] = at;
      }
      uint64_t format = 0;
      if (mesh.materialIndex >= 0 && mesh.materialIndex < int(m->materials.size()) && mesh.uv1.size() == mesh.pos.size() &&
          ReadsSecondSpace(m->materials[mesh.materialIndex].technique)) {
        PackedFloat32Array spaces;  // the second in xy, the third (the _MaskUV techniques') in zw
        for (size_t i = 0; i < mesh.uv1.size(); ++i) {
          const pes::Vec2 third = i < mesh.uv2.size() ? mesh.uv2[i] : mesh.uv1[i];
          for (const float c : {mesh.uv1[i].x, mesh.uv1[i].y, third.x, third.y}) spaces.push_back(c);
        }
        arrays[Mesh::ARRAY_CUSTOM0] = spaces;
        format = uint64_t(Mesh::ARRAY_CUSTOM_RGBA_FLOAT) << Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT;
      }
      am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays, TypedArray<Array>(), Dictionary(), format);
      if (mesh.materialIndex >= 0 && mesh.materialIndex < int(materials.size()))
        am->surface_set_material(0, ForMesh(materials[mesh.materialIndex], m->materials[mesh.materialIndex], mesh));
      MeshInstance3D* mi = memnew(MeshInstance3D);
      mi->set_mesh(am);
      const bool shadowOnly = e.path.find("_ShadowModel") != std::string::npos;
      // Stands and roofs are one-sided and still stop the sun from behind (PES's stadium 21 frame).
      if (shadowOnly) mi->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_SHADOWS_ONLY);
      else mi->set_cast_shadows_setting(mesh.CastsShadow()
                                       ? GeometryInstance3D::SHADOW_CASTING_SETTING_DOUBLE_SIDED
                                       : GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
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

// The materials of a screen model that the stadium's fox2 binds to one of PES's screen pictures learn which, and are listed in `bound` for pes_screens.gd.
void BindScreens(Node3D* model, const std::vector<pes::ScreenMaterial>& screens, Array* bound) {
  const TypedArray<Node> meshes = model->find_children("*", "MeshInstance3D", true, false);
  for (int i = 0; i < meshes.size(); ++i) {
    const Ref<ShaderMaterial> mat = Object::cast_to<MeshInstance3D>(meshes[i])->get_mesh()->surface_get_material(0);
    if (mat.is_null()) continue;
    for (const pes::ScreenMaterial& s : screens)
      if (mat->get_name() == ToGd(s.material)) {
        mat->set_shader_parameter("screen", s.screen);
        if (!bound->has(mat)) bound->push_back(mat);
      }
  }
}

// Where the sun reaches the grass of an old stadium: its own picture of that, for the shadows of its parts.
struct OldSun {
  Vector3 to_sun;            // zero: no sun, and no shadows
  std::vector<Vector3> lit;  // places on the pitch it shines on
};

OldSun OldSunOf(const pes::PesVfs& vfs, int number, int weather, bool night) {
  constexpr float kAcross_m = 210, kDeep_m = 150;  // what the picture covers (field_day_g3's vertex program)
  constexpr float kLit = 0.5f;
  OldSun out;
  const pes::OldStadiumLight light = pes::LoadOldStadiumLight(vfs, number, weather, night);
  if (light.sun_colour.x + light.sun_colour.y + light.sun_colour.z <= 0) return out;
  out.to_sun = -Vector3(light.sun_travel.x, light.sun_travel.y, light.sun_travel.z).normalized();
  std::string err;
  const std::string path = pes::OldStadiumFolder(number) + "texture/" + pes::ConditionSuffix(night, weather) + "/st_shade.dds";
  const Ref<Image> shade = vfs.Exists(path) ? LoadPesPixels(vfs, path, &err) : Ref<Image>();
  if (shade.is_null()) return out;
  for (float x = -48; x <= 48; x += 16)
    for (float z = -30; z <= 30; z += 15)
      if (shade->get_pixel(int((x / kAcross_m + 0.5f) * shade->get_width()), int((z / kDeep_m + 0.5f) * shade->get_height())).a > kLit) out.lit.push_back({x, 0, z});
  return out;
}

// Whether a mesh stands between the sun and the grass the old game's sun shines on. In the old game such a one (the painted box round a stadium) throws
// no shadow: its shadows are a picture.
bool BlocksTheSun(const pes::FmdlMesh& mesh, const OldSun& sun) {
  constexpr size_t kOfTen = 2;  // so much of the lit places; a beam's shadow is less
  size_t blocked = 0;
  for (const Vector3& from : sun.lit)
    for (size_t i = 0; i + 2 < mesh.indices.size(); i += 3) {
      const auto at = [&](size_t k) { const pes::Vec3& p = mesh.pos[mesh.indices[i + k]]; return Vector3(p.x, p.y, p.z); };
      const Vector3 a = at(0), e1 = at(1) - a, e2 = at(2) - a, p = sun.to_sun.cross(e2), t = from - a, q = t.cross(e1);
      const real_t det = e1.dot(p);
      if (std::abs(det) < 1e-9) continue;
      const real_t u = t.dot(p) / det, v = sun.to_sun.dot(q) / det;
      if (u < 0 || v < 0 || u + v > 1 || e2.dot(q) / det <= 0) continue;
      ++blocked;
      break;
    }
  return blocked * 10 > sun.lit.size() * kOfTen;
}

// A part of an old stadium: its .model with the .mtl its stadium's list names, in the form MeshMembers gives a pack's.
Node3D* MeshOldPart(StaticBuild& build, const pes::PesVfs& vfs, const pes::PlacedModel& part, const OldSun& sun) {
  std::string err;
  const auto model = vfs.Read(part.member, &err), mtl = vfs.Read(part.mtl, &err);
  auto m = model && mtl ? pes::ParseOldModel(*model, *mtl, {}, &err) : std::nullopt;
  if (!m) {
    UtilityFunctions::push_warning("old stadium's part unreadable: ", ToGd(part.member), " (", ToGd(err), ")");
    return nullptr;
  }
  const std::string folder = part.mtl.substr(0, part.mtl.find_last_of('/') + 1);
  for (pes::FmdlTexture& t : m->textures) {
    const std::string path = pes::OldPath(t.directory + t.filename, folder);
    const size_t name = path.find_last_of('/') + 1;
    t.directory = path.substr(0, name), t.filename = path.substr(name);
  }
  std::vector<Ref<ShaderMaterial>> materials;
  for (pes::FmdlMaterial& fm : m->materials) {
    const bool is_screen = std::ranges::find(part.screens, fm.name, &pes::ScreenMaterial::material) != part.screens.end();
    if (is_screen) fm.technique = BILL_TECHNIQUE, fm.textures.clear();
    materials.push_back(build.Material(*m, fm));
    if (is_screen) materials.back()->set_shader_parameter("board", BoardOf("tv_"));
  }
  if (part.className == pes::kOldPitchClass) {  // the grass's height is 0, whatever the design's
    constexpr float kLines_m = 0.02f;  // its lines may lie a little higher
    float top = 0;
    for (const pes::FmdlMesh& mesh : m->meshes)
      for (const pes::Vec3& p : mesh.pos) top = std::max(top, p.y);
    if (top > kLines_m)
      for (pes::FmdlMesh& mesh : m->meshes)
        for (pes::Vec3& p : mesh.pos) p.y -= top;
  }
  const bool is_sky = part.member.find("/bg/sky/") != std::string::npos;
  Node3D* group = memnew(Node3D);
  group->set_name(ToGd(part.member.substr(part.member.find_last_of('/') + 1)));
  for (const pes::FmdlMesh& mesh : m->meshes) {
    if (mesh.indices.empty() || mesh.materialIndex < 0 || mesh.materialIndex >= int(materials.size())) continue;
    Ref<ArrayMesh> am;
    am.instantiate();
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, FmdlSurfaceArrays(mesh));
    am->surface_set_material(0, ForMesh(materials[mesh.materialIndex], m->materials[mesh.materialIndex], mesh));
    MeshInstance3D* mi = memnew(MeshInstance3D);
    mi->set_mesh(am);
    const bool is_painted = m->materials[mesh.materialIndex].technique == "fox3DFW_ConstantSRGB_NDR";  // a backdrop
    const bool casts = mesh.CastsShadow() && !is_sky && !is_painted && sun.to_sun != Vector3() && !BlocksTheSun(mesh, sun);
    mi->set_cast_shadows_setting(casts ? GeometryInstance3D::SHADOW_CASTING_SETTING_DOUBLE_SIDED : GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    group->add_child(mi);
  }
  return group;
}

// The film of a pack of hoardings on every mesh that shows one.
void PlayFilm(const Ref<PesLibrary>& library, const pes::PlacedModel& model, int weather, bool night, Node3D* placed) {
  PesBoardFilm* film = nullptr;
  const TypedArray<Node> meshes = placed->find_children("*", "MeshInstance3D", true, false);
  for (int i = 0; i < meshes.size(); ++i) {
    MeshInstance3D* mesh = Object::cast_to<MeshInstance3D>(meshes[i]);
    const Ref<ShaderMaterial> mat = mesh->get_mesh()->surface_get_material(0);
    if (mat.is_null() || mat->get_shader()->get_path() != FILM_SHADER) continue;
    if (!film) {
      const std::string set = model.fpk.substr(model.fpk.find_last_of('/') + 1);
      const std::string path = pes::HoardingFilm(library->vfs(), set.substr(0, set.find('.')), weather, night);
      if (path.empty()) return;
      film = memnew(PesBoardFilm);
      if (film->open(library, ToGd(path)) != OK) return memdelete(film);
      placed->add_child(film);
    }
    film->show_on(mesh);
  }
}

}  // namespace

// Node.duplicate() of a model, without the list of properties it asks a MeshInstance3D for, which the renderer answers to a thread only once
// a picture.
Node3D* CopyModel(const Node3D* model) {
  Node3D* copy = nullptr;
  if (const auto* mesh = Object::cast_to<MeshInstance3D>(model)) {
    MeshInstance3D* instance = memnew(MeshInstance3D);
    instance->set_mesh(mesh->get_mesh());
    instance->set_cast_shadows_setting(mesh->get_cast_shadows_setting());
    copy = instance;
  } else {
    copy = memnew(Node3D);
  }
  copy->set_name(model->get_name());
  if (model->has_meta("pes_member")) copy->set_meta("pes_member", model->get_meta("pes_member"));
  for (int i = 0; i < model->get_child_count(); ++i) copy->add_child(CopyModel(Object::cast_to<Node3D>(model->get_child(i))));
  return copy;
}

void PesModelBuilder::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build_moved", "library", "fpk_path", "skeleton_path"), &PesModelBuilder::build_moved);
  ClassDB::bind_method(D_METHOD("build_model", "library", "fpk_path", "member", "bones"), &PesModelBuilder::build_model, DEFVAL(PackedStringArray()));
  ClassDB::bind_method(D_METHOD("build_stadium", "library", "stadium_id", "weather", "night", "home_team"), &PesModelBuilder::build_stadium, DEFVAL(-1));
  ClassDB::bind_method(D_METHOD("has_own_light", "stadium"), &PesModelBuilder::has_own_light);
  ClassDB::bind_method(D_METHOD("know_shader", "shader"), &PesModelBuilder::know_shader);
  ClassDB::bind_method(D_METHOD("light_stadium", "stadium", "file"), &PesModelBuilder::light_stadium);
}

Node3D* PesModelBuilder::build_model(const Ref<PesLibrary>& library, const String& fpk_path, const String& member,
                                     const PackedStringArray& bones) const {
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
  return MeshMembers(build, *fpk, *pack, packPath.substr(packPath.find_last_of('/') + 1), want, {}, bones);
}

Node3D* PesModelBuilder::build_moved(const Ref<PesLibrary>& library, const String& fpk_path, const String& skeleton_path) const {
  if (library.is_null()) return nullptr;
  std::string err;
  const auto ask = library->vfs().Read(FromGd(skeleton_path), &err), pack = library->vfs().Read(FromGd(fpk_path), &err);
  const auto names = ask ? pes::ParseAsk(*ask, &err) : std::nullopt;
  const auto fpk = pack ? pes::FpkArchive::Parse(*pack, &err) : std::nullopt;
  if (!names || !fpk) return nullptr;
  std::vector<pes::SklBone> skl;
  for (const auto& e : fpk->entries)
    if (e.path.ends_with(".skl")) skl = pes::ParseSkl(std::span(*pack).subspan(e.offset, e.size), &err).value_or(skl);
  PackedStringArray bones;
  for (const pes::AskBone& b : *names) bones.push_back(ToGd(b.name));
  Node3D* models = build_model(library, fpk_path, "", bones);
  if (!models) return nullptr;
  Skeleton3D* skeleton = memnew(Skeleton3D);
  skeleton->set_name("Pose");
  for (int64_t i = 0; i < bones.size(); ++i) skeleton->add_bone("b" + String::num_int64(i));
  const Ref<Skin> skin = SkinOntoPose(*names, skl);
  const TypedArray<Node> meshes = models->find_children("*", "MeshInstance3D", true, false);
  for (int64_t i = 0; i < meshes.size(); ++i) {
    MeshInstance3D* mesh = Object::cast_to<MeshInstance3D>(meshes[i]);
    mesh->set_skin(skin);
    mesh->set_skeleton_path(NodePath("../../../Pose"));  // out of its fmdl's node and the pack's
  }
  Node3D* root = memnew(Node3D);
  root->add_child(skeleton);
  root->add_child(models);
  return root;
}

Node3D* PesModelBuilder::build_stadium(const Ref<PesLibrary>& library, int stadium_id, int weather, bool night, int home_team) const {
  if (library.is_null()) return nullptr;
  std::string err;
  const auto models = pes::LoadStadiumScene(library->vfs(), stadium_id, weather, night, &err, home_team);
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
  std::vector<Node3D*> packs;  // what those are children of: in no tree, so freed here
  const auto precomputed = library->vfs().OldStadium() ? std::nullopt : pes::LoadStadiumLight(library->vfs(), stadium_id);
  StaticBuild old_build(library->vfs());
  const OldSun old_sun = library->vfs().OldStadium() ? OldSunOf(library->vfs(), library->vfs().OldStadium(), weather, night) : OldSun();
  LightPlaces light;
  if (precomputed) {
    PackedByteArray normals;
    normals.resize(int64_t(precomputed->normals.size()));
    std::copy(precomputed->normals.begin(), precomputed->normals.end(), normals.ptrw());
    light.normals = TextureOf(precomputed->width, precomputed->height, Image::FORMAT_RGBA8, normals);
    for (const auto& m : *models)
      if (const auto it = precomputed->places.find(m.guid); it != precomputed->places.end()) light.of[m.member] = &it->second;
  }
  if (light.normals.is_valid()) root->set_meta("pes_light_normal", light.normals);
  Array screens;
  for (const auto& m : *models) {
    // A MobCharacterModel carries sklFile (docs/re/pes-re-fox2-format.md 191):
    // the cornerflag rig is a skinned model PES positions at runtime, so its
    // fox2 identity transform is not where PES draws it. Placing it at the
    // identity puts a flag pole on the centre spot, which PES never draws, so
    // the class is skipped. Where PES draws it (the staff package) is an open
    // RE item: docs/re/pes-re-fox2-stadium.md 4.2, pes-re-stadium-camera.md.
    if (m.className == "MobCharacterModel") continue;
    auto it = meshed.find(m.member);
    if (it == meshed.end() && !m.mtl.empty()) {
      Node3D* part = MeshOldPart(old_build, library->vfs(), m, old_sun);
      if (part) packs.push_back(part);
      it = meshed.emplace(m.member, part).first;
    } else if (it == meshed.end()) {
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
          group = MeshMembers(build, *fpk, *pack, m.fpk.substr(m.fpk.find_last_of('/') + 1), {}, light);
          if (group != nullptr) packs.push_back(group);
          if (group != nullptr)
            for (int i = 0; i < group->get_child_count(); ++i) {
              Node3D* c = Object::cast_to<Node3D>(group->get_child(i));
              if (c->has_meta("pes_member")) meshed[FromGd(c->get_meta("pes_member"))] = c;
            }
        }
      }
      it = meshed.emplace(m.member, group).first;
    }
    if (it->second != nullptr && !m.screens.empty()) BindScreens(it->second, m.screens, &screens);
    Node3D* placed = memnew(Node3D);
    if (it->second != nullptr) placed->add_child(CopyModel(it->second));
    // The fox2 TransformEntity is the model's whole placement in Fox space,
    // which is Godot's space: scale, then the (x,y,z,w) rotation, then the
    // translation, composed as translation * rotation * scale.
    const pes::Transform& t = m.transform;
    const Quaternion q(t.rotation.x, t.rotation.y, t.rotation.z, t.rotation.w);
    Basis b(Basis(q).scaled(Vector3(t.scale.x, t.scale.y, t.scale.z)));
    placed->set_transform(Transform3D(b, Vector3(t.translation.x, t.translation.y, t.translation.z)));
    placed->set_meta("pes_class", ToGd(m.className));
    placed->set_meta("pes_member", ToGd(m.member));
    if (m.className.ends_with("StadiumModel") || m.className == "BillModel") placed->set_meta("pes_stand", Vector2i(int(m.kind), int(m.direction)));  // PesMatch::stand_shown
    placed->set_meta("pes_rotation_y", q.get_euler(EULER_ORDER_YXZ).y);
    if (m.className == "BillModel") PlayFilm(library, m, weather, night, placed);
    root->add_child(placed);
  }
  for (Node3D* pack : packs) memdelete(pack);  // every placement has its own copy
  if (!screens.is_empty()) root->set_meta("pes_screens", screens);
  return root;
}

void PesModelBuilder::know_shader(const Ref<Shader>& shader) const { KnowShader(shader); }

bool PesModelBuilder::has_own_light(Node* stadium) const { return stadium->has_meta("pes_light_normal"); }

// The file `pes_match --stadium-light` writes (StadiumLightFile in apps/pes_match_light.hpp). From then on every stand with a place on the light
// takes it, and everything else the probes', instead of the open sky. No file, or an empty one: the open sky again.
bool PesModelBuilder::light_stadium(Node* stadium, const PackedByteArray& file) const {
  constexpr int64_t kHead = 16, kGrid = 64, kGridDepth = kGrid * 7, kAtlas = 96;
  constexpr uint32_t kMark = 0x314C5350;  // "PSL1"
  RenderingServer* server = RenderingServer::get_singleton();
  server->global_shader_parameter_set("pes_probe_cell", 0.0f);
  if (file.size() < kHead || file.decode_u32(0) != kMark) return false;
  const int width = int(file.decode_u32(4)), height = int(file.decode_u32(8));
  const double cell_m = file.decode_float(12);
  const int64_t map = int64_t(width) * height * 4, grid = kGrid * kGrid * kGridDepth * 4, atlas = kAtlas * kAtlas * kAtlas * 8;
  if (file.size() != kHead + 2 * map + grid + 3 * atlas) return false;
  // R11G11B10F: unsigned halves with fewer digits, 6, 6 and 5 of 10.
  PackedByteArray halves;
  halves.resize(2 * map);
  for (int64_t i = 0; i < map / 4; ++i) {
    const uint32_t v = file.decode_u32(kHead + 4 * i);
    constexpr uint16_t kOne = 0x3C00;
    const uint16_t texel[4] = {uint16_t((v & 0x7FF) << 4), uint16_t((v >> 11 & 0x7FF) << 4), uint16_t((v >> 22) << 5), kOne};
    std::memcpy(halves.ptrw() + 8 * i, texel, sizeof texel);
  }
  const Ref<ImageTexture> light = TextureOf(width, height, Image::FORMAT_RGBAH, halves),
                          from = TextureOf(width, height, Image::FORMAT_RGBA8, file.slice(kHead + map, kHead + 2 * map));
  const TypedArray<Node> meshes = stadium->find_children("*", "MeshInstance3D", true, false);
  for (int64_t i = 0; i < meshes.size(); ++i) {
    const Ref<Mesh> mesh = Object::cast_to<MeshInstance3D>(meshes[i])->get_mesh();
    const Ref<ShaderMaterial> mat = mesh.is_valid() ? Ref<ShaderMaterial>(mesh->surface_get_material(0)) : Ref<ShaderMaterial>();
    if (mat.is_null() || mat->get_shader_parameter("light_normal").get_type() == Variant::NIL) continue;
    mat->set_shader_parameter("light_map", light);
    mat->set_shader_parameter("light_direction", from);
    mat->set_shader_parameter("has_light_map", true);
  }
  if (cell_m <= 0) return true;
  const auto upload = [&](const char* name, int64_t size, int64_t depth, Image::Format format, int64_t at, int64_t bytes) {
    TypedArray<Image> slices;
    for (int64_t z = 0; z < depth; ++z)
      slices.push_back(Image::create_from_data(int(size), int(size), false, format, file.slice(at + z * bytes / depth, at + (z + 1) * bytes / depth)));
    Ref<ImageTexture3D> texture;
    texture.instantiate();
    if (texture->create(format, int(size), int(size), int(depth), false, slices) == OK) server->global_shader_parameter_set(name, texture);
  };
  int64_t at = kHead + 2 * map;
  upload("pes_probe_grid", kGrid, kGridDepth, Image::FORMAT_RGBA8, at, grid), at += grid;
  for (const char* name : {"pes_probe_r", "pes_probe_g", "pes_probe_b"}) upload(name, kAtlas, kAtlas, Image::FORMAT_RGBAH, at, atlas), at += atlas;
  server->global_shader_parameter_set("pes_probe_cell", cell_m);
  return true;
}

}  // namespace godot
