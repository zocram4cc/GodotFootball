// Where PES reckons a player's strength: reads what stamina.hpp asks for out of PES's match and writes the results back. Everything here knows
// PES's calling convention and addresses; nothing else in this directory does. What is known of them: docs/re/pes-re-stamina-drain.md.
#include <algorithm>
#include <cmath>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "stamina.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48A30) X(140A489D0) X(140A48910) X(140A48A10) X(140A3AF60) X(141B59E20) X(141F9C3B0) X(1423E7FD0) X(140A58350) X(140A592C0)          \
  X(140A58450) X(140A595C0) X(140A580B0) X(140A58F60) X(140A581B0) X(140A581C0) X(140A3E7D0) X(140A60530) X(140A75BE0) X(140A63950)          \
  X(14043B870) X(140A55570) X(140A6E300) X(140A401C0) X(140CA1A50) X(141E532D0) X(141E532E0) X(140A627E0) X(140A6C6D0) X(14092B950) X(140923060)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::stamina;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8;
constexpr uint64_t kMainFormation = 0x180, kMainMatch = 0x270, kMainSettings = 0x2C0, kMainModeA = 0x3B0, kMainModeB = 0x400;
constexpr uint64_t kSettingsMatchLength = 0x58;
constexpr uint64_t kMatchPlay = 0x116C, kMatchPeriod = 0x1168, kMatchBreakStep = 0x11A8, kMatchStatus = 0x1574, kMatchOnPitch = 0x1748,
                   kMatchKind = 0x1775;
constexpr int kInPlay = 1, kStopped = 2, kStatusPeriodOver = 1, kBreakStep = 2, kPeriodHalfTime = 2, kPeriodExtraTime = 4;
constexpr uint8_t kKindsWithoutStamina[] = {8, 10};
constexpr uint64_t kPlayerNumber = 0x18, kPlayerAction = 0x698, kPlayerTeams = 0x7E0, kPlayerEnergyCopy = 0x1A484;
constexpr uint64_t kTeamsBall = 0xE0;
constexpr uint64_t kTeamFlags = 0x100, kTeamPlaceKinds = 0x4C00, kTeamActionClocks = 0xA2CC, kActionClockBytes = 0x34;
constexpr uint64_t kRecordAbility = 0x35, kRecordForm = 0x58, kRecordFreshness = 0x5D;
constexpr uint64_t kAiState = 1, kAiWord = 0x1A;
constexpr int kActionOnTheBall = 3, kAction37 = 37, kAction52 = 52;
constexpr int kInstructionPress = 13, kInstructionSpared = 15, kWholeTeam = 0xFF;
constexpr int kNoPlace = 24, kForwards = 3;
constexpr int kOptionStamina = 39;
constexpr float kSlowest_mPerS = 0.6944444179534912f;  // PES's motion never reports less: 2.5 km/h

constexpr uint64_t kStrengthTouched = 0x61;  // of the strength record: a byte the tick clears first
constexpr uint64_t kStrengthBytes = 0x128;   // up to the end of the breath
constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize;

uint64_t Main() { return At<uint64_t>(kMatchMain); }

struct Player {
  uint64_t at;
  int Number() const { return At<int32_t>(at + kPlayerNumber); }
  bool InTheMatch() const { return Number() >= 0 && Number() < kPlayers; }
  int Side() const { return InTheMatch() && Number() >= kTeamSize; }
  int Place() const { return InTheMatch() ? Number() % kTeamSize : 0; }
  int Action() const { return At<int32_t>(at + kPlayerAction); }
  uint64_t Teams() const { return At<uint64_t>(at + kPlayerTeams); }
  uint64_t Team(PesState& s) const { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), Side()); }
  int PlaceKind(PesState& s) const { return At<int32_t>(Team(s) + kTeamPlaceKinds + 4 * Place()); }
};

