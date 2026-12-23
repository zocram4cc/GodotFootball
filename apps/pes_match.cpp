// pes_match: PES's own match, run by the translated C++, one pes::MatchFrame per logic frame on the standard output.
//
//   pes_match STATE_DIR IMAGE [PES_ROOT]
//
// PES_ROOT: the game's directory, for the files the match reads while it plays (a goal's scenes). Without it PES waits for them and goes on.
// STATE_DIR holds the match's memory: native_maps.txt and native_ctx.bin (native_replay.py writes both), mem.bin, and start.txt, whose lines are
//   set ADDRESS VALUE   a 4-byte word the state did not hold, both hex
//   tick ADDRESS        a screen fade PES's drawing advances, hex
// IMAGE is the unpacked game image.
//
// The memory sits at the addresses it had in the game, which only a process of its own can promise. No page of it is executable: every
// instruction that runs is this program's. The pipe is the clock: a frame is computed as soon as there is room for it, so the match stays a
// few frames ahead of its reader, on a core of its own, and ends with it.
//
// ponytail: the match starts from a captured state. PES's own loading (docs/ports/pes-port-MatchLife.md 2, 3) replaces STATE_DIR.
#include <fcntl.h>
#include <signal.h>
#include <sys/mman.h>
#include <sys/personality.h>
#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes/vfs.hpp"
#include "pes_dispatch.hpp"
#include "pes_native.hpp"
#include "pes_state.hpp"

void pes_fn_14195D010(PesState& s);
void pes_fn_1414A8790(PesState& s);

