// Who may make a forward run, three questions the counter, chance and second-line runs share: whether the side may (0x1405938A0), whether this man
// may (0x140593430), and whether he is moving the right way for a counter (0x140593BD0). See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A62180) X(140593290) X(140A63950) X(140A4F1E0) X(140A4C720) X(1405969B0) X(140A4F210) X(140A48A10) X(141E532D0)              \
  X(140458740) X(1405A5240) X(140A4C930) X(140A50250) X(140A53F90) X(140A62690) X(140A48910) X(140A3E190) X(140A627E0) X(1405C1620)              \
  X(1405A4830) X(140A401C0) X(141E532E0) X(140A53460) X(1405951B0) X(140A4C9A0) X(140599D90) X(140A714E0) X(140A4E250) X(140592CF0)              \
  X(1405A7D10) X(140A6E300) X(140596240)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::counter_may::kNumbers;
using pes::runs::kBodyAction;
using pes::runs::kBodyX;
using pes::runs::kHistoryBytes;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kTeamHistory;
using pes::runs::kTeamStates;
using pes::shape::AddressOf;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kMainTeams = 0x270, kMatchUnknown11A0 = 0x11A0;  // OPEN the last: a count of ticks
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisUnknown3C = 0x3C, kMatchAiEvents = 0xE0;  // OPEN +0x3C: a line a side, beside the others
constexpr uint64_t kTeamAttacks = 0x254, kTeamRunsAllowed = 0x255, kTeamManStates = 0x4C00, kTeamManOrders = 0xB748, kTeamUnknownA508 = 0xA508;
constexpr uint64_t kBodyUnknown1 = 0x1, kBodyFlags = 0x8, kBodyUnknown40 = 0x40, kRanksOfMen = 0xB2;
constexpr uint32_t kCounterKind = 30, kBreakKind = 31;
constexpr int32_t kStateStillLooked = 47, kStateNotWithMove = 34;  // OPEN
constexpr uint32_t kOrderNeeded = 48, kActionNotDeep = 38;         // OPEN
constexpr int kTeam = 11, kMen = 22;

class Asker {
 public:
  explicit Asker(PesState& s) : s_(s) {}

 protected:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  static float X(uint64_t at) { return At<float>(at); }
  static float Z(uint64_t at) { return At<float>(at + 8); }
  float HeadingOfMove(uint64_t body) {
    return Ask<float>(pes_fn_140458740, body, kNumbers.step_m_s / Ask<float>(pes_fn_141E532D0));
  }

  PesState& s_;
};

// --- 0x1405938A0: may the side make such a run at all? --------------------------------------------------------------------------------------------

class SideMay : Asker {
 public:
  SideMay(PesState& s, uint64_t match_ai, int32_t side, uint32_t kind) : Asker(s), match_ai_(match_ai), side_(side), kind_(kind) {}

  bool May() {
    if (At<uint8_t>(Team() + kTeamRunsAllowed) == 0) return false;
    const uint64_t team = Team();
    forward_ = At<uint8_t>(team + kTeamAttacks);
    bool unasked = false;  // of the break alone
    if (kind_ == kBreakKind) unasked = Ask<uint32_t>(pes_fn_140A62180, match_ai_, side_, 0) == 0;
    if (!Ask<bool>(pes_fn_140593290, match_ai_, side_, uint32_t(unasked))) return false;
    analysis_ = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    ball_ = analysis_ + pes::shape::kSeenBall;
    const uint32_t forward = forward_;
    if (Ask<bool>(pes_fn_140A63950, match_ai_, side_, 6, 255)) {
      const uint32_t where = Ask<uint32_t>(pes_fn_140A4F1E0, ball_, forward);
      if (kind_ != kBreakKind && where != 0) {
        const uint64_t other = uint32_t(side_) <= 1 ? side_ == 0 : 0;
        const float line = X(analysis_ + pes::shape::kOffsideLines + pes::shape::kLinesBytes * other);
        if (!Ask<bool>(pes_fn_140A4C720, line, X(ball_), forward, kNumbers.line_far_past_ball_m)) return false;
      }
    }
    return Where(unasked) && Room() && KeeperAndBall();
  }

