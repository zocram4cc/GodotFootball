// Between PES's match and the question whether a man may play the kick from `from` to `to` (0x142120E60, asked by 0x142121920).
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(140A48A10) X(140A48910) X(140A92D40) X(14043A0A0) X(140A489F0) X(14124DAD0) X(14063D8A0) X(140A62690) X(140A6E3F0)          \
  X(140699750) X(14069A3E0) X(140474C40) X(140699820) X(140A8F860) X(140A8F7C0) X(14211FAF0) X(1406997A0) X(140A57800)          \
  X(140A8F820) X(14063E960)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using namespace pes::defence;
using namespace pes::kick_allowed;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr float kTurn = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;
constexpr uint32_t kDebugColour = 0xFF0000FF;  // INF: a colour, handed to 0x14211FAF0

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

float Wrapped(float degrees) {
  if (0.0f <= degrees) {
    if (!(degrees < 360.0f)) degrees -= 360.0f;
  } else {
    degrees += 360.0f;
  }
  return degrees;
}

// The smaller difference of two directions, with its sign.
float Turned(float difference) {
  if (std::fabs(difference) > 180.0f) difference -= (0.0f <= difference ? 1.0f : -1.0f) * 360.0f;
  return difference;
}

bool MayKick(PesState& s, uint64_t record, uint64_t context, uint64_t from, uint64_t to, uint32_t man) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const uint32_t side = int32_t(man) >= 11;
  const auto teams = [&] { return At<uint64_t>(context + 8); };
  const auto view = [&] { return At<uint64_t>(context + 0x28); };
  const uint64_t teams_first = teams();
  const uint64_t ball = At<uint64_t>(main() + kMainBall);
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), man);
  CallFromPesFrame(s, pes_fn_140A48910, main(), man);
  const uint64_t measures = view() + 0x9CC;
  float facing = At<float>(At<uint64_t>(context + 0x20) + 0x38);
  const float to_x = At<float>(to), to_z = At<float>(to + 8);
  const float man_x = At<float>(body + kMotionPosition), man_z = At<float>(body + kMotionPosition + 8);
  float way = 0.0f;
  if (!(to_z == man_z && to_x == man_x)) {
    way = CallFromPesFrame<float>(s, pes_fn_140A92D40, to_x - man_x, to_z - man_z);
    if (0.0f > way) way += kTurn;
    way *= kDegreesPerRadian;
  }
  const float off = std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, facing, way));
  const auto gifts = [&] {
    const uint32_t who = At<uint32_t>(At<uint64_t>(context));
    return CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, main(), who));
  };
  const bool other_foot = At<uint8_t>(gifts() + 0x34) != 0;
  facing = Wrapped(facing);
  float allowed = kPes.turn_allowed_deg;
  if (CallFromPesFrame<uint8_t>(s, pes_fn_14063D8A0, teams(), man, kPes.foot_listed) < kPes.foot_listed_enough) {
    facing += other_foot ? -kPes.foot_turn_deg : kPes.foot_turn_deg;
    facing = Wrapped(facing);
    allowed = kPes.turn_allowed_weak_deg;
  }

  const uint32_t others = side < 2 ? side ^ 1 : 0;
  float keeper = 999.0f;  // square metres from `to` to the other side's goalkeeper
  uint32_t who = CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams_first, others);
  if (who <= 21) {
    const uint64_t him = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), who);
    const float dz = At<float>(him + kMotionPosition + 8) - At<float>(to + 8), dx = At<float>(him + kMotionPosition) - At<float>(to);
    keeper = dz * dz + dx * dx;
  }
  bool keeper_up = false;
  who = CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams_first, others);
  if (who <= 21) {
    const uint64_t move = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, main(), who);
    keeper_up = ((At<uint8_t>(move + 8) >> 2) & 1) != 0 || !CallFromPesFrame<bool>(s, pes_fn_140A6E3F0, int32_t(At<int8_t>(move + 1)));
  }

  if (At<uint8_t>(record + 0x41) != 0 && CallFromPesFrame<bool>(s, pes_fn_140699750, measures)) return false;
  if (off > kPes.facing_within_deg) return false;

  const auto pressure = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_14069A3E0, view() + 0x2124, uint32_t(0xFF)); };
  bool free = true;
  if (At<int32_t>(pressure() + 0x10) == 0) {
    if (At<uint32_t>(pressure() + 0x30) > 0) {
      float room[2];
      const float ahead = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, body + kMotionPosition, AddressOf(room),
                                                               At<uint64_t>(context + 0x20) + 64));
      for (uint8_t k = 0;; ++k) {
        const uint32_t other = side ^ 1;
        if (k >= At<uint8_t>(view() + 0x21D8 + (other < 2 ? other : 0))) break;
        uint64_t entry = view() + 0x2128;
        if (other < 2 && k < 11) entry += uint64_t(other * 11 + k) * 8;
        uint32_t man_of_them = At<uint32_t>(entry);
        man_of_them = man_of_them <= 21 ? man_of_them % 11 : 0;
        const uint64_t table = pressure() + uint64_t(man_of_them) * 28;
        if (At<float>(table + 0x4C) > kPes.pressing_within_m2) break;
        const float turn = std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, ahead, At<float>(table + 0x50)));
        if (kPes.pressing_ahead_deg > turn) {
          free = false;
          break;
        }
      }
    }
    if (At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0) {
      if (At<uint32_t>(pressure() + 0x30) >= 2 || At<uint32_t>(pressure() + 0x34) >= 3) free = false;
    }
  }
  const uint8_t wide = At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6F);
  if (free) {
    if (At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0) return false;
    if (wide != 0) At<uint8_t>(record + 0x40) = 1;
  }

  // A third of the way from `from` to `to`, and whether 0x14211FAF0 lets the ball go there.
  Vec3 third;
  const auto lets = [&] {
    third = At<const Vec3>(from);
    const float length = CallFromPesFrame<float>(s, pes_fn_140A8F860, from, to) / kPes.third;
    float room[2];
    const uint64_t angle = CallFromPesFrame<uint64_t>(s, pes_fn_140474C40, from, AddressOf(room), to);
    CallFromPesFrame(s, pes_fn_140A8F7C0, AddressOf(third), angle, length);
    return CallFromPesFrame<bool>(s, pes_fn_14211FAF0, context, from, AddressOf(third), man, At<uint8_t>(record + 0x3D), kDebugColour);
  };
  const auto ball_from_him = [&] {
    const uint64_t him = At<uint64_t>(context);
    const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball);
    return CallFromPesFrame<float>(s, pes_fn_140A8F820, place, him + 0x18);
  };

  if (CallFromPesFrame<bool>(s, pes_fn_140699820, measures)) {
    if (At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0 && free && keeper_up) return false;
    const bool no_pads = At<uint8_t>(At<uint64_t>(context + 0x20) + 0x6C) == 0;
    const float turn = std::fabs(Turned(facing - Wrapped(way)));
    const float high = At<float>(view() + 0xB54), pressed = At<float>(view() + 0xB3C);
    const float low = high - kPes.pressure_room;
    float crowded = 0.0f;
    if (!(low >= pressed)) crowded = !(pressed < high) ? 1.0f : (pressed - low) / (high - low);
    if (turn > allowed - crowded * kPes.pressure_takes_deg) return false;
    if (free && At<float>(measures + 0x170) > kPes.far_m) {
      if (no_pads) return false;
      if (kPes.keeper_far_m2 > keeper) return false;
    }
    return lets();
  }

  if (CallFromPesFrame<bool>(s, pes_fn_1406997A0, measures)) {
    const float length = At<float>(measures + 0x170);
    if (keeper > length * length) return true;
    if (keeper > kPes.keeper_beyond_m2) return true;
    if (wide != 0) return false;
    if (!lets()) return false;
    if (kPes.ball_away_over_m2 > ball_from_him()) return false;
    if (off > kPes.facing_low_deg) return false;
    float ability = float(At<uint8_t>(gifts() + 0x1A));
    if (CallFromPesFrame<bool>(s, pes_fn_14063E960, teams(), man, kPes.skill_a) ||
        CallFromPesFrame<bool>(s, pes_fn_14063E960, teams(), man, kPes.skill_b))
      ability += kPes.skill_adds;
    const float at = At<float>(measures + 0x190), now = At<float>(measures + 0x170), end = At<float>(measures + 0x194);
    float first = 0.0f;
    if (at < now) first = now < end ? (now - at) / (end - at) : 1.0f;
    const float from2 = At<float>(measures + 0x198), now2 = At<float>(measures + 0x174), end2 = At<float>(measures + 0x19C);
    float second = 0.0f;
    if (from2 < now2) second = now2 < end2 ? (now2 - from2) / (end2 - from2) : 1.0f;
    const float turned_away = Ramp(off, kPes.facing_from_deg, kPes.facing_within_deg, kPes.facing_span_deg);
    float need = second * 0.5f + first * 0.5f;
    need += turned_away * kPes.facing_weight;
    if (need > Ramp(ability, kPes.ability_from, kPes.ability_to, kPes.ability_span)) return false;
    const float turn = std::fabs(Turned(facing - Wrapped(way)));
    return !(allowed * 0.5f < turn);
  }

  if (!lets()) return false;
  if (kPes.ball_away_m2 > ball_from_him()) return false;
  return !(kPes.keeper_out_m2 > keeper);
}
// (record, context, from, to, man)
void AskMayKick(PesState& s) {
  constexpr uint64_t kBelow = 0x138;  // two registers and 0x128 bytes
  const uint64_t record = s.gpr[RCX], context = s.gpr[RDX], from = s.gpr[R8], to = s.gpr[R9];
  const uint32_t man = uint32_t(s.rd(s.gpr[RSP] + 0x28, 4));
  if (man > 21) {
    s.gpr[RAX] = 0;
    return;
  }
  s.gpr[RSP] -= kBelow;
  const bool may = MayKick(s, record, context, from, to, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(142120E60, AskMayKick, 1, {s.gpr[RCX] + 0x40, 1})
