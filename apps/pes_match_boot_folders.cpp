// Windows' files and folders for PES's own start. PES reads the user's own EDIT and SYSTEM where they are, or in the folder PES_SAVES names; the rest is in
// this process's memory alone, and so is what PES writes, those two included. PES's own archives do not come through here (pes_match_files.cpp).
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include "pes_dispatch.hpp"
#include "pes_match_boot.hpp"
#include "pes_match_process.hpp"

namespace {

constexpr uint64_t kNoHandle = ~uint64_t{0};
constexpr uint32_t kNoAttributes = ~uint32_t{0}, kFolder = 0x10, kArchive = 0x20;
constexpr uint32_t kNotFound = 2, kNoPath = 3, kNoMoreFiles = 18, kExists = 183;  // GetLastError's
constexpr uint64_t kFifthArgument = 0x28;  // [rsp + 0x28] at a function's entry

// A file's bytes: this process's own, or a real file's until PES writes. A real one is mapped privately: nothing PES does to it reaches the disk.
struct Entry {
  bool folder = false;
  std::filesystem::path real;  // empty: `own` has the bytes
  std::vector<uint8_t> own;
  uint8_t* mapped = nullptr;
  uint64_t mapped_bytes = 0;

  uint64_t Size() const { return real.empty() ? own.size() : std::filesystem::file_size(real); }
  uint8_t* Bytes() {
    if (real.empty() || mapped || Size() == 0) return real.empty() ? own.data() : mapped;
    const int file = open(real.c_str(), O_RDONLY);
    void* const at = file < 0 ? MAP_FAILED : mmap(nullptr, Size(), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_NORESERVE, file, 0);
    if (file >= 0) close(file);
    if (at == MAP_FAILED) Die("a file of the user cannot be read");
    mapped_bytes = Size();
    return mapped = static_cast<uint8_t*>(at);
  }
  std::vector<uint8_t>& Own() {  // to write
    if (!real.empty()) {
      if (Bytes()) own.assign(mapped, mapped + mapped_bytes);
      real.clear();  // a view PES still has open stays valid
    }
    return own;
  }
};
struct Open { std::u16string path; uint64_t at = 0; };
struct Search { std::vector<std::u16string> names; std::u16string folder; size_t next = 0; };
std::map<std::u16string, Entry> g_entries;
std::map<uint64_t, Open> g_open;
std::map<uint64_t, Search> g_searches;
uint64_t g_next_handle = 0x1000;  // apart from the few numbers the other stand-ins hand out
uint32_t g_error = 0;

std::string g_asked;  // PES_BOOT_FILES: the last path asked for, to be told with its answer
void Answer(PesState& s, uint64_t value, uint32_t error = 0) {
  static const bool tells = std::getenv("PES_BOOT_FILES") != nullptr;
  if (tells) std::fprintf(stderr, "boot: file %s answers %llx, error %u\n", g_asked.c_str(), static_cast<unsigned long long>(value), error);
  s.gpr[RAX] = value, g_error = error;
}

// "\\?\C:\Folder\\File" and "C:/Folder/File" are one path; Windows' names have no case.
std::u16string Plain(std::u16string path) {
  constexpr std::u16string_view kLong = u"\\\\?\\";
  if (path.starts_with(kLong)) path.erase(0, kLong.size());
  std::u16string plain;
  for (char16_t c : path) {
    if (c == u'/') c = u'\\';
    if (c == u'\\' && plain.ends_with(u'\\')) continue;
    plain += char16_t(std::towlower(wint_t(c)));
  }
  while (plain.ends_with(u'\\')) plain.pop_back();
  return plain;
}

// PES 2021 keeps the user's saves in Documents\\KONAMI\\<this>\\<account>\\save.
constexpr const char* kGame = "eFootball PES 2021 SEASON UPDATE";
std::filesystem::path SavesFolder() {
  if (const char* wished = std::getenv("PES_SAVES")) return wished;
  const char* home = std::getenv("HOME");
  std::filesystem::path newest;
  std::filesystem::file_time_type when = std::filesystem::file_time_type::min();
  std::error_code none;
  for (const auto& account : std::filesystem::directory_iterator(std::filesystem::path(home ? home : ".") / "Documents/KONAMI" / kGame, none)) {
    const auto folder = account.path() / "save";
    const auto written = std::filesystem::last_write_time(folder / "SYSTEM00000000", none);
    if (!none && written > when) newest = folder, when = written;
  }
  return newest;
}
// Whatever PES calls the folder of its saves (the account's number is in the name), the first time it does: the user's files are in it.
void MountSaves(const std::u16string& path) {
  static std::u16string mounted;
  constexpr std::u16string_view kGameFolder = u"c:\\documents\\konami\\efootball pes 2021 season update\\", kSaves = u"save";
  if (!mounted.empty() || !path.starts_with(kGameFolder)) return;
  const size_t at = path.find(kSaves, kGameFolder.size());
  if (at == path.npos) return;
  mounted = path.substr(0, at + kSaves.size());
  for (size_t cut = 0; (cut = mounted.find(u'\\', cut + 1)) != mounted.npos;) g_entries[mounted.substr(0, cut)].folder = true;
  g_entries[mounted].folder = true;
  const auto real = SavesFolder();
  for (const char* name : {"EDIT00000000", "SYSTEM00000000"})
    if (std::filesystem::exists(real / name)) {
      g_entries[mounted + u'\\' + Plain(std::u16string(name, name + std::strlen(name)))].real = real / name;
      std::fprintf(stderr, "boot: the user's %s is read, not written\n", name);
    }
}
// The game runs in its own folder: what it asks for without a disk's name is there, whatever the case of the letters. Read only.
std::filesystem::path g_install;
void MountInstalled(const std::u16string& path) {
  if (path.empty() || path.find(u':') != path.npos || g_entries.contains(path)) return;
  std::filesystem::path real = g_install;
  std::error_code none;
  for (size_t from = 0, to = 0; to != path.npos; from = to + 1) {
    to = path.find(u'\\', from);
    const auto part = path.substr(from, to - from);
    if (part == u"." || part.empty()) continue;
    std::filesystem::path next;
    for (const auto& there : std::filesystem::directory_iterator(real, none))
      if (Plain(there.path().filename().u16string()) == part) next = there.path();
    if (next.empty()) return;
    real = next;
  }
  if (std::filesystem::is_directory(real)) g_entries[path].folder = true;
  else g_entries[path].real = real;
}
std::u16string Wide(uint64_t at) {
  const auto path = Plain(reinterpret_cast<const char16_t*>(at));
  MountSaves(path), MountInstalled(path);
  g_asked.assign(path.begin(), path.end());
  return path;
}
std::u16string Narrow(uint64_t at) {
  const std::string_view text = reinterpret_cast<const char*>(at);
  const auto path = Plain(std::u16string(text.begin(), text.end()));
  MountSaves(path), MountInstalled(path);
  g_asked.assign(path.begin(), path.end());
  return path;
}
std::u16string FolderOf(const std::u16string& path) { return path.substr(0, std::min(path.rfind(u'\\'), path.size())); }
bool IsFolder(const std::u16string& path) {
  if (path.size() <= 2) return path == u"c:";
  const auto entry = g_entries.find(path);
  return entry != g_entries.end() && entry->second.folder;
}

template <auto kPath>
void CreateFolder(PesState& s) {
  const auto path = kPath(s.gpr[RCX]);
  if (IsFolder(path)) return Answer(s, 0, kExists);
  // The folders on the way too: PES would make them one by one, by an error number its translated copy does not get to see.
  for (size_t cut = 0; (cut = path.find(u'\\', cut + 1)) != path.npos;) g_entries[path.substr(0, cut)].folder = true;
  g_entries[path].folder = true, Answer(s, 1);
}
template <auto kPath>
void Attributes(PesState& s) {
  const auto path = kPath(s.gpr[RCX]);
  if (IsFolder(path)) return Answer(s, kFolder);
  g_entries.contains(path) ? Answer(s, kArchive) : Answer(s, kNoAttributes, kNotFound);
}
void SetAttributes(PesState& s) { Answer(s, 1); }
// CreateFile(path, access, sharing, security, what if it is there or not, attributes, template)
template <auto kPath>
void OpenFile(PesState& s) {
  enum { kCreateNew = 1, kCreateAlways, kOpenExisting, kOpenAlways, kTruncate };
  const auto path = kPath(s.gpr[RCX]);
  const auto how = At<uint32_t>(s.gpr[RSP] + kFifthArgument);
  const bool here = g_entries.contains(path);
  if (here && how == kCreateNew) return Answer(s, kNoHandle, kExists);
  if (!here && (how == kOpenExisting || how == kTruncate)) return Answer(s, kNoHandle, kNotFound);
  if (!here && !IsFolder(FolderOf(path))) return Answer(s, kNoHandle, kNoPath);
  Entry& entry = g_entries[path];
  if (how == kCreateAlways || how == kTruncate) entry.real.clear(), entry.own.clear();
  g_open[g_next_handle] = {path}, Answer(s, g_next_handle++, here ? kExists : 0);
}
Entry* Of(uint64_t handle) {
  const auto open = g_open.find(handle);
  return open == g_open.end() ? nullptr : &g_entries[open->second.path];
}
// ReadFile and WriteFile(handle, memory, bytes, how many it became, overlapped)
void Read(PesState& s) {
  Entry* entry = Of(s.gpr[RCX]);
  if (!entry) return Answer(s, 0, kNotFound);
  uint64_t& at = g_open[s.gpr[RCX]].at;
  const uint64_t size = entry->Size();
  const auto bytes = uint32_t(std::min<uint64_t>(uint32_t(s.gpr[R8]), size - std::min(at, size)));
  if (bytes) std::memcpy(reinterpret_cast<void*>(s.gpr[RDX]), entry->Bytes() + at, bytes), at += bytes;
  if (s.gpr[R9]) Store(s.gpr[R9], bytes);
  Answer(s, 1);
}
void Write(PesState& s) {
  Entry* entry = Of(s.gpr[RCX]);
  if (!entry) return Answer(s, 0, kNotFound);
  uint64_t& at = g_open[s.gpr[RCX]].at;
  const auto bytes = uint32_t(s.gpr[R8]);
  auto& own = entry->Own();
  if (own.size() < at + bytes) own.resize(at + bytes);
  std::memcpy(own.data() + at, reinterpret_cast<const void*>(s.gpr[RDX]), bytes), at += bytes;
  if (s.gpr[R9]) Store(s.gpr[R9], bytes);
  Answer(s, 1);
}
void SizeEx(PesState& s) {
  const Entry* entry = Of(s.gpr[RCX]);
  if (!entry) return Answer(s, 0, kNotFound);
  Store(s.gpr[RDX], entry->Size()), Answer(s, 1);
}
void Size(PesState& s) {
  const Entry* entry = Of(s.gpr[RCX]);
  if (!entry) return Answer(s, kNoAttributes, kNotFound);
  if (s.gpr[RDX]) Store(s.gpr[RDX], uint32_t(entry->Size() >> 32));
  Answer(s, uint32_t(entry->Size()));
}
// SetFilePointer(handle, way, the way's upper half, from: 0 the beginning, 1 here, 2 the end)
void Move(PesState& s) {
  const Entry* entry = Of(s.gpr[RCX]);
  if (!entry) return Answer(s, kNoAttributes, kNotFound);
  uint64_t& at = g_open[s.gpr[RCX]].at;
  at = uint64_t(int64_t(s.gpr[R9] == 0 ? 0 : s.gpr[R9] == 1 ? at : entry->Size()) + int32_t(s.gpr[RDX]));
  Answer(s, uint32_t(at));
}
// CreateFileMappingW(file, security, protection, size's upper half, lower half, name), MapViewOfFile(mapping, access, offset's upper half, lower half, bytes),
// UnmapViewOfFile(memory): the memory is the file's own bytes, which nothing moves while a view is open: PES maps what it reads and writes what it makes anew.
std::map<uint64_t, std::u16string> g_mappings;
void MapFile(PesState& s) {
  const auto open = g_open.find(s.gpr[RCX]);
  if (open == g_open.end()) return Answer(s, 0, kNotFound);
  constexpr uint64_t kLowerHalf = kFifthArgument;
  const uint64_t bytes = s.gpr[R9] << 32 | At<uint32_t>(s.gpr[RSP] + kLowerHalf);
  Entry& entry = g_entries[open->second.path];
  if (entry.Size() < bytes) entry.Own().resize(bytes);
  g_mappings[g_next_handle] = open->second.path, Answer(s, g_next_handle++);
}
void View(PesState& s) {
  const auto mapping = g_mappings.find(s.gpr[RCX]);
  if (mapping == g_mappings.end()) return Answer(s, 0, kNotFound);
  Answer(s, reinterpret_cast<uint64_t>(g_entries[mapping->second].Bytes()) + (uint64_t(uint32_t(s.gpr[R8])) << 32 | uint32_t(s.gpr[R9])));
}
void Unview(PesState& s) { Answer(s, 1); }
void Close(PesState& s) {
  g_mappings.erase(s.gpr[RCX]), g_open.erase(s.gpr[RCX]), Answer(s, 1);
}
template <auto kPath>
void Delete(PesState& s) { g_entries.erase(kPath(s.gpr[RCX])) ? Answer(s, 1) : Answer(s, 0, kNotFound); }
template <auto kPath>
void Rename(PesState& s) {
  auto entry = g_entries.extract(kPath(s.gpr[RCX]));
  if (!entry) return Answer(s, 0, kNotFound);
  g_entries[kPath(s.gpr[RDX])] = std::move(entry.mapped()), Answer(s, 1);
}
bool Fits(std::u16string_view name, std::u16string_view pattern) {
  if (pattern.empty()) return name.empty();
  if (pattern[0] == u'*') return Fits(name, pattern.substr(1)) || (!name.empty() && Fits(name.substr(1), pattern));
  return !name.empty() && (pattern[0] == u'?' || pattern[0] == name[0]) && Fits(name.substr(1), pattern.substr(1));
}
// WIN32_FIND_DATAW of the search's next name; false behind the last.
bool Tell(Search& search, uint64_t data) {
  constexpr uint64_t kBytes = 0x250, kSizeLow = 0x20, kName = 0x2C;
  if (search.next == search.names.size()) return false;
  const std::u16string& name = search.names[search.next++];
  const Entry& entry = g_entries[search.folder + u'\\' + name];
  std::memset(reinterpret_cast<void*>(data), 0, kBytes);
  Store(data, entry.folder ? kFolder : kArchive), Store(data + kSizeLow, uint32_t(entry.folder ? 0 : entry.Size()));
  std::memcpy(reinterpret_cast<void*>(data + kName), name.data(), name.size() * sizeof(char16_t));
  return true;
}
void FindFirst(PesState& s) {
  const auto wanted = Wide(s.gpr[RCX]);
  Search search{{}, FolderOf(wanted)};
  const auto pattern = wanted.substr(search.folder.size() + 1);
  for (const auto& [path, entry] : g_entries)
    if (FolderOf(path) == search.folder && Fits(std::u16string_view(path).substr(search.folder.size() + 1), pattern == u"*.*" ? u"*" : pattern))
      search.names.push_back(path.substr(search.folder.size() + 1));
  if (!Tell(search, s.gpr[RDX])) return Answer(s, kNoHandle, kNotFound);
  g_searches[g_next_handle] = search, Answer(s, g_next_handle++);
}
void FindNext(PesState& s) {
  const auto search = g_searches.find(s.gpr[RCX]);
  search != g_searches.end() && Tell(search->second, s.gpr[RDX]) ? Answer(s, 1) : Answer(s, 0, kNoMoreFiles);
}
void FindClose(PesState& s) { g_searches.erase(s.gpr[RCX]), Answer(s, 1); }
void LastError(PesState& s) { s.gpr[RAX] = g_error; }

constexpr uint32_t kFolderMask = 0xFF, kCommonData = 0x23;  // CSIDL_COMMON_APPDATA; the others asked for are the user's own
void TellSpecial(uint32_t which, uint64_t to) {
  const std::u16string path = (which & kFolderMask) == kCommonData ? u"C:\\ProgramData" : u"C:\\Documents";
  g_entries[Plain(path)].folder = true;
  std::memcpy(reinterpret_cast<void*>(to), path.c_str(), (path.size() + 1) * sizeof(char16_t));
}
// SHGetFolderPathW(window, which, token, flags, path)
void SpecialFolder(PesState& s) { TellSpecial(uint32_t(s.gpr[RDX]), At<uint64_t>(s.gpr[RSP] + kFifthArgument)), s.gpr[RAX] = 0; }
// SHGetSpecialFolderPathW(window, path, which, make it)
void SpecialFolderOld(PesState& s) { TellSpecial(uint32_t(s.gpr[R8]), s.gpr[RDX]), s.gpr[RAX] = 1; }
// GetDiskFreeSpaceW(disk, sectors a cluster, bytes a sector, free clusters, clusters)
void FreeSpace(PesState& s) {
  constexpr uint32_t kSectors = 8, kSectorBytes = 512, kClusters = 1 << 26;  // 256 GB, all free
  Store(s.gpr[RDX], kSectors), Store(s.gpr[R8], kSectorBytes), Store(s.gpr[R9], kClusters), Store(At<uint64_t>(s.gpr[RSP] + kFifthArgument), kClusters);
  Answer(s, 1);
}

// Whose saves they are: PES notes the user's account number. Nobody's here.
constexpr std::u16string_view kUser = u"PC\\Player", kAccount = u"S-1-5-21-0-0-0-1000";
constexpr uint32_t kAccountBytes = 28;
// GetUserNameExW(which name, text, letters)
void UserName(PesState& s) {
  const bool fits = s.gpr[RDX] && At<uint32_t>(s.gpr[R8]) > kUser.size();
  if (fits) std::memcpy(reinterpret_cast<void*>(s.gpr[RDX]), kUser.data(), (kUser.size() + 1) * sizeof(char16_t));
  Store(s.gpr[R8], uint32_t(kUser.size() + !fits)), Answer(s, fits);
}
// LookupAccountNameW(computer, name, number, its bytes, domain, its letters, kind)
void LookUpAccount(PesState& s) {
  constexpr uint32_t kDomainLetters = 3;
  const uint64_t letters = At<uint64_t>(s.gpr[RSP] + kFifthArgument + 8);
  const bool fits = s.gpr[R8] && At<uint32_t>(s.gpr[R9]) >= kAccountBytes;
  if (fits) std::memset(reinterpret_cast<void*>(s.gpr[R8]), 0, kAccountBytes);
  if (const uint64_t domain = At<uint64_t>(s.gpr[RSP] + kFifthArgument); fits && domain) std::memcpy(reinterpret_cast<void*>(domain), u"PC", kDomainLetters * sizeof(char16_t));
  Store(s.gpr[R9], kAccountBytes), Store(letters, kDomainLetters), Answer(s, fits);
}
// ConvertSidToStringSidW(number, where its text goes)
void AccountText(PesState& s) { Store(s.gpr[RDX], reinterpret_cast<uint64_t>(kAccount.data())), Answer(s, 1); }
void Kept(PesState& s) { s.gpr[RAX] = 0; }  // LocalFree of that text

constexpr struct { std::string_view name; void (*model)(PesState&); } kModels[] = {
    {"secur32.dll!GetUserNameExW", UserName}, {"advapi32.dll!LookupAccountNameW", LookUpAccount}, {"advapi32.dll!ConvertSidToStringSidW", AccountText},
    {"kernel32.dll!LocalFree", Kept},
    {"kernel32.dll!CreateDirectoryW", CreateFolder<Wide>}, {"kernel32.dll!CreateDirectoryA", CreateFolder<Narrow>},
    {"kernel32.dll!GetFileAttributesW", Attributes<Wide>}, {"kernel32.dll!GetFileAttributesA", Attributes<Narrow>},
    {"kernel32.dll!SetFileAttributesW", SetAttributes}, {"kernel32.dll!CreateFileW", OpenFile<Wide>}, {"kernel32.dll!CreateFileA", OpenFile<Narrow>},
    {"kernel32.dll!ReadFile", Read}, {"kernel32.dll!WriteFile", Write}, {"kernel32.dll!GetFileSizeEx", SizeEx}, {"kernel32.dll!GetFileSize", Size},
    {"kernel32.dll!SetFilePointer", Move}, {"kernel32.dll!CloseHandle", Close}, {"kernel32.dll!CreateFileMappingW", MapFile},
    {"kernel32.dll!MapViewOfFile", View}, {"kernel32.dll!UnmapViewOfFile", Unview}, {"kernel32.dll!DeleteFileW", Delete<Wide>},
    {"kernel32.dll!DeleteFileA", Delete<Narrow>}, {"kernel32.dll!MoveFileW", Rename<Wide>}, {"kernel32.dll!MoveFileA", Rename<Narrow>},
    {"kernel32.dll!MoveFileExW", Rename<Wide>}, {"kernel32.dll!FindFirstFileW", FindFirst}, {"kernel32.dll!FindNextFileW", FindNext},
    {"kernel32.dll!FindClose", FindClose}, {"kernel32.dll!GetLastError", LastError}, {"kernel32.dll!GetDiskFreeSpaceW", FreeSpace},
    {"shell32.dll!SHGetFolderPathW", SpecialFolder}, {"shell32.dll!SHGetSpecialFolderPathW", SpecialFolderOld},
};

}  // namespace

void SetInstall(const char* folder) { g_install = folder; }
void (*WindowsFolders(std::string_view import))(PesState&) {
  const auto model = std::ranges::find(kModels, import, [](const auto& m) { return m.name; });
  return model == std::end(kModels) ? nullptr : model->model;
}
