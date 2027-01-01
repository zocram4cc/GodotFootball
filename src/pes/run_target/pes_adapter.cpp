// Between PES's match and target.hpp: 0x1405976D0 (match AI, the man, from, to, on the stack the limit angle, a length and room for the
// answer) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "target.hpp"

#define PES_FUNCTIONS(X) \
  X(140439E50) X(14043A020) X(140591D70) X(140599D90) X(14059FC10) X(1405AC500) X(1405AC610) X(140A48A10) X(140A48A30) X(140A544D0) X(140A8F7C0) X(140A90BE0) X(140A92950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::run_target;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xE8;  // PES's stack below its caller's; the locals below lie where PES has them
constexpr uint64_t kTurned = 0xF8, kWay = 0x100, kCut = 0x108, kLimitArgument = 0x28, kLengthArgument = 0x30, kOutArgument = 0x38;
constexpr uint64_t kSpotZ = 0x24834, kSideHeading = 0x250, kSideDirection = 0x254, kSideRoleKinds = 0x294;

class Run {
 public:
  explicit Run(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - kFrame), ai_(s.gpr[RCX]), from_(s.gpr[R8]), to_(s.gpr[R9]),
        man_(uint32_t(s.gpr[RDX])), limit_(At<uint64_t>(entry_ + kLimitArgument)), out_(At<uint64_t>(entry_ + kOutArgument)),
        length_(At<float>(entry_ + kLengthArgument)) {
    s_.gpr[RSP] = frame_;
  }
  ~Run() { s_.gpr[RSP] = entry_; }

  void LookUpHisSide() {
    side_ = Side();
    direction_ = float(At<int8_t>(side_ + kSideDirection));
  }
  float Direction() const { return direction_; }
  float FromX() const { return At<float>(from_); }
  float FromZ() const { return At<float>(from_ + 8); }
  float ToX() const { return At<float>(to_); }
  float ToZ() const { return At<float>(to_ + 8); }
  void MeasureTheWay() {
    Ask(pes_fn_140439E50, frame_ + kWay, from_, to_);
    analysis_ = At<uint64_t>(ai_ + 0x18);
  }
  float Way() const { return At<float>(frame_ + kWay); }
  float Limit() const { return At<float>(limit_); }
  float Heading() const { return At<float>(side_ + kSideHeading); }
  float SpotZ() const { return At<float>(analysis_ + kSpotZ); }
  void LookUpHisZ() { his_z_ = At<float>(Ask<uint64_t>(pes_fn_140A48A10, Main(), man_) + kMotionPosition + 8); }
  float HisZ() const { return his_z_; }
  float MeasureAgainstTheLimit(float heading) { return Ask<float>(pes_fn_14043A020, heading, limit_); }
  bool IsRoleKind(int kind) {
    const uint64_t number = man_ <= 21 ? man_ % kTeamSize : 0;
    return At<int32_t>(Side() + kSideRoleKinds + number * 64) == kind;
  }
  bool AsksFirstReason() { return Ask<bool>(pes_fn_1405AC610, ai_, man_, to_); }
  bool AsksSecondReason() { return Ask<bool>(pes_fn_1405AC500, ai_, man_); }
  bool AsksThirdReason() { return Ask<bool>(pes_fn_14059FC10, ai_, man_, from_, to_); }
  float Between(float way, float limit, float by) { return Ask<float>(pes_fn_140A92950, way, limit, by); }
  void Turned(float degrees) { At<float>(frame_ + kTurned) = degrees; }
  void AskAboutTheTurnedWay() { Ask(pes_fn_140591D70, ai_, man_, from_, to_, frame_ + kTurned); }
  void GoFarThatWay() {
    if (out_ != to_)
      for (int axis = 0; axis < 3; ++axis) At<uint32_t>(out_ + axis * 4) = At<uint32_t>(to_ + axis * 4);
    Ask(pes_fn_140A8F7C0, out_, frame_ + kTurned, kNumbers.far_m);
  }
  // Back towards `to` by the share 0x140A90BE0 finds for the line the side allows; without one, straight onto that line.
  void CutBack() {
    const float line = Ask<float>(pes_fn_140599D90, ai_, uint32_t(man_ >= kTeamSize && man_ < kPlayers));
    const float x = line + direction_ * length_;
    if (!Ask<bool>(pes_fn_140A90BE0, frame_ + kCut, to_, out_, x)) {
      At<float>(out_) = x;
      At<float>(out_ + 8) = At<float>(to_ + 8);
      return;
    }
    const float t = At<float>(frame_ + kCut);
    float cut[3];
    for (int axis = 0; axis < 3; ++axis) {
      const float to = At<float>(to_ + axis * 4);
      cut[axis] = to + (At<float>(out_ + axis * 4) - to) * t;
    }
    for (int axis = 0; axis < 3; ++axis) At<float>(out_ + axis * 4) = cut[axis];
  }
  void KeepOnThePitch() { Ask(pes_fn_140A544D0, At<uint64_t>(Main() + kMainField), out_, 0.f, 0.f); }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Side() { return Ask<uint64_t>(pes_fn_140A48A30, Main(), uint32_t(man_ >= kTeamSize && man_ < kPlayers)); }

  PesState& s_;
  const uint64_t entry_, frame_, ai_, from_, to_;
  const uint32_t man_;
  const uint64_t limit_, out_;
  const float length_;
  uint64_t side_ = 0, analysis_ = 0;
  float direction_ = 0, his_z_ = 0;
};

void RunTargetReplaced(PesState& s) {
  bool built;
  {
    Run he(s);
    built = Build(he);
  }
  s.gpr[RAX] = built;
}

}  // namespace

PES_REPLACE_ANSWERS(1405976D0, RunTargetReplaced, 1, {At<uint64_t>(s.gpr[RSP] + kOutArgument), 12})
