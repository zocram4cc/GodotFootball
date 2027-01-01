// Where the ball is to come, in PES's memory: stands for the translated 0x14063FDC0.
#include <cstdint>
#include <cmath>
#include <cstdlib>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "ball_to_come.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A48910) X(140A6E340) X(141E532E0) X(140A57800) X(140A8F7C0) X(140A3E190)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::ball_to_come;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kTeamsTeam = 0x18, kTeamsDone = 0xE0, kTeamHolder = 0x2483C, kTeamPlace = 0x2482C;
constexpr uint64_t kStateKind = 1, kStateLeft = 0x1A, kStateAim = 0x11C, kDeedFrame = 0x10, kMatchFrame = 0x1198, kBallForecast = 0x27A0;
constexpr uint64_t kFrame = 8 + 48;

class Reader {
 public:
  Reader(PesState& s, uint64_t teams) : s_(s), teams_(teams) {}
  uint32_t Holder() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  uint32_t TeamsHolder() const { return At<uint32_t>(Team() + kTeamHolder); }
  int StateKind(uint32_t man) {
    state_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), man);
    return At<int8_t>(state_ + kStateKind);
  }
  bool IsAKickingKind(int kind) { return CallFromPesFrame<bool>(s_, pes_fn_140A6E340, kind); }
  uint32_t StateLeft() const { return At<uint16_t>(state_ + kStateLeft); }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  carrier::Vec3 AheadOfTheBall(float metres) {
    const uint64_t ball = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    carrier::Vec3 spot = At<carrier::Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball));
    CallFromPesFrame(s_, pes_fn_140A8F7C0, carrier::AddressOf(spot), state_ + kStateAim, metres);
    return spot;
  }
  void LookUpTheLastDeed() { deed_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsDone), 0); }
  int DeedKind() const { return At<int32_t>(deed_); }
  int FramesSinceTheDeed() const {
    const uint64_t match = At<uint64_t>(carrier::Main() + carrier::kMainMatch);
    const float since = float(int32_t(At<uint32_t>(match + kMatchFrame) - At<uint32_t>(deed_ + kDeedFrame)));
    return int32_t(uint32_t(int64_t(std::fabs(since))));
  }
  carrier::Vec3 WhereTheBallGoes() const {
    return At<carrier::Vec3>(At<uint64_t>(carrier::Main() + carrier::kMainBall) + kBallForecast);
  }
  carrier::Vec3 TheTeamsPlace() const { return At<carrier::Vec3>(Team() + kTeamPlace); }

 private:
  uint64_t Team() const { return At<uint64_t>(teams_ + kTeamsTeam); }

  PesState& s_;
  uint64_t teams_, state_ = 0, deed_ = 0;
};

// (room for the place, the teams); answers the room
void SayWhereTheBallIsToCome(PesState& s) {
  const uint64_t out = s.gpr[RCX], teams = s.gpr[RDX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Reader he(s, teams);
  At<carrier::Vec3>(out) = WhereTheBallIsToCome(he, Numbers{});
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(14063FDC0, SayWhereTheBallIsToCome, 8, {s.gpr[RCX], 12})
