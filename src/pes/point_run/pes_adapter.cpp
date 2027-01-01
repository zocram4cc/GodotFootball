// Between PES's match and point_run.hpp: (the match's AI, the man, the point) -> whether.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "point_run.hpp"

#define PES_FUNCTIONS(X) X(1405969B0) X(140A4C720) X(140439EF0) X(14043A0A0) X(140A4C9A0) X(1406749C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::point_run::Vec3;
using pes::touch::AddressOf;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x80, kPointAt = 0x40;

class Memory : public pes::point_run::Match {
 public:
  Memory(PesState& s, uint64_t teams, uint32_t man)
      : s_(s), teams_(teams), man_(man), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)), side_(man >= 11 && man < 22) {}

  uint32_t SidesManOnTheBall() override { return Ask<uint32_t>(pes_fn_1405969B0, teams_, side_); }
  float Facing(uint32_t player) override { return MotionOf(player).facing; }
  Vec3 Position(uint32_t player) override { return MotionOf(player).at; }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  float Heading() override { return At<float>(pes::touch::TeamOf(s_, side_) + pes::touch::kTeamHeading); }
  bool IsPast(float of, float than, float margin) override {
    const uint8_t forward = At<uint8_t>(pes::touch::TeamOf(s_, side_) + pes::touch::kTeamForward);
    return Ask(pes_fn_140A4C720, of, than, forward, margin);
  }
  float BearingBetween(uint32_t from, uint32_t to) override {
    const uint64_t a = AddressOf(MotionOf(from).at);
    return Ask<float>(pes_fn_140439EF0, a, AddressOf(MotionOf(to).at));
  }
  float BearingFromBall(const Vec3& to) override {
    At<Vec3>(Slot(kPointAt)) = to;
    return Ask<float>(pes_fn_140439EF0, analysis_ + pes::touch::kAnalysisBall, Slot(kPointAt));
  }
  float Turn(float from, float to) override { return Ask<float>(pes_fn_14043A0A0, from, to); }
  bool IsBeyond(float margin) override { return Ask(pes_fn_140A4C9A0, teams_, man_, margin); }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }
  const pes::touch::Motion& MotionOf(uint32_t player) { return pes::touch::MotionOf(s_, player); }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const uint64_t analysis_;
  const int side_;
};

void PointIsOn(PesState& s) {
  const uint64_t teams = s.gpr[RCX], point = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const Vec3 at = At<Vec3>(point);
  s.gpr[RSP] = entry - kFrame;
  Memory match(s, teams, man);
  const bool on = pes::point_run::PointIsOn(match, man, at);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = on;
}

}  // namespace

PES_REPLACE_ANSWERS(1406749C0, PointIsOn, 1)
