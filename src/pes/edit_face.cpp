#include "pes/edit_face.hpp"

#include <cstdio>
#include <cstring>

namespace pes {
namespace {

constexpr size_t BODY_AT = 0x0C;
// The hair categories of the record, by their place in PES's table: 1 and 2 (nr, sg) have a tail piece in their name.
constexpr unsigned MH = 3, AF = 4, DD = 5, CR = 6, SPECIAL = 7;
constexpr unsigned SHAVED = 1, SHORT = 2, MEDIUM = 4, LONG = 5;  // the lengths sh, vs, md, lg
constexpr unsigned CURL1 = 6, CURL2 = 7;                          // the bases cl1, cl2
constexpr unsigned BAND_OF_SHORT = 4;                             // the parts picture of sh and vs
constexpr unsigned PLAIN_TEXTURE = 1;                             // pt10

std::string Number(const char* format, unsigned n) {
  char out[24];
  std::snprintf(out, sizeof out, format, n);
  return out;
}

}  // namespace

std::optional<HairNames> HairNames::Read(const PeImage& exe, std::string* error) {
  struct Table {
    std::vector<std::string> HairNames::*into;
    uint64_t va;
    size_t count;  // with the empty first entry, which a field of 0 names
  };
  static constexpr Table TABLES[] = {
      {&HairNames::category, 0x143518020, 8}, {&HairNames::length, 0x143518060, 6},    {&HairNames::base, 0x143518090, 8},
      {&HairNames::direction, 0x1435180D0, 4}, {&HairNames::tail, 0x1435180F0, 7},     {&HairNames::texture, 0x143518128, 4},
      {&HairNames::face, 0x143518148, 4},      {&HairNames::band, 0x143518168, 5},     {&HairNames::part, 0x143518190, 7},
  };
  HairNames names;
  for (const Table& t : TABLES)
    for (size_t i = 0; i < t.count; ++i) {
      const auto at = exe.ReadU64(t.va + i * sizeof(uint64_t));
      std::string s = at ? exe.ReadCString(*at) : std::string();
      if (i != 0 && s.empty()) {
        *error = "hair name tables not where this exe's are expected";
        return std::nullopt;
      }
      (names.*t.into).push_back(std::move(s));
    }
  return names;
}

std::optional<EditFace> DecodeEditFace(const AppearanceRecord& record, const HairNames& names) {
  const auto word = [&record](size_t offset) {
    uint32_t v;
    std::memcpy(&v, &record[BODY_AT + offset], sizeof v);
    return v;
  };
  const uint32_t skinWord = word(0x20), color = word(0x28), kind = word(0x2C), size = word(0x30), cut = word(0x34);
  const unsigned category = kind & 15, length = size & 7, direction = (cut >> 16) & 7, tail = (cut >> 19) & 7;
  const unsigned texture = (cut >> 25) & 7, face = (cut >> 28) & 3, special = (cut >> 4) & 255;
  unsigned base = (size >> 3) & 7;
  const unsigned band = length == SHAVED || length == SHORT ? BAND_OF_SHORT : (cut >> 22) & 7;
  const unsigned part = band >= 1 && band <= 3 ? PLAIN_TEXTURE : (kind >> 4) & 15;
  const auto named = [](const std::vector<std::string>& table, unsigned i) { return i > 0 && i < table.size(); };

  EditFace out;
  for (int i = 0; i < 3; ++i) out.hairColor[i] = float(((color >> (14 + 6 * i)) & 63) << 2) / 255.0f;
  const unsigned skinColor = (skinWord >> 8) & 7, skinType = (skinWord >> 11) & 31;
  out.skinPicture = int((skinColor ? skinColor : 1) * 100 + (skinType < 6 ? skinType : 0));

  // Layers: eyebrow 1..24 in three widths, beard 0..19, the lids by their number and the skin's colour.
  const uint32_t stubble = word(0x30), lids = word(0x24);
  const unsigned brow = (((lids >> 16) & 31) * 3 + (kind >> 30)) * 3 + ((kind >> 14) & 3);
  static constexpr const char* BROW_WIDTH[] = {"Middle", "Thick", "Thin"};  // the exe's table 0x143518000
  out.brow = Number("Eyebrow%03u", brow / 3 + 1) + BROW_WIDTH[brow % 3];
  for (int i = 0; i < 3; ++i) {
    out.browColor[i] = float(((kind >> (8 + 8 * i)) & 63) << 2) / 255.0f;
    out.beardColor[i] = float(((stubble >> (12 + 6 * i)) & 63) << 2) / 255.0f;
  }
  out.browColor[3] = float((((kind >> 22) & 3) << 6) + 63) / 255.0f;
  out.beard = Number("Beard%02u", (skinWord >> 19) & 31);
  out.upperLid = Number("EyelidU%02u", (skinWord >> 27) + 1) + Number("C%u", out.skinPicture / 100);
  out.lowerLid = Number("EyelidL%02u", (lids & 15) + 1) + Number("C%u", out.skinPicture / 100);

  if (category == SPECIAL) {
    if (!special) return std::nullopt;
    out.hair = out.parts = out.partsMaps = Number("sp_ty%03u", special);
    out.shell = "S_" + out.hair;
    return out;
  }
  const bool curled = category >= MH && category <= CR && length != SHAVED;
  if (curled && category == MH) base = CURL1;
  if (curled && (category == AF || category == DD)) base = CURL2;
  const bool shellNamed = named(names.base, base) && named(names.texture, texture) && named(names.face, face) && named(names.part, part);
  const std::string shellTail =
      shellNamed ? names.base[base] + "_" + names.texture[texture] + "_" + names.face[face] + "_" + names.part[part] : std::string();

  if (length == SHAVED) {
    if (!named(names.face, face)) return std::nullopt;
    out.hair = names.length[length] + "_" + names.face[face];
    if (shellNamed) out.shell = "S_" + names.length[length] + "_" + shellTail;
  } else {
    if (!named(names.length, length) || !named(names.category, category) || !named(names.direction, direction) || !named(names.face, face))
      return std::nullopt;
    out.hair = names.length[length] + "_" + names.category[category] + "_" + names.direction[direction] + "_";
    if (category < MH) {
      if (!named(names.tail, tail)) return std::nullopt;
      out.hair += names.tail[tail] + "_";
    }
    out.hair += names.face[face];
    if (shellNamed) out.shell = "S_" + shellTail;
  }
  if ((length == MEDIUM || length == LONG) && (size & 0x100)) out.hair += "_acc";
  // The curled styles take their strands from their own category's pictures, the others from the base's.
  const std::vector<std::string>& strands = curled ? names.category : names.base;
  const unsigned of = curled ? category : base;
  if (named(strands, of) && named(names.band, band)) {
    out.parts = strands[of] + "_" + names.band[band];
    out.partsMaps = strands[of];
  }
  return out;
}

}  // namespace pes
