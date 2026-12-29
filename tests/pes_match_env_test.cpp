// The conditions of a match (src/pes/guarded/match_env.cpp): what a setter written by hand puts there must be what PES's own functions find. PES packs
// three of the fields into bits of a record (0x140A8A0D0) and hands the same bits to the same three setters when it loads one (0x141FDC530).
#include <gtest/gtest.h>

#include <cstdint>
#include <iterator>
#include <memory>

#include "pes_state.hpp"

PES_LINKS_THE_LAYER

void pes_fn_140A3F590(PesState& s);  // rain
void pes_fn_140A3F5D0(PesState& s);  // it falls
void pes_fn_140A3F5E0(PesState& s);  // over after a goal
void pes_fn_140A3F600(PesState& s);  // soaked
void pes_fn_140A3F610(PesState& s);  // the match's kind
// PES's own, of the layer.
void pes_fn_140A3F580(PesState& s);  // reads "over after a goal"
void pes_fn_14234E8E0(PesState& s);  // reads the kind
void pes_fn_140A8A0D0(PesState& s);  // packs

namespace {

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };  // PesState::gpr
constexpr uint64_t kBits = 0x18E2, kRecordAt = 0x20;
constexpr uint8_t kFallsBit = 0x80, kSoakedBit = 0x40, kRainBit = 0x20;

// What the functions work on, all in one place: they see only memory they were given.
struct Memory {
  uint64_t stack[4096];
  uint64_t owner[8];
  uint8_t record[0x2000];
  uint8_t env[0x90];
};

class MatchEnv : public testing::Test {
 protected:
  MatchEnv() {
    uint8_t* const all = reinterpret_cast<uint8_t*>(memory_.get());
    s_.mem.window = {uint64_t(all), sizeof(Memory), all, all};
    memory_->owner[kRecordAt / 8] = uint64_t(memory_->record);
  }
  uint64_t Call(void (*function)(PesState&), uint64_t rcx, uint64_t rdx = 0) {
    s_.gpr[RCX] = rcx, s_.gpr[RDX] = rdx, s_.gpr[RSP] = uint64_t(std::end(memory_->stack) - 64);
    function(s_);
    return s_.gpr[RAX];
  }
  uint8_t Packed() {
    memory_->record[kBits] = 0;
    Call(pes_fn_140A8A0D0, uint64_t(memory_->owner), Env());
    return memory_->record[kBits];
  }
  uint64_t Env() const { return uint64_t(memory_->env); }

  std::unique_ptr<Memory> memory_ = std::make_unique<Memory>();
  PesState s_{};
};

TEST_F(MatchEnv, RainSurvivesPesOwnRecord) {
  EXPECT_EQ(Packed(), 0);
  Call(pes_fn_140A3F600, Env(), 1);
  EXPECT_EQ(Packed(), kSoakedBit);
  Call(pes_fn_140A3F5D0, Env(), 1);
  EXPECT_EQ(Packed(), kSoakedBit | kFallsBit);
  Call(pes_fn_140A3F590, Env(), 1);  // it may start: no bit
  EXPECT_EQ(Packed(), kSoakedBit | kFallsBit);
  Call(pes_fn_140A3F590, Env(), 2);
  EXPECT_EQ(Packed(), kSoakedBit | kFallsBit | kRainBit);
}

TEST_F(MatchEnv, OnlyItsOwnSetterEndsAMatchAtAGoal) {
  for (const auto setter : {pes_fn_140A3F590, pes_fn_140A3F5D0, pes_fn_140A3F600, pes_fn_140A3F610}) Call(setter, Env(), 2);
  EXPECT_EQ(Call(pes_fn_140A3F580, Env()) & 0xFF, 0u);
  Call(pes_fn_140A3F5E0, Env(), 1);
  EXPECT_EQ(Call(pes_fn_140A3F580, Env()) & 0xFF, 1u);
}

TEST_F(MatchEnv, TheKindIsWherePesReadsItAndLeavesTheSwitchAlone) {
  constexpr uint64_t kSwitch = 0x54;  // plain code turns it on and off (0x140447B50, 0x14087B440)
  memory_->env[kSwitch] = 1;
  Call(pes_fn_140A3F610, Env(), 5);
  EXPECT_EQ(uint32_t(Call(pes_fn_14234E8E0, Env())), 5u);
  EXPECT_EQ(memory_->env[kSwitch], 1);
}

}  // namespace
