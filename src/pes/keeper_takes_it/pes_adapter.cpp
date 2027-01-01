// 0x140587A60 (frame out, thinker {+4 man, +0x38 teams, +0x40 motions}) -> al, asked by 0x1405879E0 (the goalkeeper). With an opponent on the ball
// in his box: the first foreseen frame, within half a second and before their soonest, at which one of the keeper's motions (asked of 0x1406B4580)
// reaches the ball.
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A627E0) X(140A57800) X(140A48A10) X(140A3E190) X(141E532D0) X(141E532E0) X(140A48910) X(140A6E340) X(1406B3C50) X(140581B70) \
  X(1405082A0) X(140A6CF70) X(1406B4580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::keeper_takes_it;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kMain = 0x1436F3DC8, kBallInBox = 0x251FA, kBallToBeTaken = 0x251FC /* INF */, kBallTimes = 0x24840, kSideBytes = 88;
// of the question, and of the answer
constexpr uint64_t kBallThen = 0x44, kMyPlace = 0x50, kMySpeed = 0x5C, kMyFacing = 0x68, kWord = 0x6C, kFrameAsked = 0x6E, kSet = 0x76, kSoonerThanMe = 0x78,
                   kAnswerKind = 0x1C, kAnswerMotion = 0x3C;

uint64_t Main() { return At<uint64_t>(kMain); }

bool Takes(PesState& s, uint64_t frame_out, uint64_t he) {
  const Numbers& n = kNumbers;
  const uint64_t teams = At<uint64_t>(he + 0x38);
  const int32_t holder = Call<int32_t>(s, pes_fn_140A627E0, teams, 0);
  if (uint32_t(holder) > 21) return false;
  const int32_t me = At<int32_t>(he + 4);
  if (holder == me) return false;
  const int side = me >= 11 && me < 22 ? 1 : 0;
  if (side == (holder >= 11 ? 1 : 0)) return false;
  const uint64_t block = At<uint64_t>(teams + 0x18);
  if (At<uint8_t>(block + kBallInBox + side) == 0 || At<uint8_t>(block + kBallToBeTaken + side) == 0) return false;

  const uint64_t ball = At<uint64_t>(Main() + 0x40);
  Call<uint64_t>(s, pes_fn_140A57800, ball);
  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), At<int32_t>(he + 4));
  const uint64_t their_first = block + kBallTimes + kSideBytes * (side ^ 1);
  const float their_time = At<float>(their_first + 4);
  const uint64_t event = Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + 0xE0), 0);
  const int32_t since = int32_t(At<uint32_t>(At<uint64_t>(Main() + 0x270) + 0x1198) - At<uint32_t>(event + 0x10));
  bool soon = false;
  if (since > int32_t(uint32_t(int64_t(Call<float>(s, pes_fn_141E532D0) * n.since_event_s))))
    soon = Call<float>(s, pes_fn_141E532D0) / n.soon_divisor >= their_time;

  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, Main(), holder);
  if (Call<bool>(s, pes_fn_140A6E340, int(At<int8_t>(body + 1)))) {
    const int touch = At<uint16_t>(body + 0x1C), frame = At<uint16_t>(body + 0x1A);
    if (touch - int(Call<uint32_t>(s, pes_fn_141E532E0) / uint32_t(n.holder_divisor)) < frame) return false;
  }

  alignas(16) uint8_t answer_room[0x70] = {};
  alignas(16) uint8_t question_room[0x150] = {};
  const uint64_t answer = AddressOf(answer_room), question = AddressOf(question_room);
  Call(s, pes_fn_1406B3C50, answer);
  Call(s, pes_fn_140581B70, question);
  if (question + kMyPlace != motion + 0x55C) At<Vec3>(question + kMyPlace) = At<Vec3>(motion + 0x55C);
  float facing = At<float>(motion + 0x554);
  if (0.f > facing)
    facing += 360.f;
  else if (!(facing < 360.f))
    facing += -360.f;
  At<float>(question + kMyFacing) = facing;
  if (question + kMySpeed != motion + 0x574) At<Vec3>(question + kMySpeed) = At<Vec3>(motion + 0x574);
  At<uint16_t>(question + kWord) = 0;
  At<uint8_t>(question + kSet) = 1;
  const float rate = float(Call<uint32_t>(s, pes_fn_141E532E0));
  At<uint8_t>(question + kSoonerThanMe) = rate > At<float>(their_first + 4);
  const uint32_t most = Call<uint32_t>(s, pes_fn_141E532E0) >> 1;
  for (uint32_t frame = Call<uint8_t>(s, pes_fn_1405082A0); frame < most; ++frame) {
    const uint64_t spot = Call<uint64_t>(s, pes_fn_140A6CF70, ball, int(frame));
    At<Vec3>(question + kBallThen) = At<Vec3>(spot);
    const uint64_t motions = At<uint64_t>(he + 0x40);
    At<uint16_t>(question + kFrameAsked) = uint16_t(frame);
    if (!Call<bool>(s, pes_fn_1406B4580, motions, n.asked_motion, ball, question, answer)) continue;
    if (soon && At<int32_t>(answer + kAnswerMotion) != n.only_motion) continue;
    if (At<uint16_t>(answer + kAnswerKind) == n.barred_answer) continue;
    if (!(float(frame) < their_time)) continue;
    At<uint32_t>(frame_out) = frame;
    return true;
  }
  return false;
}

void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0x238;  // four registers and 0x218 bytes
  const uint64_t frame = s.gpr[RCX], he = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  const bool answer = Takes(s, frame, he);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(140587A60, Asked, 1, {s.gpr[RCX], 4})
