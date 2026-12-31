// Where PES's judge stops play and writes down what comes next. Reads what restart.hpp asks for out of PES's match and fills the match's record.
// Everything here knows PES's calling convention and addresses; nothing else in this directory does. What is known of them:
// docs/re/pes-re-duels-fouls.md 2.1, 2.7.
#include <cmath>
#include <cstring>

#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "restart.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(1423E7FD0) X(140A48A30) X(140A489D0) X(140A489F0) X(140A92C80) X(140A3AE30) X(140A3E190) X(140A60530) X(140A62EE0) X(140A62EA0)          \
  X(140A62FE0) X(140A6CD70) X(14050CDA0) X(140A3CED0) X(140A63090)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::restart;
using pes::At;
using pes::Call;
using pes::CallFromPesFrame;
using pes::PendingFoul;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainModeA = 0x3B0, kMainModeB = 0x400, kMainField = 0x2AA8;
constexpr uint64_t kMatchFrame = 0x1198, kMatchTaker = 0x173C, kMatchKind = 0x1775;
constexpr uint8_t kKind24 = 24;  // INF: a training; PES's numbers for the kinds of match: 0 an ordinary one
constexpr uint64_t kBallNow = 0x88;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfWidth = 0x04, kFieldGoalAreaLine = 0x10, kFieldGoalAreaHalfWidth = 0x14, kFieldPenaltyMark = 0x20;
constexpr uint64_t kInfoLeftFooted = 0xA4;  // INF
constexpr uint64_t kTeamAttacks = 0x254, kTeamThrowers[] = {0x87A5, 0x87B9, 0x87CD};  // INF: is there somebody to throw it in
constexpr uint64_t kTeamsBallEvents = 0xE0, kEventsLastSide = 0x180700, kEventPlayer = 0x04, kEventFrame = 0x10;
constexpr unsigned kEventsLookedAt = 8;
constexpr uint64_t kEventBytes = 0x64;

constexpr uint64_t kJudgePending = 0x08, kJudgeAdvantage = 0x0C, kJudgeHold = 0x10, kJudgeFoul = 0x14, kJudgeUnknownA0 = 0xA0, kJudgeBallOut = 0xCC, kJudgeWarnedMinute = 0x130,
                   kJudgeTeams = 0x3B8, kJudgeRecord = 0x3C0;
constexpr uint64_t kJudgeBytes = 0x3C0, kRecordBytes = 0xD10;
constexpr uint64_t kPackersWord = 0x15B42757C;  // its packer keeps a value there; nothing is known to read it
constexpr uint64_t kModeController = 0x143704E38, kControllerWhistle = 0x82, kModeNumber = 0x1437050D0;
constexpr int kMode6 = 6;
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255, kSquadMen = 40;

// Why play stopped, PES's numbers.
enum class Reason { kNone = 0, kGoal = 3, kBallOut = 4, kFoul = 5 };

