// Between PES's match and rules.hpp (0x1405A7520): (the match's AI, the man, a place, a count) -> does he get there first?
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140439EF0) X(14043A0A0) X(140599FF0) X(140655660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::touch::AddressOf;
using pes::touch::Vec3;
using namespace pes::first_to_place;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xB8, kPlaceAt = 0x60;  // PES's stack below its caller's, and the place it lends on it

class Asked {
 public:
  Asked(PesState& s, uint64_t teams, uint32_t man, const Vec3& place)
      : s_(s), teams_(teams), man_(man), side_(man >= 11 && man < 22), place_(place), analysis_(At<uint64_t>(teams + pes::touch::kTeamsAnalysis)) {}

  const Vec3& His() { return pes::touch::MotionOf(s_, man_).at; }
  float WayToThePlace() { return CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(His()), AddressOf(place_)); }
  float OffTheAttack(float way) {
    const float attack = At<float>(pes::touch::TeamOf(s_, side_) + pes::touch::kTeamHeading);
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, way, attack));
  }
  uint32_t Opponent(uint32_t nth) const { return uint32_t(side_ ? 0 : 11) + nth; }
  bool IsOnThePitch(uint32_t player) const { return player < 22 && At<uint8_t>(pes::touch::Match() + pes::touch::kMatchOnPitch + player) != 0; }
  float OffTheWay(float way, uint32_t player) {
    pes::touch::MotionOf(s_, player);
    const int64_t row = int32_t(man_) < 22 ? int64_t(int32_t(man_)) * int64_t(pes::touch::kBearingsBytes) : 0;
    const float to_him = At<float>(analysis_ + pes::touch::kAnalysisBearings + row + 4 * uint64_t(player));
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, way, to_him));
  }
  float SquaredToThePlace(uint32_t player) {
    const Vec3& at = pes::touch::MotionOf(s_, player).at;
    const float x = at.x - place_.x, z = at.z - place_.z;
    return z * z + x * x;
  }
  // Is he at the place, as PES corrects it for him (0x140599FF0), in fewer frames than the other?
  bool IsThereBefore(uint32_t opponent) {
    const uint64_t spot = s_.gpr[RSP] + kPlaceAt;
    CallFromPesFrame<void>(s_, pes_fn_140599FF0, spot, teams_, man_, AddressOf(place_));
    const int32_t mine = CallFromPesFrame<int32_t>(s_, pes_fn_140655660, teams_, man_, spot, uint32_t{0}, uint8_t{0});
    const int32_t his = CallFromPesFrame<int32_t>(s_, pes_fn_140655660, teams_, opponent, spot, uint32_t{0}, uint8_t{0});
    return mine < his;
  }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const int side_;
  const Vec3& place_;
  const uint64_t analysis_;
};

bool Answer(PesState& s, uint64_t teams, uint32_t man, const Vec3& place, uint8_t count) {
  if (count >= kPes.asked_below) return false;
  Asked match(s, teams, man, place);
  const Vec3& at = match.His();
  if (std::fabs(at.x - place.x) > kPes.along) return false;
  const float way = match.WayToThePlace();
  const float x = at.x - place.x, z = at.z - place.z;
  if (!IsWithinHisReach(x, z, match.OffTheAttack(way), z * z + x * x)) return false;
  const uint32_t opponent = OpponentNearestThePlaceOnHisWay(match, way);
  return opponent < 22 && match.IsThereBefore(opponent);
}

void GetsThereFirst(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const Vec3& place = At<Vec3>(s.gpr[R8]);
  const uint8_t count = uint8_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kFrame;
  const bool first = Answer(s, teams, man, place, count);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = first;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A7520, GetsThereFirst, 1)
