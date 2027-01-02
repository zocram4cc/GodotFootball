// Between PES's match and spot.hpp: 0x14060D960(asked, player, out): of the zones the analysis found, the spot a man runs to so that the carrier can
// find him; the one farthest from their men, then the shortest run.
#include <cmath>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A48A10) X(140A627E0) X(1404AB8E0) X(140611EE0) X(14043A0A0) X(140A48A30) X(140A63950) X(1406405C0) X(140A4F1E0) X(140A714E0) X(140A4C720)  \
  X(140A8F7C0) X(140A90D80) X(140A92D40) X(140A4E720) X(140A4F720) X(140439EF0) X(141E532D0) X(140A4FEA0) X(14060CA60)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::open_spot;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAskContext = 0x00, kAskTeam = 0x08, kAskSide = 0x18, kContextAnalysis = 0x18;
constexpr uint64_t kAnalysisBallHere = 0x2482C, kAnalysisLine = 0x44, kAnalysisZones = 0x1CB10, kAnalysisZoneCount = 0x1CB0C, kZoneBytes = 20;
constexpr uint64_t kBodyPosition = 0x55C, kBodyFacing = 0x554;
constexpr uint64_t kTeamWay = 0x250, kTeamDirection = 0x254, kTeamPlaces = 0x46EC, kTeamRoles = 0x4C00, kTeamPart = 0xC48, kPlaceBytes = 12;
constexpr uint64_t kMainField = 0x2AA8, kFieldGoalArea = 0x14, kFieldBoxLine = 0x18, kFieldBoxWidth = 0x1C;

struct Zone {
  float up, unknown, across, long_up, wide_across;
};
static_assert(sizeof(Zone) == kZoneBytes);

