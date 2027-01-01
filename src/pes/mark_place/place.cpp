#include "numbers.hpp"
#include "place.hpp"

#include <algorithm>
#include <cmath>

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(140A489F0) X(14124DAD0) X(140A63950) X(140A40BD0) X(140A603C0) X(140625BF0) X(140628980) X(140628C80)       \
  X(140623750) X(1406291F0) X(140A42A40) X(140A58340) X(140A58320) X(140439E50) X(141E532D0) X(141E532E0) X(140A6C6D0) X(140A92D40)       \
  X(140A8F7C0) X(14046F230) X(140A4DB20) X(1404BCAD0) X(140A533A0) X(140A71260) X(140A71520) X(140A57800) X(140A90D30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace pes::mark_place {

using namespace pes::carrier;
using namespace pes::defence;
using marking::MarkedMan;
using marking::Marking;
using marking::Side;

namespace {

constexpr uint64_t kTeamSeen = 0x608;           // a byte a man: has his man in view
constexpr uint64_t kTeamPlaces = 0x584;         // twelve bytes a man: where he is to stand against his man
constexpr uint64_t kTeamSteady = 0x218;         // of the match's team, INF: while not above the period, what was kept is thrown away
constexpr uint64_t kTeamLineDepth = 0x875C;     // of the match's team, INF: how far the side's line lets a follower drop
constexpr uint64_t kShapeLineSlots = 0x3CAC;    // of the shape, twelve bytes a man: a place whose depth he does not go behind
constexpr uint64_t kGiftsMarking = 0x15;        // an ability (OPEN which): the better, the oftener he looks at his man again
constexpr uint64_t kGiftsViewAngle = 0x128;     // of the player, read by 0x140A58340
constexpr uint64_t kGiftSkills = 0x40;
constexpr int kMarkingSkill = 22;               // a skill bit that looks every frame
constexpr int kInstructionB = 11, kInstructionC = 12;  // OPEN: instructions that look every other frame at the least
constexpr int kOrderUnknown2B = 0x2B;           // a task given beside the order that leaves his place alone (OPEN)
constexpr uint64_t kTeamTaskGiven = 0xB748;
constexpr uint64_t kFieldHalfWidth = 0x04;

constexpr float kDegrees = 57.2957763671875f, kTurn = 6.2831854820251465f;  // PES's own floats

const Numbers& n = kPes;

// How often he looks at his man again, in frames: the better the ability, the oftener; one skill every frame.
uint8_t FramesBetweenLooks(PesState& s, const Side& side, uint64_t our_team, uint32_t man) {
  const auto gifts = [&] {
    return pes::CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man));
  };
  const uint8_t ability = At<uint8_t>(gifts() + kGiftsMarking);
  const uint64_t his = gifts();
  uint8_t every = 1;
  if (ability <= n.look_always_above && !(At<uint64_t>(his + kGiftSkills) >> kMarkingSkill & 1))
    every = ability > n.look_above[0]   ? n.look_every[0]
            : ability > n.look_above[1] ? n.look_every[1]
            : ability > n.look_above[2] ? n.look_every[2]
                                        : n.look_every[3];
  const auto told = [&](int instruction) {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A63950, side.teams, side.side, instruction, 255);
  };
  if (told(kInstructionC) || told(kInstructionB)) every = std::min<uint8_t>(every, n.look_told_every);
  float spare[4] = {};
  const uint64_t level = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A40BD0, our_team, AddressOf(spare));
  return uint8_t(every + uint8_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_140A603C0, level, n.look_level_argument))));
}

// What was kept of last frame holds while it is the same man's, the side is steady and his order is still the match's.
bool StillGood(PesState& s, const Marking& marking, const Side& side, uint64_t team, int k, uint32_t target, uint32_t period) {
  const auto match_team = [&] { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side); };
  return target == marking.kept[k].target && marking.marks_before[k] == target && At<uint32_t>(match_team() + kTeamSteady) > period &&
         At<int32_t>(team + kTeamOrders + 4 * k) == At<int32_t>(match_team() + kTeamOrders + 4 * k);
}

