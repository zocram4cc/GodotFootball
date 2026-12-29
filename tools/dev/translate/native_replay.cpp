// pes_native: runs a captured PES thread natively and checks the translated layer against it, function by function.
//
// The snapshot's pages are mapped (private, copy-on-write) at the addresses they had in the game, so PES's own machine code runs
// on the CPU over its own memory, with no emulator, no import models and no relocation. Two modes, chosen by native_replay.py:
//   run     the captured call to its return, with the pages it changed
//   check   the call single-stepped once: every executed address is recorded, and at the first --per entries of every function the
//           layer holds, two forked children run that function from that exact instant, PES's bytes in one and the translated C++
//           in the other. The registers the ABI preserves and every byte written outside the dead stack must agree. RAX and XMM0
//           are compared too, but a difference there alone is counted apart (`scratch`): a function that returns nothing leaves
//           whatever the C runtime left, and one whose result is used shows in its caller's memory, which the same run compares.
// So one capture tests every function under its frame, each on the real state PES gave it.
//   watch   the call single-stepped once: prints every instruction that changes one of the watched words (`?ADDRESS`)
//
// Nothing the game's code does can reach the machine: a seccomp filter kills any system call whose instruction is not this
// program's own, and the mappings are private.
#include "pes_dispatch.hpp"
#include "pes_native.hpp"
#include "pes_state.hpp"
#include "pes_stubs.hpp"

PES_LINKS_THE_LAYER  // the --lib it is linked with
extern "C" [[gnu::weak]] const char pes_layer_built_with_by_lookup;  // check mode needs it, the other modes run either form

#include <asm/prctl.h>
#include <fcntl.h>
#include <linux/filter.h>
#include <linux/seccomp.h>
#include <map>
#include <set>
#include <stddef.h>
#include <string>
#include <vector>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <sys/wait.h>
#include <time.h>
#include <ucontext.h>
#include <setjmp.h>
#include <signal.h>

namespace {
constexpr uint64_t kPage = 0x1000;
constexpr uint64_t kCodeLo = 0x140001000, kCodeHi = 0x14252E800;        // PES's plain code (driver.CODE_LO, CODE_HI)
constexpr uint64_t kPackedLo = 0x143D14000, kPackedHi = 0x15B952000;    // the packer's relocated code (.impdata)
constexpr uint64_t kGraphRun = 0x141B4F730, kKernelFrame = 0x141B55FB0;  // one run of the frame's job graph; its caller, which readies it first
constexpr uint64_t kGraphWorkers = 0x78;                                 // native_replay.py GRAPH_WORKERS
constexpr uint64_t kTebStackBase = 0x08, kTebStackLimit = 0x10;         // NT_TIB: the thread's stack range
constexpr uint64_t kHomeSpace = 0x20;                                    // Windows x64: four slots above the return address
constexpr uint64_t kTrapFlag = 0x100;                                    // RFLAGS.TF: a trap after every instruction
constexpr uint64_t kPagePresent = 1ULL << 63, kPageFile = 1ULL << 61, kPageExclusive = 1ULL << 56;  // /proc/self/pagemap bits
constexpr size_t kResultPages = 8192;  // pages one function may change and still be compared (32 MiB)
constexpr unsigned kChildLimit_s = 20;  // a function that runs longer than this never returns
constexpr unsigned kFrameLimit_s = 5;  // a frame takes milliseconds: one that takes this long loops
constexpr size_t kPagemapChunk = 65536;

struct Cpu {
  uint64_t gpr[16];
  uint64_t xmm[16][2];
};
struct Context {
  uint64_t entry, ret, teb, flags, mxcsr;
  Cpu cpu;
};
struct Run {
  uint64_t va, size, offset;
  int source;  // 0: mem.bin, 1: the game image
};
}  // namespace

extern "C" {
Cpu g_in, g_out;
uint64_t g_target, g_flags, g_host_rsp;
uint32_t g_host_mxcsr, g_game_mxcsr;
void native_enter();
void native_leave();
extern char __executable_start, etext;
}

// native_enter loads g_in and jumps to g_target; the return slot holds native_leave, which stores the registers and comes back.
asm(R"(
.text
.globl native_enter
native_enter:
  push %rbx; push %rbp; push %r12; push %r13; push %r14; push %r15
  mov %rsp, g_host_rsp(%rip)
  stmxcsr g_host_mxcsr(%rip)
  ldmxcsr g_game_mxcsr(%rip)
  lea g_in(%rip), %rax
  movups 128(%rax), %xmm0;  movups 144(%rax), %xmm1;  movups 160(%rax), %xmm2;  movups 176(%rax), %xmm3
  movups 192(%rax), %xmm4;  movups 208(%rax), %xmm5;  movups 224(%rax), %xmm6;  movups 240(%rax), %xmm7
  movups 256(%rax), %xmm8;  movups 272(%rax), %xmm9;  movups 288(%rax), %xmm10; movups 304(%rax), %xmm11
  movups 320(%rax), %xmm12; movups 336(%rax), %xmm13; movups 352(%rax), %xmm14; movups 368(%rax), %xmm15
  mov 8(%rax), %rcx;   mov 16(%rax), %rdx;  mov 24(%rax), %rbx;  mov 32(%rax), %rsp
  mov 40(%rax), %rbp;  mov 48(%rax), %rsi;  mov 56(%rax), %rdi;  mov 64(%rax), %r8
  mov 72(%rax), %r9;   mov 80(%rax), %r10;  mov 88(%rax), %r11;  mov 96(%rax), %r12
  mov 104(%rax), %r13; mov 112(%rax), %r14; mov 120(%rax), %r15
  mov 0(%rax), %rax
  push g_flags(%rip)
  popfq
  jmp *g_target(%rip)
.globl native_leave
native_leave:
  mov %rax, g_out(%rip);      mov %rcx, g_out+8(%rip);   mov %rdx, g_out+16(%rip);  mov %rbx, g_out+24(%rip)
  mov %rsp, g_out+32(%rip);   mov %rbp, g_out+40(%rip);  mov %rsi, g_out+48(%rip);  mov %rdi, g_out+56(%rip)
  mov %r8, g_out+64(%rip);    mov %r9, g_out+72(%rip);   mov %r10, g_out+80(%rip);  mov %r11, g_out+88(%rip)
  mov %r12, g_out+96(%rip);   mov %r13, g_out+104(%rip); mov %r14, g_out+112(%rip); mov %r15, g_out+120(%rip)
  mov g_host_rsp(%rip), %rsp
  pushq $0x202
  popfq
  movups %xmm0, g_out+128(%rip);  movups %xmm1, g_out+144(%rip);  movups %xmm2, g_out+160(%rip);  movups %xmm3, g_out+176(%rip)
  movups %xmm4, g_out+192(%rip);  movups %xmm5, g_out+208(%rip);  movups %xmm6, g_out+224(%rip);  movups %xmm7, g_out+240(%rip)
  movups %xmm8, g_out+256(%rip);  movups %xmm9, g_out+272(%rip);  movups %xmm10, g_out+288(%rip); movups %xmm11, g_out+304(%rip)
  movups %xmm12, g_out+320(%rip); movups %xmm13, g_out+336(%rip); movups %xmm14, g_out+352(%rip); movups %xmm15, g_out+368(%rip)
  ldmxcsr g_host_mxcsr(%rip)
  pop %r15; pop %r14; pop %r13; pop %r12; pop %rbp; pop %rbx
  ret
)");