namespace {

constexpr uint64_t kPage = 0x1000;
constexpr uint64_t kImageBase = 0x140000000;
constexpr uint64_t kTebStackBase = 0x08, kTebStackLimit = 0x10;          // NT_TIB: the thread's stack range
constexpr uint64_t kGraphRun = 0x141B4F730, kKernelFrame = 0x141B55FB0;  // one run of the frame's job graph; its caller, which readies it first
constexpr uint64_t kGraphWorkers = 0x78;                                 // graph: how many workers share the next run (0: the caller does it all)
constexpr uint64_t kFadeTick = 0x141F16540;                              // (fade, xmm1 = seconds)
constexpr float kFadeStep_s = 1.0f / 60.0f;                              // PES draws at 60 Hz
constexpr uint64_t kOsArena = 0x3000000000, kOsArenaBytes = 0x100000000;  // import_stubs.json os_arena: what the VirtualAlloc model hands out
constexpr unsigned kFrameLimit_s = 20;  // a frame takes milliseconds, the first one reads its pages from the disk: one that takes this long loops
// PES's file reader: 0x1414A8790 makes a handle for a path; a worker thread reads and unpacks it, which here happens between two frames.
constexpr uint64_t kReadFile = 0x1414A9280, kUnpackFile = 0x1414A8F10;  // rcx: the handle
constexpr uint64_t kFileState = 0x08;                                   // a byte: 2 to be read, 5 to be unpacked, 3 and 4 on the way
constexpr uint8_t kToRead = 2, kToUnpack = 5;
constexpr uint64_t kSceneCameraKey = 0x14213A180;  // the first function only a goal's scene reaches: a camera key between two others
constexpr char kCpkPrefix[] = "cpk_dat/";  // 0x1414A22E0 takes it off before it asks for the file
enum { RAX, RCX, RDX, RBX, RSP, RBP, RSI, RDI };

// The match in PES's memory (docs/ports/pes-port-MatchInGf.md).
constexpr uint64_t kMatchSlot = 0x1436F3F78, kMenSlots = 0x1436F3FC0;  // match::Match*; its 25 men: 22 match::Player*, then the officials
constexpr uint64_t kManId = 0x20, kManAnime = 0x7D8;                   // match::Player: PES's player number; match::AnimePlayer*
constexpr uint64_t kAnimeBody = 0xA08;                                 // AnimePlayer: And::cobra::BodyAnimControl*
constexpr uint64_t kBodyRotations = 0x20, kBodyControl = 0x88, kBodyPlacement = 0x188;
constexpr uint64_t kControlPositions = 0x50;
constexpr uint64_t kPlacementForward = 0xC0, kPlacementPosition = 0xD0;  // the world matrix: its z row (the way he faces), his place
constexpr uint64_t kJointStride = 16;
constexpr uint64_t kMatchBallNeighbour = 0x118, kBallBeforeNeighbour = 0x72A0;  // the ball lies this far before the object this field names
// The camera (docs/ports/pes-port-MatchCamera.md): a list of views, the last one is on the screen (0x141EAFDD0).
constexpr uint64_t kViews = 0x1437F4A08, kViewCount = 0x1437F4A10;            // the list's end node (its +8: the last node), and its length
constexpr uint64_t kNodeBefore = 0x08, kNodeView = 0x10, kViewCamera = 0x10;  // view: its cobra::rc::camera::CameraImpl
constexpr uint64_t kCameraEye = 0x10, kCameraTarget = 0x1C, kCameraUp = 0x28, kCameraNear = 0x34, kCameraFar = 0x38, kCameraFov = 0x40;
constexpr uint64_t kCameraMoved = 0x58;  // a byte, by 0x141EAF630: 0 when the eye went 4 m or more in this frame, or its owner says it cut
// The screen fades that keep a picture (their drawing: 0x141F17B70, 0x141F17110). state 2: the kept picture alone; 3: it goes (0x141F162D0).
constexpr uint64_t kCrossFadeVtable = 0x142B9EB50, kWipeVtable = 0x142B9E938;
constexpr uint64_t kFadeState = 0x08, kFadeLasts_s = 0x0C, kFadeElapsed_s = 0x10, kFadeAhead_s = 0x14;
constexpr int32_t kFadeKeeps = 2, kFadeGoes = 3;
// The replay (docs/ports/pes-port-MatchCamera.md): its people and ball are objects of its own, played from the recorder's buffer.
constexpr uint64_t kMatchOwner = 0x1437F89E0, kOwnerReplay = 0x138;                    // game_mode::MatchListener; its match::Replay while there is one
constexpr uint64_t kReplayView = 0x20, kReplayBall = 0x170, kReplayMen = 0x178;        // match::ReplayBall, 25 match::ReplayHuman in the men's order
constexpr uint64_t kReplayBallPosition = 0x20;
constexpr uint64_t kReplayManPosition = 0x2C, kReplayManHeading = 0x44, kReplayManId = 0x54, kReplayManBones = 0x1D0;
constexpr uint64_t kBonesJoints = 0x10;                  // CharacterBonesRotTrans: a rotation and a position, 16 bytes each, for every joint but the body
constexpr int kBodyJoint = 0, kMiddleJoint = 8;          // the body has no bone; it is where the middle joint is
constexpr uint64_t kBallVtable = 0x14259AF10, kBallPosition = 0xBC;             // sample 0 of the ball's predicted path: where it is now

[[noreturn]] void Die(const char* what, unsigned long long at = 0) {
  std::fprintf(stderr, "pes_match: %s (%#llx)\n", what, at);
  std::_Exit(1);
}

struct Context {  // native_ctx.bin
  uint64_t entry, ret, teb, flags, mxcsr;
  uint64_t gpr[16];
  uint64_t xmm[16][2];
};

Context g_start;
PesState g_state;
std::vector<uint64_t> g_fades;
int g_frame = 0;

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

// ---- memory ----

void Map(const std::string& dir, const char* image) {
  const int ctx = open((dir + "/native_ctx.bin").c_str(), O_RDONLY), mem = open((dir + "/mem.bin").c_str(), O_RDONLY),
            exe = open(image, O_RDONLY);
  if (ctx < 0 || read(ctx, &g_start, sizeof g_start) != ssize_t(sizeof g_start)) Die("the state has no native_ctx.bin");
  if (mem < 0 || exe < 0) Die("the state's mem.bin or the image cannot be opened");
  FILE* maps = std::fopen((dir + "/native_maps.txt").c_str(), "r");
  if (!maps) Die("the state has no native_maps.txt");
  unsigned long long va, size, offset;
  int source;  // 0: mem.bin, 1: the image
  while (std::fscanf(maps, "%llx %llx %llx %d", &va, &size, &offset, &source) == 4)
    if (mmap(reinterpret_cast<void*>(va), size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED_NOREPLACE | MAP_NORESERVE, source ? exe : mem,
             off_t(offset)) != reinterpret_cast<void*>(va))
      Die("a range of the state is taken in this process", va);
  std::fclose(maps);
  // Windows commits a stack on demand: back the reserve the game's thread has not touched yet.
  const uint64_t top = At<uint64_t>(g_start.teb + kTebStackBase);
  for (uint64_t p = At<uint64_t>(g_start.teb + kTebStackLimit) & ~(kPage - 1); p < top; p += kPage)
    mmap(reinterpret_cast<void*>(p), kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
  if (mmap(reinterpret_cast<void*>(kOsArena), kOsArenaBytes, PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != reinterpret_cast<void*>(kOsArena))
    Die("the system memory's range is taken in this process", kOsArena);
}

// PES's heap methods, on memory of our own beside the state's blocks. A block's size is kept in the 16 bytes before it.
// ponytail: freed blocks are reused for the same size only, and a block the state brought along is never reused: a state that runs for
// hours would need PES's own coalescing.
class Heap {
 public:
  void Reserve() {
    if (mmap(reinterpret_cast<void*>(PesHeap::kArenaVa), kBytes, PROT_READ | PROT_WRITE,
             MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != reinterpret_cast<void*>(PesHeap::kArenaVa))
      Die("the heap's range is taken in this process", PesHeap::kArenaVa);
  }
  uint64_t Alloc(uint64_t size, uint64_t align) {
    size = (std::max<uint64_t>(size, 1) + kUnit - 1) & ~(kUnit - 1);
    uint64_t to = kUnit;
    while (to < align) to *= 2;
    std::vector<uint64_t>& free = free_[size];
    for (size_t i = free.size(); i-- > 0;)
      if (free[i] % to == 0) {
        const uint64_t va = free[i];
        free[i] = free.back();
        free.pop_back();
        std::memset(reinterpret_cast<void*>(va), 0, size);  // PesHeap::Alloc's contract: a block is zero
        return va;
      }
    const uint64_t va = (next_ + kUnit + to - 1) & ~(to - 1);
    if (va + size > PesHeap::kArenaVa + kBytes) Die("the heap is full; bytes asked", size);
    next_ = va + size;
    std::memcpy(reinterpret_cast<void*>(va - kUnit), &size, sizeof size);
    return va;
  }
  void Free(uint64_t va) {
    if (va >= PesHeap::kArenaVa && va < PesHeap::kArenaVa + kBytes) free_[At<uint64_t>(va - kUnit)].push_back(va);
  }

 private:
  static constexpr uint64_t kBytes = 4ULL << 30;
  static constexpr uint64_t kUnit = PesHeap::kMinAlign;
  uint64_t next_ = PesHeap::kArenaVa;
  std::map<uint64_t, std::vector<uint64_t>> free_;
} g_heap;

// ---- the game's files ----

class GameFiles : public PesFileSource {
 public:
  void Mount(const char* root) {
    std::string error;
    if (!vfs_.Mount(root, &error)) Die(("the game's files: " + error).c_str());
    pes_service_set_file_source(this);
    mounted_ = true;
  }
  // A file the install lacks is never read: PES waits for it as long as it would for a slow disk, and goes on without it.
  void Queue(uint64_t handle, const char* path) {
    if (!std::strncmp(path, kCpkPrefix, sizeof kCpkPrefix - 1)) path += sizeof kCpkPrefix - 1;
    if (mounted_ && vfs_.Exists(path)) waiting_.push_back(handle);
  }
  std::vector<uint64_t> Take() { return std::exchange(waiting_, {}); }
  void Wait(uint64_t handle) { waiting_.push_back(handle); }

  int64_t Size(const char* path) override { return Load(path) ? int64_t(bytes_.size()) : -1; }
  int64_t Read(const char* path, uint64_t offset, uint8_t* dst, uint64_t n) override {
    if (!Load(path) || offset > bytes_.size()) return -1;
    n = std::min<uint64_t>(n, bytes_.size() - offset);
    std::memcpy(dst, bytes_.data() + offset, n);
    return int64_t(n);
  }

 private:
  bool Load(const char* path) {
    if (path == loaded_) return true;
    std::string error;
    auto bytes = vfs_.Read(path, &error);
    if (!bytes) return false;
    bytes_ = std::move(*bytes);
    loaded_ = path;
    return true;
  }
  pes::PesVfs vfs_;
  bool mounted_ = false;
  std::vector<uint64_t> waiting_;
  std::string loaded_;
  std::vector<uint8_t> bytes_;
} g_files;

// ---- the C runtime calls the layer has no model for: rcx, rdx or xmm0, xmm1 in, rax or xmm0 out ----

const char* Text(uint64_t va) { return reinterpret_cast<const char*>(va); }
int Char(const PesState& s) { return int(uint32_t(s.gpr[RCX])); }
bool Ascii(int c) { return c >= 0 && c < 0x80; }
void Atol(PesState& s) { s.gpr[RAX] = uint32_t(std::clamp<long long>(std::strtoll(Text(s.gpr[RCX]), nullptr, 10), INT32_MIN, INT32_MAX)); }
void Atof(PesState& s) { s.set_x_f64(0, std::strtod(Text(s.gpr[RCX]), nullptr)); }
void Fmodf(PesState& s) { s.set_x_f32(0, std::fmod(s.x_f32(0), s.x_f32(1))); }
void Ceil(PesState& s) { s.set_x_f64(0, std::ceil(s.x_f64(0))); }
void Floor(PesState& s) { s.set_x_f64(0, std::floor(s.x_f64(0))); }
void Strcmp(PesState& s) {
  const int d = std::strcmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]));
  s.gpr[RAX] = uint32_t((d > 0) - (d < 0));
}
// The answers are ucrtbase's class bits (_DIGIT; _UPPER, _LOWER; _CONTROL) in the C locale.
void Isdigit(PesState& s) { s.gpr[RAX] = Char(s) >= '0' && Char(s) <= '9' ? 0x4 : 0; }
void Isalpha(PesState& s) { s.gpr[RAX] = Char(s) >= 'A' && Char(s) <= 'Z' ? 0x1 : Char(s) >= 'a' && Char(s) <= 'z' ? 0x2 : 0; }
void Iscntrl(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && (Char(s) < 0x20 || Char(s) == 0x7F) ? 0x20 : 0; }
void CreateLocale(PesState& s) {
  static uint64_t c_locale[2];  // a handle only: every call that would read it is modelled in the C locale
  s.gpr[RAX] = reinterpret_cast<uint64_t>(c_locale);
}
void FreeLocale(PesState&) {}
constexpr struct { uint64_t slot; void (*model)(PesState&); } kRuntime[] = {
    {0x142530070, Atol},   {0x1425300B0, Atof},     {0x142530158, FreeLocale}, {0x142530160, CreateLocale},
    {0x142530198, Fmodf},  {0x142530248, Ceil},     {0x142530260, Floor},      {0x1425305A0, Strcmp},
    {0x1425305B0, Isdigit}, {0x1425305B8, Isalpha}, {0x142530608, Iscntrl}};
std::map<uint64_t, void (*)(PesState&)> g_runtime;  // by the address a call reaches: the state's import, or the one the layer was built from

void ReadRuntimeSlots(const char* image) {
  const int exe = open(image, O_RDONLY);
  for (const auto& r : kRuntime) {
    uint64_t built = 0;
    if (pread(exe, &built, sizeof built, off_t(r.slot - kImageBase)) != ssize_t(sizeof built)) Die("the image lacks an import slot", r.slot);
    g_runtime[built] = g_runtime[At<uint64_t>(r.slot)] = r.model;
  }
  close(exe);
}

// Listeners of the frame that talk to the system and hold no part of the match: online client, sound, task manager.
constexpr uint64_t kSkippedListeners[] = {0x141217400, 0x14147F6D0, 0x14149B870};
void ReturnZero(PesState& s) { s.gpr[RAX] = 0; }

}  // namespace

