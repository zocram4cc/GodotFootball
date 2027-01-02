// Where a chance run goes when the ball is further out than the pitch's wide line (0x1406725F0, asked by chance_run). UNPROVEN.
#include <cmath>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                        \
  X(140A627E0) X(140A48A30) X(140A48A10) X(140A489D0) X(140A63950) X(140A41B30) X(140A41B80) X(140A64030) X(1405A5FF0) X(140A62180)             \
  X(1406405C0) X(1405A4790) X(140596C30) X(140A4E720) X(141E532D0) X(140A6C6D0) X(140458740) X(14043A0A0) X(140A4C720) X(140439EF0)             \
  X(14069CD40) X(140A71560) X(140A71990) X(140A92D40) X(1405A3080) X(1405A0EC0) X(1405A1310) X(14066F200) X(1406613F0) X(140A4FEA0)             \
  X(140A53DA0) X(140A4F720) X(140A90FD0) X(14066E900) X(14066DAD0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::chance_way_far::Numbers;
namespace far = pes::chance_way_far;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kMain = 0x1436F3DC8;
constexpr int kPlayers = 22, kTeamSize = 11;

struct Point {
  float x, y, z;
};
uint64_t Address(const void* it) { return reinterpret_cast<uint64_t>(it); }

class Run {
 public:
  Run(PesState& s, uint64_t teams, uint32_t player) : s_(s), teams_(teams), player_(player) {}

  bool Place(uint64_t out);

 private:
  template <typename R = void, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return pes::CallFromPesFrame<R>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(kMain); }
  uint64_t Team(uint32_t team) { return Ask<uint64_t>(pes_fn_140A48A30, Main(), team); }
  uint64_t Body(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Squad(uint32_t team) { return Ask<uint64_t>(pes_fn_140A489D0, Main(), team); }
  float Fps() { return Ask<float>(pes_fn_141E532D0); }
  float Apart(float from, float to) { return std::fabs(Ask<float>(pes_fn_14043A0A0, from, to)); }
  bool HasRoom(uint32_t man, float heading, float cone_deg, float within_m) {
    return Ask<bool>(pes_fn_140A4E720, teams_, man, heading, cone_deg, within_m, uint8_t(0), uint8_t(1), 0.0f);
  }
  static bool Active(uint64_t state, uint32_t man) { return (uint32_t(man) <= 21 && At<uint8_t>(state + man + 0x1748) != 0); }
  // Opponent k of `team`, when he is on the pitch and his kind is not 0
  bool Opponent(uint64_t state, uint32_t team, uint32_t k, uint32_t& man) {
    man = (team < 2 ? team ^ 1 : 0) * kTeamSize + k;
    if (man >= kPlayers || !Active(state, man)) return false;
    return At<int32_t>(Team(team < 2 ? team ^ 1 : 0) + 0x4C00 + k * 4) != 0;
  }

  PesState& s_;
  const uint64_t teams_;
  const uint32_t player_;
  const Numbers n_;
};

bool Run::Place(uint64_t out) {
  uint32_t carrier = Ask<uint32_t>(pes_fn_140A627E0, teams_, 0);
  if (carrier >= kPlayers) {
    const uint64_t match = At<uint64_t>(teams_ + 0x18);
    carrier = At<uint32_t>(match + 0x2483C);
    if (carrier >= kPlayers) return false;
    const int other = int(carrier);
    const int entry = At<uint8_t>(match + other + 0x247BE) + (other < kTeamSize ? 0 : kTeamSize);
    if (At<float>(match + uint64_t(entry) * 8 + 0x24710) > n_.carrier_value_limit) return false;
  }
  const int32_t player = int32_t(player_);
  const uint32_t team = player >= kTeamSize && player < kPlayers ? 1 : 0;
  const uint64_t mine = Team(team);
  const uint32_t slot = player_ < kPlayers ? player_ % kTeamSize : 0;
  const int32_t kind = At<int32_t>(Team(team) + 0x4C00 + slot * 4);
  if (!far::KindGoes(kind)) return false;
  if (Ask<bool>(pes_fn_140A63950, teams_, team, 7, 255) && kind == 9) return false;
  if (Ask<bool>(pes_fn_140A41B30, mine, 1, slot) && !Ask<bool>(pes_fn_140A41B80, mine, 1, player_)) return false;
  const auto has = [&](int skill) {
    const uint64_t squad = Squad(team);
    return Ask<bool>(pes_fn_140A64030, player_, skill, squad, mine);
  };
  if (Ask<bool>(pes_fn_140A41B30, mine, 7, slot) && has(9)) return false;
  if (kind == 9) {
    if (!Ask<bool>(pes_fn_140A63950, teams_, team, 5, 255) && (has(2) || has(3))) return false;
  } else if (kind == 4 || kind == 6) {
    if (!has(9) && !has(10)) return false;
  }
  if (has(5)) return false;
  const bool stays_by_skill = has(1);

  const int8_t way = At<int8_t>(Team(team) + 0x254);  // the way the team plays along x
  const uint64_t pitch = At<uint64_t>(Main() + 0x2AA8);
  const float half_length = At<float>(pitch + 0x18), half_width = At<float>(pitch + 0x1C);
  const uint64_t me_at = Body(player_) + 0x55C;
  const uint64_t ball_at = At<uint64_t>(teams_ + 0x18) + 0x2482C;
  const Point& me = At<const Point>(me_at);
  const Point& ball = At<const Point>(ball_at);

  if (Ask<bool>(pes_fn_1405A5FF0, teams_, player_) && kind == 9 && !stays_by_skill) {
    const float deep = float(way) * me.x;
    if (deep > half_length - n_.deep_line_m) {
      if (float(way) * ball.x > half_length - n_.deep_ball_m && std::fabs(ball.z) > At<float>(At<uint64_t>(Main() + 0x2AA8) + 0x1C)) return false;
      if (std::fabs(ball.z - me.z) > n_.deep_apart_m && half_width - n_.deep_touch_m > std::fabs(me.z)) return false;
    }
  }

  // A man of kind 9 without skill 1 keeps back: level with the ball unless 0x140A62180 says otherwise, and short of the end
  const bool held_up = Ask<uint32_t>(pes_fn_140A62180, teams_, team, 3) != 0;
  if (kind == 9 && !stays_by_skill) {
    if (!held_up) {
      if (std::fabs(me.z - ball.z) > n_.apart_across_m) return false;
      if (At<uint8_t>(mine + 0x87CC) != 2 && std::fabs(At<float>(mine + (slot + 1513) * 12) - ball.z) > n_.apart_across_m) return false;
    }
    if (At<uint8_t>(mine + 0x87CC) > 2 && !Ask<bool>(pes_fn_1406405C0, teams_, mine + 0xC48, player_, 0) &&
        float(way) * me.x > half_length - n_.onside_keep_m)
      return false;
  }

  const uint64_t game = At<uint64_t>(Main() + 0x270);
  const bool late = At<int32_t>(game + 0x116C) != 1 && At<int32_t>(game + 0x11D4) == 2;  // OPEN: these two of the match

  // The mates: one who is there already, or on his way there, ends it
  for (uint32_t k = 0; k < kTeamSize; ++k) {
    const uint32_t mate = team * kTeamSize + k;
    if (mate >= kPlayers || !Active(At<uint64_t>(Main() + 0x270), mate) || mate == player_ || mate == carrier) continue;
    const int32_t order = At<int32_t>(mine + 0xA2A0 + k * 4);
    const uint64_t body = Body(mate);
    const Point& him = At<const Point>(body + 0x55C);
    if (Ask<bool>(pes_fn_1405A4790, teams_, order, 0, 1, uint8_t(0)) &&
        far::MateNearAndWider(me.x, me.z, him.x, him.z, n_.mate_along_m, n_.mate_across_m))
      return false;
    if (far::BeyondTouchOnBallsSide(him.z, ball.z, half_width)) return false;
    if (order != 29 && order != 30) continue;
    if (order == 30 && At<int32_t>(mine + uint64_t(mate % kTeamSize) * 64 + 0x28C) == 3) return false;
    Point going{};
    Ask(pes_fn_140596C30, Address(&going), teams_, mate);
    if (far::BeyondTouchOnBallsSide(going.z, ball.z, half_width)) return false;
  }

  // The ball: not too far forward
  const float heading = At<float>(Team(team) + 0x250);
  float margin = late ? n_.margin_late_m : n_.margin_m;
  if (HasRoom(carrier, heading, n_.carrier_room_deg, n_.carrier_room_m)) {
    const uint64_t his = Body(carrier);
    float moves[4];
    const float smoothing = n_.smoothing / Fps();
    const uint64_t velocity = Ask<uint64_t>(pes_fn_140A6C6D0, his, Address(moves), smoothing);
    const float x = At<float>(velocity), z = At<float>(velocity + 8);
    const float smoothing_again = n_.smoothing / Fps();
    const float facing = Ask<float>(pes_fn_140458740, his, smoothing_again);
    if (Apart(heading, facing) > n_.carrier_off_way_deg) {
      margin = n_.margin_carrier_slow_m;
    } else {
      const float speed = std::sqrt(z * z + x * x);
      if (n_.speed_full / (Fps() * n_.speed_per_frame) > speed) margin = n_.margin_carrier_slow_m;
    }
  }
  if (float(way) * ball.x > half_length - margin) return false;
  if (std::fabs(ball.z) > half_width && std::fabs(me.z) > std::fabs(ball.z)) return false;
  if (!Ask<bool>(pes_fn_140A4C720, ball.x, me.x, uint8_t(way), -n_.behind_ball_m)) return false;
  const float across = std::fabs(me.z - ball.z);
  if (across > n_.across_max_m || (!late && n_.across_min_m > across)) return false;
  const float from_ball = Ask<float>(pes_fn_140439EF0, ball_at, me_at);
  if (std::fabs(me.z) > half_width && n_.wide_bearing_deg > Apart(heading, from_ball)) return false;
  const bool carrier_pressed = !HasRoom(carrier, heading, n_.open_deg, n_.open_m);
  if (carrier_pressed && !Ask<bool>(pes_fn_140A4C720, ball.x, me.x, uint8_t(way), n_.ahead_of_ball_m)) return false;

  // Is an opponent on the ball's way to him
  bool way_to_me_cut = false;
  const uint64_t state = At<uint64_t>(Main() + 0x270);
  for (uint32_t k = 0; k < kTeamSize && !way_to_me_cut; ++k) {
    uint32_t man;
    if (!Opponent(state, team, k, man)) continue;
    const uint64_t body = Body(man);
    float speed = n_.opponent_way_speed;
    way_to_me_cut = Ask<float>(pes_fn_14069CD40, ball_at, me_at, me_at, body + 0x55C, Address(&speed), uint8_t(1)) >= 0;
  }

  // The places: along the other side's line, one for each lane between the two beside the ball
  const Point above{ball.x, ball.y, ball.z + n_.lane_height_m}, below{ball.x, ball.y, ball.z - n_.lane_height_m};
  const float lanes = At<float>(At<uint64_t>(Main() + 0x2AA8) + 4);
  uint8_t lane = Ask<uint8_t>(pes_fn_140A71560, lanes, Address(&above));
  const uint8_t last_lane = Ask<uint8_t>(pes_fn_140A71560, lanes, Address(&below));
  const float line = At<float>(At<uint64_t>(teams_ + 0x18) + uint64_t(team < 2 ? team ^ 1 : 0) * 20 + 0x44);
  const uint32_t ahead = uint32_t(int64_t(Fps() * n_.ahead_seconds + 0.5f));
  const uint64_t moving = Body(player_);
  const float then_z = float(ahead) * At<float>(moving + 0x57C) + At<float>(moving + 0x564);
  const float then_x = float(ahead) * At<float>(moving + 0x574) + At<float>(moving + 0x55C);
  uint64_t body = Body(player_);
  float smoothing = n_.smoothing / Fps();
  const float facing = Ask<float>(pes_fn_140458740, body, smoothing);
  body = Body(player_);
  smoothing = n_.smoothing / Fps();
  float moves[4];
  const uint64_t velocity = Ask<uint64_t>(pes_fn_140A6C6D0, body, Address(moves), smoothing);
  const float vx = At<float>(velocity), vy = At<float>(velocity + 4), vz = At<float>(velocity + 8);
  float full = n_.speed_full / (Fps() * n_.speed_per_frame);
  bool running = false;
  if (n_.running_turn_deg > Apart(heading, facing)) {
    const float speed = std::sqrt(vy * vy + vx * vx + vz * vz);
    full *= n_.running_share;
    running = speed > full;
  }
  const bool stays = At<int32_t>(mine + uint64_t(slot) * 8 + 0x8828) == 2 && !Ask<bool>(pes_fn_1406405C0, teams_, mine + 0xC48, player_, 1) &&
                     !stays_by_skill;

  bool found = false, clear_found = false;
  float nearest_to_ball = n_.no_lane, best_room = 0.0f;
  for (; lane <= last_lane; ++lane) {
    Point place{};
    place.z = Ask<float>(pes_fn_140A71990, lanes, lane);
    place.x = line;
    if (far::Sign(ball.z - me.z) != far::Sign(place.z - me.z)) continue;
    float angle = 0.0f;  // degrees, from where he will be in half a second
    if (!(place.z == then_z && line == then_x)) {
      angle = Ask<float>(pes_fn_140A92D40, line - then_x, place.z - then_z);
      if (0.0f > angle) angle += n_.full_turn_rad;
      angle *= n_.degrees;
    }
    if (n_.own_way_deg > Apart(heading, angle) && n_.own_way_across_m > std::fabs(me.z - place.z)) continue;
    if (running && Apart(angle, facing) > n_.turn_running_deg) continue;
    const float sideways = std::fabs(me.z - place.z);
    if (n_.place_apart_m > sideways) continue;
    if (stays && sideways > n_.stay_across_m) continue;
    if (n_.ball_middle_m > std::fabs(ball.z) && far::Sign(place.z - ball.z) == far::Sign(me.z - ball.z)) continue;
    const uint64_t at = Address(&place);
    if (Ask<bool>(pes_fn_1405A3080, teams_, player_, at, 0, uint8_t(1))) continue;
    if (Ask<bool>(pes_fn_1405A0EC0, teams_, at)) continue;
    if (Ask<bool>(pes_fn_1405A1310, teams_, player_, at, 0.0f)) continue;
    if (!Ask<bool>(pes_fn_14066F200, teams_, player_, at)) continue;
    if (!Ask<bool>(pes_fn_1406613F0, teams_, player_, at)) continue;
    const float dz = me.z - place.z, dx = me.x - place.x;
    const float length = std::sqrt(dz * dz + dx * dx);
    if (Ask<bool>(pes_fn_140A4FEA0, teams_, team, me_at, angle, n_.defence_deg, length + n_.defence_beyond_m, 0.0f, uint8_t(1))) continue;
    if (carrier_pressed) {
      const float bz = ball.z - place.z, bx = ball.x - place.x;
      if (length * length > bz * bz + bx * bx) continue;
    }
    const uint8_t around = Ask<bool>(pes_fn_140A53DA0, teams_, player_, at, 0.0f, n_.around_deg, n_.around_m, 0.0f);
    if (Ask<uint8_t>(pes_fn_140A4F720, teams_, at, team, n_.around_m, uint8_t(0), 0) > around) continue;

    float room = n_.no_lane;  // of the ball's lane to the place: the nearest opponent, squared
    bool cut = false;
    for (uint32_t k = 0; k < kTeamSize && !cut; ++k) {
      uint32_t man;
      if (!Opponent(state, team, k, man)) continue;
      const uint64_t him = Body(man) + 0x55C;
      float nearest[4];
      Ask(pes_fn_140A90FD0, Address(nearest), ball_at, at, him);
      const float nz = At<float>(him + 8) - nearest[2], nx = At<float>(him) - nearest[0];
      float squared = nz * nz + nx * nx;
      if (0.0f > nearest[1]) squared = n_.off_segment;
      room = squared < room ? squared : room;
      float speed = n_.opponent_lane_speed;
      cut = Ask<float>(pes_fn_14069CD40, ball_at, at, me_at, him, Address(&speed), uint8_t(1)) >= 0;
    }
    if (cut) continue;
    if (!Ask<bool>(pes_fn_14066E900, teams_, player_, at, 0)) continue;
    if (!Ask<bool>(pes_fn_14066DAD0, teams_, player_, at, uint8_t(way_to_me_cut), uint8_t(0))) continue;

    const float from_ball_across = std::fabs(ball.z - place.z);
    if (room > n_.lane_clear_squared) {
      if (!(nearest_to_ball > from_ball_across)) continue;
      clear_found = true;
    } else {
      if (clear_found || !(room > best_room)) continue;
      best_room = room;
    }
    nearest_to_ball = from_ball_across;
    if (out != at) At<Point>(out) = place;
    found = true;
  }
  return found;
}

// (teams, player, out) -> whether he has a place
void FarChanceWay(PesState& s) {
  constexpr uint64_t kBelow = 0x1A8;  // five registers and 0x180 bytes
  const uint64_t teams = s.gpr[RCX], out = s.gpr[R8];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool found = Run(s, teams, player).Place(out);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(1406725F0, FarChanceWay, 1, {s.gpr[R8], sizeof(Point)})
