// Between PES's match and plan.hpp: whether somebody disturbs the keeper (0x14058F430), whether he comes out for a loose ball (0x1405863D0), where
// along its way he can play it (0x14058BD90) and whether a quick ball stays with him (0x14058F220).
#include <bit>
#include <cmath>

#include "../defence_match.hpp"
#include "../keeper_memory.hpp"
#include "../pes_replace.hpp"
#include "plan.hpp"

#define PES_FUNCTIONS(X)                                                                                                                      \
  X(140A48910) X(140A48A10) X(140A48A30) X(140A6CF70) X(140A6E320) X(1404C8EA0) X(140A92D40) X(140A4E720) X(141E532D0) X(141E532E0)            \
  X(140A4F210) X(14043A0A0) X(140A627E0) X(140477130) X(140A76240) X(140A4D350) X(1406B3C50) X(140581B70) X(140581B00) X(140A57800)            \
  X(140439EF0) X(1406B4580)            \
  X(140A57650) X(140A489F0) X(14124DAD0)  \
  X(140A57710) X(140582CB0) X(140A57720) X(140481B00) X(1405082A0) X(140508600) X(140A3E190) X(140A6D400) X(14043A020) X(1405912D0) X(140581D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper;
using namespace pes::save_plan;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMainField = 0x2AA8, kFieldGoalAreaLine = 0x10;  // the second INF: metres from the middle of the pitch
constexpr uint64_t kBodyPosition = 0x55C, kBodyFacing = 0x554, kBodySpeedX = 0x574, kBodySpeedZ = 0x57C;  // metres a frame
constexpr uint64_t kTeamDirection = 0x254;    // a signed byte, +1 or -1: which way the team attacks
constexpr uint64_t kGiftsHeight = 0x31, kGiftsCatching = 0x22;  // cm; 40 to 99
constexpr uint64_t kThinkHasCeiling = 0x1391, kThinkHasFloor = 0x1392, kThinkHeldFor = 0x1394;  // OPEN, names INF
constexpr uint64_t kEventRestart = 0x1C;
constexpr uint64_t kAnalysisNextMan = 0x2483C;  // INF
constexpr uint32_t kFlagBit9 = 1u << 9;       // of Running::flags, OPEN

void Answer(PesState& s, bool answer) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | uint64_t(answer); }

// PES's stack pointer at the calls of the function replaced, and back again.
struct Frame {
  Frame(PesState& state, uint64_t bytes) : s(state), size(bytes) { s.gpr[RSP] -= size; }
  ~Frame() { s.gpr[RSP] += size; }
  uint64_t At(uint64_t offset) const { return s.gpr[RSP] + offset; }
  PesState& s;
  uint64_t size;
};

uint64_t BallObject() { return At<uint64_t>(Main() + kMainBall); }

// 0x14058F430(teams, player, frames): nobody of theirs is in his way if he needs so many frames to the ball.
bool NobodyDisturbsRule(PesState& s, uint64_t teams, uint32_t player, uint8_t frames) {
  const Frame frame(s, 0x68);
  const auto& n = kPes.disturbed;
  const int other = (int(player) >= 11 && int(player) < 22) ? 0 : 1;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const Nearest& theirs = At<Distances>(analysis + kAnalysisBallTimes).of[other][0];
  if (CanBeThereFirst(theirs.distance_squared, frames)) {
    if (theirs.player > 21) return true;
    const Running& run = At<Running>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), theirs.player));
    if (!CallFromPesFrame<bool>(s, pes_fn_140A6E320, int(int8_t(run.motion)))) return false;
    const bool beside = (run.flags & kFlagBit9) && CallFromPesFrame<float>(s, pes_fn_1404C8EA0, analysis, player, theirs.player) > n.beside_squared;
    if (!beside && run.frame < run.contact_frame) return false;
  }
  const Vec3& ball = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, BallObject(), int(frames)));
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const Vec3& me = At<Vec3>(body + kBodyPosition);
  float to_the_ball = 0;
  if (!(ball.z == me.z && ball.x == me.x)) to_the_ball = Degrees(CallFromPesFrame<float>(s, pes_fn_140A92D40, ball.x - me.x, ball.z - me.z));
  const auto disturbance =
      CallFromPesFrame<uint8_t>(s, pes_fn_140A4E720, teams, player, to_the_ball, n.half_turn, n.look_ahead, uint32_t(frames), 1, 0.0f);
  return disturbance < n.tolerated;
}

