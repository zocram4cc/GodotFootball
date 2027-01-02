// Between PES's match and move_path.hpp: (answer, the match's AI, the man, the move, the wanted course) -> the answer, a count and the points.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "move_clear.hpp"
#include "move_path.hpp"

#define PES_FUNCTIONS(X) X(140A63F80) X(140A6CBD0) X(14046F230) X(14063D8E0) X(14063DA00) X(140A57800) X(140A8F860) X(140A8F7C0) X(140470D60) X(14063D3C0) X(14212E970) X(140A489F0) X(140477130) X(140A58320) X(141E532D0) X(140458740) X(14043A0A0) X(140A4DDC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::move_path::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrame = 0x100, kVectorAt = 0x30, kAngleAt = 0x40, kPlaceAt = 0x50, kLegAt = 0x60, kCourseAt = 0x70;
constexpr uint64_t kEventWhat = 0x38, kEventEnd = 0x50, kEventVelocity = 0x56, kFifthArgument = 0x28;
constexpr int kRows = 20;
constexpr uint64_t kRowLeast = 0x14, kRowSpeed = 0x18, kRowTurn = 0x20, kRowSecond = 0x2C;

struct Answer {
  int32_t count;
  Vec3 points[2];
};

class Memory : public pes::move_path::Match {
 public:
  Memory(PesState& s, uint64_t teams, uint32_t man) : s_(s), teams_(teams), man_(man), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  bool BallIsOnItsWay() override { return Ask(pes_fn_140A63F80, teams_, man_, uint8_t{0}); }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  int TouchKind() override { return At<int32_t>(Touch()); }
  int TouchWhat() override { return At<int32_t>(Touch() + kEventWhat); }
  Vec3 TouchVelocity() override { return Read(kEventVelocity); }
  float AngleOf(const Vec3& v) override {
    At<Vec3>(Slot(kVectorAt)) = v;
    return At<float>(Ask<uint64_t>(pes_fn_14046F230, Slot(kVectorAt), Slot(kAngleAt)));
  }
  Vec3 TouchEnd() override { return Read(kEventEnd); }
  float HisFacing() override { return pes::touch::MotionOf(s_, man_).facing; }
  pes::move_path::Row RowFor(int what, int table, float turn) override {
    int index = Ask<int32_t>(pes_fn_14063D8E0, what, table);
    if (index >= kRows) index = 0;
    const uint64_t row = Ask<uint64_t>(pes_fn_14063DA00, index, turn);
    return {At<float>(row + kRowLeast), At<float>(row + kRowSpeed), At<float>(row + kRowTurn), At<float>(row + kRowSecond)};
  }
  float FromBall(const Vec3& place) override {
    const uint64_t now = Ask<uint64_t>(pes_fn_140A57800, At<uint64_t>(Main() + pes::touch::kMainBall));
    At<Vec3>(Slot(kPlaceAt)) = place;
    return Ask<float>(pes_fn_140A8F860, Slot(kPlaceAt), now);
  }
  Vec3 Along(float angle, float metres) override {
    At<float>(Slot(kCourseAt)) = angle;
    At<Vec3>(Slot(kLegAt)) = {0, 0, 0};
    Ask<void>(pes_fn_140A8F7C0, Slot(kLegAt), Slot(kCourseAt), metres);
    return At<Vec3>(Slot(kLegAt));
  }
  float Between(float course, float wanted, float turn) override {
    At<float>(Slot(kCourseAt)) = course;
    const uint64_t slot = Slot(kFrame + kFifthArgument);  // PES answers into its caller's fifth argument slot
    At<float>(slot) = wanted;
    return At<float>(Ask<uint64_t>(pes_fn_140470D60, Slot(kCourseAt), slot, turn));
  }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }
  uint64_t Touch() { return AddressOf(pes::touch::EventBack(s_, teams_, 0)); }
  Vec3 Read(uint64_t of_the_touch) {
    Ask<void>(pes_fn_140A6CBD0, Touch() + of_the_touch, Slot(kVectorAt));
    return At<Vec3>(Slot(kVectorAt));
  }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const uint64_t analysis_;
};

