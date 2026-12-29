#include "pes_match_process.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "os/program.hpp"
#include "pes_dispatch.hpp"
#include "pes_match_refused.hpp"

PES_LINKS_THE_LAYER  // pes_match and its development builds

CapturedContext g_capture;
PesState g_cpu;
int g_frame_number = 0;
uint64_t g_seed = 0;
bool g_match_is_new = false;

void Die(const char* what, unsigned long long at) {
  std::fprintf(stderr, "pes_match: %s (%#llx)\n", what, at);
  std::_Exit(1);
}

namespace {
const char* g_refused_path;  // null without PES_REFUSED
RefusedAccesses g_refused;
void NoteRefused(uint64_t address, unsigned bytes, bool write, const void* site) {
  g_refused.Add(address, bytes, write, uint64_t(static_cast<const char*>(site) - os::ProgramStart()), g_frame_number);
}
}  // namespace

void ListenForRefused() {
  if ((g_refused_path = std::getenv("PES_REFUSED"))) PesMem::miss = NoteRefused, WriteRefused();
}
void WriteRefused() {
  if (g_refused_path) g_refused.Write(g_refused_path);
}

void CopyText(uint64_t string, char* to, size_t room) {
  const std::string_view text = MsvcString(string);
  std::memset(to, 0, room);
  std::memcpy(to, text.data(), std::min(text.size(), room - 1));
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
  constexpr uint64_t kBelow_bytes = 0x100, kFifthArgument = 0x28;  // past the return address and the four registers' room
  StartFromCapture();
  // More than four go onto the stack; below the captured one, whose own room for arguments may be shorter.
  if (arguments.size() > std::size(kInRegister)) g_cpu.gpr[RSP] -= kBelow_bytes;
  size_t n = 0;
  for (uint64_t argument : arguments) {
    if (n < std::size(kInRegister)) g_cpu.gpr[kInRegister[n]] = argument;
    else Store(g_cpu.gpr[RSP] + kFifthArgument + 8 * (n - std::size(kInRegister)), argument);
    ++n;
  }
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
