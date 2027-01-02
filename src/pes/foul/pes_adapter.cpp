// Where PES's judge weighs a contact: reads what foul.hpp asks for out of PES's match. Everything here knows PES's calling convention and addresses;
// nothing else in this directory does. What is known of them: docs/re/pes-re-duels-fouls.md 2.
#include <cmath>

#include "../angles.hpp"
#include "../pending_foul.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "foul.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48910) X(140A48A10) X(140A48A30) X(140A489F0) X(140A6C8F0) X(141E532D0) X(140439EF0) X(140458740) X(1405B7390) X(1405B6870)          \
  X(140A72E70) X(140A3E190) X(140A60530) X(140A62EE0) X(140A57800) X(140A62690) X(140A63F60) X(140A639A0) X(140A489D0) X(140A3AE30)          \
  X(140A74E60) X(140A627E0) X(141E532E0) X(1423E7FD0) X(140A3F570)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::foul;
using pes::AngleBetween;
using pes::At;
using pes::Call;
using pes::Wrapped;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainField = 0x2AA8;
constexpr uint64_t kMainMatch = 0x270, kMainSettings = 0x2C0, kMainModeA = 0x3B0, kMainModeB = 0x400;
constexpr uint64_t kMatchPeriod = 0x1168, kMatchFrame = 0x1198;
constexpr uint64_t kJudgePending = 0x08, kJudgePendingPoints = 0x30, kJudgeTeams = 0x3B8, kJudgeRecord = 0x3C0;
constexpr uint64_t kJudgeWarnedPoints = 0xE0, kJudgeWarnedMinute = 0x130, kJudgeWarnedPeriod = 0x270;  // a byte, a word, a word a man
constexpr int kSquadMen = 40;
constexpr uint64_t kRecordSet = 0x30, kRecordFoulKind = 0x5C;
constexpr uint64_t kJudgeBytes = 0x3C0, kRecordBytes = 0xD08;  // as far as a foul writes: the replays' moments end the record
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisSpares = 0x251F8;  // two bytes
constexpr uint64_t kTeamsBallEvents = 0xE0, kTeamAttacks = 0x254;     // -1 or 1: towards which end
constexpr uint64_t kEventPlayer = 0x04, kEventFrame = 0x10;
constexpr unsigned kEventsLookedAt = 8;
constexpr uint64_t kBallState = 0x2920;
constexpr int kBallState4 = 4;
constexpr float kBallAtHisFeet_m = 5;
constexpr uint64_t kBallHeading = 0x2944;
constexpr uint64_t kInfoMeant = 0x134, kInfoApproach = 0x12A0, kInfoGoesFor = 0x1478, kInfoClean = 0x148C, kInfoRunsInto = 0x14A0;  // INF: +0x134 he means the foul
constexpr float kNoApproach = -1;
constexpr uint64_t kMotionHeading = 0x554, kMotionPosition = 0x55C;
constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's motion never reports less: 2.5 km/h
constexpr float kKmhPerMps = 3.6f;
constexpr uint64_t kFieldBox = 1 << 11;  // of 0x140A72E70's answer: in the box this side attacks
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

// PES's packer has put an exchange of this byte into the angle's function. Nothing is known to read it; it stays as it was.
constexpr uint64_t kPackersByte = 0x14494F328, kPackersValue = 0x15B8C6059;

uint64_t Main() { return At<uint64_t>(kMatchMain); }
int SideOf(int player) { return player >= kTeamSize && player < kPlayers; }

