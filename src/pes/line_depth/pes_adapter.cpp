// 0x140622A80 (rdx the context, r8 the team, r9 the man, fifth argument a depth) -> xmm0: the x a man of the line is held to. rcx is not read.
// UNPROVEN: not built, not compared.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                          \
  X(140A48A30) X(140A71500) X(141E532D0) X(140A48A10) X(140A63950) X(140A627E0) X(140439E50) X(140A48910) X(140A6E050) X(140A6E320)              \
  X(140479470) X(1405A4830) X(140625A70) X(140510A70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;
using namespace pes::line_depth;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kContextSide = 0x10, kAnalysisOfMatchAi = 0x18;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamPartners = 0x558, kTeamBallMan = 0x78, kTeamLines = 0xC48, kTeamDeepest = 0x875C,
                   kTeamHolds = 0xC12A /* OPEN */, kLinesHeight = 0x7B14, kLinesFree = 0x7B88;  // the last two from +0xC48
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisSideX = 0x40, kAnalysisLineX = 0x44, kAnalysisSideBytes = 20, kAnalysisNearest = 0x22E4C,
                   kAnalysisManBytes = 0xC8, kListSide = 0x58, kListHead = 8;
constexpr uint64_t kMainMatch = 0x270, kMainRecords = 0x180, kMainPitch = 0x2AA8, kMatchRestart = 0x1554, kMatchRestartSide = 0x1558;
constexpr uint64_t kBodyMotion = 0x5D0, kBodyPlace = 0x55C, kBodyVelocity = 0x574;
constexpr uint64_t kRecordAction = 0x01, kRecordFrame = 0x1A, kRecordKickFrame = 0x1C, kRecordEndFrame = 0x22;
constexpr int kOrderEleven = 0x0B, kOrderTwelve = 0x0C, kOrderFourteen = 0x0E, kAnyValue = 0xFF;
constexpr int32_t kShortPassMotion = 7;  // the motion compared at +0x5D0
constexpr uint64_t kStack = 0x158;

class Line {
 public:
  Line(PesState& s, uint64_t context, uint64_t team, uint64_t man, float depth)
      : s_(s), context_(context), team_(team), man_(man), depth_(depth), matchAi_(At<uint64_t>(context)),
        side_(At<int32_t>(context + kContextSide)) {}

  float Depth() {
    const uint8_t forwardByte = At<uint8_t>(team_ + kTeamForward);
    const float forward = float(int8_t(forwardByte));
    const uint64_t analysis = At<uint64_t>(matchAi_ + kAnalysisOfMatchAi);
    const Vec3 ball = At<Vec3>(analysis + kAnalysisBall);
    const uint64_t own = Team(side_);
    float bound = At<float>(own + kTeamDeepest);
    const uint64_t lines = own + kTeamLines;

    float theirX = At<float>(analysis + kAnalysisSideBytes * int64_t(side_) + kAnalysisSideX);
    const uint32_t theirHead = Listed(analysis, forwardByte);
    if (theirHead < kPlayers) theirX = Predicted(theirHead).x;

    const int32_t restart = At<int32_t>(Match() + kMatchRestart);
    float margin = restart == 5 ? 0.0f : kNumbers.behind_margin_m;
    const bool holds = At<uint8_t>(Team(side_) + kTeamHolds) != 0;
    const bool order11 = Order(kOrderEleven, kAnyValue);
    const bool order14 = Order(kOrderFourteen, Partner());
    if (!order11 && !holds) {
      const float depth = forward * theirX;
      bound = depth < bound ? depth : bound;
    }
    if (Order(kOrderTwelve, kAnyValue) || order11 || order14) margin += kNumbers.order_margin_m;
    float result = (bound - margin) * forward;

    bool unmarked = false;  // the man on the ball with nobody of ours before him
    uint32_t holder = Run<uint32_t>(pes_fn_140A627E0, matchAi_, 0);
    const int other = uint32_t(side_) <= 1 ? side_ == 0 : 0;
    if (holder >= kPlayers) holder = At<uint32_t>(Team(other) + kTeamBallMan);
    if (holder < kPlayers) unmarked = Unmarked(holder, forward, other);

    const uint32_t partner = Partner();
    bool free = true;
    const uint32_t again = Listed(analysis, forwardByte);
    if (again < kPlayers) free = !Delayed(again, forward);

    const float ballDepth = forward * ball.x;
    const float given = forward * depth_;
    const float clear = ballDepth - kNumbers.ball_clear_m;
    if (clear > given && free) {
      const float ahead = forward * result;
      if (-Pitch(0x18) > ahead) result = PushedUp(result, forward, ahead, ballDepth, holder, partner, restart, holds, order11, unmarked, lines);
    }

    if (At<int32_t>(Match() + kMatchRestartSide) != side_ && restart == 5) {
      bool quick = false;
      if (holder < kPlayers && IsKicking(holder)) {
        const float rate = FrameRate();
        quick = Ask(pes_fn_140510A70, matchAi_, int64_t(rate * kNumbers.reaction_s + 0.5f));
      }
      if (quick) return Last(result, forward, ball.x, ballDepth, lines);
      const float height = At<float>(lines + kLinesHeight);
      if (height > forward * result) result = forward * height;
    }

    if (clear > given || (!unmarked && -Pitch(0x20) > ballDepth)) {
      const uint64_t pitch = At<uint64_t>(Main() + kMainPitch);
      const float wide = std::fabs(ball.z);
      const float share = InBox(wide, At<float>(pitch + 0x14) + kNumbers.wide_slack_m, At<float>(pitch + 0x1C) + kNumbers.wide_slack_m) * 100.0f;
      float floor = -At<float>(pitch + 0x20);
      floor -= (floor + At<float>(pitch + 0x10)) * share / 100.0f;
      if (Height() * forward > floor || holds) {
        if (floor > forward * result) result = forward * floor;
      }
    }
    return Last(result, forward, ball.x, ballDepth, lines);
  }

 private:
  // Near their goal the line is held so far short of the ball, unless the man's entry says otherwise.
  float Last(float result, float forward, float ballX, float ballDepth, uint64_t lines) {
    const uint32_t v = At<uint32_t>(man_);
    const int man = v < kPlayers ? int(v % kTeamSize) : 0;
    const int32_t entry = At<int32_t>(lines + uint64_t(man) * 8 + kLinesFree);
    if (!(Height() * forward > ballDepth) && entry != 0) return result;
    const float share = Rising(ballDepth, -Pitch(0x20), kNumbers.near_goal_m - Pitch(0x18));
    const float short_ = share * kNumbers.ball_clear_m;
    if (forward * result > ballDepth - short_) return ballX - forward * short_;
    return result;
  }

  // The depth moved up toward the line's height, as far as the ball lets it.
  float PushedUp(float result, float forward, float ahead, float ballDepth, uint32_t holder, uint32_t partner, int32_t restart, bool holds,
                 bool order11, bool unmarked, uint64_t lines) {
    float margin = 0.0f;
    if (holder < kPlayers) {
      bool kicking = false;
      if (!holds) {
        const uint64_t body = Body(holder);
        kicking = At<int32_t>(body + kBodyMotion) == kShortPassMotion;
        const uint64_t record = Record(holder);
        if (Ask(pes_fn_140A6E320, int(At<int8_t>(record + kRecordAction))) &&
            At<uint16_t>(record + kRecordFrame) < At<uint16_t>(record + kRecordKickFrame))
          kicking = true;
      }
      if (Ask(pes_fn_140479470, At<uint64_t>(Main() + kMainRecords), partner) && restart == 2) {
        margin = kNumbers.margin_set_piece_m;
      } else if (order11) {
        margin = !kicking ? kNumbers.margin_order_m : !unmarked ? kNumbers.margin_order_kicking_m : kNumbers.margin_order_marked_m;
      } else if (kicking) {
        margin = unmarked ? kNumbers.margin_marked_m : kNumbers.ball_clear_m;
      }
      if (Order(kOrderTwelve, kAnyValue)) margin += kNumbers.margin_extra_m;
    }
    Run<uint8_t>(pes_fn_1405A4830, matchAi_, partner, 0, 1);
    const float height = At<float>(lines + kLinesHeight);
    float up = height - margin;
    if (!(up > ahead)) return result;

    const float floor = -Pitch(0x18) - margin;
    const float low = Height() * forward + kNumbers.ramp_low_m + margin;
    const float high = Height() * forward + kNumbers.ramp_high_m + margin;
    const float share = BallNearShare(ballDepth, low, high) * 100.0f;
    const bool above = floor > height;
    up -= floor;
    up *= above ? share : 100.0f - share;
    up = up / 100.0f + floor;

    if (Height() * forward > up || holds) return forward * up;
    const uint64_t body = Body(partner);
    const Vec3 at = At<Vec3>(body + kBodyPlace);
    const float his = forward * at.x;
    if (Height() * forward > his) result = forward * up;
    const uint64_t mine = Body(At<uint32_t>(man_));
    if (up > forward * At<float>(mine + kBodyPlace)) return forward * up;
    return result;
  }

  // Is the man on the ball, past their line, with none of ours near enough on the goal side of him?
  bool Unmarked(uint32_t holder, float forward, int other) {
    const Vec3 at = Predicted(holder);
    const uint64_t analysis = At<uint64_t>(matchAi_ + kAnalysisOfMatchAi);
    const float line = forward * At<float>(analysis + kAnalysisSideBytes * int64_t(side_) + kAnalysisLineX);
    if (!(forward * at.x > line - kNumbers.holder_past_m)) return false;
    const float heading = At<float>(Team(other) + kTeamHeading);
    const uint64_t nearest = analysis + kAnalysisNearest + int64_t(int32_t(holder)) * int64_t(kAnalysisManBytes);
    const uint64_t match = Match();
    for (int k = 0; k < kTeamSize; ++k) {
      const uint64_t entry = side_ < 2 ? nearest + uint64_t(int64_t(side_) * kTeamSize + k) * 8 : nearest;
      const int32_t mate = At<int32_t>(entry);
      if (uint32_t(mate) >= kPlayers || !At<uint8_t>(match + kMatchOnPitch + mate)) continue;
      if (At<float>(entry + 4) > kNumbers.marker_squared) break;
      const Vec3 him = Predicted(uint32_t(mate));
      float angle = 0.0f;
      Vec3 from = at, to = him;
      Run<void>(pes_fn_140439E50, AddressOf(angle), AddressOf(from), AddressOf(to));
      float off = 0.0f > heading ? heading + 360.0f : !(heading < 360.0f) ? heading - 360.0f : heading;
      off -= angle;
      if (std::fabs(off) > 180.0f) off -= (0.0f > off ? -1.0f : 1.0f) * 360.0f;
      if (kNumbers.marker_deg > std::fabs(off)) return false;
    }
    return true;
  }

  // The man at the head of the same list, with the line far back in his own half, is down or still busy: nothing moves up.
  bool Delayed(uint32_t who, float forward) {
    const uint64_t analysis = At<uint64_t>(matchAi_ + kAnalysisOfMatchAi);
    const float line = forward * At<float>(analysis + kAnalysisSideBytes * int64_t(side_) + kAnalysisLineX);
    if (!(-Pitch(0x18) > line)) return false;
    const uint64_t record = Record(who);
    const float frame = float(At<uint16_t>(record + kRecordFrame));
    const int action = At<int8_t>(record + kRecordAction);
    bool delayed = false;
    const auto longLeft = [&] {
      const uint16_t end = At<uint16_t>(record + kRecordEndFrame);
      if (!end) return false;
      const float rate = FrameRate();
      return float(end) > float(uint32_t(int64_t(rate * kNumbers.predict_s + 0.5f))) + frame;
    };
    if (action == 0x11 || action == 0x50 || action == 0x52 || action == 0x57) delayed = longLeft();
    if (Ask(pes_fn_140A6E050, action) && frame > float(At<uint16_t>(record + kRecordKickFrame)) && longLeft()) delayed = true;
    return delayed;
  }

  uint32_t Listed(uint64_t analysis, uint8_t forwardByte) {
    uint64_t list = Run(pes_fn_140A71500, analysis, forwardByte);
    if (side_ < 2) list += int64_t(side_) * int64_t(kListSide) + kListHead;
    return At<uint32_t>(list);
  }

  Vec3 Predicted(uint32_t man) {
    const float rate = FrameRate();
    const float t = float(uint32_t(int64_t(rate * kNumbers.predict_s + 0.5f)));
    const uint64_t body = Body(man);
    const Vec3& v = At<Vec3>(body + kBodyVelocity);
    const Vec3& p = At<Vec3>(body + kBodyPlace);
    return {t * v.x + p.x, t * v.y + p.y, t * v.z + p.z};
  }

  // The man the team's table pairs with ours.
  uint32_t Partner() {
    const uint32_t v = At<uint32_t>(man_);
    const int man = v < kPlayers ? int(v % kTeamSize) : 0;
    return At<uint32_t>(team_ + kTeamPartners + 4 * man);
  }

  bool IsKicking(uint32_t man) {
    const uint64_t record = Record(man);
    return Ask(pes_fn_140A6E320, int(At<int8_t>(record + kRecordAction)));
  }

  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  bool Ask(void (*function)(PesState&), Arguments... arguments) {
    return pes::CallFromPesFrame<bool>(s_, function, arguments...);
  }
  uint64_t Team(int side) { return Run(pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t man) { return Run(pes_fn_140A48A10, Main(), man); }
  uint64_t Record(uint32_t man) { return Run(pes_fn_140A48910, Main(), man); }
  bool Order(int order, uint32_t value) { return Ask(pes_fn_140A63950, matchAi_, side_, order, value); }
  float Height() { return Run<float>(pes_fn_140625A70, context_); }
  float FrameRate() { return Run<float>(pes_fn_141E532D0); }
  static uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
  static float Pitch(uint64_t which) { return At<float>(At<uint64_t>(Main() + kMainPitch) + which); }

  PesState& s_;
  const uint64_t context_, team_, man_;
  const float depth_;
  const uint64_t matchAi_;
  const int32_t side_;
};

void LineDepth(PesState& s) {
  const uint64_t context = s.gpr[RDX], team = s.gpr[R8], man = s.gpr[R9], entry = s.gpr[RSP];
  const float depth = At<float>(entry + 0x28);
  s.gpr[RSP] = entry - kStack;
  const float result = Line(s, context, team, man, depth).Depth();
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(result);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140622A80, LineDepth)
