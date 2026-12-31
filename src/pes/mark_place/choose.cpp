// 0x140623750: the place against the man he marks. From the point so far from where that man will be, toward our goal (or, at a set piece, a
// step goal side of him), then blended with his place in the formation by 0x140625E00 and 0x1406276B0 (both still translated).
#include <algorithm>
#include <cmath>

#include "place.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(140A48910) X(14124DAD0) X(140A63950) X(141E5D4C0) X(141E532D0) X(141E532E0) X(140625A70)        \
  X(140A6C990) X(140A63880) X(140A57800) X(140A533A0) X(140622490) X(1406216A0) X(1423E7FD0) X(140A43180) X(14234E8E0) X(140A62780)       \
  X(14046F230) X(140A92C80) X(140A92D40) X(140A627E0) X(140A6E320) X(140A58320) X(140481B00) X(1405A4830) X(1406228E0) X(14062C400)       \
  X(140625B60) X(140A74EC0) X(140A71500) X(14043A0A0) X(1415A1780) X(140A62180) X(140A40BD0) X(140A603C0) X(140510B50) X(140510A70)       \
  X(140A4DB20) X(140A90D30) X(140625E00) X(1406276B0) X(140A62690) X(140A3E190) X(140A907C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::mark_place {

using namespace pes::carrier;
using namespace pes::defence;
using marking::Marking;
using marking::Side;

namespace {

// Of the analysis (teams +0x18).
constexpr uint64_t kOwnLine = 0x44, kOwnLineBytes = 0x14, kBallAhead = 0x2482C;  // our line's x a side; where the ball will be
// Of the shape (match's team +0xC48).
constexpr uint64_t kShapeLines = 0x7B88, kShapeDeepLine = 0x7B14, kShapeDeepSpare = 0x7B28;  // a man's line; two of the back line's numbers
// Of the team as ordered.
constexpr uint64_t kTeamHeld = 0x613, kTeamCushion = 0xB8C4, kTeamRates = 0xB834, kTeamSpecial = 0xB8D0;
constexpr uint64_t kTeamPressTimerOn = 0xA53C, kTeamPressTimer = 0xA544, kTeamAttackLevel = 0xB8A4, kTeamNoRetreat = 0xC12A;
constexpr uint64_t kTeamHeadingDeg = 0x250, kTeamMainMan = 0x78;
// Of the match.
constexpr uint64_t kMatchSpot = 0x155C, kMatchTaker = 0x173C, kMatchGoalKickStep = 0x14C4, kMatchPossessionWon = 0x14C8;
constexpr uint64_t kMainMode = 0x3B0;
// Of the field.
constexpr uint64_t kHalfLength = 0x00, kHalfWidth = 0x04, kGoalAreaLine = 0x10, kGoalAreaHalf = 0x14, kBoxLine = 0x18, kBoxHalf = 0x1C,
                   kSpotLine = 0x20;
constexpr uint64_t kGiftSpeed = 0x27;
constexpr uint64_t kMotionVelocity = 0x574;  // metres a tick
constexpr uint64_t kMotionFlags = 0x08, kMotionGoesAt = 0x124, kMotionKindAt = 0x40;  // of what the body does
constexpr uint64_t kPlayerAim = 0x12B0;  // of the player: a point he is after (x, -, z)
constexpr uint64_t kEventRestart = 0x1C;
constexpr int kInstructionOwnLine = 11, kInstructionMarkTight = 12, kInstructionHold = 13, kInstructionMan = 14;  // 0x140A63950
constexpr int kTeamPressuring = 6;  // 0x140A62180
constexpr int kLevelRoom = 0xB;     // 0x140A603C0
constexpr uint32_t kNoMan = 255;

constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;

float Sign(float x) { return 0.0f > x ? -1.0f : 1.0f; }
float Ramp(float x, float at_zero, float at_one) {  // 0 up to at_zero, 1 from at_one on
  if (at_zero >= x) return 0;
  return x >= at_one ? 1.0f : (x - at_zero) / (at_one - at_zero);
}
float Wrap360(float a) {
  if (0.0f > a) return a + 360.0f;
  return a >= 360.0f ? a - 360.0f : a;
}

}  // namespace

void Choose(PesState& s, Marking& marking, const Side& side, uint64_t team, uint32_t man, Vec3& out) {
  const int ours = side.side;
  const int opponents = ours <= 1 ? ours == 0 : 0;
  const int k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  const uint32_t target = IsPlayer(man) ? At<uint32_t>(team + kTeamMarks + 4 * k) : kNoMan;
  const uint64_t teams = side.teams, record = AddressOf(marking), who = AddressOf(side);
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const float dir = float(int8_t(forward));

  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto body = [&](uint32_t m) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), m); };
  const auto player = [&](uint32_t m) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), m); };
  const auto motion = [&](uint32_t m) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), m); };
  const auto gifts = [&](uint32_t m) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, player(m)); };
  const auto told = [&](int instruction, uint32_t m) {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, instruction, m);
  };
  const auto fps = [&] { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto frames = [&](float seconds) { return float(uint32_t(int64_t(fps() * seconds + 0.5f))); };
  const auto set_piece = [&] { return pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, teams, 0); };
  const auto along = [&](float degrees, float length) { return pes::CallFromPesFrame<float>(s, pes_fn_140A92C80, degrees, length); };
  const auto root = [&](float x) { return pes::CallFromPesFrame<float>(s, pes_fn_1415A1780, x); };
  const auto level = [&](uint32_t m) { return pes::CallFromPesFrame<int>(s, pes_fn_140A58320, player(m)); };
  // The bearing from one point to another in degrees, not yet brought into 0 to 360.
  const auto bearing = [&](float from_x, float from_z, float to_x, float to_z) {
    if (to_z == from_z && to_x == from_x) return 0.0f;
    float a = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
    if (0.0f > a) a += kTurn;
    return a * kDegrees;
  };
  const auto apart = [&](float a, float b) { return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b)); };

  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const uint64_t shape = call_team(ours) + marking::kTeamShape;
  const float deep_line = At<float>(shape + kShapeDeepLine);
  pes::CallFromPesFrame(s, pes_fn_141E5D4C0, side.constants, 0xBC);  // PES fetches the marking table and reads nothing of it
  const float ahead_frames = frames(0.2f);
  bool ball_past_line = dir * At<float>(analysis + kBallAhead) > deep_line;
  if (pes::CallFromPesFrame<float>(s, pes_fn_140625A70, who) * dir > dir * At<float>(analysis + kBallAhead)) ball_past_line = false;

  // Where his man will be in a fifth of a second.
  const uint64_t his = body(target);
  const Vec3& stands = At<Vec3>(his + kMotionPosition);
  float run[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A6C990, his, AddressOf(run), 0x1.638e38p-1f / fps());
  Vec3 ahead{run[0] * ahead_frames + stands.x, run[1] * ahead_frames + stands.y, run[2] * ahead_frames + stands.z};

  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  int restart = At<int32_t>(match + kMatchPlay) == kInPlay ? 0 : At<int32_t>(match + kMatchRestart);
  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A63880, teams)) restart = 0;
  const Vec3& ball = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall)));
  uint8_t flag;  // handed to the blend
  if (restart == 2)
    flag = !(dir * ahead.x > dir * ball.x);
  else
    flag = set_piece() ? 0 : ball_past_line;

  const bool danger = pes::CallFromPesFrame<bool>(s, pes_fn_140622490, who, man, target);
  uint32_t man_word = man, target_word = target;
  float spare[4] = {};
  float rate = pes::CallFromPesFrame<float>(s, pes_fn_1406216A0, record, who, team, AddressOf(man_word), AddressOf(target_word), ahead_frames,
                                            AddressOf(spare), int(danger));
  if (const uint64_t mode = At<uint64_t>(Main() + kMainMode);
      mode != 0 && pes::CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, mode) && pes::CallFromPesFrame<bool>(s, pes_fn_140A43180, mode, man) &&
      pes::CallFromPesFrame<int>(s, pes_fn_14234E8E0, mode) == 2) {
    rate = 100;
    flag = 0;
  }

  // How much of the run is added at the end: half a second, less for a man far back or near the line behind.
  const float per_frame = float(uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0))) / 24.0f;
  const float half_second = float(uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0))) * 0.5f;
  const uint64_t mine = body(man);
  const Vec3& here = At<Vec3>(mine + kMotionPosition);
  float less;
  {
    const float box = At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine), x = dir * here.x, near = -box - 5.0f, far = 15.0f - box;
    less = near >= x ? 1.0f : x >= far ? 0.0f : (x - far) / (near - far);
  }
  if (told(kInstructionMan, target)) less = 1;
  less *= per_frame;
  if (At<int32_t>(shape + kShapeLines + 8 * k) == 0) less = std::max(rate / 100.0f * per_frame, less);
  const float behind = Ramp(dir * marking.back_line_x - dir * here.x, 0, 3);
  const float run_share = half_second - std::max(behind * per_frame, less);

  float goal[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140A62780, AddressOf(goal), teams, ours);
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  At<uint8_t>(team + kTeamHeld + k) = 0;
  At<uint8_t>(team + kTeamCushion + k) = 0;
  float run_x = run[0], run_z = run[2];

  bool tight = told(kInstructionMan, target);
  const bool own_line = told(kInstructionOwnLine, kNoMan);
  const bool hold = told(kInstructionHold, kNoMan);
  if (target == At<uint32_t>(team + kTeamSpecial) && !danger) tight = true;  // the man singled out is stuck to

  const uint64_t doing = motion(target);
  const float goes = At<float>(doing + kMotionGoesAt);
  {
    float turned[4] = {};
    const float heading = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_14046F230, AddressOf(run), AddressOf(turned)));
    float off = heading - goes;
    if (std::fabs(off) > 180.0f) off -= Sign(off) * 360.0f;
    if (std::fabs(off) > 45.0f) {  // he does not go where he faces: take him where he stands
      ahead = stands;
      run_x = along(goes, 0.1f);
    }
  }
  uint32_t carrier = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  const uint32_t ball_man = carrier;
  if (!IsPlayer(carrier)) carrier = At<uint32_t>(call_team(opponents) + kTeamMainMan);
  const uint64_t our_match_team = call_team(ours);
  bool kick_coming = false;
  if (IsPlayer(carrier) && At<uint8_t>(our_match_team + kTeamNoRetreat) == 0)
    kick_coming = pes::CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(At<int8_t>(motion(carrier) + 1)));

  if (level(target) == 4 && !(At<uint8_t>(motion(target) + kMotionFlags) >> 3 & 1)) {  // a man at full speed
    const float heading = At<float>(call_team(opponents) + kTeamHeadingDeg);
    if (60.0f > pes::CallFromPesFrame<float>(s, pes_fn_140481B00, doing + kMotionGoesAt, heading)) {
      if (dir * run_x > -0.1f && 3.5f > dir * ahead.x - dir * here.x && !(0.1f < std::fabs(run_x))) run_x = dir * -0.1f;
      if (0.05f > std::fabs(run_z) && std::fabs(ahead.z - here.z) > 2.0f) run_z += run[2];
    }
    if ((tight || kick_coming) && 0.05f > std::fabs(run_z)) run_z = along(goes + 90.0f, 0.1f);
  }
  const uint64_t their_team = call_team(opponents);
  const bool free_to_drop = pes::CallFromPesFrame<bool>(s, pes_fn_1405A4830, teams, target, 0, 1);

  float spot_x, spot_z, rate_kept = rate;
  if (restart == 4 && ball_man == target) {  // a corner, his man has the ball
    float x = 0, z = 0;
    uint32_t target_cell = target;
    pes::CallFromPesFrame(s, pes_fn_1406228E0, who, man, AddressOf(target_cell), AddressOf(z));
    x = std::bit_cast<float>(target_cell);
    spot_x = x;
    spot_z = z;
    rate_kept = 100;
  } else if (pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, teams, target)) {  // who the restart goes to
    const uint64_t pitch = At<uint64_t>(Main() + kMainField);
    float x = dir * 3.0f + ahead.x, z = ahead.z;
    if (At<float>(pitch + kSpotLine) > std::fabs(x)) x = Sign(ahead.x) * At<float>(pitch + kSpotLine);
    if (std::fabs(z) > At<float>(pitch + kBoxHalf) + 3.5f) z = (At<float>(pitch + kBoxHalf) + 3.5f) * Sign(z);
    At<float>(team + kTeamRates + 4 * k) = rate;
    At<uint8_t>(team + kTeamCushion + k) = danger;
    out = {x, 0, z};
    return;
  } else if (set_piece() || pes::CallFromPesFrame<bool>(s, pes_fn_140625B60, who)) {
    const float spot_side = Sign(At<float>(match + kMatchSpot + 8)), his_side = Sign(ahead.z);
    float degrees;
    if (spot_side == his_side && 5.0f > std::fabs(ahead.z)) {  // in front of goal on the kick's side
      float buffer[4] = {};
      degrees = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A4DB20, AddressOf(buffer), int(forward)));
      degrees = Wrap360(degrees + dir * (At<float>(match + kMatchSpot + 8) > 0.0f ? 8.0f : -8.0f));
    } else {
      degrees = Wrap360(bearing(ahead.x, ahead.z, goal[0], goal[2]));
    }
    const uint64_t pitch = At<uint64_t>(Main() + kMainField);
    const float box = At<float>(pitch + kBoxLine);
    float step = Ramp(dir * ahead.x, 6.0f - At<float>(pitch + kHalfLength), -box) * 1.75f + 0.65f;
    if (level(target) >= 3) {
      const uint64_t him = player(target);
      const float to_aim = bearing(ahead.x, ahead.z, At<float>(him + kPlayerAim), At<float>(him + kPlayerAim + 8));
      if (90.0f > apart(to_aim, At<float>(their_team + kTeamHeadingDeg))) step = std::max(step, 2.2f);
    }
    spot_x = along(degrees, step) + ahead.x;
    degrees += 90.0f;
    spot_z = along(degrees, step) + ahead.z;
    const uint64_t pitch_now = At<uint64_t>(Main() + kMainField);
    if (std::fabs(spot_x) > At<float>(pitch_now + kHalfLength)) spot_x = Sign(spot_x) * At<float>(pitch_now + kHalfLength);
    if (std::fabs(spot_z) > At<float>(pitch_now + kHalfWidth)) spot_z = Sign(spot_z) * At<float>(pitch_now + kHalfWidth);
    if (restart == 4) {  // ten metres from a corner
      const float kick_z = At<float>(match + kMatchSpot + 8), dx = At<float>(match + kMatchSpot) - spot_x, dz = kick_z - spot_z;
      if (100.0f > dz * dz + dx * dx) spot_z = kick_z - Sign(kick_z) * root(100.0f - std::fabs(dx) * std::fabs(dx));
    }
  } else {
    const float to_goal = Wrap360(bearing(ahead.x, ahead.z, goal[0], goal[2]));
    const float his_x = dir * ahead.x;
    const float line = At<float>(At<uint64_t>(teams + kTeamsAnalysis) + kOwnLine + kOwnLineBytes * ours);
    float near_goal;
    {
      const float low = 20.0f - At<float>(At<uint64_t>(Main() + kMainField) + kBoxLine);
      near_goal = low >= his_x ? 1.0f : his_x >= 20.0f ? 0.0f : (his_x - 20.0f) / (low - 20.0f);
    }
    if (At<uint8_t>(team + kTeamPressTimerOn) != 0) {
      const uint32_t timer = At<uint32_t>(team + kTeamPressTimer);
      const float full = frames(10.0f), from = frames(4.0f), now = float(timer);
      const float pressed = !(from < now) ? 0.0f : !(now < full) ? 1.0f : (now - from) / (full - from);
      near_goal = std::max(pressed, near_goal);
    }
    const uint8_t attack = At<uint8_t>(team + kTeamAttackLevel);
    const uint32_t since = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsBallEvents),
                                                           At<uint64_t>(Main() + kMainMatch));
    if (since < uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0)) << 2 &&
        At<int32_t>(match + kMatchPossessionWon + 4 * opponents) == 1)
      near_goal = 1;
    float room = 6.0f - near_goal * 4.0f;  // m goal side of him

    const uint64_t lines = At<uint64_t>(teams + kTeamsAnalysis);
    const auto last_men = [&](uint64_t at) {
      const uint64_t list = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71500, lines, int(forward));
      return At<uint32_t>(list + (ours < 2 ? 0x58 * uint64_t(ours) + at : 0));
    };
    if (const uint32_t last = last_men(8); IsPlayer(last)) {
      Vec3 place = At<Vec3>(body(last) + kMotionPosition);
      if (last == man && !(dir * line < dir * place.x)) {  // he is our last man, on the line
        if (const uint32_t next = last_men(0x10); IsPlayer(next)) {
          place = At<Vec3>(body(next) + kMotionPosition);
          const float gap = std::fabs(line - place.x);
          const float share = 1.0f >= gap ? 0.0f : gap >= 3.0f ? 1.0f : (gap - 1.0f) * 0.5f;
          if (!told(kInstructionMarkTight, kNoMan)) room += (0.8f - room) * (share * 100.0f) / 100.0f;
        }
      }
    }
    // Which way the man with the ball faces, against the way to our man's opponent.
    const auto facing_him = [&](uint32_t with_ball, float& distance) {
      const Vec3 from = At<Vec3>(body(with_ball) + kMotionPosition);
      const float facing = At<float>(body(with_ball) + kMotionFacing);
      const float to_him = bearing(from.x, from.z, ahead.x, ahead.z);
      const float off = apart(facing, to_him);
      distance = (ahead.x - from.x) * (ahead.x - from.x) + (ahead.z - from.z) * (ahead.z - from.z);
      return off;
    };
    if (told(kInstructionOwnLine, kNoMan) && !kick_coming) {
      if (IsPlayer(carrier)) {
        float unused;
        const float off = facing_him(carrier, unused);
        const float share = 90.0f >= off ? 1.0f : off >= 150.0f ? 0.0f : (off - 150.0f) / -60.0f;
        room += share * 100.0f * (1.0f - room) / 100.0f;
      }
    } else if (told(kInstructionMarkTight, kNoMan) && danger) {
      uint32_t with_ball = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
      if (!IsPlayer(with_ball)) with_ball = At<uint32_t>(call_team(opponents) + kTeamMainMan);
      if (IsPlayer(with_ball)) {
        float squared;
        const float off = facing_him(with_ball, squared);
        const float open = 60.0f >= off ? 1.0f : off >= 120.0f ? 0.0f : (off - 120.0f) / -60.0f;
        const float distance = root(squared);
        const float far = 8.0f >= distance ? 0.0f : distance >= 15.0f ? 1.0f : (distance - 8.0f) / 7.0f;
        const float box = At<float>(field + kBoxLine), ball_x = dir * At<float>(lines + kBallAhead), low = -box - 5.0f, high = 10.0f - box;
        const float upfield = low >= ball_x ? 0.0f : ball_x >= high ? 1.0f : (ball_x - low) / (high - low);
        room += upfield * far * open * 3.0f;
      }
    } else if (hold) {
      room = 1;
    } else if (pes::CallFromPesFrame<int>(s, pes_fn_140A62180, teams, int(man >= uint32_t(kTeamSize) && man < 22), kTeamPressuring) != 0) {
      room += 2.0f;
    }
    float level_cell[4] = {};
    const uint64_t of_level = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A40BD0, call_team(ours), AddressOf(level_cell));
    room += pes::CallFromPesFrame<float>(s, pes_fn_140A603C0, of_level, kLevelRoom);

    if (tight && (!danger || dir * At<float>(lines + kBallAhead) > his_x + 15.0f || !free_to_drop)) room = 1.2f;
    if (At<int32_t>(match + kMatchRestart) == 3 && At<int32_t>(match + kMatchGoalKickStep) == 1) room = 1.2f;

    if (level(target) >= 3) {  // a fast man making for our goal is given room
      const uint64_t him = player(target);
      const float to_aim = bearing(ahead.x, ahead.z, At<float>(him + kPlayerAim), At<float>(him + kPlayerAim + 8));
      if (90.0f > apart(to_aim, At<float>(their_team + kTeamHeadingDeg))) {
        const float box = -At<float>(field + kBoxLine);
        room = std::max(Ramp(his_x, box - 10.0f, box) * 2.0f + 1.0f, room);
      }
    }
    {  // the slower of the two keeps off
      const uint8_t mine_speed = At<uint8_t>(gifts(man) + kGiftSpeed);
      const float faster = float(int(At<uint8_t>(gifts(target) + kGiftSpeed)) - int(mine_speed));
      const float share = 0.0f >= faster ? 0.0f : faster >= 20.0f ? 1.0f : faster / 20.0f;
      const float depth = Ramp(dir * stands.x, -At<float>(field + kBoxLine), -At<float>(field + kSpotLine));
      if (danger) room += depth * share * 2.0f;
    }

    const int his_line = At<int32_t>(shape + kShapeLines + 8 * k);
    if (restart == 5 && (pes::CallFromPesFrame<bool>(s, pes_fn_140510B50, teams) || set_piece())) {
      if (14.0f - At<float>(field + kBoxLine) > his_x && 10.0f > std::fabs(line - ahead.x)) room = std::min(room, 1.8f);
      for (int i = 0; i < 2; ++i) {
        const uint32_t taker = At<uint32_t>(match + kMatchTaker + 4 * i);
        if (!IsPlayer(taker)) continue;
        const int kind = At<int8_t>(motion(taker) + 1);
        if (kind != 0x20 && kind != 0x26) continue;
        if (pes::CallFromPesFrame<bool>(s, pes_fn_140510A70, teams, uint32_t(int64_t(fps() * 0.8f + 0.5f)))) room += 1.5f;
        break;
      }
    }
    spot_x = along(to_goal, room) + ahead.x;
    spot_z = along(to_goal + 90.0f, room) + ahead.z;

    // A man in a line does not drop behind it: the point is where the way from the ball to his man crosses it.
    if ((his_line != 0 || hold) && !danger && !own_line && !tight) {
      float spare_depth = At<float>(shape + kShapeDeepSpare);
      float depth = At<float>(shape + kShapeDeepLine) - pes::CallFromPesFrame<float>(s, pes_fn_140625A70, who) * dir;
      float ball_depth = dir * At<float>(lines + kBallAhead) - spare_depth;
      if (depth > 0.0f && (attack >= 3 || hold)) {
        const uint32_t won = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A74EC0, At<uint64_t>(teams + kTeamsBallEvents),
                                                             At<uint64_t>(Main() + kMainMatch));
        const float late = frames(3.0f), early = frames(2.0f), now = float(won);
        const float just_won = !(early < now) ? 1.0f : !(now < late) ? 0.0f : (now - late) / (early - late);
        ball_depth += just_won * 10.0f;
        depth = std::max(0.0f, depth - just_won * 20.0f);
      }
      const Vec3 place = At<Vec3>(shape + marking::kShapePlaces + 12 * k);
      float line_x = place.x - dir * depth;
      const bool drop = attack >= 3 || At<uint32_t>(team + kTeamMarks + 4 * k) == At<uint32_t>(team + kTeamSpecial) || hold;
      if (drop && dir * line_x + 5.0f > his_x) line_x = dir + dir + ahead.x;
      const float half_width = At<float>(At<uint64_t>(Main() + kMainField) + kHalfWidth);
      float left[4] = {line_x, 0, half_width, 0};
      float right[4] = {line_x, 0, -At<float>(At<uint64_t>(Main() + kMainField) + kHalfWidth), 0};
      float from[4], to[4] = {ahead.x, ahead.y, ahead.z, 0}, hit[4] = {};
      const Vec3 at = At<Vec3>(lines + kBallAhead);
      from[0] = at.x, from[1] = at.y, from[2] = at.z, from[3] = 0;
      pes::CallFromPesFrame(s, pes_fn_140A90D30, AddressOf(hit), AddressOf(left), AddressOf(right), AddressOf(from), AddressOf(to));
      const float margin = 4.0f >= ball_depth ? 0.0f : ball_depth >= 8.0f ? 1.0f : (ball_depth - 4.0f) * 0.25f;
      if (dir * line_x > his_x && hit[1] != -1.0f && !(margin == 0.0f && his_line != 2) && 8.0f > std::fabs(hit[2] - place.z) &&
          dir * At<float>(lines + kBallAhead) + 5.0f > his_x) {
        spot_z = hit[2];
        spot_x = hit[0];
        At<uint8_t>(team + kTeamHeld + k) = 1;
      }
    }
    if (restart == 4) {
      const float kick_z = At<float>(match + kMatchSpot + 8), dx = At<float>(match + kMatchSpot) - spot_x, dz = kick_z - spot_z;
      if (100.0f > dz * dz + dx * dx) spot_z = kick_z - root(100.0f - std::fabs(dx) * std::fabs(dx)) * Sign(kick_z);
    }
  }

  // His man's run added along the pitch, unless the line holds him.
  if (At<uint8_t>(doing + kMotionKindAt) != 1 && At<uint8_t>(team + kTeamHeld + k) == 0 && free_to_drop) {
    bool add = 0.0f > dir * run_x;
    if (!add) {
      const float after = float(uint32_t(int64_t(ahead_frames))) * At<float>(mine + kMotionVelocity) + here.x;
      add = dir * ahead.x - after * dir > 2.0f;
    }
    if (add) {
      const float depth = Ramp(dir * stands.x, -At<float>(field + kHalfLength), -At<float>(field + kBoxLine));
      spot_x += run_x * run_share * depth;
    }
  }

  // The blend with his place in the formation, both still PES's.
  const Vec3 place = At<Vec3>(shape + marking::kShapePlaces + 12 * k);
  float ahead_cell[4] = {ahead.x, ahead.y, ahead.z, 0};
  float x_cell = pes::CallFromPesFrame<float>(s, pes_fn_140625E00, record, who, team, man, AddressOf(ahead_cell), rate_kept, int(flag), spot_x,
                                              place.x, place.z, danger ? 1.0f : 0.0f);
  float z_cell = At<float>(shape + marking::kShapePlaces + 12 * k + 8);
  float spare_again[4] = {};
  pes::CallFromPesFrame(s, pes_fn_1406276B0, record, who, team, man, AddressOf(target_word), rate_kept, spot_z + run_z * run_share * 0.8f,
                        AddressOf(x_cell), AddressOf(z_cell), At<float>(shape + marking::kShapePlaces + 12 * k), AddressOf(spare_again),
                        danger ? 1.0f : 0.0f);

  // Inside the pitch, and not on top of our keeper in his area.
  float x = x_cell, z = z_cell;
  {
    const uint64_t pitch = At<uint64_t>(Main() + kMainField);
    const float back = float(-int8_t(forward)), deepest = At<float>(pitch + kHalfLength) + 0.62f, widest = At<float>(pitch + kHalfWidth) - 0.62f;
    if (back * x > deepest) x = back * deepest;
    if (std::fabs(z) > widest) z = Sign(z) * widest;
  }
  if (const uint32_t keeper = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams, ours); IsPlayer(keeper)) {
    float at[4] = {};
    *reinterpret_cast<Vec3*>(at) = At<Vec3>(body(keeper) + kMotionPosition);
    float point[4] = {x, 0, z, 0};
    const uint64_t events = At<uint64_t>(teams + kTeamsBallEvents);
    const auto event = [&] { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0); };
    bool set_kick = false;
    if (At<int32_t>(event()) == 3) set_kick = At<int32_t>(event() + kEventRestart) == 4 || At<int32_t>(event() + kEventRestart) == 5;
    if (At<int32_t>(match + kMatchPlay) == kInPlay && !set_kick && -At<float>(field + kGoalAreaLine) > at[0] * dir &&
        At<float>(field + kGoalAreaHalf) > std::fabs(at[2]) && 36.0f > (at[2] - z) * (at[2] - z) + (at[0] - x) * (at[0] - x)) {
      float t0 = 0, t1 = 0, inward[4] = {0, 0, z, 0};
      const int crossings = pes::CallFromPesFrame<int>(s, pes_fn_140A907C0, AddressOf(t0), AddressOf(t1), AddressOf(point), AddressOf(inward),
                                                       AddressOf(at), 6.0f);
      x = point[0];
      z = point[2];
      const float dx = inward[0] - x, dz = inward[2] - z;
      if (crossings >= 2) {
        const float x1 = t1 * dx + x, z1 = t1 * dz + z, x0 = t0 * dx + x, z0 = t0 * dz + z;
        if (x1 * dir > x0 * dir)
          x = x1, z = z1;
        else
          x = x0, z = z0;
      } else if (crossings == 1) {
        x = t0 * dx + x;
        z = t0 * dz + z;
      }
    }
  }
  At<float>(team + kTeamRates + 4 * k) = rate_kept;
  At<uint8_t>(team + kTeamCushion + k) = danger;
  out = {x, 0, z};
}

}  // namespace pes::mark_place
