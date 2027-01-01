// Between PES's match and spot.hpp: 0x1405B6870, (where to put it, -, the man, the one who goes for him) -> where it was put.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A489F0(PesState& s);
void pes_fn_140A48A30(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x28, kRecordNotedIsSet = 0x1474, kRecordNotedMan = 0x1478, kRecordNotedPlace = 0x1480, kTeamDirection = 0x254;

class Going {
 public:
  Going(PesState& s) : s_(s), out_(s.gpr[RCX]), man_(s.gpr[R8]), other_(s.gpr[R9]) {}

  Vec3& Spot() { return At<Vec3>(out_); }
  Vec3 HisPlace() {
    return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_) + kMotionPosition);
  }
  const Vec3* NotedPlace() {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), other_);
    if (At<uint32_t>(record + kRecordNotedMan) != uint32_t(man_) || At<int32_t>(record + kRecordNotedIsSet) == 0) return nullptr;
    return &At<Vec3>(record + kRecordNotedPlace);
  }
  float HisDirection() {
    const uint32_t side = int32_t(man_) >= kTeamSize && int32_t(man_) < kPlayers;
    return float(At<int8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamDirection));
  }

 private:
  PesState& s_;
  const uint64_t out_, man_, other_;
};

void SpotAtMan(PesState& s) {
  const uint64_t entry = s.gpr[RSP], out = s.gpr[RCX];
  Going he(s);
  s.gpr[RSP] = entry - kFrame;
  pes::spot_at_man::PlaceSpot(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6870, SpotAtMan, 8, {s.gpr[RCX], sizeof(Vec3)})
