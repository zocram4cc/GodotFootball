// The game's files and PES's ways to them: the file threads, the loaders' queues, the objects that read a file themselves.
#include "pes_match_files.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <utility>

#include "pes_match_addresses.hpp"
#include "pes_match_heap.hpp"
#include "pes_match_process.hpp"
#include "pes_match_real.hpp"

void pes_fn_1415A756C(PesState& s);

namespace {

// PES's file reader: 0x1414A8790 makes a handle for a path; a worker thread reads and unpacks it, which here happens between two frames.
constexpr uint64_t kReadFile = 0x1414A9280, kUnpackFile = 0x1414A8F10;  // rcx: the handle
constexpr uint64_t kFileState = 0x08;                                   // a byte: 2 to be read, 5 to be unpacked, 3 and 4 on the way
constexpr uint8_t kToRead = 2, kToUnpack = 5;                          // 0: made, not submitted yet, which may take some frames
// PES's two file threads (sys::FileReadProcessThread, sys::FilePostProcessThread) take a file from their list and read or unpack it. Loading a match waits
// until both lists are empty (0x14149ACB0). 0x1414B0DE0(thread, file) takes one out and says whether it was there.
constexpr uint64_t kReadThread = 0x143705DC8, kUnpackThread = 0x143705DD0, kTakeFromList = 0x1414B0DE0;
constexpr char kCpkPrefixes[][9] = {"cpk_dat/", "cpk_snd/"};  // 0x1414A22E0 takes the first off before it asks for the file; the sound asks with its own
// PES's ProcessManager (0x140E98B10), outside the match's frame, does two things at every tick unless a switch holds them: it destroys the files that were
// given back, then works off the engine's load queue (0x1437F48A8). The match's physics listener does both too, but not while its switch 0x1436F09C2 is off,
// in a replay or an entrance: there scenes waited for their clips for ever, and thousands of frames of files given back were destroyed at the kick-off
// only, when their animations' shared entries belonged to others.
constexpr uint64_t kQueuesHeld = 0x1437F4898, kDestroyQueue = 0x141EA8880, kLoadQueue = 0x141EA8430;
// PES's main loop ends every tick (0x1404019B0) with the step of fixdemo::DataManager: it takes the cutscenes' tables and clips from "read" to "in use".
constexpr uint64_t kCutsceneData = 0x141F42060;
// The teams' crests (menusystem::utility::Symbol) load in steps of their own (0x140E5E570) that the menus' tick calls; a match with other teams waits for them.
// The first step reads the match's settings, which the owner makes in its state 8.
constexpr uint64_t kCrests = 0x1436F9B38, kCrestsStep = 0x2B4, kStepCrests = 0x140E5E570;
constexpr uint32_t kCrestsThere = 5;
constexpr uint64_t kSettings = 0x58;  // of the data slot

// fox::RawFile: the functions of PES's it is read with, its fields, and the text of its path.
constexpr uint64_t kPathGood = 0x140288160, kPathText = 0x14022DFC0, kFreeText = 0x14038E6F0, kLoading = 0x14028ABA0, kBuffer = 0x1402AFDB0;
constexpr uint64_t kPath = 0x28, kFile = 0x40, kError = 0x44, kText = 0x08, kRoom_bytes = 0x80, kTextInPlace = 0x10;
constexpr uint64_t kShadow_bytes = 0x20, kTextCapacity = 0x18;
constexpr uint32_t kFailed = 4, kNoPath = 0x84E8905D, kNotOpened = 0x84E8905C;

bool TakeFromList(uint64_t thread, uint64_t file) {
  Run({kTakeFromList, At<uint64_t>(thread), file});
  return uint8_t(g_cpu.gpr[RAX]) != 0;
}

void RunLoadQueues() {
  if (!At<uint8_t>(kQueuesHeld)) Run({kDestroyQueue, 0, 0}), Run({kLoadQueue, 0, 0});
  Run({kCutsceneData, 0, 0});
  if (const uint64_t crests = At<uint64_t>(kCrests); crests && At<uint32_t>(crests + kCrestsStep) != kCrestsThere && At<uint64_t>(At<uint64_t>(kDataSlot) + kSettings)) Run({kStepCrests, crests, 0});
}

// The two file threads' work on everything PES has asked for: as in PES on a PC that reads faster than it plays, a file is read and unpacked by the next frame.
// It says whether there was any.
bool ReadAskedFiles() {
  bool read = false;
  for (GameFiles::Asked& file : g_files.Take()) {
    const uint64_t handle = file.handle, vtable = At<uint64_t>(handle);
    if (file.vtable && file.vtable != vtable) continue;  // given back before it was submitted
    file.vtable = vtable;
    const auto state = [handle] { return At<uint8_t>(handle + kFileState); };
    read |= state() == kToRead;
    if (state() == kToRead) TakeFromList(kReadThread, handle), Run({kReadFile, handle, 0});
    if (state() == kToUnpack) TakeFromList(kUnpackThread, handle), Run({kUnpackFile, handle, 0});
    if (state() <= kToUnpack) g_files.Wait(std::move(file));
  }
  return read;
}

// fox::RawFile's file into the buffer it makes for it; marks the object as failed when there is none.
void FillRawFile(PesState& s, uint64_t file, const char* path) {
  const char* const name = GameFiles::InPacks(path);
  const int64_t size = g_files.Size(name);
  const uint64_t buffer = size < 0 ? 0 : CallBack(s, kBuffer, file, uint64_t(size));
  if (!buffer) {
    std::fprintf(stderr, "pes_match: frame %d: fox::RawFile gets no file: %s\n", g_frame_number, path);
    s.wr(file + kFile, kFailed, 4), s.wr(file + kError, kNotOpened, 4);
  } else {
    g_files.Read(name, 0, reinterpret_cast<uint8_t*>(buffer), uint64_t(size));
  }
}

// The object's path as text, made by PES on its own stack and given back to PES.
void ReadRawFilePath(PesState& s, uint64_t file, char (&path)[512]) {
  s.gpr[RSP] -= kRoom_bytes;
  const uint64_t room = s.gpr[RSP] + kShadow_bytes;  // the callee's own room for its arguments lies below
  const uint64_t text = CallBack(s, kPathText, file + kPath, room) + kText;
  CopyText(text, path, sizeof path);
  if (At<uint64_t>(text + kTextCapacity) >= kTextInPlace) CallBack(s, kFreeText, At<uint64_t>(text), 0);
  s.gpr[RSP] += kRoom_bytes;
}

}  // namespace

