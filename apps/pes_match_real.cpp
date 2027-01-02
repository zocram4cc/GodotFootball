#include "pes_match_real.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "../src/pes/pes_call.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_flow.hpp"
#include "pes_match_process.hpp"

namespace {

struct Range { uint64_t begin, end; };
#pragma pack(push, 1)
struct Head { uint32_t nth; uint64_t graph, time, clock_ns; double wall; uint8_t argument[0x40]; };
#pragma pack(pop)

struct Recording {
  std::FILE* file = nullptr;
  std::vector<Range> ranges;
  static constexpr int kAhead = 2;
  struct Step { Head head; std::vector<uint64_t> change; bool there = false; };
  std::vector<uint64_t> memory;       // as PES's was before the step
  std::array<Step, kAhead> ahead;  // and what the steps after it change, read before they are needed
  struct Parted { int first, steps, last; };
  std::map<uint64_t, Parted> parted;  // a word's address -> since when, in how many steps, and when last
  bool follows = std::getenv("PES_REAL_FOLLOW") != nullptr;  // lay the recording's memory over ours after each comparison
  int told = 0;

  Recording() {
    const char* const path = std::getenv("PES_REAL");
    if (!path) return;
    file = std::fopen(path, "rb");
    uint32_t head[2];
    if (!file || std::fread(head, sizeof head, 1, file) != 1) Die("the recording cannot be read");
    std::string text(head[1], '\0');
    if (std::fread(text.data(), 1, text.size(), file) != text.size()) Die("the recording ends in its head");
    uint64_t words = 0;
    for (const char* at = text.c_str(); *at;) {
      unsigned long long begin, end;
      int length = 0;
      if (std::sscanf(at, "%llx %llx%n", &begin, &end, &length) != 2) break;
      ranges.push_back({begin, end}), words += (end - begin) / 8;
      at += length;
      at += std::strspn(at, "\n");
    }
    memory.resize(words);
    for (Step& step : ahead) step.change.resize(words), Read(step);
  }
  void Read(Step& step) { step.there = std::fread(&step.head, sizeof step.head, 1, file) == 1 && std::fread(step.change.data(), 8, step.change.size(), file) == step.change.size(); }
  // One step on: false at the recording's end.
  bool Advance(Head& head) {
    if (!ahead[0].there) return false;
    for (size_t i = 0; i < memory.size(); ++i) memory[i] ^= ahead[0].change[i];
    head = ahead[0].head;
    std::rotate(ahead.begin(), ahead.begin() + 1, ahead.end());
    Read(ahead.back());
    return true;
  }
  // The word of PES's memory at `va` now, or some steps on.
  uint32_t Word(uint64_t va, int steps_on) const {
    uint64_t at = 0;
    for (const Range& r : ranges) {
      if (r.begin <= va && va < r.end) {
        const uint64_t i = at + (va - r.begin) / 8;
        uint64_t pair = memory[i];
        for (int step = 0; step < steps_on && ahead[size_t(step)].there; ++step) pair ^= ahead[size_t(step)].change[i];
        return uint32_t(pair >> (va % 8 * 8));
      }
      at += (r.end - r.begin) / 8;
    }
    return 0;
  }
};

const int kFrom = std::getenv("PES_REAL_FROM") ? std::atoi(std::getenv("PES_REAL_FROM")) : 0;  // the recording's step our first one is

Recording& Real() {
  static Recording recording;
  return recording;
}

}  // namespace

bool BesideReal() { return Real().file != nullptr; }

uint64_t RealClock(int frame) {
  struct Told { std::vector<std::vector<uint64_t>> steps; };
  static const Told told = [] {
    Told t;
    const char* const path = std::getenv("PES_REAL_CLOCK");
    std::FILE* const file = path ? std::fopen(path, "rb") : nullptr;
#pragma pack(push, 1)
    struct { uint32_t step; uint64_t ticks; } one;
#pragma pack(pop)
    while (file && std::fread(&one, sizeof one, 1, file) == 1) {
      if (t.steps.size() <= one.step) t.steps.resize(one.step + 1);
      t.steps[one.step].push_back(one.ticks);
    }
    if (file) std::fclose(file);
    return t;
  }();
  static int asked_in = -1;
  static size_t asked = 0;
  static uint64_t last = 0;
  if (std::exchange(asked_in, frame) != frame) asked = 0;
  const size_t step = size_t(frame + kFrom - 1);
  if (step < told.steps.size() && !told.steps[step].empty()) last = told.steps[step][std::min(asked++, told.steps[step].size() - 1)];
  else for (size_t before = std::min(step, told.steps.size()); !last && before-- > 0;) if (!told.steps[before].empty()) last = told.steps[before].back();
  return last;
}

