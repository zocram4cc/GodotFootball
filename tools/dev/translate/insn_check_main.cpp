// The harness of insn_check.py: each instruction runs on the CPU, at its own address in a private mapping of the image,
// and as the translator's C++, from the same state. Both sides work on the same memory: PesMem resolves every address to
// itself (an identity view of the process), and the scratch bytes are put back between the two runs.
#include "pes_state.hpp"
#include "pes_dispatch.hpp"
#include "pes_cond.inl"
#include "pes_stubs.hpp"
#include <asm/prctl.h>
#include <fcntl.h>
#include <map>
#include <sched.h>
#include <setjmp.h>
#include <signal.h>
#include <string>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>

struct Case {
  uint64_t va;
  unsigned len;
  void (*run)(PesState&);
  const char* form;
  const char* text;
  int base, index, scale;    // the memory operand's registers (-1: none)
  int64_t disp;
  unsigned size;             // bytes the operand may touch; 0: no memory operand
  uint64_t absolute;         // a RIP-relative or absolute operand's address
  unsigned undefined;        // flags left undefined, bits in kFlag order
  int kind;                  // 1: shift or rotate, 2: string operation, 3: a gs: operand
  int width, count;          // a shift's operand width and immediate count (-1: CL)
};

PesDispatch pes_dispatch_lookup(uint64_t) { std::abort(); }
void pes_dispatch_missing(uint64_t) { std::abort(); }
void (*pes_dispatch_missing_handler)(uint64_t) = nullptr;
void (*pes_dispatch_throw_handler)(uint64_t) = nullptr;

#include "insn_cases.inc"

namespace {

constexpr uint64_t kImageBase = 0x140000000ULL;
constexpr uint32_t kMxcsr = 0x1F80;       // round to nearest, no FTZ/DAZ: the captures' control bits (MXCSR 0x1FB7)
constexpr uint64_t kScratchSize = 2048;   // the bytes compared after each run
constexpr uint64_t kGsSize = 0x3000;      // a TEB's size, for gs: operands
constexpr unsigned kFlagBits[] = {1u << 11, 1u << 7, 1u << 6, 1u << 0, 1u << 2};  // OF SF ZF CF PF in RFLAGS
constexpr const char* kFlagNames[] = {"OF", "SF", "ZF", "CF", "PF"};
constexpr uint64_t kFixedRflags = 0x202;  // IF and the always-set bit 1
constexpr unsigned kCaseLimit_s = 20;     // one instruction's trials take milliseconds: longer means it never came back

struct Cpu {
  uint64_t gpr[16];
  uint64_t xmm[16][2];
  uint64_t flags;
};

}  // namespace

extern "C" {
Cpu g_in, g_out;
uint64_t g_target, g_host_rsp;
uint32_t g_host_mxcsr, g_case_mxcsr = kMxcsr, g_out_mxcsr;
void insn_enter();
void insn_leave();
}