// The match's record of the stoppage: everything that comes after reads it, from the referee's gesture to the restart.
struct Record {
  int32_t restart, side;
  Spot spot, spot_again;
  int32_t reason;
  uint8_t goal_line;
  uint8_t unknown_25[3];
  int32_t unknown_28;
  uint8_t unknown_2C[8];
  int32_t foul_kind, card, fouler, victim, foulers_pad, victims_pad;
  uint32_t foul_frame;
  uint8_t called_back, offside_goal, unknown_52[2];
  float offside_line;
  uint32_t moment;
  uint8_t contact_kind, unknown_5D[3];
  int32_t offside_degree;
  uint8_t warned_before;
};
static_assert(offsetof(Record, spot_again) == 0x14 && offsetof(Record, foul_kind) == 0x34 && offsetof(Record, foul_frame) == 0x4C);
static_assert(offsetof(Record, moment) == 0x58 && offsetof(Record, warned_before) == 0x64);
constexpr uint64_t kRecordGoalSide = 0x7C, kRecordGoal = 0x80, kRecordAssist = kRecordGoal + kEventBytes, kRecordWarnedMinute = 0x68;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
bool IsPlayer(int number) { return number >= 0 && number < kPlayers; }
int SideOf(int player) { return player >= kTeamSize && player < kPlayers; }
uint64_t Team(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
float Attacks(PesState& s, int side) { return At<int8_t>(Team(s, side) + kTeamAttacks); }
const Spot& Ball() { return At<Spot>(At<uint64_t>(Main() + kMainBall) + kBallNow); }
Record& RecordOf(uint64_t judge) { return At<Record>(At<uint64_t>(judge + kJudgeRecord)); }
uint64_t TeamsOf(uint64_t judge) { return At<uint64_t>(At<uint64_t>(judge + kJudgeTeams)); }
bool IsOnline() {
  const uint64_t b = At<uint64_t>(Main() + kMainModeB);
  return b && At<uint8_t>(b);
}

Field ThePitch() {
  const uint64_t f = At<uint64_t>(Main() + kMainField);
  return {.half_length = At<float>(f + kFieldHalfLength), .half_width = At<float>(f + kFieldHalfWidth), .goal_area_line = At<float>(f + kFieldGoalAreaLine),
          .goal_area_half_width = At<float>(f + kFieldGoalAreaHalfWidth), .penalty_mark = At<float>(f + kFieldPenaltyMark)};
}

Corner CornerFor(PesState& s, const Spot& ball) {
  const int taker = At<int32_t>(Match() + kMatchTaker);
  if (!IsPlayer(taker)) return {};
  const float angle = CornerAngle(ball, At<uint8_t>(Call<uint64_t>(s, pes_fn_140A489F0, Main(), taker) + kInfoLeftFooted) != 0);
  return {.has_taker = true,
          .step_x = Call<float>(s, pes_fn_140A92C80, angle, kCornerStep_m),
          .step_z = Call<float>(s, pes_fn_140A92C80, angle + kQuarterTurn, kCornerStep_m)};
}

struct Stoppage {
  int side = 0;  // whose restart it is
  Restart restart = Restart::kNone;
  Reason reason = Reason::kNone;
  const Spot* foul = nullptr;  // else where the ball went out
  int foul_kind = 0, fouler = kNobody, victim = kNobody;
};

// What the kind of match makes of it: a training begins again from the centre.
void ForThisMatch(PesState& s, uint64_t judge, Stoppage& stop) {
  const uint64_t a = At<uint64_t>(Main() + kMainModeA);
  if (IsOnline() || (a && Call<bool>(s, pes_fn_1423E7FD0, a))) {
    if (stop.reason == Reason::kNone) At<uint32_t>(judge + kJudgeBallOut) = 0;
    return;
  }
  const uint8_t kind = At<uint8_t>(Match() + kMatchKind);
  if (kind == 0 || (kind >= 8 && kind <= 10)) return;
  if (At<int32_t>(kModeNumber) != kMode6) stop.side = 0;
  if (stop.reason == Reason::kGoal) stop.reason = Reason::kBallOut;
  if (kind < 18 || kind > 22) stop.restart = Restart::kKickOff;
}

// Returns what PES's leaves in rdx, which the whistle's packer keeps: the side it gave the restart to, or without a restart the kind of match.
int Stop(PesState& s, uint64_t judge, Stoppage stop) {
  if (!At<uint64_t>(judge + kJudgeTeams)) return stop.side;
  ForThisMatch(s, judge, stop);
  if (stop.restart != Restart::kNone) {
    const Field field = ThePitch();
    const Spot ball = Ball();
    Record& record = RecordOf(judge);
    record.spot = record.spot_again =
        stop.foul ? WhereTheFoulWas(stop.restart, field, *stop.foul, Attacks(s, stop.side))
                  : WhereTheBallWentOut(stop.restart, field, ball, stop.restart == Restart::kCorner ? CornerFor(s, ball) : Corner{});
    record.reason = int(stop.reason), record.restart = int(stop.restart), record.side = stop.side;
    record.victim = stop.victim, record.fouler = stop.fouler, record.foul_kind = stop.foul_kind;
    record.unknown_28 = At<int32_t>(judge + kJudgeUnknownA0);
    At<int32_t>(judge + kJudgeUnknownA0) = kNobody;
    At<uint8_t>(At<uint64_t>(kModeController) + kControllerWhistle) = 0;
  }
  At<uint32_t>(judge + kJudgeAdvantage) = At<uint32_t>(judge + kJudgeHold) = 0;
  At<uint8_t>(judge + kJudgePending) = 0;
  return stop.restart == Restart::kNone ? At<uint8_t>(Match() + kMatchKind) : stop.side;
}

// (judge, side, restart, reason, spot, foul's kind, fouler, victim)
void StopPlay(PesState& s) {
  const uint64_t arguments = s.gpr[RSP] + 0x28;  // the fifth and on, above the return address and the four registers' slots
  Stop(s, s.gpr[RCX],
       {.side = int32_t(s.gpr[RDX]), .restart = Restart(int32_t(s.gpr[R8])), .reason = Reason(int32_t(s.gpr[R9])),
        .foul = reinterpret_cast<const Spot*>(At<uint64_t>(arguments)), .foul_kind = At<int32_t>(arguments + 8), .fouler = At<int32_t>(arguments + 16),
        .victim = At<int32_t>(arguments + 24)});
}

int CardFor(const PendingFoul& foul) {
  constexpr int kOffside = 1, kKind4 = 4, kPlain = 1, kYellow = 3;
  if (IsOnline()) return kPlain;
  switch (foul.kind) {
    case kOffside: case kKind4: return kPlain;
    case pes::kDirectFoul: return foul.level;
    case pes::kSimulation: return kYellow;
    default: return 0;
  }
}

// (judge, the foul)
void WhistleFoul(PesState& s) {
  const uint64_t judge = s.gpr[RCX];
  const PendingFoul foul = At<PendingFoul>(s.gpr[RDX]);
  const Spot& spot = reinterpret_cast<const Spot&>(foul.spot);
  Record& record = RecordOf(judge);
  At<uint32_t>(kPackersWord) = Stop(s, judge, {.side = !SideOf(foul.fouler), .restart = Restart(foul.restart), .reason = Reason::kFoul, .foul = &spot,
                                               .foul_kind = foul.kind, .fouler = foul.fouler, .victim = foul.victim});
  record.foulers_pad = foul.foulers_pad, record.victims_pad = foul.victims_pad;
  record.foul_frame = foul.frame, record.moment = foul.moment, record.warned_before = foul.warned_before;
  record.offside_line = foul.offside_line, record.offside_degree = foul.offside_degree;
  const int side = SideOf(foul.fouler), place = IsPlayer(foul.fouler) ? foul.fouler % kTeamSize : 0;
  const int64_t man = side * kSquadMen + Call<int32_t>(s, pes_fn_140A3AE30, Call<uint64_t>(s, pes_fn_140A489D0, Main(), side), place);
  At<int32_t>(At<uint64_t>(judge + kJudgeRecord) + kRecordWarnedMinute) = At<int32_t>(judge + kJudgeWarnedMinute + 4 * man);
  record.card = CardFor(foul);
}

void BallOverTheGoalLine(PesState& s, uint64_t judge) {
  constexpr uint64_t kTrainingOn = 0x08, kTrainingGoesOn = 0x94;
  if (At<uint8_t>(Match() + kMatchKind) == kKind24) {
    const uint64_t training = Call<uint64_t>(s, pes_fn_140A63090, TeamsOf(judge));
    if (At<uint8_t>(training + kTrainingOn) && !At<uint8_t>(training + kTrainingGoesOn)) return;
  }
  const int last = At<int32_t>(At<uint64_t>(TeamsOf(judge) + kTeamsBallEvents) + kEventsLastSide);
  Stop(s, judge, {.side = last == 0, .restart = OverTheGoalLine(Ball().x, Attacks(s, last)), .reason = Reason::kBallOut});
}

// (judge)
void CornerOrGoalKick(PesState& s) { BallOverTheGoalLine(s, s.gpr[RCX]); }

// (judge)
void ThrowIn(PesState& s) {
  const uint64_t judge = s.gpr[RCX];
  if (!At<uint64_t>(judge + kJudgeTeams)) return;
  const uint64_t teams = TeamsOf(judge), events = At<uint64_t>(teams + kTeamsBallEvents);
  int side = At<int32_t>(events + kEventsLastSide) == 0;
  for (unsigned ago = 0; ago < kEventsLookedAt; ++ago) {  // the last man who played it before this tick
    const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, events, ago), who = event + kEventPlayer;
    if (At<uint32_t>(event + kEventFrame) == At<uint32_t>(Match() + kMatchFrame) || !Call<bool>(s, pes_fn_140A60530, who)) continue;
    const int player = Call<int32_t>(s, pes_fn_140A62EE0, teams, At<uint32_t>(who), At<uint32_t>(who + 4));
    if (!IsPlayer(player)) continue;
    side = !SideOf(player);
    break;
  }
  uint8_t throwers = 0;
  for (const uint64_t at : kTeamThrowers) throwers += At<uint8_t>(Team(s, side) + at);
  if (!throwers && !IsOnline()) side = !side;
  Stop(s, judge, {.side = side, .restart = Restart::kThrowIn, .reason = Reason::kBallOut});
}