// The player of replays, where the recorder kept it (PES_REAL_REPLAY): a word is told when it first parts since the replay began.
void ComparePlayer(uint32_t nth, int frame) {
  constexpr uint64_t kPlayer = 0x138;
  constexpr size_t kWords = 0x680 / 4;
#pragma pack(push, 1)
  static struct { uint32_t step; uint64_t at; uint32_t words[kWords]; } one;
#pragma pack(pop)
  static std::FILE* const file = std::getenv("PES_REAL_REPLAY") ? std::fopen(std::getenv("PES_REAL_REPLAY"), "rb") : nullptr;
  static bool more = file && std::fread(&one, sizeof one, 1, file) == 1;
  static std::array<bool, kWords> parted;
  static uint32_t last = 0;
  while (more && one.step < nth) more = std::fread(&one, sizeof one, 1, file) == 1;
  if (!more || one.step != nth) return;
  const bool begins = std::exchange(last, nth) + 1 != nth;
  if (begins) parted.fill(false);
  const uint64_t ours = At<uint64_t>(At<uint64_t>(kMatchOwner) + kPlayer);
  if (!ours) return;
  // What its choices start from is the clock's milliseconds, which a thread asks for that the recorder does not watch.
  constexpr uint64_t kSeed = 0x38;
  if (begins) Store(ours + kSeed, one.words[kSeed / 4]);
  // PES's reads what it shows on a thread of its own and waits for it, ours has it at once.
  constexpr uint64_t kStep = 0x50;
  constexpr uint32_t kWaitsForPictures = 3, kHasPictures = 4;
  if (one.words[kStep / 4] == kWaitsForPictures && At<uint32_t>(ours + kStep) == kHasPictures) Store(ours + kStep, kWaitsForPictures);
  static std::FILE* const dump = std::getenv("PES_REAL_DUMP") ? std::fopen(std::getenv("PES_REAL_DUMP"), "wb") : nullptr;
  if (dump) std::fwrite(&nth, sizeof nth, 1, dump), std::fwrite(&ours, sizeof ours, 1, dump), std::fwrite(reinterpret_cast<const void*>(ours), 4, kWords, dump);
  for (size_t i = 0; i < kWords; ++i)
    if (const uint32_t word = At<uint32_t>(ours + i * 4); word != one.words[i] && !std::exchange(parted[i], true))
      std::fprintf(stderr, "player: step %d: +%zx ours %08x theirs %08x\n", frame, i * 4, word, one.words[i]);
}

// The scene between two spells of play (0x14047C830) goes on from its states 2 and 3 once its film is loaded, sets a mark in its cues and is in state 4.
// When that is, is up to the PC in PES. Ours has the film at once: before PES had it, the mark and the state are taken back, and the next step asks again.
void HoldScene() {
  constexpr uint64_t kScene = 0x1436F3F88, kState = 0x1D8, kCues = 0x1436F4ED0, kCue_bytes = 0x48, kMarks = 8, kSetBy = 0xC;
  constexpr uint32_t kLoads = 3, kLoaded = 4;
  constexpr uint16_t kAsked = 1, kThere = 0x101;
  const uint64_t scene = At<uint64_t>(kScene);
  if (!scene || At<uint32_t>(scene + kState) != kLoaded) return;
  for (const uint64_t cue : {kCues, kCues + 2 * kCue_bytes}) {  // the scene's, and a goal's second
    if (At<uint16_t>(cue + kMarks) != kThere || uint16_t(Real().Word(cue + kMarks, 0)) != kAsked) continue;
    Store(cue + kMarks, kAsked), Store(cue + kSetBy, uint32_t{0}), Store(scene + kState, kLoads);
  }
}

// A man who comes on is loaded, and until he is there PES holds the match still (the match's own step goes from 29 by 31 to 53 and back). How long that
// takes is up to the PC, too: ours has him at once, and waits before the last step for the one PES had him in. Above its last step the match does nothing.
void HoldMatch() {
  constexpr uint64_t kOwnersMatch = 0x130, kMatchStep = 0x08, kPlayRuns = 0xD6;
  constexpr uint32_t kManIsThere = 53, kIdle = 60;
  const uint64_t owner = At<uint64_t>(kMatchOwner), match = owner ? At<uint64_t>(owner + kOwnersMatch) : 0;
  if (!match) return;
  const uint32_t step = At<uint32_t>(match + kMatchStep);
  if (step != kManIsThere && step != kIdle) return;
  Store(match + kMatchStep, uint8_t(Real().Word(owner + kPlayRuns, 1)) ? kManIsThere : kIdle);
}

