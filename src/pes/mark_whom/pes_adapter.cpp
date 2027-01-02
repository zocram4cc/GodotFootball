// Between PES's match and points.hpp: 0x14052A820, whether `one` is the better man for the opponent than `other`.
#include <cmath>

#include "../carrier_memory.hpp"
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "points.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A10) X(141E532E0) X(14052C440) X(140A48910) X(140A63950) X(140A48A30) X(140A489D0) X(140A71480) X(140A92D40) X(14043A0A0)       \
  X(140526430) X(140622490) X(1404587B0) X(1404F6700) X(140A6E320)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;
using pes::carrier::Vec3;
using pes::marking::Marking;
using pes::marking::Side;
using namespace pes::mark_whom;

constexpr uint64_t kWays = 0x680, kReaches = 0x1B50;  // in the record: the answers and 0x140526430's, remembered
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisPoint = 0x2482C, kAnalysisOffsideLine = 0x44, kOffsideLineBytes = 20;
constexpr uint64_t kBodyPlace = 0x55C, kBodyStep = 0x574;
constexpr uint64_t kTeamPlacesInMode1 = 0x49FC, kTeamPlacesElse = 0x4A80, kTeamLines = 0x87D0, kTeamForward = 0x254, kTeamFight = 0xC12A;
constexpr uint64_t kMatchSettings = 0x270, kSettingsMode = 0x116C, kPads = 0x180, kGoalX = 0x2AA8;
constexpr uint64_t kPadBytes = 116, kPadMan = 0x20, kPadByte = 0x0D;
constexpr int kPadCount = 24;
constexpr uint64_t kEntryBelow = 0x1D8;  // two registers and 0x1C8 bytes

// 0 to 360, 0 if both are one point.
float Bearing(PesState& s, float from_x, float from_z, float to_x, float to_z) {
  if (to_z == from_z && to_x == from_x) return 0;
  constexpr float kFullTurnRadians = 6.2831855f, kDegrees = 57.295776f;
  float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
  if (0.0f > radians) radians += kFullTurnRadians;
  return radians * kDegrees;
}

float Angle(PesState& s, float a, float b) { return CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b); }

float Distance(float x, float z, float to_x, float to_z) {
  const float dx = x - to_x, dz = z - to_z;
  return std::sqrt(dz * dz + dx * dx);
}

struct Ahead {
  uint64_t body;
  float x, z;
};

// Where he will be a sixth of a second from now, if he goes on as he goes.
Ahead SixthAhead(PesState& s, uint32_t man) {
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const float ticks = float(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) / 6);
  return {body, ticks * At<float>(body + kBodyStep) + At<float>(body + kBodyPlace),
          ticks * At<float>(body + kBodyStep + 8) + At<float>(body + kBodyPlace + 8)};
}

// A pad slot names him and that slot's byte +0xD is clear (OPEN what the byte says).
bool HasOpenPad(uint32_t man) {
  if (man > 21) return false;
  const uint64_t pads = At<uint64_t>(Main() + kPads);
  for (int i = 0; i < kPadCount; ++i)
    if (At<uint32_t>(pads + kPadBytes * i + kPadMan) == man) return At<uint8_t>(pads + kPadBytes * i + kPadByte) == 0;
  return false;
}

bool ModeOne() { return At<uint32_t>(At<uint64_t>(Main() + kMatchSettings) + kSettingsMode) == 1; }

bool InAHoldingAction(PesState& s, uint64_t record) {
  const int action = At<int8_t>(record + 1);
  if (action == 16 && (At<uint32_t>(record + 8) >> 30 & 1) != 0) return true;
  if (action == 17 || action == 20 || action == 87) return true;
  return CallFromPesFrame<bool>(s, pes_fn_140A6E320, action);
}

