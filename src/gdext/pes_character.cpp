#include "gdext/pes_character.hpp"
#include "gdext/pes_mesh.hpp"
#include "gdext/pes_shadow_body.hpp"

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/cubemap.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/classes/skin.hpp>
#include <godot_cpp/classes/standard_material3d.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cstring>
#include <set>
#include <unordered_map>
#include <unordered_set>

#include "gdext/pes_marking.hpp"
#include "gdext/pes_texture.hpp"
#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/old_model/old_model.hpp"
#include "pes/pack_rules.hpp"
#include "pes/skl.hpp"
#include "pes/uniform.hpp"
#include "pes/uniform_old.hpp"

namespace godot {
namespace {

using pes::TextureStem;

// Fox names shaders after their BRDF; "Constant" is the unlit one (the flat
// look of the 4cc anime models), so it renders unshaded.
constexpr const char* FOX_UNLIT_SHADER_MARK = "constant";
// The kit slot wears the team's uniform at run time; kits are the next plan.
const Color kKitPlaceholderAlbedo(0.5f, 0.5f, 0.5f);
constexpr float kAlphaScissorThreshold = 0.5f;
// Fox material names, as bound by the running game (pes-kit-assembly.md 7.2).
constexpr const char* UNIFORM_MATERIAL_PREFIX = "uni_";
constexpr const char* ARM_MATERIAL = "arm_mat";
constexpr const char* KIT_TEXTURE_DIR = "Asset/model/character/uniform/texture/#windx11/";
// In an older install (PES 14 to 17): its kit textures, and the eyes and mouth every face shares.
constexpr const char* OLD_KIT_TEXTURES = "model/character/uniform/texture/";
constexpr const char* OLD_COMMON_FACE = "model/character/face/common/";
constexpr const char* FACE_ARM_SKIN = "arm_bsm.ftex";  // a face folder's own arm skin
constexpr const char* THIGH_MATERIAL = "thigh_mat";
// The lids' shade on the eyeball: unlit, under the exposure like the lit scene, blended by its alpha (pes-re-shaders.md 3.10). ponytail: PES
// lightens it to 0.64 at closing lids (vertex colour, which the fmdl reader skips); matters when the eyelids move.
constexpr const char* EYE_SHADE_TECHNIQUE = "pes3DFW_EyeOcclusion";
constexpr const char* COLLAR_SHADE_TECHNIQUE = "pes3DDC_Adjust";  // a face pack's collar_ao: the collar's shade on the neck
constexpr const char* COLLAR_SHADE_TEXTURE = "Asset/model/character/uniform/nocloth/#windx11/collar_%03d_alp.ftex";  // 0x141960A70
constexpr const char* SOCKS_MATERIAL = "uni_socks";
constexpr const char* PANTS_MATERIAL_PREFIX = "uni_pants";
constexpr const char* SLEEVE_MATERIAL = "uni_sleeve";  // badges, not markings
constexpr const char* SLEEVE_INNER_MATERIAL = "uni_sleeve_inner";  // pes3DDF_SleeveInner_NrmUV_NC, no weave
constexpr const char* REFEREE_SLEEVE_MATERIAL = "uni_referee_sleeve";
constexpr const char* COMMON_TEXTURE_DIR = "Asset/model/character/common/sourceimages/#windx11/";
constexpr const char* FACE_TECHNIQUE = "pes3DDF_Skin_Face";
constexpr const char* BOOTS_TECHNIQUE = "pes3DDF_Boots";
constexpr const char* CUBE_ROLE = "CubeMap_Tex_LIN";
// A man without a face pack: PES's common head and neck, the hairstyle pack and pictures of his record (docs/re/pes-re-face.md 8).
constexpr const char* MONTAGE_TECHNIQUE = "pes3DDF_Skin_Montage";
constexpr const char* EDIT_HEAD = "/common/facial.fmdl";
constexpr const char* EDIT_NECK = "/common/neck.fmdl";
constexpr const char* EDIT_HAIR_DIR = "Asset/model/character/face/edithair/";
constexpr const char* FACE_MONTAGE_DIR = "Asset/model/character/face/montage/";
constexpr const char* FACE_SKIN_DIR = "Asset/model/character/face/montage/face_skin/#windx11/";
constexpr const char* FACE_COMMON_DIR = "Asset/model/character/face/common/#windx11/";
constexpr const char* HAIR_SHADER = "res://shaders/pes_hair.gdshader";
constexpr const char* HAIR_BLEND_SHADER = "res://shaders/pes_hair_blend.gdshader";  // its second pass
constexpr const char* BLIN_TECHNIQUE = "fox3DDF_Blin";  // boots packs name such parts like the kit's own ("uni_pants")
constexpr const char* UNIFORM_SHADER = "res://shaders/pes_uniform.gdshader";
constexpr const char* BASE_ROLE = "Base_Tex_SRGB";
constexpr const char* SPECULAR_ROLE = "SpecularMap_Tex_LIN";
constexpr const char* NORMAL_ROLE = "NormalMap_Tex_NRM";
constexpr const char* SKIN_TECHNIQUE = "pes3DDF_Skin";
constexpr const char* COPY_TECHNIQUE = "fox3DDF_Blin_Fuzzblock";
constexpr const char* LINEAR_BASE_ROLE = "Base_Tex_LIN";  // the *_Constant_NDR techniques: not decoded
constexpr const char* KIT_PLACEHOLDER = "dummy_kit";      // a whole body's Suit (boots pack) wears the team's kit atlas
constexpr const char* CONSTANT_SHADER = "res://shaders/pes_constant.gdshader";
constexpr const char* CONSTANT_BLEND_SHADER = "res://shaders/pes_constant_blend.gdshader";
// The cloth presets PES writes over the fmdl's (0x141A87F50) for a kit whose fabric number is 0.
// ponytail: that number ([unit+0xcc]) is not read, so every kit has these; the others differ by at most 0.016 in F0
// and in the wrap weight of the pants.
constexpr int SHIRT_PRESET = 150, PANTS_PRESET = 157, SOCKS_PRESET = 147;
constexpr const char* TEXTURE_EXT = ".ftex";
constexpr const char* KIT_SRM_SUFFIX = "_srm.ftex";
// The officials' props (pes-re-officials-ball.md 3.5), members of common_package.fpk.
constexpr const char* FACE_DIFF = "/face_diff.bin";
constexpr const char* FACE_SKELETON = "/common/face.skl";
constexpr const char* COMMON_EYES = "eye_new";
constexpr const char* COMMON_MOUTH = "mouth";
constexpr const char* OWN_MOUTH = "oral";  // a face pack's, in place of the common one (0x141A7B020)
constexpr const char* WATCH_PROP = "/common/referee_prop.fmdl";
// What the referee takes in hand, shown when PES says so (MatchFrame::referee_props, in its order).
constexpr const char* REFEREE_PROPS[] = {"card_yellow", "card_red", "note_yellow", "note_red", "pen", "whistle_mouth", "whistle_hand"};
constexpr const char* FLAG_PROP = "/referee_flag/scenes/referee_flag.fmdl";
constexpr const char* FLAG_BONE = "sk_hand_l";
constexpr const char* STATIC_BONE = "static";  // the render skeleton's root: at the man's feet, never animated
constexpr int MAX_INFLUENCES = 4;  // PES and Godot both skin with four

std::string Lower(std::string s) {
  for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

bool EndsWith(const std::string& s, const std::string& tail) {
  return s.size() >= tail.size() && s.compare(s.size() - tail.size(), tail.size(), tail) == 0;
}


struct CachedTexture {
  Ref<ImageTexture> gpu;
  std::string path;
  bool hasAlpha = false;
  int maxAlpha = 0;
};

// A mesh whose technique has no shader of ours is drawn as Godot's standard material: said once per technique, not silently.
void WarnOfStandIn(const std::string& technique) {
  static std::set<std::string> said;
  if (said.insert(technique).second)
    UtilityFunctions::push_warning("PES technique without a shader, drawn as Blin: ", ToGd(technique));
}

// FaceOnly: a face pack alone, cleaned with GF's 4cc pack rules (hiders,
// effect textures, grey kit slot). Player: the parts PES selects, drawn as PES
// draws them, with the kit atlas on the uniform.
enum class Mode { FaceOnly, Player };

class Build {
 public:
  Build(const pes::PesVfs& vfs, const pesrig::Rig& rig, const pes::AppearanceTable& appearances, int faceId, Mode mode,
        std::string faceFolder = {})
      : vfs_(vfs), rig_(rig), appearances_(appearances), faceId_(faceId), mode_(mode),
        faceFolder_(faceFolder.empty() ? pes::PlayerFaceFolder(faceId) : std::move(faceFolder)), resolver_(vfs, faceFolder_) {}

  Node3D* RunFace();
  // What a man without a face pack is built from; false where PES's rule names no hair the install ships.
  bool UseEditFace(const pes::HairNames* names);
  Node3D* RunPlayer(int teamId, int kitIndex, bool goalkeeper);
  // His kit, face, boots and gloves from an older install. `pose`: PES 2021's rest pose; `worn`: whose face folder he wears.
  void UseOlder(const pes::OldInstall& older, std::span<const pes::SklBone> pose, int worn) { older_ = &older, pose_ = pose, worn_ = worn; }
  Node3D* RunOlderPlayer(int teamId, int kitIndex, bool goalkeeper);
  Node3D* RunOfficial(const std::string& kitConfig, bool assistant);
  void SetMarkings(int number, std::string name, const MarkingFonts* fonts) {
    number_ = number, name_ = std::move(name), fonts_ = fonts;
  }
  void SetCaptain(bool captain) { captain_ = captain; }

 private:
  void Begin();
  bool AddPack(const std::string& packPath);
  // onHand: a prop with a skeleton of its own; every vertex follows bind 0 of `skin`.
  void AddModel(std::span<const uint8_t> blob, const std::string& entryPath, const Ref<Skin>& skin, bool onHand = false);
  void AddMeshes(const pes::Fmdl& model, const std::string& entryPath, const Ref<Skin>& skin, bool onHand);
  // A part of an older install's man; `skin` for skin that names no picture of its own.
  void AddOlderPart(const pes::OldPart& part, const pes::OldSkin& skin);
  pes::PlayerLook Look() const;
  void ComposeMarkings(const pes::KitConfig& kit, const KitTextures& textures);
  // Where a texture lies: the older install's archives, else PES 2021's.
  const pes::PesVfs& Source(const std::string& path) const { return older_ && older_->vfs().Exists(path) ? older_->vfs() : vfs_; }
  std::optional<pes::UniformTable> LoadUniformTable();
  Node3D* Assemble(const pes::KitConfig& kit, const pes::PlayerLook& look);
  bool LoadCommonPackage();
  void AddCommonModel(const std::string& suffix, const Ref<Skin>& skin, bool onHand = false);
  Ref<Skin> HandPropSkin(const char* bone);
  Node3D* Finish();
  const CachedTexture* LoadTexture(const pes::FmdlTexture& t);
  const CachedTexture* LoadTexturePath(const std::string& path);
  Ref<Material> MakeMaterial(const pes::Fmdl& m, int index, bool kitSlot, uint8_t alphaFlags);
  // `alphaFlags`: an older install's, whose technique does not say whether the cloth has two sides.
  Ref<Material> MakeUniformMaterial(const pes::Fmdl& m, const pes::FmdlMaterial& fm, uint8_t alphaFlags);
  Ref<Material> MakeTechniqueMaterial(const pes::Fmdl& m, const pes::FmdlMaterial& fm, const std::string& baseOverride, uint8_t alphaFlags);
  Ref<Texture> LayeredTexture(const std::string& path);
  Ref<Material> MakeCollarShade();
  bool FacesSampleOpaque(const pes::FmdlMesh& mesh, const CachedTexture& tex) const;
  Array SkinnedSurface(const pes::FmdlMesh& mesh, const std::vector<int>& jointOfBone, int* unbound);

  const pes::PesVfs& vfs_;
  const pesrig::Rig& rig_;
  const pes::AppearanceTable& appearances_;
  const pes::OldInstall* older_ = nullptr;
  std::span<const pes::SklBone> pose_;
  int worn_ = 0;
  int faceId_;
  Mode mode_;
  std::string faceFolder_;
  std::optional<std::vector<uint8_t>> common_;  // common_package.fpk
  std::optional<pes::FpkArchive> commonFpk_;
  pes::TextureResolver resolver_;
  std::unordered_map<std::string, std::optional<CachedTexture>> textures_;  // by VFS path
  std::unordered_map<std::string, std::string> resolved_;             // fmdl reference -> VFS path
  int unresolved_ = 0;
  std::string kitAtlasPath_, armSkinPath_, thighSkinPath_, collarShadePath_;  // Player mode overrides
  int kitPattern_ = 0;
  std::optional<pes::EditFace> editFace_;
  // The pictures PES hands an edit face's materials, which name none of their own.
  void DressEditFace(ShaderMaterial* mat, const pes::FmdlMaterial& fm);
  bool wholeBody_ = false;  // RunPlayer: the player's body is a whole body from its boots pack
  int number_ = -1;
  bool captain_ = false;
  std::string name_;
  const MarkingFonts* fonts_ = nullptr;
  std::optional<pes::KitConfig> kit_;
  Ref<Texture> marking_, legNumber_;  // per-player composed textures
  float nameWidthSum_ = 0;
  std::unordered_map<std::string, Ref<Texture>> layered_;  // shader textures by VFS path
  Node3D* root_ = nullptr;
  Skeleton3D* skeleton_ = nullptr;
  std::optional<pes::FaceDiff> faceDiff_;
  std::vector<pes::SklBone> faceSkeleton_;
  bool ownMouth_ = false;  // the face pack brings one
  Ref<Skin> skin_;      // parts authored on the render pose (body.skl): aligned by W
  Ref<Skin> animSkin_;  // parts authored on the anim pose (some boots.skl): no alignment
  std::unordered_set<std::string> packBones_;  // the skeleton of the pack being added; empty when it brings none
  ShadowBody shadowBody_;
  int kept_ = 0, dropped_ = 0, unbound_ = 0;
};

bool SamePoints(const pes::FmdlMesh& a, const pes::FmdlMesh& b) {
  return std::equal(a.pos.begin(), a.pos.end(), b.pos.begin(), b.pos.end(), [](const pes::Vec3& p, const pes::Vec3& q) { return p.x == q.x && p.y == q.y && p.z == q.z; });
}

// Packs with heads of their own hide PES's eyes and mouth by a face record that puts them metres below the feet. On the head's bone they would swing out
// of the ground whenever the man bends, and throw their shadows there.
bool LiesUnderground(const pes::FmdlMesh& mesh) {
  constexpr float kBelowTheSoles_m = -1.0f;
  return !mesh.pos.empty() && std::all_of(mesh.pos.begin(), mesh.pos.end(), [](const pes::Vec3& p) { return p.y < kBelowTheSoles_m; });
}

// Packs lay a copy over a part, in a technique that PES draws a hair further away: behind the part, so it is seen only where there is no such part.
bool IsHiddenCopy(const pes::Fmdl& model, size_t copy) {
  for (const auto& part : model.meshes) {
    if (part.materialIndex < 0 || part.materialIndex >= int(model.materials.size())) continue;
    if (model.materials[part.materialIndex].technique != COPY_TECHNIQUE && SamePoints(part, model.meshes[copy])) return true;
  }
  return false;
}

// What a part shows whose colour picture is not in the install.
Ref<Texture> MissingPicture() {
  constexpr float MISSING_GREY = 0.5f;  // provisional: seen on real PES's pitch (73211's dog, stadium 54 at night), not read from its code
  Ref<Image> grey = Image::create_empty(1, 1, false, Image::FORMAT_RGB8);
  grey->fill(Color(MISSING_GREY, MISSING_GREY, MISSING_GREY));
  return ImageTexture::create_from_image(grey);
}

const CachedTexture* Build::LoadTexture(const pes::FmdlTexture& t) {
  const std::string key = Lower(t.directory + t.filename);
  auto it = resolved_.find(key);
  if (it == resolved_.end()) {
    it = resolved_.emplace(key, resolver_.Resolve(t)).first;
    if (it->second.empty()) {
      UtilityFunctions::push_warning("PES texture not found: ", ToGd(t.directory + t.filename));
      ++unresolved_;
    }
  }
  return it->second.empty() ? nullptr : LoadTexturePath(it->second);
}

// Cached by VFS path; the GPU texture is named after it.
const CachedTexture* Build::LoadTexturePath(const std::string& path) {
  auto it = textures_.find(path);
  if (it != textures_.end()) return it->second ? &*it->second : nullptr;
  auto& slot = textures_[path];
  std::string err;
  const PesPicture picture = LoadPesPicture(Source(path), path, &err);
  if (picture.gpu.is_null()) {
    UtilityFunctions::push_warning("PES texture unreadable: ", ToGd(path), " (", ToGd(err), ")");
    ++unresolved_;
    return nullptr;
  }
  constexpr int OPAQUE = 255;
  CachedTexture tex{picture.gpu, path, picture.minAlpha < OPAQUE, picture.maxAlpha};
  slot = std::move(tex);
  return &*slot;
}

// Face-centroid UVs decide, as in GF's mesh_faces_sample_opaque.
bool Build::FacesSampleOpaque(const pes::FmdlMesh& mesh, const CachedTexture& tex) const {
  if (mesh.uv0.size() != mesh.pos.size()) return true;
  std::string err;
  const Ref<Image> rgba = LoadPesPixels(Source(tex.path), tex.path, &err);
  if (rgba.is_null()) return true;
  const int w = rgba->get_width(), h = rgba->get_height();
  const PackedByteArray px = rgba->get_data();
  for (size_t f = 0; f + 2 < mesh.indices.size(); f += 3) {
    float u = 0, v = 0;
    for (int k = 0; k < 3; ++k) u += mesh.uv0[mesh.indices[f + k]].x / 3, v += mesh.uv0[mesh.indices[f + k]].y / 3;
    const int x = std::clamp(int(u * (w - 1)), 0, w - 1), y = std::clamp(int(v * (h - 1)), 0, h - 1);
    if (px[(int64_t(y) * w + x) * 4 + 3] != 0) return true;
  }
  return false;
}

Ref<Material> Build::MakeMaterial(const pes::Fmdl& m, int index, bool kitSlot, uint8_t alphaFlags) {
  Ref<StandardMaterial3D> mat;
  mat.instantiate();
  if (index < 0 || index >= int(m.materials.size())) return mat;
  const auto& fm = m.materials[index];
  mat->set_name(ToGd(fm.name));
  const bool eyeShade = fm.technique == EYE_SHADE_TECHNIQUE;
  if (eyeShade || Lower(fm.shader).find(FOX_UNLIT_SHADER_MARK) != std::string::npos)
    mat->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
  if (kitSlot) {
    mat->set_albedo(kKitPlaceholderAlbedo);
    return mat;
  }
  if (fm.technique.starts_with(COLLAR_SHADE_TECHNIQUE)) return MakeCollarShade();
  // Player mode, as bound live: the engine binds the uniform's kit maps at run
  // time (the fmdl carries only Pattern_Tex_LIN), and a face folder's arm_bsm
  // replaces the arm skin. Arm and thigh fmdls carry a dummy Base or none; the
  // engine binds the skin, opaque (arm_mat.001 on hand_r is the same material).
  // Sleeves are not weave cloth: the sleeve inner is NrmUV, and the referee's sleeve
  // keeps its fmdl values (pes-re-uniform-params.md 4, skip list).
  const bool weaveCloth = !fm.name.starts_with(SLEEVE_INNER_MATERIAL) && !fm.name.starts_with(REFEREE_SLEEVE_MATERIAL);
  if (mode_ == Mode::Player && fm.name.starts_with(UNIFORM_MATERIAL_PREFIX) && !fm.technique.starts_with(BLIN_TECHNIQUE) && weaveCloth) return MakeUniformMaterial(m, fm, alphaFlags);
  std::string skin;
  if (mode_ == Mode::Player && fm.name.starts_with(ARM_MATERIAL)) skin = armSkinPath_;
  else if (mode_ == Mode::Player && fm.name.starts_with(THIGH_MATERIAL)) skin = thighSkinPath_;
  // A pack whose arm_mat names a texture of its own keeps it: the officials' live gloves bind theirs, not the arm skin.
  for (const auto& [role, ti] : fm.textures)
    if (role == BASE_ROLE && ti >= 0 && ti < int(m.textures.size()) && !pes::IsPlaceholderTexture(Lower(TextureStem(m.textures[ti].filename))))
      skin.clear();
  for (const auto& [role, ti] : fm.textures)
    if (wholeBody_ && role == BASE_ROLE && ti >= 0 && ti < int(m.textures.size()) && Lower(TextureStem(m.textures[ti].filename)) == KIT_PLACEHOLDER)
      skin = kitAtlasPath_;
  if (Ref<Material> pes = MakeTechniqueMaterial(m, fm, skin, alphaFlags); pes.is_valid()) return pes;
  if (!eyeShade) WarnOfStandIn(fm.technique);
  if (!skin.empty())
    if (const CachedTexture* tex = LoadTexturePath(skin)) mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, tex->gpu);
  for (const auto& [role, texIndex] : fm.textures) {
    if (texIndex < 0 || texIndex >= int(m.textures.size())) continue;
    const std::string stem = Lower(TextureStem(m.textures[texIndex].filename));
    const bool base = role.find("Base_Tex") != std::string::npos || EndsWith(role, "_SRGB");
    if ((base && !skin.empty()) || pes::IsPlaceholderTexture(stem)) continue;  // dummy_nrm / dummy_srm
    const bool normal = role.find("NormalMap") != std::string::npos || EndsWith(stem, "_nrm");
    const bool spec = role.find("SpecularMap") != std::string::npos || EndsWith(stem, "_srm");
    if (!base && !normal && !spec) continue;
    const CachedTexture* tex = LoadTexture(m.textures[texIndex]);
    if (!tex) continue;
    if (base) {
      mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, tex->gpu);
      if (tex->hasAlpha) {
        mat->set_transparency(eyeShade ? BaseMaterial3D::TRANSPARENCY_ALPHA : BaseMaterial3D::TRANSPARENCY_ALPHA_SCISSOR);
        mat->set_alpha_scissor_threshold(kAlphaScissorThreshold);
      }
    } else if (normal) {
      mat->set_feature(BaseMaterial3D::FEATURE_NORMAL_MAPPING, true);
      mat->set_texture(BaseMaterial3D::TEXTURE_NORMAL, tex->gpu);
    } else {
      // SRM: R specular intensity, G roughness, B unused (pes-re-shaders.md 3).
      mat->set_texture(BaseMaterial3D::TEXTURE_ROUGHNESS, tex->gpu);
      mat->set_roughness_texture_channel(BaseMaterial3D::TEXTURE_CHANNEL_GREEN);
    }
  }
  return mat;
}

// A decal in PES: its colour goes over the neck's by its alpha, before the light (pes-re-shaders.md 3.11). The pack names a dummy texture;
// the kit's collar brings the real one. Without it nothing is drawn.
Ref<Material> Build::MakeCollarShade() {
  Ref<StandardMaterial3D> mat;
  mat.instantiate();
  mat->set_name(COLLAR_SHADE_TECHNIQUE);
  mat->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
  const CachedTexture* tex = collarShadePath_.empty() ? nullptr : LoadTexturePath(collarShadePath_);
  if (tex) mat->set_texture(BaseMaterial3D::TEXTURE_ALBEDO, tex->gpu);
  else mat->set_albedo(Color(0, 0, 0, 0));
  return mat;
}

// pes3ddf_{shirt_nb,collar,sleeve,pants_nb}_nc and pes3DDF_Uniform: kit atlas
// on UV0, opaque (its alpha masks kit against fabric weave, it is not
// transparency), the kit's _srm when it has one. ponytail: wrinkle normals and
// the weave are Texture2DArrays the ftex reader does not decode yet; until it
// does, cloth shades flat.
// Any PES texture as its Godot type (2D, cube, array), cached by VFS path.
Ref<Texture> Build::LayeredTexture(const std::string& path) {
  if (path.empty() || !Source(path).Exists(path)) return {};
  auto it = layered_.find(path);
  if (it == layered_.end()) {
    std::string err;
    Ref<Texture> t = LoadPesTexture(Source(path), path, &err);
    if (t.is_valid()) t->set_name(ToGd(path));
    it = layered_.emplace(path, t).first;
  }
  return it->second;
}

// Character techniques drawn with their own Godot shader (godot/shaders/*),
// per docs/re/pes-re-shaders.md 3.4-3.9. Uniforms carry PES's own names: every
// fmdl param and texture role binds by name; `has_<role>` marks bound maps.
Ref<Material> Build::MakeTechniqueMaterial(const pes::Fmdl& m, const pes::FmdlMaterial& fm, const std::string& baseOverride, uint8_t alphaFlags) {
  // twoSided: the shader's twin without culling, for meshes with that flag; where there is none the shader reads the flag itself.
  struct TechniqueShader { const char* technique; const char* shader; const char* twoSided = nullptr; };
  static constexpr const char *SKIN = "res://shaders/pes_skin.gdshader", *SKIN_TWO_SIDED = "res://shaders/pes_skin_two_sided.gdshader",
                              *BLIN = "res://shaders/pes_blin.gdshader", *BLIN_TWO_SIDED = "res://shaders/pes_blin_two_sided.gdshader",
                              *GGX = "res://shaders/pes_ggx.gdshader", *GGX_TWO_SIDED = "res://shaders/pes_ggx_two_sided.gdshader",
                              *GLOW = "res://shaders/pes_glow_figure.gdshader", *ADDED_GLOW = "res://shaders/pes_glow_add.gdshader";
  static constexpr TechniqueShader SHADERS[] = {
      {"pes3DDF_Skin_Occ", SKIN, SKIN_TWO_SIDED},
      {"pes3DDF_Skin", SKIN, SKIN_TWO_SIDED},
      {"pes3DDF_Skin_Montage_LNM", SKIN, SKIN_TWO_SIDED},
      {FACE_TECHNIQUE, SKIN, SKIN_TWO_SIDED},
      {"fox3DDF_Blin", BLIN, BLIN_TWO_SIDED},
      {"fox3DDF_Blin_Fuzzblock", BLIN, BLIN_TWO_SIDED},  // fox3ddf_blin, a hair further away: IsHiddenCopy
      {"fox3DDF_Blin_MicroRoughness_SubNorm_LNM", BLIN, BLIN_TWO_SIDED},
      {"fox3DDF_Blin_Translucent", BLIN, BLIN_TWO_SIDED},
      {"pes3DDF_Boots", BLIN, BLIN_TWO_SIDED},
      {"pes3DDF_Boots_LNM", BLIN, BLIN_TWO_SIDED},
      {"pes3DDF_Boots_GGX", GGX, GGX_TWO_SIDED},
      {"pes3DDF_Boots_GGX_LNM", GGX, GGX_TWO_SIDED},
      {"fox3DDF_GGX", GGX, GGX_TWO_SIDED},
      {"fox3DDF_GGX_LNM", GGX, GGX_TWO_SIDED},
      {"fox3DDF_GGX_UVScroll", "res://shaders/pes_ggx_layered.gdshader", "res://shaders/pes_ggx_layered_two_sided.gdshader"},
      {"fox3DDF_Blin_LNM", BLIN, BLIN_TWO_SIDED},
      {"fox3DDF_Blin_Translucent_LNM", BLIN, BLIN_TWO_SIDED},
      {"pes3DDF_Blin", BLIN, BLIN_TWO_SIDED},
      {"pes3DDF_Blin_LNM", BLIN, BLIN_TWO_SIDED},
      {"fox3DDC_Blin", "res://shaders/pes_blin_decal.gdshader"},
      {"fox3DDC_Blin_LNM", "res://shaders/pes_blin_decal.gdshader"},
      {"pes3DDC_Adjust_100", "res://shaders/pes_blin_decal.gdshader"},
      {"pes3DDC_Wet", "res://shaders/pes_wet.gdshader"},
      {"pes3DFW_Glass2", "res://shaders/pes_glass.gdshader"},
      {"pes3DFW_Glass3", "res://shaders/pes_glass.gdshader"},
      {"fox3DFW_Glass_LNM", "res://shaders/pes_glass_cube.gdshader"},
      {"pes3DDF_Eye", "res://shaders/pes_eye.gdshader"},
      {"pes3DDC_Hair2", "res://shaders/pes_hair_decal.gdshader"},
      {"pes3DDF_Hair2", HAIR_SHADER},
      {"pes3DDF_Hair2_NrmUV", HAIR_SHADER},
      {"fox3DFW_Constant_NDR", CONSTANT_BLEND_SHADER},
      {"fox3DFW_ConstantSRGB_NDR", CONSTANT_BLEND_SHADER},
      {"fox3DFW_ConstantSRGB_NDR_Solid", CONSTANT_BLEND_SHADER},
      {"fox3DFW_ConstantSRGB_Plain", CONSTANT_BLEND_SHADER},  // the texture and nothing else, past the exposure like _NDR
      {"pes3DFW_Constant_Color_NDR", CONSTANT_BLEND_SHADER},
      {"fox3DFW_ConstantSRGB", GLOW},
      {"fox3DFW_ConstantSRGB_UVScroll", GLOW},
      {"fox3DFW_Constant", GLOW},
      {"fox3DFW_Lambert", "res://shaders/pes_lambert.gdshader"},
  };
  const TechniqueShader* ts = nullptr;
  for (const auto& t : SHADERS)
    if (fm.technique == t.technique) ts = &t;
  if (!ts) return {};
  Ref<ShaderMaterial> mat;
  mat.instantiate();
  mat->set_name(ToGd(fm.name));
  const bool turned = alphaFlags & pes::FmdlMesh::TWO_SIDED, added = ts->shader == GLOW && pes::FmdlMesh::Adds(alphaFlags);
  mat->set_shader(ResourceLoader::get_singleton()->load(added ? ADDED_GLOW : turned && ts->twoSided ? ts->twoSided : ts->shader));  // cached by the loader
  mat->set_shader_parameter("is_face", fm.technique == FACE_TECHNIQUE);
  mat->set_shader_parameter("raw_roughness", fm.technique.starts_with(BOOTS_TECHNIQUE));
  for (const auto& [name, v] : fm.params) mat->set_shader_parameter(ToGd(name), Vector4(v.x, v.y, v.z, v.w));
  SetMaterialPresets(vfs_, mat.ptr(), fm);
  mat->set_shader_parameter("self_colored", fm.technique == "pes3DFW_Constant_Color_NDR");
  mat->set_shader_parameter("micro_roughness", fm.technique.find("MicroRoughness") != std::string::npos);
  for (const auto& [role, ti] : fm.textures) {
    if (ti < 0 || ti >= int(m.textures.size())) continue;
    const bool base = role == BASE_ROLE || role == LINEAR_BASE_ROLE;
    std::string path = base && !baseOverride.empty() ? baseOverride : "";
    if (path.empty()) {
      // A colour the engine binds itself. The other dummies are what PES draws with: dummy_srm is a specular of 0.2 at a roughness of 0.78.
      if (base && pes::IsPlaceholderTexture(Lower(TextureStem(m.textures[ti].filename)))) continue;
      const std::string key = Lower(m.textures[ti].directory + m.textures[ti].filename);
      auto it = resolved_.find(key);
      if (it == resolved_.end()) it = resolved_.emplace(key, resolver_.Resolve(m.textures[ti])).first;
      path = it->second;
    }
    Ref<Texture> t = LayeredTexture(path);
    if (t.is_null() && role == BASE_ROLE) {
      UtilityFunctions::push_warning("PES texture not found: ", ToGd(m.textures[ti].directory + m.textures[ti].filename));
      ++unresolved_;
      mat->set_shader_parameter(ToGd(role), MissingPicture());
    }
    if (t.is_null()) continue;
    // PES's own head_wet_cbm is a flat black texture on a cube's slot: it reads as nothing.
    if (role == CUBE_ROLE && !Object::cast_to<Cubemap>(*t)) continue;
    mat->set_shader_parameter(ToGd(role), t);
    mat->set_shader_parameter(ToGd("has_" + role), true);
    if (base || role == LINEAR_BASE_ROLE)
      if (const CachedTexture* c = LoadTexturePath(path)) {
        // The unlit shaders blend by alpha whatever the flag says; the lit ones write no alpha and test it where the mesh asks for it.
        mat->set_shader_parameter("alpha_tested", c->hasAlpha && (alphaFlags & pes::FmdlMesh::ALPHA_TESTED));
        // Nothing to blend: drawn solid, so that the parts of the body hide each other by depth.
        if (!c->hasAlpha && ts->shader == CONSTANT_BLEND_SHADER)
          mat->set_shader(ResourceLoader::get_singleton()->load(CONSTANT_SHADER));
      }
  }
  // The engine-bound skin replaces a Base role the fmdl may not even name.
  if (!baseOverride.empty()) mat->set_shader_parameter(BASE_ROLE, LayeredTexture(baseOverride));
  if (editFace_) DressEditFace(mat.ptr(), fm);
  if (ts->shader == HAIR_SHADER) {
    Ref<ShaderMaterial> thin = CopyMaterial(mat);
    thin->set_shader(ResourceLoader::get_singleton()->load(HAIR_BLEND_SHADER));
    mat->set_next_pass(thin);
  }
  return mat;
}

bool Build::UseEditFace(const pes::HairNames* names) {
  const auto record = appearances_.find(uint32_t(faceId_));
  if (!names || record == appearances_.end()) return false;
  auto face = pes::DecodeEditFace(record->second, *names);
  if (!face || !vfs_.Exists(std::string(EDIT_HAIR_DIR) + "model/" + face->hair + "/#Win/face.fpk")) return false;
  editFace_ = std::move(face);
  return true;
}

void Build::DressEditFace(ShaderMaterial* mat, const pes::FmdlMaterial& fm) {
  const auto bind = [&](const char* role, const std::string& path) {
    Ref<Texture> t = LayeredTexture(path);
    if (t.is_null()) return false;
    mat->set_shader_parameter(role, t);
    mat->set_shader_parameter(String("has_") + role, true);
    return true;
  };
  const std::string hairDir = EDIT_HAIR_DIR, picture = std::to_string(editFace_->skinPicture);
  const bool scalp = fm.technique == "pes3DDC_Hair2", strands = fm.technique == "pes3DDF_Hair2";
  if (scalp || strands) {
    const std::string dir = hairDir + (scalp ? "shell/#windx11/" : "parts/#windx11/");
    const std::string base = scalp ? editFace_->shell : editFace_->parts, maps = scalp ? editFace_->shell : editFace_->partsMaps;
    // No picture, no hair: the shader's unbound sampler would paint the head white.
    if (!bind(BASE_ROLE, dir + base + "_bsm_alp.ftex")) bind(BASE_ROLE, std::string(COMMON_TEXTURE_DIR) + "dummy_black_alp.ftex");
    bind("NormalMap_Tex_NRM", dir + maps + "_nrm.ftex");
    bind("SpecularMap_Tex_LIN", dir + maps + "_srm.ftex");
    bind("Translucent_Tex_LIN", dir + maps + "_trm.ftex");
    // HairColor.w == 0 is the shaders' sign to recolour.
    mat->set_shader_parameter("HairColor", Vector4(editFace_->hairColor[0], editFace_->hairColor[1], editFace_->hairColor[2], 0));
    return;
  }
  // The head, the neck and the hair pack's patch of skin name no picture of their own.
  if (fm.technique.starts_with("pes3DDF_Skin")) {
    bind(BASE_ROLE, std::string(FACE_SKIN_DIR) + "FaceSKIN" + picture + "Montage.ftex");
    const bool montage = fm.technique.starts_with(MONTAGE_TECHNIQUE);
    mat->set_shader_parameter("maps_by_uv2", montage);
    if (montage) {
      const std::string layers = FACE_MONTAGE_DIR;
      bind("UpperLid_Tex", layers + "eyelid/#windx11/" + editFace_->upperLid + ".ftex");
      bind("LowerLid_Tex", layers + "eyelid/#windx11/" + editFace_->lowerLid + ".ftex");
      const auto& b = editFace_->browColor;
      if (bind("Brow_Tex", layers + "eyebrow/#windx11/" + editFace_->brow + ".ftex"))
        mat->set_shader_parameter("BrowColor", Vector4(b[0], b[1], b[2], b[3]));
      const auto& s = editFace_->beardColor;
      if (bind("Beard_Tex", layers + "beard/#windx11/" + editFace_->beard + ".ftex"))
        mat->set_shader_parameter("BeardColor", Vector4(s[0], s[1], s[2], 1));
    }
    if (montage) bind("NormalMap_Tex_NRM", std::string(FACE_SKIN_DIR) + "FaceSKIN" + picture + "MontageNml.ftex");
    // INF: the gloss map of the skin colour (pes-re-face.md 4).
    bind("SpecularMap_Tex_LIN", std::string(FACE_COMMON_DIR) + "head_" + picture.substr(0, 1) + "_srm.ftex");
  }
}

// PES's uniform shader (godot/shaders/pes_uniform.gdshader). Parameters start
// from the fmdl's own values; RepetitionParam.z is the kit's ShirtPattern, as
// the engine writes it (FUN_141a874a0, docs/re/pes-re-uniform-params.md 3).
// ponytail: Repetition.xy for shirts (live 25/50 from a still-unlocated data
// table), pants/socks .z and BlendNormalX are the fmdl defaults until the
// runtime rules are documented.
Ref<Material> Build::MakeUniformMaterial(const pes::Fmdl& m, const pes::FmdlMaterial& fm, uint8_t alphaFlags) {
  Ref<Shader> shader = ResourceLoader::get_singleton()->load(UNIFORM_SHADER);  // cached by the loader
  Ref<ShaderMaterial> mat;
  mat.instantiate();
  mat->set_name(ToGd(fm.name));
  mat->set_shader(shader);
  auto gpu = [&](const std::string& path) { return LayeredTexture(path); };
  auto param = [&](const char* name, Vector4 fallback) {
    for (const auto& [k, v] : fm.params)
      if (k == name) return Vector4(v.x, v.y, v.z, v.w);
    return fallback;
  };
  const bool socks = fm.name == SOCKS_MATERIAL;
  mat->set_shader_parameter("is_socks", socks);
  mat->set_shader_parameter("kit_atlas", gpu(kitAtlasPath_));
  if (!older_) {  // the older versions' kits have no _srm
    const std::string srm = kitAtlasPath_.substr(0, kitAtlasPath_.size() - std::strlen(TEXTURE_EXT)) + KIT_SRM_SUFFIX;
    if (Ref<Texture> t = gpu(srm); t.is_valid()) {
      mat->set_shader_parameter("kit_srm", t);
      mat->set_shader_parameter("has_kit_srm", true);
    }
  }
  mat->set_shader_parameter("pattern", gpu(std::string(COMMON_TEXTURE_DIR) + "uni_pattern.ftex"));
  const pes::ClothPart part = socks ? pes::ClothPart::Socks
                              : fm.name.rfind(PANTS_MATERIAL_PREFIX, 0) == 0 ? pes::ClothPart::Pants
                                                                        : pes::ClothPart::ShirtFamily;
  SetMaterialPreset(vfs_, mat.ptr(), part == pes::ClothPart::Socks   ? SOCKS_PRESET
                                     : part == pes::ClothPart::Pants ? PANTS_PRESET
                                                                     : SHIRT_PRESET);
  const Vector4 fmdlRepetition = param("RepetitionParam", Vector4());
  const pes::Vec4 rep = pes::ClothRepetition(
      part, kitPattern_, {fmdlRepetition.x, fmdlRepetition.y, fmdlRepetition.z, fmdlRepetition.w});
  mat->set_shader_parameter("repetition", Vector4(rep.x, rep.y, rep.z, rep.w));
  mat->set_shader_parameter("blend_normal_leg", param("BlendNormalLegParam", Vector4()));
  const Vector4 fmdlBlendNormalX = param("BlendNormalXParam", Vector4());
  const pes::Vec4 blend = pes::ClothBlendNormalX(
      part, {fmdlBlendNormalX.x, fmdlBlendNormalX.y, fmdlBlendNormalX.z, fmdlBlendNormalX.w});
  mat->set_shader_parameter("blend_normal_x", Vector4(blend.x, blend.y, blend.z, blend.w));
  // Non-NC techniques cull back faces in PES; the _NC ones draw them with specular zeroed.
  mat->set_shader_parameter("is_nc", fm.technique.ends_with("_NC") || (older_ && (alphaFlags & pes::FmdlMesh::TWO_SIDED)));
  // Normal arrays: the fmdl names one (pants, socks); shirts get shirts_normal
  // from the engine (pes-re-shaders.md 3.1).
  std::string normal;
  for (const auto& [role, ti] : fm.textures)
    if (role.find("NormalMap") != std::string::npos && ti >= 0 && ti < int(m.textures.size()))
      normal = std::string(COMMON_TEXTURE_DIR) + Lower(TextureStem(m.textures[ti].filename)) + TEXTURE_EXT;
  if (normal.empty() && !socks) normal = std::string(COMMON_TEXTURE_DIR) + "shirts_normal.ftex";
  if (older_) {
    // The older uniform.mtl names one plain normal map a material, laid over the whole of UV1 (x in alpha, y in green); PES 2021's
    // wrinkle arrays lie otherwise.
    normal.clear();
    for (const auto& [role, ti] : fm.textures)
      if (role == NORMAL_ROLE && ti >= 0 && ti < int(m.textures.size()))
        if (const CachedTexture* tex = LoadTexture(m.textures[ti])) {
          mat->set_shader_parameter("older_normal", tex->gpu);
          mat->set_shader_parameter("has_older_normal", true);
        }
  }
  if (Ref<Texture> t = gpu(normal); t.is_valid()) {
    if (socks) mat->set_shader_parameter("socks_normal", t);
    else mat->set_shader_parameter("wrinkles", t), mat->set_shader_parameter("has_wrinkles", true);
  }
  // Markings (pes-re-markings.md; placement pes-kit-assembly.md 8.7).
  if (kit_) {
    auto v4 = [](pes::Vec4 v) { return Vector4(v.x, v.y, v.z, v.w); };
    const bool pants = fm.name.rfind(PANTS_MATERIAL_PREFIX, 0) == 0;
    if (pants && legNumber_.is_valid()) {
      mat->set_shader_parameter("Number_Tex_LIN", legNumber_);
      mat->set_shader_parameter("has_number", true);
      mat->set_shader_parameter("NumberScaleXParam", v4(pes::LegNumberScale(*kit_)));
    } else if (!pants && !socks && marking_.is_valid() && fm.name != SLEEVE_MATERIAL && !(older_ && fm.name.starts_with(SLEEVE_MATERIAL))) {
      mat->set_shader_parameter("Marking_Tex_LIN", marking_);
      mat->set_shader_parameter("has_marking", true);
      mat->set_shader_parameter("BNumberScaleXParam", v4(pes::BackNumberScale(*kit_)));
      mat->set_shader_parameter("FNumberScaleXParam", v4(pes::ChestNumberScale(*kit_)));
      mat->set_shader_parameter("NameScaleXParam", v4(pes::NameScale(*kit_, nameWidthSum_)));
    }
  }
  return mat;
}

Array Build::SkinnedSurface(const pes::FmdlMesh& mesh, const std::vector<int>& jointOfBone, int* unbound) {
  const int64_t n = int64_t(mesh.pos.size());
  PackedFloat32Array weights;
  PackedInt32Array bones;
  bones.resize(n * MAX_INFLUENCES);
  weights.resize(n * MAX_INFLUENCES);
  for (int64_t i = 0; i < n; ++i) {
    // Merge influences that resolve to the same rig joint, strongest first.
    std::vector<std::pair<int, float>> inf;
    // PES takes the weights as they stand (its vertex shader fox3ddf_blin adds up the four matrices and divides by nothing): a sum of 0.4 draws the
    // vertex at 0.4 of the size, from the man's place on the ground.
    float authored = 0;
    if (size_t(i) < mesh.joints.size() && size_t(i) < mesh.weights.size()) {
      const float w[MAX_INFLUENCES] = {mesh.weights[i].x, mesh.weights[i].y, mesh.weights[i].z, mesh.weights[i].w};
      for (int k = 0; k < MAX_INFLUENCES; ++k) {
        const int local = mesh.joints[i][k];
        if (w[k] <= 0 || local >= int(mesh.boneGroup.size())) continue;
        const int bone = mesh.boneGroup[local];
        const int joint = bone < int(jointOfBone.size()) ? jointOfBone[bone] : -1;
        authored += w[k];
        if (joint < 0) continue;
        auto hit = std::find_if(inf.begin(), inf.end(), [&](const auto& p) { return p.first == joint; });
        if (hit != inf.end()) hit->second += w[k];
        else inf.emplace_back(joint, w[k]);
      }
    }
    if (inf.empty()) {
      inf.emplace_back(0, 1.0f);  // the body joint
      if (authored <= 0) authored = 1;
      ++*unbound;
    }
    std::sort(inf.begin(), inf.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    float total = 0;
    for (const auto& p : inf) total += p.second;
    for (int k = 0; k < MAX_INFLUENCES; ++k) {
      const bool has = k < int(inf.size());
      bones.set(i * MAX_INFLUENCES + k, has ? inf[k].first : 0);
      weights.set(i * MAX_INFLUENCES + k, has ? inf[k].second * authored / total : 0.0f);
    }
  }
  Array arrays = FmdlSurfaceArrays(mesh);
  arrays[Mesh::ARRAY_BONES] = bones;
  arrays[Mesh::ARRAY_WEIGHTS] = weights;
  return arrays;
}

void Build::Begin() {
  root_ = memnew(Node3D);
  root_->set_name("Character");
  skeleton_ = memnew(Skeleton3D);
  skeleton_->set_name("Skeleton");
  root_->add_child(skeleton_);
  skin_.instantiate();
  animSkin_.instantiate();
  for (size_t i = 0; i < rig_.bones.size(); ++i) {
    const auto& b = rig_.bones[i];
    const int id = skeleton_->add_bone(ToGd(b.gfName));
    skeleton_->set_bone_parent(id, b.parent);
    skeleton_->set_bone_rest(id, Transform3D(Basis(), Vector3(b.animLocalPos.x, b.animLocalPos.y, b.animLocalPos.z)));
    // Render pose -> anim pose: v_anim = anim_b + W_b (v_render - render_b).
    const Quaternion w(b.align.x, b.align.y, b.align.z, b.align.w);
    const Vector3 render(b.renderGlobalPos.x, b.renderGlobalPos.y, b.renderGlobalPos.z);
    skin_->add_bind(id, Transform3D(Basis(w.inverse()), render).affine_inverse());
    const Vector3 anim(b.animGlobalPos.x, b.animGlobalPos.y, b.animGlobalPos.z);
    animSkin_->add_bind(id, Transform3D(Basis(), anim).affine_inverse());
  }
  skeleton_->reset_bone_poses();
}

bool Build::AddPack(const std::string& packPath) {
  std::string err;
  auto pack = vfs_.Read(packPath, &err);
  if (!pack) {
    UtilityFunctions::push_error("PES pack missing: ", ToGd(packPath));
    return false;
  }
  auto fpk = pes::FpkArchive::Parse(*pack, &err);
  if (!fpk) {
    UtilityFunctions::push_error("PES pack unreadable: ", ToGd(packPath), " (", ToGd(err), ")");
    return false;
  }
  // A pack that ships its own skeleton says which PES skeleton its meshes were
  // authored on (boots: 883 render pose, 65 anim pose in this install).
  Ref<Skin> skin = skin_;
  packBones_.clear();
  for (const auto& entry : fpk->entries) {
    if (EndsWith("/" + entry.path, FACE_DIFF)) faceDiff_ = pes::ParseFaceDiff(std::span(*pack).subspan(entry.offset, entry.size));
    if (TextureStem(entry.path) == OWN_MOUTH) ownMouth_ = true;
  }
  for (const auto& entry : fpk->entries)
    if (EndsWith(Lower(entry.path), ".skl")) {
      auto skl = pes::ParseSkl(std::span(*pack).subspan(entry.offset, entry.size), &err);
      if (skl)
        for (const auto& bone : *skl) packBones_.insert(bone.name);
      const pesrig::PartPose pose = skl ? pesrig::ClassifyPartPose(rig_, *skl) : pesrig::PartPose::Unknown;
      if (pose == pesrig::PartPose::Anim) skin = animSkin_;
      if (pose == pesrig::PartPose::Unknown)
        UtilityFunctions::push_warning("PES pack skeleton on neither pose, bound as render pose: ", ToGd(packPath));
    }
  for (const auto& entry : fpk->entries)
    if (EndsWith(Lower(entry.path), ".fmdl")) AddModel(std::span(*pack).subspan(entry.offset, entry.size), entry.path, skin);
  return true;
}

// True when the mesh moves with the man's place alone: on the static bone (the ring this install's officials wear as their
// watch), or on bones that nothing poses, neither PES's skeleton nor the one its pack brings (`packBones`). PES's frame of
// stadium 29 shows such parts flat at the man's feet and upright behind him.
static bool OnStillBones(const pes::Fmdl& m, const pes::FmdlMesh& mesh, const pesrig::Rig& rig,
                         const std::unordered_set<std::string>& packBones) {
  if (mesh.pos.empty() || mesh.joints.size() != mesh.pos.size() || mesh.weights.size() != mesh.pos.size()) return false;
  for (size_t i = 0; i < mesh.pos.size(); ++i) {
    const float w[MAX_INFLUENCES] = {mesh.weights[i].x, mesh.weights[i].y, mesh.weights[i].z, mesh.weights[i].w};
    for (int k = 0; k < MAX_INFLUENCES; ++k) {
      if (w[k] <= 0) continue;
      const size_t local = mesh.joints[i][k];
      if (local >= mesh.boneGroup.size() || size_t(mesh.boneGroup[local]) >= m.bones.size()) return false;
      const std::string& name = m.bones[mesh.boneGroup[local]].name;
      const bool posed = packBones.empty() || packBones.contains(name) || pesrig::ResolveBone(rig, name, nullptr);
      if (name != STATIC_BONE && posed) return false;
    }
  }
  return true;
}

void Build::AddModel(std::span<const uint8_t> blob, const std::string& entryPath, const Ref<Skin>& skin, bool onHand) {
  std::string err;
  auto model = pes::ParseFmdl(blob, &err);
  if (!model) {
    UtilityFunctions::push_warning("fmdl unreadable: ", ToGd(entryPath), " (", ToGd(err), ")");
    return;
  }
  const std::string part = TextureStem(entryPath);
  if (faceDiff_ && part == COMMON_EYES) pes::FitEyes(*model, *faceDiff_, faceSkeleton_);
  if (faceDiff_ && (part == COMMON_MOUTH || part == OWN_MOUTH)) pes::FitMouth(*model, *faceDiff_);
  AddMeshes(*model, entryPath, skin, onHand);
}

void Build::AddMeshes(const pes::Fmdl& model, const std::string& entryPath, const Ref<Skin>& skin, bool onHand) {
  const std::string part = TextureStem(entryPath);
  std::vector<int> jointOfBone;
  for (const auto& bone : model.bones) {
    auto id = onHand ? std::optional<int>(0) : pesrig::ResolveBone(rig_, bone.name, &bone.worldPos);
    jointOfBone.push_back(id ? *id : -1);
  }
  std::unordered_map<int, Ref<Material>> materials;
  for (size_t mi = 0; mi < model.meshes.size(); ++mi) {
    const auto& mesh = model.meshes[mi];
    const pes::FmdlMaterial* fm =
        mesh.materialIndex >= 0 && mesh.materialIndex < int(model.materials.size()) ? &model.materials[mesh.materialIndex] : nullptr;
    const pes::FmdlTexture* base = nullptr;
    if (fm)
      for (const auto& [role, ti] : fm->textures)
        if ((role.find("Base_Tex") != std::string::npos || EndsWith(role, "_SRGB")) && ti >= 0 && ti < int(model.textures.size()))
          base = &model.textures[ti];
    const std::string baseStem = base ? TextureStem(base->filename) : "";
    const std::string label = entryPath + "#" + std::to_string(mi) + " (" + (fm ? fm->name + ", " + fm->technique : "?") + ", " + baseStem + ")";
    std::string reason;
    const bool kitSlot = mode_ == Mode::FaceOnly && pes::IsKitSlotTexture(baseStem);
    if (fm && fm->technique == COPY_TECHNIQUE && IsHiddenCopy(model, mi)) reason = "copy behind its part";
    else if (LiesUnderground(mesh)) reason = "put underground to hide it";
    else if (editFace_ && fm && fm->technique == EYE_SHADE_TECHNIQUE && pes::IsPlaceholderTexture(baseStem))
      reason = "lids' shade without PES's picture";  // OPEN: which EyeOcclusion0N the engine binds
    else if (mode_ == Mode::FaceOnly && pes::IsEffectTexture(baseStem)) reason = "effect texture";
    else if (mode_ == Mode::FaceOnly && base && !kitSlot) {
      if (const CachedTexture* tex = LoadTexture(*base)) {
        if (tex->maxAlpha <= pes::HIDER_MAX_ALPHA) reason = "kit hider (transparent texture)";
        else if (pes::IsPlaceholderTexture(baseStem) && !FacesSampleOpaque(mesh, *tex))
          reason = "unresolved swap mesh (no opaque face)";
      }
    }
    if (!reason.empty()) {
      UtilityFunctions::print("  drop ", ToGd(label), ": ", ToGd(reason));
      ++dropped_;
      continue;
    }
    // Two meshes of one material may differ in their flags.
    const bool twoSided = mesh.alphaFlags & pes::FmdlMesh::TWO_SIDED;
    auto& mat = materials[(mesh.materialIndex << 8) | mesh.alphaFlags];
    if (mat.is_null()) {
      mat = MakeMaterial(model, mesh.materialIndex, kitSlot, mesh.alphaFlags);
      for (Ref<ShaderMaterial> sm = mat; sm.is_valid(); sm = sm->get_next_pass()) {
        sm->set_shader_parameter("two_sided", twoSided);
        // The older materials that test alpha do so against a fixed value (one material, one test: they are cached by material).
        // OPEN: their .mtl's own reference (docs/re/pes-old-model.md 6).
        if (older_) sm->set_shader_parameter("fixed_test", mesh.TestsFixedAlpha());
      }
    }
    const Array surface = SkinnedSurface(mesh, jointOfBone, &unbound_);
    Ref<ArrayMesh> am;
    am.instantiate();
    am->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, surface);
    am->surface_set_material(0, mat);
    MeshInstance3D* mi3d = memnew(MeshInstance3D);
    mi3d->set_name(ToGd("mesh_" + part + "_" + std::to_string(mi)));
    mi3d->set_meta("part", ToGd(part));
    mi3d->set_mesh(am);
    if (!mesh.CastsShadow())
      mi3d->set_cast_shadows_setting(GeometryInstance3D::SHADOW_CASTING_SETTING_OFF);
    skeleton_->add_child(mi3d);
    const bool still = !onHand && OnStillBones(model, mesh, rig_, packBones_);
    if (!still) mi3d->set_skin(skin);
    if (!still) shadowBody_.Add(surface, skin);  // meshes that cast no shadow in the sun as well: PES draws them into this one
    mi3d->set_skeleton_path(still ? NodePath() : NodePath(".."));
    UtilityFunctions::print("  keep ", ToGd(label), ": ", int64_t(mesh.pos.size()), " vertices");
    ++kept_;
  }
}

Node3D* Build::Finish() {
  skeleton_->set_meta("shadow_bodies", shadowBody_.Bodies());  // for PesLampShadows
  UtilityFunctions::print("character ", faceId_, ": ", kept_, " meshes kept, ", dropped_, " dropped, ", unbound_,
                          " vertices without a resolvable joint (bound to body), ", unresolved_, " textures unresolved");
  return root_;
}

Node3D* Build::RunFace() {
  Begin();
  if (!AddPack(pes::FacePackPath(faceFolder_))) {
    memdelete(root_);
    return nullptr;
  }
  return Finish();
}

// The look the game shows: the EDIT save, else PlayerAppearance.bin. 4cc
// players' ids equal their face ids (pes-kit-assembly.md 7.1).
pes::PlayerLook Build::Look() const {
  auto appearance = appearances_.find(uint32_t(faceId_));
  pes::PlayerLook look = appearance != appearances_.end() ? pes::DecodeLook(appearance->second) : pes::PlayerLook{};
  look.captain = captain_;
  return look;
}

void Build::ComposeMarkings(const pes::KitConfig& kit, const KitTextures& textures) {
  if (!fonts_ && number_ <= 0) return;
  static const MarkingFonts NO_FONTS;
  if (Ref<Image> m = ComposeMarking(textures, kit, fonts_ ? *fonts_ : NO_FONTS, number_, fonts_ ? name_ : "", &nameWidthSum_); m.is_valid())
    marking_ = ImageTexture::create_from_image(m);
  if (Ref<Image> l = ComposeLegNumber(textures, kit, number_); l.is_valid()) legNumber_ = ImageTexture::create_from_image(l);
}

// The kit config comes from UniformParameter.bin, the parts from the PES
// selection rules, the head from the face pack. When the winning table has no
// record for the team, PES's own loader keeps looking: the loose file of the
// same name, then the 96-byte edit-mode kit, then the default team's kit
// (FUN_141ea29c0, team 0). ResolveKitConfig walks that exact chain, so a team
// the install's table does not cover still wears its own kit instead of failing.
Node3D* Build::RunPlayer(int teamId, int kitIndex, bool goalkeeper) {
  std::string err;
  const std::optional<pes::UniformTable> uniforms = LoadUniformTable();
  if (!uniforms) return nullptr;
  auto resolved = pes::ResolveKitConfig(vfs_, *uniforms, teamId, kitIndex, goalkeeper, &err);
  if (!resolved) {
    UtilityFunctions::push_error("PES kit config missing: ", ToGd(pes::RealUniName(teamId, kitIndex, goalkeeper)), " (",
                                 ToGd(err), ")");
    return nullptr;
  }
  if (!resolved->fromUniformTable)
    UtilityFunctions::print("  kit ", ToGd(resolved->source), ": not in UniformParameter.bin, loaded from the VFS");
  const pes::KitConfig* kit = &resolved->kit;
  ComposeMarkings(*kit, {&vfs_, [](const std::string& name) { return KIT_TEXTURE_DIR + name + TEXTURE_EXT; }});
  return Assemble(*kit, Look());
}

std::optional<pes::UniformTable> Build::LoadUniformTable() {
  std::string err;
  const auto table = vfs_.Read(pes::kUniformParameterPath, &err);
  auto uniforms = table ? pes::ParseUniformTable(*table, &err) : std::nullopt;
  if (!uniforms) UtilityFunctions::push_error("PES kit table unreadable: ", ToGd(err));
  return uniforms;
}

Node3D* Build::RunOfficial(const std::string& kitConfig, bool assistant) {
  std::string err;
  const std::optional<pes::UniformTable> uniforms = LoadUniformTable();
  if (!uniforms) return nullptr;
  const auto kit = pes::ReadKitConfig(vfs_, *uniforms, kitConfig, &err);
  if (!kit) {
    UtilityFunctions::push_error("PES officials' kit missing: ", ToGd(kitConfig), " (", ToGd(err), ")");
    return nullptr;
  }
  Node3D* body = Assemble(*kit, pes::OfficialLook(faceId_));
  if (!body) return nullptr;
  AddCommonModel(WATCH_PROP, skin_);
  // ponytail: the cloth of the flag keeps its rest shape; PES simulates it (CharacterClothProp, 0x142AB71D0).
  if (assistant) AddCommonModel(FLAG_PROP, HandPropSkin(FLAG_BONE), true);
  if (!assistant)
    for (const char* const& prop : REFEREE_PROPS) {
      const int before = skeleton_->get_child_count();
      AddCommonModel(std::string("/common/") + prop + ".fmdl", skin_);
      for (int i = before; i < skeleton_->get_child_count(); ++i) {
        Node3D* mesh = Object::cast_to<Node3D>(skeleton_->get_child(i));
        if (mesh) mesh->set_visible(false), mesh->set_meta("prop", int(&prop - REFEREE_PROPS));
      }
    }
  return body;
}

bool Build::LoadCommonPackage() {
  std::string err;
  common_ = vfs_.Read(pes::kCommonPackagePath, &err);
  commonFpk_ = common_ ? pes::FpkArchive::Parse(*common_, &err) : std::nullopt;
  if (!commonFpk_) {
    UtilityFunctions::push_error("PES common package unreadable: ", ToGd(err));
    return false;
  }
  for (const auto& e : commonFpk_->entries)
    if (EndsWith("/" + e.path, FACE_SKELETON))
      if (auto skeleton = pes::ParseSkl(std::span(*common_).subspan(e.offset, e.size), &err)) faceSkeleton_ = std::move(*skeleton);
  return true;
}

void Build::AddOlderPart(const pes::OldPart& part, const pes::OldSkin& skin) {
  const std::string model = older_->Find(part.model, kit_->kitFile), mtl = older_->Find(part.material, kit_->kitFile);
  if (model.empty() || mtl.empty()) {
    // PES leaves the slot empty when a part file is missing.
    UtilityFunctions::print("  empty slot, no file: ", ToGd(part.model));
    return;
  }
  std::string err;
  const auto modelBytes = older_->Read(model, &err);
  auto mtlBytes = older_->Read(mtl, &err);
  // A model listed with another folder's .mtl may lack materials there: the AET compiler names the face folder's for a team's shared
  // models. PES's own rule for that is OPEN; here they come from the .mtl of that name beside the model, and a material both name is
  // the listed one's.
  const auto folderOf = [](const std::string& path) { return path.substr(0, path.rfind('/') + 1); };
  const std::string beside = folderOf(part.model);
  if (mtlBytes && folderOf(part.material) != beside) {
    const std::string at = older_->Find(beside + part.material.substr(folderOf(part.material).size()));
    if (const auto more = at.empty() ? std::nullopt : older_->Read(at, &err)) {
      std::string text(more->begin(), more->end());
      // Its "./" is its own folder, not the listed one's.
      for (size_t k = text.find("\"./"); k != std::string::npos; k = text.find("\"./", k + 1)) text.replace(k + 1, 2, beside);
      mtlBytes->push_back('\n');
      mtlBytes->insert(mtlBytes->end(), text.begin(), text.end());
    }
  }
  auto parsed = modelBytes && mtlBytes ? pes::ParseOldModel(*modelBytes, *mtlBytes, pose_, &err) : std::nullopt;
  if (!parsed) {
    UtilityFunctions::push_warning("older model unreadable: ", ToGd(model), " (", ToGd(err), ")");
    return;
  }
  // Hats, headphones and their like have no bones and hang on the head (pes-old-model.md 4.3).
  if (part.type == "head" || part.type == "hair") pes::HangOnHead(*parsed, pose_);
  // Skin with no picture of its own takes the man's colour, and his colour's shine.
  for (pes::FmdlMaterial& m : parsed->materials) {
    if (!m.technique.starts_with(SKIN_TECHNIQUE)) continue;
    const auto give = [&](const char* role, const std::string& path) {
      if (path.empty() || std::any_of(m.textures.begin(), m.textures.end(), [&](const auto& t) { return t.first == role; })) return;
      const size_t slash = path.rfind('/') + 1;
      m.textures.emplace_back(role, int(parsed->textures.size()));
      parsed->textures.push_back({path.substr(0, slash), path.substr(slash)});
    };
    give(BASE_ROLE, skin.colour);
    give(SPECULAR_ROLE, skin.specular);
  }
  // A .mtl's "./" is its own folder. Its textures are looked up here; the material code finds them by the name it has.
  const std::string folder = folderOf(part.material);
  for (pes::FmdlTexture& t : parsed->textures) {
    if (!t.directory.starts_with("model/")) t.directory = folder + (t.directory.starts_with("./") ? t.directory.substr(2) : t.directory);
    const std::string written = t.directory + t.filename;
    const auto [at, added] = resolved_.try_emplace(Lower(written));
    if (added && (at->second = older_->Find(written, kit_->kitFile)).empty()) {
      UtilityFunctions::push_warning("PES texture not found: ", ToGd(written));
      ++unresolved_;
    }
  }
  // The mouth every face shares is moved to where this face has it.
  if (faceDiff_ && part.type == "mouth" && part.model.starts_with(OLD_COMMON_FACE)) pes::FitMouth(*parsed, *faceDiff_);
  packBones_.clear();
  AddMeshes(*parsed, model, skin_, false);
}

Node3D* Build::RunOlderPlayer(int teamId, int kitIndex, bool goalkeeper) {
  std::string err;
  kit_ = older_->Kit(teamId, kitIndex, goalkeeper, &err);
  if (!kit_) {
    UtilityFunctions::push_error("older PES kit settings missing: ", ToGd(pes::RealUniName(teamId, kitIndex, goalkeeper)), " (",
                                 ToGd(err), ")");
    return nullptr;
  }
  const pes::KitConfig& kit = *kit_;
  const auto texture = [this](const std::string& name) { return older_->Find(OLD_KIT_TEXTURES + name + ".dds", kit_->kitFile); };
  ComposeMarkings(kit, {&older_->vfs(), texture});
  const pes::PlayerLook look = Look();
  const pes::OldDressing man = older_->Dress(kit, look, worn_);
  kitPattern_ = kit.shirtPattern;
  kitAtlasPath_ = texture(kit.kitFile);
  if (!LoadCommonPackage()) return nullptr;  // the face skeleton, and the parts of a made face
  Begin();
  faceDiff_ = pes::ParseFaceDiff(man.faceDiff);
  // DESIGNED: a man with no face folder gets PES 2021's face editor's head from his record; the older version's own made head is OPEN.
  const bool made = editFace_.has_value();
  if (made) {
    AddCommonModel(EDIT_HEAD, skin_);
    AddCommonModel(EDIT_NECK, skin_);
    AddPack(std::string(EDIT_HAIR_DIR) + "model/" + editFace_->hair + "/#Win/face.fpk");
    AddCommonModel(std::string("/common/") + COMMON_EYES + ".fmdl", skin_);
    AddCommonModel(std::string("/common/") + COMMON_MOUTH + ".fmdl", skin_);
    editFace_.reset();  // the face editor's pictures are for its own parts: the older ones carry theirs
  }
  for (const pes::OldPart& part : man.parts) {
    const bool head = part.type == "neck" || part.type == "head" || part.type == "face_neck";
    if (made && (head || part.type == "eye" || part.type == "mouth")) continue;
    // DESIGNED: the eyes every face shares are PES 2021's. An older eye.mtl names no sclera and no iris picture: its shader,
    // which cannot be read from the packed program, holds them.
    if (part.type == "eye" && part.model.starts_with(OLD_COMMON_FACE)) AddCommonModel(std::string("/common/") + COMMON_EYES + ".fmdl", skin_);
    else AddOlderPart(part, head ? man.head : man.body);
  }
  return Finish();
}

void Build::AddCommonModel(const std::string& suffix, const Ref<Skin>& skin, bool onHand) {
  for (const auto& e : commonFpk_->entries)
    if (e.path.ends_with(suffix)) return AddModel(std::span(*common_).subspan(e.offset, e.size), e.path, skin, onHand);
  UtilityFunctions::push_warning("PES part missing from common package: ", ToGd(suffix));
}

// A prop's own skeleton rests in the frame of the bone that holds it, and that frame is the bone's own (.skl) one, not the model's: in
// the capture the flag's world matrix is the hand's skinning matrix times the hand's rest rotation, for both assistants.
Ref<Skin> Build::HandPropSkin(const char* bone) {
  Ref<Skin> skin;
  skin.instantiate();
  if (const auto id = pesrig::ResolveBone(rig_, bone, nullptr)) {
    const auto& b = rig_.bones[size_t(*id)];
    const auto& r = b.renderGlobalRot;
    const Basis rest(Vector3(r[0], r[3], r[6]), Vector3(r[1], r[4], r[7]), Vector3(r[2], r[5], r[8]));  // from its columns
    skin->add_bind(*id, Transform3D(Basis(Quaternion(b.align.x, b.align.y, b.align.z, b.align.w)) * rest, Vector3()));
  }
  return skin;
}

// The parts every man on the pitch is put together from.
Node3D* Build::Assemble(const pes::KitConfig& kit, const pes::PlayerLook& look) {
  std::string err;
  kitAtlasPath_ = std::string(KIT_TEXTURE_DIR) + kit.kitFile + TEXTURE_EXT;
  resolver_.WearKit(kit.kitFile);
  kitPattern_ = kit.shirtPattern;
  kit_ = kit;
  const std::string faceArm = pes::FaceTextureDir(faceFolder_) + FACE_ARM_SKIN;
  armSkinPath_ = vfs_.Exists(faceArm) ? faceArm : pes::ArmSkinPath(look.skin);
  thighSkinPath_ = pes::ThighSkinPath(look.skin);
  char collarShade[96];
  std::snprintf(collarShade, sizeof collarShade, COLLAR_SHADE_TEXTURE, look.longSleeves ? kit.winterCollar : kit.collar);  // the worn collar's
  collarShadePath_ = collarShade;
  auto bootsBlob = vfs_.Read(pes::kBootsListPath, &err);
  auto bootsList = bootsBlob ? pes::ParseBootsList(*bootsBlob, &err) : std::nullopt;
  const int bootsId = pes::ResolveBootsId(look.bootsId, pes::WornId(appearances_, faceId_), bootsList ? *bootsList : pes::BootsList{});

  if (!LoadCommonPackage()) return nullptr;
  // A whole body in the boots pack (pes-re-whole-body-uniform.md 3) is drawn
  // through the boots unit beside the uniform: PES builds the uniform parts
  // for every outfield player (FUN_141a89120 reads kit+appearance only, no
  // boots consult), and the markings reach the back only through the shirt
  // part (FUN_141a8b7b0 binds by UniformUnit category). The face pack stays
  // the head: its hair_high is the monitor head team 760's players wear.
  const std::string bootsPack = pes::BootsPackPath(bootsId);
  wholeBody_ = pes::BootsPackCarriesBody(vfs_, bootsPack);
  Begin();
  // The face pack is the head, and it is kept for a whole body too: its hair_high is the
  // monitor head that team 760's players wear in PES (the 0.6 x 0.4 m box of that pack).
  if (editFace_) {
    AddCommonModel(EDIT_HEAD, skin_);
    AddCommonModel(EDIT_NECK, skin_);
    AddPack(std::string(EDIT_HAIR_DIR) + "model/" + editFace_->hair + "/#Win/face.fpk");
  } else if (!AddPack(pes::FacePackPath(faceFolder_))) {
    memdelete(root_);
    return nullptr;
  }
  for (const auto& part : pes::SelectUniformParts(kit, look)) {
    if (part.inCommonPackage && ownMouth_ && TextureStem(part.path) == COMMON_MOUTH) continue;
    if (part.inCommonPackage) {
      AddCommonModel("/" + part.path, skin_);
    } else if (auto blob = vfs_.Read(part.path, &err)) {
      AddModel(*blob, part.path, skin_);
    } else {
      // PES leaves the slot empty when a part file is missing (8.9).
      UtilityFunctions::print("  empty slot, no file: ", ToGd(part.path));
    }
  }
  // A missing boots or glove folder leaves the slot empty (pes-kit-assembly.md 8.4).
  std::vector<std::string> packs{bootsPack};
  if (look.gloveId) packs.push_back(pes::GlovePackPath(look.gloveId));
  for (const std::string& pack : packs) {
    if (vfs_.Exists(pack)) AddPack(pack);
    else UtilityFunctions::print("  empty slot, no pack: ", ToGd(pack));
  }
  return Finish();
}

}  // namespace