// The linker sends the layer's calls of these here (CMakeLists.txt: --wrap).
extern "C++" {
PesDispatch __real_lookup(uint64_t va) __asm__("__real__Z19pes_dispatch_lookupm");
PesDispatch __wrap_lookup(uint64_t va) __asm__("__wrap__Z19pes_dispatch_lookupm");
void __wrap_alloc(PesState& s) __asm__("__wrap__Z21pes_native_heap_allocR8PesState");
void __wrap_free(PesState& s) __asm__("__wrap__Z20pes_native_heap_freeR8PesState");
void __real_pose(PesState& s) __asm__("__real__Z16pes_fn_14195D010R8PesState");
void __wrap_pose(PesState& s) __asm__("__wrap__Z16pes_fn_14195D010R8PesState");
void __real_file(PesState& s) __asm__("__real__Z16pes_fn_1414A8790R8PesState");
void __wrap_file(PesState& s) __asm__("__wrap__Z16pes_fn_1414A8790R8PesState");
void __wrap_op_create(PesState& s) __asm__("__wrap__Z24pes_service_fs_op_createR8PesState");
void __wrap_op_destroy(PesState& s) __asm__("__wrap__Z25pes_service_fs_op_destroyR8PesState");
}

PesDispatch __wrap_lookup(uint64_t va) {
  for (uint64_t skipped : kSkippedListeners)
    if (va == skipped) return {ReturnZero};
  const PesDispatch d = __real_lookup(va);
  if (d.fn) return d;
  const auto runtime = g_runtime.find(va);
  if (runtime != g_runtime.end()) return {runtime->second};
  std::fprintf(stderr, "pes_match: frame %d reaches a function the layer does not hold\n", g_frame);
  Die("untranslated", va);
}
void __wrap_alloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RDX], s.gpr[8]); }
void __wrap_free(PesState& s) {
  g_heap.Free(s.gpr[RDX]);
  s.gpr[RAX] = 1;
}
// 0x14195D010 waits until the renderer has read a pose buffer (its reader count at +0x2C). Godot reads a copy, so the count is taken to 0 first.
void __wrap_pose(PesState& s) {
  const uint64_t ring = s.rd(s.gpr[RCX] + 8, 8), first = s.rd(ring + 8, 8);
  if (first != s.rd(ring + 0x10, 8)) s.wr(s.rd(first + 8 * s.rd(ring + 0x20, 4), 8) + 0x2C, 0, 4);
  __real_pose(s);
}
void __wrap_file(PesState& s) {
  g_files.Queue(s.gpr[RCX], Text(s.gpr[RDX]));
  __real_file(s);
}
// The reader's operation object: the layer's own service takes it from a heap this program does not attach.
void __wrap_op_create(PesState& s) {
  constexpr uint64_t kOperationBytes = 0x160;
  s.wr(s.gpr[RCX], g_heap.Alloc(kOperationBytes, PesHeap::kMinAlign), 8);
  s.gpr[RAX] = 0;
}
void __wrap_op_destroy(PesState& s) { g_heap.Free(s.gpr[RCX]); }

