// 0x140A4D660 (rcx the match's AI) -> the kind of the latest ball event as it counts now: kind 5 turns into 13 once the ball has slowed, or once a
// high ball toward their half of the field has run long enough to be anybody's. UNPROVEN: not built, not compared.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A3E190) X(140A57720) X(1415A1780) X(141E532D0) X(140A62EA0) X(140A48A30) X(140A6CF50) X(140A6CF30) X(140A6CF10) X(140A57450)          \
  X(14042D470)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kEventsOfMatchAi = 0xE0, kEventMan = 0x04, kEventFrame = 0x10, kEventFlags = 0x38, kMainBall = 0x40, kMainMatch = 0x270,
                   kMainPitch = 0x2AA8, kMatchFrame = 0x1198, kBallHeight = 0x04, kBallByte = 0x80 /* OPEN */, kTeamForward = 0x254,
                   kPitchLength = 0x00, kPitchWidth = 0x04, kPitchDeep = 0x20;
constexpr int32_t kKindFive = 5, kKindLoose = 13;
constexpr uint32_t kHeldBit = 9;  // OPEN
constexpr float kPerHour = 3.6f, kSlow_kmh = 25.0f, kHeld_kmh = 45.0f, kHigh_m = 1.5f;
constexpr uint64_t kStack = 0xA8;

class Ball {
 public:
  Ball(PesState& s, uint64_t matchAi) : s_(s), matchAi_(matchAi), events_(At<uint64_t>(matchAi + kEventsOfMatchAi)) {}

  int32_t Kind() {
    const uint64_t ball = At<uint64_t>(Main() + kMainBall), match = At<uint64_t>(Main() + kMainMatch), pitch = At<uint64_t>(Main() + kMainPitch);
    const int32_t kind = At<int32_t>(Event());
    if (kind != kKindFive) return kind;
    const float speed = GroundLength(Run(pes_fn_140A57720, ball)) * kPerHour;
    const int32_t now = At<int32_t>(match + kMatchFrame);
    const uint64_t latest = Event();
    const int32_t since = now - At<int32_t>(latest + kEventFrame);
    bool held = At<int32_t>(Event()) == kind;
    if (held) held = At<int32_t>(Event() + kEventFlags) >> kHeldBit & 1;
    if (!held) {
      const float rate = FrameRate();
      if (since > int32_t(rate * 0.5f) && kSlow_kmh > speed) return kKindLoose;
    }
    if (At<uint8_t>(ball + kBallByte)) {
      const float rate = FrameRate();
      if (since > int32_t(rate) && kHeld_kmh > speed) return kKindLoose;
    }
    if (!(At<float>(ball + kBallHeight) >= kHigh_m) || At<uint8_t>(ball + kBallByte)) return kind;
    return FarEnough(ball, match, pitch) ? kKindLoose : kind;
  }

 private:
  bool FarEnough(uint64_t ball, uint64_t match, uint64_t pitch) {
    const uint32_t who = Run<uint32_t>(pes_fn_140A62EA0, matchAi_, At<uint64_t>(Event() + kEventMan));
    const int side = who >= uint32_t(kTeamSize) && who < kPlayers;
    const uint64_t team = Run(pes_fn_140A48A30, Main(), side);
    const float goal = float(At<int8_t>(team + kTeamForward)) * At<float>(pitch + kPitchLength);
    const Vec3& land = At<Vec3>(Run(pes_fn_140A6CF50, ball, 0));
    const float z = 0.0f - land.z, x = goal - land.x;
    const float away = Run<float>(pes_fn_1415A1780, z * z + x * x);
    const float full = At<float>(pitch + kPitchLength) - At<float>(pitch + kPitchDeep);
    const float half = full * 0.5f;
    const uint64_t first = Run(pes_fn_140A6CF30, ball, 0);
    if (!(At<float>(pitch + kPitchLength) > std::fabs(At<float>(first)))) return false;
    const uint64_t second = Run(pes_fn_140A6CF30, ball, 0);
    if (!(At<float>(pitch + kPitchWidth) > std::fabs(At<float>(second + 8)))) return false;
    if (!(away > half)) return false;
    const float share = away >= full ? 0.0f : (away - full) / (half - full);
    const float rate = FrameRate();
    const int32_t now = At<int32_t>(match + kMatchFrame);
    const uint32_t wait = uint32_t(int64_t(rate * (share * 0.5f + 0.5f)));
    if (uint32_t(now - At<int32_t>(Event() + kEventFrame)) <= wait) return false;
    const int32_t step = Run<int32_t>(pes_fn_140A6CF10, ball, 0);
    float buffer[4] = {};
    const float length = GroundLength(Run(pes_fn_140A57450, ball, AddressOf(buffer), step));
    return kHeld_kmh > Run<float>(pes_fn_14042D470, length);
  }

  float GroundLength(uint64_t vector) {
    const Vec3& v = At<Vec3>(vector);
    return Run<float>(pes_fn_1415A1780, v.z * v.z + v.x * v.x);
  }
  uint64_t Event() { return Run(pes_fn_140A3E190, events_, 0); }
  float FrameRate() { return Run<float>(pes_fn_141E532D0); }
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t matchAi_, events_;
};

void EventKind(PesState& s) {
  const uint64_t matchAi = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kStack;
  s.gpr[RAX] = uint32_t(Ball(s, matchAi).Kind());
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4D660, EventKind, 4)
