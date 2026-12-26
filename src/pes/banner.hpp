#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// The fans' banners, composed as PES does at the start of a match (0x1419E95A0, docs/re/pes-re-pitch-people.md 5).
namespace pes {

struct Picture {
  int width = 0, height = 0;
  std::vector<uint8_t> rgba;
  bool Empty() const { return rgba.empty(); }
};

struct BannerTeam {
  uint8_t colour[2][3] = {};  // the team record's two, r g b (+0x444)
  int slogans = 0;            // which b_txt / b2_txt set, NN
  Picture crest;
};

// Loads a picture of common/cheer/sourceimages by its bare name; empty when the install lacks it.
using BannerPictures = std::function<Picture(const std::string&)>;

// The two atlases of the cheer packs' meshes: [0] for `banner_dumy_bsm` (1024x1024, B1 B2 A1-3 C1-3, home over away), [1] for
// `banner2_dumy_bsm` (512x1024, home 1-4, away 1-4).
std::array<Picture, 2> ComposeBanners(const std::array<BannerTeam, 2>& teams, const BannerPictures& load);

}  // namespace pes