namespace {

Context g_ctx;
std::vector<Run> g_runs;
int g_mem_fd, g_image_fd;
uint64_t g_stack_limit;
sigjmp_buf g_stop;
volatile sig_atomic_t g_guarded = 0;
char g_why[256];  // why a run stopped
bool g_arena = false;  // the arena is mapped

double Now() {
  timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec + (double)t.tv_nsec * 1e-9;
}

[[noreturn]] void Die(const char* what) {
  dprintf(2, "pes_native: %s\n", what);
  _exit(2);
}

template <class T>
void ReadAll(const std::string& path, T& out) {
  const int fd = open(path.c_str(), O_RDONLY);
  if (fd < 0 || read(fd, &out, sizeof out) != (ssize_t)sizeof out) Die(("cannot read " + path).c_str());
  close(fd);
}

// A state pes_match saved (its start.txt names the frame) was taken after a frame, not inside one: its first frame too is PES's whole
// frame (pes_match.cpp PlayFrames).
bool SavedBetweenFrames(const std::string& dir) {
  FILE* f = fopen((dir + "/start.txt").c_str(), "r");
  if (!f) return false;
  char line[128];
  bool saved = false;
  while (!saved && fgets(line, sizeof line, f)) saved = !strncmp(line, "frame ", 6);
  fclose(f);
  return saved;
}

void MapSnapshot(const std::string& dir) {
  FILE* f = fopen((dir + "/native_maps.txt").c_str(), "r");
  if (!f) Die("no native_maps.txt: run native_replay.py");
  Run r;
  while (fscanf(f, "%lx %lx %lx %d", &r.va, &r.size, &r.offset, &r.source) == 4) g_runs.push_back(r);
  fclose(f);
  for (const Run& m : g_runs)
    if (mmap((void*)m.va, m.size, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_FIXED_NOREPLACE | MAP_NORESERVE,
             m.source ? g_image_fd : g_mem_fd, (off_t)m.offset) != (void*)m.va) Die("a snapshot range is taken in this process");
  // Windows commits a stack on demand: back the reserve the game's thread has not touched yet.
  const uint64_t base = *(uint64_t*)(g_ctx.teb + kTebStackBase);
  g_stack_limit = *(uint64_t*)(g_ctx.teb + kTebStackLimit) & ~(kPage - 1);
  for (uint64_t p = g_stack_limit; p < base; p += kPage)
    mmap((void*)p, kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
}

// The C runtime's float functions, as PES's `jmp [slot]` thunks reach them. The capture's library is Wine's ucrtbase, which is neither
// Microsoft's nor the host's: their last bits differ (atan2f: Wine from Microsoft in 16% of calls, the host from Microsoft in 0.0002%;
// sinf: the host from both in 1.4%). The layer models them with the host's (pes_stubs.hpp), so in a check PES's bytes call the
// same functions: what differs then is the translation.
#define PES_FLOAT_1(name) [](float x) __attribute__((ms_abi)) -> float { return pes_model_##name(x); }
#define PES_FLOAT_2(name) [](float x, float y) __attribute__((ms_abi)) -> float { return pes_model_##name(x, y); }
std::set<uint64_t> g_gfx_blocks;  // the calls of the graphics allocator that get a block (stubs.json "blocks"), by return address
__attribute__((ms_abi, noinline)) uint64_t GfxAllocate(uint32_t) { return g_gfx_blocks.count((uint64_t)__builtin_return_address(0)) ? kPesGfxBlockVa : 0; }
void ShareTheFloatLibrary() {
  using One = float(__attribute__((ms_abi)) *)(float);
  using Two = float(__attribute__((ms_abi)) *)(float, float);
  static const struct { uint64_t thunk; One one; Two two; } kThunks[] = {
      {0x1415A178C, PES_FLOAT_1(cosf), nullptr}, {0x1415A1792, PES_FLOAT_1(sinf), nullptr}, {0x1415A1798, PES_FLOAT_1(acosf), nullptr},
      {0x1415A179E, PES_FLOAT_1(asinf), nullptr}, {0x1415A17AA, PES_FLOAT_1(atanf), nullptr}, {0x1415A17C8, PES_FLOAT_1(logf), nullptr},
      {0x1415A17D4, PES_FLOAT_1(tanf), nullptr}, {0x1415A17A4, nullptr, PES_FLOAT_2(atan2f)}, {0x1415A17CE, nullptr, PES_FLOAT_2(powf)}};
  constexpr uint64_t kAtan2Slot = 0x1425302E0;
  static const auto atan2_ = [](double y, double x) __attribute__((ms_abi)) -> double { return std::atan2(y, x); };
  *(uint64_t*)kAtan2Slot = (uint64_t)(double(__attribute__((ms_abi)) *)(double, double))atan2_;
  // GF has no graphics device: the layer answers 0 for its command memory (stubs.json 0x141957C50). PES's side gets the same answer, or it
  // books commands, takes references and moves every later heap block.
  constexpr uint64_t kDeviceAlloc = 0x141957C50;
  uint8_t jump[12] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0};  // mov rax, imm64; jmp rax
  const uint64_t to = (uint64_t)GfxAllocate;
  memcpy(jump + 2, &to, sizeof to);
  memcpy((void*)kDeviceAlloc, jump, sizeof jump);
  constexpr uint64_t kJumpBytes = 6;  // FF 25 disp32
  for (const auto& t : kThunks) {
    const uint8_t* code = (const uint8_t*)t.thunk;
    if (code[0] != 0xFF || code[1] != 0x25) Die("a float thunk is not `jmp [slot]`");
    int32_t disp;
    memcpy(&disp, code + 2, sizeof disp);
    *(uint64_t*)(t.thunk + kJumpBytes + disp) = t.one ? (uint64_t)t.one : (uint64_t)t.two;
  }
}

// The memory a run asks the system for: import_stubs.json's os_arena and its rule, which the layer's VirtualAlloc model follows, so PES's code
// and the layer get the same blocks. The first word is the next free address (0: none given yet).
constexpr uint64_t kArena = 0x3000000000, kArenaBytes = 0x100000000;

// The system calls a frame may make, answered as import_stubs.json models them: a new lock is a zeroed one, and memory is this process's.
// (Wine's own code would enter the kernel for both.) Both copies of the import table are filled.
void AnswerTheSystem() {
  // A state pes_match saved holds the arena already, with what the match had asked for: MapSnapshot has laid it down.
  for (const Run& run : g_runs) g_arena |= run.va == kArena && run.size == kArenaBytes;
  g_arena = g_arena || mmap((void*)kArena, kArenaBytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) == (void*)kArena;
  if (!g_arena) Die("the memory arena's range is taken in this process");
  using Any = void*;
  constexpr uint32_t kMemReset = 0x80000, kMemReserve = 0x2000;
  constexpr uint64_t kLockBytes = 0x28, kBlock = 0x400000;  // RTL_CRITICAL_SECTION; jemalloc's chunk, the alignment of every block
  static const auto lock = [](uint8_t* section) __attribute__((ms_abi)) -> uint32_t {
    std::memset(section, 0, kLockBytes);
    std::memset(section + 8, 0xFF, 4);  // LockCount: free
    return 1;
  };
  static const auto spin_lock = [](uint8_t* section, uint32_t spins) __attribute__((ms_abi)) -> uint32_t {
    constexpr uint64_t kSpinCount = 0x20;
    lock(section);
    *(uint64_t*)(section + kSpinCount) = spins;
    return 1;
  };
  // The clocks and the thread's number: the values of the layer's models. A clock that differs moves what PES times, and all that follows.
  static const auto counter = [](uint64_t* count) __attribute__((ms_abi)) -> uint32_t { *count = 0; return 1; };
  static const auto thread = []() __attribute__((ms_abi)) -> uint32_t { return 36; };
  static const auto seconds = [](uint64_t* out) __attribute__((ms_abi)) -> uint64_t {
    constexpr uint64_t kTime = 1794205125;
    if (out) *out = kTime;
    return kTime;
  };
  static const auto alloc = [](uint8_t* at, uint64_t size, uint32_t type, uint32_t) __attribute__((ms_abi)) -> void* {
    if (type & kMemReset) return at;
    if (at && !(type & kMemReserve)) return at;  // commits a part of a reserve, which is backed already
    uint64_t& next = *(uint64_t*)kArena;
    const uint64_t got = next ? next : kArena + kBlock, whole = (size + kBlock - 1) / kBlock * kBlock;
    if (got + whole > kArena + kArenaBytes) return nullptr;
    next = got + whole;
    return (void*)got;
  };
  static const auto yes = [](void*) __attribute__((ms_abi)) -> uint32_t { return 1; };
  using Lock = uint32_t(__attribute__((ms_abi)) *)(uint8_t*);
  using Alloc = void*(__attribute__((ms_abi)) *)(uint8_t*, uint64_t, uint32_t, uint32_t);
  using Yes = uint32_t(__attribute__((ms_abi)) *)(void*);
  for (uint64_t slot : {0x14252F210, 0x14252F338, 0x14252F440, 0x14252FDD8, 0x15B960C40, 0x15B960C30, 0x15B960C38, 0x15B961838}) *(Any*)slot = (Any)(Lock)lock;
  using SpinLock = uint32_t(__attribute__((ms_abi)) *)(uint8_t*, uint32_t);
  using Counter = uint32_t(__attribute__((ms_abi)) *)(uint64_t*);
  using Thread = uint32_t(__attribute__((ms_abi)) *)();
  using Seconds = uint64_t(__attribute__((ms_abi)) *)(uint64_t*);
  for (uint64_t slot : {0x14252F440, 0x15B960C38}) *(Any*)slot = (Any)(SpinLock)spin_lock;
  for (uint64_t slot : {0x14252F430, 0x15B960D08}) *(Any*)slot = (Any)(Counter)counter;
  for (uint64_t slot : {0x14252F388, 0x15B960A98}) *(Any*)slot = (Any)(Thread)thread;
  for (uint64_t slot : {0x142530698, 0x15B960738}) *(Any*)slot = (Any)(Seconds)seconds;
  for (uint64_t slot : {0x14252F6D8, 0x15B960EA8}) *(Any*)slot = (Any)(Alloc)alloc;
  for (uint64_t slot : {0x14252F6D0, 0x15B960EB0, 0x14252F368, 0x15B9609D8}) *(Any*)slot = (Any)(Yes)yes;  // VirtualFree, DeleteCriticalSection
  // One thread: a new handle is a number, a signal succeeds, a wait that may end by itself does (WAIT_TIMEOUT), an endless one is done.
  static const auto handle = [](void*) __attribute__((ms_abi)) -> uint64_t { static uint64_t next = 0x10000; return next += 4; };
  static const auto wait = [](void*, uint32_t ms) __attribute__((ms_abi)) -> uint32_t { return ms == ~0u ? 0 : 258; };
  using Handle = uint64_t(__attribute__((ms_abi)) *)(void*);
  using Wait = uint32_t(__attribute__((ms_abi)) *)(void*, uint32_t);
  for (uint64_t slot : {0x14252F1B8, 0x15B9609C8, 0x14252F270, 0x15B960978, 0x142530308, 0x15B960378})  // semaphore, event, _beginthreadex
    *(Any*)slot = (Any)(Handle)handle;
  for (uint64_t slot : {0x14252F408, 0x15B960DA8, 0x14252F400, 0x14252FFD8, 0x15B960D68, 0x15B961B08, 0x14252F1A0, 0x15B960D50, 0x14252F378, 0x15B960D70,
                        0x14252F380, 0x15B960DF8, 0x14252F410, 0x15B960948})  // SetEvent, ResetEvent, ReleaseSemaphore, ResumeThread, priority, CloseHandle
    *(Any*)slot = (Any)(Yes)yes;
  for (uint64_t slot : {0x14252F3F8, 0x15B960ED0}) *(Any*)slot = (Any)(Wait)wait;
  for (uint64_t slot : {0x14252F390, 0x15B960E20}) *(Any*)slot = (Any)(Yes)yes;  // Sleep: a loop that waits for another thread is stopped by the frame's limit
}

// Only this program's own instructions may enter the kernel.
void ForbidGameSyscalls() {
  const uint64_t lo = (uint64_t)&__executable_start, hi = (uint64_t)&etext;
  if (lo >> 32 != hi >> 32) Die("the program straddles 4 GiB");
  constexpr unsigned kIp = offsetof(seccomp_data, instruction_pointer);
  sock_filter code[] = {
      BPF_STMT(BPF_LD | BPF_W | BPF_ABS, kIp + 4),
      BPF_JUMP(BPF_JMP | BPF_JEQ | BPF_K, (uint32_t)(lo >> 32), 0, 3),
      BPF_STMT(BPF_LD | BPF_W | BPF_ABS, kIp),
      BPF_JUMP(BPF_JMP | BPF_JGE | BPF_K, (uint32_t)lo, 0, 1),
      BPF_JUMP(BPF_JMP | BPF_JGT | BPF_K, (uint32_t)hi, 0, 1),
      BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_TRAP),
      BPF_STMT(BPF_RET | BPF_K, SECCOMP_RET_ALLOW),
  };
  sock_fprog prog{sizeof code / sizeof *code, code};
  if (prctl(PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0) || prctl(PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &prog)) Die("seccomp refused");
}

