// The chance run (a forward run into space, action 0x1E): where a man would go and what kind of run that is (0x140602600), what it is worth, which
// decides who sets off first (0x140606060), and when one under way is stopped (0x140607A60). Who may make one is still translated. See README.md.
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140609970) X(1406065B0) X(140A48A10) X(140A48910) X(140A489F0) X(14050F560) X(140A627E0) X(140A6E340) X(140A51320) X(140A401C0) X(141E532D0)   \
  X(140A580A0) X(140688C00) X(141E5D4C0) X(1405C0F00) X(14060A4D0) X(14060A750) X(14059ED10) X(14059F9A0) X(14059BA60) X(1406067C0) X(140599D90) \
  X(140A48A30) X(140606860) X(140602B20) X(140603D00) X(140608430) X(1406049B0) X(14059DC20) X(140673AD0) X(1406725F0) X(1406718F0) X(140603830) \
  X(140604490)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::StackRoom;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kTeamStates;
using pes::runs::kBodyX;
using pes::runs::kFirstWideKind;
using pes::runs::kSecondWideKind;
using pes::runs::kThirdWideKind;
using pes::runs::kBodyAction;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kHistoryBytes;
using pes::runs::kKeptAtLeast_s;
using pes::runs::kPassGet;
using pes::runs::kRecordBytes;
using pes::runs::kRounding;
using pes::runs::kTeamHistory;
using pes::runs::Record;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr float kWorth = 100.0f;                  // of every kind of chance run but the one-at-a-time, before how far forward

// The run's object: what the mask found out about the men.
constexpr uint64_t kTargets = 0x60, kRecords = 0x120, kMayBeDropped = 0x280, kStartedFrame = 0x29C, kStarted = 0x2A0,
                   kStarter = 0x2B8, kNotes = 0x280, kNotesBytes = 0x48;
constexpr uint64_t kMarkedMen[] = {0x288, 0x28C, 0x290, 0x294};  // a bit a man
constexpr uint64_t kSingled = 0x298;                             // a bit a man: the one-at-a-time kind
constexpr uint64_t kTheMan[] = {0x2A4, 0x2A8, 0x2AC, 0x2B0, 0x2B4, 0x2BC, 0x2C0, 0x2C4};  // one player each

constexpr uint8_t kFlagsMarkedFirst[8] = {0, 1, 1, 0, 1, 1, 1, 0}, kFlagsPlain[8] = {0, 1, 0, 0, 1, 1, 1, 0}, kFlagsBehind[8] = {1, 1, 0, 0, 1, 1, 1, 0},
                  kFlagsNamed[8] = {1, 0, 0, 0, 1, 0, 1, 0};

// The team and the men.
constexpr uint64_t kTeamManRuns = 0x288, kTeamManStride = 0x40,
                   kTeamForward = 0x254, kMatchFrame = 0x1198, kMainTeams = 0x270 /* the match */;
constexpr uint8_t kPulledBehind = 5;  // OPEN: the byte a pulling-away man leaves
constexpr uint64_t kPitch = 0x2AA8, kPitchWideBeyond = 0x1C;  // OPEN: how far off the middle line counts as out wide
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBallAcross = 0x24834, kAnalysisUnknown24D38 = 0x24D38;  // OPEN the second
constexpr uint64_t kRegistryRuns = 0xC3, kRunsScore = 0x1C, kRunsScoreGood = 0x20;  // spaceRun.o: the score a place must have (INF)
constexpr float kNowhere = -100.0f;                                             // as the target's height: there is none
constexpr float kBeside_m = 6.0f;                                               // across, to the ball's side
constexpr uint32_t kThinkShielded = 0x13;  // OPEN: with this in his think (+0xC0) the common rule does not stop him

// Where the man would run, asked in PES's order of one builder of places after another; the first that finds one also says what kind of run it is, by
// the note it leaves in the run's object. All the builders are still translated.
class Target {
 public:
  Target(PesState& s, uint64_t run, uint64_t out, const Context& c, uint32_t player)
      : s_(s), run_(run), out_(out), c_(c), player_(player), man_(NumberOf(player)) {}

