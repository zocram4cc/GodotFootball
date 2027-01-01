// Between PES's match and refusal.hpp: is a man refused a place around the noted target (0x14066E900).
#include <bit>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "refusal.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A92D40) X(14043A0A0) X(140439EF0) X(140A4C720) X(1405969B0) X(140A53DA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xD8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kRecordTeams = 0x18, kAnalysisTarget = 0x2482C, kAnalysisOrderFar = 0x22CBC, kAnalysisOrderNear = 0x22D84;
constexpr uint64_t kTeamAheadDeg = 0x250, kTeamDirection = 0x254, kTeamSpotAcross = 0x4B54, kEachSpot = 12;
constexpr uint64_t kMotionAt = 0x55C, kMatchFlags = 0x1748, kFieldWidth = 0x1C;

class He {
 public:
  He(PesState& s, uint64_t record, int32_t man, uint64_t place)
      : s_(s), record_(record), man_(man), side_(man >= kTeamSize && man < kPlayers),
        target_(At<uint64_t>(record + kRecordTeams) + kAnalysisTarget), place_(place) {}

  int Number() const { return man_; }
  float TargetAcross() const { return At<Vec3>(target_).z; }
  float PlaceAcross() const { return At<Vec3>(place_).z; }
  float HisAcross() const { return At<Vec3>(motion_ + kMotionAt).z; }
  float WidthAt1C() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldWidth); }
  float BearingToPlace() {
    ahead_deg_ = At<float>(Team() + kTeamAheadDeg);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), uint32_t(man_));
    const Vec3 &place = At<Vec3>(place_), &at = At<Vec3>(motion_ + kMotionAt);
    if (place.z == at.z && place.x == at.x) return 0;
    float angle = Ask<float>(pes_fn_140A92D40, place.x - at.x, place.z - at.z);
    if (0 > angle) angle += 6.2831854820251465f;
    return angle * 57.2957763671875f;
  }
  float OffAhead(float bearing_deg) { return Ask<float>(pes_fn_14043A0A0, ahead_deg_, bearing_deg); }
  float BearingTargetToHim() { return Ask<float>(pes_fn_140439EF0, target_, motion_ + kMotionAt); }
  float BearingTargetToPlace() { return Ask<float>(pes_fn_140439EF0, target_, place_); }
  bool IsAheadOfHim(float margin) {
    direction_ = At<uint8_t>(Team() + kTeamDirection);
    return Ask<bool>(pes_fn_140A4C720, At<Vec3>(target_).x, At<Vec3>(motion_ + kMotionAt).x, uint32_t(direction_), margin);
  }
  float SidesSpotForHimAcross() {
    const uint64_t nth = uint32_t(man_) <= uint32_t(kPlayers - 1) ? uint32_t(man_) % kTeamSize : 0;
    return At<float>(Team() + kTeamSpotAcross + nth * kEachSpot);
  }
  int FirstMateWhoCould(float margin, float least, float most) {
    const uint64_t order = At<uint64_t>(record_ + kRecordTeams) + (At<Vec3>(target_).z > 0 ? kAnalysisOrderFar : kAnalysisOrderNear);
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const int32_t holder = Ask<int32_t>(pes_fn_1405969B0, record_, side_);
    for (uint32_t n = 0; n < uint32_t(kTeamSize); ++n) {
      const int32_t mate = At<int32_t>(order + (uint64_t(side_) * kTeamSize + n) * 8);
      if (uint32_t(mate) > uint32_t(kPlayers - 1) || !At<uint8_t>(match + kMatchFlags + mate) || holder == mate) continue;
      const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, Main(), uint32_t(mate));
      if (!Ask<bool>(pes_fn_140A4C720, At<Vec3>(target_).x, At<Vec3>(motion + kMotionAt).x, uint32_t(direction_), margin)) continue;
      if (Ask<bool>(pes_fn_140A53DA0, record_, uint32_t(mate), target_, ahead_deg_, least, most, 0.0f)) return mate;
    }
    return -1;
  }

 private:
  uint64_t Team() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), side_); }
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t record_;
  const int32_t man_;
  const int side_;
  const uint64_t target_, place_;
  uint64_t motion_ = 0;
  float ahead_deg_ = 0;
  uint8_t direction_ = 0;
};

// (the record, the man, the place) -> whether he is refused
void Refused(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  He he(s, s.gpr[RCX], int32_t(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const bool refused = pes::spot_refusal::IsRefused(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = refused;
}

}  // namespace

PES_REPLACE_ANSWERS(14066E900, Refused, 1)