// The goal and what led to it, for the scorers and the replay. PES makes both events on its stack: bytes it never sets go into the record with them,
// so they are made where PES's function has them.
struct PesFrame {
  uint64_t bytes, goal;  // below the return address; of the goal's event above the frame's end
};
constexpr PesFrame kGoalFrame{0x1B8, 0x40}, kOffsideGoalFrame{0x198, 0x30};

class GoalEvents {
 public:
  GoalEvents(PesState& s, uint64_t judge, const PesFrame& frame) : s_(s), judge_(judge), rsp_(s.gpr[RSP]), goal(rsp_ - frame.bytes + frame.goal) {
    s.gpr[RSP] = rsp_ - frame.bytes;
    CallFromPesFrame(s, pes_fn_140A6CD70, goal);
    CallFromPesFrame(s, pes_fn_14050CDA0, goal, At<uint64_t>(judge + kJudgeTeams));
  }
  ~GoalEvents() { s_.gpr[RSP] = rsp_; }
  uint64_t Scorer() const { return goal + kEventPlayer; }  // his side, his place in the squad
  void MakeAssist(bool look) {
    CallFromPesFrame(s_, pes_fn_140A6CD70, Assist());
    if (!look) return;
    const uint64_t teams = TeamsOf(judge_);
    const int scorer = CallFromPesFrame<int32_t>(s_, pes_fn_140A62EA0, teams, At<uint64_t>(Scorer()));
    const uint64_t who = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62FE0, teams, scorer);
    CallFromPesFrame(s_, pes_fn_140A3CED0, Assist(), Assist() + kRoom, At<uint64_t>(teams + kTeamsBallEvents), who);
  }
  void Write(int side) const {
    const uint64_t record = At<uint64_t>(judge_ + kJudgeRecord);
    At<int32_t>(record + kRecordGoalSide) = side;
    std::memcpy(&At<uint8_t>(record + kRecordGoal), &At<uint8_t>(goal), kEventBytes);
    std::memcpy(&At<uint8_t>(record + kRecordAssist), &At<uint8_t>(Assist()), kEventBytes);
  }

 private:
  static constexpr uint64_t kRoom = 0x70;
  uint64_t Assist() const { return goal + kRoom; }
  PesState& s_;
  uint64_t judge_, rsp_;

 public:
  uint64_t goal;
};

