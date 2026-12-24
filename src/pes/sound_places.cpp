#include "pes/sound_places.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include "pes/inflate.hpp"

namespace pes {

std::optional<std::unordered_map<std::string, std::string>> ReadSoundPlaces(std::span<const uint8_t> config, std::string* error) {
  std::unordered_map<std::string, std::string> places;
  auto unwrapped = UnwrapWesys(config, "se_config.bin", error);
  if (!unwrapped) return std::nullopt;
  const std::vector<uint8_t>& u = *unwrapped;
  auto fail = [&] {
    *error = "se_config.bin: not a condition tree file";
    return std::nullopt;
  };
  auto u32 = [&](size_t at) {
    uint32_t v = 0;
    if (at + 4 <= u.size()) std::memcpy(&v, &u[at], 4);
    return v;
  };
  // A length-prefixed string at `at`, which moves past it; empty past the end.
  auto str = [&](size_t& at) {
    const uint32_t n = u32(at);
    if (at + 4 + uint64_t(n) > u.size()) {
      at = u.size();
      return std::string();
    }
    std::string s(reinterpret_cast<const char*>(u.data()) + at + 4, n);
    at += 4 + n;
    return s;
  };
  const uint32_t sections = u32(0);
  if (sections < 4 || 4 + 12 * uint64_t(sections) > u.size()) return fail();
  auto offset = [&](uint32_t i) { return size_t(u32(4 + 12 * i + 4)); };
  auto size = [&](uint32_t i) { return size_t(u32(4 + 12 * i + 8)); };
  const size_t pool = offset(sections - 1);
  // Pairs of sections, a tree's shape and then its conditions; the last two hold offsets and the leaves' cue names.
  for (uint32_t s = 0; s + 3 < sections; s += 2) {
    size_t at = offset(s);
    str(at);  // the tree's name
    const uint32_t count = u32(at);
    at += 4;
    struct Shape { std::string type, id; };
    std::vector<Shape> shapes;
    for (uint32_t n = 0; n < count && at < u.size(); ++n) {
      Shape shape;
      shape.type = str(at), shape.id = str(at);
      const uint32_t children = u32(at);
      at += 4;
      for (uint32_t c = 0; c < children && at < u.size(); ++c) {
        at += 4;
        str(at);
      }
      shapes.push_back(std::move(shape));
    }
    if (shapes.size() != count || shapes.empty()) continue;  // SE_PV, the player voices, is laid out otherwise
    const size_t begin = offset(s + 1), end = begin + size(s + 1);
    if (end > u.size() || end < begin) return fail();
    size_t from = begin;
    std::vector<std::pair<size_t, size_t>> records(shapes.size());  // each node's data, but the root's
    for (size_t n = 1; n < shapes.size(); ++n) {
      std::string key;
      for (const std::string* part : {&shapes[n].type, &shapes[n].id}) {
        const uint32_t length = uint32_t(part->size());
        key.append(reinterpret_cast<const char*>(&length), 4).append(*part);
      }
      const std::string_view data(reinterpret_cast<const char*>(u.data()), end);
      const size_t found = data.find(key, from);
      if (found == std::string_view::npos) return fail();
      records[n] = {found + key.size(), end};
      if (n > 1) records[n - 1].second = found;
      from = found + key.size();
    }
    for (size_t n = 1; n < shapes.size(); ++n) {
      if (shapes[n].type != "D") continue;  // only a leaf has a cue
      const auto [first, last] = records[n];
      const size_t name = pool + u32(first);
      if (name >= u.size()) return fail();
      const std::string cue(reinterpret_cast<const char*>(&u[name]), strnlen(reinterpret_cast<const char*>(&u[name]), u.size() - name));
      // Of the leaf's length-prefixed words, the one that names a place.
      for (size_t p = first; p + 4 <= last;) {
        const uint32_t length = u32(p);
        bool text = length >= 1 && length <= 64 && p + 4 + length <= last;
        for (uint32_t i = 0; text && i < length; ++i) text = u[p + 4 + i] >= 32 && u[p + 4 + i] < 127;
        if (!text) {
          ++p;
          continue;
        }
        const std::string_view word(reinterpret_cast<const char*>(&u[p + 4]), length);
        if (word.ends_with("_POS")) places[cue] = word;
        p += 4 + length;
      }
    }
  }
  if (places.empty()) return fail();
  return places;
}

}  // namespace pes
