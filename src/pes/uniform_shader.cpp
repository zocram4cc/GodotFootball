// The values the engine hands its shaders for a kit: where the numbers and the name lie, and how the cloth's weave repeats.
#include "pes/uniform.hpp"

#include <algorithm>

namespace pes {

// Converters: every config int maps linearly, lo + v*(hi-lo)/N (realUni
// parser FUN_141ea3190 -> FUN_141e58c80 / 8d90 / 594a0 / 59150 / 59240), then
// the shader vectors of FUN_1419a44f0 (back), 4bf0 (chest), 5000 (leg) and
// 4d20 (name). Formulas and live checks: pes-kit-assembly.md 8.7.
namespace {
float Back(int v) { return 1.2f - v * 1.2f / 29.0f; }  // BackNumberY
float ChestX(int v) { return 0.4f + v * 0.20699999f / 29.0f; }
float ChestY(int v) { return 1.0f - (0.22f + v * 0.24f / 29.0f); }
float NumberSize(int v) { return 0.6f + v * 1.2f / 28.0f; }  // chest and leg
float LegH(int v, int side) { return side == 0 ? 0.96f - v * 0.19f / 29.0f : 0.04f + v * 0.19f / 29.0f; }
float LegV(int v) { return 1.0f - (0.1f + v * 0.14f / 29.0f); }
float NameY(int v) { return 1.0f - (0.95f - v * 0.37f / 39.0f); }
float NameSizeF(int v) { return 0.9f + v * 1.5f / 20.0f; }
float NameStretchF(int v) { return 0.5f + (v ? v : 3) * 0.5f / 3.0f; }  // 0 means 3
constexpr float NAME_CURVATURE[] = {0.0f, -0.002f, -0.016f, -0.019f};  // FUN_1419a4e30, by NameShape
constexpr float MARKING_UNIT = 16.0f;     // shader scale numerator
constexpr float ZERO_SIZE_SCALE = 1e-4f;  // FUN_1419a4bf0 guard for size 0
constexpr float NAME_SPACE_UNITS = 512.0f;
}  // namespace

Vec4 BackNumberScale(const KitConfig& k) {
  const float size = k.backNumberSize / 28.0f, y = Back(k.backNumberY);
  const float s = 12.0f * size - 20.0f, offset = -(0.27557f - 0.1f * y) * s;
  return {0.5f * s, s, offset, offset};
}

Vec4 ChestNumberScale(const KitConfig& k) {
  const float size = NumberSize(k.chestNumberSize);
  const float s = size != 0 ? MARKING_UNIT / size : ZERO_SIZE_SCALE;
  return {s, s, 0.5f - s * ChestX(k.chestNumberX), 0.5f - s * ChestY(k.chestNumberY)};
}

Vec4 LegNumberScale(const KitConfig& k) {
  const float x = LegH(k.legNumberH, k.legNumberSide), y = LegV(k.legNumberV);
  const float size = x > 0.5f ? -NumberSize(k.legNumberSize) : NumberSize(k.legNumberSize);  // right leg mirrors
  const float s = MARKING_UNIT / size;
  return {s, s, 0.5f - s * x, 0.5f - s * y};
}

Vec4 NameScale(const KitConfig& k, float glyphWidthSum) {
  const float sy = MARKING_UNIT / NameSizeF(k.nameSize);
  const float off = 0.5f - sy * (NameY(k.nameY) + NAME_CURVATURE[k.nameShape & 3]);
  const float w = std::min(1.0f, glyphWidthSum / 2.0f / NAME_SPACE_UNITS);
  return {w > 0 ? 4.0f / (w * NameStretchF(k.nameStretch)) : 0.0f, sy, off, off};
}

// The weave tiling of the shirt family, written by the engine from its own
// table (pes-re-uniform-params.md 1; the table's file is not located, live
// values of kits 752 and 754).
constexpr float SHIRT_WEAVE_REPEAT_X = 25.0f, SHIRT_WEAVE_REPEAT_Y = 50.0f;
// Pattern rows of pants and socks, written as constants by the engine (uniform-params 2).
constexpr float PANTS_PATTERN_ROW = 7.0f, SOCKS_PATTERN_ROW = 8.0f;

ClothPart ClothPartOf(std::string_view material, std::string_view technique, bool older) {
  constexpr std::string_view kSocks = "uni_socks", kPants = "uni_pants", kSocksTechnique = "pes3DDF_Uniform";
  if (older ? material.starts_with(kSocks) : technique == kSocksTechnique) return ClothPart::Socks;
  return material.starts_with(kPants) ? ClothPart::Pants : ClothPart::ShirtFamily;
}

Vec4 ClothRepetition(ClothPart part, int shirtPattern, Vec4 fmdl) {
  if (part == ClothPart::ShirtFamily) return {SHIRT_WEAVE_REPEAT_X, SHIRT_WEAVE_REPEAT_Y, float(shirtPattern), 0.0f};
  fmdl.z = part == ClothPart::Pants ? PANTS_PATTERN_ROW : SOCKS_PATTERN_ROW;
  return fmdl;
}

// The shirt family's wrinkle slice, written by the engine as 2 for every live shirt
// (pes-re-uniform-params.md 3). Pants' slice is pose-driven and not recovered.
constexpr float SHIRT_WRINKLE_SLICE = 2.0f;

Vec4 ClothBlendNormalX(ClothPart part, Vec4 fmdl) {
  if (part == ClothPart::ShirtFamily) fmdl.y = SHIRT_WRINKLE_SLICE;
  return fmdl;
}

}  // namespace pes
