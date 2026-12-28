// PES's small XML files, read tag by tag.
#pragma once

#include <cstdlib>
#include <string>
#include <string_view>

namespace pes {

// The value of attribute `name` in one tag.
inline std::string XmlAttribute(std::string_view tag, std::string_view name) {
  const std::string key = std::string(name) + "=\"";
  for (size_t at = tag.find(key); at != std::string_view::npos; at = tag.find(key, at + 1)) {
    if (at == 0 || (tag[at - 1] != ' ' && tag[at - 1] != '\t' && tag[at - 1] != '\n' && tag[at - 1] != '\r')) continue;
    const size_t from = at + key.size(), to = tag.find('"', from);
    return to == std::string_view::npos ? std::string() : std::string(tag.substr(from, to - from));
  }
  return {};
}

inline int XmlNumber(std::string_view tag, std::string_view name) { return std::atoi(XmlAttribute(tag, name).c_str()); }

// Calls `each` with every tag of the XML, without its brackets, and the offset past it. Comments are passed over.
template <typename F>
void XmlTags(std::string_view xml, F each) {
  constexpr std::string_view COMMENT = "<!--", COMMENT_END = "-->";
  for (size_t at = xml.find('<'); at != std::string_view::npos; at = xml.find('<', at + 1)) {
    if (xml.substr(at).starts_with(COMMENT)) {
      at = xml.find(COMMENT_END, at);
      if (at == std::string_view::npos) return;
      continue;
    }
    const size_t end = xml.find('>', at);
    if (end == std::string_view::npos) return;
    each(xml.substr(at + 1, end - at - 1), end + 1);
  }
}

}  // namespace pes