// insn_enter loads g_in and jumps to g_target; the jump patched in behind the instruction lands on insn_leave, which
// stores every register before anything can change it, then goes back to the host stack.
asm(R"(
.text
.globl insn_enter
insn_enter:
  push %rbx; push %rbp; push %r12; push %r13; push %r14; push %r15
  mov %rsp, g_host_rsp(%rip)
  stmxcsr g_host_mxcsr(%rip)
  ldmxcsr g_case_mxcsr(%rip)
  lea g_in(%rip), %rax
  movups 128(%rax), %xmm0;  movups 144(%rax), %xmm1;  movups 160(%rax), %xmm2;  movups 176(%rax), %xmm3
  movups 192(%rax), %xmm4;  movups 208(%rax), %xmm5;  movups 224(%rax), %xmm6;  movups 240(%rax), %xmm7
  movups 256(%rax), %xmm8;  movups 272(%rax), %xmm9;  movups 288(%rax), %xmm10; movups 304(%rax), %xmm11
  movups 320(%rax), %xmm12; movups 336(%rax), %xmm13; movups 352(%rax), %xmm14; movups 368(%rax), %xmm15
  push 384(%rax)
  popfq
  mov 8(%rax), %rcx;   mov 16(%rax), %rdx;  mov 24(%rax), %rbx;  mov 32(%rax), %rsp
  mov 40(%rax), %rbp;  mov 48(%rax), %rsi;  mov 56(%rax), %rdi;  mov 64(%rax), %r8
  mov 72(%rax), %r9;   mov 80(%rax), %r10;  mov 88(%rax), %r11;  mov 96(%rax), %r12
  mov 104(%rax), %r13; mov 112(%rax), %r14; mov 120(%rax), %r15
  mov 0(%rax), %rax
  jmp *g_target(%rip)
.globl insn_leave
insn_leave:
  mov %rax, g_out(%rip);      mov %rcx, g_out+8(%rip);   mov %rdx, g_out+16(%rip);  mov %rbx, g_out+24(%rip)
  mov %rsp, g_out+32(%rip);   mov %rbp, g_out+40(%rip);  mov %rsi, g_out+48(%rip);  mov %rdi, g_out+56(%rip)
  mov %r8, g_out+64(%rip);    mov %r9, g_out+72(%rip);   mov %r10, g_out+80(%rip);  mov %r11, g_out+88(%rip)
  mov %r12, g_out+96(%rip);   mov %r13, g_out+104(%rip); mov %r14, g_out+112(%rip); mov %r15, g_out+120(%rip)
  mov g_host_rsp(%rip), %rsp
  pushfq
  pop g_out+384(%rip)
  cld
  movups %xmm0, g_out+128(%rip);  movups %xmm1, g_out+144(%rip);  movups %xmm2, g_out+160(%rip);  movups %xmm3, g_out+176(%rip)
  movups %xmm4, g_out+192(%rip);  movups %xmm5, g_out+208(%rip);  movups %xmm6, g_out+224(%rip);  movups %xmm7, g_out+240(%rip)
  movups %xmm8, g_out+256(%rip);  movups %xmm9, g_out+272(%rip);  movups %xmm10, g_out+288(%rip); movups %xmm11, g_out+304(%rip)
  movups %xmm12, g_out+320(%rip); movups %xmm13, g_out+336(%rip); movups %xmm14, g_out+352(%rip); movups %xmm15, g_out+368(%rip)
  stmxcsr g_out_mxcsr(%rip)
  ldmxcsr g_host_mxcsr(%rip)
  pop %r15; pop %r14; pop %r13; pop %r12; pop %rbp; pop %rbx
  ret
)");

