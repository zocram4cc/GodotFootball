// Between PES's match and ruled_out.hpp: 0x14066DAD0 (match AI, the man, a point, a flag, on the stack a second flag) answers a byte.
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "ruled_out.hpp"

#define PES_FUNCTIONS(X) \
  X(1405969B0) X(1405A0D20) X(140439EF0) X(14043A0A0) X(140507740) X(140A3E840) X(140A48A10) X(140A48A30) X(140A4C720) X(140A4C9A0) X(140A4E250) X(140A4E720) X(140A62D90) X(140A76240) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::run_ruled_out;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's
constexpr uint64_t kAiAnalysis = 0x18, kAiEvents = 0xE0;
constexpr uint64_t kSpot = 0x2482C, kSideForward = 0x44, kSideMarks = 0x8828, kSideHeading = 0x250, kSideDirection = 0x254;
constexpr uint64_t kSideForbids = 0xB6E0, kMotionHeading = 0x554, kFieldBox = 0x14, kFieldDeep = 0x18, kFieldWide = 0x1C;

class Runner {
 public:
  explicit Runner(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), ai_(s.gpr[RCX]), point_(s.gpr[R8]), man_(uint32_t(s.gpr[RDX])), forced_(uint8_t(s.gpr[R9]) != 0),
        late_(At<uint8_t>(entry_ + 0x28) != 0) {
    s_.gpr[RSP] = entry_ - kFrame;
  }
  ~Runner() { s_.gpr[RSP] = entry_; }

  bool IsMarkedAsSuch() {
    if (Ask<int32_t>(pes_fn_140A62D90, ai_, man_, 0) != kNumbers.situation_972) return false;
    const uint32_t mate = man_ <= 21 ? man_ % kTeamSize : 0;
    return At<int32_t>(Side140(Side()) + kSideMarks + mate * 8) == kNumbers.mark_2;
  }
  bool IsForced() const { return forced_; }
  bool DoesTheSideForbid() { return At<uint8_t>(Side140(Side()) + kSideForbids) != 0; }
  bool IsHeldByTheAi() { return Ask<bool>(pes_fn_1405A0D20, ai_, man_); }
  bool FindsTheMate() {
    mate_ = Ask<uint32_t>(pes_fn_1405969B0, ai_, Side());
    return mate_ <= 21;
  }

  void LookAtTheSpot() {
    spot_ = At<uint64_t>(ai_ + kAiAnalysis) + kSpot;
    his_ = Motion(man_) + kMotionPosition;
    box_ = Field(kFieldBox);
    heading_ = At<float>(Side140(Side()) + kSideHeading);
  }
  float HisX() const { return At<float>(his_); }
  float HisZ() const { return At<float>(his_ + 8); }
  float SpotX() const { return At<float>(spot_); }
  float SpotZ() const { return At<float>(spot_ + 8); }
  float BoxWidth() const { return box_; }
  float AttackHeading() const { return heading_; }
  float FieldDeep() const { return Field(kFieldDeep); }
  float FieldWide() const { return Field(kFieldWide); }
  float AngleFromTheSpot() { return Ask<float>(pes_fn_140439EF0, spot_, his_); }
  void KeepAngleFromTheSpot() { way_ = AngleFromTheSpot(); }
  float KeptAngle() const { return way_; }
  float Turn(float a, float b) { return Ask<float>(pes_fn_14043A0A0, a, b); }
  void LookUpTheDirection() { direction_ = At<int8_t>(Side140(Side()) + kSideDirection); }
  float Direction() const { return float(direction_); }
  bool IsAhead(float line, float x, float margin) { return Ask<bool>(pes_fn_140A4C720, line, x, uint32_t(uint8_t(direction_)), margin); }
  bool IsClearAhead(float margin) { return Ask<bool>(pes_fn_140A4C9A0, ai_, man_, margin); }

  void LookUpTheMate() { mate_motion_ = Motion(mate_); }
  float MatesHeading() const { return At<float>(mate_motion_ + kMotionHeading); }
  void LookUpWhereTheMateGoes() { goal_ = Ask<uint64_t>(pes_fn_140A76240, mate_motion_); }
  float MateToGoSquared() const {
    const float x = At<float>(mate_motion_ + kMotionPosition) - At<float>(goal_);
    const float z = At<float>(mate_motion_ + kMotionPosition + 8) - At<float>(goal_ + 8);
    return z * z + x * x;
  }
  float AngleMateGoes() { return Ask<float>(pes_fn_140439EF0, mate_motion_ + kMotionPosition, goal_); }

  uint32_t MeasureEventAge() {
    age_ = Ask<uint32_t>(pes_fn_140A3E840, At<uint64_t>(ai_ + kAiEvents), 0);
    return age_;
  }
  uint32_t EventAge() const { return age_; }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  bool SeesRoom() {
    return Ask<bool>(pes_fn_140A4E720, ai_, mate_, heading_, kNumbers.look_wide, kNumbers.look_far, 0, 1, 0.f);
  }
  bool IsLate() const { return late_; }
  bool Asks14A4E250(float within) { return Ask<bool>(pes_fn_140A4E250, ai_, man_, within, 0); }
  float FromThePoint() const {
    const float z = At<float>(his_ + 8) - At<float>(point_ + 8), x = At<float>(his_) - At<float>(point_);
    return std::sqrt(z * z + x * x);
  }
  void ListTheOpponents() {
    const uint64_t analysis = At<uint64_t>(ai_ + kAiAnalysis);
    other_ = Side() < 2 ? Side() ^ 1 : 0;
    line_ = At<float>(analysis + kSideForward + other_ * 20);
    list_ = Ask<uint64_t>(pes_fn_140507740, analysis, man_);
  }
  // The list holds both sides' men, eight bytes each; the other side's eleven.
  bool IsAnOpponent(int k) {
    const uint32_t other = Side() < 2 ? Side() ^ 1 : 0;
    const uint64_t entry = other < 2 ? list_ + (other * kTeamSize + k) * 8 : list_;
    opponent_ = At<uint32_t>(entry);
    return opponent_ <= 21;
  }
  bool IsOpponentAhead(float margin) {
    opponent_motion_ = Motion(opponent_);
    return IsAhead(line_, At<float>(opponent_motion_ + kMotionPosition), margin);
  }
  float OpponentToPointSquared() const {
    const float z = At<float>(point_ + 8) - At<float>(opponent_motion_ + kMotionPosition + 8);
    const float x = At<float>(point_) - At<float>(opponent_motion_ + kMotionPosition);
    return z * z + x * x;
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint32_t Side() const { return man_ >= kTeamSize && man_ < kPlayers; }
  uint64_t Side140(uint32_t side) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side); }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  static float Field(uint64_t at) { return At<float>(At<uint64_t>(Main() + kMainField) + at); }

  PesState& s_;
  const uint64_t entry_, ai_, point_;
  const uint32_t man_;
  const bool forced_, late_;
  uint32_t mate_ = 0, age_ = 0, other_ = 0, opponent_ = 0;
  uint64_t spot_ = 0, his_ = 0, mate_motion_ = 0, goal_ = 0, list_ = 0, opponent_motion_ = 0;
  float box_ = 0, heading_ = 0, way_ = 0, line_ = 0;
  int8_t direction_ = 0;
};

void RunRuledOutReplaced(PesState& s) {
  bool out;
  {
    Runner he(s);
    out = IsRuledOut(he);
  }
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14066DAD0, RunRuledOutReplaced, 1)