void PesCharacterBuilder::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build_face_model", "library", "face_id"), &PesCharacterBuilder::build_face_model);
  ClassDB::bind_method(D_METHOD("build_player", "library", "team_id", "kit_index", "face_id", "number", "name", "goalkeeper", "face_of", "captain"),
                       &PesCharacterBuilder::build_player, DEFVAL(-1), DEFVAL(String()), DEFVAL(false), DEFVAL(-1), DEFVAL(false));
  ClassDB::bind_method(D_METHOD("build_official", "library", "official_id", "kit_config", "assistant"),
                       &PesCharacterBuilder::build_official);
}

Node3D* PesCharacterBuilder::build_face_model(const Ref<PesLibrary>& library, int face_id) {
  if (library.is_null() || !library->rig()) {
    UtilityFunctions::push_error("PesCharacterBuilder: library is not open");
    return nullptr;
  }
  return Build(library->vfs(), *library->rig(), library->appearances(), face_id, Mode::FaceOnly).RunFace();
}

Node3D* PesCharacterBuilder::build_player(const Ref<PesLibrary>& library, int team_id, int kit_index, int face_id,
                                          int number, const String& name, bool goalkeeper, int face_of, bool captain) {
  if (library.is_null() || !library->game().rig()) {
    UtilityFunctions::push_error("PesCharacterBuilder: library is not open");
    return nullptr;
  }
  const PesLibrary& game = library->game();
  const int worn = pes::WornId(library->appearances(), face_of < 0 ? face_id : face_of);
  Build build(game.vfs(), *game.rig(), library->appearances(), face_id, Mode::Player, pes::PlayerFaceFolder(worn));
  build.SetMarkings(number, FromGd(name), game.marking_fonts());
  build.SetCaptain(captain);
  // PES builds a head from the record for a man whose face pack is not there (pes-re-face.md 2.1).
  if (const pes::OldInstall* older = library->older()) {
    build.UseOlder(*older, library->rest_pose(), worn);
    if (face_of < 0 && older->Find("model/character/face/real/" + std::to_string(worn) + "/face.xml").empty()) build.UseEditFace(game.hair_names());
    return build.RunOlderPlayer(team_id, kit_index, goalkeeper);
  }
  if (face_of < 0 && !game.vfs().Exists(pes::FacePackPath(pes::PlayerFaceFolder(worn)))) build.UseEditFace(game.hair_names());
  return build.RunPlayer(team_id, kit_index, goalkeeper);
}

Node3D* PesCharacterBuilder::build_official(const Ref<PesLibrary>& library, int official_id, const String& kit_config, bool assistant) {
  if (library.is_null() || !library->rig()) {
    UtilityFunctions::push_error("PesCharacterBuilder: library is not open");
    return nullptr;
  }
  return Build(library->vfs(), *library->rig(), library->appearances(), official_id, Mode::Player, pes::OfficialFaceFolder(official_id))
      .RunOfficial(FromGd(kit_config), assistant);
}

}  // namespace godot
