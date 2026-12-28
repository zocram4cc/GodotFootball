#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pes {

// ftex pixelFormat values (GF ftex.py FORMATS table). RGBA8 is stored BGRA.
enum FtexFormat {
  PF_RGBA8 = 0, PF_R8 = 1, PF_DXT1 = 2, PF_DXT3 = 3, PF_DXT5 = 4, PF_BC4 = 8, PF_BC5 = 9, PF_BC6H = 10,
  PF_BC7 = 11, PF_RGBA16F = 12, PF_RGBA32F = 13, PF_R10G10B10A2 = 14, PF_R11G11B10F = 15,
};

struct FtexImage {
  int pixelFormat = 0, width = 0, height = 0, mipCount = 0;
  bool cube = false;
  int layers = 1;  // array slices (textureType & 0x10)
  std::vector<std::vector<uint8_t>> mips;  // image-major, largest first: cube 6 x mipCount, array layers x mipCount
};

// Fox .ftex (PES 2019-2021 single-file variant, data inline).
std::optional<FtexImage> ParseFtex(std::span<const uint8_t> blob, std::string* error);

}  // namespace pes
