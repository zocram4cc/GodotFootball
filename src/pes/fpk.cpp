// Port of GameplayFootball tools/pes21_import/fpk.py (GzsTool-compatible layout).
#include "pes/fpk.hpp"

#include <cstring>

namespace pes {
namespace {

constexpr size_t FPK_COUNTS_OFFSET = 0x24;  // u32 fileCount, u32 refCount
constexpr size_t FPK_ENTRIES_OFFSET = 0x30;
constexpr size_t FPK_ENTRY_BYTES = 48;      // offset,pad,size,pad, strOffset,pad,strLength,pad, md5[16]
constexpr size_t FPK_ENTRY_STRING = 16;     // string struct inside an entry

uint32_t Le32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }

}  // namespace

std::optional<FpkArchive> FpkArchive::Parse(std::span<const uint8_t> blob, std::string* error) {
  if (blob.size() < FPK_ENTRIES_OFFSET || std::memcmp(blob.data(), "foxfpk", 6) != 0) {
    *error = "not an fpk";
    return std::nullopt;
  }
  const uint32_t count = Le32(blob.data() + FPK_COUNTS_OFFSET);
  if (FPK_ENTRIES_OFFSET + size_t(count) * FPK_ENTRY_BYTES > blob.size()) {
    *error = "fpk entry table truncated";
    return std::nullopt;
  }
  FpkArchive fpk;
  fpk.entries.reserve(count);
  for (uint32_t i = 0; i < count; ++i) {
    const uint8_t* e = blob.data() + FPK_ENTRIES_OFFSET + size_t(i) * FPK_ENTRY_BYTES;
    FpkEntry entry{{}, Le32(e), Le32(e + 8)};
    const uint32_t strOff = Le32(e + FPK_ENTRY_STRING), strLen = Le32(e + FPK_ENTRY_STRING + 8);
    if (size_t(strOff) + strLen > blob.size() || size_t(entry.offset) > blob.size()) {
      *error = "fpk entry out of bounds";
      return std::nullopt;
    }
    // A member running past EOF keeps the bytes the file has. PES's handling is INF:
    // effect_st069_nf.fpk's XML ends at </effect> with NUL bytes before EOF.
    if (size_t(entry.offset) + entry.size > blob.size()) entry.size = uint32_t(blob.size() - entry.offset);
    std::string path(reinterpret_cast<const char*>(blob.data() + strOff), strLen);
    for (char& c : path) if (c == '\\') c = '/';
    if (auto colon = path.find(':'); colon != std::string::npos) path.erase(0, colon + 1);  // drive prefix
    path.erase(0, path.find_first_not_of('/'));
    entry.path = std::move(path);
    fpk.entries.push_back(std::move(entry));
  }
  return fpk;
}

std::optional<std::span<const uint8_t>> FpkArchive::Fox2Member(std::span<const uint8_t> blob, std::string* error) const {
  for (const auto& e : entries)
    if (e.path.size() > 5 && e.path.ends_with(".fox2")) {
      if (uint64_t(e.offset) + e.size > blob.size()) {
        if (error) *error = "fox2 member out of bounds";
        return std::nullopt;
      }
      return std::span<const uint8_t>(blob.data() + e.offset, e.size);
    }
  if (error) *error = "no .fox2 member";
  return std::nullopt;
}

std::vector<uint8_t> PackFpk(const std::vector<PackedFile>& members) {
  constexpr size_t kAlign = 16;
  constexpr uint8_t kHead[] = {'f', 'o', 'x', 'f', 'p', 'k', 0, 'w', 'i', 'n'};
  const auto align = [](size_t at) { return (at + kAlign - 1) & ~(kAlign - 1); };
  size_t at = FPK_ENTRIES_OFFSET + members.size() * FPK_ENTRY_BYTES;
  std::vector<std::pair<size_t, size_t>> places;  // of each name, of each file
  for (const PackedFile& m : members) places.push_back({at, 0}), at += m.path.size() + 1;
  for (size_t i = 0; i < members.size(); ++i) places[i].second = at = align(at), at += members[i].bytes.size();
  std::vector<uint8_t> out(align(at));
  const auto put = [&](size_t where, size_t value) {
    const auto word = uint32_t(value);
    std::memcpy(out.data() + where, &word, sizeof word);
  };
  std::memcpy(out.data(), kHead, sizeof kHead);
  put(FPK_COUNTS_OFFSET, members.size());
  for (size_t i = 0; i < members.size(); ++i) {
    const size_t entry = FPK_ENTRIES_OFFSET + i * FPK_ENTRY_BYTES;
    put(entry, places[i].second), put(entry + 8, members[i].bytes.size());
    put(entry + FPK_ENTRY_STRING, places[i].first), put(entry + FPK_ENTRY_STRING + 8, members[i].path.size());
    std::memcpy(out.data() + places[i].first, members[i].path.data(), members[i].path.size());
    if (!members[i].bytes.empty()) std::memcpy(out.data() + places[i].second, members[i].bytes.data(), members[i].bytes.size());
  }
  return out;
}

}  // namespace pes
