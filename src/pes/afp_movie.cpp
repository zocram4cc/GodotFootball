// A menu movie (AP2): its clips, the frames' placements, its images and shapes; and what of it the container's reader needs.
#include <algorithm>
#include <stdexcept>

#include "pes/afp.hpp"
#include "pes/afp_bytes.hpp"
#include "pes/afp_movie.hpp"

namespace pes::afp {
namespace {

constexpr float kTwip = 20.0f, kFixed = 1024.0f, kShortFixed = 32768.0f;  // a position's and a scale's unit
constexpr int kDeepestClip = 8;
enum Tag { kDefineSprite = 0x79, kPlace = 0x7F, kRemove = 0x80, kImage = 0x83, kShape = 0x84 };
// What a placement tag carries, a bit each, in the order it lies in the tag. INF for the ones that are only skipped.
enum PlaceFlag : uint32_t {
  kUpdates = 0x1, kHasSource = 0x2, kPlacesMatrix = 0x4, kPlacesColour = 0x8, kHasRatio = 0x10, kHasName = 0x20, kHasClipDepth = 0x40,
  kHasEvents = 0x80, kHasScale = 0x100, kHasSkew = 0x200, kHasMove = 0x400, kHasShortMultiply = 0x800, kHasShortAdd = 0x1000,
  kHasMultiply = 0x2000, kHasAdd = 0x4000, kHasFilters = 0x10000, kHasBlendMode = 0x20000, kHasSmallScale = 0x40000,
  kHasSmallSkew = 0x80000, kHasPivot = 0x1000000, kMoreFlags = 0x80000000,
};

struct Ap2 {
  Bytes f;
  size_t strings = 0;
  std::string name;
  Movie& out;

  std::string String(uint32_t o) const { return o ? f.Text(strings + o) : std::string(); }

  Placement ReadPlacement(size_t at, size_t size) const {
    const Bytes t{f.Cut(at, size)};
    Placement p;
    size_t o = 8;
    const uint32_t flags = t.u32(0);
    p.depth = t.u16(4);
    p.object = t.u16(6);
    p.update = flags & kUpdates;
    if (flags & kMoreFlags) o += 4;  // more flags: lights and sounds
    if (flags & kHasSource) p.source = t.u16(o), o += 2;
    if (flags & kHasRatio) o += 2;
    if (flags & kHasName) p.name = String(t.u16(o)), o += 2;
    if (flags & kHasClipDepth) p.cuts_to = t.u16(o), o += 2;
    if (flags & kHasBlendMode) o += 1;  // ponytail: the blend mode is not read; every HUD movie so far blends normally
    o = (o + 3) & ~size_t(3);
    const auto next = [&](float unit) { o += 4; return float(int32_t(t.u32(o - 4))) / unit; };
    const auto half = [&](float unit) { o += 2; return float(int16_t(t.u16(o - 2))) / unit; };
    Matrix m;
    if (flags & kHasScale) m.a = next(kFixed), m.d = next(kFixed);
    if (flags & kHasSkew) m.b = next(kFixed), m.c = next(kFixed);
    if (flags & kHasMove) m.tx = next(kTwip), m.ty = next(kTwip);
    Colour mul, add = kNoAdd;
    const auto packed = [&](Colour& c) {
      const uint32_t v = t.u32(o);
      o += 4;
      c = {float(v >> 24) / 255, float(v >> 16 & 0xFF) / 255, float(v >> 8 & 0xFF) / 255, float(v & 0xFF) / 255};
    };
    if (flags & kHasShortMultiply) for (float* c : {&mul.r, &mul.g, &mul.b, &mul.a}) *c = half(255);
    if (flags & kHasShortAdd) for (float* c : {&add.r, &add.g, &add.b, &add.a}) *c = half(255);
    if (flags & kHasMultiply) packed(mul);
    if (flags & kHasAdd) packed(add);
    if (flags & kHasEvents) o += t.u32(o + 4);       // events
    if (flags & kHasFilters) o += t.u16(o + 2);    // filters
    if (flags & kHasPivot) o += 8;             // where it turns about
    if ((flags & kHasSmallScale) && o < size) m.a = half(kShortFixed), m.d = half(kShortFixed);
    if ((flags & kHasSmallSkew) && o < size) m.b = half(kShortFixed), m.c = half(kShortFixed);
    if (flags & kPlacesMatrix) p.matrix = m;
    if (flags & kPlacesColour) p.multiply = mul, p.add = add;
    return p;
  }