// (judge, the side that scored)
void Goal(PesState& s) {
  const uint64_t judge = s.gpr[RCX];
  const int side = int32_t(s.gpr[RDX]);
  RecordOf(judge).goal_line = 1;
  if (At<uint8_t>(Match() + kMatchKind)) return BallOverTheGoalLine(s, judge);
  {
    GoalEvents events(s, judge, kGoalFrame);
    events.MakeAssist(At<int32_t>(events.Scorer()) == side);  // no assist to an own goal
    events.Write(side);
  }
  Stop(s, judge, {.side = side == 0, .restart = Restart::kKickOff, .reason = Reason::kGoal});
}

// (judge): the ball went in, but the pending foul was the scorer's offside.
void OffsideGoal(PesState& s) {
  const uint64_t judge = s.gpr[RCX];
  constexpr int kOffside = 1;
  const PendingFoul& foul = At<PendingFoul>(judge + kJudgeFoul);
  if (foul.kind != kOffside) return;
  GoalEvents events(s, judge, kOffsideGoalFrame);
  if (At<uint64_t>(events.Scorer()) != CallFromPesFrame<uint64_t>(s, pes_fn_140A62FE0, TeamsOf(judge), foul.fouler)) return;
  events.MakeAssist(true);
  events.Write(SideOf(foul.fouler));
  RecordOf(judge).offside_goal = 1;
}

}  // namespace

#define JUDGE_AND_RECORD {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes}, {pes::At<uint64_t>(kModeController) + kControllerWhistle, 1}
PES_REPLACE(14050E770, StopPlay, JUDGE_AND_RECORD)
PES_REPLACE(14050EC90, WhistleFoul, JUDGE_AND_RECORD, {kPackersWord, 4})
PES_REPLACE(14050E020, CornerOrGoalKick, JUDGE_AND_RECORD)
PES_REPLACE(14050E320, ThrowIn, JUDGE_AND_RECORD)
PES_REPLACE(14050E110, Goal, JUDGE_AND_RECORD)
PES_REPLACE(14050B2D0, OffsideGoal, JUDGE_AND_RECORD)