// 0x1405863D0(he): he comes out for the loose ball.
bool ComesOut(PesState& s, uint64_t self) {
  const Frame frame(s, 0x3D8);
  const auto& n = kPes.comes_out;
  const Thinks& he = At<Thinks>(self);
  const uint64_t teams = he.teams;
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const Distances& times = At<Distances>(analysis + kAnalysisBallTimes);
  const Distances& distances = At<Distances>(analysis + kAnalysisBallDistances);
  const auto fps_float = [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto fps = [&] { return CallFromPesFrame<int>(s, pes_fn_141E532E0); };

  const float mine = times.Squared(he.player);  // here the "distance" is the frames to the ball
  if (mine > fps_float() * n.seconds) return false;
  if (he.player <= 21 && distances.Squared(he.player) > n.near_squared) return false;

  const uint32_t my_frames = uint32_t(int64_t(mine));
  const uint64_t ball_object = BallObject();
  const Vec3& ball = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball_object, my_frames));
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), he.player);
  const Vec3& me = At<Vec3>(body + kBodyPosition);
  {
    const float x = float(my_frames) * At<float>(body + kBodySpeedX) + me.x;
    const float z = float(my_frames) * At<float>(body + kBodySpeedZ) + me.z;
    const float dx = ball.x - x, dz = ball.z - z;
    if (dz * dz + dx * dx > n.will_be_near_squared) return false;
  }

  const float facing = At<float>(body + kBodyFacing);
  const int side = (int(he.player) >= 11 && int(he.player) < 22) ? 1 : 0;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint8_t direction = At<uint8_t>(team + kTeamDirection);
  const float up_the_pitch = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A4F210, frame.At(0x50), direction));
  const float off = CallFromPesFrame<float>(s, pes_fn_14043A0A0, up_the_pitch, facing);
  if (float(std::abs(double(off))) > n.faces_within) return false;

  const Nearest& their_first = times.of[side < 2 ? side ^ 1 : 0][0];
  const uint32_t them = their_first.player;
  float theirs = their_first.distance_squared;
  if (them <= 21) {  // in a kick: the frames until he touches it
    const Running& run = At<Running>(CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), them));
    if (run.contact_frame != 0 && run.contact_frame > run.frame) theirs = float(int(run.contact_frame) - int(run.frame));
  }
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  const Box box{At<float>(field + kFieldBoxLine), At<float>(field + kFieldBoxHalfWidth)};
  const float towards = ball.x * float(int8_t(direction));
  if (towards > n.our_half) return false;

  const auto side_of_the_carrier = [&](uint32_t carrier) { return (int(carrier) >= 11) ? 1 : 0; };
  if (IsOutsideTheBox(ball.x, ball.z, box)) {
    const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
    if (carrier <= 21 && side_of_the_carrier(carrier) == side) return false;
    if (mine > theirs) return false;
    if (!OutTimeFits(theirs, fps_float())) return false;
    const uint64_t point = CallFromPesFrame<uint64_t>(s, pes_fn_140A76240, body);
    const auto passes = CallFromPesFrame<uint32_t>(s, pes_fn_140A4D350, ball_object, point);
    if (passes > LatestPass(fps())) return false;
  } else {
    if (-towards > At<float>(field + kFieldGoalAreaLine)) return false;
    const uint32_t carrier = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
    if (carrier <= 21) {
      if (side_of_the_carrier(carrier) == side) return false;
    } else {
      const uint32_t next = At<uint32_t>(analysis + kAnalysisNextMan);
      if (next != he.player && next <= 21 && ((int(next) >= 11) ? 1 : 0) == side) {
        const int opposite = side < 2 ? side ^ 1 : 0;
        if (distances.of[opposite][0].distance_squared > n.free_far_squared && theirs > float(uint32_t(fps() * n.free_their_seconds))) return false;
      }
    }
    if (InTheBox(ball.x, ball.z, box) == Where::kDeepInTheBox) {
      const float soonest = fps_float() * n.deep_soonest_a;
      const float tenth = fps_float() * n.deep_soonest_b;
      if (tenth + soonest > theirs) return false;
      if (theirs > fps_float() * n.deep_latest) return false;
      const Vec3& later = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball_object, uint32_t(int64_t(soonest))));
      if (later.y > n.deep_ball_low) return false;
      const float dx = me.x - later.x, dz = me.z - later.z;
      if (dz * dz + dx * dx > n.near_squared) return false;
    } else {
      if (fps_float() * n.edge_soonest > theirs) return false;
      if (theirs > fps_float() * n.edge_latest) return false;
      if (n.edge_runs > CallFromPesFrame<float>(s, pes_fn_140477130, body)) return false;
    }
  }

  // Can he get a kick at it before their man: PES's search over his motions, made in PES's own stack frame.
  const uint64_t answer = frame.At(0x60), wish = frame.At(0xD0), aim = frame.At(0x220);
  CallFromPesFrame(s, pes_fn_1406B3C50, answer);
  CallFromPesFrame(s, pes_fn_140581B70, wish);
  CallFromPesFrame(s, pes_fn_140581B00, aim);
  const uint64_t ball_now = CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball_object);
  const float heading = CallFromPesFrame<float>(s, pes_fn_140439EF0, body + kBodyPosition, ball_now);
  constexpr int kMotion = 9;
  At<float>(aim) = heading;
  At<float>(aim + 0x08) = 1.0f;
  At<int32_t>(aim + 0x14) = 0xFF;
  At<int32_t>(wish + 0xB8) = kMotion;
  At<uint64_t>(wish + 0xC0) = aim;
  At<int32_t>(wish + 0xD4) = 0x15;
  At<uint8_t>(wish + 0x75) = 1;
  if (!CallFromPesFrame<bool>(s, pes_fn_1406B4580, he.motions, kMotion, BallObject(), wish, answer)) return false;
  return !(float(At<int32_t>(answer + 4)) > theirs);
}