  // A clip's labels, its tags (what they place) and which of them each frame runs.
  Clip ReadClip(size_t base, int depth) {
    if (depth > kDeepestClip) throw std::runtime_error("clips nest too deep");
    Clip clip;
    const size_t label_count = f.u16(base + 2), frame_count = f.u32(base + 4), tag_count = f.u32(base + 8);
    size_t label = base + f.u32(base + 12), frame = base + f.u32(base + 16), tag = base + f.u32(base + 20);
    for (size_t i = 0; i < label_count; ++i, label += 4) clip.labels[String(f.u16(label + 2))] = f.u16(label);
    std::vector<std::optional<Placement>> placed;
    for (size_t i = 0; i < tag_count; ++i) {
      const uint32_t head = f.u32(tag);
      const size_t size = head & 0x3FFFFF, at = tag + 4;
      std::optional<Placement> p;
      switch (head >> 22) {
        case kPlace: p = ReadPlacement(at, size); break;
        case kRemove: p.emplace(), p->remove = true, p->object = f.u16(at), p->depth = f.u16(at + 2); break;
        case kImage: out.images[f.u16(at + 4)] = String(f.u16(at + 6)); break;
        case kShape: out.shapes[f.u16(at + 2)] = {}; break;
        case kDefineSprite: {
          Clip inner = ReadClip(at + (f.u16(at) & 1 ? f.u32(at + 4) : 4), depth + 1);
          out.clips[f.u16(at + 2)] = std::move(inner);
          break;
        }
      }
      placed.push_back(std::move(p));
      tag += 4 + ((size + 3) & ~size_t(3));
    }
    for (size_t i = 0; i < frame_count; ++i, frame += 4) {
      const uint32_t info = f.u32(frame);
      std::vector<Placement>& now = clip.frames.emplace_back();
      for (size_t t = info & 0xFFFFF, end = t + (info >> 20); t < end && t < placed.size(); ++t)
        if (placed[t]) now.push_back(*placed[t]);
    }
    if (clip.frames.empty()) clip.frames.emplace_back();
    return clip;
  }
};

// The words are big-endian; the list says which bytes are 2-, 4- and 8-byte words.
void SwapWords(std::vector<uint8_t>& d, const Bytes& swaps) {
  size_t at = 0;
  for (size_t i = 0; i + 2 <= swaps.b.size(); i += 2) {
    const uint16_t word = Bytes{swaps.b}.u16(i);
    if (!word) break;
    const size_t kind = word >> 13, loops = word >> 7 & 0x3F;
    at += size_t(word & 0x7F) * 2;
    if (kind == 0) {
      at += 256 * loops;
      continue;
    }
    if (kind > 3) throw std::runtime_error("a movie's swap list is corrupt");
    const size_t width = size_t(1) << kind;
    for (size_t n = 0; n <= loops; ++n, at += width) {
      if (at + width > d.size()) throw std::runtime_error("a movie's swap list runs past it");
      std::reverse(d.begin() + long(at), d.begin() + long(at + width));
    }
  }
}

}  // namespace

Movie ReadMovie(const std::string& name, std::span<const uint8_t> scrambled, const Bytes& swaps) {
  std::vector<uint8_t> d(scrambled.begin(), scrambled.end());
  SwapWords(d, swaps);
  Movie movie;
  Ap2 ap2{{d}, 0, name, movie};
  if ((ap2.f.u32(0) >> 8 & 0x7F7F7F) != 0x415032) throw std::runtime_error("movie " + name + " is no AP2");
  movie.width = ap2.f.u16(18) - ap2.f.u16(16);
  movie.height = ap2.f.u16(22) - ap2.f.u16(20);
  ap2.strings = ap2.f.u32(48);
  const size_t bytes = ap2.f.u32(52);
  ap2.f.Cut(ap2.strings, bytes);
  for (size_t i = 0; i < bytes; ++i) d[ap2.strings + i] = uint8_t(d[ap2.strings + i] - (128 + i));  // the strings are scrambled by their place
  movie.root = ap2.ReadClip(ap2.f.u32(36), 0);
  return movie;
}

Matrix operator*(const Matrix& o, const Matrix& i) {
  return {o.a * i.a + o.c * i.b,  o.b * i.a + o.d * i.b,         o.a * i.c + o.c * i.d,
          o.b * i.c + o.d * i.d,  o.a * i.tx + o.c * i.ty + o.tx, o.b * i.tx + o.d * i.ty + o.ty};
}

bool Clip::StopsAt(int frame) const {
  if (frame + 1 == int(frames.size())) return !labels.empty() || frames.size() == 1;
  for (const auto& [name, at] : labels)
    if (at == frame + 1 && !(frame == 0 && name.starts_with('_'))) return true;
  return false;
}

const Clip* Movie::ClipWith(const std::string& child) const {
  for (const auto& [id, clip] : clips)
    for (const auto& frame : clip.frames)
      for (const Placement& p : frame)
        if (p.name == child) return &clip;
  return nullptr;
}

}  // namespace pes::afp