const char* Where(uint64_t rip, char (&buf)[64]) {
  const uint64_t base = (uint64_t)&__executable_start;
  const bool ours = rip >= base && rip < (uint64_t)&etext;  // `nm -C` of the runner names the function that holds the offset
  snprintf(buf, sizeof buf, ours ? "the translation, runner+%#llx" : "%#llx", (unsigned long long)(ours ? rip - base : rip));
  return buf;
}

uint64_t g_fault_rsp;
// The return addresses into the game's code above the faulting stack pointer: words that follow a CALL. Wine runs a system call on a
// stack of its own; the game's is then found through the pointers into it that lie there.
void PrintCallers() {
  constexpr int kShown = 16, kWords = 1024, kSaved = 64;
  const uint64_t base = *(uint64_t*)(g_ctx.teb + kTebStackBase);
  uint64_t top = g_fault_rsp & ~7ULL;
  if (top < g_stack_limit || top >= base) {
    const uint64_t* words = (const uint64_t*)top;
    top = base;
    for (int i = 0; i < kSaved; ++i)
      if (words[i] >= g_stack_limit && words[i] < top) top = words[i] & ~7ULL;
  }
  int shown = 0;
  for (uint64_t at = top; at < base && at < top + 8 * kWords && shown < kShown; at += 8) {
    const uint64_t va = *(uint64_t*)at;
    if (va < kCodeLo + 8 || va >= kCodeHi) continue;
    const uint8_t* p = (const uint8_t*)va;
    if (p[-5] == 0xE8 || (p[-6] == 0xFF && p[-5] == 0x15) || (p[-2] == 0xFF && (p[-1] >> 3 & 7) == 2) || (p[-3] == 0xFF && (p[-2] >> 3 & 7) == 2)) {
      printf("  returns to %#llx\n", (unsigned long long)va);
      ++shown;
    }
  }
}

void OnFault(int sig, siginfo_t* info, void* v) {
  const greg_t* g = ((ucontext_t*)v)->uc_mcontext.gregs;
  char at[64];
  if (!g_guarded) {
    dprintf(2, "pes_native: signal %d outside a run at %s, address %p\n", sig, Where((uint64_t)g[REG_RIP], at), info->si_addr);
    _exit(3);
  }
  const char* kind = sig == SIGSYS ? "a system call" : sig == SIGALRM ? "no return" : sig == SIGABRT ? "abort" : sig == SIGILL || sig == SIGTRAP ? "a trap"
                     : sig == SIGFPE ? "a divide error" : "an unmapped address";
  if (!g_why[0]) snprintf(g_why, sizeof g_why, "%s at %s (address %p)", kind, Where((uint64_t)g[REG_RIP], at), info->si_addr);
  g_fault_rsp = (uint64_t)g[REG_RSP];
  g_guarded = 0;
  siglongjmp(g_stop, 1);
}

