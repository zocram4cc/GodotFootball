#include "os/file.hpp"

#ifdef _WIN32
#include <io.h>
#include <windows.h>
#include <winioctl.h>
#else
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace os {

#ifdef _WIN32

std::FILE* OpenFile(const std::string& path, const char* mode) {
  const std::wstring wide(mode, mode + std::char_traits<char>::length(mode));
  return _wfopen(PathOf(path).c_str(), wide.c_str());
}
bool SeekFile(std::FILE* file, uint64_t place) { return _fseeki64(file, int64_t(place), SEEK_SET) == 0; }
uint64_t FileSize(std::FILE* file) { return uint64_t(_filelengthi64(_fileno(file))); }
bool SetFileSize(std::FILE* file, uint64_t bytes) { return std::fflush(file) == 0 && _chsize_s(_fileno(file), int64_t(bytes)) == 0; }
void LetHoles(std::FILE* file) {
  DWORD n = 0;
  DeviceIoControl(reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(file))), FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &n, nullptr);
}

FilePart MapFilePart(std::FILE* file, uint64_t offset, uint64_t size) {
  static const uint64_t grain = [] {
    SYSTEM_INFO info;
    GetSystemInfo(&info);
    return uint64_t(info.dwAllocationGranularity);
  }();
  const uint64_t begin = offset & ~(grain - 1), room = offset + size - begin;
  const HANDLE mapping = CreateFileMappingW(reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(file))), nullptr, PAGE_READONLY, 0, 0, nullptr);
  if (!mapping) return {};
  const void* const at = MapViewOfFile(mapping, FILE_MAP_READ, DWORD(begin >> 32), DWORD(begin), size_t(room));
  CloseHandle(mapping);  // the view keeps it
  if (!at) return {};
  return {std::shared_ptr<const void>(at, [](const void* p) { UnmapViewOfFile(p); }), {static_cast<const uint8_t*>(at) + (offset - begin), size_t(size)}};
}

#else

std::FILE* OpenFile(const std::string& path, const char* mode) { return std::fopen(path.c_str(), mode); }
bool SeekFile(std::FILE* file, uint64_t place) { return fseeko(file, off_t(place), SEEK_SET) == 0; }
uint64_t FileSize(std::FILE* file) {
  struct stat about;
  return fstat(fileno(file), &about) == 0 ? uint64_t(about.st_size) : 0;
}

bool SetFileSize(std::FILE* file, uint64_t bytes) { return std::fflush(file) == 0 && ftruncate(fileno(file), off_t(bytes)) == 0; }
void LetHoles(std::FILE*) {}

FilePart MapFilePart(std::FILE* file, uint64_t offset, uint64_t size) {
  const uint64_t begin = offset & ~uint64_t(sysconf(_SC_PAGESIZE) - 1), room = offset + size - begin;
  void* const at = mmap(nullptr, room, PROT_READ, MAP_PRIVATE, fileno(file), off_t(begin));
  if (at == MAP_FAILED) return {};
  return {std::shared_ptr<const void>(at, [room](const void* p) { munmap(const_cast<void*>(p), room); }), {static_cast<const uint8_t*>(at) + (offset - begin), size}};
}

#endif

}  // namespace os