 private:
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }
  float Way() const { return float(int8_t(forward_)); }

  // Anywhere, unless nothing else speaks for it and the ball is far back early on.
  bool Where(bool unasked) {
    const float line = X(analysis_ + kAnalysisUnknown3C + pes::shape::kLinesBytes * int64_t(side_));
    const uint32_t forward = forward_;
    const uint32_t carrier = Ask<uint32_t>(pes_fn_1405969B0, match_ai_, side_);
    float attacks = 0.0f;
    Ask(pes_fn_140A4F210, AddressOf(attacks), forward);
    HeadingOfMove(Ask<uint64_t>(pes_fn_140A48A10, Main(), carrier));  // asked, not used
    if (Ask<bool>(pes_fn_1405A5240, match_ai_, side_)) return true;
    if (unasked) return true;
    if (!Ask<bool>(pes_fn_140A4C930, match_ai_, carrier, X(ball_))) return true;
    if (Ask<bool>(pes_fn_140A4C720, line, X(ball_), forward, kNumbers.line_past_ball_m)) return true;
    if (At<uint32_t>(Team() + kTeamUnknownA508) == 2) return true;
    if (Ask<int32_t>(pes_fn_140A50250, match_ai_, side_, 2) > 0) return true;
    if (Ask<int32_t>(pes_fn_140A50250, match_ai_, side_, 1) > 0) return true;
    if (kNumbers.ball_own_half_m > Way() * X(ball_)) return false;
    const uint32_t ticks = At<uint32_t>(At<uint64_t>(Main() + kMainTeams) + kMatchUnknown11A0);
    return !(ticks < uint32_t(int64_t(Ask<float>(pes_fn_141E532D0) * kNumbers.early_s + 0.5f)));
  }
  // By their goal line the ball must be inside the box's width.
  bool Room() {
    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    if (!(Way() * X(ball_) <= X(pitch + pes::shape::kPitchGoalLine) - kNumbers.by_the_line_m)) {
      if (std::fabs(Z(ball_)) > At<float>(pitch + pes::shape::kPitchBoxAcross)) return false;
    }
    return true;
  }
  bool KeeperAndBall() {
    uint32_t unused = 255;
    const int8_t answer = int8_t(Ask<uint8_t>(pes_fn_140A53F90, match_ai_, AddressOf(unused)));
    const uint32_t keeper = Ask<uint32_t>(pes_fn_140A62690, match_ai_, side_);
    if (keeper <= 21 && At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), keeper) + kBodyUnknown1) == 65) return false;
    if (answer > 0) return false;
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(match_ai_ + kMatchAiEvents), 0);
    const uint32_t kind = At<uint32_t>(event);
    return !(kind == 3 && At<uint32_t>(event + 0x40) - kind <= 1);
  }

  const uint64_t match_ai_;
  const int32_t side_;
  const uint32_t kind_;
  uint8_t forward_ = 0;
  uint64_t analysis_ = 0, ball_ = 0;
};

// --- 0x140593430: may this man? -------------------------------------------------------------------------------------------------------------------

class ManMay : Asker {
 public:
  ManMay(PesState& s, uint64_t match_ai, uint64_t context, int32_t player, uint32_t kind)
      : Asker(s), match_ai_(match_ai), context_(context), player_(player), kind_(kind) {}

  bool May() {
    if (uint32_t(player_) > 21) return false;
    side_ = player_ >= kTeam;
    number_ = uint32_t(player_) % kTeam;
    if (!NotOnTheBall()) return false;
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    if (Ask<bool>(pes_fn_140A63950, match_ai_, side_, 8, player_)) return false;
    if (!Free()) return false;
    analysis_ = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    me_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    forward_ = At<uint8_t>(team_ + kTeamAttacks);
    if (FarBehindTheLine()) return false;
    return Placed();
  }