namespace {

sigjmp_buf g_fault;
volatile sig_atomic_t g_under_test = 0;  // set only around the instruction and its translation
const char* volatile g_text = "";
void OnFault(int sig) {
  if (!g_under_test || sig == SIGALRM) {
    dprintf(2, "insn_check: the harness itself stopped with signal %d at: %s\n", sig, g_text);
    _exit(3);
  }
  g_under_test = 0;
  siglongjmp(g_fault, sig);
}

uint64_t g_rng = 0x9E3779B97F4A7C15ULL;  // a fixed seed: the run is the same every time
uint64_t Rnd() {
  g_rng ^= g_rng << 13;
  g_rng ^= g_rng >> 7;
  g_rng ^= g_rng << 17;
  return g_rng;
}

uint64_t RndInt() {
  static constexpr uint64_t kEdge[] = {0, 1, 2, 0x7F, 0x80, 0xFF, 0x7FFF, 0x8000, 0xFFFF, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF,
                                       0x7FFFFFFFFFFFFFFF, 0x8000000000000000, 0xFFFFFFFFFFFFFFFF, 0xFFFFFFFF80000000};
  switch (Rnd() % 4) {
    case 0: return kEdge[Rnd() % (sizeof kEdge / sizeof *kEdge)];
    case 1: return Rnd() % 100;
    case 2: return (uint64_t)(int64_t)(int32_t)Rnd();
    default: return Rnd();
  }
}

uint32_t RndF32() {
  static constexpr uint32_t kEdge[] = {0,          0x80000000, 0x3F800000, 0xBF800000, 0x7F800000, 0xFF800000, 0x7FC00000, 0xFFC00001,
                                       0x7F800001, 0x00000001, 0x807FFFFF, 0x7F7FFFFF, 0x4F000000, 0xCF000000, 0x3F000000, 0x40200000};
  switch (Rnd() % 4) {
    case 0: return kEdge[Rnd() % (sizeof kEdge / sizeof *kEdge)];
    case 1: return (uint32_t)Rnd();
    default: return PesState::bits((float)((double)(int32_t)Rnd() / (double)(1u << (8 + Rnd() % 22))));
  }
}

uint64_t RndF64() {
  static constexpr uint64_t kEdge[] = {0, 0x8000000000000000, 0x3FF0000000000000, 0x7FF0000000000000, 0xFFF0000000000000, 0x7FF8000000000000,
                                       0x7FF0000000000001, 1, 0x7FEFFFFFFFFFFFFF, 0x41E0000000000000, 0xC1E0000000000000, 0x43E0000000000000};
  if (Rnd() % 4 == 0) return kEdge[Rnd() % (sizeof kEdge / sizeof *kEdge)];
  const double d = (double)(int64_t)Rnd() / (double)(1ULL << (20 + Rnd() % 40));
  uint64_t u;
  std::memcpy(&u, &d, sizeof u);
  return u;
}

void RndVec(uint64_t (&x)[2]) {
  for (uint64_t& lane : x) switch (Rnd() % 4) {
      case 0: lane = RndF64(); break;
      case 1: lane = RndInt(); break;
      default: lane = ((uint64_t)RndF32() << 32) | RndF32();
    }
}

unsigned ShiftUndefined(const Case& c, const Cpu& in) {
  // Intel SDM: a masked count of 0 changes no flag; OF is defined only for a count of 1; a shift's CF is undefined once
  // the count reaches the operand width (SHL/SHR/SHLD/SHRD); a rotate's SF, ZF and PF are untouched.
  const unsigned count = (unsigned)(c.count >= 0 ? c.count : in.gpr[1]) & (c.width == 64 ? 63u : 31u);
  if (count == 0) return 0;
  return (count != 1 ? 1u : 0u) | (count >= (unsigned)c.width ? 1u << 3 : 0u);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) return 2;
  const int trials = std::atoi(argv[2]);
  const int fd = open(argv[1], O_RDONLY);
  struct stat st {};
  if (fd < 0 || fstat(fd, &st) != 0) return 2;
  auto* image = (uint8_t*)mmap((void*)kImageBase, st.st_size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_FIXED_NOREPLACE, fd, 0);
  if (image != (uint8_t*)kImageBase) { std::fprintf(stderr, "cannot map the image at its base\n"); return 2; }
  alignas(64) static uint8_t scratch[kScratchSize], before[kScratchSize], native[kScratchSize], gs[kGsSize];
  syscall(SYS_arch_prctl, ARCH_SET_GS, gs);
  alignas(16) static uint8_t altstack[65536];
  stack_t ss{};
  ss.ss_sp = altstack;
  ss.ss_size = sizeof altstack;
  sigaltstack(&ss, nullptr);
  struct sigaction sa{};
  sa.sa_handler = OnFault;
  sa.sa_flags = SA_ONSTACK | SA_NODEFER;
  for (int sig : {SIGSEGV, SIGILL, SIGBUS, SIGFPE, SIGTRAP, SIGABRT, SIGALRM}) sigaction(sig, &sa, nullptr);

  static PesState s;
  s.mem.flat = (uint8_t*)1;  // every address is itself (address 0 stays unmapped)
  s.mem.flat_base = 1;
  s.mem.flat_size = ~0ULL >> 1;
  s.gs_base = (uint64_t)gs;
  cpu_set_t cpu;  // CPUID names the core it runs on: both sides must run on one
  CPU_ZERO(&cpu);
  CPU_SET(sched_getcpu(), &cpu);
  sched_setaffinity(0, sizeof cpu, &cpu);