GameFiles g_files;

void GameFiles::Mount(const char* root) {
  std::string error;
  if (!vfs_.Mount(root, &error)) Die(("the game's files: " + error).c_str());
  pes_service_set_file_source(this);
  mounted_ = true;
  constexpr std::string_view kCommentary = "/sound/config/Rc/rc_config.bin";
  for (const std::string& path : vfs_.List(""))
    if (path.ends_with(kCommentary)) language_ = path.substr(0, path.size() - kCommentary.size());
}

void GameFiles::Queue(uint64_t handle, const char* path) {
  path = InPacks(path);
  if (!mounted_) return;
  std::erase_if(waiting_, [&](const Asked& w) { return w.handle == handle; });  // the address may have been another file's
  std::erase(absent_, handle);
  if (std::string_view(path).ends_with(".fdc")) opened_.push_back(scene_file_ = path);
  if (vfs_.Exists(Installed(path))) waiting_.push_back({handle, 0, path});
  else lacking_ = path, absent_.push_back(handle), std::fprintf(stderr, "pes_match: frame %d: PES asks for a file the install lacks: %s\n", g_frame_number, path);
}

const char* GameFiles::InPacks(const char* path) {
  for (const char* prefix : kCpkPrefixes)
    if (const size_t size = std::strlen(prefix); !std::strncmp(path, prefix, size)) return path + size;
  return path;
}

bool GameFiles::Drop(uint64_t handle) {
  return std::erase_if(waiting_, [&](const Asked& w) { return w.handle == handle; }) != 0;
}

void GameFiles::TellCuts(pes::MatchCuts& cuts) {
  cuts.count = 0;
  for (; cuts.count < pes::MatchCuts::kMost && !opened_.empty(); opened_.pop_front())
    if (opened_.front().size() < pes::MatchCuts::kLength) std::strcpy(cuts.file[cuts.count++], opened_.front().c_str());
}

MatchRun GameFiles::Report(float frame_ms) const {
  MatchRun run{frame_ms, {}, lacking_, scene_file_};
  for (const Asked& file : waiting_) run.waiting.push_back(file.path);
  return run;
}

int64_t GameFiles::Size(const char* path) { return Load(path) ? int64_t(bytes_.size()) : -1; }

int64_t GameFiles::Read(const char* path, uint64_t offset, uint8_t* dst, uint64_t n) {
  if (!Load(path) || offset > bytes_.size()) return -1;
  n = std::min<uint64_t>(n, bytes_.size() - offset);
  std::memcpy(dst, bytes_.data() + offset, n);
  return int64_t(n);
}

