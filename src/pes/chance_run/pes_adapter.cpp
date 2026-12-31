// Two parts of the chance run (a forward run into space, action 0x1E): what one is worth, which decides who sets off first (0x140606060), and when
// one under way is stopped (0x140607A60). Who may make one and where to is in its other two functions, still translated. See README.md.
#include <cstdint>
#include <cstring>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140609970) X(1406065B0) X(140A48A10) X(140A48910) X(140A489F0) X(14050F560) X(140A627E0) X(140A6E340) X(140A51320) X(140A401C0) X(141E532D0) \
  X(140A580A0) X(140688C00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kTeamStates;
using enum pes::runs::Run;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr float kWorth = 100.0f;                  // of every kind of chance run but the one-at-a-time, before how far forward
constexpr float kKeptAtLeast_s = 0.2f;            // a run is not stopped by the common rule so long after it began
constexpr float kRounding = 0.5f;                 // of seconds into frames

// The run's object: what the mask found out about the men.
constexpr uint64_t kTargets = 0x60, kRecords = 0x120, kRecordBytes = 0x20, kStartedFrame = 0x29C, kStarter = 0x2B8;
constexpr uint64_t kMarkedMen[] = {0x288, 0x28C, 0x290, 0x294};  // a bit a man
constexpr uint64_t kSingled = 0x298;                             // a bit a man: the one-at-a-time kind
constexpr uint64_t kTheMan[] = {0x2A4, 0x2A8, 0x2AC, 0x2B0, 0x2B4, 0x2BC, 0x2C0, 0x2C4};  // one player each

// What goes into a man's record with the worth: its kind, two words, and eight flags (OPEN what each says; the movement reads them).
struct Record {
  int32_t kind, unknown_04, unknown_08, unknown_0C;
  uint8_t flags[8];
  uint64_t unknown_18;
};
static_assert(sizeof(Record) == kRecordBytes);
constexpr uint8_t kFlagsMarkedFirst[8] = {0, 1, 1, 0, 1, 1, 1, 0}, kFlagsPlain[8] = {0, 1, 0, 0, 1, 1, 1, 0}, kFlagsBehind[8] = {1, 1, 0, 0, 1, 1, 1, 0},
                  kFlagsNamed[8] = {1, 0, 0, 0, 1, 0, 1, 0};

// The team and the men.
constexpr uint64_t kTeamHistory = 0xA2CC, kHistoryBytes = 0x34, kHistorySince = 0x04, kHistoryNow = 0x08, kTeamManRuns = 0x288, kTeamManStride = 0x40,
                   kTeamForward = 0x254, kBodyX = 0x55C, kBodyAction = 0x5D0, kMatchFrame = 0x1198, kMainTeams = 0x270 /* the match */;
constexpr uint32_t kPassGet = 5;
constexpr uint8_t kPulledBehind = 5;  // OPEN: the byte a pulling-away man leaves
constexpr uint32_t kThinkShielded = 0x13;  // OPEN: with this in his think (+0xC0) the common rule does not stop him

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
      const bool both = Call<bool>(s_, pes_fn_140609970, AddressOf(c_), player_, AddressOf(to));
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
      worth = Call<float>(s_, pes_fn_1406065B0, AddressOf(c_), player_);
      Write({.kind = 0xE}, kFlagsPlain);
    } else if (Is(kTheMan[2])) {
      Write({.kind = 0xD, .unknown_0C = 1}, kFlagsPlain);
    } else if (Is(kTheMan[3])) {
      Write({.kind = 0xF, .unknown_0C = 1}, kFlagsPlain);
    } else if (Is(kTheMan[4])) {
      Write({.kind = 0x12, .unknown_08 = 2}, kFlagsPlain);
    } else if (Is(kTheMan[5]) || Is(kTheMan[6]) || Is(kTheMan[7])) {
      Write({.kind = Is(kTheMan[5]) ? 0x14 : Is(kTheMan[6]) ? 0x15 : 0x16, .unknown_0C = 1}, kFlagsPlain);
    } else if (At<int32_t>(team_ + kTeamStates + 4 * man_) == kPullAway && At<uint8_t>(team_ + kTeamManRuns + kTeamManStride * man_) == kPulledBehind) {
      Write({}, kFlagsPlain);  // no kind: PES leaves the first half of the record empty
    }
    const float forward = float(At<int8_t>(c_.team + kTeamForward));
    return forward * At<float>(Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player_) + kBodyX) + worth;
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
  s.set_x_f32(0, Worth(s, s.gpr[RCX], At<Context>(s.gpr[RDX]), uint32_t(s.gpr[R8]), s.gpr[R9]).Reckon());
}

// Whether a chance run under way stops.
bool Stops(PesState& s, const Context& c, uint32_t player) {
  const auto think = [&] { return Call<uint64_t>(s, pes_fn_140A489F0, Main(), player); };
  if (Call<bool>(s, pes_fn_14050F560, think())) return true;  // a hand on the pad
  if (Call<uint32_t>(s, pes_fn_140A627E0, c.match_ai, 0) == player) {
    const int motion = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48910, Main(), player) + 1);
    if (!Call<bool>(s, pes_fn_140A6E340, motion)) return true;  // he has the ball
  }
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  if (Call<int>(s, pes_fn_140A51320, c.match_ai) > 1 && At<uint32_t>(body + kBodyAction) == kPassGet) return true;
  const uint64_t history = c.team + kTeamHistory + kHistoryBytes * NumberOf(player);
  const uint64_t latest = Call<uint64_t>(s, pes_fn_140A401C0, history, 0);
  const uint32_t age = At<uint32_t>(latest + kHistoryNow) - At<uint32_t>(latest + kHistorySince);
  if (age < uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * kKeptAtLeast_s + kRounding))) return false;
  if (Call<uint8_t>(s, pes_fn_140A580A0, think()) == kThinkShielded) return false;
  return Call<bool>(s, pes_fn_140688C00, c.match_ai, player, int(kChance), c.registry);  // the rule shared with three other runs
}

// (the run, what the manager handed out, the man) -> true: he stops
void ChanceStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Stops(s, c, player);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140606060, ChanceWorth, {s.gpr[RCX] + kRecords, 11 * kRecordBytes}, {s.gpr[RCX] + kStartedFrame, 4},
                            {s.gpr[RCX] + kStarter, 4})
PES_REPLACE_ANSWERS(140607A60, ChanceStops, 1)
