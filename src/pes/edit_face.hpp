// A man without a face pack: the head PES makes of his record (docs/re/pes-re-face.md 8). What is here is which hairstyle pack
// and textures he wears, the colour of his hair and which skin picture his head takes; the form of the face is not.
#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include "pes/editsave.hpp"
#include "pes/exe.hpp"

namespace pes {

// The pieces PES puts hair names together from, read from the exe's own pointer tables.
struct HairNames {
  std::vector<std::string> category, length, base, direction, tail, texture, face, band, part;
  static std::optional<HairNames> Read(const PeImage& exe, std::string* error);
};

struct EditFace {
  std::string hair;       // face/edithair/model/<hair>/
  std::string shell;      // the scalp's picture, face/edithair/shell/; empty: none
  std::string parts;      // the strands' picture, face/edithair/parts/
  std::string partsMaps;  // the strands' normal, gloss and translucency beside it
  std::array<float, 3> hairColor{};  // as stored in the record, 0..1
  int skinPicture = 100;             // FaceSKIN<n>Montage: skin colour x 100 + skin type
  // What PES lays on that picture, file stems under face/montage/: eyebrow/, beard/, eyelid/ (upper, lower).
  std::string brow, beard, upperLid, lowerLid;
  std::array<float, 4> browColor{};  // alpha: how thick it lies
  std::array<float, 3> beardColor{};
};

// 0x141ADA5F0 (the names; the builder's arguments are the record's body, at +0x0C), 0x141AD90D0 (the skin picture's number) and
// 0x141AD7DB0 (the layers on it).
// nullopt where PES's function names no hairstyle: a field it needs is 0.
std::optional<EditFace> DecodeEditFace(const AppearanceRecord& record, const HairNames& names);

}  // namespace pes
