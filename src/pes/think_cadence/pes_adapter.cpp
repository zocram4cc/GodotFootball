// Between PES's match and cadence.hpp and keep.hpp: whether a man thinks this frame (0x140928710), and what a frame without a think leaves him
// (0x14092A010). Both are called by his think (0x140929A00).
#include <cstdint>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "../think_memory.hpp"
#include "cadence.hpp"
#include "keep.hpp"

#define PES_FUNCTIONS(X) \
  X(140A489A0) X(140A62FE0) X(140A73E30) X(140A54220) X(140A63F80) X(140A51320) X(140A3E900) X(140A3C8F0) X(140A4C9A0) X(14043A0A0) X(140A75BE0) X(140A85A70) \
  X(140A85820) X(140A6E3F0) X(140923A90) X(140A3E940)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::think;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

// One man in one frame, as cadence.hpp asks about him.
class Man : public Match {
 public:
  Man(PesState& s, uint64_t self, const Turn& turn, bool human)
      : Match(s, turn.teams, SideOf(turn.player)), self_(self), n_(turn.player), human_(human), team_(TeamOf(side_)) {}

  using Match::BallHeading;
  bool IsSteeredByHuman() const { return human_; }
  int Action() { return At<int32_t>(Body(n_) + kMotionAction); }
  int8_t Motion() { return int8_t(MotionOf(n_).motion); }
  bool MotionFlag() { return At<uint8_t>(AddressOf(MotionOf(n_)) + kMotionUnknown145) != 0; }
  bool IsPastTheContact() { return MotionOf(n_).contact_frame < MotionOf(n_).frame; }
  int Order() const { return NumberOfHis() < kTeamSize ? At<int32_t>(team_ + kTeamOrders + 4 * NumberOfHis()) : int(kNothing); }
  int ReactionDelay() const { return At<int32_t>(team_ + kTeamReactionDelay + 4 * NumberOfHis()); }
  bool IsKeeper() const { return At<int32_t>(team_ + kTeamPositions + 4 * NumberOfHis()) == 0; }

  bool IsARestartTakerAtARestart() { return Play() == kSetPiece && Call<bool>(s_, pes_fn_140A3C8F0, match_, n_); }
  bool BallIsStopped() const { return Play() == kStopped; }
  bool BodyFlag() { return Call<bool>(s_, pes_fn_140A73E30, Call<uint64_t>(s_, pes_fn_140A489A0, Main(), n_)); }
  bool IsTheFirstFrameOfPlay() const { return At<int32_t>(match_ + kMatchPlayedFrames) == 1 && Play() == kInPlay; }
  bool HasNeverThought() const { return At<int32_t>(self_ + kManLastOrderFrame) == 0; }
  bool IsHeldBack() { return Call<bool>(s_, pes_fn_140A54220, teams_, At<uint32_t>(self_ + kManPlayer), 0); }

  bool SideHasThought() const { return At<uint8_t>(team_ + kTeamHasThought) != 0; }
  bool HasTheBall() { return Call<bool>(s_, pes_fn_140A63F80, teams_, n_, 0); }
  bool IsHisSidesManForTheBall() const { return At<uint32_t>(team_ + kTeamGoesForTheBall) == n_; }
  bool SideHasTheBall() const { return At<uint8_t>(team_ + kTeamHasTheBall) != 0; }
  bool LastBallEventIsAStrike() { return IsStrike(At<int32_t>(Event(0))); }
  bool LastBallEventIsAShot() { return At<int32_t>(Event(0)) == kShot; }
  bool PlayedTheBallLast() { return EventBy(Event(0)) == n_; }
  int TicksSinceTheStrike() { return Call<int>(s_, pes_fn_140A51320, teams_); }
  bool IsWhomItIsPlayedTo() {
    uint64_t name = 0;
    return PlayerOf(At<uint64_t>(Call<uint64_t>(s_, pes_fn_140A3E900, Events(), AddressOf(name)))) == n_;
  }
  bool BrainForTheBallIsOn() const { return At<uint8_t>(self_ + kManBallBrain + kBrainIsOn) != 0; }
  bool IsNearTheDefencesLine(float metres) { return Call<bool>(s_, pes_fn_140A4C9A0, teams_, n_, -metres); }

