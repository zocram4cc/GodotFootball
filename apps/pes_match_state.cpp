// The state directory (pes_match_state.hpp). Its files:
//   native_maps.txt and native_ctx.bin (native_replay.py writes both), mem.bin, start.txt, and in a saved state heap.txt, sounds.txt
#include "pes_match_state.hpp"

#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "pes_match_answers.hpp"
#include "pes_match_boot.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_files.hpp"
#include "pes_match_heap.hpp"
#include "pes_match_sound.hpp"

namespace {

constexpr uint64_t kOsArena = 0x3000000000, kOsArenaBytes = 0x100000000;  // import_stubs.json os_arena: what the VirtualAlloc model hands out

constexpr int kSavedArena = 2;
struct Range { uint64_t va, size; off_t at; };
std::vector<Range> g_ranges, g_over;  // what this process holds of PES's memory; what a saved state lays over the reserved arenas
int g_mem = -1;

void MapRange(uint64_t va, uint64_t size, int fd, uint64_t offset) {
  if (mmap(reinterpret_cast<void*>(va), size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED_NOREPLACE | MAP_NORESERVE, fd,
           off_t(offset)) != reinterpret_cast<void*>(va))
    Die("a range of the state is taken in this process", va);
}

// The ranges native_maps.txt names, from mem.bin or the image.
void MapRanges(const std::string& dir, int mem, int exe) {
  FILE* maps = std::fopen((dir + "/native_maps.txt").c_str(), "r");
  if (!maps) Die("the state has no native_maps.txt");
  unsigned long long va, size, offset;
  int source;  // 0: mem.bin, 1: the image, kSavedArena: mem.bin, over an arena this program reserves
  while (std::fscanf(maps, "%llx %llx %llx %d", &va, &size, &offset, &source) == 4) {
    if (source == kSavedArena) {
      g_over.push_back({va, size, off_t(offset)});
      continue;
    }
    g_ranges.push_back({va, size, 0});
    MapRange(va, size, source ? exe : mem, offset);
  }
  std::fclose(maps);
}

// Windows commits a stack on demand: back the reserve the game's thread has not touched yet.
void BackStack() {
  const uint64_t top = At<uint64_t>(g_capture.teb + kTebStackBase);
  for (uint64_t p = At<uint64_t>(g_capture.teb + kTebStackLimit) & ~(kPage - 1); p < top; p += kPage)
    if (mmap(reinterpret_cast<void*>(p), kPage, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0) == reinterpret_cast<void*>(p))
      g_ranges.push_back({p, kPage, 0});
}

// Whether the file is the image dump_image.py makes, byte for byte as the program lies in memory, and of the version translated: PES2021.exe itself has
// this record's name elsewhere.
bool IsImage(int exe) {
  constexpr uint64_t kName = 0x14259CB98;
  constexpr char kText[] = "CAMERASETTINGS";
  char there[sizeof kText];
  return pread(exe, there, sizeof there, off_t(kName - kImageBase)) == ssize_t(sizeof there) && !std::memcmp(there, kText, sizeof there);
}

void Map(const std::string& dir, const char* image) {
  const int ctx = open((dir + "/native_ctx.bin").c_str(), O_RDONLY), mem = open((dir + "/mem.bin").c_str(), O_RDONLY),
            exe = open(image, O_RDONLY);
  if (ctx < 0 || read(ctx, &g_capture, sizeof g_capture) != ssize_t(sizeof g_capture)) Die("the state has no native_ctx.bin");
  if (mem < 0) Die("the state has no mem.bin");
  if (exe < 0) Die("the image cannot be opened");
  if (!IsImage(exe)) Die("the image is not the one tools/pes21_import/dump_image.py takes from the PES 2021 this was translated from");
  MapRanges(dir, mem, exe);
  g_mem = mem;
  BackStack();
  if (mmap(reinterpret_cast<void*>(kOsArena), kOsArenaBytes, PROT_READ | PROT_WRITE,
           MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED_NOREPLACE, -1, 0) != reinterpret_cast<void*>(kOsArena))
    Die("the system memory's range is taken in this process", kOsArena);
}

// Windows' page of shared data: PES takes the time out of it to scramble numbers (0x140A3B640). In a state without it the time is 0.
void MapWindowsSharedData() {
  constexpr uint64_t kSharedData = 0x7FFE0000, kSharedDataBytes = 0x1000;
  mmap(reinterpret_cast<void*>(kSharedData), kSharedDataBytes, PROT_READ, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
}

// The library that works out a stadium's light looks at its start for GEO_DISABLE_FMA4 in the environment (0x140225CF0). Set: on a CPU
// with AMD's FMA4 (its test: 0x142391570) PES would use instructions the layer does not hold; without it, as on most, nothing changes.
void DisableFma4() {
  constexpr uint64_t kNoFma4 = 0x143AB3170;
  Store<uint8_t>(kNoFma4, 1);
}

// A saved state's heap and arenas, and its sounds. The sound listener runs in a state of this program's only with its sounds.
void LoadSavedParts(const std::string& dir) {
  g_heap.Reserve();
  for (const Range& r : g_over)
    if (mmap(reinterpret_cast<void*>(r.va), r.size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED | MAP_NORESERVE, g_mem, r.at) == MAP_FAILED)
      Die("a saved arena cannot be laid down", r.va);
  if (FILE* heap = std::fopen((dir + "/heap.txt").c_str(), "r")) {
    g_heap.Read(heap);
    std::fclose(heap);
    SetSoundListenerRuns(false);
  }
  if (FILE* sounds = std::fopen((dir + "/sounds.txt").c_str(), "r")) {
    ReadSounds(sounds);
    std::fclose(sounds);
    SetSoundListenerRuns(true);
  }
}

// The memory as mem.bin and native_maps.txt, the processor as native_ctx.bin.
void WriteMemory(const std::string& to) {
  FILE* maps = std::fopen((to + "/native_maps.txt").c_str(), "w");
  const int mem = open((to + "/mem.bin").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644), ctx = open((to + "/native_ctx.bin").c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
  if (!maps || mem < 0 || ctx < 0 || write(ctx, &g_capture, sizeof g_capture) != ssize_t(sizeof g_capture)) Die("the state cannot be written");
  off_t at = 0;
  const auto keep = [&](uint64_t va, uint64_t size, int source) {
    static const char zero[kPage] = {};
    for (uint64_t p = va; p < va + size; p += kPage)  // a page of zeros stays a hole
      if (std::memcmp(reinterpret_cast<const void*>(p), zero, kPage) && pwrite(mem, reinterpret_cast<const void*>(p), kPage, at + off_t(p - va)) != ssize_t(kPage))
        Die("the state's memory cannot be written", p);
    std::fprintf(maps, "%llx %llx %llx %d\n", static_cast<unsigned long long>(va), static_cast<unsigned long long>(size), static_cast<unsigned long long>(at), source);
    at += off_t(size);
  };
  const auto pages = [](uint64_t bytes) { return (bytes + kPage - 1) & ~(kPage - 1); };
  for (const Range& r : g_ranges) keep(r.va, pages(r.size), 0);
  keep(PesHeap::kArenaVa, pages(g_heap.Used()), kSavedArena);
  keep(kOsArena, kOsArenaBytes, kSavedArena);
  if (ftruncate(mem, at)) Die("the state's memory cannot be written");
  std::fclose(maps), close(mem), close(ctx);
}

// heap.txt, start.txt and, while the sound listener runs, sounds.txt.
void WriteLists(const std::string& to, bool with_seed) {
  FILE* heap = std::fopen((to + "/heap.txt").c_str(), "w");
  FILE* start = std::fopen((to + "/start.txt").c_str(), "w");
  FILE* sounds = SoundListenerRuns() ? std::fopen((to + "/sounds.txt").c_str(), "w") : nullptr;
  if (!heap || !start || !sounds) Die("the state cannot be written");
  WriteSounds(sounds);
  std::fclose(sounds);
  g_heap.Write(heap);
  std::fprintf(start, "frame %x\n", g_frame_number);
  if (const uint64_t clock_ms = OwnClock_ms ? OwnClock_ms() : 0) std::fprintf(start, "own %llx\n", static_cast<unsigned long long>(clock_ms));
  if (with_seed) std::fprintf(start, "seed %llx\n", static_cast<unsigned long long>(g_seed));
  for (int side = 0; side < 2; ++side) std::fprintf(start, "changes %x %x\n", side, ComputerChanges(side));
  std::fclose(heap), std::fclose(start);
}

}  // namespace

void LoadState(const std::string& dir, const char* image) {
  Map(dir, image);
  MapWindowsSharedData();
  DisableFma4();
  LoadSavedParts(dir);
}

std::vector<std::pair<uint64_t, uint64_t>> StateRanges() {
  std::vector<std::pair<uint64_t, uint64_t>> ranges;
  for (const Range& r : g_ranges) ranges.emplace_back(r.va, r.size);
  return ranges;
}

StartScript ReadStartScript(const std::string& dir, std::optional<uint64_t>& seed) {
  FILE* start = std::fopen((dir + "/start.txt").c_str(), "r");
  if (!start) Die("the state has no start.txt");
  StartScript script;
  char what[8];
  unsigned long long at, value;
  int frame_number;
  while (std::fscanf(start, "%7s", what) == 1) {
    if (!std::strcmp(what, "at") && std::fscanf(start, "%d %llx %llx", &frame_number, &at, &value) == 3) {
      script.words.push_back({frame_number, at, uint32_t(value)});
      continue;
    }
    if (!std::strcmp(what, "post") && std::fscanf(start, "%d %llx", &frame_number, &value) == 2) {
      script.posts.push_back({frame_number, uint32_t(value)});
      continue;
    }
    if (int last; !std::strcmp(what, "call") && std::fscanf(start, "%d %d %llx %llx", &frame_number, &last, &at, &value) == 4) {
      script.calls.push_back({frame_number, last, {at, value, 0}});
      continue;
    }
    if (std::fscanf(start, "%llx", &at) != 1) Die("start.txt: a line has no address");
    if (!std::strcmp(what, "tick")) continue;  // older states name the fades; ScreenFades finds them
    if (!std::strcmp(what, "seed")) seed = seed.value_or(at);  // in hex like every value; without the line, or --seed, every match is another
    else if (!std::strcmp(what, "own")) script.own_clock_ms = at;
    else if (!std::strcmp(what, "frame")) g_frame_number = int(at);  // of a saved state, in hex like every value: the frame it was saved after
    else if (!std::strcmp(what, "set") && std::fscanf(start, "%llx", &value) == 1) Store(at, uint32_t(value));
    else if (!std::strcmp(what, "changes") && at < 2 && std::fscanf(start, "%llx", &value) == 1) SetComputerChanges(int(at), uint32_t(value));
    else Die("start.txt: a line is none of the ones above", at);
  }
  std::fclose(start);
  return script;
}

void StartScript::Apply(int frame) const {
  for (const Word& w : words)
    if (w.frame == frame) Store(w.va, w.value);
  for (const Post& p : posts)
    if (p.frame == frame) SendToMatch(p.message);
  for (const Repeated& r : calls)
    if (r.first <= frame && frame <= r.last) Run(r.call);
}

bool CanSaveState() { return g_files.Report(0).waiting.empty() && !AnswersWait() && !CoachWaits(); }

void SaveState(const std::string& to, bool with_seed) {
  mkdir(to.c_str(), 0755);
  WriteMemory(to);
  WriteLists(to, with_seed);
  std::fprintf(stderr, "pes_match: state after frame %d saved to %s\n", g_frame_number, to.c_str());
}

void SaveStateIfAsked() {
  static const char* wish = std::getenv("PES_SAVE");
  static char dir[512];
  static int frame = 0;
  if (!wish) return;
  if (!frame && std::sscanf(wish, "%d %511s", &frame, dir) != 2) Die("PES_SAVE is not FRAME DIR");
  if (g_frame_number < frame || !CanSaveState()) return;
  wish = nullptr;
  SaveState(dir, true);
}