// 0x14058F220(-, player, frames): the ball he meets after so many frames is one he deals with although it is quick.
bool DealsWithItRule(PesState& s, uint32_t player, uint8_t frames) {
  const Frame frame(s, 0x38);
  const uint64_t ball_object = BallObject();
  const float per_frame = CallFromPesFrame<float>(s, pes_fn_140A57650, ball_object, uint32_t(frames));
  const float kmh = KmPerHour(CallFromPesFrame<float>(s, pes_fn_141E532D0), per_frame);
  if (!IsOfMiddlingSpeed(kmh)) return false;
  const uint64_t think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), player);
  const Vec3& ball = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball_object, uint32_t(frames)));
  uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
  const Vec3& me = At<Vec3>(body + kBodyPosition);
  const float dz = me.z - ball.z, dx = me.x - ball.x;
  const float metres = std::sqrt(dz * dz + dx * dx);
  const auto gift = [&](uint64_t which) { return At<uint8_t>(CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, think) + which); };
  if (kPes.holds.at_him > metres && IsWithinReach(metres, ball.y, float(gift(kGiftsHeight)))) {
    const float to_the_ball = CallFromPesFrame<float>(s, pes_fn_140439EF0, body + kBodyPosition, AddressOf(ball));
    body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    const float off = CallFromPesFrame<float>(s, pes_fn_14043A0A0, to_the_ball, At<float>(body + kBodyFacing));
    if (kPes.holds.facing > float(std::abs(double(off)))) return false;
  }
  const int catching = gift(kGiftsCatching);
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  return ClockSaysYes(At<uint32_t>(match + kMatchFrame), catching);
}

// The bearing from one spot to another, 0 to 360.
float DegreesBetween(PesState& s, float from_x, float from_z, const Vec3& to) {
  if (to.z == from_z && to.x == from_x) return 0;
  return Degrees(CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - from_x, to.z - from_z));
}

// 0x14058BD90: frame by frame along the ball's way, can he get to it; the answer is stored by 0x140581D40.
struct Asked {
  uint64_t frame_out;    // int: the answer's frame, -1 while there is none
  uint64_t second_out;   // OPEN
  uint64_t first_frame;  // int*: where on the ball's way the search starts
  uint64_t aimed_at;     // Vec3*
  uint64_t speed;        // Vec3*, in a frame
  uint64_t way;          // float*, degrees: PES gets the value itself, this is its stack slot
  uint64_t kind;         // int*, OPEN
  uint64_t frames;       // unsigned*: how many are looked at
  uint64_t ninth, tenth;  // OPEN
  uint64_t lost;         // byte: set when 0x140508600 answers for a frame
  uint64_t he, thirteenth;
};

