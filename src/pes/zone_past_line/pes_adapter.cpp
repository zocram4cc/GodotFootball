// Between PES's match and choose.hpp (0x1406966A0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140599D90) X(140A714E0) X(140A71990) X(140A638C0) X(140A907C0) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x148;  // PES's stack below its caller's
constexpr uint64_t kOutA = 0x3C, kOutB = 0x38, kCandidate = 0x50;  // lent to callees
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kMatchAnalysis = 0x18, kAnalysisAim = 0x2482C;
constexpr uint64_t kFieldHalfWidth = 0x04, kTeamHeading = 0x250, kTeamDirection = 0x254, kTeamStripRanks = 0xBAB4, kStripBytes = 132;
constexpr uint64_t kMotionPosition = 0x55C;

struct Vec {
  float x, y, z;
};

class Runner {
 public:
  Runner(PesState& s, uint64_t match, int man, uint64_t stack)
      : s_(s), match_(match), stack_(stack), man_(man), side_(man >= 11 && man < 22 ? 1 : 0) {}

  void LooksUp() {
    const int place = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Players(), uint32_t(side_));
    half_width_ = At<float>(At<uint64_t>(Players() + kPlayersField) + kFieldHalfWidth);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man_));
    aim_ = At<uint64_t>(match_ + kMatchAnalysis) + kAnalysisAim;
    line_ = Ask<float>(pes_fn_140599D90, match_, uint32_t(side_));
    const uint32_t direction = At<uint8_t>(team_ + kTeamDirection);
    heading_ = At<float>(team_ + kTeamHeading);
    list_ = Ask<uint64_t>(pes_fn_140A714E0, At<uint64_t>(match_ + kMatchAnalysis), direction);
    ranks_ = team_ + kTeamStripRanks + uint64_t(int64_t(place) * int64_t(kStripBytes));
  }
  int Rank(int strip) const { return At<int32_t>(ranks_ + strip * 4); }
  float StripZ(int strip) { return Ask<float>(pes_fn_140A71990, half_width_, uint32_t(strip)); }
  float HisZ() const { return At<Vec>(motion_ + kMotionPosition).z; }
  float AimX() const { return At<Vec>(aim_).x; }
  float AimZ() const { return At<Vec>(aim_).z; }
  float TeamHeading() const { return heading_; }
  Vec& Candidate(float z) {
    Vec& place = At<Vec>(stack_ + kCandidate);
    place = {line_, 0.0f, z};
    return place;
  }
  int Opponent(int j) const { return At<int32_t>(list_ + uint64_t((side_ ^ 1) * 11 + j) * 8); }
  bool IsGoalkeeper(int man) { return Ask<bool>(pes_fn_140A638C0, match_, uint32_t(man)); }
  bool StandsInTheWay(int man, float within_m) {
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man)) + kMotionPosition;
    At<uint32_t>(stack_ + kOutB) = 0;
    return Ask<int32_t>(pes_fn_140A907C0, stack_ + kOutA, stack_ + kOutB, motion_ + kMotionPosition, stack_ + kCandidate, his, within_m) > 0;
  }
  float BearingFromAim(const Vec& place) {
    constexpr float kTurn = 6.28318548f, kDegrees = 57.2957764f;
    float radians = Ask<float>(pes_fn_140A92D40, place.x - AimX(), place.z - AimZ());
    if (0.0f > radians) radians += kTurn;
    return radians * kDegrees;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }

  PesState& s_;
  const uint64_t match_, stack_;
  const int man_, side_;
  uint64_t team_ = 0, motion_ = 0, aim_ = 0, list_ = 0, ranks_ = 0;
  float half_width_ = 0, line_ = 0, heading_ = 0;
};

// (the match, the man, where to answer the place) -> whether one was taken
void TakeAStripPastTheLine(PesState& s) {
  const uint64_t entry = s.gpr[RSP], found = s.gpr[R8];
  Runner he(s, s.gpr[RCX], int32_t(s.gpr[RDX]), entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const bool taken = pes::zone_past_line::TakesAStrip(he, At<Vec>(found));
  s.gpr[RSP] = entry;
  s.gpr[RAX] = taken;
}

}  // namespace

PES_REPLACE_ANSWERS(1406966A0, TakeAStripPastTheLine, 1, {s.gpr[R8], 12})
