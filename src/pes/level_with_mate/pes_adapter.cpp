// Between PES's match and level.hpp (0x140615770).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "level.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A63020) X(140A48A10) X(140A53DA0) X(1404C8EA0) X(14043A0A0) X(140A4E720) X(140A4C9A0) X(140A62850) X(140A63950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x98;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kFieldBoxLine = 0x18;
constexpr uint64_t kAskerMatch = 0x00, kAskerTeam = 0x08, kAskerSide = 0x18, kMatchAnalysis = 0x18;
constexpr uint64_t kAnalysisList = 0x2470C, kAnalysisPlaces = 0x247BE;
constexpr uint64_t kTeamHeading = 0x250, kTeamDirection = 0x254, kTeamNotedZ = 0x48FC, kNotedBytes = 12;
constexpr uint64_t kMotionFacing = 0x554, kMotionPosition = 0x55C;

struct Vec {
  float x, y, z;
};

class Man {
 public:
  Man(PesState& s, uint64_t asker, int man) : s_(s), asker_(asker), match_(At<uint64_t>(asker + kAskerMatch)), man_(man) {}

  int Me() const { return man_; }
  int Mate() { return Ask<int32_t>(pes_fn_140A63020, match_, At<uint32_t>(asker_ + kAskerSide)); }
  float ListedFigure(int mate) const {
    const uint64_t analysis = At<uint64_t>(match_ + kMatchAnalysis);
    const uint32_t place = At<uint8_t>(analysis + kAnalysisPlaces + mate) + (mate >= 11 ? 11 : 0);
    return At<float>(analysis + kAnalysisList + uint64_t(place) * 8 + 4);
  }
  void LooksAtBoth(int mate) {
    const uint64_t team = At<uint64_t>(asker_ + kAskerTeam);
    forward_ = float(At<int8_t>(team + kTeamDirection));
    heading_ = At<float>(team + kTeamHeading);
    mine_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man_));
    his_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(mate));
  }
  float Forward() const { return forward_; }
  float MyX() const { return At<Vec>(mine_ + kMotionPosition).x; }
  float MyZ() const { return At<Vec>(mine_ + kMotionPosition).z; }
  float MateX() const { return At<Vec>(his_ + kMotionPosition).x; }
  float MateZ() const { return At<Vec>(his_ + kMotionPosition).z; }
  float BoxLine() const { return At<float>(At<uint64_t>(Players() + kPlayersField) + kFieldBoxLine); }
  bool SeesTheMate(const pes::level_with_mate::Numbers& n) {
    return Ask<bool>(pes_fn_140A53DA0, match_, uint64_t(int64_t(man_)), his_ + kMotionPosition, heading_, n.cone_deg, n.cone_reach_m, 0.0f);
  }
  float Figure(int from, int to) {
    return Ask<float>(pes_fn_1404C8EA0, At<uint64_t>(match_ + kMatchAnalysis), uint32_t(from), uint32_t(to));
  }
  float TurnedFromHeading() { return Ask<float>(pes_fn_14043A0A0, heading_, At<float>(his_ + kMotionFacing)); }
  bool IsSomethingInTheLane(int mate, const pes::level_with_mate::Numbers& n) {
    return Ask<bool>(pes_fn_140A4E720, match_, uint32_t(mate), heading_, n.lane_m, n.lane_width_m, 0u, 1u, 0.0f);
  }
  bool PassesTheMarginTest(float margin_m) { return Ask<bool>(pes_fn_140A4C9A0, match_, uint32_t(man_), margin_m); }
  int OtherMan() { return Ask<int32_t>(pes_fn_140A62850, match_, uint32_t(man_)); }
  bool AsksAboutTen(int ten) {
    return Ask<bool>(pes_fn_140A63950, match_, At<uint32_t>(asker_ + kAskerSide), uint32_t(ten), uint32_t(man_));
  }
  float NotedZ() const {
    const int place = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    return At<float>(At<uint64_t>(asker_ + kAskerTeam) + kTeamNotedZ + place * kNotedBytes);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }

  PesState& s_;
  const uint64_t asker_, match_;
  const int man_;
  uint64_t mine_ = 0, his_ = 0;
  float forward_ = 0, heading_ = 0;
};

// (the asker, the man) -> yes or no
void MayHeGoLevel(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], int32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const bool may = pes::level_with_mate::MayGoLevel(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140615770, MayHeGoLevel, 1)