float Wrapped360(float a) {
  if (0.0f > a) return a + 360.0f;
  return a >= 360.0f ? a - 360.0f : a;
}
float Wrapped180(float a) {
  if (std::fabs(a) > 180.0f) a -= (0.0f > a ? -1.0f : 1.0f) * 360.0f;
  return a;
}

// Sideways across our attack he steps a short way toward his place, straight up or back a long one; between, by the angle.
float StepTowardHisPlace(float off) {
  float across = 1;
  if (!(n.across_from >= off) && !(off >= n.across_back)) {
    if (n.across_full > off)
      across = (off - n.across_full) / -(n.across_full - n.across_from);
    else
      across = n.across_end >= off ? 0.0f : (off - n.across_end) / (n.across_back - n.across_end);
  }
  return n.step_straight - across * n.step_across_less;
}

}  // namespace

void PlaceMarkers(PesState& s, Marking& marking, const Side& side, uint64_t team, uint32_t period, uint32_t phase) {
  const int ours = side.side;
  const uint64_t record = AddressOf(marking), who = AddressOf(side);
  const auto call_team = [&](int which) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), which); };

  if (At<uint8_t>(team + kTeamHasTheBall) != 0) {  // with the ball, only the men still keeping somebody, every `period` frames
    const uint32_t frame = uint32_t(At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame));
    if (frame % period != phase && period != 1) return;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t target = At<uint32_t>(team + kTeamMarks + 4 * k);
      if (!IsPlayer(target)) continue;
      pes::CallFromPesFrame(s, pes_fn_140628C80, record, who, team, uint32_t(ours * kTeamSize + k), target);
    }
    return;
  }

  uint32_t afresh = period;  // 1 from the first man thrown away on: he and all after him are placed this frame
  for (int k = 0; k < kTeamSize; ++k) {
    const uint32_t man = uint32_t(ours * kTeamSize + k);
    const uint32_t target = At<uint32_t>(team + kTeamMarks + 4 * k);
    if (!IsPlayer(target)) continue;
    At<uint8_t>(team + kTeamSeen + k) = 0;
    MarkedMan& kept = marking.kept[k];

    if (!StillGood(s, marking, side, team, k, target, afresh)) {
      kept = MarkedMan{255, {}, {}};
      afresh = 1;
    }

    const uint8_t every = FramesBetweenLooks(s, side, call_team(ours), man);

    if (At<int32_t>(team + kTeamTaskGiven + 4 * k) == kOrderUnknown2B) continue;

    const auto sees = [&] { return pes::CallFromPesFrame<bool>(s, pes_fn_140625BF0, record, who, team, man, target); };
    Vec3& stands = At<Vec3>(team + kTeamPlaces + 12 * k);
    if (!sees() && afresh != 1) {
      pes::CallFromPesFrame(s, pes_fn_140628980, record, who, team, man, target);
    } else {
      const uint32_t frame = uint32_t(At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame));
      if (frame % every != 0 && afresh != 1) {  // not his frame: where the order sends him, and what he kept moves only if seen again
        stands = At<Vec3>(call_team(ours) + kTeamOrderPlaces + kOrderPlaceBytes * k);
        if (sees()) {
          float place[4] = {};
          pes::CallFromPesFrame(s, pes_fn_140623750, record, AddressOf(place), who, team, man);
          pes::CallFromPesFrame(s, pes_fn_1406291F0, record, who, k, target, AddressOf(place));
        }
      } else {
        float place[4] = {};
        pes::CallFromPesFrame(s, pes_fn_140623750, record, AddressOf(place), who, team, man);
        stands = At<Vec3>(AddressOf(place));
        float copy[4] = {stands.x, stands.y, stands.z, 0};
        pes::CallFromPesFrame(s, pes_fn_1406291F0, record, who, k, target, AddressOf(copy));
      }
    }
    const int order = At<int32_t>(team + kTeamOrders + 4 * k);
    if (order == kMark || order == kCover || order == kNothing) {
      float copy[4] = {stands.x, stands.y, stands.z, 0};
      pes::CallFromPesFrame(s, pes_fn_140A42A40, team, k, AddressOf(copy));
    }
  }
}