namespace {

// ---- the match ----

struct Call { uint64_t va, rcx, rdx; float seconds = 0; };
void Run(const Call& call) {
  std::memcpy(g_state.gpr, g_start.gpr, sizeof g_start.gpr);
  std::memcpy(g_state.xmm, g_start.xmm, sizeof g_start.xmm);
  g_state.gpr[RCX] = call.rcx;
  g_state.gpr[RDX] = call.rdx;
  if (call.seconds != 0) std::memcpy(g_state.xmm[1], &call.seconds, sizeof call.seconds);
  const uint64_t rsp = g_state.gpr[RSP], no_return = 0;
  std::memcpy(reinterpret_cast<void*>(rsp), &no_return, sizeof no_return);  // where the CPU would push the return address
  pes_dispatch_lookup(call.va).fn(g_state);
  if (g_state.gpr[RSP] != rsp) Die("a call returned with another stack pointer", call.va);
}

void ReadFiles() {
  for (uint64_t handle : g_files.Take()) {
    const uint8_t state = At<uint8_t>(handle + kFileState);
    if (state == kToRead) Run({kReadFile, handle, 0});
    if (state == kToUnpack) Run({kUnpackFile, handle, 0});
    if (state >= kToRead && state <= kToUnpack) g_files.Wait(handle);
  }
}

void ReadMan(int index, pes::MatchMan& out) {
  out = {};
  const uint64_t man = At<uint64_t>(kMenSlots + 8 * uint64_t(index));
  const uint64_t anime = man ? At<uint64_t>(man + kManAnime) : 0, body = anime ? At<uint64_t>(anime + kAnimeBody) : 0;
  if (!body) return;
  const uint64_t control = At<uint64_t>(body + kBodyControl), placement = At<uint64_t>(body + kBodyPlacement);
  const uint64_t rotations = At<uint64_t>(body + kBodyRotations), positions = control ? At<uint64_t>(control + kControlPositions) : 0;
  if (!placement || !rotations || !positions) return;
  out.present = 1;
  out.id = At<uint32_t>(man + kManId);
  std::memcpy(out.position, reinterpret_cast<const void*>(placement + kPlacementPosition), sizeof out.position);
  out.heading_rad = std::atan2(At<float>(placement + kPlacementForward), At<float>(placement + kPlacementForward + 8));
  for (uint64_t j = 0; j < uint64_t(pes::kMatchJoints); ++j) {
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(positions + j * kJointStride), sizeof out.joint[j]);
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(rotations + j * kJointStride), sizeof out.rotation[j]);
  }
}

