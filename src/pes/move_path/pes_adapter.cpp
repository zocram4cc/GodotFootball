// Between PES's match and move_path.hpp: (answer, the match's AI, the man, the move, the wanted course) -> the answer, a count and the points.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "move_path.hpp"

#define PES_FUNCTIONS(X) X(140A63F80) X(140A6CBD0) X(14046F230) X(14063D8E0) X(14063DA00) X(140A57800) X(140A8F860) X(140A8F7C0) X(140470D60) X(14063D3C0)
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

constexpr uint64_t kFrame = 0x100, kVectorAt = 0x30, kAngleAt = 0x40, kPlaceAt = 0x50, kLegAt = 0x60, kCourseAt = 0x70, kWantedAt = 0x78;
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
    At<float>(Slot(kWantedAt)) = wanted;
    return At<float>(Ask<uint64_t>(pes_fn_140470D60, Slot(kCourseAt), Slot(kWantedAt), turn));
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

}  // namespace

PES_REPLACE_ANSWERS(14063D3C0, MovePath, 8)
