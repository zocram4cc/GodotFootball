// Kit config: UniformParameter.bin and the 120-byte *_realUni.bin records it
// holds. Layout from the game's own parser FUN_141ea3190 (size == 0x78 branch),
// checked field by field against the kit struct of the running game.
#include "pes/uniform.hpp"

#include <cstring>

#include "pes/inflate.hpp"
#include "pes/vfs.hpp"

namespace pes {
namespace {

constexpr size_t TABLE_HEADER_BYTES = 8, TABLE_RECORD_BYTES = 12;

constexpr size_t REAL_UNI_BYTES = 0x78;
constexpr size_t SHORTS_MODEL = 3, COLLAR = 0x14, WINTER_COLLAR = 0x15;
constexpr size_t SLEEVE_ROUTING_WORD = 24;  // d6
constexpr int SLEEVE_LIMITS_SHIFT = 29, TIGHT_KIT_SHIFT = 31;
constexpr size_t PATTERN_WORD = 36;  // d9
constexpr int SHIRT_PATTERN_SHIFT = 5;
constexpr uint32_t SHIRT_PATTERN_MASK = 7;
constexpr size_t KIT_FILE = 0x28, BACK_NUMBERS_FILE = 0x38, CHEST_NUMBERS_FILE = 0x48,
                 LEG_NUMBERS_FILE = 0x58, NAME_FONT_FILE = 0x68, FILE_NAME_BYTES = 16;
constexpr int SLEEVE_CODE_TYPE_DIVISOR = 1000;  // code = type * 1000 + model
enum SleeveLimits { ROUTE_SHORT_A_LONG_B = 0, ROUTE_BOTH_B = 1, ROUTE_BOTH_A = 2 };

template <typename T>
T Load(const uint8_t* p) { T v; std::memcpy(&v, p, sizeof v); return v; }

SleeveCode DecodeSleeve(int code) {
  SleeveCode c{code / SLEEVE_CODE_TYPE_DIVISOR, code % SLEEVE_CODE_TYPE_DIVISOR};
  if (c.model == 0) c.model = 1;
  return c;
}

std::string FileName(std::span<const uint8_t> r, size_t at) {
  const char* s = reinterpret_cast<const char*>(r.data() + at);
  return std::string(s, strnlen(s, FILE_NAME_BYTES));
}

// "701_DEF_GK2nd": what a kit's two file names start with.
std::string KitStem(int teamId, int kitIndex, bool goalkeeper) {
  static constexpr const char* ORDINALS[] = {"1st", "2nd", "3rd", "4th", "5th", "6th", "7th", "8th", "9th"};
  return std::to_string(teamId) + "_DEF_" + (goalkeeper ? "GK" : "") + ORDINALS[kitIndex];
}

}  // namespace

std::optional<std::span<const uint8_t>> UniformTable::Find(std::string_view name) const {
  for (const Entry& e : entries)
    if (e.name == name) return std::span<const uint8_t>(data).subspan(e.offset, e.size);
  return std::nullopt;
}

std::optional<UniformTable> ParseUniformTable(std::span<const uint8_t> blob, std::string* error) {
  UniformTable t;
  if (blob.size() >= WESYS_TAG_OFFSET + sizeof WESYS_TAG &&
      std::memcmp(blob.data() + WESYS_TAG_OFFSET, WESYS_TAG, sizeof WESYS_TAG) == 0) {
    auto data = UnwrapWesys(blob, "UniformParameter", error);
    if (!data) return std::nullopt;
    t.data = std::move(*data);
  } else {
    t.data.assign(blob.begin(), blob.end());
  }
  const std::vector<uint8_t>& d = t.data;
  if (d.size() < TABLE_HEADER_BYTES) {
    *error = "UniformParameter: truncated header";
    return std::nullopt;
  }
  const uint32_t count = Load<uint32_t>(&d[0]), table = Load<uint32_t>(&d[4]);
  if (table > d.size() || count > (d.size() - table) / TABLE_RECORD_BYTES) {
    *error = "UniformParameter: record table past end";
    return std::nullopt;
  }
  t.entries.reserve(count);
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* rec = &d[table + TABLE_RECORD_BYTES * i];
    const uint32_t off = Load<uint32_t>(rec), size = Load<uint32_t>(rec + 4), name = Load<uint32_t>(rec + 8);
    if (off > d.size() || size > d.size() - off || name >= d.size()) {
      *error = "UniformParameter: entry " + std::to_string(i) + " past end";
      return std::nullopt;
    }
    const char* s = reinterpret_cast<const char*>(&d[name]);
    t.entries.push_back({std::string(s, strnlen(s, d.size() - name)), off, size});
  }
  return t;
}

