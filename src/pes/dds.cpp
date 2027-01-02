// The DDS container as Microsoft documents it: a 124-byte header, a DX10 one after it for the newer formats, then the mip
// levels, image by image (a cube's six faces or an array's slices).
#include "pes/dds.hpp"

#include <algorithm>
#include <bit>
#include <cstring>

namespace pes {
namespace {

constexpr size_t HEADER = 128, DX10_HEADER = 20;  // the magic and DDS_HEADER; DDS_HEADER_DXT10
constexpr size_t FLAGS = 8, HEIGHT = 12, WIDTH = 16, MIP_COUNT = 28, PF_FLAGS = 80, FOURCC = 84, BIT_COUNT = 88, MASKS = 92, CAPS2 = 112;
constexpr uint32_t HAS_MIP_COUNT = 0x20000, CUBE_MAP = 0x200, VOLUME = 0x200000, ALL_FACES = 0xFC00;
constexpr uint32_t HAS_ALPHA = 0x1, ALPHA_ONLY = 0x2, HAS_FOURCC = 0x4, HAS_RGB = 0x40, LUMINANCE = 0x20000;
constexpr uint32_t DX10_CUBE = 0x4, MAX_SIDE = 16384, MAX_LAYERS = 2048;
constexpr int BLOCK = 4;

constexpr uint32_t FourCc(const char (&c)[5]) {
  return uint32_t(c[0]) | uint32_t(c[1]) << 8 | uint32_t(c[2]) << 16 | uint32_t(c[3]) << 24;
}

struct Format {
  int ftex;
  int blockBytes;  // 0 = `pixelBytes` a pixel
  int pixelBytes;
};
constexpr Format BC1{PF_DXT1, 8, 0}, BC2{PF_DXT3, 16, 0}, BC3{PF_DXT5, 16, 0}, BC4{PF_BC4, 8, 0}, BC5{PF_BC5, 16, 0},
    BC6H{PF_BC6H, 16, 0}, BC7{PF_BC7, 16, 0};

std::optional<Format> FromFourCc(uint32_t code) {
  switch (code) {
    case FourCc("DXT1"): return BC1;
    case FourCc("DXT2"): case FourCc("DXT3"): return BC2;
    case FourCc("DXT4"): case FourCc("DXT5"): return BC3;
    case FourCc("ATI1"): case FourCc("BC4U"): return BC4;
    case FourCc("ATI2"): case FourCc("BC5U"): return BC5;
    case 113: return Format{PF_RGBA16F, 0, 8};  // D3DFMT_A16B16G16R16F
    case 116: return Format{PF_RGBA32F, 0, 16};
    default: return std::nullopt;
  }
}

// DXGI_FORMAT, typed and sRGB alike. `swapRb`: stored red first, where ftex keeps blue first.
std::optional<Format> FromDxgi(uint32_t dxgi, bool* swapRb, bool* noAlpha) {
  switch (dxgi) {
    case 70: case 71: case 72: return BC1;
    case 73: case 74: case 75: return BC2;
    case 76: case 77: case 78: return BC3;
    case 79: case 80: return BC4;
    case 82: case 83: return BC5;
    case 94: case 95: return BC6H;
    case 97: case 98: case 99: return BC7;
    case 27: case 28: case 29: *swapRb = true; return Format{PF_RGBA8, 0, 4};
    case 87: case 90: case 91: return Format{PF_RGBA8, 0, 4};  // BGRA
    case 88: case 92: case 93: *noAlpha = true; return Format{PF_RGBA8, 0, 4};  // BGRX
    case 61: return Format{PF_R8, 0, 1};
    case 10: return Format{PF_RGBA16F, 0, 8};
    case 2: return Format{PF_RGBA32F, 0, 16};
    case 24: return Format{PF_R10G10B10A2, 0, 4};
    case 26: return Format{PF_R11G11B10F, 0, 4};
    default: return std::nullopt;
  }
}

// One channel of a masked pixel as a byte.
uint8_t Channel(uint32_t pixel, uint32_t mask) {
  if (!mask) return 0;
  const int shift = std::countr_zero(mask);
  const uint32_t top = mask >> shift;
  return uint8_t((uint64_t((pixel & mask) >> shift) * 255 + top / 2) / top);
}

constexpr int kAlphaBytes = 8, kSteps = 8;  // of a DXT5 block: its alpha half, the values an alpha index chooses from

// A DXT5 picture that keeps its red where alpha belongs ("RXGB"), as 8-bit BGRA without alpha.
std::vector<uint8_t> DecodeRxgb(const uint8_t* blocks, size_t width, size_t height) {
  std::vector<uint8_t> out(width * height * 4);
  for (size_t top = 0; top < height; top += BLOCK)
    for (size_t left = 0; left < width; left += BLOCK, blocks += BC3.blockBytes) {
      uint64_t alpha;
      uint16_t ends[2];
      uint32_t colours;
      std::memcpy(&alpha, blocks, sizeof alpha);
      std::memcpy(ends, blocks + kAlphaBytes, sizeof ends);
      std::memcpy(&colours, blocks + kAlphaBytes + sizeof ends, sizeof colours);
      const int a = blocks[0], b = blocks[1];
      const int between = a > b ? kSteps - 1 : kSteps - 3;  // the shorter scale leaves room for 0 and 255
      uint8_t red[kSteps] = {uint8_t(a), uint8_t(b)};
      for (int i = 2; i < kSteps; ++i) red[i] = i <= between ? uint8_t(((between + 1 - i) * a + (i - 1) * b) / between) : i == kSteps - 1 ? 255 : 0;
      uint8_t green[BLOCK], blue[BLOCK];
      for (int i = 0; i < 2; ++i) {
        const int g = ends[i] >> 5 & 0x3F, bl = ends[i] & 0x1F;
        green[i] = uint8_t(g << 2 | g >> 4), blue[i] = uint8_t(bl << 3 | bl >> 2);
      }
      for (int i = 2; i < BLOCK; ++i) {
        green[i] = uint8_t(((4 - i) * green[0] + (i - 1) * green[1]) / 3);
        blue[i] = uint8_t(((4 - i) * blue[0] + (i - 1) * blue[1]) / 3);
      }
      for (size_t y = 0; y < BLOCK; ++y)
        for (size_t x = 0; x < BLOCK; ++x) {
          if (top + y >= height || left + x >= width) continue;
          const size_t nth = y * BLOCK + x;
          const uint32_t colour = colours >> (2 * nth) & 3;
          uint8_t* p = &out[((top + y) * width + left + x) * 4];
          p[0] = blue[colour], p[1] = green[colour], p[2] = red[alpha >> (16 + 3 * nth) & 7], p[3] = 255;
        }
    }
  return out;
}

}  // namespace

bool IsDds(std::span<const uint8_t> blob) { return blob.size() >= HEADER && std::memcmp(blob.data(), "DDS ", 4) == 0; }

std::optional<FtexImage> ParseDds(std::span<const uint8_t> blob, std::string* error) {
  const auto fail = [&](const char* why) {
    *error = std::string("dds: ") + why;
    return std::nullopt;
  };
  if (!IsDds(blob)) return fail("no DDS header");
  const auto word = [&](size_t at) {
    uint32_t v;
    std::memcpy(&v, &blob[at], sizeof v);
    return v;
  };
  FtexImage out;
  const uint32_t width = word(WIDTH), height = word(HEIGHT), caps2 = word(CAPS2);
  if (width == 0 || height == 0 || width > MAX_SIDE || height > MAX_SIDE) return fail("impossible size");
  if (caps2 & VOLUME) return fail("a volume texture");
  out.width = int(width), out.height = int(height);
  out.cube = caps2 & CUBE_MAP;
  if (out.cube && (caps2 & ALL_FACES) != ALL_FACES) return fail("a cube map with faces missing");

  size_t at = HEADER;
  const uint32_t kind = word(PF_FLAGS), bits = word(BIT_COUNT);
  std::optional<Format> format;
  bool swapRb = false, noAlpha = false, is_rxgb = false;
  uint32_t mask[4] = {};  // red, green, blue, alpha of a plain layout, converted pixel by pixel
  if (kind & HAS_FOURCC && word(FOURCC) == FourCc("DX10")) {
    if (blob.size() < HEADER + DX10_HEADER) return fail("truncated DX10 header");
    format = FromDxgi(word(HEADER), &swapRb, &noAlpha);
    out.cube = word(HEADER + 8) & DX10_CUBE;
    const uint32_t layers = word(HEADER + 12);
    if (layers > MAX_LAYERS) return fail("impossible array size");
    out.layers = int(std::max(layers, 1u));
    at += DX10_HEADER;
  } else if (kind & HAS_FOURCC) {
    is_rxgb = word(FOURCC) == FourCc("RXGB");
    format = is_rxgb ? BC3 : FromFourCc(word(FOURCC));
  } else if (kind & (HAS_RGB | LUMINANCE | ALPHA_ONLY) && (bits == 8 || bits == 16 || bits == 24 || bits == 32)) {
    for (int k = 0; k < 4; ++k) mask[k] = word(MASKS + 4 * k);
    if (kind & LUMINANCE) mask[1] = mask[2] = mask[0];
    if (!(kind & (HAS_ALPHA | ALPHA_ONLY))) mask[3] = 0;
    format = Format{PF_RGBA8, 0, int(bits / 8)};
  }
  if (!format) return fail("unhandled pixel format");
  out.pixelFormat = is_rxgb ? PF_RGBA8 : format->ftex;

  const int fullChain = std::bit_width(std::max(width, height));
  out.mipCount = word(FLAGS) & HAS_MIP_COUNT ? std::clamp(int(std::min<uint32_t>(word(MIP_COUNT), 32)), 1, fullChain) : 1;
  const int images = out.cube ? 6 : out.layers;
  for (int image = 0; image < images; ++image) {
    for (int m = 0; m < out.mipCount; ++m) {
      const size_t w = std::max(1u, width >> m), h = std::max(1u, height >> m);
      const size_t bytes = format->blockBytes ? ((w + BLOCK - 1) / BLOCK) * ((h + BLOCK - 1) / BLOCK) * format->blockBytes
                                              : w * h * format->pixelBytes;
      if (bytes > blob.size() - at) {
        // A chain cut short: the levels every image has are kept.
        if (image > 0 || m == 0) return fail("truncated");
        out.mipCount = m;
        break;
      }
      const uint8_t* src = blob.data() + at;
      at += bytes;
      if (is_rxgb) {
        out.mips.push_back(DecodeRxgb(src, w, h));
        continue;
      }
      if (out.pixelFormat != PF_RGBA8) {
        out.mips.emplace_back(src, src + bytes);
        continue;
      }
      std::vector<uint8_t> bgra(w * h * 4);
      for (size_t i = 0; i < w * h; ++i) {
        uint8_t* p = &bgra[i * 4];
        uint32_t pixel = 0;
        std::memcpy(&pixel, src + i * format->pixelBytes, format->pixelBytes);
        if (mask[0] | mask[1] | mask[2] | mask[3]) {
          p[0] = Channel(pixel, mask[2]), p[1] = Channel(pixel, mask[1]), p[2] = Channel(pixel, mask[0]);
          p[3] = mask[3] ? Channel(pixel, mask[3]) : 255;
        } else {
          std::memcpy(p, &pixel, 4);
          if (swapRb) std::swap(p[0], p[2]);
          if (noAlpha) p[3] = 255;
        }
      }
      out.mips.push_back(std::move(bgra));
    }
  }
  return out;
}

}  // namespace pes