  void Find() {
    At<uint64_t>(out_) = 0;
    At<uint32_t>(out_ + 8) = 0;
    const uint64_t runs = CallFromPesFrame<uint64_t>(s_, pes_fn_141E5D4C0, c_.registry, kRegistryRuns);
    const bool good = CallFromPesFrame<bool>(s_, pes_fn_1405C0F00, c_.match_ai, player_, int(kChance));
    const uint32_t least_score = At<uint32_t>(runs + (good ? kRunsScoreGood : kRunsScore));
    for (uint64_t marked : kMarkedMen) Unmark(marked);
    Unmark(kSingled);

    const bool keeps_off = CallFromPesFrame<bool>(s_, pes_fn_14060A4D0, AddressOf(c_), player_);
    if (CallFromPesFrame<bool>(s_, pes_fn_14060A750, AddressOf(c_), player_)) {
      const uint64_t here = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player_) + kBodyX;
      if (CallFromPesFrame<bool>(s_, pes_fn_14059ED10, c_.match_ai, player_, here, out_, 0xFF, 0x46, 1, 1)) return;
    }
    if (At<uint32_t>(run_ + kStarter) == player_) {  // he has set off: the same man goes on
      PlainPlace();
      At<uint32_t>(run_ + kStarted) = player_;
      return;
    }
    if (Is(kTheMan[5]) || Is(kTheMan[6]) || Is(kTheMan[7])) return;

    if (UnderWay() >= c_.limit) {  // no room for more: only the search that may put one of them out
      if (!Search(uint8_t(100), 0xFF, 1)) Nowhere();
      return;
    }
    if (Is(kTheMan[0])) {
      CallFromPesFrame(s_, pes_fn_1406067C0, c_.match_ai, player_, out_);
      return;
    }
    if (Is(kTheMan[1])) {
      BesideTheBall();
      return;
    }

    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);
    const int32_t state = At<int32_t>(team + kTeamStates + 4 * man_);
    if (state == kPullAway && CallFromPesFrame<bool>(s_, pes_fn_140606860, c_.match_ai, player_, out_)) return;
    if (CallFromPesFrame<bool>(s_, pes_fn_140602B20, AddressOf(c_), player_, out_)) return Mark(kMarkedMen[3]);
    if (!keeps_off && Search(uint8_t(least_score), 0xFF, 0)) return;
    if (state == kPullAway) return Nowhere();

    const bool other_way = At<uint8_t>(Analysis() + kAnalysisUnknown24D38) != 0;
    if (CallFromPesFrame<bool>(s_, pes_fn_140603D00, AddressOf(c_), player_)) return Mark(kSingled);
    if (!other_way) {
      if (CallFromPesFrame<bool>(s_, pes_fn_14059DC20, c_.match_ai, player_, out_)) {
        At<uint32_t>(run_ + kTheMan[4]) = player_;
        return;
      }
      if (CallFromPesFrame<bool>(s_, pes_fn_140673AD0, c_.match_ai, c_.registry, player_, out_)) return Mark(kMarkedMen[0]);
    }
    if (CallFromPesFrame<bool>(s_, pes_fn_140608430, run_, AddressOf(c_)) && CallFromPesFrame<bool>(s_, pes_fn_1406049B0, AddressOf(c_), player_, uint8_t(other_way))) {
      PlainPlace();
      return;
    }
    if (other_way) return Nowhere();

    const float across = std::fabs(At<float>(Analysis() + kAnalysisBallAcross));
    const float wide = At<float>(At<uint64_t>(Main() + kPitch) + kPitchWideBeyond);
    if (CallFromPesFrame<bool>(s_, across > wide ? &pes_fn_1406725F0 : &pes_fn_1406718F0, c_.match_ai, player_, out_)) return Mark(kMarkedMen[2]);
    // Two kinds with no place of their own, each for one man at a time.
    if (At<uint32_t>(run_ + kTheMan[2]) >= uint32_t(kPlayers) && CallFromPesFrame<bool>(s_, pes_fn_140603830, AddressOf(c_), player_)) {
      At<uint32_t>(run_ + kTheMan[2]) = player_;
      return;
    }
    if (At<uint32_t>(run_ + kTheMan[3]) >= uint32_t(kPlayers) && CallFromPesFrame<bool>(s_, pes_fn_140604490, AddressOf(c_), player_)) {
      At<uint32_t>(run_ + kTheMan[3]) = player_;
      return;
    }
    Nowhere();
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi); }
  bool Is(uint64_t which) const { return At<uint32_t>(run_ + which) == player_; }
  void Mark(uint64_t which) { At<uint32_t>(run_ + which) |= 1u << man_; }
  void Unmark(uint64_t which) { At<uint32_t>(run_ + which) &= ~(1u << man_); }
  void Nowhere() { At<float>(out_ + 4) = kNowhere; }
  // The place of a run already decided on, and its mark.
  void PlainPlace() {
    CallFromPesFrame(s_, pes_fn_14059F9A0, c_.match_ai, player_, out_, 0.0f);
    Mark(kMarkedMen[1]);
  }
  bool Search(uint8_t least_score, int unknown, int may_replace) {
    return CallFromPesFrame<bool>(s_, pes_fn_14059BA60, c_.match_ai, c_.registry, player_, out_, run_ + kMayBeDropped, least_score, unknown, may_replace);
  }
  int UnderWay() const {
    uint8_t n = 0;
    for (int man = 0; man < kTeamSize; ++man)
      if (At<int32_t>(c_.team + kTeamStates + 4 * man) == kChance) ++n;
    return n;
  }
  void BesideTheBall() {
    Vec3 aim{};
    aim.x = CallFromPesFrame<float>(s_, pes_fn_140599D90, c_.match_ai, c_.side);
    aim.z = (0.0f > At<float>(Analysis() + kAnalysisBallAcross) ? -1.0f : 1.0f) * kBeside_m;
    CallFromPesFrame<bool>(s_, pes_fn_14059ED10, c_.match_ai, player_, AddressOf(aim), out_, 0xFF, 0, 4, 1);
  }

  PesState& s_;
  const uint64_t run_, out_;
  const Context& c_;
  const uint32_t player_, man_;
};