bool Sees(PesState& s, uint64_t team, uint32_t man, uint32_t target) {
  const auto body = [&](uint32_t who) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who); };
  const uint64_t he = body(man), him = body(target);
  const uint64_t player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man);
  const float view = pes::CallFromPesFrame<float>(s, pes_fn_140A58340, player);
  float heading[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(heading), he + kMotionPosition, him + kMotionPosition);
  const float off = std::fabs(Wrapped180(heading[0] - At<float>(he + kMotionFacing)));
  bool seen = view >= off;
  if (!seen) {
    const Vec3 &a = At<Vec3>(he + kMotionPosition), &b = At<Vec3>(him + kMotionPosition);
    const float dz = a.z - b.z, dx = a.x - b.x;
    seen = n.view_near > std::sqrt(dz * dz + dx * dx) && n.view_near_angle >= off;  // at his shoulder
  }
  if (!seen) {  // out of view he is still looked for once a second
    const uint32_t frame = uint32_t(At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchFrame));
    seen = frame % uint32_t(pes::CallFromPesFrame<int>(s, pes_fn_141E532E0)) != 0;
  }
  if (!seen) return false;
  At<uint8_t>(team + kTeamSeen + (IsPlayer(man) ? man % kTeamSize : 0)) = 1;
  return true;
}

void Remember(PesState& s, Marking& marking, int k, uint32_t target, const Vec3& place) {
  const uint64_t him = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), target);
  const float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
  float buffer[4] = {};
  const Vec3& velocity =
      At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, him, AddressOf(buffer), n.slow_run / fps));
  float degrees = 0;
  if (velocity.x != 0 || velocity.z != 0) {
    float radians = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, velocity.x, velocity.z);
    if (0.0f > radians) radians += kTurn;
    degrees = radians * kDegrees;
  }
  // His run is taken at a speed by his level, not at the speed he has.
  float speed = 0;
  const int level = pes::CallFromPesFrame<int>(s, pes_fn_140A58320, pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), target));
  if (level >= 1 && level <= 4) {
    speed = n.percent / (pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.run_seconds_per_100m[level - 1]);
  }
  float run[4] = {};
  float angle[4] = {Wrapped360(degrees)};
  pes::CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(run), AddressOf(angle), speed);
  marking.kept[k] = {target, {run[0], run[1], run[2]}, place};
}

void FollowTheRun(PesState& s, const Marking& marking, const Side& side, uint64_t team, uint32_t man, uint32_t target) {
  const int k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  const MarkedMan& kept = marking.kept[k];
  if (kept.target != target) return;
  float run[4] = {kept.run.x, kept.run.y, kept.run.z, 0};
  float way[4] = {}, ahead[4] = {};
  pes::CallFromPesFrame(s, pes_fn_14046F230, AddressOf(run), AddressOf(way));
  const uint8_t forward = At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side) + kTeamForward);
  pes::CallFromPesFrame(s, pes_fn_140A4DB20, AddressOf(ahead), int(forward));
  // A run across or back is turned to at most square with the way we attack.
  const float off = Wrapped180(way[0] - ahead[0]);
  if (std::fabs(off) > n.run_square) {
    const float sign = 0.0f > off ? -1.0f : 1.0f;
    pes::CallFromPesFrame(s, pes_fn_1404BCAD0, AddressOf(run), sign * -1.0f * (std::fabs(off) - n.run_square));
  }
  Vec3 to = At<Vec3>(team + kTeamPlaces + 12 * k);
  const float fast = std::sqrt(run[1] * run[1] + run[0] * run[0] + run[2] * run[2]);
  if (!(n.percent / (pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.stand_below) * n.stand_share > fast))  // else he stands
    to = {to.x + run[0], to.y + run[1], to.z + run[2]};
  // Not farther beyond the side's line, or the place he kept if that is deeper.
  float deepest = At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side) + kTeamLineDepth);
  const float toward = float(int8_t(forward));
  const float kept_depth = toward * kept.place.x;
  if (deepest > kept_depth) deepest = kept_depth;
  deepest -= n.beyond_the_line;
  if (deepest > toward * to.x) to.x = deepest * toward;
  At<Vec3>(team + kTeamPlaces + 12 * k) = to;
}