struct Body {
  uint64_t at;
  Body(PesState& s, int player) : at(Call<uint64_t>(s, pes_fn_140A48910, Main(), player)) {}
  enum Actions { kKicks = 8, kKicksEnd = 10, kSlide = 11, kSlideOn = 12, kTackle = 13, kBlock = 14, kStagger = 16, kFall = 17, kSave56 = 56, kSave58 = 58, kSave60 = 60, kSave61 = 61, kJostle = 72 };
  int Action() const { return At<int8_t>(at + 1); }
  bool Marked(int bit) const { return At<uint64_t>(at + 8) >> bit & 1; }
  bool IsTackle() const { return Action() == kTackle || Marked(16); }
  Tackle TackleKind() const {
    switch (At<uint8_t>(at + 0x44)) {
      case 2: return Tackle::kLunge;
      case 3: return Tackle::kShoulder;
      default: return Tackle::kOther;
    }
  }
  bool IsTackleOfKind1() const { return Action() == kTackle && At<uint8_t>(at + 0x44) == 1; }
  bool IsReckless() const {
    constexpr uint8_t kKick7 = 7;
    const int a = Action();
    if (a >= kKicks && a <= kKicksEnd) return At<uint8_t>(at + 0x3C) == kKick7;
    return a == kSlide || a == kSlideOn || a == kSave56 || a == kSave61 || (a == kBlock && Marked(7));
  }
  Danger HowDangerous() const {
    if (IsReckless()) return Danger::kReckless;
    if (Action() == kTackle && Marked(6)) return Danger::kHard;
    if (!IsTackle()) return Danger::kNone;
    return TackleKind() == Tackle::kOther ? Danger::kTackle : Danger::kLight;
  }
  Victim AsVictim() const {
    if (Action() == kFall) return Victim::kFalls;
    return Action() == kStagger && Marked(30) ? Victim::kStaggers : Victim::kStandsUp;
  }
  float TackleHeading() const { return At<float>(at + 0x124); }
  uint64_t ContactPoint() const { return at + 0x64; }
};

uint64_t Motion(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A48A10, Main(), player); }
uint64_t Info(PesState& s, int player) { return Call<uint64_t>(s, pes_fn_140A489F0, Main(), player); }
float TicksPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }
float RunsTo(PesState& s, uint64_t motion) { return Wrapped(Call<float>(s, pes_fn_140458740, motion, kSlowest_mPerS / TicksPerSecond(s))); }

uint8_t AngleOf(PesState& s, const Body& his, const Body& victims, int other, int victim) {
  Approach approach = {.tackle = his.TackleKind(), .is_tackle = his.IsTackle(), .jostles_hard = his.Marked(34), .victim = victims.AsVictim()};
  if (const uint64_t info = Info(s, other); At<float>(info + kInfoApproach) != kNoApproach && At<int32_t>(info + kInfoGoesFor) == victim)
    approach.from_behind = At<float>(info + kInfoApproach);
  SlideWay slide;
  switch (his.Action()) {
    case Body::kSlide: case Body::kSlideOn: {
      approach.challenge = Challenge::kSlide;
      const uint64_t motion = Motion(s, other), victims_motion = Motion(s, victim);
      const float to_him = Wrapped(Call<float>(s, pes_fn_140439EF0, motion + kMotionPosition, victims_motion + kMotionPosition));
      const float heading = RunsTo(s, motion);
      slide = {.off_the_victim = AngleBetween(heading, to_him), .off_his_run = AngleBetween(heading, RunsTo(s, victims_motion))};
      At<uint8_t>(kPackersByte) = At<uint8_t>(kPackersValue);
      break;
    }
    case Body::kJostle: approach.challenge = Challenge::kJostle; break;
    case Body::kTackle: approach.challenge = Challenge::kStandingTackle; break;
  }
  return AnglePoints(approach, slide);
}

uint8_t SpeedOf(PesState& s, const Body& his, const Body& victims, int other, int victim) {
  struct { float x, y, z; } a, b;  // metres a tick
  Call(s, pes_fn_140A6C8F0, Motion(s, victim), reinterpret_cast<uint64_t>(&a));
  Call(s, pes_fn_140A6C8F0, Motion(s, other), reinterpret_cast<uint64_t>(&b));
  const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
  const float closing_kmh = TicksPerSecond(s) * (std::sqrt(y * y + x * x + z * z) * kKmhPerMps);
  return SpeedPoints(closing_kmh, victims.Action() == Body::kFall, his.Action() == Body::kJostle);
}