 private:
  float Way() const { return float(int8_t(forward_)); }
  int32_t State() const { return At<int32_t>(team_ + kTeamStates + 4 * uint64_t(number_)); }

  bool NotOnTheBall() {
    const uint32_t on_ball = Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0);
    if (on_ball == uint32_t(player_)) return false;
    const uint32_t next = on_ball > 21 ? At<uint32_t>(At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + pes::shape::kNextMan) : on_ball;
    if (next == uint32_t(player_)) return false;
    return !Ask<bool>(pes_fn_1405C1620, match_ai_, player_);
  }
  // A man who can already be passed to goes only from state 47 held long enough; and nothing about him may stand against a run.
  bool Free() {
    if (Ask<bool>(pes_fn_1405A4830, match_ai_, player_, uint32_t(kind_ == kCounterKind), 1)) {
      if (State() != kStateStillLooked) return false;
      const uint64_t now = Ask<uint64_t>(pes_fn_140A401C0, team_ + kTeamHistory + kHistoryBytes * uint64_t(number_), 0);
      const uint32_t frame = At<uint32_t>(now + kHistoryNow), since = At<uint32_t>(now + kHistorySince);
      const uint32_t second = Ask<uint32_t>(pes_fn_141E532E0);
      if (frame - since < second + second) return false;
    }
    if (At<uint32_t>(team_ + kTeamManStates + 4 * uint64_t(number_)) == 0) return false;
    motion_ = At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), player_) + kBodyUnknown1);
    if (Ask<bool>(pes_fn_140A53460, match_ai_, player_)) return false;
    if ((At<uint64_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), player_) + kBodyFlags) >> 37) & 1) return false;
    if (Ask<bool>(pes_fn_1405951B0, match_ai_, player_, kNumbers.asked_pace)) return false;
    return At<uint32_t>(team_ + kTeamManOrders + 4 * uint64_t(number_)) == kOrderNeeded;
  }
  // With the ball well short of their line, only the men nearest to it go.
  bool FarBehindTheLine() {
    if (!Ask<bool>(pes_fn_140A63950, match_ai_, side_, 6, 255)) return false;
    const uint32_t where = Ask<uint32_t>(pes_fn_140A4F1E0, me_ + kBodyX, uint32_t(At<uint8_t>(team_ + kTeamAttacks)));
    if (kind_ == kBreakKind || where == 0) return false;
    if (Ask<bool>(pes_fn_140A4C9A0, match_ai_, player_, kNumbers.asked_behind_m)) return false;
    const float line = Ask<float>(pes_fn_140599D90, match_ai_, side_);
    const uint64_t ranks = Ask<uint64_t>(pes_fn_140A714E0, analysis_, uint32_t(forward_));
    if (At<uint8_t>(ranks + kRanksOfMen + player_) <= 2) return false;
    return !(Way() * line - kNumbers.short_of_line_m <= Way() * X(analysis_ + pes::shape::kSeenBall));
  }
  bool Placed() {
    const float x = X(me_ + kBodyX);
    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    const float box = At<float>(pitch + pes::shape::kPitchBox);
    // PES compares his place along the pitch, not across, with the goal area's half width.
    if (!(x * Way() <= box - kNumbers.short_of_box_m) &&
        !(At<float>(pitch + pes::shape::kPitchGoalAreaAcross) + kNumbers.goal_area_margin_m <= std::fabs(x))) {
      if (!Ask<bool>(pes_fn_140A4E250, match_ai_, player_, kNumbers.asked_ahead_m, 0)) return false;
    }
    const uint32_t action = At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kBodyAction);
    if (!Ask<bool>(pes_fn_140592CF0, match_ai_, player_, kind_)) return false;
    const float ball_x = X(analysis_ + pes::shape::kSeenBall);
    const bool wide_by_the_box = !(ball_x * Way() <= box) && std::fabs(Z(analysis_ + pes::shape::kSeenBall)) > At<float>(At<uint64_t>(Main() + kPitch) + pes::shape::kPitchBoxAcross);
    const bool deep = !wide_by_the_box &&
                      Ask<bool>(pes_fn_140A4C720, ball_x, X(me_ + kBodyX), uint32_t(forward_), kNumbers.ball_deeper_m);
    if (!deep && action == kActionNotDeep) return false;
    if (kind_ != kBreakKind && Ask<bool>(pes_fn_1405A7D10, match_ai_, player_, 0)) return false;
    if (Ask<bool>(pes_fn_140A6E300, int32_t(motion_)) && State() == kStateNotWithMove) return false;
    if (!(Way() * X(me_ + kBodyX) <= At<float>(pitch + pes::shape::kPitchGoalArea))) return false;
    return Ask<bool>(pes_fn_140596240, match_ai_, context_, player_);
  }

  const uint64_t match_ai_, context_;
  const int32_t player_;
  const uint32_t kind_;
  int side_ = 0;
  uint32_t number_ = 0;
  uint8_t forward_ = 0;
  int8_t motion_ = 0;
  uint64_t team_ = 0, analysis_ = 0, me_ = 0;
};

