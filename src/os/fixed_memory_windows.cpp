#ifdef _WIN32
// Windows lays files into memory by blocks of 64 KiB only, and PES's ranges begin and end at pages. So the ranges are kept in lists here and only
// reserved from Windows; the first touch of a page faults, and its bytes are put there then.
#include <io.h>
#include <windows.h>

#include <algorithm>
#include <map>
#include <set>

#include "os/fixed_memory.hpp"

namespace os {
namespace {

constexpr uint64_t kPage = 0x1000, kBlock = 0x10000;

struct Range {
  uint64_t bytes;
  HANDLE file;  // null: zeros
  uint64_t offset;
};
std::map<uint64_t, Range> g_laid, g_over;  // by their first addresses; g_over before g_laid
std::set<uint64_t> g_reserved_ends;        // the blocks at the ends of the reserved stretches: the next range may begin in one of them
SRWLOCK g_lock = SRWLOCK_INIT;

const std::pair<const uint64_t, Range>* In(const std::map<uint64_t, Range>& ranges, uint64_t va) {
  auto after = ranges.upper_bound(va);
  if (after == ranges.begin()) return nullptr;
  --after;
  return va < after->first + after->second.bytes ? &*after : nullptr;
}
const std::pair<const uint64_t, Range>* RangeOf(uint64_t va) {
  const auto over = In(g_over, va);
  return over ? over : In(g_laid, va);
}

MEMORY_BASIC_INFORMATION About(uint64_t va) {
  MEMORY_BASIC_INFORMATION about = {};
  VirtualQuery(reinterpret_cast<void*>(va), &about, sizeof about);
  return about;
}

bool Fill(uint64_t page, const std::pair<const uint64_t, Range>& range, uint64_t bytes) {
  if (!VirtualAlloc(reinterpret_cast<void*>(page), bytes, MEM_COMMIT, PAGE_READWRITE)) return false;
  if (!range.second.file) return true;
  const uint64_t at = range.second.offset + (page - range.first);
  OVERLAPPED place = {};
  place.Offset = DWORD(at), place.OffsetHigh = DWORD(at >> 32);
  DWORD n = 0;
  // Behind the file's end zeros, as Linux has them.
  return ReadFile(range.second.file, reinterpret_cast<void*>(page), DWORD(bytes), &n, &place) || GetLastError() == ERROR_HANDLE_EOF;
}

// The touched page and those behind it in the same block that come from the same range.
LONG CALLBACK OnFault(EXCEPTION_POINTERS* fault) {
  const EXCEPTION_RECORD& what = *fault->ExceptionRecord;
  constexpr ULONG_PTR kExecutes = 8;
  if (what.ExceptionCode != EXCEPTION_ACCESS_VIOLATION || what.NumberParameters < 2 || what.ExceptionInformation[0] == kExecutes) return EXCEPTION_CONTINUE_SEARCH;
  const uint64_t page = what.ExceptionInformation[1] & ~(kPage - 1);
  AcquireSRWLockExclusive(&g_lock);
  bool there = false;
  if (const auto range = RangeOf(page)) {
    there = About(page).State == MEM_COMMIT;  // by another thread, just now
    if (!there) {
      uint64_t end = std::min((page | (kBlock - 1)) + 1, range->first + range->second.bytes), last = page + kPage;
      while (last < end && RangeOf(last) == range && About(last).State != MEM_COMMIT) last += kPage;
      there = Fill(page, *range, last - page);
    }
  }
  ReleaseSRWLockExclusive(&g_lock);
  return there ? EXCEPTION_CONTINUE_EXECUTION : EXCEPTION_CONTINUE_SEARCH;
}

bool Reserve(uint64_t va, uint64_t bytes) {
  uint64_t first = va & ~(kBlock - 1), end = (va + bytes + kBlock - 1) & ~(kBlock - 1);
  while (first < end && g_reserved_ends.contains(first)) first += kBlock;
  while (first < end && g_reserved_ends.contains(end - kBlock)) end -= kBlock;
  if (first == end) return true;
  if (VirtualAlloc(reinterpret_cast<void*>(first), end - first, MEM_RESERVE, PAGE_READWRITE) != reinterpret_cast<void*>(first)) return false;
  g_reserved_ends.insert(first), g_reserved_ends.insert(end - kBlock);
  return true;
}

HANDLE HandleOf(std::FILE* file) { return reinterpret_cast<HANDLE>(_get_osfhandle(_fileno(file))); }

bool Lay(uint64_t va, const Range& range) {
  static const bool listens = AddVectoredExceptionHandler(1, OnFault) != nullptr;
  if (!listens) return false;
  AcquireSRWLockExclusive(&g_lock);
  const auto after = g_laid.lower_bound(va);
  const bool free = !In(g_laid, va) && (after == g_laid.end() || after->first >= va + range.bytes) && Reserve(va, range.bytes);
  if (free) g_laid.emplace(va, range);
  ReleaseSRWLockExclusive(&g_lock);
  return free;
}

}  // namespace

bool LayZeros(uint64_t va, uint64_t bytes) { return Lay(va, {bytes, nullptr, 0}); }
bool LayFile(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset) { return Lay(va, {bytes, HandleOf(file), offset}); }
bool LayFileOver(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset) {
  AcquireSRWLockExclusive(&g_lock);
  VirtualFree(reinterpret_cast<void*>(va), bytes, MEM_DECOMMIT);  // what was there is gone
  g_over[va] = {bytes, HandleOf(file), offset};
  ReleaseSRWLockExclusive(&g_lock);
  return true;
}

bool SurelyZeros(uint64_t page) {
  const auto range = RangeOf(page);
  return range && !range->second.file && About(page).State != MEM_COMMIT;
}
bool Holds(uint64_t va, uint64_t bytes) {
  for (uint64_t at = va; at < va + bytes;) {
    if (const auto range = RangeOf(at)) {
      at = range->first + range->second.bytes;
      continue;
    }
    const MEMORY_BASIC_INFORMATION about = About(at);
    if (about.State != MEM_COMMIT || about.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return false;
    at = std::max(at + kPage, uint64_t(about.BaseAddress) + about.RegionSize);
  }
  return true;
}
bool TryRead(uint64_t va, void* to, size_t bytes) {
  if (!Holds(va, bytes)) return false;
  std::copy_n(reinterpret_cast<const char*>(va), bytes, static_cast<char*>(to));
  return true;
}
bool OpenCode(uint64_t va, size_t bytes) {
  DWORD before = 0;
  return VirtualProtect(reinterpret_cast<void*>(va), bytes, PAGE_EXECUTE_READWRITE, &before);
}

bool KeepClear(char**) { return true; }  // the program's own address is the linker's choice (CMakeLists.txt), and Windows puts its memory below 4 GiB

}  // namespace os
#endif