struct Event {
  uint64_t at;
  Event(PesState& s, uint64_t teams, unsigned ago) : at(Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), ago)) {}
  uint32_t Number() const { return At<uint32_t>(at); }
  uint32_t Frame() const { return At<uint32_t>(at + kEventFrame); }
  int Player(PesState& s, uint64_t teams) const {
    constexpr int kNobody = 255;
    const uint64_t who = at + kEventPlayer;  // his side, then his place in the squad
    return Call<bool>(s, pes_fn_140A60530, who) ? Call<int32_t>(s, pes_fn_140A62EE0, teams, At<uint32_t>(who), At<uint32_t>(who + 4)) : kNobody;
  }
};

uint8_t ActionOf(PesState& s, uint64_t teams, const Body& his, const Body& victims, int victim, const Contact& contact) {
  Action action = {.danger = his.HowDangerous(), .tackle = his.TackleKind(), .is_tackle = his.IsTackle(), .victim = victims.AsVictim()};
  action.stops_a_chance = contact.victim_falls && (contact.he_meant_it || action.danger == Danger::kReckless) && contact.stops_a_chance;
  uint8_t points = ActionPoints(action);
  if (action.danger != Danger::kLight) return points;
  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const bool he_falls_too = his.Action() == Body::kStagger || his.Action() == Body::kFall;
  if (const Event newest(s, teams, 0); !he_falls_too && BallEventOf(newest.Number()) == BallEvent::kKeeper && newest.Player(s, teams) == victim)
    points += MissedBallPoints(AngleBetween(his.TackleHeading(), At<float>(ball + kBallHeading)),
                               AngleBetween(his.TackleHeading(), At<float>(Motion(s, victim) + kMotionHeading)), contact.victim_falls);
  if (action.tackle != Tackle::kShoulder) return points;
  const uint64_t at = Call<uint64_t>(s, pes_fn_140A57800, ball), touch = his.ContactPoint();
  const float x = At<float>(touch) - At<float>(at), z = At<float>(touch + 8) - At<float>(at + 8);
  return WithFarBall(points, std::sqrt(z * z + x * x));
}

// How far from behind he came: PES's own measure if it took one, else by where he stands.
float FromBehind(PesState& s, uint64_t info, int other, int victim) {
  const float approach = At<float>(info + kInfoApproach);
  if (approach != kNoApproach && At<int32_t>(info + kInfoGoesFor) == victim) return approach;
  const uint64_t motion = Motion(s, victim);
  const float to_him = Call<float>(s, pes_fn_140439EF0, motion + kMotionPosition, Motion(s, other) + kMotionPosition);
  return AngleBetween(At<float>(motion + kMotionHeading), Wrapped(to_him));
}

bool KeeperIsSpared(uint64_t teams) {
  const uint64_t spares = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisSpares;
  return At<int32_t>(At<uint64_t>(Main() + kMainBall) + kBallState) == kBallState4 && (At<uint8_t>(spares) || At<uint8_t>(spares + 1));
}

// Whether his last ball event is over a third of a second old, among the newest eight.
bool LongWithoutBall(PesState& s, uint64_t teams, int victim, uint32_t frame) {
  for (unsigned ago = 0; ago < kEventsLookedAt; ++ago) {
    const Event event(s, teams, ago);
    if (frame - event.Frame() > Call<uint32_t>(s, pes_fn_141E532E0) / 3) return true;
    if (event.Player(s, teams) == victim) return false;
  }
  return false;
}

bool BallIsTheVictims(PesState& s, uint64_t teams, int victim) {
  const int owner = Call<int32_t>(s, pes_fn_140A627E0, teams, 0);
  if (owner >= 0 && owner < kPlayers && owner != victim) return false;
  const uint64_t ball = Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)), him = Motion(s, victim) + kMotionPosition;
  const float x = At<float>(ball) - At<float>(him), z = At<float>(ball + 8) - At<float>(him + 8);
  return !(z * z + x * x > kBallAtHisFeet_m * kBallAtHisFeet_m);
}

