// Between PES's match and refused.hpp (0x1405912D0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "refused.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A48A10) X(140A48A30) X(140A6CF70) X(140A3E190) X(140A48910) X(141E532E0) X(140A489F0) X(14124DAD0) X(140A6D400) X(140A57650)          \
  X(14042D470) X(140477130)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's
// The further arguments, from the stack pointer at entry.
constexpr uint64_t kArgTick = 0x28, kArgKind = 0x30, kArgAirborne = 0x38, kArgLevel = 0x40, kArgPressed = 0x48;
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kPlayersMatch = 0x270, kPlayersField = 0x2AA8;
constexpr uint64_t kAskerMatch = 0x38, kMatchTeams = 0xE0, kStatePeriod = 0x1168, kBallState = 0x1C;
constexpr uint64_t kTeamPlaceFlags = 0x6A4, kMotionPosition = 0x55C, kBodyHeight = 0x31;

struct Vec {
  float x, y, z;
};

class Take {
 public:
  Take(PesState& s, uint64_t asker, int man, uint64_t place) : s_(s), asker_(asker), place_(place), man_(man) {}

  void LooksUp() {
    match_ = At<uint64_t>(asker_ + kAskerMatch);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(man_));
    his_ = At<Vec>(motion_ + kMotionPosition);
    const uint32_t side = man_ >= 11 && man_ < 22 ? 1 : 0;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Players(), side);
    const int in_team = uint32_t(man_) <= 21 ? man_ % 11 : 0;
    flag_ = At<uint32_t>(team + kTeamPlaceFlags + int64_t(in_team) * 4);
    ball_ = At<uint64_t>(Players() + kPlayersBall);
    field_ = At<uint64_t>(Players() + kPlayersField);
  }
  bool BallInPlayAt(int tick) {
    const uint64_t at = Ask<uint64_t>(pes_fn_140A6CF70, ball_, uint32_t(tick));
    return !(std::fabs(At<float>(at)) > At<float>(field_));
  }
  bool PeriodIs(uint32_t period) const { return At<uint32_t>(At<uint64_t>(Players() + kPlayersMatch) + kStatePeriod) == period; }
  bool BallStateIs(uint32_t state) {
    return At<uint32_t>(Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(match_ + kMatchTeams), 0u) + kBallState) == state;
  }
  void LooksAtHisClip() { Ask<void>(pes_fn_140A48910, Players(), uint32_t(man_)); }  // PES reads nothing of it
  uint32_t Rate() { return Ask<uint32_t>(pes_fn_141E532E0); }
  float PlaceX() const { return At<Vec>(place_).x; }
  float PlaceHeight() const { return At<Vec>(place_).y; }
  float PlaceZ() const { return At<Vec>(place_).z; }
  float HisX() const { return his_.x; }
  float HisZ() const { return his_.z; }
  float ReachHeight(int which, float full_cm) {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A489F0, Players(), uint32_t(man_));
    const uint64_t record = Ask<uint64_t>(pes_fn_14124DAD0, body);
    return Ask<float>(pes_fn_140A6D400, uint32_t(which), float(At<uint8_t>(record + kBodyHeight)) / full_cm);
  }
  float BallSpeed_kmh(int tick) {
    const float per_tick = Ask<float>(pes_fn_140A57650, At<uint64_t>(Players() + kPlayersBall), uint32_t(tick));
    return Ask<float>(pes_fn_14042D470, per_tick);
  }
  float HisSpeed() { return Ask<float>(pes_fn_140477130, motion_); }
  uint32_t Flag() const { return flag_; }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }

  PesState& s_;
  const uint64_t asker_, place_;
  const int man_;
  uint64_t match_ = 0, motion_ = 0, ball_ = 0, field_ = 0;
  Vec his_{};
  uint32_t flag_ = 0;
};

// (the asker, a count, the man, the place, the tick, the kind, airborne, the level, pressed) -> refused
void IsTheTakeRefused(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const pes::take_refused::Asked asked{s.x_f32(1),
                                       int32_t(s.gpr[R8]),
                                       At<int32_t>(entry + kArgTick),
                                       At<uint32_t>(entry + kArgKind),
                                       At<uint8_t>(entry + kArgAirborne),
                                       At<int32_t>(entry + kArgLevel),
                                       At<uint8_t>(entry + kArgPressed)};
  Take take(s, s.gpr[RCX], asked.man, s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const bool refused = pes::take_refused::IsRefused(take, asked);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = refused;
}

}  // namespace

PES_REPLACE_ANSWERS(1405912D0, IsTheTakeRefused, 1)