// (the run, the place to fill, what the manager handed out, the man) -> the place
void ChanceTarget(PesState& s) {
  const StackRoom room(s, 0x98);
  const uint64_t out = s.gpr[RDX];
  Target(s, s.gpr[RCX], out, At<Context>(s.gpr[R8]), uint32_t(s.gpr[R9])).Find();
  s.gpr[RAX] = out;
}

class Worth {
 public:
  Worth(PesState& s, uint64_t run, const Context& c, uint32_t player, uint64_t team)
      : s_(s), run_(run), c_(c), team_(team), player_(player), man_(NumberOf(player)) {}

  float Reckon() {
    const Vec3& target = At<Vec3>(run_ + kTargets + sizeof(Vec3) * man_);
    if (0.0f > target.y) return 0.0f;  // nowhere to go
    float worth = kWorth;
    if (Marked(kMarkedMen[0])) {
      Vec3 to = target;
      const bool both = CallFromPesFrame<bool>(s_, pes_fn_140609970, AddressOf(c_), player_, AddressOf(to));
      Write({.kind = 1, .unknown_08 = both ? 2 : 0}, kFlagsMarkedFirst);
    } else if (Marked(kMarkedMen[1])) {
      Write({.kind = 2}, kFlagsPlain);
      At<uint32_t>(run_ + kStarter) = player_;
      At<uint32_t>(run_ + kStartedFrame) = At<uint32_t>(At<uint64_t>(Main() + kMainTeams) + kMatchFrame);
    } else if (Marked(kMarkedMen[2])) {
      Write({.kind = 3}, kFlagsMarkedFirst);
    } else if (Marked(kMarkedMen[3])) {
      Write({.kind = 4, .unknown_0C = 1}, kFlagsBehind);
    } else if (Is(kTheMan[0])) {
      Write({.kind = 0xB, .unknown_0C = 1}, kFlagsNamed);
    } else if (Is(kTheMan[1])) {
      Write({.kind = 0x10, .unknown_0C = 1}, kFlagsBehind);
    } else if (Marked(kSingled)) {
      worth = CallFromPesFrame<float>(s_, pes_fn_1406065B0, AddressOf(c_), player_);
      Write({.kind = 0xE}, kFlagsPlain);
    } else if (Is(kTheMan[2])) {
      Write({.kind = 0xD, .unknown_0C = 1}, kFlagsPlain);
    } else if (Is(kTheMan[3])) {
      Write({.kind = 0xF, .unknown_0C = 1}, kFlagsPlain);
    } else if (Is(kTheMan[4])) {
      Write({.kind = 0x12, .unknown_08 = 2}, kFlagsPlain);
    } else if (Is(kTheMan[5]) || Is(kTheMan[6]) || Is(kTheMan[7])) {
      Write({.kind = Is(kTheMan[5]) ? kFirstWideKind : Is(kTheMan[6]) ? kSecondWideKind : kThirdWideKind, .unknown_0C = 1}, kFlagsPlain);
    } else if (At<int32_t>(team_ + kTeamStates + 4 * man_) == kPullAway && At<uint8_t>(team_ + kTeamManRuns + kTeamManStride * man_) == kPulledBehind) {
      Write({}, kFlagsPlain);  // no kind: PES leaves the first half of the record empty
    }
    const float forward = float(At<int8_t>(c_.team + kTeamForward));
    return forward * At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player_) + kBodyX) + worth;
  }

 private:
  bool Marked(uint64_t which) const { return At<int32_t>(run_ + which) >> man_ & 1; }
  bool Is(uint64_t which) const { return At<uint32_t>(run_ + which) == player_; }
  void Write(Record record, const uint8_t (&flags)[8]) {
    std::memcpy(record.flags, flags, sizeof record.flags);
    At<Record>(run_ + kRecords + kRecordBytes * man_) = record;
  }

  PesState& s_;
  const uint64_t run_;
  const Context& c_;
  const uint64_t team_;
  const uint32_t player_, man_;
};

