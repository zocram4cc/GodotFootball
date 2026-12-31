// Which opponents need a man: the back line's depth (0x140531260) and the list of those to be marked (0x1405325E0), the most advanced first.
// docs/atlas/defenceMark.md says what each setting does.
#include <cmath>

#include "marking.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A627E0) X(140A63950) X(140A62180) X(141E5D4C0) X(141E532E0) X(141E532D0) X(14062ACF0) X(14052C720)       \
  X(140528070) X(14052A350) X(14052C8B0) X(14062C400) X(140A6C6D0) X(14052D350) X(14052C440) X(140529490) X(140529430) X(140A71540)       \
  X(140439E50) X(14043A020) X(14043A0A0) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::marking {

using namespace pes::carrier;
using namespace pes::defence;

namespace {

constexpr uint64_t kAnalysisOffsideLine = 0x44;  // a team's, kOffsideLineBytes apart
constexpr uint64_t kAnalysisNextMan = 0x2483C;   // who is next at a loose ball
constexpr uint64_t kBallFlags = 0x2798;          // of the ball; one bit, INF: it is on the far side of the play
constexpr uint32_t kBallFarSide = 0x1000;
constexpr uint64_t kMatchSpecialMan = 0x173C;    // INF: an opponent the match singles out
constexpr uint64_t kTeamBackLineRear = 0x875C;
constexpr int kMarkTable = 0xBC;                 // constant_team.bin, defenceMark.o
constexpr int kGoalKick = 3, kCorner = 4, kFreeKick = 5, kPenalty = 6;  // restarts, restart/restart.hpp
constexpr int kDefensiveStyle = 4;
constexpr float kWalking = 0.6944444f;           // m/s: how PES smooths a man's run

// Offsets into defenceMark.o (docs/atlas/defenceMark.md); the u32 ones are read as whole metres.
constexpr uint64_t kAddAngleKickOff = 0x08, kCheckRearOffenceDist = 0x60, kCheckRearOffenceDistFar = 0x64, kCheckReverseSideXDist = 0x68,
                   kContinueAddAngleLimit = 0x78, kContinueAddStartLine = 0x7C, kContinueAddWideLimit = 0x80, kNeedMarkAngleBase = 0xC8,
                   kReverseSideAddWideLimit = 0x104;

// 0 to 360, 0 if both are one point (PES's floats, not the nearest to 180 / pi).
float RawBearing(PesState& s, float from_x, float from_z, float to_x, float to_z) {
  if (to_z == from_z && to_x == from_x) return 0;
  constexpr float kFullTurnRadians = 6.2831855f, kDegrees = 57.295776f;
  float radians = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - from_x, to_z - from_z);
  if (0.0f > radians) radians += kFullTurnRadians;
  return radians * kDegrees;
}

}  // namespace

void BackLine(PesState& s, Marking& marking, const Side& side, uint64_t team) {
  const Numbers& n = kPes;
  marking.back_line_x = 0;
  marking.back_men = 0;
  const uint64_t analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
  const uint64_t real = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side);
  const float forward = float(At<int8_t>(team + kTeamForward));
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(side.side * kTeamSize + k);
    if (At<int32_t>(real + kTeamPositions + 4 * NumberOf(man)) == 0 || At<int32_t>(real + kTeamLines + kLineBytes * NumberOf(man)) != 0) continue;
    // Back-line men near the offside line, the nearer the less the ball is past it.
    const float line = At<float>(analysis + kAnalysisOffsideLine + kOffsideLineBytes * side.side);
    const float past = forward * At<float>(analysis + kAnalysisBall) - forward * line;
    const float held = past > n.back_line_ball_past ? n.back_line_ball_past : 0.0f > past ? 0.0f : past;
    const Vec3& at = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man) + kMotionPosition);
    const float reach = held / n.back_line_ball_past * n.back_line_near_more + n.back_line_near;
    if (std::abs(at.x - At<float>(analysis + kAnalysisOffsideLine + kOffsideLineBytes * side.side)) > reach) continue;
    ++marking.back_men;
    marking.back_line_x = at.x + marking.back_line_x;
  }
  if (marking.back_men == 0)
    marking.back_line_x = forward * At<float>(real + kTeamBackLineRear);
  else
    marking.back_line_x /= float(marking.back_men);
}

