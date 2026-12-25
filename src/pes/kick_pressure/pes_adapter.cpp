// Where PES asks how much the opponents hamper the kicker: reads what pressure.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does.
#include <algorithm>
#include <cmath>
#include <vector>

#include "../angles.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "pressure.hpp"

void pes_fn_14071D770(PesState& s);  // (kicker, whether the time he took counts) -> his skill at this kick
void pes_fn_140A48A30(PesState& s);  // (match, side) -> the team
void pes_fn_140A48A10(PesState& s);  // (match, player) -> his running

namespace {

using namespace pes::kick;
using namespace pes::kick_pressure;
using pes::At;
using pes::Call;

enum { RCX = 1 };

constexpr uint64_t kTeamPlaceKinds = 0x4C00, kMotionFacing = 0x554;
constexpr int kGoalkeeper = 0;

Numbers::Doing DoingOf(PesState& s, const Kicker& kicker, uint32_t opponent) {
  constexpr int8_t kLoftedPass = 8, kShot = 10, kAction11 = 11, kAction13 = 13, kAction14 = 14, kAction21 = 21;
  constexpr uint8_t kEarly = 2;  // INF: steps of the action
  const uint64_t his_team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), 1 - SideOf(kicker.number));
  if (At<int32_t>(his_team + kTeamPlaceKinds + 4 * (opponent % kTeamSize)) == kGoalkeeper) return kicker.style == Style::kChipShot ? kPes.keeper_against_chip : kPes.keeper;
  const PlayerInfo& he = InfoOf(s, opponent);
  if (he.action >= kLoftedPass && he.action <= kShot) return kicker.unknown_0B04 < kEarly && he.unknown_3C < kEarly ? kPes.kicking_both_early : kPes.kicking;
  if (he.action == kAction11) return kPes.action_11;
  if (he.action == kAction13 || he.action == kAction14) return kPes.actions_13_and_14;
  return he.action == kAction21 ? kPes.action_21 : kPes.other;
}

// (kicker) -> 0 to 1
void AnswerPressure(PesState& s) {
  const KickerView view(s, s.gpr[RCX]);
  const Kicker& kicker = view.Memory();
  const float skill = Call<float>(s, pes_fn_14071D770, view.Address(), 1);
  const float to_target = pes::Bearing(TheBall().track.sample[1].position, kicker.target);

  std::vector<Opponent> nearest;
  const NearTo& near = view.Near();
  for (int nth = 0; nth < kPes.opponents; ++nth) {
    const uint32_t opponent = near.others[1 - SideOf(kicker.number)][nth].player;
    if (!IsPlayer(opponent)) continue;
    const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
    nearest.push_back({.distance = near.DistanceOf(opponent),
                       .to_side = pes::AngleBetween(to_target, pes::Wrapped(view.BearingTo(opponent))),
                       .facing = pes::AngleBetween(kicker.facing, At<float>(motion + kMotionFacing)),
                       .doing = DoingOf(s, kicker, opponent)});
  }
  s.set_x_f32(0, PressureOf(nearest, skill));
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140723320, AnswerPressure)
