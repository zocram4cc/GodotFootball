// Between PES's match and place_swap.hpp (0x140598350).
#include <bit>
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "place_swap.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38, kTeamForward = 0x254, kTeamPositions = 0x4C00;
constexpr uint64_t kTeamFormationPlaces = 0x47EC, kPlaceBytes = 12, kPlaceZ = 8;  // INF

class Him {
 public:
  Him(PesState& s, uint32_t man, uint32_t other, uint64_t place)
      : s_(s), man_(man), other_(other), side_(uint32_t(SideOf(man))), nth_(man <= 21 ? man % kTeamSize : 0), place_(At<Vec3>(place)),
        way_(At<uint8_t>(Team() + kTeamForward)) {}

  bool IsTheOtherUpFrom(float metres) {
    const uint64_t mine = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    const uint64_t his = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), other_);
    return Call<bool>(s_, pes_fn_140A4C720, At<Vec3>(his + kMotionPosition).x, At<Vec3>(mine + kMotionPosition).x, way_, metres);
  }
  int Role() { return At<int32_t>(Team() + kTeamPositions + 4 * nth_); }
  // PES reads the other's role in the man's own side.
  int OthersRole() { return At<int32_t>(Team() + kTeamPositions + 4 * (other_ <= 21 ? other_ % kTeamSize : 0)); }
  float AcrossFromHisPlace() { return std::fabs(place_.z - At<float>(Team() + kTeamFormationPlaces + kPlaceBytes * nth_ + kPlaceZ)); }

 private:
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }

  PesState& s_;
  const uint32_t man_, other_, side_, nth_;
  const Vec3& place_;
  const uint8_t way_;
};

// (-, a man, the other, the place)
void CostOfGoingInHisStead(PesState& s) {
  const uint32_t man = uint32_t(s.gpr[RDX]), other = uint32_t(s.gpr[R8]);
  const uint64_t place = s.gpr[R9], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Him he(s, man, other, place);
  const float cost = pes::place_swap::Cost(he, {});
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(cost), s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140598350, CostOfGoingInHisStead)
