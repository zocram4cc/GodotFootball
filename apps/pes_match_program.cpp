// pes_match_program.hpp. The file's sections do not lie on page bounds (it aligns them to 0x200), so they cannot be mapped as they are: the
// ranges are anonymous memory, and userfaultfd has each piece copied in from the file when something first touches it.
#include "pes_match_program.hpp"

#include <fcntl.h>
#include <linux/userfaultfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <thread>

namespace {

constexpr uint64_t kBase = 0x140000000, kPageBytes = 0x1000;
constexpr uint64_t kPiece = 0x10000;  // copied in at a touch: a match touches a few hundred of these
constexpr uint32_t kBuilt = 0x5F5ED4BF, kImageBytes = 0x1B97C000;  // the header's time stamp (14 September 2020) and size of the version translated
// Our addresses for the imports, one per slot: nothing is mapped there, a call to one is answered by its name.
constexpr uint64_t kImports = 0x7100000000, kImportStep = 0x10;

// Offsets in a PE32+ file's headers, and in a section header of 40 bytes and an import descriptor of 20.
constexpr size_t kPeAt = 0x3C, kSectionCount = 6, kTimeStamp = 8, kOptionalBytes = 20, kOptional = 24;
constexpr size_t kImageSize = kOptional + 56, kHeaderBytes = kOptional + 60, kImportDirectory = kOptional + 112 + 8, kMinimum = kImportDirectory + 8;
constexpr size_t kSectionBytes = 40, kSectionSize = 8, kSectionRva = 12, kSectionRawBytes = 16, kSectionRaw = 20, kDescriptorBytes = 20, kDescriptorSlots = 16;
constexpr uint64_t kOrdinal = 1ULL << 63;
constexpr size_t kHint = 2;  // an import's name follows its hint

struct Section {
  uint64_t va, held, raw;  // where it lies, how much of it the file holds, and where
  char name[9];
};
struct Mapped { uint64_t from, to; };

const uint8_t* g_file = nullptr;
std::vector<Section> g_sections;
uint32_t g_import_directory = 0;
int g_pager = -1;  // the userfaultfd; without one a range is copied whole when mapped
std::mutex g_lock;
std::vector<Mapped> g_mapped;

template <typename T>
T Load(const void* at) {
  T value;
  std::memcpy(&value, at, sizeof value);
  return value;
}

[[noreturn]] void Fail(const char* what) {
  std::fprintf(stderr, "pes_match: PES2021.exe: %s: %s\n", what, std::strerror(errno));
  std::_Exit(1);
}

// The program's bytes of [va, va + bytes) into `to`: zero where the file holds nothing.
void Read(uint64_t va, uint64_t bytes, uint8_t* to) {
  std::memset(to, 0, bytes);
  for (const Section& s : g_sections) {
    const uint64_t from = std::max(va, s.va), until = std::min(va + bytes, s.va + s.held);
    if (from < until) std::memcpy(to + (from - va), g_file + s.raw + (from - s.va), until - from);
  }
}

// The file's own bytes at an address of the program's.
const uint8_t* InFile(uint64_t va) {
  for (const Section& s : g_sections)
    if (va >= s.va && va < s.va + s.held) return g_file + s.raw + (va - s.va);
  return nullptr;
}

// Copies [from, to) in from the file. False when not all of it could be: part of it is there already, or it spans mappings.
bool Lay(uint64_t from, uint64_t to) {
  static uint8_t piece[kPiece];
  Read(from, to - from, piece);
  uffdio_copy copy{};
  copy.dst = from, copy.src = reinterpret_cast<uint64_t>(piece), copy.len = to - from;
  return !ioctl(g_pager, UFFDIO_COPY, &copy);
}

// Copies each piece in as it is first touched, for as long as the program runs.
void Serve() {
  uffd_msg message;
  while (read(g_pager, &message, sizeof message) == ssize_t(sizeof message)) {
    if (message.event != UFFD_EVENT_PAGEFAULT) continue;
    const uint64_t at = message.arg.pagefault.address;
    uint64_t from = at & ~(kPiece - 1), to = from + kPiece;
    {
      const std::lock_guard lock(g_lock);
      for (const Mapped& m : g_mapped)
        if (at >= m.from && at < m.to) from = std::max(from, m.from), to = std::min(to, m.to);
    }
    if (Lay(from, to)) continue;
    const uint64_t page = at & ~(kPageBytes - 1);  // alone: a tool's guard has split the piece's mapping
    if (Lay(page, page + kPageBytes)) continue;
    if (errno != EEXIST) Fail("a page cannot be laid down");
    uffdio_range woken{page, kPageBytes};  // another thread's touch of it was served first
    ioctl(g_pager, UFFDIO_WAKE, &woken);
  }
}

void StartPager() {
  const int fd = int(syscall(SYS_userfaultfd, O_CLOEXEC | UFFD_USER_MODE_ONLY));
  uffdio_api api{};
  api.api = UFFD_API;
  if (fd < 0 || ioctl(fd, UFFDIO_API, &api)) {  // a kernel or sandbox without it: the ranges are copied whole instead
    if (fd >= 0) close(fd);
    return;
  }
  g_pager = fd;
  std::thread(Serve).detach();
}

// The names at a table of 8-byte entries of the file, each with the slot Windows fills for it.
void Bind(uint64_t names, uint64_t slot, std::vector<Import>& imports, uint64_t& mine) {
  const uint64_t entry = Load<uint64_t>(InFile(names));
  const std::string name = entry & kOrdinal ? "#" + std::to_string(entry & 0xFFFF) : reinterpret_cast<const char*>(InFile(kBase + entry) + kHint);
  auto* held = reinterpret_cast<uint64_t*>(slot);
  if (*held >= kBase + kImageBytes) imports.push_back({*held, name});  // Windows' own: the file holds the name's place, below the base
  *held = mine;
  imports.push_back({mine, name});
  mine += kImportStep;
}

}  // namespace

