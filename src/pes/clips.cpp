#include "pes/clips.hpp"

#include <charconv>

#include "pes/strcode.hpp"

namespace pes {
namespace {

constexpr const char* BODY_ARCHIVE = "common/anime/FoxAnim/Body/body_anime_file";
constexpr const char* BODY_ARCHIVE_EXT = ".mtar";
constexpr int HEX_BASE = 16;

}  // namespace

std::string BodyArchivePath(int index) { return BODY_ARCHIVE + std::to_string(index) + BODY_ARCHIVE_EXT; }

uint32_t ClipId(std::string_view s) {
  if (s.size() > 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
    uint32_t v = 0;
    const auto [end, ec] = std::from_chars(s.data() + 2, s.data() + s.size(), v, HEX_BASE);
    if (ec == std::errc() && end == s.data() + s.size()) return v;
  }
  return StrCode32(s);
}

std::optional<std::vector<uint8_t>> BodyClips::Find(uint32_t hash, std::string* error) {
  for (size_t i = 0; i < size_t(kBodyArchiveCount); ++i) {
    if (i == archives_.size()) {
      auto bytes = vfs_.Read(BodyArchivePath(int(i)), error);
      if (!bytes) return std::nullopt;
      auto mtar = ParseMtar(*bytes, error);
      if (!mtar) return std::nullopt;
      archives_.push_back({std::move(*bytes), std::move(*mtar)});
    }
    const Archive& a = archives_[i];
    for (const auto& e : a.mtar.entries)
      if (e.nameHash == hash) return std::vector<uint8_t>(a.bytes.begin() + e.offset, a.bytes.begin() + e.offset + e.size);
  }
  *error = "no body clip with that hash";
  return std::nullopt;
}

std::optional<std::vector<uint8_t>> FindBodyClip(const PesVfs& vfs, uint32_t hash, std::string* error) {
  return BodyClips(vfs).Find(hash, error);
}

}  // namespace pes
