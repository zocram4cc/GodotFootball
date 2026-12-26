// What a player wears: the model parts of a kit on his look, the skin under it, boots and gloves (pes-kit-assembly.md).
#include "pes/uniform.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>

#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes/inflate.hpp"
#include "pes/vfs.hpp"

namespace pes {
namespace {

std::string Numbered(const char* format, int n) {
  char s[96];
  std::snprintf(s, sizeof s, format, n);
  return s;
}

}  // namespace

PlayerLook OfficialLook(int officialId) {
  constexpr int SHORT_SOCKS = 2;
  PlayerLook look;
  look.longSleeves = true;
  look.socks = SHORT_SOCKS;
  look.shirtTailOut = false;
  look.gloveId = look.bootsId = kOfficialPackBase + officialId;
  look.official = true;
  return look;
}

std::string SleeveModelName(SleeveCode code, bool glove, bool cap, bool tight) {
  static constexpr const char* TYPE_SUFFIX[] = {"_short", "_long", "_half", "_inner"};
  enum { SHORT = 0, LONG = 1, HALF = 2, INNER = 3 };
  glove = glove && code.type != SHORT && code.type != HALF;
  const bool longGlove = code.type == LONG && glove;  // one model, no suffix or number
  std::string name = code.type == INNER ? "s" : "sleeve";
  if (!longGlove) name += TYPE_SUFFIX[code.type & 3];
  if (glove) name += "_glove";
  if (cap) name += "_cap";
  if (tight) name += "_tight";
  if (!longGlove) {
    char num[8];
    std::snprintf(num, sizeof num, "_%03d", code.model);
    name += num;
  }
  return name;
}

std::vector<UniformPart> SelectUniformParts(const KitConfig& kit, const PlayerLook& look) {
  static const std::string NOCLOTH = "Asset/model/character/uniform/nocloth/#Win/";
  static constexpr const char* SOCKS[] = {"socks_middle", "socks_long", "socks_short", "socks_noguard"};
  static constexpr const char* THIGHS[] = {"thigh_middle", "thigh_long", "thigh_short", "thigh_middle"};
  enum { LONG = 1, HALF = 2, INNER = 3 };
  auto loose = [](const std::string& name) { return UniformPart{false, NOCLOTH + name + ".fmdl"}; };
  auto common = [](const std::string& name) { return UniformPart{true, "common/" + name + ".fmdl"}; };
  auto numbered = [](const char* stem, int n) {
    char s[32];
    std::snprintf(s, sizeof s, "%s_%03d", stem, n);
    return std::string(s);
  };

  // Long sleeves wear the long slot and the winter collar (FUN_141a89120).
  const SleeveCode sleeve = look.longSleeves ? kit.longSleeves : kit.shortSleeves;
  const std::string tight = kit.tight ? "_tight" : "";
  std::vector<UniformPart> parts = {
      loose(numbered("pants", kit.shortsModel)),
      loose(numbered(look.official ? "referee_collar" : "collar", look.longSleeves ? kit.winterCollar : kit.collar)),
      loose(SleeveModelName(sleeve, look.gloveId != 0, look.captain, kit.tight)),
      common(SOCKS[look.socks & 3]),
      common(THIGHS[look.socks & 3]),
      common("eye_new"),
      common("mouth"),
  };
  if (!look.official) parts.push_back(loose((look.shirtTailOut ? "shirt_out" : "shirt_in") + tight));
  // The sub-shorts pair is mutually exclusive by tail: PES hides pants_out_sub
  // when the tail is in (+0xBC == 0) and pants_in_sub when it is out
  // (FUN_141a89120; kit-assembly 8.4). GF builds only the drawn one.
  if (look.shirtTailOut)
    parts.push_back(common(kit.tight ? "pants_out_sub_tight" : sleeve.type == INNER ? "pants_out_inner_sub" : "pants_out_sub"));
  else
    parts.push_back(common("pants_in_sub"));
  // PES's hand slot takes the glove when the look wears one: the appearance's
  // glove id reaches the hand's model path (FUN_141a1e6e0 -> FUN_141a8e8d0), so
  // the glove pack's hands stand in for the bare ones (kit-assembly 8.4).
  if (look.gloveId == 0) {
    parts.push_back(common("hand_l"));
    parts.push_back(common("hand_r"));
  }
  // FUN_141a8d530: no bare arm at all under a worn long or inner sleeve (by type,
  // even when the sleeve model is missing); otherwise half sleeves bare a half
  // arm and gloves a gloved one.
  if (sleeve.type != LONG && sleeve.type != INNER) {
    parts.push_back(common(sleeve.type == HALF ? "arm_half" : look.gloveId ? "arm_glove" : "arm"));
    parts.push_back(common(look.gloveId ? "arm_glove_cap" : "arm_cap"));
  }
  return parts;
}

std::string ArmSkinPath(int skin) { return Numbered("Asset/model/character/common/sourceimages/#windx11/arm_%d_bsm.ftex", skin); }
std::string ThighSkinPath(int skin) { return Numbered("Asset/model/character/common/sourceimages/#windx11/thigh_%d_bsm.ftex", skin); }

std::optional<BootsList> ParseBootsList(std::span<const uint8_t> blob, std::string* error) {
  auto data = UnwrapWesys(blob, "BootsList", error);
  if (!data) return std::nullopt;
  constexpr size_t PAIR_BYTES = 8;
  if (data->size() % PAIR_BYTES != 0) {
    *error = "BootsList: size is not whole {playerId, bootsId} pairs";
    return std::nullopt;
  }
  BootsList list(data->size() / PAIR_BYTES);
  for (size_t i = 0; i < list.size(); ++i) {
    std::memcpy(&list[i].first, &(*data)[PAIR_BYTES * i], sizeof list[i].first);
    std::memcpy(&list[i].second, &(*data)[PAIR_BYTES * i + 4], sizeof list[i].second);
  }
  return list;
}

int ResolveBootsId(int appearanceBootsId, int playerId, const BootsList& list) {
  if (appearanceBootsId != 0) return appearanceBootsId;
  // Sorted by player id, binary-searched like FUN_1414e03c0.
  auto it = std::lower_bound(list.begin(), list.end(), uint32_t(playerId),
                             [](const auto& pair, uint32_t id) { return pair.first < id; });
  return it != list.end() && it->first == uint32_t(playerId) ? int(it->second) : kBootsListDefaultId;
}

std::string BootsPackPath(int bootsId) { return Numbered("Asset/model/character/boots/k%04d/#Win/boots.fpk", bootsId); }
std::string GlovePackPath(int gloveId) { return Numbered("Asset/model/character/glove/g%04d/#Win/glove.fpk", gloveId); }

// The body skeleton's hip bone (pes-re-officials-ball.md §3.3: boots/k99NN carry
// `MESH_medical_staff` on 32 body bones, dsk_hip among them). A boots part with
// no hip is a boot: the foot bones only (6 bones in a normal boots pack).
constexpr const char* BODY_HIP_BONE = "dsk_hip";
bool CarriesBodySkeleton(const Fmdl& part) {
  for (const FmdlBone& bone : part.bones)
    if (bone.name == BODY_HIP_BONE) return true;
  return false;
}

// True when a boots pack's fmdl carries the body skeleton: such a pack is a
// whole body, not boots (pes-re-whole-body-uniform.md 3). Suffix-checked here
// so the gdext builder and tests share the rule.
bool BootsPackCarriesBody(const PesVfs& vfs, const std::string& packPath) {
  std::string err;
  auto pack = vfs.Read(packPath, &err);
  if (!pack) return false;
  auto fpk = FpkArchive::Parse(*pack, &err);
  if (!fpk) return false;
  for (const auto& entry : fpk->entries) {
    std::string lower = entry.path;
    for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (lower.size() < 5 || lower.compare(lower.size() - 5, 5, ".fmdl") != 0) continue;
    auto model = ParseFmdl(std::span(*pack).subspan(entry.offset, entry.size), &err);
    if (model && CarriesBodySkeleton(*model)) return true;
  }
  return false;
}

}  // namespace pes
