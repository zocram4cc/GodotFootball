#pragma once

// PES face-pack conventions: which meshes draw, and where an fmdl's textures
// live in the VFS. Ported 1:1 from GameplayFootball fmdl_to_fullbody.py.

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "pes/fmdl.hpp"
#include "pes/skl.hpp"
#include "pes/vfs.hpp"

namespace pes {

// A texture whose alpha never exceeds this hides its mesh (GF measured: every
// DBG-pack hider peaks at alpha 2; the nearest real art sits at 38).
inline constexpr int HIDER_MAX_ALPHA = 8;

std::string PlayerFaceFolder(int faceId);
std::string OfficialFaceFolder(int officialId);  // "referee%03d" (FUN_141ec53d0)
std::string FacePackPath(const std::string& faceFolder);
std::string FaceTextureDir(const std::string& faceFolder);  // the face folder's sourceimages/#windx11/
inline std::string FacePackPath(int faceId) { return FacePackPath(PlayerFaceFolder(faceId)); }
inline std::string FaceTextureDir(int faceId) { return FaceTextureDir(PlayerFaceFolder(faceId)); }
std::string TextureStem(const std::string& file);  // file name without directory or extension

// A copy of the model that packs lay over it against PES's smoothing in time; it shows nothing of its own. What a pack calls its materials does
// not matter: of this install's 788 "antiblur" ones one is a whole man, and all 911 "outline" ones have ordinary techniques.
bool IsBlurGuard(std::string_view technique);
bool IsEffectTexture(const std::string& stem);       // aura, effect, fx_, smoke, flare
bool IsKitSlotTexture(const std::string& stem);      // dummy_kit, or the bare u0<team>p0
bool IsPlaceholderTexture(const std::string& stem);  // dummy*

// A face pack's face_diff.bin: where the eyes and the mouth, which all men share, sit on this head (0x141A76E70; docs/re/pes-re-face.md 2.4).
// Packs without a face to put them in send them 20 m away. ponytail: the eyes' rest rotation (+0x14, +0x20, degrees) is not read, nor the
// eyelids' angles: they need the face's bones on the rig.
struct FaceDiff {
  float eyeScale = 1;
  Vec3 rightEye, leftEye, mouth;  // how far each is moved, model space
};
std::optional<FaceDiff> ParseFaceDiff(std::span<const uint8_t> blob);
// common/eye_new.fmdl: every vertex moves with the eye bone it hangs on, and is scaled about it (faceSkeleton: common/face.skl).
void FitEyes(Fmdl& eyes, const FaceDiff& diff, std::span<const SklBone> faceSkeleton);
// The common mouth or the pack's own oral.fmdl.
void FitMouth(Fmdl& mouth, const FaceDiff& diff);

// A texture named for a team's kit 0 ("body_u0757p0") stands for the one of the kit its man wears ("body_u0757p2" with the kit file "u0757p2").
std::string WornKitStem(const std::string& stem, const std::string& kitFile);

// VFS path of an fmdl texture, or "" if none: the stored directory mapped into
// the VFS (/Assets/pes16/ -> Asset/, + #windx11/, .ftex), then the face pack's
// own sourceimages. Nothing else: a missing directory leaves the texture unbound,
// as PES does, rather than borrowing another pack's file of the same stem.
class TextureResolver {
 public:
  TextureResolver(const PesVfs& vfs, std::string faceFolder) : vfs_(vfs), faceFolder_(std::move(faceFolder)) {}
  TextureResolver(const PesVfs& vfs, int faceId) : TextureResolver(vfs, PlayerFaceFolder(faceId)) {}
  void WearKit(std::string kitFile) { kitFile_ = std::move(kitFile); }
  std::string Resolve(const FmdlTexture& texture) const;

 private:
  const PesVfs& vfs_;
  std::string faceFolder_, kitFile_;

  std::string Find(const std::string& directory, const std::string& stem) const;
};

}  // namespace pes
