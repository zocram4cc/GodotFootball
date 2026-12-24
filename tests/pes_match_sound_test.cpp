#include <gtest/gtest.h>
#include <sys/mman.h>

#include <cstring>
#include <deque>

#include "pes_match_sound.hpp"
#include "pes_state.hpp"
#include "utf_writer.hpp"

void pes_fn_141B811A0(PesState& s);  // start
void pes_fn_141B7FDC0(PesState& s);  // for each sound that is meant

namespace {

enum { RAX = 0, RCX = 1, RDX = 2 };  // PesState::gpr
constexpr uint64_t kPage = 0x1437F1000, kSheets = 0x1437F1820;
constexpr uint64_t kStop = 0x141B80FE0, kFlags = 0x141B80D10, kSetControl = 0x141B80DC0;
constexpr uint32_t kNoSuchSound = 0x80000010, kNoSuchCue = 0x80000110, kEndless = 0xFFFFFFFF;
constexpr uint16_t kEffects = 0xFFF8, kChants = 2;

// PES's list of open cue sheets with two of them, and orders as its sound listener makes them.
class Voices : public testing::Test {
 protected:
  void SetUp() override {
    void* page = mmap(reinterpret_cast<void*>(kPage), 0x1000, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    ASSERT_EQ(page, reinterpret_cast<void*>(kPage));
    list_ = New(0x40);
    Set(kSheets, list_), Set(list_ + 8, list_);
    Add("SE_Movement", kEffects, 1, {{"KICK", 1000}, {"BED", kEndless}});
    Add("CHANT", kChants, 2, {{"SONG", 1000}});
    SetSoundFrame(100);
    SoundEvents().clear();
  }
  void TearDown() override {
    Do(kStop, ~0ull, -1);
    SetSoundFrame(1 << 20);
    Set(kSheets, uint64_t{0});
    SetSoundFrame(1 << 20);
    munmap(reinterpret_cast<void*>(kPage), 0x1000);
  }

  template <class T>
  static void Set(uint64_t at, T v) { std::memcpy(reinterpret_cast<void*>(at), &v, sizeof v); }
  uint64_t New(size_t bytes) { return reinterpret_cast<uint64_t>(blocks_.emplace_back(bytes / 8 + 1).data()); }
  uint64_t Keep(const std::string& text) { return reinterpret_cast<uint64_t>(texts_.emplace_back(text).c_str()); }
  void Add(const char* name, uint16_t mask, uint16_t number, const std::vector<std::pair<std::string, uint32_t>>& cues) {
    std::vector<std::vector<Cell>> names, table;
    for (uint32_t i = 0; i < cues.size(); ++i)
      names.push_back({{.text = cues[i].first}, {.number = i}}), table.push_back({{.number = 3}, {.number = 0}, {.number = cues[i].second}});
    const Bytes& acb = banks_.emplace_back(Utf({{"CueNameTable", 0xB}, {"CueTable", 0xB}},
                                               {{{.data = Utf({{"CueName", 0xA}, {"CueIndex", 2}}, names)},
                                                 {.data = Utf({{"ReferenceType", 0}, {"ReferenceIndex", 2}, {"Length", 4}}, table)}}}));
    const uint64_t node = New(0x30), object = New(0x200), next = At(list_ + 8);
    Set(object + 0x18, reinterpret_cast<uint64_t>(acb.data())), Set(object + 0x1F0, Keep(name));
    Set(node + 0x18, object), Set(node + 0x28, mask), Set(node + 0x2E, number), Set(node + 8, next);
    Set(list_ + 8, node);
  }
  static uint64_t At(uint64_t at) {
    uint64_t v;
    std::memcpy(&v, reinterpret_cast<const void*>(at), sizeof v);
    return v;
  }

  uint64_t Start(const char* cue, uint32_t tag = 0, uint16_t mask = kEffects) {
    const uint64_t order = New(0xC8);
    Set(order, Keep(cue)), Set(order + 0x10, tag), Set(order + 0x2E, mask);
    uint64_t handle = 1;
    state_.gpr[RCX] = order, state_.gpr[RDX] = reinterpret_cast<uint64_t>(&handle);
    pes_fn_141B811A0(state_);
    return handle;
  }
  uint32_t Do(uint64_t what, uint64_t id, int32_t ticks = 0) {
    const uint64_t argument = New(0x20);
    Set(argument + 8, ticks);
    state_.gpr[RCX] = what, state_.gpr[RDX] = id, state_.gpr[8] = argument;
    pes_fn_141B7FDC0(state_);
    return uint32_t(state_.gpr[RAX]);
  }
  bool Plays(uint64_t handle) { return Do(kFlags, handle) == 0; }

  PesState state_{};
  uint64_t list_ = 0;
  std::deque<std::vector<uint64_t>> blocks_;
  std::deque<std::string> texts_;
  std::deque<Bytes> banks_;
};

TEST_F(Voices, ASoundPlaysForAsLongAsItsCueIs) {
  const uint64_t kick = Start("KICK"), bed = Start("BED");
  EXPECT_TRUE(Plays(kick));
  SetSoundFrame(159);
  EXPECT_TRUE(Plays(kick));
  SetSoundFrame(160);  // 1,000 ms at 60 frames a second
  EXPECT_FALSE(Plays(kick));
  SetSoundFrame(100000);
  EXPECT_TRUE(Plays(bed));
}

TEST_F(Voices, ACueIsLookedForInTheSheetsTheOrderNames) {
  EXPECT_EQ(Start("SONG"), 0u);
  EXPECT_EQ(uint32_t(state_.gpr[RAX]), kNoSuchCue);
  EXPECT_NE(Start("SONG", 0, kChants), 0u);
  EXPECT_EQ(uint32_t(state_.gpr[RAX]), 0u);
  EXPECT_EQ(OpenSoundBanks(), (std::vector<std::string>{"CHANT", "SE_Movement"}));
}

TEST_F(Voices, AStopWithAFadeEndsLaterAndIsToldOnce) {
  const uint64_t bed = Start("BED");
  SoundEvents().clear();
  EXPECT_EQ(Do(kStop, bed, 50), 0u);   // 500 ms
  EXPECT_EQ(Do(kStop, bed, 100), 0u);  // a longer one does not hold it
  ASSERT_EQ(SoundEvents().size(), 1u);
  EXPECT_EQ(SoundEvents()[0].kind, SoundEvent::kStop);
  EXPECT_EQ(SoundEvents()[0].ms, 500);
  SetSoundFrame(129);
  EXPECT_TRUE(Plays(bed));
  SetSoundFrame(130);
  EXPECT_FALSE(Plays(bed));
  EXPECT_EQ(Do(kStop, bed), kNoSuchSound);
}

TEST_F(Voices, AStopOfAGroupIsOneForEachOfIts) {
  const uint64_t a = Start("BED", 7), b = Start("BED", 7), c = Start("BED", 8), kick = Start("KICK", 8);
  SoundEvents().clear();
  Do(kStop, 1ull << 50 | 7);
  ASSERT_EQ(SoundEvents().size(), 2u);
  EXPECT_EQ(SoundEvents()[0].handle, a);
  EXPECT_EQ(SoundEvents()[1].handle, b);
  SetSoundFrame(101);
  EXPECT_TRUE(Plays(c));
  Do(kStop, 1ull << 49 | 1ull << 32 | 1);  // cue 1 of sheet 1
  SetSoundFrame(102);
  EXPECT_FALSE(Plays(c));
  EXPECT_TRUE(Plays(kick));
}

TEST_F(Voices, AControlIsToldWhenItChanges) {
  const uint64_t bed = Start("BED"), argument = New(0x20);
  SoundEvents().clear();
  Set(argument, Keep("Excite"));
  for (const float value : {0.5f, 0.5f, 0.75f}) {
    Set(argument + 0x0C, value);
    state_.gpr[RCX] = kSetControl, state_.gpr[RDX] = bed, state_.gpr[8] = argument;
    pes_fn_141B7FDC0(state_);
  }
  ASSERT_EQ(SoundEvents().size(), 2u);
  EXPECT_EQ(SoundEvents()[1].volume, 0.75f);
  EXPECT_EQ(SoundEvents()[1].name, "Excite");
}

TEST_F(Voices, ASavedSoundPlaysOnWithItsHandle) {
  const uint64_t bed = Start("BED", 7), kick = Start("KICK");
  FILE* file = tmpfile();
  WriteSounds(file);
  Do(kStop, ~0ull, -1);
  SetSoundFrame(101);
  ASSERT_FALSE(Plays(bed));
  SoundEvents().clear();
  rewind(file);
  ReadSounds(file);
  fclose(file);
  EXPECT_EQ(SoundEvents().size(), 2u);
  EXPECT_TRUE(Plays(bed));
  EXPECT_EQ(Do(kFlags, 1ull << 50 | 7), 0u);
  SetSoundFrame(160);
  EXPECT_FALSE(Plays(kick));
}

}  // namespace