// --- 0x140593BD0: is he moving the way a counter needs? -------------------------------------------------------------------------------------------

class MovesRight : Asker {
 public:
  using Asker::Asker;

  // Only a man with 2 or 3 at +1 of his body; of them, one whose movement is within 135 degrees of his side's way, or who has not 2 at +0x40.
  bool Is(int32_t player) {
    if (uint32_t(player) > 21) return false;
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48910, Main(), player);
    if (uint32_t(int32_t(At<int8_t>(body + kBodyUnknown1)) - 2) > 1) return false;
    const int side = player >= kTeam && player < kMen;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    float attacks = 0.0f;
    Ask(pes_fn_140A4F210, AddressOf(attacks), uint32_t(At<uint8_t>(team + kTeamAttacks)));
    float moves = HeadingOfMove(Ask<uint64_t>(pes_fn_140A48A10, Main(), player));
    if (0.0f > moves) moves += 360.0f;
    else if (moves >= 360.0f) moves += -360.0f;
    float between = moves - attacks;
    if (!(std::fabs(between) <= 180.0f)) between -= (0.0f > between ? -1.0f : 1.0f) * 360.0f;
    if (kNumbers.turned_within_deg > std::fabs(between)) return true;
    return At<uint8_t>(body + kBodyUnknown40) != 2;
  }
};

// PES's frames, so that what is still translated lies on the stack where PES's would.
constexpr uint64_t kSideFrame = 0x68, kManFrame = 0xA8, kMovesFrame = 0x28;

template <uint64_t kFrame, typename Question>
void Answer(PesState& s, Question question) {
  const uint64_t rsp = s.gpr[RSP];
  s.gpr[RSP] = rsp - kFrame;
  const bool so = question();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = so;
}

// (match AI, side, kind of run)
void SideMayRun(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint32_t kind = uint32_t(s.gpr[R8]);
  Answer<kSideFrame>(s, [&] { return SideMay(s, match_ai, side, kind).May(); });
}
// (match AI, the run's context, player, kind of run)
void ManMayRun(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], context = s.gpr[RDX];
  const int32_t player = int32_t(s.gpr[R8]);
  const uint32_t kind = uint32_t(s.gpr[R9]);
  Answer<kManFrame>(s, [&] { return ManMay(s, match_ai, context, player, kind).May(); });
}
// (match AI, player)
void MovesForACounter(PesState& s) {
  const int32_t player = int32_t(s.gpr[RDX]);
  Answer<kMovesFrame>(s, [&] { return MovesRight(s).Is(player); });
}

}  // namespace

PES_REPLACE_ANSWERS(1405938A0, SideMayRun, 1)
PES_REPLACE_ANSWERS(140593430, ManMayRun, 1)
PES_REPLACE_ANSWERS(140593BD0, MovesForACounter, 1)