// The pages this process changed since it was forked (exclusive to it), or since the snapshot was mapped (no longer file pages). The
// pagemap is opened here, by the process that asks: a descriptor inherited over the fork shows the parent's pages, not the child's.
template <class F>
void EachDirtyPage(bool since_fork, F&& f) {
  const int map = open("/proc/self/pagemap", O_RDONLY);
  if (map < 0) Die("cannot open the pagemap");
  static uint64_t e[kPagemapChunk];
  const uint64_t want = kPagePresent | (since_fork ? kPageExclusive : 0);
  const auto scan = [&](uint64_t va, uint64_t size) {
    for (uint64_t o = 0; o < size;) {
      const uint64_t n = std::min<uint64_t>((size - o) / kPage, kPagemapChunk);
      const ssize_t got = pread(map, e, n * 8, (off_t)((va + o) / kPage * 8));
      if (got <= 0) Die("pagemap");
      for (uint64_t i = 0; i < (uint64_t)got / 8; ++i)
        if ((e[i] & (want | kPageFile)) == want) f(va + o + i * kPage);
      o += (uint64_t)got / 8 * kPage;
    }
  };
  for (const Run& r : g_runs) scan(r.va, r.size);
  scan(g_stack_limit, *(uint64_t*)(g_ctx.teb + kTebStackBase) - g_stack_limit);
  if (g_arena) scan(kArena, *(const uint64_t*)kArena ? *(const uint64_t*)kArena - kArena : 0);
  close(map);
}

bool Native(const Cpu& in, uint64_t target, uint64_t flags) {
  g_in = in;
  g_target = target;
  g_flags = flags;
  *(uint64_t*)in.gpr[4] = (uint64_t)native_leave;
  g_why[0] = 0;
  if (sigsetjmp(g_stop, 1)) return false;
  g_guarded = 1;
  native_enter();
  g_guarded = 0;
  if (g_out.gpr[4] != in.gpr[4] + 8) { snprintf(g_why, sizeof g_why, "returned with rsp off by %lld", (long long)(g_out.gpr[4] - in.gpr[4] - 8)); return false; }
  return true;
}

// ---- the translated side ----
PesState g_state;
uint64_t g_missing = 0;

bool Translated(const Cpu& in, uint64_t target) {
  std::memcpy(g_state.gpr, in.gpr, sizeof g_state.gpr);
  std::memcpy(g_state.xmm, in.xmm, sizeof g_state.xmm);
  g_state.gs_base = g_ctx.teb;
  g_why[0] = 0;
  g_missing = 0;
  if (sigsetjmp(g_stop, 1)) return false;
  g_guarded = 1;
  *(uint64_t*)in.gpr[4] = 0;  // the translated CALL pushes 0 where the CPU pushes the return address
  pes_dispatch_lookup(target).fn(g_state);
  g_guarded = 0;
  if (g_state.gpr[4] != in.gpr[4]) {  // the translated CALL pops the return address
    snprintf(g_why, sizeof g_why, "returned with rsp off by %lld", (long long)(g_state.gpr[4] - in.gpr[4]));
    return false;
  }
  return true;
}

void OnMissing(uint64_t t) {
  g_missing = t;
  snprintf(g_why, sizeof g_why, "reaches %#llx, which the layer does not hold", (unsigned long long)t);
  g_guarded = 0;
  siglongjmp(g_stop, 1);
}

// GF's own services replace PES's allocator and registry in production. Here the call must do what PES does, on PES's memory: it
// runs PES's bytes at the address the dispatch asked for.
uint64_t g_service_va = 0;
// cpp: what the layer lacks runs as PES's bytes, and is counted; so do the functions the caller changed in PES's code (listeners that return at once).
bool g_lent = false;
std::set<uint64_t> g_lent_always;
std::map<uint64_t, uint64_t> g_lent_calls;
std::map<uint64_t, uint64_t> g_import_slots;  // the image dump's import address -> its slot
void ReadImportSlots() {
  constexpr uint64_t kImageBase = 0x140000000;
  for (const auto [lo, hi] : {std::pair<uint64_t, uint64_t>{0x15B960000, 0x15B968DA0}, {0x14252F000, 0x142530800}})  // the packer's copy, the table
    for (uint64_t slot = lo; slot < hi; slot += 8) {
      uint64_t to = 0;
      if (pread(g_image_fd, &to, sizeof to, (off_t)(slot - kImageBase)) == (ssize_t)sizeof to && to >> 40 == 0x6F) g_import_slots[to] = slot;
    }
}
void PesOwnService(PesState& s) {
  sigjmp_buf outer;
  std::memcpy(&outer, &g_stop, sizeof outer);
  Cpu in;
  std::memcpy(in.gpr, s.gpr, sizeof in.gpr);
  std::memcpy(in.xmm, s.xmm, sizeof in.xmm);
  const uint64_t slot = in.gpr[4];
  const bool ok = Native(in, g_service_va, g_ctx.flags);
  std::memcpy(&g_stop, &outer, sizeof outer);
  if (!ok) siglongjmp(g_stop, 1);
  g_guarded = 1;
  *(uint64_t*)slot = 0;
  std::memcpy(s.gpr, g_out.gpr, sizeof s.gpr);
  std::memcpy(s.xmm, g_out.xmm, sizeof s.xmm);
  s.gpr[4] = slot;
}

}  // namespace

PesDispatch __real__Z19pes_dispatch_lookupm(uint64_t) __asm__("__real__Z19pes_dispatch_lookupm");
PesDispatch __wrap__Z19pes_dispatch_lookupm(uint64_t t) __asm__("__wrap__Z19pes_dispatch_lookupm");
void __real__Z16pes_fn_14195D010R8PesState(PesState& s) __asm__("__real__Z16pes_fn_14195D010R8PesState");
void __wrap__Z16pes_fn_14195D010R8PesState(PesState& s) __asm__("__wrap__Z16pes_fn_14195D010R8PesState");
// The pose buffer it waits for has been read (native_replay.py POSE_IS_READ).
void __wrap__Z16pes_fn_14195D010R8PesState(PesState& s) {
  const uint64_t ring = s.rd(s.gpr[1] + 8, 8), first = s.rd(ring + 8, 8);
  if (first != s.rd(ring + 0x10, 8)) s.wr(s.rd(first + 8 * s.rd(ring + 0x20, 4), 8) + 0x2C, 0, 4);
  __real__Z16pes_fn_14195D010R8PesState(s);
}
PesDispatch __wrap__Z19pes_dispatch_lookupm(uint64_t t) {
  const PesDispatch d = __real__Z19pes_dispatch_lookupm(t);
  for (auto service : {pes_native_heap_alloc, pes_native_heap_free, pes_native_heap_owns, pes_native_heap_trim})
    if (d.fn == service) {
      g_service_va = t;
      return {PesOwnService};
    }
  if (g_lent && (!d.fn || g_lent_always.count(t))) {
    // An import without a model: the layer holds the address the image dump had for it. The capture's own is lent, named by its slot.
    const auto import = g_import_slots.find(t);
    ++g_lent_calls[import == g_import_slots.end() ? t : import->second];
    if (import != g_import_slots.end()) t = *(const uint64_t*)import->second;
    g_service_va = t;
    return {PesOwnService};
  }
  return d;
}