bool Better(PesState& s, Marking& marking, const Side& side, uint32_t one, uint32_t other, uint32_t opponent) {
  const Numbers& n = kPes;
  const uint64_t record = reinterpret_cast<uint64_t>(&marking);
  const uint32_t man[2] = {one, other};
  const int number[2] = {one <= 21 ? int(one % 11) : 0, other <= 21 ? int(other % 11) : 0};
  const int his_number = opponent <= 21 ? int(opponent % 11) : 0;
  const auto way = [&](int a, int b) { return record + kWays + 4 * uint64_t((a * 11 + his_number) * 11 + b); };

  float better = At<float>(way(number[0], number[1]));
  if (better == 0.0f) {
    const uint64_t teams = side.teams;
    const int ours = side.side;

    const Ahead b = SixthAhead(s, other);
    const Ahead a = SixthAhead(s, one);
    const uint64_t his_body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), opponent);
    Vec3 him_now = At<Vec3>(his_body + kBodyPlace);
    const float ticks = float(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0) / 6);
    const float him_x = ticks * At<float>(his_body + kBodyStep) + At<float>(his_body + kBodyPlace);
    const float him_z = ticks * At<float>(his_body + kBodyStep + 8) + At<float>(his_body + kBodyPlace + 8);

    Manner manner{};
    manner.urgent = CallFromPesFrame<bool>(s, pes_fn_14052C440, pes::carrier::AddressOf(side), opponent);
    const uint64_t point = At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisPoint;
    uint64_t men[2];
    men[0] = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), one);
    men[1] = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), other);
    CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 12, 255);  // asked, the answer not used
    manner.asked11 = CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 11, 255);
    manner.asked14 = CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 14, opponent);
    manner.asked13 = CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, 13, 255);
    CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);

    const uint64_t places = team + (ModeOne() ? kTeamPlacesInMode1 : kTeamPlacesElse);
    float place_x[2], place_z[2];
    int line[2];
    for (int k = 0; k < 2; ++k) {
      place_x[k] = At<float>(places + 12 * number[k]);
      place_z[k] = At<float>(places + 12 * number[k] + 8);
      line[k] = At<int32_t>(team + kTeamLines + 8 * number[k]);
    }
    const bool pad[2] = {HasOpenPad(one), HasOpenPad(other)};

    const uint64_t team_again = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
    const int8_t forward = At<int8_t>(team_again + kTeamForward);
    At<int8_t>(s.gpr[4] + kEntryBelow + 0x28) = forward;  // PES keeps it in its fifth argument's place
    manner.fight = At<uint8_t>(team_again + kTeamFight) != 0;
    CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side.side);

    // Where each is judged from: on a pad, where he is about to be; a man of a forward line further on while the opponent is short of
    // the offside line.
    if (!manner.urgent && !manner.asked14) {
      const float push = !ModeOne() ? n.push_other_mode_m : manner.asked13 ? n.push_asked13_m : n.push_m;
      const Ahead* ahead[2] = {&a, &b};
      for (int k = 0; k < 2; ++k) {
        if (pad[k]) {
          place_x[k] = ahead[k]->x;
          place_z[k] = ahead[k]->z;
        } else if (line[k] != 0) {
          const float towards = float(forward);
          const float offside = At<float>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisOffsideLine + kOffsideLineBytes * int64_t(side.side));
          if (towards * offside + n.push_margin_m > towards * him_now.x) place_x[k] += towards * push;
        }
      }
    }

    const Vec3* from[2] = {&At<Vec3>(a.body + kBodyPlace), &At<Vec3>(b.body + kBodyPlace)};
    float reach[2] = {0, 0};
    for (int k = 0; k < 2; ++k) {
      const uint64_t kept = record + kReaches + 4 * uint64_t(number[k] * 11 + his_number);
      reach[k] = At<float>(kept);
      if (reach[k] == -1.0f) {
        reach[k] = CallFromPesFrame<float>(s, pes_fn_140526430, pes::carrier::AddressOf(side), pes::carrier::AddressOf(*from[k]),
                                           pes::carrier::AddressOf(him_now), uint32_t(uint8_t(forward)), 0);
        At<float>(kept) = reach[k];
      }
    }

    const float gap_a = Distance(a.x, a.z, him_x, him_z), gap_b = Distance(b.x, b.z, him_x, him_z);
    const float place_gap[2] = {Distance(place_x[0], place_z[0], him_x, him_z), Distance(place_x[1], place_z[1], him_x, him_z)};
    const float from_point = Distance(At<float>(point), At<float>(point + 8), him_x, him_z);

    Opponent him{};
    him.x = him_now.x;
    him.z = him_now.z;
    him.far_from_point = n.far_from_point_from_m >= from_point   ? 0.0f
                         : from_point < n.far_from_point_to_m ? (from_point - n.far_from_point_from_m) / n.far_from_point_from_m
                                                              : 1.0f;

    CallFromPesFrame<uint64_t>(s, pes_fn_140A71480, At<uint64_t>(teams + kTeamsAnalysis), uint32_t(uint8_t(forward)));
    const float goal = At<float>(At<uint64_t>(Main() + kGoalX));
    him.goal_x = forward == -1 ? goal : -goal;
    const float to_goal = Bearing(s, him_x, him_z, him.goal_x, 0);

    const uint32_t theirs = side.side <= 1 ? uint32_t(side.side == 0) : 0;
    const uint64_t them = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), theirs);
    const float way_angle = Angle(s, At<float>(them + 0x250), to_goal);

    float bearing[2], goal_side[2], off_goal[2];
    bearing[1] = Bearing(s, him_x, him_z, b.x, b.z);
    goal_side[1] = Angle(s, to_goal, bearing[1]);
    off_goal[1] = Angle(s, bearing[1], to_goal);
    bearing[0] = Bearing(s, him_x, him_z, a.x, a.z);
    goal_side[0] = Angle(s, to_goal, bearing[0]);
    off_goal[0] = Angle(s, bearing[0], to_goal);

    const bool may_one = CallFromPesFrame<bool>(s, pes_fn_140622490, pes::carrier::AddressOf(side), one, opponent);
    const bool may_other = CallFromPesFrame<bool>(s, pes_fn_140622490, pes::carrier::AddressOf(side), other, opponent);
    const bool crosswise[2] = {may_other, may_one};

    const int shirt = CallFromPesFrame<int32_t>(s, pes_fn_1404587B0, opponent);
    him.wideness = CallFromPesFrame<float>(s, pes_fn_1404F6700, way_angle);

    const float ahead_x[2] = {a.x, b.x}, ahead_z[2] = {a.z, b.z};
    float points[2];
    for (int k = 0; k < 2; ++k) {
      const uint32_t before = shirt < 11 ? At<uint32_t>(record + 4 * int64_t(shirt)) : 255;  // marker_before
      Man judged{};
      judged.marked_him_before = before == man[k];
      judged.line = line[k];
      judged.x = ahead_x[k];
      judged.z = ahead_z[k];
      judged.place_gap = place_gap[k];
      judged.reach = reach[k];
      judged.bearing = bearing[k];
      judged.goal_side = goal_side[k];
      judged.off_goal = off_goal[k];
      judged.other_may = crosswise[k];
      judged.busy = InAHoldingAction(s, men[k]);
      points[k] = Points(n, him, manner, judged);
    }

    better = (gap_b - points[1]) - (gap_a - points[0]);
    if (number[0] < 11 && his_number < 11 && number[1] < 11) {
      At<float>(way(number[0], number[1])) = better;
      At<float>(way(number[1], number[0])) = better * -1.0f;
    }
  }

  // A man who may not be given one is held back.
  if (!(number[0] < 11 && marking.available[number[0]] != 0)) better += -3.0f;
  if (!(number[1] < 11 && marking.available[number[1]] != 0)) better += 3.0f;
  return !(0.0f > better);
}

// (record, side, one, other, opponent) -> whether `one`
void WhoIsBetter(PesState& s) {
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  Marking& marking = At<Marking>(s.gpr[RCX]);
  const Side& side = At<const Side>(s.gpr[RDX]);
  const uint32_t one = uint32_t(s.gpr[R8]), other = uint32_t(s.gpr[R9]);
  const uint32_t opponent = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  s.gpr[RSP] -= kEntryBelow;
  const bool better = Better(s, marking, side, one, other, opponent);
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = better;
}

}  // namespace

PES_REPLACE_ANSWERS(14052A820, WhoIsBetter, 1, {s.gpr[1] + kWays, 4 * 11 * 11 * 11}, {s.gpr[1] + kReaches, 4 * 11 * 11}, {s.gpr[4] + 0x28, 1})