bool OpenProgram(const std::string& path, std::string& why) {
  const int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
  struct stat found{};
  if (fd < 0 || fstat(fd, &found)) {
    why = path + " cannot be opened: " + std::strerror(errno);
    if (fd >= 0) close(fd);
    return false;
  }
  const size_t bytes = size_t(found.st_size);
  void* const mapped = bytes >= kPageBytes ? mmap(nullptr, bytes, PROT_READ, MAP_PRIVATE, fd, 0) : MAP_FAILED;
  close(fd);
  why = path + " is not a Windows program";
  if (mapped == MAP_FAILED) return false;
  const auto* file = static_cast<const uint8_t*>(mapped);
  const uint32_t pe = Load<uint32_t>(file + kPeAt);
  if (file[0] != 'M' || file[1] != 'Z' || pe > kPageBytes - kMinimum || std::memcmp(file + pe, "PE\0\0", 4)) return false;
  const uint8_t* const header = file + pe;
  if (Load<uint32_t>(header + kTimeStamp) != kBuilt || Load<uint32_t>(header + kImageSize) != kImageBytes) {
    why = path + " is another version of PES2021.exe than the one this project was made from (built 14 September 2020)";
    return false;
  }
  const size_t table = pe + kOptional + Load<uint16_t>(header + kOptionalBytes);
  const uint16_t count = Load<uint16_t>(header + kSectionCount);
  why = path + " is cut short";
  if (table + count * kSectionBytes > bytes) return false;
  std::vector<Section> sections{{kBase, Load<uint32_t>(header + kHeaderBytes), 0, "headers"}};
  for (uint16_t i = 0; i < count; ++i) {
    const uint8_t* const s = file + table + i * kSectionBytes;
    // As Windows lays a section: the file's bytes to the end of its last page in memory.
    const uint64_t pages = (Load<uint32_t>(s + kSectionSize) + kPageBytes - 1) & ~(kPageBytes - 1);
    Section section{kBase + Load<uint32_t>(s + kSectionRva), std::min<uint64_t>(Load<uint32_t>(s + kSectionRawBytes), pages),
                    Load<uint32_t>(s + kSectionRaw), {}};
    std::memcpy(section.name, s, 8);
    if (section.raw + section.held > bytes) return false;
    sections.push_back(section);
  }
  g_file = file, g_sections = std::move(sections), g_import_directory = Load<uint32_t>(header + kImportDirectory);
  // A dump of the running game has the same headers but lies as in memory, and its import slots hold that game's addresses.
  const uint8_t* const descriptor = InFile(kBase + g_import_directory);
  const uint8_t *const names = descriptor ? InFile(kBase + Load<uint32_t>(descriptor)) : nullptr,
                *const slots = descriptor ? InFile(kBase + Load<uint32_t>(descriptor + kDescriptorSlots)) : nullptr;
  if (!names || !slots || Load<uint64_t>(names) != Load<uint64_t>(slots)) {
    why = path + " is not the game's own PES2021.exe file (a dump of the running game, or a changed file)";
    return false;
  }
  if (g_pager < 0) StartPager();
  why.clear();
  return true;
}

uint64_t ProgramBytes() { return kImageBytes; }

bool MapProgram(uint64_t va, uint64_t bytes) {
  bytes = (bytes + kPageBytes - 1) & ~(kPageBytes - 1);
  void* const at = reinterpret_cast<void*>(va);
  if (mmap(at, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE | MAP_NORESERVE, -1, 0) != at) return false;
  if (g_pager < 0) {
    Read(va, bytes, static_cast<uint8_t*>(at));
    return true;
  }
  {
    const std::lock_guard lock(g_lock);
    g_mapped.push_back({va, va + bytes});
  }
  uffdio_register watch{};
  watch.range = {va, bytes};
  watch.mode = UFFDIO_REGISTER_MODE_MISSING;
  if (ioctl(g_pager, UFFDIO_REGISTER, &watch)) Fail("a range cannot be watched");
  return true;
}

std::vector<Import> BindImports() {
  std::vector<Import> imports;
  uint64_t mine = kImports;
  // The linker's own table, at the start of .rdata: the game's code calls through it. In the file a slot holds its name's place; a 0 ends one
  // DLL's, and behind the last comes the first word that is an address.
  for (const Section& s : g_sections) {
    if (std::strcmp(s.name, ".rdata")) continue;
    for (uint64_t slot = s.va; slot < s.va + s.held; slot += 8) {
      const uint64_t entry = Load<uint64_t>(InFile(slot));
      if (!entry) continue;
      if (!(entry & kOrdinal) && entry >= kBase) break;
      Bind(slot, slot, imports, mine);
    }
  }
  // The header's table, which Windows fills for the packer and the code it moved.
  for (uint64_t at = kBase + g_import_directory;; at += kDescriptorBytes) {
    const uint32_t names = Load<uint32_t>(InFile(at)), slots = Load<uint32_t>(InFile(at + kDescriptorSlots));
    if (!names) break;
    for (uint64_t i = 0; Load<uint64_t>(InFile(kBase + names + i)); i += 8) Bind(kBase + names + i, kBase + slots + i, imports, mine);
  }
  return imports;
}