  std::map<std::string, std::string> bad, untested;
  std::map<std::string, long> compared;
  long runs = 0;
  for (const Case& c : kCases) {
    g_text = c.text;
    alarm(kCaseLimit_s);
    compared[c.form];
    if (c.absolute && (c.absolute < kImageBase || c.absolute + 16 > kImageBase + (uint64_t)st.st_size)) {
      untested.try_emplace(c.form, c.text);
      continue;
    }
    // The instruction runs in place, so its RIP-relative operands are PES's own; a jump back is patched in behind it.
    uint8_t saved[14], *behind = (uint8_t*)c.va + c.len;
    std::memcpy(saved, behind, sizeof saved);
    const uint64_t leave = (uint64_t)insn_leave;
    std::memcpy(behind, "\xFF\x25\0\0\0\0", 6);
    std::memcpy(behind + 6, &leave, 8);
    g_target = c.va;
    long ok = 0;
    for (int t = 0; t < trials; ++t) {
      for (uint64_t& v : g_in.gpr) v = RndInt();
      for (auto& x : g_in.xmm) RndVec(x);
      for (uint64_t i = 0; i < kScratchSize; i += 8) {
        const uint64_t v = Rnd() % 2 ? RndF64() : Rnd() % 2 ? RndInt() : ((uint64_t)RndF32() << 32) | RndF32();
        std::memcpy(scratch + i, &v, 8);
      }
      for (uint64_t i = 0; i < kGsSize; i += 8) { const uint64_t v = RndInt(); std::memcpy(gs + i, &v, 8); }
      g_in.flags = kFixedRflags;
      for (unsigned bit : kFlagBits) if (Rnd() & 1) g_in.flags |= bit;
      const uint64_t mid = (uint64_t)scratch + kScratchSize / 2;
      g_in.gpr[4] = mid;
      if (std::strstr(c.text, "leave")) g_in.gpr[5] = mid + 64;
      if (c.kind == 2) { g_in.gpr[1] = Rnd() % 9; g_in.gpr[6] = mid - 256 + Rnd() % 64; g_in.gpr[7] = mid + 128 + Rnd() % 64; }
      if (std::strstr(c.text, "popf")) {  // only the arithmetic flags may vary: a random TF or AC would stop the process
        uint64_t word = kFixedRflags;
        for (unsigned bit : kFlagBits) if (Rnd() & 1) word |= bit;
        std::memcpy((void*)mid, &word, sizeof word);
      }
      if (c.kind == 3 && c.base >= 0) g_in.gpr[c.base] = (Rnd() % (kGsSize / 8 - 1)) * 8 - c.disp;
      uint8_t* outside = nullptr;
      if (c.size && c.absolute) outside = (uint8_t*)c.absolute;
      else if (c.size) {
        const uint64_t want = mid + (Rnd() % 16) * 16 + (Rnd() % 4 == 0 ? Rnd() % 16 : 0) - c.disp;
        if (c.base >= 0 && c.base == c.index) g_in.gpr[c.base] = want / (1 + c.scale);
        else if (c.base >= 0 && c.index >= 0) {
          g_in.gpr[c.index] = (uint64_t)((int64_t)(Rnd() % 33) - 16);
          g_in.gpr[c.base] = want - g_in.gpr[c.index] * c.scale;
        } else if (c.base >= 0) g_in.gpr[c.base] = want;
        else g_in.gpr[c.index] = want / c.scale;
      }
      const bool mxcsr = std::strstr(c.text, "mxcsr");
      if (std::strstr(c.text, "ldmxcsr")) {  // every exception masked, no reserved bit: the rest (FTZ, DAZ, rounding, flags) varies
        const uint32_t v = (uint32_t)(Rnd() & 0xE07F) | 0x1F80;
        uint64_t at = c.absolute;
        if (!at) at = c.disp + (c.base >= 0 ? g_in.gpr[c.base] : 0) + (c.index >= 0 ? g_in.gpr[c.index] * c.scale : 0);
        std::memcpy((void*)at, &v, 4);
      }
      uint8_t outside_before[16], outside_native[16];
      if (outside) std::memcpy(outside_before, outside, 16);
      std::memcpy(before, scratch, kScratchSize);
      if (sigsetjmp(g_fault, 1)) {  // the CPU faults on this state (a divide error, a misaligned operand): nothing to compare
        std::memcpy(scratch, before, kScratchSize);
        if (outside) std::memcpy(outside, outside_before, 16);
        continue;
      }
      g_under_test = 1;
      insn_enter();
      g_under_test = 0;
      std::memcpy(native, scratch, kScratchSize);
      std::memcpy(scratch, before, kScratchSize);
      if (outside) { std::memcpy(outside_native, outside, 16); std::memcpy(outside, outside_before, 16); }

      std::memcpy(s.gpr, g_in.gpr, sizeof s.gpr);
      std::memcpy(s.xmm, g_in.xmm, sizeof s.xmm);
      s.of = g_in.flags & kFlagBits[0]; s.sf = g_in.flags & kFlagBits[1]; s.zf = g_in.flags & kFlagBits[2];
      s.cf = g_in.flags & kFlagBits[3]; s.pf = g_in.flags & kFlagBits[4];
      std::string why;
      if (int sig = sigsetjmp(g_fault, 1)) why = "the translation stopped with signal " + std::to_string(sig);
      else {
        g_under_test = 1;
        const uint32_t host = __builtin_ia32_stmxcsr();
        if (mxcsr) __builtin_ia32_ldmxcsr(g_case_mxcsr);
        c.run(s);
        if (mxcsr) g_host_mxcsr = __builtin_ia32_stmxcsr();  // what the translation left, until the next insn_enter
        __builtin_ia32_ldmxcsr(host);
        g_under_test = 0;
      }
      ++runs;
      char line[160];
      const auto note = [&](const char* fmt, auto... v) { std::snprintf(line, sizeof line, fmt, v...); why += line; };
      if (mxcsr && g_host_mxcsr != g_out_mxcsr) note(" mxcsr %x != %x", g_host_mxcsr, g_out_mxcsr);
      for (int r = 0; r < 16; ++r)
        if (s.gpr[r] != g_out.gpr[r]) note(" gpr%d %llx != %llx", r, (long long)s.gpr[r], (long long)g_out.gpr[r]);
      for (int x = 0; x < 16; ++x)
        for (int l = 0; l < 4; ++l) {
          const uint32_t a = (uint32_t)(s.xmm[x][l / 2] >> (l % 2 * 32)), b = (uint32_t)(g_out.xmm[x][l / 2] >> (l % 2 * 32));
          if (a != b) note(" xmm%d.%d %08x != %08x", x, l, a, b);
        }
      const unsigned undefined = c.undefined | (c.kind == 1 ? ShiftUndefined(c, g_in) : 0);
      const bool flags[] = {s.of, s.sf, s.zf, s.cf, s.pf};
      for (int f = 0; f < 5; ++f) {
        if (undefined >> f & 1 || flags[f] == !!(g_out.flags & kFlagBits[f])) continue;
        note(" %s %d != %d", kFlagNames[f], flags[f], !flags[f]);
      }
      if (std::memcmp(scratch, native, kScratchSize) || (outside && std::memcmp(outside, outside_native, 16))) note(" memory differs");
      std::memcpy(scratch, before, kScratchSize);
      if (outside) std::memcpy(outside, outside_before, 16);
      if (why.empty()) { ++ok; continue; }
      bad.try_emplace(c.form, std::string(c.text) + ":" + why);
    }
    std::memcpy(behind, saved, sizeof saved);
    compared[c.form] += ok;
    if (!ok) untested.try_emplace(c.form, c.text);
  }
  std::erase_if(untested, [&](const auto& u) { return compared[u.first] || bad.count(u.first); });
  for (const auto& [form, why] : bad) std::printf("MISMATCH %s | %s\n", form.c_str(), why.c_str());
  for (const auto& [form, text] : untested) std::printf("UNTESTED %s | %s: the CPU faulted on every state, or the operand is outside the image\n", form.c_str(), text.c_str());
  std::printf("insn_check: %zu forms, %ld states; %zu mismatching, %zu untested\n", compared.size(), runs, bad.size(), untested.size());
  return bad.empty() && untested.empty() ? 0 : 1;
}