// PES keeps the three numbers scrambled, with a check sum; its own functions read and write them, and keep them within the tank.
struct Strength {
  uint64_t at;
  int Energy(PesState& s) const { return Call<int32_t>(s, pes_fn_140A58350, at); }
  void SetEnergy(PesState& s, int v) const { Call(s, pes_fn_140A592C0, at, uint32_t(v)); }
  int Tank(PesState& s) const { return Call<int32_t>(s, pes_fn_140A58450, at); }
  void SetTank(PesState& s, int v) const { Call(s, pes_fn_140A595C0, at, uint32_t(v)); }
  int Breath(PesState& s) const { return Call<int32_t>(s, pes_fn_140A580B0, at); }
  void SetBreath(PesState& s, int v) const { Call(s, pes_fn_140A58F60, at, uint32_t(v)); }
  int FullBreath(PesState& s) const { return Call<int32_t>(s, pes_fn_140A581B0, at); }
  int BreathPercent(PesState& s) const { return Call<int8_t>(s, pes_fn_140A581C0, at); }
};

float MatchLength() { return At<float>(At<uint64_t>(Main() + kMainSettings) + kSettingsMatchLength); }
float TicksPerSecond(PesState& s) { return Call<float>(s, pes_fn_141E532D0); }

// (player, his strength): before the match
void Fill(PesState& s) {
  const Player player{s.gpr[RCX]};
  const Strength strength{s.gpr[RDX]};
  const int kind = player.PlaceKind(s);
  const uint64_t squad = Call<uint64_t>(s, pes_fn_140A489D0, Main(), player.Side());
  const uint64_t member = Call<uint64_t>(s, pes_fn_140A3AF60, squad, player.Place());
  const uint64_t record = Call<uint64_t>(s, pes_fn_141B59E20, member);
  strength.SetTank(s, TankSize(At<uint8_t>(record + kRecordAbility), Form(At<int32_t>(record + kRecordForm)), kind, MatchLength()));
  strength.SetEnergy(s, EnergyAtStart(strength.Tank(s), At<uint8_t>(record + kRecordFreshness)));
  strength.SetBreath(s, strength.FullBreath(s));
  At<int32_t>(player.at + kPlayerEnergyCopy) = strength.Energy(s);
}

float Speed_kmh(PesState& s, const Player& player, float ticks_per_second) {
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player.Number());
  float room[4] = {};
  s.set_x_f32(2, kSlowest_mPerS / ticks_per_second);  // the third argument, a float
  const float* v = &At<float>(Call<uint64_t>(s, pes_fn_140A6C6D0, motion, reinterpret_cast<uint64_t>(room)));  // metres a tick
  return ticks_per_second * 60.0f * 60.0f / 1000.0f * std::sqrt(v[1] * v[1] + v[0] * v[0] + v[2] * v[2]);
}

// (player, his strength): every tick
void Breathe(PesState& s) {
  const Player player{s.gpr[RCX]};
  const Strength strength{s.gpr[RDX]};
  const float ticks = TicksPerSecond(s);
  const bool has_ball = Call<int32_t>(s, pes_fn_140A627E0, player.Teams(), 0) == player.Number();
  const int change = BreathChange({.speed_kmh = Speed_kmh(s, player, ticks), .has_ball = has_ball}, ticks);
  strength.SetBreath(s, std::max(strength.Breath(s) + change, 0));
}

// (player, period, his strength): in a break
void Recover(PesState& s) {
  const Player player{s.gpr[RCX]};
  const int period = int32_t(s.gpr[RDX]);
  const Strength strength{s.gpr[R8]};
  int energy = strength.Energy(s);
  if (period == kPeriodHalfTime || period == kPeriodExtraTime)
    energy += EnergyFromBreak(period == kPeriodHalfTime ? Break::kHalfTime : Break::kExtraTime, player.PlaceKind(s), MatchLength());
  strength.SetEnergy(s, energy);
  At<int32_t>(player.at + kPlayerEnergyCopy) = energy;
}

bool SideHasBall(PesState& s, const Player& player) {
  uint64_t holder[2] = {};  // his side first
  const uint64_t at = reinterpret_cast<uint64_t>(holder);
  Call(s, pes_fn_140A3E7D0, At<uint64_t>(player.Teams() + kTeamsBall), at, 0);
  return Call<bool>(s, pes_fn_140A60530, at) && At<int32_t>(at) == player.Side();
}

