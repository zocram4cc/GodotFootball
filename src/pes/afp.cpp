#include "pes/afp.hpp"

#include <charconv>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <stdexcept>
#include <tuple>

#include "pes/inflate.hpp"

namespace pes::afp {
namespace {

constexpr size_t kWesysBytes = 16;
constexpr float kTwip = 20.0f, kFixed = 1024.0f, kShortFixed = 32768.0f;  // a position's and a scale's unit
enum Tag { kDefineSprite = 0x79, kPlace = 0x7F, kRemove = 0x80, kImage = 0x83, kShape = 0x84 };
enum Feature : uint32_t { kPacked = 0x04, kObfuscated = 0x20 };
enum TextureFormat { kArgb8 = 0x15, kDxt1Be = 0x16, kDxt5Be = 0x1A };

// Every read is checked: the files are the user's, and packs replace them.
struct Bytes {
  std::span<const uint8_t> b;
  bool big = false;
  template <class T>
  T At(size_t o) const {
    if (o > b.size() || sizeof(T) > b.size() - o) throw std::runtime_error("an offset lies outside the file");
    T v = 0;
    for (size_t i = 0; i < sizeof(T); ++i) v = T(v | T(T(b[o + i]) << (8 * (big ? sizeof(T) - 1 - i : i))));
    return v;
  }
  uint8_t u8(size_t o) const { return At<uint8_t>(o); }
  uint16_t u16(size_t o) const { return At<uint16_t>(o); }
  uint32_t u32(size_t o) const { return At<uint32_t>(o); }
  std::span<const uint8_t> Cut(size_t o, size_t n) const {
    if (o > b.size() || n > b.size() - o) throw std::runtime_error("a block lies outside the file");
    return b.subspan(o, n);
  }
  std::string Text(size_t o) const {
    std::string s;
    for (; u8(o); ++o) s += char(u8(o));
    return s;
  }
};

// The object inside the file: WESYS-packed or plain, its offset at +8.
std::vector<uint8_t> Unpack(std::span<const uint8_t> file) {
  std::vector<uint8_t> raw(file.begin(), file.end());
  if (file.size() > kWesysBytes && std::memcmp(file.data() + 3, WESYS_TAG, sizeof WESYS_TAG) == 0) {
    raw.clear();
    if (!Inflate(file.data() + kWesysBytes, file.size() - kWesysBytes, &raw)) throw std::runtime_error("the WESYS block is corrupt");
  }
  const uint32_t at = Bytes{raw}.u32(8);
  if (at > raw.size()) throw std::runtime_error("the object lies outside the file");
  raw.erase(raw.begin(), raw.begin() + at);
  return raw;
}

std::vector<uint8_t> Lz(const Bytes& f, size_t at) {  // a 4096-byte window that starts at 4078; a set bit is a literal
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
  if (f.u32(0) != 0x54584454) throw std::runtime_error("a texture is no big-endian TXDT");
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

// ---- a movie ----

struct Ap2 {
  Bytes f;
  size_t strings = 0;
  std::string name;
  Movie& out;

  std::string String(uint32_t o) const { return o ? f.Text(strings + o) : std::string(); }

  Placement Place(size_t at, size_t size) const {
    const Bytes t{f.Cut(at, size)};
    Placement p;
    size_t o = 8;
    const uint32_t flags = t.u32(0);
    p.depth = t.u16(4);
    p.object = t.u16(6);
    p.update = flags & 0x1;
    if (flags & 0x80000000) o += 4;  // more flags: lights and sounds
    if (flags & 0x2) p.source = t.u16(o), o += 2;
    if (flags & 0x10) o += 2;
    if (flags & 0x20) p.name = String(t.u16(o)), o += 2;
    if (flags & 0x40) o += 2;
    if (flags & 0x20000) o += 1;  // ponytail: the blend mode is not read; every HUD movie so far blends normally
    o = (o + 3) & ~size_t(3);
    const auto next = [&](float unit) { o += 4; return float(int32_t(t.u32(o - 4))) / unit; };
    const auto half = [&](float unit) { o += 2; return float(int16_t(t.u16(o - 2))) / unit; };
    Matrix m;
    if (flags & 0x100) m.a = next(kFixed), m.d = next(kFixed);
    if (flags & 0x200) m.b = next(kFixed), m.c = next(kFixed);
    if (flags & 0x400) m.tx = next(kTwip), m.ty = next(kTwip);
    Colour mul, add = kNoAdd;
    const auto packed = [&](Colour& c) {
      const uint32_t v = t.u32(o);
      o += 4;
      c = {float(v >> 24) / 255, float(v >> 16 & 0xFF) / 255, float(v >> 8 & 0xFF) / 255, float(v & 0xFF) / 255};
    };
    if (flags & 0x800) for (float* c : {&mul.r, &mul.g, &mul.b, &mul.a}) *c = half(255);
    if (flags & 0x1000) for (float* c : {&add.r, &add.g, &add.b, &add.a}) *c = half(255);
    if (flags & 0x2000) packed(mul);
    if (flags & 0x4000) packed(add);
    if (flags & 0x80) o += t.u32(o + 4);       // events
    if (flags & 0x10000) o += t.u16(o + 2);    // filters
    if (flags & 0x1000000) o += 8;             // where it turns about
    if ((flags & 0x40000) && o < size) m.a = half(kShortFixed), m.d = half(kShortFixed);
    if ((flags & 0x80000) && o < size) m.b = half(kShortFixed), m.c = half(kShortFixed);
    if (flags & 0x4) p.matrix = m;
    if (flags & 0x8) p.multiply = mul, p.add = add;
    return p;
  }

  Clip Tags(size_t base, int depth) {
    if (depth > 8) throw std::runtime_error("clips nest too deep");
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
        case kPlace: p = Place(at, size); break;
        case kRemove: p.emplace(), p->remove = true, p->object = f.u16(at), p->depth = f.u16(at + 2); break;
        case kImage: out.images[f.u16(at + 4)] = String(f.u16(at + 6)); break;
        case kShape: out.shapes[f.u16(at + 2)] = {}; break;
        case kDefineSprite: {
          Clip inner = Tags(at + (f.u16(at) & 1 ? f.u32(at + 4) : 4), depth + 1);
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

Movie ReadMovie(const std::string& name, std::span<const uint8_t> scrambled, const Bytes& swaps) {
  std::vector<uint8_t> d(scrambled.begin(), scrambled.end());
  // The words are big-endian; the list says which bytes are 2-, 4- and 8-byte words.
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
  Movie movie;
  Ap2 ap2{{d}, 0, name, movie};
  if ((ap2.f.u32(0) >> 8 & 0x7F7F7F) != 0x415032) throw std::runtime_error("movie " + name + " is no AP2");
  movie.width = ap2.f.u16(18) - ap2.f.u16(16);
  movie.height = ap2.f.u16(22) - ap2.f.u16(20);
  ap2.strings = ap2.f.u32(48);
  const size_t bytes = ap2.f.u32(52);
  ap2.f.Cut(ap2.strings, bytes);
  for (size_t i = 0; i < bytes; ++i) d[ap2.strings + i] = uint8_t(d[ap2.strings + i] - (128 + i));
  movie.root = ap2.Tags(ap2.f.u32(36), 0);
  return movie;
}

std::string RegionName(std::string image) {  // the movie writes '_' where the sheet has '-'
  std::replace(image.begin(), image.end(), '_', '-');
  return image;
}

}  // namespace

std::optional<Container> LoadContainer(std::span<const uint8_t> file, std::string* error) try {
  const std::vector<uint8_t> raw = Unpack(file);
  const Bytes f{raw, true};
  if (f.u32(0) != 0x54585032) throw std::runtime_error("no TXP2");
  const uint32_t features = f.u32(20);
  if (!(features & kPacked) || (features & kObfuscated)) throw std::runtime_error("the container is packed in a way PES 2021's are not");
  Container out;
  size_t head = 24;
  // Each feature's words in the header, in the order of the bits: a list is a count and an offset, a map an offset.
  const auto list = [&](uint32_t bit) {
    std::pair<size_t, size_t> r{0, 0};
    if (features & bit) r = {f.u32(head), f.u32(head + 4)}, head += 8;
    return r;
  };
  const auto map = [&](uint32_t bit) {
    size_t r = 0;
    if (features & bit) r = f.u32(head), head += 4;
    return r;
  };
  const auto sheets = list(0x1);
  map(0x2);
  const auto regions = list(0x8);
  const size_t region_names = map(0x10);
  list(0x40), map(0x80), list(0x100), map(0x200), map(0x400);
  const auto movies = list(0x800);
  map(0x1000);
  const auto shapes = list(0x2000);
  map(0x4000), map(0x8000), map(0x10000);
  const size_t swaps = map(0x20000);

  for (size_t i = 0; i < sheets.first; ++i) out.sheets.push_back(ReadSheet(Lz(f, f.u32(sheets.second + 12 * i + 8))));
  const std::vector<std::string> names = regions.first ? ReadNames(f, region_names) : std::vector<std::string>();
  for (size_t i = 0; i < regions.first && i < names.size(); ++i) {
    const size_t at = regions.second + 10 * i;  // the centres of its first and last pixels, in half pixels: left, top, right, bottom
    const auto edge = [&](size_t k, float out) { return float(f.u16(at + k)) / 2 + out; };
    const Region r{f.u16(at), edge(2, -0.5f), edge(4, -0.5f), edge(6, 0.5f), edge(8, 0.5f)};
    if (size_t(r.sheet) < out.sheets.size()) out.regions[RegionName(names[i])] = r;
  }
  for (size_t i = 0; i < movies.first; ++i) {
    const size_t at = movies.second + 12 * i, swap = swaps + 12 * i;
    const std::string name = f.Text(f.u32(at));
    out.movies[name] = ReadMovie(name, f.Cut(f.u32(at + 8), f.u32(at + 4)), {f.Cut(f.u32(swap + 8), f.u32(swap + 4))});
  }
  for (size_t i = 0; i < shapes.first; ++i) {  // "GE2D": the corners of the rectangle
    const size_t at = shapes.second + 12 * i;
    const std::string name = f.Text(f.u32(at));
    const size_t cut = name.rfind("_shape");
    const auto movie = cut == std::string::npos ? out.movies.end() : out.movies.find(name.substr(0, cut));
    if (movie == out.movies.end()) continue;
    const Bytes g{f.Cut(f.u32(at + 8), f.u32(at + 4)), true};
    const auto number = [&](size_t o) { const uint32_t v = g.u32(o); float n; std::memcpy(&n, &v, sizeof n); return n; };
    float width = 0, height = 0;
    const size_t corners = g.u16(20), from = g.u32(32);
    for (size_t c = 0; c < corners; ++c) width = std::max(width, number(from + 8 * c)), height = std::max(height, number(from + 8 * c + 4));
    movie->second.shapes[std::atoi(name.c_str() + cut + 6)] = {width, height};
  }
  return out;
} catch (const std::runtime_error& e) {
  if (error) *error = e.what();
  return std::nullopt;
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

// ---- a showing ----

Player::Player(const Movie& movie) : movie_(movie), root_(Make(movie.root)) {}

std::unique_ptr<Player::Node> Player::Make(const Clip& clip) const {
  auto node = std::make_unique<Node>();
  node->clip = &clip;
  Go(*node, 0);
  return node;
}

// The display list of a frame is what the frames up to it have placed. A child that is already there stays the same one.
void Player::Go(Node& node, int frame) const {
  const bool on = frame == node.frame + 1 && !node.children.empty();
  std::map<int, Child> before;
  if (!on) before.swap(node.children);
  for (int f = on ? frame : 0; f <= frame; ++f)
    for (const Placement& p : node.clip->frames[size_t(f)]) {
      if (p.remove) {
        node.children.erase(p.depth);
        continue;
      }
      const auto at = node.children.find(p.depth);
      if (p.source < 0 || p.update) {
        if (at == node.children.end()) continue;
        Placement& now = at->second.placed;
        if (p.matrix) now.matrix = p.matrix;
        if (p.multiply) now.multiply = p.multiply, now.add = p.add;
        if (p.source < 0 || p.source == now.source) continue;
      }
      Child child{p, nullptr};
      const auto was = before.find(p.depth);
      if (was != before.end() && was->second.node && was->second.placed.source == p.source && was->second.placed.object == p.object)
        child.node = std::move(was->second.node);
      else if (const auto clip = movie_.clips.find(p.source); clip != movie_.clips.end())
        child.node = Make(clip->second);
      node.children[p.depth] = std::move(child);
    }
  node.frame = frame;
  node.playing = !node.clip->StopsAt(frame);
}

bool Player::Advance(Node& node) const {
  bool moved = node.playing;
  if (node.playing) Go(node, (node.frame + 1) % int(node.clip->frames.size()));
  for (auto& [depth, child] : node.children)
    if (child.node && Advance(*child.node)) moved = moved || !child.node->clip->labels.empty();
  return moved;
}
void Player::Advance() { Advance(*root_); }

void Player::Finish() {
  constexpr int kLongest_frames = 600;
  for (int i = 0; i < kLongest_frames && Advance(*root_); ++i) {}
}

void Player::Hold(Node& node, const std::string& name, const std::string& clip, const std::string& in, float part) const {
  for (auto& [depth, child] : node.children) {
    if (!child.node) continue;
    if (name == in && child.placed.name == clip) {
      Go(*child.node, int(std::lround(std::clamp(part, 0.f, 1.f) * float(child.node->clip->frames.size() - 1))));
      child.node->playing = false;
    } else {
      Hold(*child.node, child.placed.name, clip, in, part);
    }
  }
}
void Player::Hold(const std::string& clip, const std::string& in, float part) { Hold(*root_, "", clip, in, part); }

void Player::Play(Node& node, const std::string& label, const std::string& in) const {
  if (const auto at = node.clip->labels.find(label); in.empty() && at != node.clip->labels.end() && at->second < int(node.clip->frames.size())) Go(node, at->second);
  for (auto& [depth, child] : node.children)
    if (child.node) Play(*child.node, label, child.placed.name == in ? "" : in);
}
void Player::Play(const std::string& label, const std::string& in) { Play(*root_, label, in); }

void Player::Draw(const Node& node, const Matrix& matrix, const Colour& multiply, const Colour& add, std::vector<const std::string*>& path,
                  std::vector<Drawn>& out) const {
  for (const auto& [depth, child] : node.children) {
    const Placement& p = child.placed;
    const Matrix m = p.matrix ? matrix * *p.matrix : matrix;
    const Colour by = p.multiply.value_or(Colour{}), plus = p.add.value_or(kNoAdd);
    const Colour mul{multiply.r * by.r, multiply.g * by.g, multiply.b * by.b, multiply.a * by.a};
    const Colour sum{add.r + multiply.r * plus.r, add.g + multiply.g * plus.g, add.b + multiply.b * plus.b, add.a + multiply.a * plus.a};
    if (child.node) {
      if (!p.name.empty()) path.push_back(&p.name);
      Draw(*child.node, m, mul, sum, path, out);
      if (!p.name.empty()) path.pop_back();
      continue;
    }
    Drawn d;
    d.path = path;
    d.matrix = m;
    d.multiply = mul;
    d.add = sum;
    if (const auto image = movie_.images.find(p.source); image != movie_.images.end()) d.image = &image->second;
    else if (const auto shape = movie_.shapes.find(p.source); shape != movie_.shapes.end()) std::tie(d.width, d.height) = shape->second;
    else continue;
    out.push_back(std::move(d));
  }
}
std::vector<Player::Drawn> Player::Draw() const {
  std::vector<Drawn> out;
  std::vector<const std::string*> path;
  Draw(*root_, {}, {}, kNoAdd, path, out);
  return out;
}

// ---- the font ----

constexpr size_t kGlyphRecord = 16;

std::optional<Font> Font::Load(std::span<const uint8_t> file, std::string* error) try {
  Font font;
  font.data_ = Unpack(file);
  const Bytes f{font.data_};
  if (f.u32(0) != 0x544E4657) throw std::runtime_error("no WFNT");
  const int bits = f.u8(8);
  if (bits != 4 && bits != 32) throw std::runtime_error("the font holds neither 4 nor 32 bits a pixel");
  font.coloured_ = bits == 32;
  const size_t count = f.u32(12), records = f.u32(20);
  for (size_t i = 0; i < count; ++i) font.records_[f.u32(records + kGlyphRecord * i)] = uint32_t(records + kGlyphRecord * i);
  return font;
} catch (const std::runtime_error& e) {
  if (error) *error = e.what();
  return std::nullopt;
}

const uint8_t* Font::RecordOf(uint32_t utf8) const {
  const auto at = records_.find(utf8);
  return at == records_.end() ? nullptr : data_.data() + at->second;
}

std::optional<Glyph> Font::Find(uint32_t utf8) const {
  const uint8_t* r = RecordOf(utf8);
  if (!r) return std::nullopt;
  Glyph g{r[6], r[7], int8_t(r[8]), r[9], r[10], {}, {}};
  const size_t from = Bytes{data_}.u32(size_t(r - data_.data()) + 12), row = coloured_ ? size_t(g.width) * 4 : size_t(g.width + 1) / 2;
  if (from + row * size_t(g.height) > data_.size()) return std::nullopt;
  if (coloured_) {
    g.rgba.assign(data_.begin() + ptrdiff_t(from), data_.begin() + ptrdiff_t(from + row * size_t(g.height)));
    return g;
  }
  g.coverage.resize(size_t(g.width) * size_t(g.height));
  for (int y = 0; y < g.height; ++y)
    for (int x = 0; x < g.width; ++x) {
      const uint8_t pair = data_[from + row * size_t(y) + size_t(x) / 2];
      g.coverage[size_t(y) * size_t(g.width) + size_t(x)] = uint8_t((x & 1 ? pair >> 4 : pair & 0xF) * 0x11);
    }
  return g;
}

std::vector<Run> Runs(const std::string& text) {
  constexpr char kTag[] = "\x11" "c";
  constexpr size_t kTagStart = 2, kDigits = 8;
  constexpr float kFull = 255;
  std::vector<Run> runs(1);
  for (size_t i = 0; i < text.size();) {
    uint32_t rgba = 0;
    const char *from = text.data() + i + kTagStart, *to = from + kDigits;
    if (text.compare(i, kTagStart, kTag) == 0 && i + kTagStart + kDigits <= text.size() && std::from_chars(from, to, rgba, 16).ptr == to) {
      const auto part = [&](int shift) { return float(rgba >> shift & 0xFF) / kFull; };
      if (!runs.back().text.empty()) runs.emplace_back();
      runs.back().colour = Colour{part(24), part(16), part(8), part(0)};
      i += kTagStart + kDigits;
    } else {
      runs.back().text += text[i++];
    }
  }
  return runs;
}

std::string Plain(const std::string& text) {
  std::string plain;
  for (const Run& run : Runs(text)) plain += run.text;
  return plain;
}

std::vector<uint32_t> Font::Characters(const std::string& text) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < text.size();) {
    const uint8_t first = uint8_t(text[i]);
    const size_t bytes = first < 0x80 ? 1 : first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
    uint32_t c = 0;
    for (size_t k = 0; k < bytes && i + k < text.size(); ++k) c = c << 8 | uint8_t(text[i + k]);
    out.push_back(c);
    i += bytes;
  }
  return out;
}

std::optional<int> Font::Advance(uint32_t utf8) const {
  const uint8_t* r = RecordOf(utf8);
  return r ? std::optional<int>(r[10]) : std::nullopt;
}

int Font::Width(const std::string& text) const {
  int width = 0;
  for (uint32_t c : Characters(Plain(text))) width += Advance(c).value_or(0);
  return width;
}

}  // namespace pes::afp
