// Between PES's match and rules.hpp (0x140584480). Fourteen arguments; true ends the caller's search over the ball's frames (INF). The answers go
// through the pointers: `now` (rcx), `held_back` (rdx), the record of the frame (r9), and on the stack the counter and the waiting flag.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A6CF70) X(140A57650) X(1406B4580) X(140A57450) X(14046F230) X(14043A0A0) X(140587E20) X(1404AB8E0) X(140481B00) X(140A92D40)  \
  X(140A57800) X(141E532E0) X(141E532D0) X(140477130) X(140A4F210) X(140439EF0) X(14043A020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Main;
using pes::touch::Vec3;
using namespace pes::keeper_ball_frame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// PES's stack below its caller's, and where the things lent to its functions lie on it.
constexpr uint64_t kFrame = 0x118, kVectorAt = 0x60, kWordAt = 0x70, kPostAt = 0x90;
constexpr uint64_t kContextPlayer = 4, kContextAnalysisHolder = 0x38, kContextBody = 0x40, kHolderAnalysis = 0x18;
constexpr uint64_t kOutBall = 0x44, kOutFrom = 0x50, kOutVelocity = 0x5C, kOutHeading = 0x68, kOutWord6C = 0x6C, kOutFrameAt = 0x6E,
                   kOutWord70 = 0x70, kOutFlag79 = 0x79, kTeamManWord6A4 = 0x6A4, kMotionVelocity = 0x574, kMotionFacing = 0x554;

constexpr uint64_t kHeldSlot = 0x48, kSideSlot = 0x60, kWaitingSlot = 0x70, kBodySlot = 0x58, kAttackSlot = 0x50;  // from the entry stack pointer

class Asked {
 public:
  Asked(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), ball_(At<uint64_t>(Main() + pes::touch::kMainBall)), now_at_(s.gpr[RCX]), held_back_at_(s.gpr[RDX]),
        kept_at_(s.gpr[R8]), out_(s.gpr[R9]) {}

  bool Take() {
    const Numbers& n = kPes;
    uint8_t &now = At<uint8_t>(now_at_), &held_back = At<uint8_t>(held_back_at_);
    const Kept& kept = At<Kept>(kept_at_);
    const uint64_t out = out_;
    int32_t& counter = At<int32_t>(Argument(5));
    uint8_t& waiting = At<uint8_t>(Argument(6));
    const bool probe_at_once = uint8_t(Argument(7)) != 0;
    const uint8_t& may_wait = At<uint8_t>(Argument(8));
    const int32_t& frame = At<int32_t>(Argument(9));
    const int32_t from_frame = int32_t(Argument(10));
    const uint64_t context = Argument(11);
    const Vec3& from = At<Vec3>(Argument(12));
    const float& heading = At<float>(Argument(13));
    const uint8_t flags = uint8_t(Argument(14));

    const Vec3& ball = BallAt(uint32_t(frame));
    const uint32_t me = At<uint32_t>(context + kContextPlayer);
    const uint64_t motion = AddressOf(pes::touch::MotionOf(s_, me));
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(context + kContextAnalysisHolder) + kHolderAnalysis);
    At<Vec3>(out + kOutBall) = ball;
    At<uint16_t>(out + kOutFrameAt) = uint16_t(frame);
    At<Vec3>(out + kOutFrom) = from;
    float wrapped = heading;
    if (0.0f > wrapped) wrapped += 360.0f;
    else if (!(wrapped < 360.0f)) wrapped -= 360.0f;
    At<float>(out + kOutHeading) = wrapped;
    At<Vec3>(out + kOutVelocity) = At<Vec3>(motion + kMotionVelocity);
    At<uint16_t>(out + kOutWord6C) = uint16_t(from_frame);
    At<uint16_t>(out + kOutWord70) = 0;
    At<uint8_t>(out + kOutFlag79) = 0;
    const float per_tick = Ask<float>(pes_fn_140A57650, ball_, uint32_t(frame));
    const float ball_kmh = Ask<float>(pes_fn_141E532D0) * 60.0f * 60.0f / 1000.0f * per_tick;
    const int side = int32_t(me) >= 11 && int32_t(me) < 22;
    const int32_t held = At<int32_t>(pes::touch::TeamOf(s_, side) + kTeamManWord6A4 + 4 * uint64_t(me < 22 ? me % 11 : 0));
    // PES keeps these in its caller's argument slots, which it has read by now.
    At<uint32_t>(entry_ + kSideSlot) = uint32_t(side);
    At<int32_t>(entry_ + kHeldSlot) = held;

    if (!(flags & 1) && probe_at_once && Probe(context, n.probe_at_once, out)) {
      const uint64_t moving = Ask<uint64_t>(pes_fn_140A57450, ball_, Slot(kVectorAt), 0);
      const float way = At<float>(Ask<uint64_t>(pes_fn_14046F230, moving, Slot(kWordAt)));
      AtOnce a{};
      a.ball_move_off_heading = std::fabs(Turn(way, heading));
      a.ball_kmh = ball_kmh;
      const uint8_t forward = At<uint8_t>(pes::touch::TeamOf(s_, side) + pes::touch::kTeamForward);
      const float to_goal = Ask<float>(pes_fn_140587E20, analysis, forward, me);
      const uint64_t body = Ask<uint64_t>(pes_fn_1404AB8E0, motion, entry_ + kBodySlot);  // into the eleventh argument slot
      a.body_off_own_goal = Ask<float>(pes_fn_140481B00, body, to_goal);
      bool at_once = !IsHardBallComingBack(kept, a);
      if (at_once && MayBeLifting(kept, a))
        at_once = !(n.lifting > At<float>(Ask<uint64_t>(pes_fn_140A57450, ball_, Slot(kVectorAt), 0) + 4));
      if (at_once && held <= 0 && (counter <= 0 || held_back != 0)) {
        counter = frame - from_frame;
        held_back = 1;
        now = 1;
        waiting = 0;
        return true;
      }
    }

    const float then_way = WayTo(from, ball);
    const float now_way = WayTo(from, At<Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball_)));
    const float now_off = Turn(heading, now_way);
    const float now_size = std::fabs(now_off);
    if (now_size > n.beside_from && n.beside_to > now_size && CrossesBesideHim(Turn(heading, then_way), now_off, now_size)) return false;
    if (flags & 2) return false;

    if (!Probe(context, n.probe_else, out)) {
      if (kept.frames < 0 || kept.frames + from_frame <= held) return false;
      if (kept.kind == 0) {
        if (waiting != 0 && counter > -1 && std::fabs(Turn(heading, then_way)) > n.turned_while_waiting) {
          now = 1;
          return false;
        }
        waiting = 1;
        counter = kept.frames;
        now = 1;
        return false;
      }
      if (waiting == 0) return false;
      if (kept.kind == 1) {
        waiting = 1;
        if (frame - from_frame <= Ask<int32_t>(pes_fn_141E532E0)) return false;
        now = 1;
        return false;
      }
      if (kept.kind != 2 && kept.kind != 4) return false;
      if (uint32_t(frame) <= Ask<uint32_t>(pes_fn_141E532E0) >> 1) return false;
      if (uint32_t(kept.frames) <= Ask<uint32_t>(pes_fn_141E532E0) >> 2) return false;
      if (!(ball_kmh > Ask<float>(pes_fn_140477130, motion))) return false;
      const float first = SquaredFrom(motion, BallAt(uint32_t(frame)));
      if (SquaredFrom(motion, BallAt(uint32_t(frame) + 1)) < first) return false;
      now = 1;
      return false;
    }

    if (kept.frames < 0 || held > 0) return false;
    const int32_t counted = counter;
    const uint8_t was_waiting = waiting;
    At<uint8_t>(entry_ + kWaitingSlot) = was_waiting;
    counter = frame - from_frame;
    waiting = 0;
    if (kept.frames > 1 || kept.word_10 != 0) {
      waiting = 1;
      return false;
    }
    if (kept.flag_54 != 0) {
      now = 1;
      return true;
    }

    const float turned_to_ball = std::fabs(Turn(then_way, heading));
    const uint64_t team = pes::touch::TeamOf(s_, side);
    const int8_t forward = At<int8_t>(team + pes::touch::kTeamForward);
    const float attack = At<float>(Ask<uint64_t>(pes_fn_140A4F210, entry_ + kAttackSlot, uint8_t(forward)));
    const uint64_t field = At<uint64_t>(Main() + pes::touch::kMainField);
    const float goal_x = forward == -1 ? At<float>(field) : -At<float>(field);  // his own goal line
    const float goal_half = At<float>(field + 8);
    float post_z;
    if (std::fabs(Turn(attack, heading)) > 90.0f)
      post_z = (0.0f > ball.z - from.z ? -1.0f : 1.0f) * goal_half;
    else {
      const float to_ball = Ask<float>(pes_fn_140439EF0, AddressOf(from), AddressOf(ball));
      post_z = float(forward) * goal_half;
      if (!(0.0f > Turn(heading, to_ball))) post_z = -post_z;
    }
    At<Vec3>(Slot(kPostAt)) = {goal_x, 0.0f, post_z};
    const float to_post = WayTo(from, At<Vec3>(Slot(kPostAt)));
    const Vec3& next = BallAt(uint32_t(frame < n.last_frame ? frame + 1 : frame));
    Posts posts{};
    posts.post_off_attack = Turn(attack, to_post);
    posts.ball_off_attack = Turn(attack, Ask<float>(pes_fn_140439EF0, AddressOf(from), AddressOf(next)));
    if (posts.ball_off_attack * posts.post_off_attack > 0.0f) {
      if (IsWideOfThePost(posts, ball_kmh, turned_to_ball)) {
        waiting = 0;
        return false;
      }
      if (counted >= 0 && IsOutsideThePost(posts)) {
        counter = counted;
        waiting = was_waiting;
        return false;
      }
    }
    if (n.towards > std::fabs(Turn(attack, then_way)) && n.body_towards > Ask<float>(pes_fn_14043A020, attack, motion + kMotionFacing) &&
        may_wait == 0) {
      waiting = 0;
      return false;
    }
    if (n.towards > turned_to_ball) {
      const float x = from.x - ball.x, z = from.z - ball.z;
      if (std::sqrt(z * z + x * x) > n.apart_m) {
        waiting = 0;
        return false;
      }
    }
    now = 1;
    return true;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Argument(int nth) const { return At<uint64_t>(entry_ + 8 * uint64_t(nth)); }  // from the fifth on, on the stack
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }
  const Vec3& BallAt(uint32_t frame) { return At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, frame)); }
  float Turn(float from, float to) { return Ask<float>(pes_fn_14043A0A0, from, to); }
  bool Probe(uint64_t context, int which, uint64_t out) {
    return Ask<bool>(pes_fn_1406B4580, At<uint64_t>(context + kContextBody), which, ball_, out, kept_at_);
  }
  float WayTo(const Vec3& from, const Vec3& to) {  // 0 to 360, 0 where they meet
    if (to.z == from.z && to.x == from.x) return 0.0f;
    float way = Ask<float>(pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > way) way += 6.2831855f;
    return way * 57.295776f;
  }
  float SquaredFrom(uint64_t motion, const Vec3& ball) {
    const Vec3& at = At<Vec3>(motion + pes::carrier::kMotionPosition);
    const float x = at.x - ball.x, z = at.z - ball.z;
    return z * z + x * x;
  }

  PesState& s_;
  const uint64_t entry_, ball_, now_at_, held_back_at_, kept_at_, out_;
};

void AskAboutTheFrame(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Asked asked(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool taken = asked.Take();
  s.gpr[RSP] = entry;
  s.gpr[RAX] = taken;
}

}  // namespace

PES_REPLACE_ANSWERS(140584480, AskAboutTheFrame, 1, {s.gpr[R9] + 0x44, 0x36}, {s.gpr[RCX], 1}, {s.gpr[RDX], 1},
                    {At<uint64_t>(s.gpr[RSP] + 0x28), 4}, {At<uint64_t>(s.gpr[RSP] + 0x30), 1}, {s.gpr[RSP] + kHeldSlot, 4}, {s.gpr[RSP] + kAttackSlot, 4},
                    {s.gpr[RSP] + kSideSlot, 4}, {s.gpr[RSP] + kWaitingSlot, 1}, {s.gpr[RSP] + kBodySlot, 4})