void WhoNeedsAMarker(PesState& s, Marking& marking, const Side& side, uint64_t team, uint64_t listed, uint8_t& count) {
  const Numbers& n = kPes;
  const int ours = side.side;
  const uint64_t teams = side.teams;
  const int8_t forward = At<int8_t>(team + kTeamForward);
  const uint64_t ball = At<uint64_t>(Main() + kMainBall), analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const uint32_t holder = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  const uint64_t table = pes::CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, side.constants, kMarkTable);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  const uint32_t frame = At<uint32_t>(match + kMatchFrame);
  const float line = pes::CallFromPesFrame<float>(s, pes_fn_14062ACF0, teams, ours);
  const auto team_of = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };
  const auto body_of = [&](uint32_t man) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man); };
  const auto ordered = [&](Instruction what, uint32_t whom) { return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, teams, ours, int(what), whom); };

  // The man at the ball, or next at it.
  uint32_t target = holder;
  if (!IsPlayer(target)) target = At<uint32_t>(analysis + kAnalysisNextMan);
  if (!IsPlayer(target)) target = At<uint32_t>(team_of(ours <= 1 ? ours == 0 : 0) + kTeamGoesForTheBall);

  constexpr uint32_t kAnybody = 255;
  const bool gegenpress = ordered(kGegenpress, kAnybody);
  int attack = At<int32_t>(team_of(ours) + kTeamAttackLevel);
  const uint64_t now = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(now + kMatchPlay) != kInPlay && At<int32_t>(now + kMatchRestart) == kFreeKick) attack = attack > 2 ? 2 : attack < 0 ? 0 : attack;
  const bool presses = attack >= kAllForward || gegenpress;

  // The man the match singles out stays listed with the marker he had, even while he takes a set piece.
  const uint32_t special = At<uint32_t>(now + kMatchSpecialMan);
  const uint32_t his_marker = marking.marker_before[IsPlayer(special) ? special % kTeamSize : 0];
  const bool keeps_special = pes::CallFromPesFrame<bool>(s, pes_fn_14052C720, AddressOf(side), special, his_marker);

  const int play = At<int32_t>(match + kMatchPlay);
  const int restart = play == kInPlay ? 0 : At<int32_t>(match + kMatchRestart);
  const bool set_at_the_goal = play != kInPlay && (At<int32_t>(match + kMatchRestart) == kCorner || At<int32_t>(match + kMatchRestart) == kPenalty);

  const uint32_t first_opponent = uint32_t((ours <= 1 ? ours == 0 : 0) * kTeamSize);
  for (int i = 0; i < kTeamSize; ++i) {
    const int32_t number = At<Listed>(listed + sizeof(Listed) * i).number;
    const uint32_t man = first_opponent + uint32_t(number);
    const auto add = [&] {
      if (count < kTeamSize) marking.to_mark[count] = number;
      ++count;
    };
    if (pes::CallFromPesFrame<bool>(s, pes_fn_140528070, AddressOf(marking), AddressOf(side), restart, man, AddressOf(count))) {
      if (keeps_special && man == special) {
        add();
        marking.set_piece_men = uint16_t(marking.set_piece_men | 1u << number);
      }
      continue;
    }
    const bool marked = number < kTeamSize && IsPlayer(marking.marker_before[number]);
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14052A350, AddressOf(side), man, int(marked))) continue;
    if (restart != 0 && pes::CallFromPesFrame<bool>(s, pes_fn_14052C8B0, AddressOf(marking), AddressOf(side), restart, man, AddressOf(count))) continue;
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14062C400, teams, man)) {
      add();
      continue;
    }
    if (set_at_the_goal) continue;

    // Where he will be in a tenth of a second.
    const uint64_t body = body_of(man);
    Vec3 step;
    pes::CallFromPesFrame(s, pes_fn_140A6C6D0, body, AddressOf(step), kWalking / pes::CallFromPesFrame<float>(s, pes_fn_141E532D0));
    const float frames = float(uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.look_ahead_seconds + 0.5f)));
    const Vec3& at = At<Vec3>(body + kMotionPosition);
    const Vec3 then{step.x * frames + at.x, step.y * frames + at.y, step.z * frames + at.z};
    if (pes::CallFromPesFrame<bool>(s, pes_fn_14052D350, AddressOf(side), man, AddressOf(then), marking.back_line_x, AddressOf(marking))) continue;

    // How wide to either side of the ball, and how far off the straight way to our goal, a man is still taken.
    const uint64_t field = At<uint64_t>(Main() + kMainField);
    float wide = (At<float>(field + kFieldBoxHalfWidth) + n.wide_beyond_the_box) * n.both_sides;
    float angle = At<float>(table + kNeedMarkAngleBase);
    const uint32_t fps = uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0));
    if (frame < fps * uint32_t(n.kick_off_seconds) && pes::CallFromPesFrame<int>(s, pes_fn_140A62180, teams, ours, kDefensiveStyle) != 1)
      angle += At<float>(table + kAddAngleKickOff);
    float start = line, held = 0, more_facing = 0;
    if (marked) {  // a man marked before is held on to
      start = float(At<int32_t>(table + kContinueAddStartLine)) + line;
      held = 1;
      angle += At<float>(table + kContinueAddAngleLimit);
      more_facing = n.marked_adds_facing;
      wide += float(At<int32_t>(table + kContinueAddWideLimit));
    }
    const float from_line = std::abs(At<float>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisOffsideLine + kOffsideLineBytes * ours) - then.x);
    if (float(At<int32_t>(table + kCheckReverseSideXDist)) > from_line && (At<uint32_t>(ball + kBallFlags) & kBallFarSide))
      wide += float(At<int32_t>(table + kReverseSideAddWideLimit));

    // Far up from the last line only a man near the way from the ball to our goal is taken.
    if (from_line > float(At<int32_t>(table + kCheckRearOffenceDist)) && restart != kGoalKick) {
      if (!presses && !ordered(kTightMarking, man) && !pes::CallFromPesFrame<bool>(s, pes_fn_14052C440, AddressOf(side), man) &&
          float(forward) * then.x > start)
        continue;
      const float nearness = pes::CallFromPesFrame<float>(s, pes_fn_140529490, teams, man);
      if (!ordered(kTightMarking, man) && pes::CallFromPesFrame<int>(s, pes_fn_140529430, teams, ours) < n.pressers_enough && man != target &&
          from_line > float(At<int32_t>(table + kCheckRearOffenceDistFar))) {
        const float back = pes::CallFromPesFrame<float>(s, pes_fn_140A71540, analysis, int(uint8_t(forward)));
        float bearing;
        pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(bearing), analysis + kAnalysisBall, AddressOf(then));
        if (pes::CallFromPesFrame<float>(s, pes_fn_14043A020, back, AddressOf(bearing)) > nearness * n.near_adds_angle + angle) continue;
      }
    }

    // A man behind the back of the man on the ball, far from the last line, is left while few are pressing.
    if (IsPlayer(target) && man != target) {
      const float nearness = pes::CallFromPesFrame<float>(s, pes_fn_140529490, teams, man);
      const bool may_leave = !(nearness >= (marked ? n.near_marked : n.near_unmarked));
      const Vec3 his = At<Vec3>(body_of(target) + kMotionPosition);
      const float dx = his.x - then.x, dz = his.z - then.z;
      bool behind = restart == 0 && may_leave;
      if (held + n.left_from > std::sqrt(dz * dz + dx * dx)) behind = false;
      if (ordered(kTightMarking, man)) behind = false;
      if (pes::CallFromPesFrame<int>(s, pes_fn_140529430, teams, ours) < n.pressers_enough && behind &&
          std::abs(marking.back_line_x - then.x) > held + n.left_from_line) {
        const float facing = At<float>(body_of(target) + kMotionFacing);
        const float way = RawBearing(s, his.x, his.z, then.x, then.z);
        if (std::abs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, facing, way)) > more_facing + n.in_his_view) continue;
      }
    }

    // Wide of the ball a man is taken only near our box, or with tight marking.
    if (std::abs(then.z - At<float>(analysis + kAnalysisBall + 8)) > wide && !ordered(kTightMarking, man)) {
      const uint64_t pitch = At<uint64_t>(Main() + kMainField);
      if (!(held + At<float>(pitch + kFieldBoxHalfWidth) > std::abs(then.z))) continue;
      if (!(float(-forward) * then.x > At<float>(pitch + kFieldBoxLine) - n.before_the_box - held)) continue;
    }
    add();
  }
}

}  // namespace pes::marking