namespace {

// ---- check: one stepped run, two children per tested entry ----
struct Result {  // in shared memory, written by one child
  bool ran, ok;
  char why[sizeof g_why];
  uint64_t missing;
  Cpu out;
  size_t pages;
  struct { uint64_t va; uint32_t at; } index[kResultPages];  // by va; at: the page's place in bytes
  uint8_t bytes[kResultPages][kPage];
};
struct Function {
  int entered = 0, checked = 0, same = 0, scratch = 0;
  std::string problem;  // the first difference; a scratch one only while there is no other
  bool scratch_only = true;
};
Result *g_native, *g_translated;
std::map<uint64_t, Function> g_functions;  // the functions the layer holds, by address
std::set<uint64_t> g_absent;                // function starts entered that it does not hold
std::set<uint64_t> g_starts;
std::vector<bool> g_ran;  // by address - kCodeLo: executed (the plain code only)
int g_per = 1;
uint64_t g_prev = 0, g_steps = 0, g_until_rsp = 0;

// In a child: keeps the pages it changed for the process that compares.
void KeepPages(Result& r) {
  r.pages = 0;
  EachDirtyPage(true, [&](uint64_t page) {
    if (r.pages == kResultPages) { r.ok = false; snprintf(r.why, sizeof r.why, "changes more than %zu pages", kResultPages); return; }
    if (!r.ok) return;
    r.index[r.pages] = {page, (uint32_t)r.pages};
    std::memcpy(r.bytes[r.pages++], (void*)page, kPage);
  });
  std::sort(r.index, r.index + r.pages, [](const auto& a, const auto& b) { return a.va < b.va; });
}

void Child(bool translated, const Cpu& in, uint64_t va, uint64_t flags) {
  Result& r = *(translated ? g_translated : g_native);
  alarm(kChildLimit_s);
  r.ok = translated ? Translated(in, va) : Native(in, va, flags);
  std::memcpy(r.why, g_why, sizeof r.why);
  r.missing = g_missing;
  if (translated) {
    std::memcpy(r.out.gpr, g_state.gpr, sizeof r.out.gpr);
    std::memcpy(r.out.xmm, g_state.xmm, sizeof r.out.xmm);
  } else r.out = g_out;
  if (r.ok) KeepPages(r);
  r.ran = true;
  _exit(0);
}

const uint8_t* PageOf(const Result& r, uint64_t va) {
  const auto* e = r.index + r.pages;
  const auto* p = std::lower_bound(r.index, e, va, [](const auto& i, uint64_t want) { return i.va < want; });
  return p != e && p->va == va ? r.bytes[p->at] : (const uint8_t*)va;  // unchanged there: what this process still holds
}

// A child changes the last page of every memory run it can (most of them pages nobody has touched), a page this process has written and
// one of the stack, and this process must see every change through what the child kept: a check that loses changed pages reports
// agreement, or a difference that is not there.
void ProveTheComparison(uint64_t written) {
  std::vector<uint64_t> changed = {written & ~(kPage - 1), g_stack_limit};
  for (const Run& r : g_runs)
    if (changed.size() < kResultPages / 2) changed.push_back(r.va + r.size - kPage);
  const pid_t pid = (pid_t)syscall(SYS_fork);
  if (pid == 0) {
    for (uint64_t page : std::set<uint64_t>(changed.begin(), changed.end())) *(volatile uint8_t*)page = *(volatile uint8_t*)page ^ 1;
    g_native->ok = true;
    KeepPages(*g_native);
    _exit(g_native->ok ? 0 : 1);
  }
  int st;
  waitpid(pid, &st, 0);
  if (!WIFEXITED(st) || WEXITSTATUS(st)) Die("the page scan fails");
  for (uint64_t page : changed)
    if (PageOf(*g_native, page)[0] != (*(const uint8_t*)page ^ 1)) Die("the comparison loses changed pages");
}

constexpr const char* kRegisters[] = {"rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"};

std::string RegistersDiffer(std::initializer_list<int> gprs, std::initializer_list<int> xmms, const Cpu* in = nullptr) {
  const Cpu &n = g_native->out, &t = g_translated->out;
  char b[200];
  for (int r : gprs)
    if (n.gpr[r] != t.gpr[r]) {
      const int n_ = snprintf(b, sizeof b, "%s %#llx, PES %#llx", kRegisters[r], (unsigned long long)t.gpr[r], (unsigned long long)n.gpr[r]);
      if (in) snprintf(b + n_, sizeof b - (size_t)n_, ", at entry %#llx, rsp %#llx", (unsigned long long)in->gpr[r], (unsigned long long)in->gpr[4]);
      return b;
    }
  for (int x : xmms)
    if (std::memcmp(n.xmm[x], t.xmm[x], 16)) {
      snprintf(b, sizeof b, "xmm%d %016llx%016llx, PES %016llx%016llx", x, (unsigned long long)t.xmm[x][1], (unsigned long long)t.xmm[x][0],
               (unsigned long long)n.xmm[x][1], (unsigned long long)n.xmm[x][0]);
      return b;
    }
  return "";
}

std::string Compare(const Cpu& in) {
  const Result &n = *g_native, &t = *g_translated;
  char b[200];
  // The registers the Windows x64 ABI preserves over a call.
  if (std::string kept = RegistersDiffer({3, 5, 6, 7, 12, 13, 14, 15}, {6, 7, 8, 9, 10, 11, 12, 13, 14, 15}, &in); !kept.empty()) return kept;
  std::set<uint64_t> pages;
  for (const Result* r : {&n, &t})
    for (size_t i = 0; i < r->pages; ++i) pages.insert(r->index[i].va);
  // Below the caller's frame, gone once the function returned; and the return slot with the home space above it, which the ABI
  // gives to the callee as scratch.
  const uint64_t dead_lo = g_stack_limit, dead_hi = in.gpr[4] + 8 + kHomeSpace;
  constexpr int kShown = 3;
  int words = 0;
  std::string first;
  for (uint64_t page : pages) {
    const uint8_t *a = PageOf(n, page), *c = PageOf(t, page);
    if (!std::memcmp(a, c, kPage)) continue;
    for (uint64_t i = 0; i < kPage; i += 8) {
      if (!std::memcmp(a + i, c + i, 8) || (page + i >= dead_lo && page + i < dead_hi)) continue;
      if (++words > kShown) continue;
      uint64_t pes, ours;
      std::memcpy(&pes, a + i, 8);
      std::memcpy(&ours, c + i, 8);
      snprintf(b, sizeof b, "%s[%#llx] is %#llx, PES writes %#llx", first.empty() ? "" : "; ", (unsigned long long)(page + i),
               (unsigned long long)ours, (unsigned long long)pes);
      first += b;
    }
  }
  return words > kShown ? first + "; " + std::to_string(words) + " words in all" : first;
}

void CheckEntry(uint64_t va, const Cpu& in, uint64_t flags) {
  Function& f = g_functions[va];
  g_native->ran = g_translated->ran = false;
  for (bool translated : {false, true}) {
    const pid_t pid = (pid_t)syscall(SYS_fork);
    if (pid == 0) Child(translated, in, va, flags);
    int st;
    waitpid(pid, &st, 0);
    if (!translated && (!g_native->ran || !g_native->ok)) return;  // PES itself does not come back from here in one thread
  }
  ++f.checked;
  std::string why = !g_translated->ran ? "the translation killed its process" : !g_translated->ok ? g_translated->why : Compare(in);
  if (!why.empty()) {
    if (f.problem.empty() || f.scratch_only) f.problem = why;
    f.scratch_only = false;
    return;
  }
  ++f.same;
  if (std::string left = RegistersDiffer({0}, {0}); !left.empty()) {
    ++f.scratch;
    if (f.problem.empty()) f.problem = left;
  }
}

bool AfterCallOrJump(uint64_t prev) {
  const uint8_t* p = (const uint8_t*)prev;
  if (*p == 0xF2 || *p == 0xF3) ++p;
  if ((*p & 0xF0) == 0x40) ++p;
  return *p == 0xE8 || *p == 0xE9 || *p == 0xEB || (*p == 0xFF && ((p[1] >> 3 & 7) == 2 || (p[1] >> 3 & 7) == 4)) || (*p & 0xF0) == 0x70 ||
         (*p == 0x0F && (p[1] & 0xF0) == 0x80);
}

struct Watched { uint64_t va, value; };
std::vector<Watched> g_watched;
int g_watch_from = 1;  // watch, check: the first stepped frame (check steps no other)
uint64_t g_at;  // the instruction that has just run

struct Later { int frame; uint64_t va; uint32_t value; };
std::vector<Later> g_later;
struct Call { int frame; uint64_t va, rcx; bool through; float time; };  // frame 0: every frame; through: the argument is the word at rcx; time: xmm1
std::vector<Call> g_calls;

// run: a breakpoint (INT3) on every hooked function. A hit is counted, the first ones are printed, and the instruction runs stepped.
struct Hook { uint64_t hits = 0; uint8_t byte = 0; bool all = false; };
std::map<uint64_t, Hook> g_hooks;
uint64_t g_hook_stepped;  // the hooked function whose first instruction is running, or 0
int g_frame;
constexpr uint64_t kShownHits = 12;
constexpr uint8_t kInt3 = 0xCC;

// ---- files (FILES=DIR): the six CRI calls under PES's file reader, answered from a directory as stubs.json's gf-services answer them, and
// the two stages a worker thread would run for a queued handle, run between frames.
std::string g_files;
std::vector<uint64_t> g_handles;
constexpr uint64_t kQueueFile = 0x1414A8790, kReadStage = 0x1414A9280, kDecodeStage = 0x1414A8F10;  // rcx: the handle
constexpr uint64_t kHandleState = 8;  // u8: 2 waits for the read stage, 5 for the decode stage, 3 and 4 between them
constexpr uint8_t kWaitsRead = 2, kWaitsDecode = 5;
constexpr uint64_t kOpBytes = 0x160, kOpStatus = 0x1C, kOpCallback = 0x148, kOpArgument = 0x150;  // the loader operation's fields
constexpr uint32_t kComplete = 2, kFailed = 3, kCriOk = 0, kCriInvalid = 0xFFFFFFFE;

int OpenFile(const char* path) {
  std::string at = g_files + "/" + path;
  for (char& c : at) if (c >= 'A' && c <= 'Z' && &c >= at.data() + g_files.size()) c += 'a' - 'A';
  const int fd = open(at.c_str(), O_RDONLY);
  printf("FILE frame %d %s %s\n", g_frame, fd < 0 ? "missing" : "served", path);
  return fd;
}

void ServeFiles() {
#define MS __attribute__((ms_abi))
  static const auto stat = [](void*, const char* path, int64_t* size) MS -> uint32_t {
    const int fd = OpenFile(path);
    *size = fd < 0 ? -1 : lseek(fd, 0, SEEK_END);
    if (fd >= 0) close(fd);
    return fd < 0 ? kCriInvalid : kCriOk;
  };
  static const auto create = [](void** op) MS -> uint32_t { *op = calloc(1, kOpBytes); return kCriOk; };
  static const auto callback = [](uint8_t* op, uint64_t function, uint64_t argument) MS -> uint32_t {
    *(uint64_t*)(op + kOpCallback) = function;
    *(uint64_t*)(op + kOpArgument) = argument;
    return kCriOk;
  };
  static const auto load = [](uint8_t* op, void*, const char* path, int64_t offset, int64_t size, void* buffer, int64_t room) MS -> uint32_t {
    const int fd = OpenFile(path);
    const int64_t want = std::min(size, room);
    const bool ok = fd >= 0 && pread(fd, buffer, (size_t)want, offset) == want;
    if (fd >= 0) close(fd);
    *(uint32_t*)(op + kOpStatus) = ok ? kComplete : kFailed;
    return ok ? kCriOk : kCriInvalid;
  };
  static const auto status = [](const uint8_t* op, uint32_t* out) MS -> uint32_t { *out = *(const uint32_t*)(op + kOpStatus); return kCriOk; };
  static const auto destroy = [](void* op) MS -> uint32_t { free(op); return kCriOk; };
  const auto replace = [](uint64_t va, uint64_t with) {  // mov rax, imm64; jmp rax
    uint8_t code[12] = {0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xE0};
    std::memcpy(code + 2, &with, sizeof with);
    std::memcpy((void*)va, code, sizeof code);
  };
  replace(0x1415A2FD0, (uint64_t)(uint32_t(MS*)(void*, const char*, int64_t*))stat);
  replace(0x1415A6CA8, (uint64_t)(uint32_t(MS*)(void**))create);
  replace(0x1415A734C, (uint64_t)(uint32_t(MS*)(uint8_t*, uint64_t, uint64_t))callback);
  replace(0x1415A71B8, (uint64_t)(uint32_t(MS*)(uint8_t*, void*, const char*, int64_t, int64_t, void*, int64_t))load);
  replace(0x1415A70B4, (uint64_t)(uint32_t(MS*)(const uint8_t*, uint32_t*))status);
  replace(0x1415A6CBC, (uint64_t)(uint32_t(MS*)(void*))destroy);
#undef MS
}

// Prints the text an argument points to, directly or through a pointer (a std::string of 16 characters or more).
void PrintText(const char* name, uint64_t at) {
  constexpr size_t kLongest = 200, kShortest = 4;
  for (int through = 0; through < 2; ++through) {
    char text[kLongest] = {};
    iovec to{text, kLongest - 1}, from{(void*)at, kLongest - 1};
    if (process_vm_readv(getpid(), &to, 1, &from, 1, 0) < (ssize_t)sizeof at) return;
    size_t n = 0;
    while (text[n] >= ' ' && text[n] <= '~') ++n;
    if (n >= kShortest && !text[n]) {
      printf("   %s%s \"%s\"\n", through ? "*" : "", name, text);
      return;
    }
    std::memcpy(&at, text, sizeof at);
  }
}

void OnHook(int sig, siginfo_t* info, void* v) {
  greg_t* g = ((ucontext_t*)v)->uc_mcontext.gregs;
  if (g_hook_stepped) {
    *(uint8_t*)g_hook_stepped = kInt3;
    g_hook_stepped = 0;
    g[REG_EFL] &= ~(greg_t)kTrapFlag;
    return;
  }
  const auto it = g_hooks.find((uint64_t)g[REG_RIP] - 1);
  if (it == g_hooks.end()) return OnFault(sig, info, v);
  if (it->first == kQueueFile && !g_files.empty()) g_handles.push_back((uint64_t)g[REG_RCX]);
  if (it->second.hits++ < kShownHits || it->second.all) {
    printf("HIT %#llx frame %d rcx %llx rdx %llx r8 %llx r9 %llx from %#llx\n", (unsigned long long)it->first, g_frame, (unsigned long long)g[REG_RCX],
           (unsigned long long)g[REG_RDX], (unsigned long long)g[REG_R8], (unsigned long long)g[REG_R9], *(unsigned long long*)g[REG_RSP]);
    PrintText("rcx", (uint64_t)g[REG_RCX]);
    PrintText("rdx", (uint64_t)g[REG_RDX]);
    PrintText("r8", (uint64_t)g[REG_R8]);
  }
  *(uint8_t*)it->first = it->second.byte;
  g[REG_RIP] = (greg_t)it->first;
  g[REG_EFL] |= (greg_t)kTrapFlag;
  g_hook_stepped = it->first;
}

void OnWatchedStep(int, siginfo_t*, void* v) {
  greg_t* g = ((ucontext_t*)v)->uc_mcontext.gregs;
  const uint64_t rip = (uint64_t)g[REG_RIP];
  ++g_steps;
  for (Watched& w : g_watched) {
    const uint64_t now = *(const uint64_t*)w.va;
    if (now == w.value) continue;
    printf("WRITE %#llx %016llx -> %016llx by %#llx, step %llu\n", (unsigned long long)w.va, (unsigned long long)w.value, (unsigned long long)now,
           (unsigned long long)g_at, (unsigned long long)g_steps);
    w.value = now;
    g_fault_rsp = (uint64_t)g[REG_RSP];
    PrintCallers();
  }
  g_at = rip;
  if (rip == (uint64_t)native_leave) g[REG_EFL] &= ~(greg_t)kTrapFlag;
}

// After every instruction of the stepped run.
void OnStep(int, siginfo_t*, void* v) {
  ucontext_t* uc = (ucontext_t*)v;
  greg_t* g = uc->uc_mcontext.gregs;
  const uint64_t rip = (uint64_t)g[REG_RIP];
  ++g_steps;
  if (rip == (uint64_t)native_leave) {
    g[REG_EFL] &= ~(greg_t)kTrapFlag;
    return;
  }
  const bool plain = rip >= kCodeLo && rip < kCodeHi;
  if (plain) g_ran[rip - kCodeLo] = true;
  if ((plain || (rip >= kPackedLo && rip < kPackedHi)) && g_starts.count(rip) && (!g_prev || AfterCallOrJump(g_prev))) {
    const auto it = g_functions.find(rip);
    if (it == g_functions.end()) g_absent.insert(rip);
    else if (it->second.entered++ < g_per && (g_hooks.empty() || g_hooks.count(rip))) {
      static constexpr int kOrder[] = {REG_RAX, REG_RCX, REG_RDX, REG_RBX, REG_RSP, REG_RBP, REG_RSI, REG_RDI,
                                       REG_R8, REG_R9, REG_R10, REG_R11, REG_R12, REG_R13, REG_R14, REG_R15};
      Cpu in;
      for (int i = 0; i < 16; ++i) in.gpr[i] = (uint64_t)g[kOrder[i]];
      std::memcpy(in.xmm, uc->uc_mcontext.fpregs->_xmm, sizeof in.xmm);
      CheckEntry(rip, in, (uint64_t)g[REG_EFL] & ~kTrapFlag);
    }
  }
  g_prev = (plain || rip >= kPackedLo) ? rip : 0;
}

void WriteChanges(const std::string& path, uint64_t slot) {
  FILE* f = fopen(path.c_str(), "w");
  long pages = 0, bytes = 0;
  uint8_t before[kPage];
  EachDirtyPage(false, [&](uint64_t page) {
    ++pages;
    const auto r = std::upper_bound(g_runs.begin(), g_runs.end(), page, [](uint64_t a, const Run& m) { return a < m.va; }) - 1;
    if (r < g_runs.begin() || page >= r->va + r->size) std::memset(before, 0, kPage);
    else if (pread(r->source ? g_image_fd : g_mem_fd, before, kPage, (off_t)(r->offset + page - r->va)) != (ssize_t)kPage) Die("snapshot page");
    for (uint64_t i = 0; i < kPage; ++i) {
      const uint8_t now = ((const uint8_t*)page)[i];
      if (now != before[i] && !(page + i >= g_stack_limit && page + i < slot + 8)) { fprintf(f, "%llx %02x\n", (unsigned long long)(page + i), now); ++bytes; }
    }
  });
  fclose(f);
  printf("%ld pages touched, %ld live bytes changed\n", pages, bytes);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 5) Die("usage: native_replay SNAPSHOT_DIR IMAGE run|check|watch RETURN_SLOT(hex, 0: the call's own) [N [ADDRESS=VALUE|?ADDRESS|!ADDRESS...]]");
  const std::string dir = argv[1], mode = argv[3];
  const int n = argc > 5 ? atoi(argv[5]) : 1;
  if (mode == "check" && !&pes_layer_built_with_by_lookup) Die("check needs a library built without --identity-memory (build_layer.py --by-lookup)");
  ReadAll(dir + "/native_ctx.bin", g_ctx);
  g_mem_fd = open((dir + "/mem.bin").c_str(), O_RDONLY);
  g_image_fd = open(argv[2], O_RDONLY);
  if (g_mem_fd < 0 || g_image_fd < 0) Die("cannot open the snapshot or the image");
  constexpr size_t kAltStack = 1 << 20;
  stack_t ss{};
  ss.ss_sp = mmap(nullptr, kAltStack, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
  ss.ss_size = kAltStack;
  g_native = (Result*)mmap(nullptr, 2 * sizeof(Result), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
  g_translated = g_native + 1;
  if (mode == "check") {
    g_ran.resize(kCodeHi - kCodeLo);
    FILE* f = fopen((dir + "/native_starts.txt").c_str(), "r");
    if (!f) Die("no native_starts.txt");
    unsigned long long va;
    while (fscanf(f, "%llx", &va) == 1) {
      g_starts.insert(va);
      if (__real__Z19pes_dispatch_lookupm(va).fn) g_functions[va];
    }
    fclose(f);
  }
  MapSnapshot(dir);
  for (int i = 6; i < argc; ++i) {  // a 4-byte word the capture did not hold
    char* value;
    if (!strncmp(argv[i], "FROM=", 5)) {
      g_watch_from = atoi(argv[i] + 5);
      continue;
    }
    if (!strncmp(argv[i], "BLOCK=", 6)) {
      g_gfx_blocks.insert(strtoull(argv[i] + 6, nullptr, 16));
      continue;
    }
    if (!strncmp(argv[i], "FILES=", 6)) {
      g_files = argv[i] + 6;
      g_hooks[kQueueFile];
      continue;
    }
    if (argv[i][0] == '!') {
      const bool all = argv[i][1] == '!';  // !!ADDRESS prints every call
      g_hooks[strtoull(argv[i] + 1 + all, nullptr, 16)].all = all;
      continue;
    }
    if (argv[i][0] == '?') {
      const uint64_t va = strtoull(argv[i] + 1, nullptr, 16);
      g_watched.push_back({va, *(const uint64_t*)va});
      continue;
    }
    uint64_t at = strtoull(argv[i], &value, 16);
    if (*value == '>') {  // FRAME>FUNCTION,[*]RCX[,XMM1]: a call the frame does not make, before that frame (0: before every one)
      const int frame = atoi(argv[i]);
      at = strtoull(value + 1, &value, 16);
      if (*value != ',') Die("FRAME>FUNCTION,[*]RCX[,XMM1]");
      const bool through = value[1] == '*';
      const uint64_t rcx = strtoull(value + 1 + through, &value, 16);
      g_calls.push_back({frame, at, rcx, through, *value == ',' ? strtof(value + 1, nullptr) : 0.0f});
      continue;
    }
    if (*value == '@') {  // FRAME@ADDRESS=VALUE, the frame decimal: before that frame, counted from 1
      const int frame = atoi(argv[i]);
      at = strtoull(value + 1, &value, 16);
      if (*value != '=') Die("FRAME@ADDRESS=VALUE");
      g_later.push_back({frame, at, (uint32_t)strtoul(value + 1, nullptr, 16)});
      continue;
    }
    if (*value != '=') Die("ADDRESS=VALUE, both hex");
    if (at >= kCodeLo && at < kCodeHi) g_lent_always.insert(at);
    *(uint32_t*)at = (uint32_t)strtoul(value + 1, nullptr, 16);
  }
  sigaltstack(&ss, nullptr);
  struct sigaction sa{};
  sa.sa_sigaction = OnFault;
  sa.sa_flags = SA_SIGINFO | SA_ONSTACK | SA_NODEFER;
  for (int sig : {SIGSEGV, SIGILL, SIGBUS, SIGFPE, SIGTRAP, SIGABRT, SIGALRM, SIGSYS}) sigaction(sig, &sa, nullptr);
  syscall(SYS_arch_prctl, ARCH_SET_GS, g_ctx.teb);
  g_game_mxcsr = (uint32_t)g_ctx.mxcsr;
  g_state.mem.flat = (uint8_t*)1;  // every address is itself: the translated code works on the mapped snapshot
  g_state.mem.flat_base = 1;
  g_state.mem.flat_size = ~0ULL >> 1;
  pes_dispatch_missing_handler = OnMissing;
  ForbidGameSyscalls();

  const uint64_t asked = strtoull(argv[4], nullptr, 16);
  const uint64_t slot = asked ? asked : g_ctx.cpu.gpr[4];
  Cpu in = g_ctx.cpu;
  // The run ends when the frame holding `slot` returns: that return address, not the call's own, is replaced.
  const uint64_t own = *(uint64_t*)in.gpr[4];
  g_in = in;
  g_target = g_ctx.entry;
  g_flags = g_ctx.flags;
  *(uint64_t*)slot = (uint64_t)native_leave;
  if (slot != in.gpr[4] && own != g_ctx.ret) Die("the captured return address is not the snapshot's");

  if (mode == "check") {
    ProveTheComparison(slot);
    ShareTheFloatLibrary();
    g_per = n;
    sa.sa_sigaction = OnStep;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGTRAP, &sa, nullptr);
  }
  if (mode != "check" || g_watch_from > 1) AnswerTheSystem();
  const bool cpp = mode == "cpp";
  if (cpp || mode == "model") ShareTheFloatLibrary();  // the two sides of a comparison call the same float functions
  if (cpp) g_lent = true;
  if (cpp) ReadImportSlots();
  if (!g_files.empty()) ServeFiles();
  if (mode == "watch") {
    sa.sa_sigaction = OnWatchedStep;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGTRAP, &sa, nullptr);
  }
  if (mode == "run" && !g_hooks.empty()) {
    sa.sa_sigaction = OnHook;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigaction(SIGTRAP, &sa, nullptr);
    for (auto& [va, hook] : g_hooks) {
      hook.byte = *(uint8_t*)va;
      *(uint8_t*)va = kInt3;
    }
  }
  const int times = mode == "check" ? g_watch_from : n;  // the same call again on what it left: a frame after a frame
  const auto call = [&](uint64_t va, uint64_t rcx, float time = 0) {  // one PES function on the frame's thread, between two frames
    g_in = in;
    g_in.gpr[1] = rcx;
    std::memcpy(g_in.xmm[1], &time, sizeof time);
    g_target = va;
    *(uint64_t*)slot = (uint64_t)native_leave;
    g_guarded = 1;
    native_enter();
    g_guarded = 0;
    g_in = in;
    g_target = g_ctx.entry;
  };
  const bool between_frames = SavedBetweenFrames(dir);
  // PES_FRAME_TIMES=1: a line `FRAME_US <us>` for each frame of a run, printed when the run is over.
  std::vector<double> frame_at;
  const bool timed = getenv("PES_FRAME_TIMES") != nullptr;
  if (timed) frame_at.reserve(size_t(times) + 1);
  const double t0 = Now();
  if (sigsetjmp(g_stop, 1)) {
    alarm(0);
    printf("STOP in frame %d: %s after %llu steps\n", g_frame, g_why, (unsigned long long)g_steps);
    PrintCallers();
    if (mode == "run") WriteChanges(dir + "/native_writes.txt", slot);
    if (mode != "check") return 1;
  } else {
    for (int i = 0; i < times; ++i) {
      if (timed) frame_at.push_back(Now());
      g_in = in;
      g_frame = i + 1;
      if ((mode == "watch" || mode == "check") && g_frame >= g_watch_from) g_flags |= kTrapFlag;
      if (mode == "watch" && g_frame == g_watch_from)
        for (Watched& w : g_watched) w.value = *(const uint64_t*)w.va;
      if (mode == "run" || cpp) alarm(kFrameLimit_s);
      for (const Later& l : g_later)
        if (l.frame == g_frame) *(uint32_t*)l.va = l.value;
      for (const Call& c : g_calls)
        if (!c.frame || c.frame == g_frame) call(c.va, c.through ? *(const uint64_t*)c.rcx : c.rcx, c.time);
      for (size_t k = 0; k < g_handles.size();) {
        const uint64_t handle = g_handles[k];
        const uint8_t state = *(const uint8_t*)(handle + kHandleState);
        if (state == kWaitsRead || state == kWaitsDecode) call(state == kWaitsRead ? kReadStage : kDecodeStage, handle);
        if (state < kWaitsRead || state > kWaitsDecode) g_handles.erase(g_handles.begin() + (long)k);
        else ++k;
      }
      if ((i || between_frames) && g_ctx.entry == kGraphRun) {
        g_target = kKernelFrame;
        *(uint32_t*)(in.gpr[1] + kGraphWorkers) = 0;  // one frame's setting: the graph takes it and leaves "all workers"
        g_in.gpr[1] = in.gpr[3];  // rcx, rdx: its two arguments, which it holds in rbx and rdi when it calls the graph
        g_in.gpr[2] = in.gpr[7];
      }
      if (cpp) {
        const uint64_t target = g_target;
        const Cpu call = g_in;
        if (!Translated(call, target)) {
          printf("STOP in frame %d: %s\n", g_frame, g_why);
          g_fault_rsp = g_state.gpr[4];
          PrintCallers();
          break;
        }
        continue;
      }
      *(uint64_t*)slot = (uint64_t)native_leave;
      g_guarded = 1;
      native_enter();
      g_guarded = 0;
      if (mode != "run") continue;
      for (Watched& w : g_watched) {
        const uint64_t now = *(const uint64_t*)w.va;
        if (now != w.value) printf("FRAME %d %#llx %016llx\n", i + 1, (unsigned long long)w.va, (unsigned long long)now);
        w.value = now;
      }
    }
    if (timed) {
      frame_at.push_back(Now());
      for (size_t i = 1; i < frame_at.size(); ++i) printf("FRAME_US %.1f\n", (frame_at[i] - frame_at[i - 1]) * 1e6);
    }
    printf("returned rax %016llx xmm0 %016llx%016llx rsp %+lld in %.1f us\n", (unsigned long long)g_out.gpr[0], (unsigned long long)g_out.xmm[0][1],
           (unsigned long long)g_out.xmm[0][0], (long long)(g_out.gpr[4] - slot), (Now() - t0) * 1e6);
  }
  alarm(0);
  if (mode == "run") for (const auto& [va, hook] : g_hooks) {
    *(uint8_t*)va = hook.byte;
    printf("HOOK %#llx %llu calls\n", (unsigned long long)va, (unsigned long long)hook.hits);
  }
  for (const auto& [va, calls] : g_lent_calls) printf("LENT %#llx %llu\n", (unsigned long long)va, (unsigned long long)calls);
  if (mode == "run" || mode == "model" || cpp) WriteChanges(dir + (cpp ? "/native_cpp.txt" : "/native_writes.txt"), slot);
  if (mode == "check") {
    FILE* f = fopen((dir + "/native_check.txt").c_str(), "w");
    long checked = 0, same = 0;
    for (const auto& [va, fn] : g_functions)
      if (fn.entered) {
        fprintf(f, "F %llx %d %d %d %d %s\n", (unsigned long long)va, fn.entered, fn.checked, fn.same, fn.scratch, fn.problem.c_str());
        checked += fn.checked > 0;
        same += fn.checked && fn.checked == fn.same;
      }
    for (uint64_t va : g_absent) fprintf(f, "A %llx\n", (unsigned long long)va);
    for (uint64_t i = 0; i < g_ran.size(); ++i)
      if (g_ran[i]) fprintf(f, "X %llx\n", (unsigned long long)(kCodeLo + i));
    fclose(f);
    printf("%llu instructions, %zu functions entered that the layer lacks, %ld checked, %ld identical, %.1f s\n", (unsigned long long)g_steps,
           g_absent.size(), checked, same, Now() - t0);
  }
  return 0;
}