void CompareWithReal(int frame) {
  frame += kFrom;
  constexpr int kTellFrames = 20000, kTellWords = 400;
  Recording& real = Real();
  Head head;
  do {  // a start from a state saved on the way: past what lies before it
    if (!real.Advance(head)) {
      std::fprintf(stderr, "real: the recording ends before step %d; %zu words parted in all\n", frame, real.parted.size());
      for (const auto& [va, p] : real.parted) std::fprintf(stderr, "real: word %llx %d %d %d\n", static_cast<unsigned long long>(va), p.first, p.steps, p.last);
      std::_Exit(0);
    }
  } while (int(head.nth) + 1 < frame);
  // What goes by the PC's clock is taken from the recording: how many pictures a second PES measured, which fades and replays go by, and what the fades
  // stand at, a wipe's being the time of its little film.
  const auto follow = [&](uint64_t begin, uint64_t end) {
    uint64_t at = 0;
    for (const Range& r : real.ranges) {
      for (uint64_t part = std::max(begin, r.begin); part < std::min(end, r.end); part += 4) {
        uint32_t theirs;
        std::memcpy(&theirs, reinterpret_cast<const uint8_t*>(&real.memory[at]) + (part - r.begin), sizeof theirs), Store(part, theirs);
      }
      at += (r.end - r.begin) / 8;
    }
  };
  constexpr uint64_t kSettings = 0x143704E38, kPicturesASecond = 0x9C;
  follow(At<uint64_t>(kSettings) + kPicturesASecond, At<uint64_t>(kSettings) + kPicturesASecond + 4);
  for (const uint64_t fade : ScreenFades())
    if (fade) follow(fade + kFadeState, fade + kFadeAhead_s);
  HoldScene();
  HoldMatch();
  // Where the player closes the menu of a break or that of the kickers, ours is closed too: two steps before the owner of the match goes on.
  const auto goes_on = [&](uint16_t state_and_step) {
    const uint64_t state = At<uint64_t>(kMatchOwner) + kOwnerState;
    return uint16_t(real.Word(state, 1)) != state_and_step && uint16_t(real.Word(state, 2)) == state_and_step;
  };
  constexpr uint16_t kBreakGoesOn = 0x0513, kShootOutGoesOn = 0x0414;  // the owner's state, and above it its step
  if (InBreak() && goes_on(kBreakGoesOn)) SendToMatch(kCloseBreakMenu);
  if (goes_on(kShootOutGoesOn)) SendToMatch(kKickersChosen);
  size_t differ = 0, fresh = 0, i = 0;
  for (const Range& r : real.ranges)
    for (uint64_t va = r.begin; va < r.end; va += 8, ++i) {
      if (At<uint64_t>(va) == real.memory[i]) continue;
      ++differ;
      for (uint64_t word = va; word < va + 8; word += 4) {
        uint32_t theirs;
        std::memcpy(&theirs, reinterpret_cast<const uint8_t*>(&real.memory[i]) + (word - va), 4);
        const uint32_t ours = At<uint32_t>(word);
        if (ours == theirs) continue;
        const auto [parted, now] = real.parted.try_emplace(word, Recording::Parted{frame, 0, frame});
        ++parted->second.steps, parted->second.last = frame;
        if (!now) continue;
        if (++fresh <= kTellWords && real.told < kTellFrames)
          std::fprintf(stderr, "real: step %d: %llx ours %08x theirs %08x\n", frame, static_cast<unsigned long long>(word), ours, theirs);
      }
      if (real.follows) Store(va, real.memory[i]);
    }
  ComparePlayer(head.nth, frame);
  if (fresh) ++real.told;
  if (fresh || frame % 500 == 0) std::fprintf(stderr, "real: step %d: %zu words of 8 differ, %zu of 4 for the first time\n", frame, differ, fresh);
}

// 0x141B55FB0 by its parts (the kernel, its time): PES's preparations for the frame, the comparison, and the frame's graph, which is what the recording
// stops at. It runs on the stack the state was taken with, as in PES.
void RunFrameBesideReal(const Call& whole) {
  constexpr uint64_t kPads = 0x10, kGraph = 0x18, kTime = 0x20, kNow = 0x38, kOnce = 0x48, kMakeOnce = 0x141B58E40, kReady = 0x10;
  const uint64_t kernel = whole.rcx, pads = At<uint64_t>(kernel + kPads);
  if (whole.va != kGraphRun) {
    if (!At<uint64_t>(kernel + kOnce)) CallPes(kMakeOnce, {kernel + kOnce});
    CallPes(At<uint64_t>(At<uint64_t>(pads) + kReady), {pads});
    Store(kernel + kNow, At<uint64_t>(whole.rdx));
  }
  CompareWithReal(g_frame_number);
  Run(whole.va == kGraphRun ? whole : Call{kGraphRun, At<uint64_t>(kernel + kGraph), kernel + kTime});
}
