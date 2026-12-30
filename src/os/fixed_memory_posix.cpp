#ifndef _WIN32
#include <sys/mman.h>
#include <sys/personality.h>
#include <sys/resource.h>
#include <sys/uio.h>
#include <unistd.h>

#include <vector>

#include "os/fixed_memory.hpp"

namespace os {
namespace {

constexpr uint64_t kPage = 0x1000;

bool Lay(uint64_t va, uint64_t bytes, int flags, int file, uint64_t offset) {
  void* const there = reinterpret_cast<void*>(va);
  return mmap(there, bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_NORESERVE | flags, file, off_t(offset)) == there;
}

}  // namespace

bool LayZeros(uint64_t va, uint64_t bytes) { return Lay(va, bytes, MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0); }
bool LayFile(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset) { return Lay(va, bytes, MAP_FIXED_NOREPLACE, fileno(file), offset); }
bool LayFileOver(uint64_t va, uint64_t bytes, std::FILE* file, uint64_t offset) { return Lay(va, bytes, MAP_FIXED, fileno(file), offset); }

bool SurelyZeros(uint64_t) { return false; }
bool Holds(uint64_t va, uint64_t bytes) {
  static std::vector<unsigned char> present;
  present.resize((bytes + kPage - 1) / kPage);
  return mincore(reinterpret_cast<void*>(va), bytes, present.data()) == 0;
}
bool TryRead(uint64_t va, void* to, size_t bytes) {
  const iovec here{to, bytes}, there{reinterpret_cast<void*>(va), bytes};
  return process_vm_readv(getpid(), &here, 1, &there, 1, 0) == ssize_t(bytes);
}
bool OpenCode(uint64_t va, size_t bytes) {
  const uint64_t from = va & ~(kPage - 1);
  return mprotect(reinterpret_cast<void*>(from), va + bytes - from, PROT_READ | PROT_WRITE | PROT_EXEC) == 0;
}

bool KeepClear(char** argv) {
  // PES recurses some 17,500 deep in its own start (0x1400C4A12), and a translated frame is some 480 bytes: 8 MB, all of the usual stack. Linux
  // grows the main stack as far as the limit allows at that moment, so raising it here is enough. 64 MB, as the Windows programs have.
  constexpr rlim_t kStack = 64u << 20;
  rlimit stack{};
  if (getrlimit(RLIMIT_STACK, &stack) != 0) return false;
  if (stack.rlim_cur < kStack) {
    stack.rlim_cur = stack.rlim_max < kStack ? stack.rlim_max : kStack;
    if (setrlimit(RLIMIT_STACK, &stack) != 0) return false;
  }
  constexpr unsigned long kAskOnly = 0xFFFFFFFF;
  const int now = personality(kAskOnly);
  if (now & ADDR_NO_RANDOMIZE) return true;
  if (personality((unsigned long)(now) | ADDR_NO_RANDOMIZE) == -1) return false;
  execv("/proc/self/exe", argv);
  return false;
}

}  // namespace os
#endif