void ReadReplayMan(uint64_t man, pes::MatchMan& out) {
  out = {};
  const uint64_t bones = At<uint64_t>(man + kReplayManBones);
  if (!bones) return;
  out.present = 1;
  out.id = At<uint32_t>(man + kReplayManId);
  std::memcpy(out.position, reinterpret_cast<const void*>(man + kReplayManPosition), sizeof out.position);
  out.heading_rad = At<float>(man + kReplayManHeading);
  uint64_t at = At<uint64_t>(bones + kBonesJoints);
  for (int j = kBodyJoint + 1; j < pes::kMatchJoints; ++j, at += 2 * kJointStride) {
    std::memcpy(out.rotation[j], reinterpret_cast<const void*>(at), sizeof out.rotation[j]);
    std::memcpy(out.joint[j], reinterpret_cast<const void*>(at + kJointStride), sizeof out.joint[j]);
  }
  std::memcpy(out.joint[kBodyJoint], out.joint[kMiddleJoint], sizeof out.joint[kBodyJoint]);
  out.rotation[kBodyJoint][3] = 1;
}

uint64_t ViewOnScreen() {
  return At<uint64_t>(kViewCount) ? At<uint64_t>(At<uint64_t>(At<uint64_t>(kViews) + kNodeBefore) + kNodeView) : 0;
}

