// Between PES's match and rules.hpp (0x1409FBCE0): (what is at hand about a man, the point of the touch, the kind asked for, the kind to change)
// -> whether the turn was looked at.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A51320) X(141E532D0) X(140A57720) X(140458740) X(140481B00) X(140A6C6D0) X(14046F230) X(1404583B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Vec3;
using namespace pes::first_touch_turn;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
// PES's stack below its caller's, and where the things lent to its functions lie on it.
constexpr uint64_t kFrame = 0xD8, kMovedAt = 0x20, kHeadingAt = 0xE0;
constexpr uint64_t kAtHandMan = 0x04, kAtHandSettings = 0x30, kAtHandTeams = 0x38;
constexpr uint32_t kSetting = 0x3E;
constexpr uint64_t kSettingSeconds = 0xD8, kSettingAnySide = 0xDC, kSettingFastLimit = 0xE0, kSettingLimit = 0xE4, kSettingOn = 0xE8;
constexpr float kSlowest_m_s = 0.6944444f;

bool Looked(PesState& s, uint64_t at_hand, const Vec3& point, int32_t asked, uint64_t out) {
  const Numbers& n = kPes;
  const auto ticks_per_s = [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const uint64_t setting = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(at_hand + kAtHandSettings), kSetting);
  if (!At<uint8_t>(setting + kSettingOn)) return false;

  const uint64_t teams = At<uint64_t>(at_hand + kAtHandTeams);
  const touch::Event& event =
      At<touch::Event>(CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + touch::kTeamsEvents), 0));
  const uint32_t what = static_cast<uint32_t>(event.kind);
  const int32_t man = At<int32_t>(at_hand + kAtHandMan);
  if (!At<uint8_t>(setting + kSettingAnySide) && KeepsTheSideOut(what) && static_cast<uint32_t>(event.who) == uint32_t(man >= 11 && man < 22))
    return false;
  if (man == CallFromPesFrame<int32_t>(s, pes_fn_140A62EA0, teams, uint64_t{event.who})) return false;
  if (AsksNobody(what)) return false;
  const int32_t since = CallFromPesFrame<int32_t>(s, pes_fn_140A51320, teams);
  if (since > static_cast<int32_t>(ticks_per_s() * At<float>(setting + kSettingSeconds))) return false;

  const Vec3& ball = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, At<uint64_t>(touch::Main() + touch::kMainBall)));
  if (n.slow_ball_squared > ball.z * ball.z + ball.x * ball.x) return false;

  const touch::Motion& motion = touch::MotionOf(s, man);
  const uint64_t at_motion = AddressOf(motion), facing = at_motion + offsetof(touch::Motion, facing);
  float limit = At<float>(setting + kSettingLimit);
  const float goes = CallFromPesFrame<float>(s, pes_fn_140458740, at_motion, kSlowest_m_s / ticks_per_s());
  if (n.moving_ahead > CallFromPesFrame<float>(s, pes_fn_140481B00, facing, goes)) {
    const Vec3& velocity = At<Vec3>(
        CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, at_motion, s.gpr[RSP] + kMovedAt, kSlowest_m_s / ticks_per_s()));
    if (velocity.z * velocity.z + velocity.x * velocity.x > n.fast_squared) limit = At<float>(setting + kSettingFastLimit);
  }

  Vec3& to = At<Vec3>(s.gpr[RSP] + kMovedAt);
  to = {point.x - motion.at.x, point.y - motion.at.y, point.z - motion.at.z};
  const uint64_t towards = CallFromPesFrame<uint64_t>(s, pes_fn_14046F230, AddressOf(to), s.gpr[RSP] + kHeadingAt);
  const float turn = CallFromPesFrame<float>(s, pes_fn_1404583B0, facing, towards);
  Left(At<int32_t>(out), asked, turn, limit);
  return true;
}

void AskedTheTurn(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t at_hand = s.gpr[RCX], out = s.gpr[R9];
  const Vec3& point = At<Vec3>(s.gpr[RDX]);
  const int32_t asked = static_cast<int32_t>(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const bool looked = Looked(s, at_hand, point, asked, out);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = looked ? 1 : 0;
}

}  // namespace

PES_REPLACE_ANSWERS(1409FBCE0, AskedTheTurn, 1, {s.gpr[R9], 4})
