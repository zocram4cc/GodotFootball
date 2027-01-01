// The first tick of the ball's flight at which this man can get to it by the goal line (0x140590C90). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A57650) X(141E532D0) X(14058EEE0) X(140A48A10) X(140A57800) X(141E532E0) X(140591210) X(1406B3C50) X(140581B70) X(1405082A0) X(140A6CF70) \
  X(1406B4580) X(140A92D40) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::goal_line_reach::kNumbers;
using pes::shape::AddressOf;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainBall = 0x40, kContextMatchAi = 0x38, kContextActions = 0x40;
constexpr uint64_t kPitchGoalLine = 0x00, kPitchUnknown0C = 0x0C;  // OPEN the second
constexpr uint64_t kBodyFacing = 0x554, kBodyPosition = 0x55C, kBodyVelocity = 0x574;
constexpr uint32_t kActionOfKind = 56, kActionOtherwise = 58;  // OPEN: what 0x1406B4580 is asked about
constexpr uint64_t kFrame = 0x2F8;

// Records of PES's, of which only these places are read or written here.
constexpr uint64_t kFoundUnknown00 = 0x00, kFoundUnknown04 = 0x04, kFoundUnknown18 = 0x18, kFoundMotion = 0x3C;
constexpr uint64_t kAskedBall = 0x44, kAskedMine = 0x50, kAskedVelocity = 0x5C, kAskedFacing = 0x68, kAskedUnknown6C = 0x6C, kAskedTick = 0x6E;
constexpr int32_t kMotionFirst = 1617, kMotionLast = 1620;  // OPEN: four motions that flag only with the ball on his side

class Search {
 public:
  Search(PesState& s, uint64_t context, uint32_t player, float ahead, uint8_t kind) : s_(s), context_(context), player_(player), ahead_(ahead), kind_(kind) {}

