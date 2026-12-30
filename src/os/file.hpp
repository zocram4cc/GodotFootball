// What differs between Linux and Windows about files. Paths are UTF-8 text everywhere in this project; Windows wants them as UTF-16.
#pragma once

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <span>
#include <string>

namespace os {

inline std::filesystem::path PathOf(const std::string& utf8) { return std::filesystem::path(std::u8string(utf8.begin(), utf8.end())); }
inline std::string Utf8Of(const std::filesystem::path& path) {
  const std::u8string text = path.u8string();
  return std::string(text.begin(), text.end());
}

std::FILE* OpenFile(const std::string& path, const char* mode);
// Places in files beyond 2 GB too, which Windows' own `long` cannot count.
bool SeekFile(std::FILE* file, uint64_t place);
uint64_t FileSize(std::FILE* file);
bool SetFileSize(std::FILE* file, uint64_t bytes);
// What is skipped in this file from here on takes no room on the disk, where the disk can do that.
void LetHoles(std::FILE* file);
// A new file without a name, for reading and writing, gone when it is closed; in memory where the system allows. nullptr: none can be made.
std::FILE* TempFile();

// A part of a file as memory, read only; `keep` holds it. Without one: it cannot be mapped.
struct FilePart {
  std::shared_ptr<const void> keep;
  std::span<const uint8_t> bytes;
};
FilePart MapFilePart(std::FILE* file, uint64_t offset, uint64_t size);

}  // namespace os