void WithTheBall(PesState& s, const Marking& marking, const Side& side, uint64_t team, uint32_t man, uint32_t target) {
  const uint8_t forward = At<uint8_t>(team + kTeamForward);
  const uint64_t shape = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side.side) + marking::kTeamShape;
  const auto body = [&](uint32_t who) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), who); };
  const uint64_t he = body(man), him = body(target);
  const uint64_t analysis = At<uint64_t>(side.teams + kTeamsAnalysis);
  const uint64_t field = At<uint64_t>(Main() + kMainField), ball = At<uint64_t>(Main() + kMainBall);
  const int k = IsPlayer(man) ? int(man % kTeamSize) : 0;
  const Vec3 theirs = At<Vec3>(him + kMotionPosition);
  float aim[4] = {theirs.x, theirs.y, theirs.z, 0};
  const float line = At<Vec3>(shape + kShapeLineSlots + 12 * k).x;

  if (pes::CallFromPesFrame<bool>(s, pes_fn_140A533A0, side.teams, 0)) {  // at a set piece: his place in the formation
    pes::CallFromPesFrame(s, pes_fn_140A42A40, team, k, shape + marking::kShapePlaces + 12 * k);
    return;
  }
  const Vec3 mine = At<Vec3>(he + kMotionPosition);
  // Off his man, to the side the analysis gives for him.
  const uint64_t angles = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A71260, analysis, int(uint8_t(-forward)));
  float from_him[4] = {Wrapped360(Wrapped360(At<float>(angles + 4 * uint64_t(target)) + 180.0f))};
  pes::CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(aim), AddressOf(from_him), n.keep_off);

  const float toward = float(int8_t(forward));
  if (0.0f > toward * aim[0] - toward * line) {  // behind the line: back along the way to the ball until on it
    float to_ball[4], from[4] = {aim[0], aim[1], aim[2], 0}, hit[4] = {};
    const Vec3 at = At<Vec3>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball));
    to_ball[0] = at.x, to_ball[1] = at.y, to_ball[2] = at.z, to_ball[3] = 0;
    const float half_width = At<float>(field + kFieldHalfWidth);
    float left[4] = {line, 0, half_width, 0}, right[4] = {line, 0, -half_width, 0};
    const uint64_t out = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A90D30, AddressOf(hit), AddressOf(to_ball), AddressOf(from), AddressOf(left),
                                                         AddressOf(right));
    const Vec3& crossed = At<Vec3>(out);
    aim[0] = crossed.x, aim[1] = crossed.y, aim[2] = crossed.z;
  } else if (std::fabs(aim[2]) > n.inside_from) {
    aim[2] -= (0.0f > aim[2] ? -1.0f : 1.0f) * n.step_inside;  // a step inside
  }

  float from[4] = {mine.x, mine.y, mine.z, 0};
  if (toward * line > toward * from[0]) from[0] = line;
  float heading[4] = {};
  pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(heading), AddressOf(from), AddressOf(aim));
  const float dz = mine.z - aim[2], dx = from[0] - aim[0];
  const float away = std::sqrt(dz * dz + dx * dx);
  const float attack = Wrapped360(pes::CallFromPesFrame<float>(s, pes_fn_140A71520, analysis, int(forward)));
  const float off = std::fabs(Wrapped180(heading[0] - attack));
  const float step = StepTowardHisPlace(off);
  float to[4] = {from[0], from[1], mine.z, 0};
  pes::CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(to), AddressOf(heading), step < away ? step : away);

  if (marking.set_piece_marks_held != 0)
    pes::CallFromPesFrame(s, pes_fn_140A42A40, team, k, AddressOf(to));
  else
    At<Vec3>(team + kTeamPlaces + 12 * k) = {to[0], to[1], to[2]};
}

}  // namespace pes::mark_place