bool HasToPress(PesState& s, const Player& player) {
  if (!Call<bool>(s, pes_fn_140A63950, player.Teams(), player.Side(), kInstructionPress, kWholeTeam)) return false;
  if (Call<bool>(s, pes_fn_140A63950, player.Teams(), player.Side(), kInstructionSpared, player.Number())) return false;
  const uint64_t formation = At<uint64_t>(Main() + kMainFormation);
  const int place = Call<int32_t>(s, pes_fn_14043B870, formation, player.Number());
  return place == kNoPlace || Call<int32_t>(s, pes_fn_140A55570, formation, place) != kForwards;
}

Load LoadOf(PesState& s, const Player& player, const Strength& strength) {
  const uint64_t ai = Call<uint64_t>(s, pes_fn_140A48910, Main(), player.Number());
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player.Number());
  const uint64_t team = player.Team(s);
  const int ai_state = At<int8_t>(ai + kAiState), action = player.Action();
  const bool ai_unset = At<uint16_t>(ai + kAiWord) == 0;
  Load load = {.pace = Pace(Call<int32_t>(s, pes_fn_140A75BE0, motion)),
               .breath_percent = strength.BreathPercent(s),
               .side_has_ball = SideHasBall(s, player),
               .action_52 = action == kAction52,
               .team_presses = HasToPress(s, player),
               .ai_state_costs = Call<bool>(s, pes_fn_140A6E300, ai_state),
               .out_of_the_match = At<int32_t>(team + kTeamFlags + 4 * player.Place()) == 1};
  load.action_3_on_the_ball = load.side_has_ball && action == kActionOnTheBall;
  load.ai_state_16_unset = !load.ai_state_costs && ai_state == 16 && ai_unset;
  load.ai_state_17_unset = !load.ai_state_costs && ai_state == 17 && ai_unset;
  if (action == kAction37) {
    const uint64_t clock = Call<uint64_t>(s, pes_fn_140A401C0, team + kTeamActionClocks + kActionClockBytes * player.Place(), 0);
    load.action_37_just_begun = At<int32_t>(clock + 8) - At<int32_t>(clock + 4) == 1;
  }
  return load;
}

// (player, his strength): every tick, in play and in the breaks
void Tick(PesState& s) {
  const Player player{s.gpr[RCX]};
  const Strength strength{s.gpr[RDX]};
  At<uint8_t>(strength.at + kStrengthTouched) = 0;

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint64_t mode_b = At<uint64_t>(Main() + kMainModeB), mode_a = At<uint64_t>(Main() + kMainModeA);
  if (mode_b && Call<bool>(s, pes_fn_141F9C3B0, mode_b)) return;
  if (mode_a && Call<bool>(s, pes_fn_1423E7FD0, mode_a)) return;
  for (const uint8_t kind : kKindsWithoutStamina)
    if (At<uint8_t>(match + kMatchKind) == kind) return;
  if (!player.InTheMatch() || !At<uint8_t>(match + kMatchOnPitch + player.Number())) return;

  Call(s, pes_fn_14092B950, player.at, strength.at);

  const int play = At<int32_t>(match + kMatchPlay), period = At<int32_t>(match + kMatchPeriod);
  if (play == kInPlay) {
    const int energy = strength.Energy(s);
    const int change = EnergyChange(LoadOf(s, player, strength), TicksPerSecond(s), Call<int32_t>(s, pes_fn_141E532E0));
    if (Call<bool>(s, pes_fn_140CA1A50, kOptionStamina)) strength.SetEnergy(s, EnergyLeft(energy, change));
  } else if (play == kStopped && At<int32_t>(match + kMatchStatus) == kStatusPeriodOver && At<int32_t>(match + kMatchBreakStep) == kBreakStep &&
             (period == kPeriodHalfTime || period == kPeriodExtraTime)) {
    Call(s, pes_fn_140923060, player.at, period, strength.at);
  }
}

}  // namespace

PES_REPLACE(140922DD0, Fill, {s.gpr[RDX], kStrengthBytes}, {s.gpr[RCX] + kPlayerEnergyCopy, 4})
PES_REPLACE(14092B950, Breathe, {s.gpr[RDX], kStrengthBytes})
PES_REPLACE(140923060, Recover, {s.gpr[R8], kStrengthBytes}, {s.gpr[RCX] + kPlayerEnergyCopy, 4})
PES_REPLACE(14092FAD0, Tick, {s.gpr[RDX], kStrengthBytes}, {s.gpr[RCX] + kPlayerEnergyCopy, 4})
