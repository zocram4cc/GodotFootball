// A menu container (TXP2): its texture sheets, the regions in them, its movies and their shapes.
#include "pes/afp.hpp"

#include <algorithm>
#include <cstring>
#include <stdexcept>

#include "pes/afp_bytes.hpp"
#include "pes/afp_movie.hpp"

namespace pes::afp {
namespace {

constexpr uint32_t kContainerMagic = 0x54585032, kTextureMagic = 0x54584454;  // "TXP2", "TXDT"
enum Feature : uint32_t { kPacked = 0x04, kObfuscated = 0x20 };
enum TextureFormat { kArgb8 = 0x15, kDxt1Be = 0x16, kDxt5Be = 0x1A };

// LZSS: a 4096-byte window that starts at 4078; a set bit of the control byte is a literal.
std::vector<uint8_t> Lz(const Bytes& f, size_t at) {
  const size_t size = (size_t(f.u32(at)) + 3) & ~size_t(3), packed = f.u32(at + 4);
  if (packed == 0) {
    const auto plain = f.Cut(at + 8, size);
    return {plain.begin(), plain.end()};
  }
  const Bytes in{f.Cut(at + 8, packed)};
  constexpr size_t kMaxBytes = 1u << 28;
  if (size > kMaxBytes) throw std::runtime_error("a texture is too large");
  std::vector<uint8_t> out;
  out.reserve(size);
  uint8_t window[4096] = {};
  size_t w = 4078, p = 0;
  const auto put = [&](uint8_t v) {
    out.push_back(v);
    window[w] = v;
    w = (w + 1) & 0xFFF;
  };
  while (p < packed && out.size() < size) {
    uint8_t control = in.u8(p++);
    for (int i = 0; i < 8 && out.size() < size && p < packed; ++i, control >>= 1) {
      if (control & 1) {
        put(in.u8(p++));
        continue;
      }
      const uint8_t lo = in.u8(p), hi = in.u8(p + 1);
      p += 2;
      size_t from = size_t((hi & 0xF0) << 4 | lo);
      for (int n = (hi & 0x0F) + 3; n > 0 && out.size() < size; --n, from = (from + 1) & 0xFFF) put(window[from]);
    }
  }
  return out;
}

Sheet ReadSheet(const std::vector<uint8_t>& raw) {
  constexpr size_t kHeader = 64;
  const Bytes f{raw, true};
  if (f.u32(0) != kTextureMagic) throw std::runtime_error("a texture is no big-endian TXDT");
  Sheet s;
  s.width = f.u16(16);
  s.height = f.u16(18);
  const uint32_t format = f.u32(20) & 0xFF;
  const size_t blocks = size_t((s.width + 3) / 4) * size_t((s.height + 3) / 4);
  // The header's own length is not to be trusted: packs leave the one of the texture they replaced.
  const size_t bytes = format == kArgb8 ? size_t(s.width) * size_t(s.height) * 4 : format == kDxt5Be ? blocks * 16 : format == kDxt1Be ? blocks * 8 : 0;
  if (!bytes) throw std::runtime_error("texture format " + std::to_string(format) + " is not known");
  const auto pixels = f.Cut(kHeader, bytes);
  s.pixels.assign(pixels.begin(), pixels.end());
  if (format == kArgb8)
    for (size_t i = 0; i < bytes; i += 4) std::rotate(&s.pixels[i], &s.pixels[i] + 1, &s.pixels[i] + 4);
  else {
    s.format = format == kDxt5Be ? Sheet::Format::kDxt5 : Sheet::Format::kDxt1;
    for (size_t i = 0; i < bytes; i += 2) std::swap(s.pixels[i], s.pixels[i + 1]);
  }
  return s;
}

std::vector<std::string> ReadNames(const Bytes& f, size_t at) {  // "NAMP": names by entry number
  std::vector<std::string> names(f.u32(at + 16) <= f.b.size() ? f.u32(at + 16) : 0);
  const size_t from = f.u32(at + 24);
  for (size_t i = 0; i < names.size(); ++i) {
    const size_t entry = f.u32(from + 12 * i + 4);
    if (entry < names.size()) names[entry] = f.Text(f.u32(from + 12 * i + 8));
  }
  return names;
}

std::string RegionName(std::string image) {  // the movie writes '_' where the sheet has '-'
  std::replace(image.begin(), image.end(), '_', '-');
  return image;
}

// A list of the container's: how many entries, and where.
struct List {
  size_t first = 0, second = 0;
};
struct Contents {
  List sheets, regions, movies, shapes;
  size_t region_names = 0, swaps = 0;
};

// Each feature's words in the header, in the order of the bits: a list is a count and an offset, a map an offset.
Contents ReadContents(const Bytes& f, uint32_t features) {
  size_t head = 24;
  const auto list = [&](uint32_t bit) {
    List r;
    if (features & bit) r = {f.u32(head), f.u32(head + 4)}, head += 8;
    return r;
  };
  const auto map = [&](uint32_t bit) {
    size_t r = 0;
    if (features & bit) r = f.u32(head), head += 4;
    return r;
  };
  Contents c;
  c.sheets = list(0x1);
  map(0x2);
  c.regions = list(0x8);
  c.region_names = map(0x10);
  list(0x40), map(0x80), list(0x100), map(0x200), map(0x400);
  c.movies = list(0x800);
  map(0x1000);
  c.shapes = list(0x2000);
  map(0x4000), map(0x8000), map(0x10000);
  c.swaps = map(0x20000);
  return c;
}

void ReadRegions(const Bytes& f, const Contents& c, Container& out) {
  const std::vector<std::string> names = c.regions.first ? ReadNames(f, c.region_names) : std::vector<std::string>();
  for (size_t i = 0; i < c.regions.first && i < names.size(); ++i) {
    const size_t at = c.regions.second + 10 * i;  // the centres of its first and last pixels, in half pixels: left, top, right, bottom
    const auto edge = [&](size_t k, float out) { return float(f.u16(at + k)) / 2 + out; };
    const Region r{f.u16(at), edge(2, -0.5f), edge(4, -0.5f), edge(6, 0.5f), edge(8, 0.5f)};
    if (size_t(r.sheet) < out.sheets.size()) out.regions[RegionName(names[i])] = r;
  }
}

void ReadMovies(const Bytes& f, const Contents& c, Container& out) {
  for (size_t i = 0; i < c.movies.first; ++i) {
    const size_t at = c.movies.second + 12 * i, swap = c.swaps + 12 * i;
    const std::string name = f.Text(f.u32(at));
    out.movies[name] = ReadMovie(name, f.Cut(f.u32(at + 8), f.u32(at + 4)), {f.Cut(f.u32(swap + 8), f.u32(swap + 4))});
  }
}

// The rectangles the movies' shapes are.
void ReadShapes(const Bytes& f, const Contents& c, Container& out) {
  for (size_t i = 0; i < c.shapes.first; ++i) {  // "GE2D": the corners of the rectangle
    const size_t at = c.shapes.second + 12 * i;
    const std::string name = f.Text(f.u32(at));
    const size_t cut = name.rfind("_shape");
    const auto movie = cut == std::string::npos ? out.movies.end() : out.movies.find(name.substr(0, cut));
    if (movie == out.movies.end()) continue;
    const Bytes g{f.Cut(f.u32(at + 8), f.u32(at + 4)), true};
    const auto number = [&](size_t o) { const uint32_t v = g.u32(o); float n; std::memcpy(&n, &v, sizeof n); return n; };
    float width = 0, height = 0;
    const size_t corners = g.u16(20), from = g.u32(32);
    for (size_t c = 0; c < corners; ++c) width = std::max(width, number(from + 8 * c)), height = std::max(height, number(from + 8 * c + 4));
    // The draw command: a byte of kind, a byte of flags, the texture, the counts, then with flag 8 the fill's r g b a.
    constexpr uint32_t kHasColour = 0x08;
    Colour fill{0, 0, 0, 0};
    if (const size_t draw = g.u32(48); g.u32(draw) >> 16 & kHasColour) {
      const uint32_t rgba = g.u32(draw + 8);
      const auto part = [&](int shift) { return float(rgba >> shift & 0xFF) / 255.0f; };
      fill = {part(24), part(16), part(8), part(0)};
    }
    movie->second.shapes[std::atoi(name.c_str() + cut + 6)] = {width, height, fill};
  }
}

}  // namespace

std::optional<Container> LoadContainer(std::span<const uint8_t> file, std::string* error) try {
  const std::vector<uint8_t> raw = Unpack(file);
  const Bytes f{raw, true};
  if (f.u32(0) != kContainerMagic) throw std::runtime_error("no TXP2");
  const uint32_t features = f.u32(20);
  if (!(features & kPacked) || (features & kObfuscated)) throw std::runtime_error("the container is packed in a way PES 2021's are not");
  const Contents contents = ReadContents(f, features);
  Container out;
  for (size_t i = 0; i < contents.sheets.first; ++i) out.sheets.push_back(ReadSheet(Lz(f, f.u32(contents.sheets.second + 12 * i + 8))));
  ReadRegions(f, contents, out);
  ReadMovies(f, contents, out);
  ReadShapes(f, contents, out);
  return out;
} catch (const std::runtime_error& e) {
  if (error) *error = e.what();
  return std::nullopt;
}

}  // namespace pes::afp