bool SearchTheWay(PesState& s, const Asked& a) {
  const Frame frame(s, 0x398);
  const auto& n = kPes.reach;
  // Places in PES's own stack frame, which the callees read and write.
  const uint64_t hurry = frame.At(0x90), none_yet = frame.At(0x91), their_man_soon = frame.At(0x92);
  const uint64_t target = frame.At(0x98), start = frame.At(0xB0), at_frame = frame.At(0xA8), target_again = frame.At(0xE0);
  const uint64_t answer = frame.At(0xF0), wish = frame.At(0x160), done = frame.At(0x3F8);

  At<int32_t>(a.frame_out) = -1;
  At<uint8_t>(a.lost) = 0;
  const Thinks& he = At<Thinks>(a.he);
  const uint32_t me = he.player;
  const uint64_t teams = he.teams;
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), me);
  const uint64_t ball_object = BallObject();
  const Vec3 aimed = At<Vec3>(a.aimed_at);
  At<Vec3>(target) = aimed;
  At<Vec3>(start) = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball_object, At<uint32_t>(a.first_frame)));
  const float to_the_start = DegreesBetween(s, aimed.x, aimed.z, At<Vec3>(start));
  const float ball_way = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball_object));
  At<uint8_t>(done) = 0;
  const bool settled = CallFromPesFrame<bool>(s, pes_fn_140582CB0, a.frame_out, done, target, a.he, a.thirteenth);
  uint8_t stop = At<uint8_t>(done);
  if (stop) return settled;

  const int side = (int(me) >= 11 && int(me) < 22) ? 1 : 0;
  const uint32_t kind = At<uint32_t>(a.kind);
  At<uint8_t>(hurry) = 0;
  At<uint8_t>(their_man_soon) = 0;
  const Vec3& moves = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball_object));
  const float mx = moves.x, my = moves.y, mz = moves.z;
  const float faces_off = CallFromPesFrame<float>(s, pes_fn_140481B00, body + kBodyFacing, ball_way);
  constexpr float kKmhPerMs = 3.6f;
  const float ball_kmh = std::sqrt(my * my + mx * mx + mz * mz) * kKmhPerMs;
  if (ConsidersTheQuickWays(ball_kmh, faces_off)) {
    bool asks = true;
    if (kind <= 1) {
      const Vec3& v = At<Vec3>(a.speed);
      const float vx = v.x, vy = v.y, vz = v.z;
      const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
      asks = KmPerHour(fps, std::sqrt(vy * vy + vx * vx + vz * vz)) > n.pass_moves;
    }
    if (asks) {
      const Distances& times = At<Distances>(At<uint64_t>(teams + kTeamsAnalysis) + kAnalysisBallTimes);
      const Nearest& theirs = times.of[side ^ 1][0];
      if (CallFromPesFrame<float>(s, pes_fn_141E532D0) * n.their_seconds > theirs.distance_squared) {
        At<uint8_t>(their_man_soon) = 1;
        At<uint8_t>(hurry) = 1;
      } else {
        const float off = CallFromPesFrame<float>(s, pes_fn_14043A0A0, At<float>(a.way), to_the_start);
        if (float(std::abs(double(off))) > n.off_the_line || FacingCallsForThem(faces_off)) At<uint8_t>(hurry) = 1;
      }
    }
  }

  // Is the ball as good as played already.
  const auto is_played = [&](uint32_t in_frames) {
    if (!CallFromPesFrame<bool>(s, pes_fn_140508600, teams, me, in_frames)) return false;
    const uint64_t last = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsBallEvents), 0);
    return At<int32_t>(last + kEventRestart) != 6;
  };
  const auto asked_frames = [&] { return int(CallFromPesFrame<uint8_t>(s, pes_fn_1405082A0)); };
  if (asked_frames() != 0) {
    int i = 0;
    do {
      if (is_played(uint32_t(i))) {
        At<uint8_t>(a.lost) = 1;
        return false;
      }
      ++i;
    } while (i < asked_frames());
  }

  // Between which heights he can play it.
  const uint64_t think = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), me);
  const uint64_t gifts = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, think);
  float highest = 100, lowest = -100;  // m: no limit
  const float reach = float(At<uint8_t>(gifts + kGiftsHeight)) / 180;
  const int held_for = At<int32_t>(think + kThinkHeldFor) - 1;
  if (held_for > 0 && held_for > At<int32_t>(a.first_frame)) {
    if (At<uint8_t>(think + kThinkHasCeiling)) highest = CallFromPesFrame<float>(s, pes_fn_140A6D400, 4, reach);
    if (At<uint8_t>(think + kThinkHasFloor)) lowest = CallFromPesFrame<float>(s, pes_fn_140A6D400, 2, reach);
  }
  const uint64_t analysis = At<uint64_t>(teams + kTeamsAnalysis);
  const float mine = At<Distances>(analysis + kAnalysisBallTimes).Squared(me);
  CallFromPesFrame(s, pes_fn_140A48A30, Main(), side);  // PES does not use the answer
  CallFromPesFrame(s, pes_fn_1406B3C50, answer);
  CallFromPesFrame(s, pes_fn_140581B70, wish);
  At<uint8_t>(none_yet) = 1;
  const uint64_t field = At<uint64_t>(Main() + kMainField);
  At<uint64_t>(target) = field;  // PES reuses the slot

  for (uint32_t i = uint32_t(asked_frames()); i < At<uint32_t>(a.frames); ++i) {
    const uint32_t in_frames = At<uint32_t>(a.first_frame) + i;
    if (in_frames >= 250) break;
    const uint64_t spot = CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, ball_object, in_frames);
    const Vec3& ball = At<Vec3>(spot);
    const float across = std::abs(ball.x);
    if (across > At<float>(field + kFieldHalfLength)) break;
    if (At<float>(field + kFieldBoxLine) + n.out_of_the_box > across) continue;
    if (std::abs(ball.z) > At<float>(field + kFieldBoxHalfWidth) || ball.y > highest || lowest > ball.y) continue;
    if (!(ball.z == aimed.z && ball.x == aimed.x)) CallFromPesFrame<float>(s, pes_fn_140A92D40, ball.x - aimed.x, ball.z - aimed.z);
    const uint32_t when = At<uint32_t>(a.first_frame) + i;
    At<uint32_t>(at_frame) = when;
    CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), me);  // unused
    const Vec3& then = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, BallObject(), when));
    const float bearing = DegreesBetween(s, aimed.x, aimed.z, then);
    const float off_the_way = CallFromPesFrame<float>(s, pes_fn_14043A0A0, At<float>(a.way), bearing);
    if (float(std::abs(double(off_the_way))) > n.turned_away && At<int32_t>(a.frame_out) > -1) break;
    if (At<int32_t>(body + kMotionAction) != 0x3E && is_played(At<uint32_t>(a.first_frame) + i)) {
      if (!At<uint8_t>(none_yet) && !(At<int32_t>(a.frame_out) < 0)) return true;
      At<uint8_t>(a.lost) = 1;
      return false;
    }
    const float to_the_ball = CallFromPesFrame<float>(s, pes_fn_140439EF0, body + kBodyPosition, spot);
    const int lies = SideOfHim(CallFromPesFrame<float>(s, pes_fn_14043A020, to_the_ball, body + kBodyFacing));
    const auto can = [&](int quick, int second) {  // which of PES's ways he has
      return CallFromPesFrame<bool>(s, pes_fn_1405912D0, a.he, mine, he.player, spot, when, 0x38, quick, lies, second);
    };
    uint8_t ways = 0;
    if (At<uint8_t>(hurry) != 1 || can(1, 0)) ways = 2;  // only when he hurries does PES ask whether he has the quick one
    if (can(0, 0)) ++ways;
    if (can(0, 1)) ways += 4;
    ways += 8;
    At<Vec3>(target_again) = At<Vec3>(a.aimed_at);
    const bool found = CallFromPesFrame<bool>(s, pes_fn_140581D40, done, a.ninth, a.tenth, answer, wish, a.frame_out, a.second_out, none_yet, start,
                                              at_frame, At<int32_t>(a.first_frame), a.he, hurry, At<uint8_t>(their_man_soon), target_again, a.way, ways);
    stop = At<uint8_t>(done);
    if (found && stop) break;
    if (!found && stop) return false;
  }
  return !At<uint8_t>(none_yet);
}

