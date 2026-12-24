#include "pes/pack_rules.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <regex>

namespace pes {
namespace {

constexpr const char* FACE_DIR = "Asset/model/character/face/real/";
constexpr const char* FACE_PACK_FILE = "/#Win/face.fpk";
constexpr const char* FACE_TEXTURE_DIR = "/sourceimages/#windx11/";
constexpr const char* FOX_ASSET_PREFIX = "/Assets/pes16/";  // as stored in fmdl texture paths
constexpr const char* VFS_ASSET_PREFIX = "Asset/";
constexpr const char* VFS_COMMON_PREFIX = "common/";  // the scenes' objects (/Assets/pes16/demo/) lie here
constexpr const char* TEXTURE_PLATFORM_DIR = "#windx11/";
constexpr const char* TEXTURE_EXT = ".ftex";

const char* const NON_RENDER_PASSES[] = {"antiblur", "outline"};
constexpr const char* PLACEHOLDER_PREFIX = "dummy";
constexpr const char* KIT_SLOT_TEXTURE = "dummy_kit";
const std::regex KIT_SLOT(R"(u0\w{3}(p0))", std::regex::icase), WORN_KIT(R"(^u0\d{3}([pg]\d+))", std::regex::icase);
const std::regex BARE_KIT_SLOT(R"(^u0\w{3}p0$)", std::regex::icase);  // u0<team>p0, team "XXX" in 4cc packs
const char* const EFFECT_TEXTURES[] = {"aura", "effect", "fx_", "smoke", "flare"};

std::string Lower(std::string s) {
  for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

}  // namespace

std::optional<FaceDiff> ParseFaceDiff(std::span<const uint8_t> blob) {
  constexpr char MAGIC[4] = {'F', 'A', 'C', 'E'};
  constexpr size_t VERSION = 0x04, EYE_SCALE = 0x08, MOUTH = 0x3C, BONES = 0x48, BONE_OFFSETS = 0x50;
  constexpr uint32_t FIRST_VERSION = 5, LAST_VERSION = 6;   // the two whose bones come in the order of the table 0x142AAAE40
  constexpr uint32_t RIGHT_EYE = 6, LEFT_EYE = 7;           // skf_eye_r and skf_eye_l in it
  if (blob.size() < BONE_OFFSETS + (LEFT_EYE + 1) * sizeof(uint32_t) || std::memcmp(blob.data(), MAGIC, sizeof MAGIC)) return std::nullopt;
  const auto word = [&](size_t at) {
    uint32_t v;
    std::memcpy(&v, &blob[at], sizeof v);
    return v;
  };
  const auto vec = [&](size_t at) {
    Vec3 v;
    std::memcpy(&v, &blob[at], sizeof v);
    return v;
  };
  if (word(VERSION) < FIRST_VERSION || word(VERSION) > LAST_VERSION || word(BONES) <= LEFT_EYE) return std::nullopt;
  const size_t right = word(BONE_OFFSETS + 4 * RIGHT_EYE), left = word(BONE_OFFSETS + 4 * LEFT_EYE);
  if (std::max(right, left) > blob.size() - sizeof(Vec3)) return std::nullopt;
  // The head bone's axes in the model's: x up, y back, z to his right (face.skl).
  const auto model = [](const Vec3& d) { return Vec3(-d.z, d.x, -d.y); };
  return FaceDiff{vec(EYE_SCALE).x, model(vec(right)), model(vec(left)), vec(MOUTH)};
}

void FitEyes(Fmdl& eyes, const FaceDiff& diff, std::span<const SklBone> faceSkeleton) {
  for (const SklBone& bone : faceSkeleton) {
    const bool right = bone.name == "skf_eye_r";
    if (!right && bone.name != "skf_eye_l") continue;
    const Vec3 centre = bone.Position(), place = centre + (right ? diff.rightEye : diff.leftEye);
    for (FmdlMesh& mesh : eyes.meshes)
      for (size_t i = 0; i < mesh.pos.size() && i < mesh.joints.size(); ++i) {
        const size_t local = mesh.joints[i][0];  // an eyeball is rigid: one bone a vertex
        if (local >= mesh.boneGroup.size() || eyes.bones[size_t(mesh.boneGroup[local])].name != bone.name) continue;
        mesh.pos[i] = place + (mesh.pos[i] + centre * -1) * diff.eyeScale;
      }
  }
}

void FitMouth(Fmdl& mouth, const FaceDiff& diff) {
  for (FmdlMesh& mesh : mouth.meshes)
    for (Vec3& p : mesh.pos) p = p + diff.mouth;
}

std::string PlayerFaceFolder(int faceId) { return std::to_string(faceId); }
std::string OfficialFaceFolder(int officialId) {
  char name[24];
  std::snprintf(name, sizeof name, "referee%03d", officialId);
  return name;
}
std::string FacePackPath(const std::string& faceFolder) { return FACE_DIR + faceFolder + FACE_PACK_FILE; }
std::string FaceTextureDir(const std::string& faceFolder) { return FACE_DIR + faceFolder + FACE_TEXTURE_DIR; }

std::string TextureStem(const std::string& file) {
  const size_t slash = file.find_last_of("/\\");
  std::string base = slash == std::string::npos ? file : file.substr(slash + 1);
  const size_t dot = base.find_last_of('.');
  return dot == std::string::npos ? base : base.substr(0, dot);
}

bool IsNonRenderPass(const std::string& material, const std::string& baseTextureStem) {
  for (const std::string& field : {material, baseTextureStem}) {
    std::string word;
    for (char c : Lower(field) + " ") {
      if (std::isalnum(static_cast<unsigned char>(c))) {
        word += c;
        continue;
      }
      for (const char* pass : NON_RENDER_PASSES)
        if (word == pass) return true;
      word.clear();
    }
  }
  return false;
}

bool IsEffectTexture(const std::string& stem) {
  const std::string s = Lower(stem);
  return std::any_of(std::begin(EFFECT_TEXTURES), std::end(EFFECT_TEXTURES),
                     [&](const char* m) { return s.find(m) != std::string::npos; });
}

bool IsKitSlotTexture(const std::string& stem) {
  return Lower(stem) == KIT_SLOT_TEXTURE || std::regex_match(stem, BARE_KIT_SLOT);
}

bool IsPlaceholderTexture(const std::string& stem) { return Lower(stem).rfind(PLACEHOLDER_PREFIX, 0) == 0; }

std::string WornKitStem(const std::string& stem, const std::string& kitFile) {
  std::smatch slot, worn;
  if (!std::regex_search(stem, slot, KIT_SLOT) || !std::regex_search(kitFile, worn, WORN_KIT)) return stem;
  return stem.substr(0, size_t(slot.position(1))) + worn.str(1) + slot.suffix().str();
}

std::string TextureResolver::Resolve(const FmdlTexture& texture) const {
  const std::string stem = TextureStem(texture.filename), worn = WornKitStem(stem, kitFile_);
  if (worn != stem)
    if (std::string path = Find(texture.directory, worn); !path.empty()) return path;
  return Find(texture.directory, stem);
}

std::string TextureResolver::Find(const std::string& directory, const std::string& stem) const {
  if (directory.rfind(FOX_ASSET_PREFIX, 0) == 0) {
    const std::string rest = directory.substr(std::string(FOX_ASSET_PREFIX).size()) + TEXTURE_PLATFORM_DIR + stem + TEXTURE_EXT;
    for (const char* prefix : {VFS_ASSET_PREFIX, VFS_COMMON_PREFIX})
      if (const std::string p = prefix + rest; vfs_.Exists(p)) return p;
  }
  const std::string local = FaceTextureDir(faceFolder_) + stem + TEXTURE_EXT;
  if (vfs_.Exists(local)) return local;
  return {};
}

}  // namespace pes