void MovePath(PesState& s) {
  const uint64_t answer = s.gpr[RCX], teams = s.gpr[RDX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R8]), move = uint32_t(s.gpr[R9]);
  const float wanted = At<float>(entry + kFifthArgument);
  Answer& out = At<Answer>(answer);
  out = {};
  s.gpr[RSP] = entry - kFrame;
  Memory match(s, teams, man);
  const pes::move_path::Path path = pes::move_path::MovePath(match, move, wanted);
  s.gpr[RSP] = entry;
  out = {2, {path.first, path.second}};
  s.gpr[RAX] = answer;
}

// The asker's record of 0x14212E970.
constexpr uint64_t kAskerMan = 0x00, kAskerTeams = 0x08, kAskerPlan = 0x20, kManSide = 0x08, kPlanTicks = 0x3C, kPlanAnyTime = 0x6C;
constexpr uint64_t kClearFrame = 0x100, kAnswerAt = 0x30, kOneAt = 0x60, kOtherAt = 0x70;

class Room : public pes::move_path::Clear {
 public:
  Room(PesState& s, uint64_t asker)
      : s_(s), asker_(asker), man_(At<uint32_t>(At<uint64_t>(asker + kAskerMan))), match_(pes::touch::Match()) {}

  float HisSpeed() override { return Ask<float>(pes_fn_140477130, AddressOf(Motion(man_))); }
  int StateRank() override { return Ask<int32_t>(pes_fn_140A58320, pes::touch::InfoOf(s_, man_)); }
  float HisCourse() override {
    const pes::touch::Motion& motion = Motion(man_);
    return Ask<float>(pes_fn_140458740, AddressOf(motion), 0.6944444179534912f / FramesPerSecond());
  }
  float Turn(float from, float to) override { return Ask<float>(pes_fn_14043A0A0, from, to); }
  bool NeedNotBeSoon() override { return At<uint8_t>(Plan() + kPlanAnyTime) != 0; }
  uint32_t TicksAhead() override { return At<uint32_t>(Plan() + kPlanTicks); }
  float FramesPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  pes::move_path::Path PathOfMoveSix(float course) override {
    Ask<void>(pes_fn_14063D3C0, Slot(kAnswerAt), At<uint64_t>(asker_ + kAskerTeams), man_, uint32_t{6}, course);
    const Answer& answer = At<Answer>(Slot(kAnswerAt));
    return {answer.points[0], answer.points[1]};
  }
  float Distance(const Vec3& a, const Vec3& b) override {
    At<Vec3>(Slot(kOneAt)) = a;
    At<Vec3>(Slot(kOtherAt)) = b;
    return Ask<float>(pes_fn_140A8F860, Slot(kOneAt), Slot(kOtherAt));
  }
  float RoomFrom(const Vec3& place, float course) override {
    At<Vec3>(Slot(kOneAt)) = place;
    return Ask<float>(pes_fn_140A4DDC0, At<uint64_t>(asker_ + kAskerTeams), Slot(kOneAt), course);
  }
  uint32_t OtherSideBase() override { return At<uint32_t>(At<uint64_t>(asker_ + kAskerMan) + kManSide) == 0 ? 11 : 0; }
  bool IsOnThePitch(uint32_t player) override { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) != 0); }
  Vec3 PlaceIn(uint32_t player, uint32_t ticks) override {
    const pes::touch::Motion& m = Motion(player);
    const float t = float(ticks);
    return {t * m.moves.x + m.at.x, t * m.moves.y + m.at.y, t * m.moves.z + m.at.z};
  }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }
  uint64_t Plan() { return At<uint64_t>(asker_ + kAskerPlan); }
  const pes::touch::Motion& Motion(uint32_t player) { return pes::touch::MotionOf(s_, player); }

  PesState& s_;
  const uint64_t asker_;
  const uint32_t man_;
  const uint64_t match_;
};

void MoveSixIsClear(PesState& s) {
  const uint64_t asker = s.gpr[RCX], entry = s.gpr[RSP];
  const float course = s.x_f32(1);
  const uint32_t left_out = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kClearFrame;
  Room match(s, asker);
  const bool clear = pes::move_path::MoveSixIsClear(match, course, left_out);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = clear;
}

}  // namespace

PES_REPLACE_ANSWERS(14063D3C0, MovePath, 8, {s.gpr[RCX], 0x1C}, {s.gpr[RSP] + kFifthArgument, 4})
PES_REPLACE_ANSWERS(14212E970, MoveSixIsClear, 1)
