// Between PES's match and target.hpp: 0x14061B660 (match AI, the man) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "target.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A10) X(140A48A30) X(140A61E00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::far_side_target;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's
constexpr uint64_t kSpotZ = 0x24834, kSideRoles = 0xA2A0, kSideRoleKinds = 0x288, kSideDirection = 0x254;

class Man {
 public:
  Man(PesState& s, uint64_t ai, uint32_t man) : s_(s), ai_(ai), man_(man) {}

  void LookUpHisSide() { object_ = Side(); }
  bool HasRole(int role) const { return At<int32_t>(object_ + kSideRoles + Number() * 4) == role; }
  bool IsRoleKind(int kind) { return At<uint8_t>(Side() + kSideRoleKinds + Number() * 64) == kind; }
  void LookAtHim() {
    field_ = At<uint64_t>(Main() + kMainField);
    box_ = At<float>(field_ + 0x14);
    wide_ = At<float>(field_ + 0x1C);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    spot_z_ = At<float>(At<uint64_t>(ai_ + 0x18) + kSpotZ);
  }
  float HisZ() const { return At<float>(motion_ + kMotionPosition + 8); }
  float SpotZ() const { return spot_z_; }
  float BoxWidth() const { return box_; }
  float FieldWide() const { return wide_; }
  int Attribute(int which) { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A61E00, ai_, man_, which); }
  float FieldDeep() const { return At<float>(At<uint64_t>(Main() + kMainField) + 0x18); }
  float UpTheField() {
    return float(At<int8_t>(Side() + kSideDirection)) * At<float>(motion_ + kMotionPosition);
  }

 private:
  uint64_t Side() {
    const uint32_t side = man_ >= kTeamSize && man_ < kPlayers;
    return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side);
  }
  uint64_t Number() const { return man_ <= 21 ? man_ % kTeamSize : 0; }
  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
  uint64_t object_ = 0, field_ = 0, motion_ = 0;
  float box_ = 0, wide_ = 0, spot_z_ = 0;
};

void FarSideTargetReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const bool is_one = IsOne(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is_one;
}

}  // namespace

PES_REPLACE_ANSWERS(14061B660, FarSideTargetReplaced, 1)