bool GameFiles::Load(const char* path) {
  if (path == loaded_) return true;
  std::string error;
  auto bytes = vfs_.Read(Installed(path), &error);
  if (!bytes) return false;
  bytes_ = std::move(*bytes);
  for (const auto& change : changes_)
    if (change.path == path)
      if (const auto at = std::search(bytes_.begin(), bytes_.end(), change.was.begin(), change.was.end()); at != bytes_.end())
        bytes_.insert(bytes_.erase(at, at + ptrdiff_t(change.was.size())), change.now.begin(), change.now.end());
  loaded_ = path;
  return true;
}

void ReadFiles() {
  // The original's main loop goes on while the recorder holds its match, and hands out three files more now and then until it has none.
  constexpr int kQuietRounds = 8;
  int quiet = 0;
  do RunLoadQueues(), quiet = ReadAskedFiles() ? 0 : quiet + 1;
  while (BesideReal() && quiet < kQuietRounds);
  std::erase_if(g_files.Absent(), [](uint64_t file) { return TakeFromList(kReadThread, file); });
}

// The linker sends the layer's calls of these here (CMakeLists.txt: --wrap).
extern "C++" {
void __real_file(PesState& s) __asm__("__real__Z16pes_fn_1414A8790R8PesState");
void __wrap_file(PesState& s) __asm__("__wrap__Z16pes_fn_1414A8790R8PesState");
void __wrap_op_create(PesState& s) __asm__("__wrap__Z24pes_service_fs_op_createR8PesState");
void __wrap_op_destroy(PesState& s) __asm__("__wrap__Z25pes_service_fs_op_destroyR8PesState");
}

// fox::RawFile is to read its file (this, result*): PES hands a command to the thread of fox::fs (0x1403C9890), which makes the file's buffer and fills it
// (0x1402B00A0, 0x1402B0190); this+0x78 holds the request until then. A stadium whose collision shape the install lacks is asked for this way
// (fox::geo::GeomFile). There is no such thread here, so the file is read at once and no request is ever made.
void pes_fn_1402B0360(PesState& s) {
  const uint64_t file = s.gpr[RCX], result = s.gpr[RDX];
  uint32_t wrong = 0;
  if (!uint8_t(CallBack(s, kPathGood, file + kPath, 0))) {
    wrong = kNoPath;
  } else {
    char path[512];
    ReadRawFilePath(s, file, path);
    CallBack(s, kLoading, file, 1);
    FillRawFile(s, file, path);
  }
  if (wrong) s.wr(file + kFile, kFailed, 4), s.wr(file + kError, wrong, 4);
  s.wr(result, wrong, 4);
  s.gpr[RAX] = result;
}

void __wrap_file(PesState& s) {
  g_files.Queue(s.gpr[RCX], Text(s.gpr[RDX]));
  __real_file(s);
}

// 0x1414A9730 waits until the file threads have read a file; the stadium's settings (*.xml) are read this way, in the middle of a frame. No thread will: it
// is read here and now.
void pes_fn_1414A9730(PesState& s) {
  const uint64_t file = s.gpr[RCX];
  if (!g_files.Drop(file)) return;
  if (At<uint8_t>(file + kFileState) == kToRead) CallBack(s, kTakeFromList, At<uint64_t>(kReadThread), file), CallBack(s, kReadFile, file, 0);
  if (At<uint8_t>(file + kFileState) == kToUnpack) CallBack(s, kTakeFromList, At<uint64_t>(kUnpackThread), file), CallBack(s, kUnpackFile, file, 0);
}
// The reader's operation object: the layer's own service takes it from a heap this program does not attach.
// The sound's stream reader (0x1422A7840, made when a match loads) writes into the loader it gets, so it gets PES's own: 0x1415A6CA8 is
// 0x1415A756C(where, 0), which takes one from the pool of the captured memory.
void __wrap_op_create(PesState& s) {
  constexpr uint64_t kOperationBytes = 0x160, kSoundReturn = 0x1422A78D3;
  if (s.rd(s.gpr[RSP] - 8, 8) == kSoundReturn) {
    s.gpr[RDX] = 0;
    s.gpr[RSP] -= 8;
    pes_fn_1415A756C(s);
    s.gpr[RSP] += 8;
    return;
  }
  s.wr(s.gpr[RCX], g_heap.Alloc(kOperationBytes, PesHeap::kMinAlign), 8);
  s.gpr[RAX] = 0;
}
void __wrap_op_destroy(PesState& s) { g_heap.Free(s.gpr[RCX]); }