std::optional<KitConfig> ParseRealUni(std::span<const uint8_t> r, std::string* error) {
  if (r.size() != REAL_UNI_BYTES) {
    *error = "realUni: expected 120 bytes, got " + std::to_string(r.size());
    return std::nullopt;
  }
  // Two 12-bit codes packed over bytes 0-2.
  const SleeveCode a = DecodeSleeve(r[0] | (r[1] & 0xF) << 8);
  const SleeveCode b = DecodeSleeve(r[1] >> 4 | r[2] << 4);
  const uint32_t routing = Load<uint32_t>(&r[SLEEVE_ROUTING_WORD]);
  KitConfig k;
  switch ((routing >> SLEEVE_LIMITS_SHIFT) & 3) {
    case ROUTE_BOTH_B: k.shortSleeves = k.longSleeves = b; break;
    case ROUTE_BOTH_A: k.shortSleeves = k.longSleeves = a; break;
    default: k.shortSleeves = a, k.longSleeves = b;
  }
  k.tight = (routing >> TIGHT_KIT_SHIFT) & 1;
  k.shortsModel = r[SHORTS_MODEL] ? r[SHORTS_MODEL] : 1;
  k.collar = r[COLLAR];
  k.winterCollar = r[WINTER_COLLAR];
  k.shirtPattern = (Load<uint32_t>(&r[PATTERN_WORD]) >> SHIRT_PATTERN_SHIFT) & SHIRT_PATTERN_MASK;
  auto bits = [&](size_t word, int lo, int n) { return int((Load<uint32_t>(&r[4 * word]) >> lo) & ((1u << n) - 1)); };
  k.legNumberH = bits(5, 16, 5), k.legNumberV = bits(5, 21, 5), k.legNumberSize = bits(5, 26, 5), k.legNumberSide = bits(5, 31, 1);
  k.backNumberY = bits(6, 0, 5), k.backNumberSize = bits(6, 5, 5), k.backNumberSpacing = bits(6, 10, 4);
  k.chestNumberY = bits(6, 14, 5), k.chestNumberX = bits(6, 19, 5), k.chestNumberSize = bits(6, 24, 5);
  k.backNumberType = bits(7, 2, 1), k.nameY = bits(7, 3, 6), k.nameSize = bits(7, 9, 5), k.nameShape = bits(7, 14, 3);
  k.nameStretch = bits(9, 8, 2);
  k.kitFile = FileName(r, KIT_FILE);
  k.backNumbersFile = FileName(r, BACK_NUMBERS_FILE);
  k.chestNumbersFile = FileName(r, CHEST_NUMBERS_FILE);
  k.legNumbersFile = FileName(r, LEG_NUMBERS_FILE);
  k.nameFontFile = FileName(r, NAME_FONT_FILE);
  return k;
}

std::string RealUniName(int teamId, int kitIndex, bool goalkeeper) { return KitStem(teamId, kitIndex, goalkeeper) + "_realUni.bin"; }

// FUN_141ea2400 with real=0 appends ".bin" instead of "_realUni.bin".
std::string EditKitName(int teamId, int kitIndex, bool goalkeeper) { return KitStem(teamId, kitIndex, goalkeeper) + ".bin"; }

std::vector<std::string> KitConfigCandidates(int teamId, int kitIndex, bool goalkeeper) {
  // FUN_141ea1600 / FUN_141ea54a0: real=1 first, and only when that file is not
  // on disk does the loader switch to the .bin form. Both are then looked up in
  // UniformParameter.bin by name, and a miss renames to the default team (team
  // 0) in FUN_141ea29c0. Ordering below is the game's own.
  // The default team's kit index comes from DAT_1437f4870 (0 in every process
  // checked, and nothing in the image writes it), so its own first kit, plus
  // the GK form when the caller asked for a goalkeeper (shl $7 on the flag).
  std::vector<std::string> out;
  out.push_back(RealUniName(teamId, kitIndex, goalkeeper));
  out.push_back(EditKitName(teamId, kitIndex, goalkeeper));
  out.push_back(EditKitName(kPesDefaultTeamId, 0, goalkeeper));
  return out;
}

std::optional<ResolvedKit> ResolveKitConfig(const PesVfs& vfs, const UniformTable& table, int teamId, int kitIndex,
                                           bool goalkeeper, std::string* error) {
  const std::string teamDir = std::string(kTeamUniformDir) + std::to_string(teamId) + "/";
  for (const std::string& name : KitConfigCandidates(teamId, kitIndex, goalkeeper)) {
    const std::string at = teamDir + name;
    const bool inTable = table.Find(name).has_value();
    std::span<const uint8_t> record;
    std::optional<std::vector<uint8_t>> loose;
    if (inTable) {
      record = *table.Find(name);
    } else {
      // The loose file only gates existence for PES, but its bytes are the
      // record: in vanilla every table entry equals the loose file (0.2).
      loose = vfs.Read(at, error);
      if (!loose) continue;
      record = std::span<const uint8_t>(*loose);
    }
    if (record.size() != REAL_UNI_BYTES) {
      // The 96-byte edit-mode kit: no parser in this repo. Say so, and keep
      // walking the chain rather than dropping the player.
      if (error && error->empty())
        *error = "kit config " + name + " is " + std::to_string(record.size()) +
                 " bytes: the 96-byte edit-mode parser is not implemented";
      continue;
    }
    auto kit = ParseRealUni(record, error);
    if (!kit) continue;
    ResolvedKit r;
    r.kit = *kit;
    r.source = at;
    r.fromUniformTable = inTable;
    return r;
  }
  if (error && error->empty()) *error = "no kit config resolved for team " + std::to_string(teamId);
  return std::nullopt;
}

std::optional<KitConfig> ReadKitConfig(const PesVfs& vfs, const UniformTable& table, const std::string& path, std::string* error) {
  if (const auto entry = table.Find(path.substr(path.rfind('/') + 1))) return ParseRealUni(*entry, error);
  const auto loose = vfs.Read(path, error);
  return loose ? ParseRealUni(*loose, error) : std::nullopt;
}

}  // namespace pes
