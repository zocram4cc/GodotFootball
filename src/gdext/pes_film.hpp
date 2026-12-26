// What PesHud and PesMenu share for drawing the clips of PES's films.
#pragma once

#include <map>
#include <string>
#include <vector>

#include "gdext/pes_library.hpp"
#include "pes/afp.hpp"

namespace godot {

inline constexpr double kFontUnit = 0.5;  // a text of scale 1 shows half a font pixel's size (measured on the live text nodes, pes-port-MatchHud.md 4)

inline Transform2D T(const pes::afp::Matrix& m) { return Transform2D(m.a, m.b, m.c, m.d, m.tx, m.ty); }
inline Color C(const pes::afp::Colour& c) { return Color(c.r, c.g, c.b, c.a); }

// The entry for the clip path[at]: under its own name, or as "outer/name" with a clip it lies in.
template <class V>
const V* Entry(const std::map<std::string, V>& entries, const std::vector<const std::string*>& path, size_t at) {
  if (entries.empty()) return nullptr;
  if (const auto found = entries.find(*path[at]); found != entries.end()) return &found->second;
  for (size_t outer = 0; outer < at; ++outer)
    if (const auto found = entries.find(*path[outer] + "/" + *path[at]); found != entries.end()) return &found->second;
  return nullptr;
}
// The entry for the clip path[at] under "outer/inner/name", with two of the clips it lies in.
template <class V>
const V* DeepEntry(const std::map<std::string, V>& entries, const std::vector<const std::string*>& path, size_t at) {
  if (entries.empty()) return nullptr;
  for (size_t outer = 0; outer < at; ++outer)
    for (size_t inner = outer + 1; inner < at; ++inner)
      if (const auto found = entries.find(*path[outer] + "/" + *path[inner] + "/" + *path[at]); found != entries.end()) return &found->second;
  return nullptr;
}
inline std::string KeyOf(const String& in, const String& clip) { return in.is_empty() ? FromGd(clip) : FromGd(in) + "/" + FromGd(clip); }

}  // namespace godot
