// Development builds only (PES_EMULATE): what the layer lacks runs in a CPU emulator on the match's own memory, so one run finds all of it.
#include "pes_match_emulate.hpp"

#include <sys/mman.h>
#include <unicorn/unicorn.h>
#include <xmmintrin.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <set>
#include <vector>

#include "pes_packed.hpp"
#include "pes_match_process.hpp"

namespace {

constexpr uint64_t kPage = 0x1000, kChunk = 0x100000;
constexpr int kGpr[16] = {UC_X86_REG_RAX, UC_X86_REG_RCX, UC_X86_REG_RDX, UC_X86_REG_RBX, UC_X86_REG_RSP, UC_X86_REG_RBP, UC_X86_REG_RSI, UC_X86_REG_RDI,
                          UC_X86_REG_R8,  UC_X86_REG_R9,  UC_X86_REG_R10, UC_X86_REG_R11, UC_X86_REG_R12, UC_X86_REG_R13, UC_X86_REG_R14, UC_X86_REG_R15};
constexpr int RCX = 1, RSP = 4;
enum Flag : uint64_t { kCarry = 1, kAlwaysSet = 2, kParity = 4, kZero = 0x40, kSign = 0x80, kInterrupts = 0x200, kOverflow = 0x800 };

uc_engine* g_uc;
FILE* g_found;
uint64_t g_entry;
void (*(*g_held)(uint64_t))(PesState&);

// Where the running code just arrived: the block's start, and the end of the block before it.
struct Run { const Run* outer = nullptr; uint64_t entry = 0, from = 0, at = 0, left = 0; std::vector<uint64_t> calls; bool started = false; };  // calls: stack slots of calls the emulator made
Run* g_run;
uint64_t g_blocks[16];  // the last blocks that ran, a ring
unsigned g_block = 0;

bool InCode(uint64_t va) { return va >= kPesCodeLow && va < kPesCodeHigh; }
uint64_t Word(uint64_t va) { return *reinterpret_cast<const uint64_t*>(va); }
uint8_t Byte(uint64_t va) { return *reinterpret_cast<const uint8_t*>(va); }

void Check(uc_err e, const char* what) {
  if (e == UC_ERR_OK) return;
  std::fprintf(stderr, "pes_match: emulator: %s: %s\n", what, uc_strerror(e));
  std::abort();
}

uint64_t Reg(int id) {
  uint64_t v = 0;
  uc_reg_read(g_uc, id, &v);
  return v;
}

void Load(const PesState& s, uint64_t pc) {
  for (int i = 0; i < 16; ++i) uc_reg_write(g_uc, kGpr[i], &s.gpr[i]);
  for (int i = 0; i < 16; ++i) uc_reg_write(g_uc, UC_X86_REG_XMM0 + i, s.xmm[i]);
  const uint64_t flags = kAlwaysSet | kInterrupts | (s.cf ? kCarry : 0) | (s.pf ? kParity : 0) | (s.zf ? kZero : 0) | (s.sf ? kSign : 0) | (s.of ? kOverflow : 0);
  uc_reg_write(g_uc, UC_X86_REG_RFLAGS, &flags);
  uc_reg_write(g_uc, UC_X86_REG_GS_BASE, &s.gs_base);
  uc_reg_write(g_uc, UC_X86_REG_RIP, &pc);
}

void Store(PesState& s) {
  for (int i = 0; i < 16; ++i) s.gpr[i] = Reg(kGpr[i]);
  for (int i = 0; i < 16; ++i) uc_reg_read(g_uc, UC_X86_REG_XMM0 + i, s.xmm[i]);
  const uint64_t flags = Reg(UC_X86_REG_RFLAGS);
  s.cf = flags & kCarry, s.pf = flags & kParity, s.zf = flags & kZero, s.sf = flags & kSign, s.of = flags & kOverflow;
}

bool Map(uc_engine* uc, uint64_t at, uint64_t bytes) {
  static unsigned char present[kChunk / kPage];
  if (mincore(reinterpret_cast<void*>(at), bytes, present) != 0) return false;  // this process has no memory there
  const uc_err e = uc_mem_map_ptr(uc, at, bytes, UC_PROT_ALL, reinterpret_cast<void*>(at));
  return e == UC_ERR_OK || (e == UC_ERR_MAP && bytes == kPage);  // the first page of an access over two may be mapped already
}

// Memory is mapped at its own address when first touched; what this process does not have is PES's own fault.
struct Fault { uint64_t address = 0, by = 0; } g_fault;  // the last access without memory, and the instruction that made it
bool OnUnmapped(uc_engine* uc, uc_mem_type type, uint64_t address, int size, int64_t, void*) {
  if (type == UC_MEM_FETCH_UNMAPPED && !InCode(address)) return false;
  for (uint64_t page = address & ~(kPage - 1); page <= ((address + (size > 0 ? size : 1) - 1) & ~(kPage - 1)); page += kPage) {
    if (Map(uc, page & ~(kChunk - 1), kChunk) || Map(uc, page, kPage)) continue;
    g_fault = {address, Reg(UC_X86_REG_RIP)};
    return false;
  }
  return true;
}

// The layer sets this process's MXCSR where PES's code sets the processor's, the emulator only its own copy: a pair of which only the second half runs
// in the layer loads a word nobody stored. With the exceptions on, the emulator's own arithmetic would stop.
void MaskExceptions(uint64_t after) {
  const unsigned mode = _mm_getcsr();
  if ((mode & _MM_MASK_MASK) == _MM_MASK_MASK) return;
  static std::set<uint64_t> told;
  if (told.insert(after).second) std::fprintf(stderr, "pes_match: emulator: MXCSR %#x after %#llx, exceptions masked again\n", mode, static_cast<unsigned long long>(after));
  _mm_setcsr(mode | _MM_MASK_MASK);
}

void Found(uint64_t va);
// Functions of PES's own that only lie among the packer's code. PES_PLAIN: their instructions' addresses, from tools/dev/packed_places.py.
bool IsPlain(uint64_t va) {
  static const std::set<uint64_t> plain = [] {
    std::set<uint64_t> read;
    if (FILE* list = std::getenv("PES_PLAIN") ? std::fopen(std::getenv("PES_PLAIN"), "r") : nullptr) {
      for (unsigned long long at; std::fscanf(list, "%llx", &at) == 1;) read.insert(at);
      std::fclose(list);
    }
    return read;
  }();
  return plain.contains(va);
}
// Stops the emulator wherever the code goes on elsewhere than behind the last block and that place is held in C++, or the last block ended in a
// return or a call: Emulate then decides what it is.
void OnBlock(uc_engine* uc, uint64_t address, uint32_t size, void*) {
  Run& r = *g_run;
  if (r.started) {
    const uint64_t rsp = Reg(UC_X86_REG_RSP);
    const bool call = Word(rsp) == r.left, returned = Byte(r.left - 1) == 0xC3 && Word(rsp - 8) == address;
    if (call || returned || (address != r.left && g_held(address))) {
      r.at = address;
      uc_emu_stop(uc);
      return;
    }
    if (address >= kPesPackedLow && !IsPlain(address) && std::getenv("PES_BOOT")) {  // the packer's own code is never run in a start: a person decides what it is
      std::fprintf(stderr, "boot: %#llx leads into packed code at %#llx\n", static_cast<unsigned long long>(r.left), static_cast<unsigned long long>(address));
      std::fprintf(stderr, "boot:   the calls there:");
      for (uint64_t at = Reg(UC_X86_REG_RSP), shown = 0; shown < 10 && at < Reg(UC_X86_REG_RSP) + 0x1000; at += 8)
        if (const uint64_t from = Word(at); from >= kPesCodeLow && from < 0x142530000) std::fprintf(stderr, " %#llx", static_cast<unsigned long long>(from)), ++shown;
      std::fprintf(stderr, "\n");
      std::fprintf(stderr, "boot:   entered at %#llx, to return to %#llx\n", static_cast<unsigned long long>(r.entry), static_cast<unsigned long long>(r.from));
      std::_Exit(2);
    }
    if (address != r.left && address >= kPesPackedLow) Found(address);  // the packer's code goes on by branches grow_layer.py cannot tell from decoys
  }
  g_blocks[g_block++ % std::size(g_blocks)] = address;
  static const auto traced = [] {  // PES_TRACE=FROM-TO: which way the emulated code there goes
    unsigned long long from = 1, to = 0;
    if (const char* wish = std::getenv("PES_TRACE")) std::sscanf(wish, "%llx-%llx", &from, &to);
    return std::pair<uint64_t, uint64_t>(from, to);
  }();
  if (address >= traced.first && address < traced.second) std::fprintf(stderr, "trace %#llx rax %#llx\n", static_cast<unsigned long long>(address), static_cast<unsigned long long>(Reg(UC_X86_REG_RAX)));
  static const auto watched = [] {  // PES_WATCH=ADDRESS,ADDRESS...: who calls these functions, and with what
    std::set<uint64_t> all;
    if (const char* wish = std::getenv("PES_WATCH"))
      for (char* at = const_cast<char*>(wish); *at; at += *at == ',') all.insert(std::strtoull(at, &at, 16));
    return all;
  }();
  if (!watched.empty() && watched.count(address))
    std::fprintf(stderr, "watch frame %d %#llx rcx %#llx rdx %#llx r8 %#llx from %#llx\n", int(g_frame_number), static_cast<unsigned long long>(address), static_cast<unsigned long long>(Reg(UC_X86_REG_RCX)),
        static_cast<unsigned long long>(Reg(UC_X86_REG_RDX)), static_cast<unsigned long long>(Reg(UC_X86_REG_R8)), static_cast<unsigned long long>(Word(Reg(UC_X86_REG_RSP))));
  r.started = true;
  r.left = address + size;
}

void Open() {
  Check(uc_open(UC_ARCH_X86, UC_MODE_64, &g_uc), "open");
  uc_hook block, unmapped;
  Check(uc_hook_add(g_uc, &block, UC_HOOK_BLOCK, reinterpret_cast<void*>(OnBlock), nullptr, 1, 0), "block hook");
  Check(uc_hook_add(g_uc, &unmapped, UC_HOOK_MEM_UNMAPPED, reinterpret_cast<void*>(OnUnmapped), nullptr, 1, 0), "memory hook");
  const char* path = std::getenv("PES_FOUND");
  g_found = std::fopen(path ? path : "/dev/stderr", "a");
}

void Found(uint64_t va) {
  static std::set<uint64_t> seen;
  if (!seen.insert(va).second) return;
  std::fprintf(g_found, "%llX\n", static_cast<unsigned long long>(va));
  std::fflush(g_found);
}

// The code being emulated, the outermost entry last: who asked for it, and from which return address.
void PrintEntries() {
  std::vector<const Run*> runs;
  for (const Run* r = g_run; r; r = r->outer) runs.push_back(r);
  constexpr size_t kShown = 8;
  for (size_t i = runs.size() > kShown ? runs.size() - kShown : 0; i < runs.size(); ++i)
    std::fprintf(stderr, "  emulated: %#llx, to return to %#llx\n", static_cast<unsigned long long>(runs[i]->entry), static_cast<unsigned long long>(runs[i]->from));
  std::fprintf(stderr, "  last blocks:");
  for (size_t i = 0; i < std::size(g_blocks); ++i) std::fprintf(stderr, " %#llx", static_cast<unsigned long long>(g_blocks[(g_block + i) % std::size(g_blocks)]));
  std::fprintf(stderr, "\n");
}

// The compiler's check of a function's stack at its end. Translated functions carry it in themselves, so the layer's own is only a stop.
constexpr uint64_t kStackGuard = 0x14159F3E0, kStackCookie = 0x14350B340;
void CheckStackGuard(PesState& s) {
  if (s.gpr[RCX] == Word(kStackCookie)) return;
  std::fprintf(stderr, "pes_match: emulator: PES's code wrote past its stack, found at %#llx\n", static_cast<unsigned long long>(Word(s.gpr[RSP])));
  std::abort();
}

// Runs from g_entry until the code returns to C++: like a translated function it leaves the return address on top of the stack.
void Emulate(PesState& s) {
  const uint64_t entered = g_entry;
  uint64_t pc = entered;
  const uint64_t return_slot = pes_packed_enter(s);  // a return to C++ pops this one or one above it: words below are the code's own
  Found(pc);
  Run run, *const outer = g_run;
  run.outer = outer, run.entry = pc, run.from = Word(s.gpr[RSP]);
  for (;;) {
    g_run = &run;
    run.started = false, run.at = 0;
    Load(s, pc);
    MaskExceptions(run.entry);
    const uc_err e = uc_emu_start(g_uc, pc, 0, 0, 0);
    Store(s);
    uint64_t at = run.at;
    if (e == UC_ERR_FETCH_UNMAPPED) at = Reg(UC_X86_REG_RIP);
    else if (e != UC_ERR_OK) {
      std::fprintf(stderr, "pes_match: emulator: %s at %#llx, entered at %#llx\n", uc_strerror(e), static_cast<unsigned long long>(Reg(UC_X86_REG_RIP)),
                   static_cast<unsigned long long>(pc));
      std::fprintf(stderr, "  no memory at %#llx for the instruction at %#llx\n", static_cast<unsigned long long>(g_fault.address),
                   static_cast<unsigned long long>(g_fault.by));
      static const char* const kNames[16] = {"rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"};
      for (int i = 0; i < 16; ++i) std::fprintf(stderr, "  %s %llx%s", kNames[i], static_cast<unsigned long long>(s.gpr[i]), i % 8 == 7 ? "\n" : "");
      PrintEntries();
      std::abort();
    }
    // A return first: to a call of the emulator's, to C++, or no return but the packer's jump.
    const bool call = Word(s.gpr[RSP]) == run.left;
    bool returned = !call && Byte(run.left - 1) == 0xC3 && Word(s.gpr[RSP] - 8) == at;
    for (bool jump = !call && !returned;;) {
      if (returned) {
        const uint64_t slot = s.gpr[RSP] - 8;
        if (!run.calls.empty() && run.calls.back() == slot) {
          run.calls.pop_back();
          pc = at;
          break;
        }
        if (slot >= return_slot && (at == 0 || (InCode(at) && pes_behind_call(s, at)))) {
          s.gpr[RSP] = slot;
          g_run = outer;
          return;
        }
        returned = false, jump = true;
      }
      const auto held = at == kStackGuard ? CheckStackGuard : g_held(at);
      if (!held) {
        if (!InCode(at)) {
          std::fprintf(stderr, "pes_match: emulator: the code entered at %#llx leaves PES's image for %#llx\n", static_cast<unsigned long long>(entered),
                       static_cast<unsigned long long>(at));
          PrintEntries();
          std::abort();
        }
        Found(at);
        if (call && !jump) run.calls.push_back(s.gpr[RSP]);
        pc = at;
        break;
      }
      if (!call || jump) pes_packed_jump(at, return_slot);
      held(s);  // leaves the return address on top
      MaskExceptions(at);
      at = Word(s.gpr[RSP]);
      s.gpr[RSP] += 8;
      if (call && !jump) {
        pc = at;
        break;
      }
      returned = true, jump = false;
    }
  }
}

}  // namespace

bool IsPlainCode(uint64_t va) { return IsPlain(va); }

void (*PesEmulate(uint64_t va, void (*(*held)(uint64_t))(PesState&)))(PesState&) {
  if (!InCode(va)) return nullptr;
  if (!g_uc) Open();
  g_held = held;
  g_entry = va;
  return Emulate;
}
