// Between PES's match and own_man.hpp: (the coach's record of a side).
#include <cstdint>
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "numbers.hpp"
#include "own_man.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A489D0) X(140A3E8A0) X(140A556A0) X(140A3AE50) X(140A3AF30) X(140A3B500) X(140A3B000) X(140520350) X(140521000) X(141B59E20)  \
  X(1408C9DF0) X(1408C7290) X(1408C8F50) X(140A3C050) X(140A6BD60) X(140A62B30) X(140A3AE30) X(1408C7210) X(1408CA920) X(1408CAFA0)  \
  X(140A3AF60) X(140520E50) X(14051F5F0) X(140523390)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::Main;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x1C8, kOwnAt = 0x28, kSheetManAt = 0x50;  // PES's own room below its caller, and its places in it
constexpr uint64_t kBenchSide = 0x08, kBenchTeams = 0x368, kSheetManBytes = 0x128;
constexpr uint64_t kNoOwnMan = 0x14351AE30, kNoOwnManPad = 0x14351AE34;  // a uint16 and an int32: nobody
constexpr uint64_t kSideStatistics = 366160;
constexpr uint64_t kRoleAt = 0x08, kConditionAt = 0x5D;  // of what 0x141B59E20 answers
constexpr int kGoalsKind = 5;

class Memory : public pes::own_man::Bench {
 public:
  Memory(PesState& s, uint64_t bench)
      : s_(s), bench_(bench), teams_(At<uint64_t>(bench + kBenchTeams)), side_(At<int32_t>(bench + kBenchSide)),
        pads_(At<uint64_t>(Main() + pes::touch::kMainPads)), match_(pes::touch::Match()), events_(At<uint64_t>(teams_ + pes::touch::kTeamsEvents)) {
    team_ = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    statistics_ = Ask<uint64_t>(pes_fn_140A3E8A0, events_);
  }

  bool ThereIsAnOwnMan() override {
    Ask<void>(pes_fn_140A556A0, pads_, Slot(kOwnAt));
    const uint16_t first = At<uint16_t>(Slot(kOwnAt));
    const int32_t pad = At<int32_t>(Slot(kOwnAt) + 4), nobody = At<int32_t>(kNoOwnManPad);
    if (nobody == 0) return pad != 0;
    return !(first == At<uint16_t>(kNoOwnMan) && pad == nobody);
  }
  int HisNumber() override {
    const int slot = Ask<int32_t>(pes_fn_140A3AE50, team_, At<uint64_t>(Slot(kOwnAt)));
    if (slot >= pes::own_man::kNumbers.sheet_slots) return -1;
    const uint64_t man = Ask<uint64_t>(pes_fn_140A3AF30, team_, slot);
    std::memcpy(&At<uint8_t>(Slot(kSheetManAt)), &At<uint8_t>(man), kSheetManBytes);
    if (!Ask(pes_fn_140A3B500, Slot(kSheetManAt))) return -1;
    const int number = Ask<int32_t>(pes_fn_140A3B000, team_, slot);
    if (number < pes::own_man::kNumbers.bench_from) return -1;
    if (!Ask(pes_fn_140520350, team_, number, pads_)) return -1;
    if (!Ask(pes_fn_140521000, bench_)) return -1;
    return number_ = number;
  }
  int HisRole() override { return At<uint8_t>(Ask<uint64_t>(pes_fn_141B59E20, Slot(kSheetManAt)) + kRoleAt); }
  int Period() override { return At<int32_t>(match_ + pes::touch::kMatchPlay - 4); }
  int Minute() override {
    const float clock = Ask<float>(pes_fn_140A3C050, match_ + pes::touch::kMatchPlay - 4);
    return Ask<uint8_t>(pes_fn_140A6BD60, clock);
  }
  int Goals() override { return GoalsOf(side_); }
  int OtherGoals() override { return GoalsOf(uint32_t(side_) <= 1 ? side_ == 0 : 0); }
  bool NothingHappenedAtHalfTime() override {
    const uint64_t record = Ask<uint64_t>(pes_fn_1408C7290, statistics_, side_);
    return Ask<int32_t>(pes_fn_1408C8F50, record, 0, kGoalsKind) == 0;
  }
  int Worth(int place) override {
    const uint64_t man = Ask<uint64_t>(pes_fn_140A62B30, teams_, side_ * 11 + place);
    const uint32_t player = uint32_t(side_ * 11 + place);
    if (player >= pes::touch::kPlayers || At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) == 0) return -1;
    if (!Ask(pes_fn_140520350, team_, place, pads_)) return -1;
    const uint64_t at = Ask<uint64_t>(pes_fn_140A3AE30, team_, place);
    if (CountOfPlace(at, 0, 5) >= 1u) return -1;
    if (CountOfPlace(at, 4, 5) >= 2u) return -1;
    const uint64_t his = Ask<uint64_t>(pes_fn_141B59E20, Slot(kSheetManAt));
    if (!Ask(pes_fn_1408CAFA0, his + kRoleAt, man)) return -1;
    const uint64_t sheet = Ask<uint64_t>(pes_fn_140A3AF60, team_, place);
    const uint8_t condition = At<uint8_t>(Ask<uint64_t>(pes_fn_141B59E20, sheet) + kConditionAt);
    uint8_t worth = Ask<uint8_t>(pes_fn_140520E50, bench_, place, man, 0);
    if (condition < pes::own_man::kNumbers.fresh_condition)
      worth = uint8_t(worth - uint8_t(uint64_t(float((100 - condition) * worth) / 100.0f)));
    // PES asks the value once more when somebody is chosen already, and drops the answer.
    if (asked_one_) Ask<uint8_t>(pes_fn_140520E50, bench_, place, man, 0);
    // A worth of 255 is still a man who may go, as long as nobody else is.
    asked_one_ = true;
    return worth;
  }
  void Change(int number, int place) override {
    constexpr int kByTheOwnMan = 6;
    Ask<void>(pes_fn_14051F5F0, bench_, number, place, kByTheOwnMan);
  }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }
  int GoalsOf(int side) { return Ask<uint8_t>(pes_fn_1408C9DF0, statistics_ + uint64_t(int64_t(side)) * kSideStatistics, kGoalsKind); }
  uint32_t CountOfPlace(uint64_t at, int kind, int in_all) {
    const uint64_t statistics = Ask<uint64_t>(pes_fn_140A3E8A0, events_);
    const uint64_t his = Ask<uint64_t>(pes_fn_1408C7210, statistics, side_, at);
    return Ask<uint32_t>(pes_fn_1408CA920, his, kind, in_all);
  }

  PesState& s_;
  const uint64_t bench_, teams_;
  const int side_;
  const uint64_t pads_, match_, events_;
  uint64_t team_, statistics_;
  int number_ = -1;
  bool asked_one_ = false;
};

void BringOnTheOwnMan(PesState& s) {
  const uint64_t bench = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Memory memory(s, bench);
  pes::own_man::BringOnTheOwnMan(memory);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(140523390, BringOnTheOwnMan, {s.gpr[RCX], 0x400})
