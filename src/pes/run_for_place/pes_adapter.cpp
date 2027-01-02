// Between PES's match and run.hpp. 0x1405AB380: (teams, man, place, mask) -> whether; the mate's bit is set in the mask.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "run.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A63020) X(140A48A30) X(140A48A10) X(140439EF0) X(14043A0A0) X(140A4C9A0) X(140A4C720) X(140A401C0) X(141E532D0) X(140A489F0) X(140A580A0) \
  X(140A48910) X(1405A7FE0) X(14044E020) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::run_for_place::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kBelow = 0x158;  // six registers and 0x128 bytes
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kMainMatch = 0x270, kMainPitch = 0x2AA8, kPitchHalfWidth = 0x14,
                   kOnPitch = 0x1748, kClock = 0x1198, kTeamHeading = 0x250, kTeamForward = 0x254, kTeamStates = 0xA2A0,
                   kRunRecords = 0xA2CC, kRunRecordBytes = 0x34, kTeamReach = 0xC060, kBody = 0x55C, kBodyHeading = 0x554,
                   kRecordTouch = 0x14A8;

class Match final : public pes::run_for_place::Match {
 public:
  Match(PesState& s, uint64_t teams, int side)
      : s_(s), teams_(teams), match_(At<uint64_t>(Main() + kMainMatch)), side_(side) {}
  uint32_t Passer() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A63020, teams_, side_); }
  int8_t Forward() override {
    team_ = Side();
    clock_ = At<uint32_t>(match_ + kClock);
    return At<int8_t>(team_ + kTeamForward);
  }
  bool PasserFaces(uint32_t passer, const Vec3& place, float cone) override {
    const uint64_t body = Body(passer);
    const float heading = At<float>(body + kBodyHeading);
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439EF0, body + kBody, AddressOf(place));
    const float off = CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading, bearing);
    return !(std::fabs(off) > cone);
  }
  bool ManPast(uint32_t man, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, teams_, man, slack); }
  bool Past(float a, float b, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(team_ + kTeamForward), slack);
  }
  Vec3 Position(uint32_t man) override { return At<Vec3>(Body(man) + kBody); }
  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kOnPitch + man) != 0); }
  int32_t RunOf(int k) override { return At<int32_t>(team_ + kTeamStates + 4 * k); }
  uint32_t RunTicks(int k) override {
    const uint64_t part = CallFromPesFrame<uint64_t>(s_, pes_fn_140A401C0, team_ + kRunRecords + kRunRecordBytes * k, 0);
    return At<uint32_t>(part + 8) - At<uint32_t>(part + 4);
  }
  float TicksPerSecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  uint8_t Record(uint32_t man) override { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A580A0, Player(man)); }
  bool Excluded(uint32_t man) override {
    return (At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man) + 8) >> 3 & 1) != 0;
  }
  uint32_t SinceTouch(uint32_t man) override {
    const uint64_t record = Player(man);
    return clock_ - At<uint32_t>(record + kRecordTouch);
  }
  bool Busy(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A7FE0, teams_, man, uint8_t{1}); }
  float Reach(uint32_t man) override { return CallFromPesFrame<float>(s_, pes_fn_14044E020, team_ + kTeamReach, man); }
  bool ViewFrom(uint32_t man, float cone, float reach) override {
    const float heading = At<float>(Side() + kTeamHeading);
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, teams_, man, heading, cone, reach, uint8_t{0}, uint8_t{0}, 0.0f);
  }

 private:
  uint64_t Side() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Player(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man); }
  PesState& s_;
  const uint64_t teams_, match_;
  const int side_;
  uint64_t team_ = 0;
  uint32_t clock_ = 0;
};

void WhoRunsFor(PesState& s) {
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R8], mask = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  s.gpr[RSP] -= kBelow;
  pes::run_for_place::Scene scene;
  scene.ball = At<Vec3>(At<uint64_t>(teams + kAnalysisOfMatchAi) + kAnalysisBall);
  scene.half_width = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchHalfWidth);
  Match match(s, teams, side);
  const int k = pes::run_for_place::WhoRunsFor(match, scene, man, At<const Vec3>(place));
  if (k >= 0) At<uint32_t>(mask) |= 1u << (k & 31);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = k >= 0;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AB380, WhoRunsFor, 1, {s.gpr[R9], 4})
