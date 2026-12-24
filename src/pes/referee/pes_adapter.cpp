// Where PES's judge asks whether to play advantage: reads what advantage.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 3.
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "advantage.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(14050CD70) X(140A489D0) X(140A3AF90) X(140A73E20) X(140A48A30) X(1405103E0) X(140A3E190) X(14050F580) X(140A48910) X(140A6E0F0)          \
  X(140A60530) X(140A48A10) X(140A57800) X(140A6CBD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::referee;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40;
constexpr uint64_t kJudgeHoldLeft = 0x10, kJudgeFouler = 0x14, kJudgeVictim = 0x18, kJudgeFoulKind = 0x28, kJudgeDiver = 0x48, kJudgeTeams = 0x3B8;
constexpr uint64_t kJudgeBytes = 0x3C0;
// Moments PES keeps for its replays; a foul that earns a late card has its own put in (by 0x1405103E0).
constexpr uint64_t kJudgeReplays = 0x3C0, kReplaysMoments = 0x148, kMomentsBytes = 0xBC0;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsBallEvents = 0xE0, kAnalysisBallExpected = 0x2482C;
constexpr uint64_t kTeamPlaceKinds = 0x4C00;
constexpr int kGoalkeeper = 0, kVictimState3 = 3;  // INF: he holds the ball
constexpr uint64_t kEventPlayer = 0x04, kEventBall = 0x50;  // his side first
constexpr uint64_t kAiState = 1;
constexpr uint8_t kAiState17 = 17;
constexpr uint64_t kMotionX = 0x55C, kMotionZ = 0x564;
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
int SideOf(int number) { return IsPlayer(number) && number >= kTeamSize; }
Point PointAt(uint64_t vector) { return {At<float>(vector), At<float>(vector + 8)}; }

// A yellow card PES keeps for the next stoppage when a foul is waved on.
struct LateCard {
  uint8_t waits;
  uint32_t fouler, victim;
  uint32_t place[3];
  uint32_t frame;
};
constexpr uint64_t kJudgeLateCard = 0xA8;
static_assert(sizeof(LateCard) == 0x1C);

struct Judge {
  uint64_t at;
  int Fouler() const { return At<int32_t>(at + kJudgeFouler); }
  int Victim() const { return At<int32_t>(at + kJudgeVictim); }
  int FoulKindNumber() const { return At<int32_t>(at + kJudgeFoulKind); }
  uint64_t Teams() const { return At<uint64_t>(at + kJudgeTeams); }
};

void ForgetLateCard(const Judge& judge) {
  LateCard& card = At<LateCard>(judge.at + kJudgeLateCard);
  card.waits = 0, card.fouler = card.victim = 255;
  card.place[0] = card.place[1] = 24, card.place[2] = 0, card.frame = 0;
}

bool OnTheGoalkeeper(PesState& s, const Judge& judge) {
  const int side = !SideOf(judge.Fouler()), place = IsPlayer(judge.Victim()) ? judge.Victim() % kTeamSize : 0;
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), side);
  const uint64_t man = Call<uint64_t>(s, pes_fn_140A3AF90, squad, judge.Victim());
  if (At<int32_t>(Call<uint64_t>(s, pes_fn_140A73E20, man)) != kVictimState3) return false;
  return At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side) + kTeamPlaceKinds + 4 * place) == kGoalkeeper;
}

Chase ChaseOf(PesState& s, const Judge& judge, int fouled, int fouling, uint64_t event) {
  const uint64_t him = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouled), other = Call<uint64_t>(s, pes_fn_140A48A10, Main(), fouling);
  const Point ball = PointAt(Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  float touched[4] = {};
  Call(s, pes_fn_140A6CBD0, event + kEventBall, reinterpret_cast<uint64_t>(touched));
  return {.fouled = PointAt(him + kMotionX),
          .fouling = PointAt(other + kMotionX),
          .ball = ball,
          .ball_when_touched = {touched[0], touched[2]},
          .ball_expected = PointAt(At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsAnalysis) + kAnalysisBallExpected)};
}

bool PlaysAdvantage(PesState& s, const Judge& judge) {
  const PendingFoul foul = {.kind = FoulKind(judge.FoulKindNumber()),
                            .hold = Call<uint16_t>(s, pes_fn_14050CD70, judge.at),
                            .hold_left = At<uint32_t>(judge.at + kJudgeHoldLeft),
                            .on_a_diver = At<uint8_t>(judge.at + kJudgeDiver) != 0};
  if (!MayWaveOn(foul)) return false;
  if (foul.kind == FoulKind::kDirect && OnTheGoalkeeper(s, judge)) return false;
  if (!Call<bool>(s, pes_fn_1405103E0, judge.at, 0)) return false;

  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(judge.Teams()) + kTeamsBallEvents), 0);
  const int side = SideOf(judge.Fouler());
  const int fouled = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), !side, 0), fouling = Call<int32_t>(s, pes_fn_14050F580, judge.Teams(), side, 0);
  if (!IsPlayer(fouled)) return false;
  if (!IsPlayer(fouling)) return true;
  const uint8_t ai_state = At<uint8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), fouled) + kAiState);
  if (ai_state == kAiState17 || Call<bool>(s, pes_fn_140A6E0F0, int8_t(ai_state))) return false;  // he is in no state to use it

  const LastBallEvent last = KindOfBallEvent(At<uint32_t>(event));
  const bool theirs = last == LastBallEvent::kNeutral ||
                      (last == LastBallEvent::kPlayed && Call<bool>(s, pes_fn_140A60530, event + kEventPlayer) && At<int32_t>(event + kEventPlayer) != side);
  if (!theirs) {
    ForgetLateCard(judge);
    return false;
  }
  return FouledSideIsNearer(ChaseOf(s, judge, fouled, fouling, event));
}

// (judge) -> al
void Advantage(PesState& s) {
  const bool answer = PlaysAdvantage(s, {s.gpr[RCX]});
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14050FF50, Advantage, 1, {s.gpr[RCX], kJudgeBytes},
                    {pes::At<uint64_t>(s.gpr[RCX] + kJudgeReplays) + kReplaysMoments, kMomentsBytes})
