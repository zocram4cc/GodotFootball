#include "pes/banner.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace pes {
namespace {

// A team colour as the banners take it (0x1419C1140): into 40..230, so that no cloth is black or white. 0x142A23150.
constexpr float kClothScale = 0.745098f;
constexpr int kClothFloor = 40;
// Luma of the first colour (0x142A98150) from a half up (0x142565600) takes the dark lettering.
constexpr float kLuma[3] = {0.2125f, 0.7154f, 0.0721f}, kBright = 0.5f;
constexpr uint8_t kDarkText = 40, kLightText = 215;  // 0.157 and 0.847 of 255 (0x142A98180, 0x142A98190)
constexpr int kWidth = 1024, kHalf = 512;            // the canvases are 1024 and 512 wide, a team's half 512 high

struct Rect { float x, y, w, h; };
struct Rgb { uint8_t r, g, b; };
constexpr Rgb kWhite{255, 255, 255};

Rgb Cloth(const uint8_t (&c)[3]) {
  const auto in = [](uint8_t v) { return uint8_t(int(float(v) * kClothScale + 0.5f) + kClothFloor); };
  return {in(c[0]), in(c[1]), in(c[2])};
}

Picture Canvas(int width, int height) {
  Picture p{width, height, std::vector<uint8_t>(size_t(width) * height * 4, 255)};
  return p;
}

// `src` stretched into `at`, its colours times `tint`, over what the canvas holds by its alpha; nothing for a picture the
// install lacks. `across` x `down` texels of it go into the rectangle, the picture repeating; 0: the whole of it, once.
// Bilinear, as the card samples it.
void Draw(Picture& canvas, const Picture& src, const Rect& at, Rgb tint, int across = 0, int down = 0) {
  if (src.Empty()) return;
  if (!across) across = src.width;
  if (!down) down = src.height;
  const int x0 = std::max(int(std::lround(at.x)), 0), x1 = std::min(int(std::lround(at.x + at.w)), canvas.width);
  const int y0 = std::max(int(std::lround(at.y)), 0), y1 = std::min(int(std::lround(at.y + at.h)), canvas.height);
  const float tints[3] = {tint.r / 255.0f, tint.g / 255.0f, tint.b / 255.0f};
  for (int y = y0; y < y1; ++y) {
    for (int x = x0; x < x1; ++x) {
      const float u = std::clamp((x + 0.5f - at.x) / at.w * across - 0.5f, 0.0f, float(across - 1));
      const float v = std::clamp((y + 0.5f - at.y) / at.h * down - 0.5f, 0.0f, float(down - 1));
      const int left = int(u), up = int(v);
      const float fu = u - left, fv = v - up;
      const int u0 = left % src.width, v0 = up % src.height;
      const int u1 = std::min(left + 1, across - 1) % src.width, v1 = std::min(up + 1, down - 1) % src.height;
      const auto texel = [&](int tx, int ty) { return &src.rgba[(size_t(ty) * src.width + tx) * 4]; };
      const uint8_t *a = texel(u0, v0), *b = texel(u1, v0), *c = texel(u0, v1), *d = texel(u1, v1);
      float s[4];
      for (int k = 0; k < 4; ++k) s[k] = (a[k] * (1 - fu) + b[k] * fu) * (1 - fv) + (c[k] * (1 - fu) + d[k] * fu) * fv;
      const float alpha = s[3] / 255.0f;
      if (alpha <= 0) continue;
      uint8_t* out = &canvas.rgba[(size_t(y) * canvas.width + x) * 4];
      for (int k = 0; k < 3; ++k) out[k] = uint8_t(std::lround(s[k] * tints[k] * alpha + out[k] * (1 - alpha)));
    }
  }
}

std::string Numbered(const char* format, int number) {
  char name[32];
  std::snprintf(name, sizeof name, format, number);
  return name;
}

}  // namespace

std::array<Picture, 2> ComposeBanners(const std::array<BannerTeam, 2>& teams, const BannerPictures& load) {
  std::array<Picture, 2> out = {Canvas(kWidth, kWidth), Canvas(kWidth / 2, kWidth)};
  const Picture patterns[3] = {load("banner_pattern_01"), load("banner_pattern_02"), load("banner_pattern_03")};
  for (int side = 0; side < 2; ++side) {
    const BannerTeam& team = teams[side];
    const Rgb first = Cloth(team.colour[0]), second = Cloth(team.colour[1]);
    const bool bright = (first.r * kLuma[0] + first.g * kLuma[1] + first.b * kLuma[2]) / 255.0f >= kBright;
    const Rgb text = bright ? Rgb{kDarkText, kDarkText, kDarkText} : Rgb{kLightText, kLightText, kLightText};
    const char* ink = bright ? "b" : "w";
    const float top = float(side * kHalf);

    const Rect half{0, top, kWidth, kHalf};
    Draw(out[0], patterns[0], half, first);
    Draw(out[0], patterns[1], half, second);
    Draw(out[0], patterns[2], half, text);
    Draw(out[0], load(Numbered("b_txt_x%02d", team.slogans)), half, kWhite);
    Draw(out[0], load(Numbered((std::string("b_txt_") + ink + "%02d").c_str(), team.slogans)), half, kWhite);
    // The crest, five times (0x1419EB2xx): 128 px in four corners of the slots, 108 px at the foot on the left.
    for (const Rect& at : {Rect{898, top, 128, 128}, Rect{578, top + 128, 128, 128}, Rect{258, top + 384, 128, 128},
                           Rect{898, top + 384, 128, 128}, Rect{75.9f, top + 384, 108, 108}})
      Draw(out[0], team.crest, at, kWhite);

    // PES letters a team's own four names here when its data has any; none of the install's teams does (OPEN).
    Draw(out[1], {1, 1, {255, 255, 255, 255}}, {0, top, kWidth / 2, kHalf}, first);
    for (int part = 0; part < 4; ++part) {
      const std::string name = Numbered((std::string("b2_txt_") + ink + "%02d").c_str(), team.slogans) + Numbered("_part%02d", part);
      // PES takes 1024x256 texels of the words whatever their size (0x1419EAFEC): a smaller picture repeats.
      Draw(out[1], load(name), {0, top + float(part * 128), kWidth / 2, 128}, kWhite, 1024, 256);
    }
  }
  return out;
}

}  // namespace pes
