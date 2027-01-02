// Can he be where the ball's way crosses his (0x14061ECE0), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A62D90) X(140A48A30) X(140A3E190) X(140A57800) X(140A48A10) X(140A62780) X(140A90D80) X(140A907C0) X(141E532D0) X(140A57720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::reach_the_ball::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0xC8, kContextMatchAi = 0x0, kContextSide = 0x18;
constexpr uint64_t kMatchAiPasses = 0xE0, kMainBall = 0x40, kBallWayEnd = 0x27A0, kBodyPlace = 0x55C, kTeamManNotes = 0x8828;

template <typename R = void, typename... A>
R Ask(PesState& s, void (*f)(PesState&), A... a) {
  return CallFromPesFrame<R>(s, f, a...);
}

bool Reaches(PesState& s, uint64_t context, uint32_t player) {
  const uint64_t match_ai = At<uint64_t>(context + kContextMatchAi);
  if (Ask<uint32_t>(s, pes_fn_140A62D90, match_ai, player, 0) == uint32_t(kNumbers.rule_code)) {
    const uint32_t slot = player < uint32_t(kPlayers) ? player % kTeamSize : 0;
    const uint64_t team = Ask<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(context + kContextSide));
    if (At<int32_t>(team + kTeamManNotes + 8 * slot) == kNumbers.rule_note) return false;
  }
  const uint64_t pass = Ask<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(At<uint64_t>(context + kContextMatchAi) + kMatchAiPasses), 0);
  if (At<int32_t>(pass) != kNumbers.pass_kind) return false;

  const uint64_t ball = At<uint64_t>(Main() + kMainBall);
  const uint64_t from = Ask<uint64_t>(s, pes_fn_140A57800, ball);
  const uint64_t me = Ask<uint64_t>(s, pes_fn_140A48A10, Main(), player) + kBodyPlace;
  const uint32_t side = At<uint32_t>(context + kContextSide);
  const uint32_t theirs = side <= 1 ? uint32_t(side == 0) : 0;
  alignas(16) float aim[4] = {};
  Ask(s, pes_fn_140A62780, AddressOf(aim), At<uint64_t>(context + kContextMatchAi), theirs);
  Vec3 meet{};
  const auto otherwise = [&] {
    alignas(16) float out[16] = {};
    float when = 0.0f;
    return Ask<int32_t>(s, pes_fn_140A907C0, AddressOf(out), AddressOf(when), from, ball + kBallWayEnd, me, kNumbers.meet_m) > 0;
  };
  if (!Ask<bool>(s, pes_fn_140A90D80, AddressOf(meet), from, ball + kBallWayEnd, me, AddressOf(aim))) return otherwise();

  const float his = std::sqrt((At<float>(me + 8) - meet.z) * (At<float>(me + 8) - meet.z) +
                              (At<float>(me) - meet.x) * (At<float>(me) - meet.x));
  const float his_ticks = his / (100.0f / (Ask<float>(s, pes_fn_141E532D0) * kNumbers.hundred_m_s));
  const Vec3& v = At<Vec3>(Ask<uint64_t>(s, pes_fn_140A57720, ball));
  float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  const float x = At<float>(from) - meet.x;
  const float z = At<float>(from + 8) - meet.z;
  speed /= Ask<float>(s, pes_fn_141E532D0);
  const uint32_t head_start = uint32_t(int64_t(Ask<float>(s, pes_fn_141E532D0) * kNumbers.start_s + 0.5f));
  const float balls_ticks = float(head_start) + std::sqrt(z * z + x * x) / speed;
  if (balls_ticks > his_ticks) return true;
  return otherwise();
}

// (what the manager handed out, the man) -> true: he can be there
void CanReachTheBall(PesState& s) {
  const uint64_t context = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = Reaches(s, context, player);
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14061ECE0, CanReachTheBall, 1)
