// PES's 0x14212CC20: (unused, the answer, the carrier's thought) -> whether the move is asked for, and in the answer which.
#include <bit>
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "past.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A489F0) X(140A48A10) X(140A48A30) X(140A48910) X(141E532E0) X(141E532D0) X(140A6CF70) X(14063E960) X(14063E830) X(140A71460)    \
  X(140A4C8E0) X(140A8F890) X(140474C40) X(1404583B0) X(140A4EE40) X(140477130) X(140A71220) X(140A57800) X(14043A0A0) X(140458740)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::feint_past;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainPath = 0x40, kMainPitch = 0x2AA8, kPitchHalfWidth = 0x14, kPitchBoxDepth = 0x18;
constexpr uint64_t kThoughtMan = 0x00, kThoughtTeams = 0x08, kThoughtSituation = 0x20;
constexpr uint64_t kManNumber = 0x00, kManSide = 0x08, kManForward = 0x14, kAnalysisOfTeams = 0x18, kAnalysisBearings = 0x247D4;
constexpr uint64_t kSpot = 0x40, kPathFlags = 0x2798, kBodyFacing = 0x554, kBodyPlace = 0x55C;
constexpr uint32_t kPathFlag = 0x1000;
constexpr uint64_t kAnswerMove = 0x00, kAnswerKind = 0x08, kAnswerBearing = 0x0C, kAnswerStraight = 0x11;
constexpr uint64_t kPointAt = 0x20, kBearingAt = 0x100;
constexpr float kAhead = 0.6944444444444444f;

bool Asks(PesState& s, uint64_t answer, uint64_t thought) {
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t teams = At<uint64_t>(thought + kThoughtTeams), man_at = At<uint64_t>(thought + kThoughtMan);
  const uint64_t pitch = At<uint64_t>(main + kMainPitch), path = At<uint64_t>(main + kMainPath);
  const uint64_t analysis = At<uint64_t>(teams + kAnalysisOfTeams);
  const auto man = [&] { return At<uint32_t>(man_at + kManNumber); };
  const auto forward = [&] { return At<float>(man_at + kManForward); };
  const auto body_of = [&](uint32_t who) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), who); };
  const auto moving = [&](uint64_t body) {
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    return CallFromPesFrame<float>(s, pes_fn_140458740, body, kAhead / fps);
  };
  const auto turn = [&](float from, float to) { return CallFromPesFrame<float>(s, pes_fn_14043A0A0, from, to); };
  const auto ball = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, path); };
  const uint64_t point = s.gpr[RSP] + kPointAt, bearing_out = s.gpr[RSP] + kBearingAt;

  CallFromPesFrame(s, pes_fn_140A489F0, main, man());
  const uint64_t body = body_of(man());
  CallFromPesFrame(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), At<uint32_t>(man_at + kManSide));
  const float length = At<float>(pitch);
  At<Vec3>(point) = Vec3{uint8_t(int32_t(forward())) == 1 ? length : -length, 0.0f, 0.0f};
  const uint32_t frames = CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0);
  CallFromPesFrame(s, pes_fn_140A6CF70, path, frames / 6);
  if (!CallFromPesFrame<bool>(s, pes_fn_14063E960, teams, man(), 4) && !CallFromPesFrame<bool>(s, pes_fn_14063E830, teams, man(), 2))
    return false;  // OPEN which two skills
  const bool free = 900.0f > CallFromPesFrame<float>(s, pes_fn_140A71460, analysis, int32_t(forward()));
  bool flagged = false;
  if (!CallFromPesFrame<bool>(s, pes_fn_140A4C8E0, teams, man())) flagged = (At<uint32_t>(path + kPathFlags) & kPathFlag) != 0;
  if (!free && !flagged) return false;
  const uint64_t spot = At<uint64_t>(thought + kThoughtSituation) + kSpot;
  if (CallFromPesFrame<float>(s, pes_fn_140A8F890, body + kBodyPlace, spot) > kFarFromSpot) return false;
  if (At<float>(spot + 4) > kSpotAbove) return false;
  const uint64_t to_goal = CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, spot, bearing_out, point);
  if (CallFromPesFrame<float>(s, pes_fn_1404583B0, to_goal, body + kBodyFacing) > kFacingSpot) return false;
  const uint32_t side = At<uint32_t>(man_at + kManSide);
  const uint32_t other = CallFromPesFrame<uint32_t>(s, pes_fn_140A4EE40, teams, side <= 1 && side == 0 ? 1 : 0, spot, 0);
  if (other > 21) return false;
  const uint64_t his = body_of(other);
  CallFromPesFrame(s, pes_fn_140A48910, At<uint64_t>(kMatchMain), other);
  if (kSlow > CallFromPesFrame<float>(s, pes_fn_140477130, body) && kOtherSlow > CallFromPesFrame<float>(s, pes_fn_140477130, his)) return false;

  float way = CallFromPesFrame<float>(s, pes_fn_140A71220, analysis, int32_t(forward()));
  const float onward = forward() * At<float>(ball());
  if (onward > At<float>(pitch + kPitchBoxDepth) && std::fabs(At<float>(ball() + 8)) > At<float>(pitch + kPitchHalfWidth)) {
    // Deep and wide: the way is towards a point 5 m further on.
    const float f = forward();
    const float x = f * kDeepPoint + At<float>(ball());
    At<Vec3>(point) = Vec3{x, 0.0f, 0.0f};
    way = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, ball(), bearing_out, point));
  }
  if (std::fabs(turn(way, At<float>(analysis + kAnalysisBearings + 4 * uint64_t(other)))) > kOtherOffLine) return false;
  const float angle = std::fabs(turn(moving(body), way));
  if (kAngleLeast > angle || !(kAngleMost > angle)) return false;
  const float apart = CallFromPesFrame<float>(s, pes_fn_140A8F890, ball(), his + kBodyPlace);
  if (apart > kOtherFarthest || kOtherNearest > apart) return false;
  const float faces = CallFromPesFrame<float>(s, pes_fn_1404583B0, body + kBodyFacing, his + kBodyFacing);
  const float his_way = moving(his);
  const float my_way = moving(body);
  const float ways = turn(my_way, his_way);
  const float his_speed = CallFromPesFrame<float>(s, pes_fn_140477130, his);
  if (!(kSameWay > faces) || !(kSameWay > std::fabs(ways)) || !(his_speed > kOtherMoving)) return false;
  const Move move = Aside(way, turn(way, moving(body)));
  At<int32_t>(answer + kAnswerMove) = kMove;
  At<int32_t>(answer + kAnswerKind) = kKind;
  At<float>(answer + kAnswerBearing) = move.bearing;
  At<uint8_t>(answer + kAnswerStraight) = move.straight;
  return true;
}

void MovePast(PesState& s) {
  const uint64_t answer = s.gpr[RDX], thought = s.gpr[R8];
  s.gpr[RSP] -= 0xE8;
  const bool yes = Asks(s, answer, thought);
  s.gpr[RSP] += 0xE8;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(14212CC20, MovePast, 1, {s.gpr[RDX], 0x14})