  uint32_t BallEventAge() { return uint32_t(Since(Event(0))); }
  int LastOrder() const { return At<int32_t>(self_ + kManLastOrder); }
  int TicksASecond() { return Fps(); }
  bool IsAShootOut() const { return At<int32_t>(match_ + kMatchPeriod) == kShootOutPeriod; }
  Vec3 BallAhead() const { return BallToMeet(); }
  float HalfLength() const { return FieldAt(kFieldHalfLength); }
  float Forward() const { return float(At<int8_t>(team_ + kTeamForward)); }
  float FromTheBallAhead() { return std::sqrt(SquaredToTheBallAhead()); }
  float SquaredToTheBallAhead() { return SquaredBetween(Position(n_), BallToMeet()); }
  float SquaredFromTheBall() const { return At<Distances>(analysis_ + kAnalysisBallDistances).Squared(n_); }
  float BallTimeToHim() const { return At<Distances>(analysis_ + kAnalysisBallTimes).Squared(n_); }  // INF: the list holds times here
  float BearingFromTheBall() const { return At<float>(analysis_ + kAnalysisFromTheBall + 4 * uint64_t(n_)); }
  float Course() { return Match::Course(Body(n_)); }
  float Difference(float a, float b) { return Call<float>(s_, pes_fn_14043A0A0, a, b); }
  bool AnotherTouchedTheBallNow() {
    const uint64_t his_name = Call<uint64_t>(s_, pes_fn_140A62FE0, At<uint64_t>(self_ + kManTeams), n_);
    const uint64_t event = Event(0);
    return At<uint64_t>(event + kEventName) != his_name && std::abs(int(At<int32_t>(event + kEventTick) - Now())) <= 1;
  }
  bool FlagOfHis() { return At<uint8_t>(Think(n_) + kPlayerAiUnknown12C8) != 0; }
  bool SideFlagForTheKeeper() const { return At<uint8_t>(team_ + kTeamUnknownB6DE) != 0; }

 private:
  uint32_t NumberOfHis() const { return NumberOf(n_); }

  const uint64_t self_;
  const uint32_t n_;
  const bool human_;
  const uint64_t team_;
};

// (the man's record, his turn, whether a human steers him) -> whether he thinks now
void ThinkNow(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  const Turn& turn = At<Turn>(s.gpr[RDX]);
  Man he(s, self, turn, uint8_t(s.gpr[R8]) != 0);
  const int every = pes::think_cadence::ThinksEvery(he);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  s.gpr[RAX] = every != pes::think_cadence::kNever && pes::think_cadence::IsHisFrame(every, At<int32_t>(match + kMatchFrame), int(turn.player));
}

// (the man's record, his turn, what he is told): a frame without a think
void GoOn(PesState& s) {
  const uint64_t self = s.gpr[RCX], told = s.gpr[R8], order = told + kToldOrder, last = self + kManLastOrder;
  const Turn& turn = At<Turn>(s.gpr[RDX]);
  const uint32_t n = At<uint32_t>(self + kManPlayer);
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48910, Main(), n), body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), n);
  const Running& running = At<Running>(motion);
  const int action = At<int32_t>(body + kMotionAction);

  bool goes_on = pes::think_cadence::StillAtIt({.action = action,
                                                .motion = int8_t(running.motion),
                                                .frame = running.frame,
                                                .contact_frame = running.contact_frame,
                                                .pre_save_is_set = At<uint8_t>(told + kToldPreSave) != 0});
  if (!turn.takes_part && action != kFreeTrainingBreak) goes_on = false;
  if (turn.drill_decides == 1) goes_on = false;

  if (!goes_on || !Call<bool>(s, pes_fn_140A6E3F0, At<int32_t>(order + kOrderMotion))) {
    Call(s, pes_fn_140A85820, order);
    std::memcpy(reinterpret_cast<void*>(last), reinterpret_cast<const void*>(order), kOrderBytesKept);
    return;
  }
  Call(s, pes_fn_140923A90, order, last);
  if (Call<int>(s, pes_fn_140A75BE0, body) == 0) Call(s, pes_fn_140A85A70, order + kOrderPace, 0);
  if (!Call<bool>(s, pes_fn_140A54220, turn.teams, n, 0)) return;
  const uint64_t teams = At<uint64_t>(self + kManTeams);
  constexpr int kTurnover = 12;  // INF: the kind of the last change of the ball's side
  constexpr uint64_t kKindTick = 0x04;
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E940, At<uint64_t>(teams + kTeamsBallEvents), kTurnover);
  const uint32_t age = uint32_t(At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame) - At<int32_t>(event + kKindTick));
  const int pace = At<int32_t>(order + kOrderPaceLevel);
  const int held = pes::think_cadence::HeldBackPace(pace, age, [&] { return Call<float>(s, pes_fn_141E532D0); });
  if (held != pace) Call(s, pes_fn_140A85A70, order + kOrderPace, held);
}

}  // namespace

PES_REPLACE_ANSWERS(140928710, ThinkNow, 1)
PES_REPLACE(14092A010, GoOn, {s.gpr[R8] + pes::think::kToldOrder, pes::think::kOrderBytesKept}, {s.gpr[RCX] + pes::think::kManLastOrder, pes::think::kOrderBytesKept})