void LooksAlongItsWay(PesState& s) {
  const auto stacked = [&](int nth) { return At<uint64_t>(s.gpr[RSP] + uint64_t(nth) * 8); };  // the fifth argument is nth 5
  const Asked asked{s.gpr[RCX], s.gpr[RDX], s.gpr[R8],  s.gpr[R9],  stacked(5),  s.gpr[RSP] + 6 * 8, stacked(7),
                    stacked(8), stacked(9), stacked(10), stacked(11), stacked(12), stacked(13)};
  Answer(s, SearchTheWay(s, asked));
}

void DealsWithIt(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint8_t frames = uint8_t(s.gpr[R8]);
  Answer(s, DealsWithItRule(s, player, frames));
}

void NobodyDisturbs(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint8_t frames = uint8_t(s.gpr[R8]);
  Answer(s, NobodyDisturbsRule(s, teams, player, frames));
}

void ComesOutForIt(PesState& s) {
  const uint64_t self = s.gpr[RCX];
  Answer(s, ComesOut(s, self));
}

}  // namespace

PES_REPLACE_ANSWERS(14058BD90, LooksAlongItsWay, 1, {s.gpr[RCX], 4}, {At<uint64_t>(s.gpr[RSP] + 11 * 8), 1})
PES_REPLACE_ANSWERS(14058F220, DealsWithIt, 1, {s.gpr[RCX], 0x10})
PES_REPLACE_ANSWERS(14058F430, NobodyDisturbs, 1, {s.gpr[RCX], 0x10})
PES_REPLACE_ANSWERS(1405863D0, ComesOutForIt, 1, {s.gpr[RCX], 0x50})
