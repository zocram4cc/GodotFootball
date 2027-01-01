// Between PES's match and run.hpp: 0x140608F40, (the think, a player) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "run.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140A48A10) X(140A4C720) X(140439EF0) X(14043A0A0) X(140A63020) X(140439FE0) X(140A4E720) X(140A62850)      \
  X(140A8FF10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0xE8;
constexpr uint64_t kTeamHeading = 0x250, kTeamDirection = 0x254, kAnalysisTarget = 0x2482C, kAnalysisOfSide = 0x44, kSideBytes = 20;
constexpr uint64_t kFieldBoxLine = 0x18, kMotionFacing = 0x554, kMatchOnPitch = 0x1748;

class Man {
 public:
  Man(PesState& s)
      : s_(s), think_(s.gpr[RCX]), player_(s.gpr[RDX]),
        side_(int32_t(s.gpr[RDX]) >= kTeamSize && int32_t(s.gpr[RDX]) < kPlayers) {}

  void LookAtHisSide() {
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
    direction_ = At<uint8_t>(team + kTeamDirection);
    heading_ = At<float>(team + kTeamHeading);
  }
  float TargetX() const { return At<float>(analysis_ + kAnalysisTarget); }
  float TargetZ() const { return At<float>(analysis_ + kAnalysisTarget + 8); }
  int8_t Direction() const { return int8_t(direction_); }
  float BoxLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxLine); }
  bool IsShortOfTheirs(float slack) {
    const float theirs = At<float>(analysis_ + kAnalysisOfSide + uint64_t(side_ ^ 1) * kSideBytes);
    return Ask<uint8_t>(pes_fn_140A4C720, theirs, TargetX(), direction_, slack) != 0;
  }
  float BearingOfTheTarget() {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    return bearing_ = Ask<float>(pes_fn_140439EF0, motion_ + kMotionPosition, analysis_ + kAnalysisTarget);
  }
  float OffTheAttack(float bearing) { return Ask<float>(pes_fn_14043A0A0, heading_, bearing); }
  float SquaredFromTheTarget() const {
    const Vec3& his = At<Vec3>(motion_ + kMotionPosition);
    const float x = his.x - TargetX(), z = his.z - TargetZ();
    return z * z + x * x;
  }
  bool FindTheGiver() {
    giver_ = Ask<uint32_t>(pes_fn_140A63020, think_, side_);
    return giver_ < uint32_t(kPlayers);
  }
  float GiverOffHim() {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), giver_);
    const float to_him = Ask<float>(pes_fn_140439FE0, At<uint64_t>(think_ + kTeamsAnalysis), giver_, player_);
    return Ask<float>(pes_fn_14043A0A0, At<float>(his + kMotionFacing), to_him);
  }
  bool SomebodyInTheCone(float bearing, const pes::run_into_the_middle::Numbers& n) {
    return Ask<uint8_t>(pes_fn_140A4E720, think_, player_, bearing, n.cone_deg, n.cone_m, 0, 1, 0.0f) != 0;
  }
  void LeaveOutOne() {
    left_out_ = Ask<uint32_t>(pes_fn_140A62850, think_, giver_);
    match_ = At<uint64_t>(Main() + kMainMatch);
  }
  bool IsAnOpponent(int nth) {
    const uint32_t him = (side_ ^ 1) * kTeamSize + uint32_t(nth);
    if (him >= uint32_t(kPlayers) || At<uint8_t>(match_ + him + kMatchOnPitch) == 0 || him == left_out_) return false;
    opponent_ = him;
    opponent_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), him);
    return true;
  }
  float OpponentX() const { return At<Vec3>(opponent_motion_ + kMotionPosition).x; }
  float OpponentOffTheWay(float bearing) {
    const float to_him = Ask<float>(pes_fn_140439FE0, At<uint64_t>(think_ + kTeamsAnalysis), player_, opponent_);
    return Ask<float>(pes_fn_14043A0A0, bearing, to_him);
  }
  bool OpponentIsInTheWay(float bearing, float wide, float distance) {
    return Ask<uint8_t>(pes_fn_140A8FF10, opponent_motion_ + kMotionPosition, motion_ + kMotionPosition, bearing, wide, distance, 0.0f) != 0;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t think_, player_;
  const uint32_t side_;
  uint64_t analysis_ = 0, motion_ = 0, match_ = 0, opponent_motion_ = 0;
  uint32_t giver_ = 0, left_out_ = 0, opponent_ = 0;
  uint8_t direction_ = 0;
  float heading_ = 0, bearing_ = 0;
};

void RunIntoTheMiddle(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool may = pes::run_into_the_middle::MayRunThere(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140608F40, RunIntoTheMiddle, 1)