// What the match's mode leaves of a card.
Level InThisMode(PesState& s, Level level) {
  const uint64_t a = At<uint64_t>(Main() + kMainModeA), b = At<uint64_t>(Main() + kMainModeB);
  if ((a && Call<bool>(s, pes_fn_1423E7FD0, a)) || Call<bool>(s, pes_fn_140A3F570, At<uint64_t>(Main() + kMainSettings))) level = WithoutCards(level);
  return b && At<uint8_t>(b) && level != kFair ? kFoul : level;
}

// Where the judge keeps a man's last warning.
struct Warning {
  uint8_t& points;
  int32_t &minute, &period;
  Warning(PesState& s, uint64_t judge, int player) : Warning(judge, IndexOf(s, player)) {}
  Warning(uint64_t judge, int64_t man)
      : points(At<uint8_t>(judge + kJudgeWarnedPoints + man)), minute(At<int32_t>(judge + kJudgeWarnedMinute + 4 * man)),
        period(At<int32_t>(judge + kJudgeWarnedPeriod + 4 * man)) {}
  static int64_t IndexOf(PesState& s, int player) {
    const int side = SideOf(player), place = player >= 0 && player < kPlayers ? player % kTeamSize : 0;
    return side * kSquadMen + Call<int32_t>(s, pes_fn_140A3AE30, Call<uint64_t>(s, pes_fn_140A489D0, Main(), side), place);
  }
};

// Nothing where PES leaves the record as it was.
void WriteKind(uint8_t& kind, const Contact& contact, OffTheBall off_the_ball, const Body& his) {
  const auto write = [&](Kind k) { kind = uint8_t(k); };
  if (off_the_ball == OffTheBall::kFoul) return write(Kind::kOffTheBall);
  if (contact.in_the_face) return write(Kind::kFace);
  switch (his.Action()) {
    case Body::kKicks: case Body::kKicks + 1: case Body::kKicksEnd: return write(Kind::kKick);
    case Body::kSlide: case Body::kSlideOn: return write(Kind::kSlide);
    case Body::kBlock: return write(Kind::kBlock);
    case Body::kSave56: case Body::kSave58: case Body::kSave60: case Body::kSave61: return write(Kind::kKeeper);
  }
  if (!his.IsTackle()) return;
  write(his.TackleKind() == Tackle::kLunge ? Kind::kLunge : his.TackleKind() == Tackle::kShoulder ? Kind::kShoulder : Kind::kContact);
}