bool Find(PesState& s, uint64_t asked, uint32_t player, uint64_t out) {
  const Numbers& n = kPes;
  const uint64_t base = s.gpr[RSP];  // PES's stack at its calls: what the callees read and write lies where PES has it
  const uint64_t way_slot = base + 0x68, cand_at = base + 0x50, ray_end = base + 0xB8, line_a = base + 0xD8, line_b = base + 0xC8, scratch = base + 0x208;
  const auto context = [&] { return At<uint64_t>(asked + kAskContext); };
  const auto side = [&] { return At<int32_t>(asked + kAskSide); };
  const auto opposite = [&] { return uint32_t(side()) <= 1 ? int(side() == 0) : 0; };
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who); };
  const auto apart = [&](float one, float other) {
    return float(std::abs(double(CallFromPesFrame<float>(s, pes_fn_14043A0A0, one, other))));
  };

  const uint64_t my_place = body_of(player) + kBodyPosition;
  const Vec3& me = At<Vec3>(my_place);
  const float way = At<float>(At<uint64_t>(asked + kAskTeam) + kTeamWay);
  const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, context(), 0);
  const uint64_t carrier_place = body_of(carrier) + kBodyPosition;
  const Vec3& his = At<Vec3>(carrier_place);
  const float carrier_faces = At<float>(body_of(carrier) + kBodyFacing);
  const uint64_t carrier_body = body_of(carrier);
  const float carrier_other = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_1404AB8E0, carrier_body, scratch));
  const uint8_t flag_a = CallFromPesFrame<uint8_t>(s, pes_fn_140611EE0, asked, player);
  bool turned = apart(way, carrier_faces) > n.carrier_turned;
  if (!turned) turned = apart(way, carrier_other) > n.carrier_turned;

  const float their_line = At<float>(At<uint64_t>(context() + kContextAnalysis) + uint64_t(opposite()) * 20 + kAnalysisLine);
  const uint8_t direction = At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side()) + kTeamDirection);
  const float sign = float(int8_t(direction));
  const uint64_t analysis = At<uint64_t>(context() + kContextAnalysis);
  const uint64_t ball_at = analysis + kAnalysisBallHere;
  const Vec3& ball = At<Vec3>(ball_at);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const float goal_area = At<float>(field + kFieldGoalArea), box_line = At<float>(field + kFieldBoxLine), box_width = At<float>(field + kFieldBoxWidth);

  const uint32_t number = player <= 21 ? player % 11 : 0;
  const uint64_t roles = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side());
  const int32_t role = At<int32_t>(roles + kTeamRoles + (number < 11 ? number * 4 : 0));
  bool wrong_wing = false;  // his place in the shape is on the other side from the ball
  if (((role - 5) & ~3) == 0 && role != 6) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side());
    wrong_wing = !SameSide(At<float>(team + kTeamPlaces + uint64_t(number) * kPlaceBytes), float(int8_t(direction)) * ball.z);
  }
  bool may_cross_ahead = true;
  if (CallFromPesFrame<bool>(s, pes_fn_140A63950, context(), side(), 3, 0xFF)) {
    if (CallFromPesFrame<bool>(s, pes_fn_1406405C0, context(), At<uint64_t>(asked + kAskTeam) + kTeamPart, player, 0) && (role == 5 || role == 8))
      may_cross_ahead = CallFromPesFrame<uint32_t>(s, pes_fn_140A4F1E0, ball_at, direction) == 0;
  }
  const uint64_t lists = CallFromPesFrame<uint64_t>(s, pes_fn_140A714E0, At<uint64_t>(context() + kContextAnalysis), direction);
  if (At<uint32_t>(analysis + kAnalysisZoneCount) == 0) return false;

  float best_up = 0, best_y = -1, best_across = 0, best_room = 0, best_run = 10000;
  uint8_t z = 0;
  do {
    const Zone zone = At<Zone>(analysis + kAnalysisZones + uint64_t(z) * kZoneBytes);
    ++z;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, me.x, zone.up, direction, n.zone_ahead_slack)) continue;
    if (zone.up * sign > box_line) continue;
    if (zone.up * sign > sign * their_line) continue;
    if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, their_line, zone.up, direction, n.line_slack)) continue;
    if (float(std::abs(double(me.z - zone.across))) > n.zone_across) continue;
    At<Vec3>(line_a) = Vec3{zone.up, 0, 1000};
    At<Vec3>(line_b) = Vec3{zone.up, 0, -1000};

    for (int k = 0; k < n.ways; ++k) {
      const float angle = Way(int8_t(direction), k);
      At<Vec3>(ray_end) = me;
      At<float>(way_slot) = Wrapped(angle);
      CallFromPesFrame(s, pes_fn_140A8F7C0, ray_end, way_slot, 1000.0f);
      At<uint64_t>(cand_at) = 0;
      At<uint32_t>(cand_at + 8) = 0;
      if (!CallFromPesFrame<bool>(s, pes_fn_140A90D80, cand_at, line_a, line_b, my_place, ray_end)) continue;
      const Vec3& cand = At<Vec3>(cand_at);
      const float cz = cand.z, cx = cand.x;
      if (float(std::abs(double(cz))) > box_width - n.inside_box_width) continue;
      const float half_up = zone.long_up * 0.5f, half_across = zone.wide_across * 0.5f;
      if (!(cx > zone.up - half_up) || !(half_up + zone.up > cx)) continue;
      if (!(cz > zone.across - half_across) || !(half_across + zone.across > cz)) continue;
      const float spot_wide = float(std::abs(double(cz)));
      if (!may_cross_ahead && float(std::abs(double(me.z))) > spot_wide && box_width > spot_wide) continue;

      const float run = Squared(me.x - cx, me.z - cz);
      if (run > n.run_longest_squared || n.run_shortest_squared > run) continue;
      const float pass = Squared(ball.x - cx, ball.z - cz);
      if (pass > n.pass_longest_squared || n.pass_shortest_squared > pass || run > pass) continue;

      if (role >= n.forward_role && apart(way, angle) > n.straight && !SameSide(cz - me.z, 0.0f - me.z)) continue;
      const float level = float(std::abs(double(ball.z - cz)));
      if (!CallFromPesFrame<bool>(s, pes_fn_140A4C720, their_line, zone.up, direction, LineGive(level))) continue;
      if (level > n.pass_across) continue;
      const float across_run = float(std::abs(double(me.z - cz)));
      if (across_run > n.run_across) continue;
      if (wrong_wing && SameSide(ball.z, cz)) continue;
      if (!SameSide(me.z - ball.z, cz - ball.z)) {
        if (across_run > n.run_across_other_side) continue;
        if (float(std::abs(double(ball.z - cz))) > n.ball_far_across) continue;
      }
      if (!SameSide(cz - me.z, ball.z - me.z)) {
        if (float(std::abs(double(cz))) > goal_area + n.middle && float(std::abs(double(cz - ball.z))) > n.ball_far_across) continue;
      }

      float pass_way = 0;
      if (!(cz == his.z && cx == his.x)) {
        float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, cx - his.x, cz - his.z);
        constexpr float kTurn = 6.2831854820251465f, kPerRadian = 57.2957763671875f;
        if (0.0f > radians) radians += kTurn;
        pass_way = radians * kPerRadian;
      }
      if (n.beside > float(std::abs(double(me.z - cz))) && n.beside > float(std::abs(double(ball.z - cz))) && n.straight > apart(way, pass_way)) continue;
      if (apart(pass_way, carrier_faces) > n.carrier_can) continue;
      if (apart(pass_way, carrier_other) > n.carrier_can) continue;
      const float pass_off = apart(way, pass_way);
      if (n.straight > pass_off &&
          CallFromPesFrame<bool>(s, pes_fn_140A4E720, context(), carrier, way, n.room_ahead, n.room_far, 0, 1, 0.0f))
        continue;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4F720, context(), cand_at, opposite(), n.their_clear, 0, 0)) continue;
      if (n.run_off_pass > apart(pass_way, angle)) continue;
      if (n.pass_off_way > apart(pass_way, way)) continue;
      const float to_carrier = CallFromPesFrame<float>(s, pes_fn_140439EF0, my_place, carrier_place);
      if (n.run_off_carrier > apart(to_carrier, angle)) continue;

      float room = n.nobody_squared;  // m² to the nearest of theirs
      for (int j = 0; j < 11; ++j) {
        const uint32_t man = uint32_t(opposite() * 11 + j);
        if (man > 21 || At<uint8_t>(At<uint64_t>(Main() + kMainMatch) + kMatchOnThePitch + man) == 0) continue;
        const Vec3& there = At<Vec3>(body_of(man) + kBodyPosition);
        float squared = Squared(there.x - cand.x, there.z - cand.z);
        if (squared > n.their_far_squared) squared = n.their_far_squared;
        room = squared < room ? squared : room;
      }
      const float frames = CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.our_seconds + 0.5f;
      if (CallFromPesFrame<bool>(s, pes_fn_140A4F720, context(), cand_at, side(), n.our_clear, uint8_t(long(frames)), 0)) continue;

      const auto lane = [&](int whose, uint64_t from, float heading, float long_, float wide) {  // is there anybody in this lane
        return CallFromPesFrame<bool>(s, pes_fn_140A4FEA0, context(), whose, from, heading, n.lane_half, long_, wide, 1);
      };
      if (n.forward > pass_off && lane(side(), carrier_place, way, n.lane_long, n.lane_wide)) continue;
      const auto run_blocked = [&] { return lane(side(), my_place, angle, std::sqrt(run) + n.run_lane_beyond, n.run_lane_wide); };
      if (SameSide(ball.z, cz) && float(std::abs(double(ball.z))) > float(std::abs(double(me.z))) && SameSide(ball.z - me.z, cz - me.z) && run_blocked())
        continue;
      if (!SameSide(ball.z - me.z, cz - me.z) && run_blocked()) continue;
      if (n.straight > apart(way, angle) && run_blocked() && lane(side(), carrier_place, pass_way, n.back_lane_long, n.back_lane_wide)) continue;

      bool look = false;
      if (turned && float(std::abs(double(his.x - cand.x))) > n.carrier_level)
        look = sign * cand.x > sign * his.x && sign * me.x > sign * his.x;
      if (!look) look = !SameSide(cand.z - me.z, his.z - me.z) || flag_a != 0;
      if (look) {
        const int whose = opposite();
        if (lane(whose, carrier_place, pass_way, std::sqrt(pass) + n.pass_lane_beyond, n.pass_lane_wide)) continue;
      }

      bool crowded = false;
      for (uint32_t j = 0; j < 11; ++j) {
        const int32_t mine = side();
        const uint32_t mate = At<uint32_t>(mine < 2 ? lists + (uint64_t(int64_t(mine) * 11) + j) * 8 : lists);
        if (mate > 21) continue;
        if (mate == player) break;
        if (n.mate_across > float(std::abs(double(cand.z - At<float>(body_of(mate) + kBodyPosition + 8))))) {
          crowded = true;
          break;
        }
      }
      if (crowded) continue;
      if (!CallFromPesFrame<bool>(s, pes_fn_14060CA60, context(), player, cand_at)) continue;

      if (room > best_room || (room == best_room && best_run > run)) {
        best_up = cand.x;
        best_y = cand.y;
        best_across = cand.z;
        best_room = room;
        best_run = run;
      }
    }
  } while (z < At<uint32_t>(analysis + kAnalysisZoneCount));

  if (0.0f > best_y) return false;
  At<Vec3>(out) = Vec3{best_up, best_y, best_across};
  return true;
}

void GetsOpen(PesState& s) {
  const uint64_t asked = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= 0x1F8;  // PES's stack at its calls
  const bool answer = Find(s, asked, player, out);
  s.gpr[RSP] += 0x1F8;
  s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer);
}

}  // namespace

PES_REPLACE_ANSWERS(14060D960, GetsOpen, 1, {s.gpr[R8], 12})