// (the run, what the manager handed out, the man, the team) -> the worth
void ChanceWorth(PesState& s) {
  const StackRoom room(s, 0x68);
  s.set_x_f32(0, Worth(s, s.gpr[RCX], At<Context>(s.gpr[RDX]), uint32_t(s.gpr[R8]), s.gpr[R9]).Reckon());
}

// Whether a chance run under way stops.
bool Stops(PesState& s, const Context& c, uint32_t player) {
  const auto think = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player); };
  if (CallFromPesFrame<bool>(s, pes_fn_14050F560, think())) return true;  // a hand on the pad
  if (CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0) == player) {
    const int motion = At<int8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), player) + 1);
    if (!CallFromPesFrame<bool>(s, pes_fn_140A6E340, motion)) return true;  // he has the ball
  }
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  if (CallFromPesFrame<int>(s, pes_fn_140A51320, c.match_ai) > 1 && At<uint32_t>(body + kBodyAction) == kPassGet) return true;
  const uint64_t history = c.team + kTeamHistory + kHistoryBytes * NumberOf(player);
  const uint64_t latest = CallFromPesFrame<uint64_t>(s, pes_fn_140A401C0, history, 0);
  const uint32_t age = At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
  if (age < uint32_t(int64_t(CallFromPesFrame<float>(s, pes_fn_141E532D0) * kKeptAtLeast_s + kRounding))) return false;
  if (CallFromPesFrame<uint8_t>(s, pes_fn_140A580A0, think()) == kThinkShielded) return false;
  return CallFromPesFrame<bool>(s, pes_fn_140688C00, c.match_ai, player, int(kChance), c.registry);  // the rule shared with three other runs
}

// (the run, what the manager handed out, the man) -> true: he stops
void ChanceStops(PesState& s) {
  const StackRoom room(s, 0x28);
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Stops(s, c, player);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140606060, ChanceWorth, {s.gpr[RCX] + kRecords, 11 * kRecordBytes}, {s.gpr[RCX] + kStartedFrame, 4},
                            {s.gpr[RCX] + kStarter, 4})
PES_REPLACE_ANSWERS(140607A60, ChanceStops, 1)
PES_REPLACE_ANSWERS(140602600, ChanceTarget, 8, {s.gpr[RDX], sizeof(Vec3)}, {s.gpr[RCX] + kNotes, kNotesBytes})
