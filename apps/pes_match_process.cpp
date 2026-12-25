#include "pes_match_process.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>

#include "pes_dispatch.hpp"

CapturedContext g_capture;
PesState g_cpu;
int g_frame_number = 0;
uint64_t g_seed = 0;

void Die(const char* what, unsigned long long at) {
  std::fprintf(stderr, "pes_match: %s (%#llx)\n", what, at);
  std::_Exit(1);
}

void CopyText(uint64_t string, char* to, size_t room) {
  // MSVC's std::string: the text in place while its capacity is below 16, else a pointer to it; then size and capacity.
  constexpr uint64_t kSize = 0x10, kCapacity = 0x18, kInPlaceBelow = 0x10;
  const uint64_t size = At<uint64_t>(string + kSize), from = At<uint64_t>(string + kCapacity) < kInPlaceBelow ? string : At<uint64_t>(string);
  std::memset(to, 0, room);
  std::memcpy(to, reinterpret_cast<const void*>(from), std::min<uint64_t>(size, room - 1));
}

namespace {

// The registers as the state was captured with, then the call itself on the captured stack.
void StartFromCapture() {
  std::memcpy(g_cpu.gpr, g_capture.gpr, sizeof g_capture.gpr);
  std::memcpy(g_cpu.xmm, g_capture.xmm, sizeof g_capture.xmm);
}

void CallOnCapturedStack(uint64_t va) {
  const uint64_t rsp = g_cpu.gpr[RSP];
  Store<uint64_t>(rsp, 0);  // where the CPU would push the return address
  pes_dispatch_lookup(va).fn(g_cpu);
  if (g_cpu.gpr[RSP] != rsp) Die("a call returned with another stack pointer", va);
}

}  // namespace

void Run(const Call& call) {
  StartFromCapture();
  g_cpu.gpr[RCX] = call.rcx;
  g_cpu.gpr[RDX] = call.rdx;
  if (call.seconds != 0) std::memcpy(g_cpu.xmm[1], &call.seconds, sizeof call.seconds);
  CallOnCapturedStack(call.va);
}

uint64_t CallPes(uint64_t va, std::initializer_list<uint64_t> arguments) {
  constexpr Register kInRegister[] = {RCX, RDX, R8, R9};
  StartFromCapture();
  size_t n = 0;
  for (uint64_t argument : arguments) g_cpu.gpr[kInRegister[n++]] = argument;
  CallOnCapturedStack(va);
  return g_cpu.gpr[RAX];
}

uint64_t CallBack(PesState& s, uint64_t va, uint64_t rcx, uint64_t rdx) {
  constexpr uint64_t kCall_bytes = 0x40;  // the return address and the callee's room for its arguments, kept on a boundary of 16
  s.gpr[RSP] -= kCall_bytes;
  s.wr(s.gpr[RSP], 0, 8);
  s.gpr[RCX] = rcx, s.gpr[RDX] = rdx;
  pes_dispatch_lookup(va).fn(s);
  s.gpr[RSP] += kCall_bytes;
  return s.gpr[RAX];
}