// The replay whose picture is on the screen, or 0.
uint64_t ReplayOnScreen() {
  const uint64_t owner = At<uint64_t>(kMatchOwner), replay = owner ? At<uint64_t>(owner + kOwnerReplay) : 0;
  return replay && At<uint64_t>(replay + kReplayView) == ViewOnScreen() ? replay : 0;
}

// ponytail: a wipe uncovers with a movie of PES's, which nothing here plays: its picture goes at once.
float KeptPicture() {
  float kept = 0;
  for (uint64_t fade : g_fades) {
    const uint64_t kind = At<uint64_t>(fade);
    if (kind != kCrossFadeVtable && kind != kWipeVtable) continue;
    const int32_t state = At<int32_t>(fade + kFadeState);
    if (state == kFadeKeeps) return 1;
    if (state == kFadeGoes && kind == kCrossFadeVtable)
      kept = std::max(kept, 1 - (At<float>(fade + kFadeElapsed_s) + At<float>(fade + kFadeAhead_s)) / At<float>(fade + kFadeLasts_s));
  }
  return kept;
}

void ReadCamera(pes::MatchCamera& out) {
  static uint64_t last = 0;
  out = {};
  const uint64_t view = ViewOnScreen();
  if (!view) return;
  const uint64_t camera = At<uint64_t>(view + kViewCamera);
  std::memcpy(out.eye, reinterpret_cast<const void*>(camera + kCameraEye), sizeof out.eye);
  std::memcpy(out.target, reinterpret_cast<const void*>(camera + kCameraTarget), sizeof out.target);
  std::memcpy(out.up, reinterpret_cast<const void*>(camera + kCameraUp), sizeof out.up);
  out.fov_rad = At<float>(camera + kCameraFov);
  out.near_m = At<float>(camera + kCameraNear);
  out.far_m = At<float>(camera + kCameraFar);
  out.moved = camera == last && At<uint8_t>(camera + kCameraMoved);
  out.kept = KeptPicture();
  last = camera;
}

void Write(const pes::MatchFrame& frame) {
  const char* p = reinterpret_cast<const char*>(&frame);
  for (size_t left = sizeof frame; left > 0;) {
    const ssize_t n = write(STDOUT_FILENO, p, left);
    if (n <= 0) std::_Exit(0);  // the reader is gone
    p += n;
    left -= size_t(n);
  }
}

