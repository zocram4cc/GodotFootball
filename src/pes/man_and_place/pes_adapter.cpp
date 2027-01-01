// Between PES's match and rules.hpp: 0x14052BDA0 (the teams, a man, a place) -> al.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A627E0) X(140A48A10) X(140A92D40) X(14043A0A0) X(140A489F0) X(140A63950) X(140A72E70) X(140A58320) X(140A4C720)  \
  X(140A48910) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::man_and_place;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kMain = 0x1436F3DC8, kBallSeenAt = 0x2482C, kOffsideLine = 0x44;  // the last: 0x14 bytes a side
constexpr float kDegrees = 57.2957763671875f, kTurn_rad = 6.2831854820251465f;

uint64_t Main() { return At<uint64_t>(kMain); }

// The man of `side` whose note names `man` (INF: his marker); his place in the eleven, 0 if there is none.
int SlotOfTheManOn(uint64_t team, int side, int man) {
  const uint64_t clock = At<uint64_t>(Main() + 0x270);
  for (int k = 0, his = 11 * side; his - 11 * side < 11; ++k, ++his) {
    if (uint32_t(his) > 21 || At<uint8_t>(clock + his + 0x1748) == 0) continue;
    const int32_t named = k < 11 ? At<int32_t>(team + 0x558 + 4 * k) : 255;
    if (named == man) return uint32_t(11 * side + k) <= 21 ? (11 * side + k) % 11 : 0;
  }
  return 0;
}

bool Answer(PesState& s, uint64_t teams, int32_t man, uint64_t place) {
  const Numbers& n = kNumbers;
  const int other = man >= 11 && man < 22 ? 0 : 1;
  const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, Main(), other);
  const uint8_t direction = At<uint8_t>(team + 0x254);
  Call<uint64_t>(s, pes_fn_140A48A30, Main(), other);
  const uint64_t block = At<uint64_t>(teams + 0x18);
  const uint64_t ball = At<uint64_t>(Main() + 0x40);
  int32_t holder = Call<int32_t>(s, pes_fn_140A627E0, teams, 0);
  if (uint32_t(holder) > 21) holder = At<int32_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), other ^ 1) + 0x78);

  const Vec3 target = At<Vec3>(place);
  const float to_ball_x = target.x - At<float>(block + kBallSeenAt), to_ball_z = target.z - At<float>(block + kBallSeenAt + 8);
  const float from_ball = to_ball_z * to_ball_z + to_ball_x * to_ball_x;
  int32_t left_out = 255;
  if (uint32_t(holder) > 21) return false;

  const float facing = At<float>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), holder) + 0x554);
  const Vec3 he = At<Vec3>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), holder) + 0x55C);
  float bearing = 0.f;
  if (!(target.z == he.z && target.x == he.x)) {
    bearing = Call<float>(s, pes_fn_140A92D40, target.x - he.x, target.z - he.z);
    if (0.f > bearing) bearing += kTurn_rad;
    bearing *= kDegrees;
  }
  const float dz = he.z - At<float>(place + 8), dx = he.x - At<float>(place);
  const float from_holder = dz * dz + dx * dx;
  if (from_holder > n.far_from_holder_squared && FarBehindTheHolder(from_holder, std::abs(Call<float>(s, pes_fn_14043A0A0, facing, bearing)))) return true;

  const uint64_t record = Call<uint64_t>(s, pes_fn_140A489F0, Main(), holder);
  const bool names = NamesAMan(At<int32_t>(record + 0x20));
  if (names) left_out = At<int32_t>(record + 0x1C);

  if (!(At<float>(ball + 4) > n.high_ball_m) && !Call<bool>(s, pes_fn_140A63950, teams, other, 11, 255) && !(from_ball <= n.far_from_ball_squared) && !names) {
    const int slot = uint32_t(man) <= 21 ? int(uint32_t(man) % 11) : 0;
    const uint64_t mine = Call<uint64_t>(s, pes_fn_140A48A30, Main(), other ^ 1);
    if (!(slot < 11 && At<uint8_t>(mine + slot + 0x8C35) != 0)) {
      if (At<uint8_t>(team + SlotOfTheManOn(team, other, man) + 0xB8C4) == 0) return true;
    }
  }

  if (!(uint32_t(left_out) <= 21 && left_out == man) && !(from_ball <= n.very_far_squared)) {
    const float x = At<float>(block + kBallSeenAt), z = At<float>(block + kBallSeenAt + 8);
    uint8_t way = direction;
    const uint32_t area = Call<uint32_t>(s, pes_fn_140A72E70, At<uint64_t>(Main() + 0x2AA8), x, z, AddressOf(way));
    if (!((area >> n.area_bit) & 1) && !Call<bool>(s, pes_fn_140A63950, teams, other, 11, 255)) return true;
    if (std::abs(At<float>(place) - At<float>(block + kBallSeenAt)) > n.long_way_m) return true;
  }

  const uint64_t motion = Call<uint64_t>(s, pes_fn_140A48A10, Main(), man);
  const int32_t look = Call<int32_t>(s, pes_fn_140A58320, Call<uint64_t>(s, pes_fn_140A489F0, Main(), man));
  const float my_x = At<float>(motion + 0x55C);
  const float line = At<float>(At<uint64_t>(teams + 0x18) + 20 * other + kOffsideLine);
  if (Call<bool>(s, pes_fn_140A4C720, line, my_x, direction, 0.f)) return false;
  if (uint32_t(look - n.looks_from) >= uint32_t(n.looks)) return false;
  const uint64_t body = Call<uint64_t>(s, pes_fn_140A48910, Main(), man);
  const uint64_t mine = Call<uint64_t>(s, pes_fn_140A48A30, Main(), other ^ 1);
  return n.toward_deg > Call<float>(s, pes_fn_140481B00, body + 0x124, At<float>(mine + 0x250));
}

// (teams, man, place) -> al
void Asked(PesState& s) {
  constexpr uint64_t kBelow = 0xC8;  // seven registers and 0x90 bytes
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R8];
  const int32_t man = int32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const bool answer = Answer(s, teams, man, place);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14052BDA0, Asked, 1, {s.gpr[R8], 12})