  bool Find(uint64_t out_tick, uint64_t out_flag) {
    const uint64_t match_ai = At<uint64_t>(context_ + kContextMatchAi), ball = At<uint64_t>(Main() + kMainBall);
    if (kind_ != 0) {
      const float speed = Ask<float>(pes_fn_140A57650, ball, 0);
      const float rate = Ask<float>(pes_fn_141E532D0);
      if (!(rate * 60.0f * 60.0f / 1000.0f * speed <= kNumbers.too_fast_kmh)) return false;
    }
    alignas(16) uint8_t target[0x10] = {}, found[0x70] = {}, asked[0x150] = {};
    Ask(pes_fn_14058EEE0, AddressOf(target), match_ai, player_, AddressOf(ahead_), 0);
    const uint64_t me = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    const uint64_t mine = me + kBodyPosition, pitch = At<uint64_t>(Main() + kPitch);
    const uint64_t landing = Ask<uint64_t>(pes_fn_140A57800, ball);
    const float end = pes::goal_line_reach::Sign(At<float>(landing));
    const float middle_y = At<float>(pitch + kPitchUnknown0C) * 0.5f, line_x = end * At<float>(pitch + kPitchGoalLine);
    float reach = kNumbers.reach_other_m;
    int32_t ticks = kNumbers.ticks_other;
    if (kind_ != 0) {
      reach = kNumbers.reach_kind_m;
      ticks = int32_t(Ask<uint32_t>(pes_fn_141E532E0) * 24u / 48u);
    }
    uint32_t slot = player_;
    const bool special = Ask<bool>(pes_fn_140591210, match_ai, AddressOf(slot));
    Ask(pes_fn_1406B3C50, reinterpret_cast<uint64_t>(found));
    Ask(pes_fn_140581B70, reinterpret_cast<uint64_t>(asked));
    const uint64_t asks = reinterpret_cast<uint64_t>(asked), answer = reinterpret_cast<uint64_t>(found);

    for (int32_t tick = Ask<uint8_t>(pes_fn_1405082A0); tick < ticks; ++tick) {
      At<uint8_t>(out_flag) = 0;
      bool flagged = false;
      const uint64_t at = Ask<uint64_t>(pes_fn_140A6CF70, ball, tick);
      if (kind_ != 0 && std::fabs(At<float>(at)) > At<float>(At<uint64_t>(Main() + kPitch) + kPitchGoalLine) - kNumbers.by_end_line_m) break;

      if (special && Works(asks, answer, ball, me, mine, at, tick)) {
        const int32_t motion = At<int32_t>(answer + kFoundMotion);
        if (motion < kMotionFirst || motion > kMotionLast || !pes::goal_line_reach::Across(At<float>(mine + 8), At<float>(at + 8))) {
          flagged = true;
          At<uint8_t>(out_flag) = 1;
        }
      }

      const float to_ball = Angle(At<float>(at + 4), At<float>(at + 8), middle_y, At<float>(mine + 8));
      const float to_target = Angle(At<float>(AddressOf(target) + 4), At<float>(AddressOf(target) + 8), middle_y, 0.0f);
      if (kNumbers.on_line_m < std::fabs(At<float>(at) - line_x)) continue;
      if (!(kNumbers.turned_deg > std::fabs(Ask<float>(pes_fn_14043A0A0, to_target, to_ball))) && !flagged) continue;
      if (special && At<int32_t>(answer + kFoundMotion) == kMotionLast) continue;
      const float dz = At<float>(mine + 8) - At<float>(at + 8), dy = At<float>(mine + 4) - At<float>(at + 4);
      const bool beside = !(kNumbers.beside_m < std::fabs(dz));
      if (!(reach * reach > dy * dy + dz * dz)) continue;
      if (beside) {
        if (!special) continue;
        At<uint8_t>(out_flag) = 1;
      }
      At<int32_t>(out_tick) = tick;
      return true;
    }
    return false;
  }

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  // The angle, 0 to 360, from (y0, z0) to (y, z); 0 for the same place.
  float Angle(float y, float z, float y0, float z0) {
    if (y == y0 && z == z0) return 0.0f;
    float a = Ask<float>(pes_fn_140A92D40, z - z0, y - y0);
    if (0.0f > a) a += 6.2831855f;
    return a * 57.295776f;
  }
  // Ask PES whether his action can take the ball at this tick.
  bool Works(uint64_t asks, uint64_t answer, uint64_t ball, uint64_t me, uint64_t mine, uint64_t at, int32_t tick) {
    At<Vec3>(asks + kAskedBall) = At<Vec3>(at);
    At<uint16_t>(asks + kAskedTick) = uint16_t(tick);
    At<Vec3>(asks + kAskedMine) = At<Vec3>(mine);
    At<uint32_t>(asks + kAskedFacing) = At<uint32_t>(me + kBodyFacing);
    At<Vec3>(asks + kAskedVelocity) = At<Vec3>(me + kBodyVelocity);
    At<uint16_t>(asks + kAskedUnknown6C) = 0;
    const uint64_t actions = At<uint64_t>(context_ + kContextActions);
    if (kind_ != 0) {
      if (!Ask<bool>(pes_fn_1406B4580, actions, kActionOfKind, ball, asks, answer)) return false;
    } else if (!Ask<bool>(pes_fn_1406B4580, actions, kActionOtherwise, ball, asks, answer)) {
      if (At<uint32_t>(answer + kFoundUnknown00) != 0 || At<int32_t>(answer + kFoundUnknown04) <= 0) return false;
    }
    return !(At<int16_t>(answer + kFoundUnknown18) > 0);
  }

  PesState& s_;
  const uint64_t context_;
  const uint32_t player_;
  float ahead_;
  const uint8_t kind_;
};

// (context, player, float for 0x14058EEE0, tick out, flag out, kind)
void ReachByTheLine(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], context = s.gpr[RCX], out_tick = s.gpr[R9];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const float ahead = s.x_f32(2);
  const uint64_t out_flag = At<uint64_t>(rsp + 0x28);
  const uint8_t kind = At<uint8_t>(rsp + 0x30);
  s.gpr[RSP] = rsp - kFrame;
  const bool found = Search(s, context, player, ahead, kind).Find(out_tick, out_flag);
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(140590C90, ReachByTheLine, 1, {s.gpr[R9], 4}, {At<uint64_t>(s.gpr[RSP] + 0x28), 1})