void Send(int number) {
  static pes::MatchFrame frame;
  frame.number = uint32_t(number);
  const uint64_t replay = ReplayOnScreen();
  // The replay's view is up one frame before its camera and people hold a picture; PES's wipe covers that frame. The last one stays.
  if (replay && !At<uint64_t>(At<uint64_t>(replay + kReplayMen) + kReplayManBones)) {
    frame.camera.moved = 1;
    frame.camera.kept = KeptPicture();
    return Write(frame);
  }
  if (replay) {
    std::memcpy(frame.ball, reinterpret_cast<const void*>(At<uint64_t>(replay + kReplayBall) + kReplayBallPosition), sizeof frame.ball);
    for (int i = 0; i < pes::kMatchMen; ++i) ReadReplayMan(At<uint64_t>(replay + kReplayMen + 8 * uint64_t(i)), frame.men[i]);
  } else {
    const uint64_t ball = At<uint64_t>(At<uint64_t>(kMatchSlot) + kMatchBallNeighbour) - kBallBeforeNeighbour;
    if (At<uint64_t>(ball) != kBallVtable) Die("the ball is not where it was", ball);
    std::memcpy(frame.ball, reinterpret_cast<const void*>(ball + kBallPosition), sizeof frame.ball);
    for (int i = 0; i < pes::kMatchMen; ++i) ReadMan(i, frame.men[i]);
  }
  ReadCamera(frame.camera);
  Write(frame);
}

void OnFault(int sig, siginfo_t* info, void*) {
  char line[128];
  const int n = std::snprintf(line, sizeof line, "pes_match: frame %d: %s at %p\n", g_frame, sig == SIGALRM ? "loops" : strsignal(sig), info->si_addr);
  (void)!write(STDERR_FILENO, line, size_t(n));
  _exit(1);
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3 && argc != 4) Die("usage: pes_match STATE_DIR IMAGE [PES_ROOT]");
  if (const int now = personality(0xFFFFFFFF); !(now & ADDR_NO_RANDOMIZE)) {  // a fixed layout: this program never lands on the state's ranges
    if (personality((unsigned long)(now) | ADDR_NO_RANDOMIZE) == -1) Die("cannot fix the address layout");
    execv("/proc/self/exe", argv);
    Die("cannot restart with a fixed address layout");
  }
  struct sigaction on_fault{};
  on_fault.sa_sigaction = OnFault;
  on_fault.sa_flags = SA_SIGINFO;
  for (int sig : {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGALRM}) sigaction(sig, &on_fault, nullptr);

  const std::string dir = argv[1];
  Map(dir, argv[2]);
  g_heap.Reserve();
  ReadRuntimeSlots(argv[2]);
  if (argc == 4) {  // a layer without the scenes' functions plays on without their files
    if (__real_lookup(kSceneCameraKey).fn) g_files.Mount(argv[3]);
    else std::fprintf(stderr, "pes_match: the layer holds no goal scenes; they are not played\n");
  }
  FILE* start = std::fopen((dir + "/start.txt").c_str(), "r");
  if (!start) Die("the state has no start.txt");
  char what[8];
  unsigned long long at, value;
  while (std::fscanf(start, "%7s %llx", what, &at) == 2) {
    if (!std::strcmp(what, "tick")) g_fades.push_back(at);
    else if (!std::strcmp(what, "set") && std::fscanf(start, "%llx", &value) == 1) {
      const uint32_t word = uint32_t(value);
      std::memcpy(reinterpret_cast<void*>(at), &word, sizeof word);
    } else Die("start.txt: a line is neither `set ADDRESS VALUE` nor `tick ADDRESS`", at);
  }
  std::fclose(start);

  g_state.gs_base = g_start.teb;
  g_state.mem.flat = reinterpret_cast<uint8_t*>(1);  // every address is itself
  g_state.mem.flat_base = 1;
  g_state.mem.flat_size = ~0ULL >> 1;
  if (g_start.entry != kGraphRun) Die("the state is not one of a frame about to run its graph", g_start.entry);
  const uint64_t graph = g_start.gpr[RCX];
  Call frame = {kGraphRun, graph, g_start.gpr[RDX]};
  for (g_frame = 1;; ++g_frame) {
    alarm(kFrameLimit_s);
    for (uint64_t fade : g_fades) Run({kFadeTick, fade, g_start.gpr[RDX], kFadeStep_s});
    ReadFiles();
    const uint32_t alone = 0;
    std::memcpy(reinterpret_cast<void*>(graph + kGraphWorkers), &alone, sizeof alone);  // one frame's setting: the graph takes it and leaves "all"
    Run(frame);
    frame = {kKernelFrame, g_start.gpr[RBX], g_start.gpr[RDI]};  // its two arguments, which it held there when it called the graph
    alarm(0);  // waiting for the reader is not looping
    Send(g_frame);
  }
}
