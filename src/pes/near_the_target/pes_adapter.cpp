// Between PES's match and near.hpp: is a man near the noted target one to join (0x1405A59D0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "near.hpp"

#define PES_FUNCTIONS(X) X(140A50250) X(140A48A10) X(140A48A30) X(140A4C9A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kAnalysisTarget = 0x2482C, kMotionAt = 0x55C, kTeamClass = 0x4C00;

class Man {
 public:
  Man(PesState& s, uint64_t record, uint32_t man, uint64_t place)
      : s_(s), record_(record), man_(man), place_(place), side_(int32_t(man) >= kTeamSize && int32_t(man) < kPlayers) {}
  int CountOfSide() { return CallFromPesFrame<int>(s_, pes_fn_140A50250, record_, side_, 1); }
  void Look() {
    analysis_ = At<uint64_t>(record_ + kTeamsAnalysis);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
  }
  float Up() const { return At<float>(motion_ + kMotionAt); }
  float Across() const { return At<float>(motion_ + kMotionAt + 8); }
  float TargetUp() const { return At<float>(analysis_ + kAnalysisTarget); }
  float TargetAcross() const { return At<float>(analysis_ + kAnalysisTarget + 8); }
  float PlaceAcross() const { return At<float>(place_ + 8); }
  int SideClass() {
    const uint64_t nth = man_ <= uint32_t(kPlayers - 1) ? man_ % kTeamSize : 0;
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamClass + 4 * nth);
  }
  bool PassesTheLastLook(float behind_by) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, record_, man_, behind_by); }

 private:
  PesState& s_;
  const uint64_t record_;
  const uint32_t man_;
  const uint64_t place_;
  const int side_;
  uint64_t analysis_ = 0, motion_ = 0;
};

// (the record, the man, the place) -> whether
void IsOne(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const bool is = pes::near_the_target::IsOne(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A59D0, IsOne, 1)