// (judge, the victim, the man who challenged him): makes the contact a pending foul if it is one.
void JudgeContact(PesState& s) {
  const uint64_t judge = s.gpr[RCX], teams = At<uint64_t>(At<uint64_t>(judge + kJudgeTeams)), record = At<uint64_t>(judge + kJudgeRecord);
  const int victim = int32_t(s.gpr[RDX]), other = int32_t(s.gpr[R8]);
  const Body his(s, other), victims(s, victim);
  const uint64_t info = Info(s, other);
  At<uint8_t>(record + kRecordSet) = 1;

  pes::Position spot;
  Call(s, pes_fn_1405B6870, reinterpret_cast<uint64_t>(&spot), teams, victim, other);
  const int8_t attacks = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), SideOf(victim)) + kTeamAttacks);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const uint32_t where = Call<uint32_t>(s, pes_fn_140A72E70, field, spot.x, spot.z, reinterpret_cast<uint64_t>(&attacks));
  const bool in_the_box = where & kFieldBox;
  const Contact contact = {.in_the_box = in_the_box,
                           .in_the_face = victims.Marked(29) && !in_the_box,
                           .a_card_anyway = his.IsTackleOfKind1(),
                           .stops_a_chance = Call<bool>(s, pes_fn_1405B7390, teams, victim, other),
                           .he_played_the_ball = Call<bool>(s, pes_fn_140A63F60, teams, other, 1),
                           .he_ran_into_him = Call<bool>(s, pes_fn_140A639A0, teams, other, victim),
                           .he_went_for_the_man = At<int32_t>(info + kInfoRunsInto) == victim,
                           .clean = At<uint8_t>(info + kInfoClean) == 1,
                           .keeper_is_spared = KeeperIsSpared(teams),
                           .from_behind = FromBehind(s, info, other, victim),
                           .is_keeper = Call<int32_t>(s, pes_fn_140A62690, teams, SideOf(other)) == other,
                           .blocks = his.Action() == Body::kBlock,
                           .dives_61 = his.Action() == Body::kSave61,
                           .he_meant_it = At<uint8_t>(info + kInfoMeant) != 0,
                           .victim_falls = victims.Action() == Body::kFall};
  if (IsFair(contact)) return;
  const OffTheBall off_the_ball = WithoutTheBall(contact);
  if (off_the_ball == OffTheBall::kFair) return;

  uint8_t points = uint8_t(AngleOf(s, his, victims, other, victim) + SpeedOf(s, his, victims, other, victim) +
                           ActionOf(s, teams, his, victims, victim, contact));
  Level level = LevelOf(points, in_the_box);
  const Warning warning(s, judge, other);
  const int minute = Call<int32_t>(s, pes_fn_140A74E60, teams), period = At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPeriod);
  bool warned_before = false;
  if (points && level < kYellow && warning.points && off_the_ball == OffTheBall::kNo) {
    const bool lasts = unsigned(minute - warning.minute) <= kWarningLasts_min;
    if (lasts) points = WithWarning(points, warning.points);
    const bool now_a_card = lasts && LevelOf(points, in_the_box) >= kYellow;
    if (now_a_card) level = kYellow, warned_before = warning.points == period;  // PES compares points with the period: practically never so
    if (now_a_card || !lasts) warning.points = 0, warning.minute = 0;
  }

  const Event newest(s, teams, 0), before(s, teams, 1);
  const auto touch = [&](const Event& event) {
    const int player = event.Player(s, teams);
    return Touch{.event = BallEventOf(event.Number()), .by_the_victim = player == victim, .by_his_side = SideOf(player) == SideOf(other)};
  };
  const BallStory story = StoryOf(contact, touch(newest), touch(before));
  Level certain = off_the_ball == OffTheBall::kFoul ? kFoul : CertainLevel(contact);
  if (story.his_right) level = kFair, certain = certain == kFoul ? kFair : certain;
  const uint32_t frame = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame);
  level = InTheBox(AfterTheBall(level, contact, story, BallIsTheVictims(s, teams, victim), LongWithoutBall(s, teams, victim, frame)), contact);
  level = InThisMode(s, level);
  if (certain != kFair) level = certain;
  if (level == kFair) return;

  if (level == kWarned) warning.points = points, warning.minute = minute, warning.period = period;
  if (At<uint8_t>(judge + kJudgePending) && At<uint8_t>(judge + kJudgePendingPoints) > points) return;  // a worse one waits already
  uint8_t& kind = At<uint8_t>(record + kRecordFoulKind);
  WriteKind(kind, contact, off_the_ball, his);
  pes::KeepFoul(s, judge, {.fouler = other, .victim = victim, .restart = in_the_box ? pes::kPenalty : pes::kFreeKick, .kind = pes::kDirectFoul, .level = level,
                      .points = points, .spot = in_the_box ? pes::PenaltyMark(field, spot.x) : spot, .warned_before = warned_before, .contact_kind = kind});
}

}  // namespace

PES_REPLACE(1405B7470, JudgeContact, {s.gpr[RCX], kJudgeBytes}, {pes::At<uint64_t>(s.gpr[RCX] + kJudgeRecord), kRecordBytes}, {kPackersByte, 1})
