// Between PES's match and way.hpp: 0x140633350 (the asker's object, the side's object, the man, the kind) answers a byte.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "way.hpp"

#define PES_FUNCTIONS(X) \
  X(14063FDC0) X(140A48910) X(140A48A10) X(140A4C720) X(140A4DB20) X(140A53DA0) X(140A62690) X(140A62960) X(140A63950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::partner_way;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xC8, kPoint = 0x50, kAngle = 0xE0;  // PES's stack below its caller's, and its two locals
constexpr uint64_t kAskerSide = 0x10, kPartners = 0x558, kDirection = 0x254, kFlags = 0xB8C4, kRoles = 0xA2A0, kOnPitch = 0x1748;
constexpr uint64_t kLineOfSide = 0x40;  // of the analysis, 20 bytes a side

class Move {
 public:
  Move(PesState& s, uint64_t asker, uint64_t side_object, uint32_t man, uint64_t frame)
      : s_(s), asker_(asker), side_object_(side_object), frame_(frame), ai_(At<uint64_t>(asker)),
        side_(At<uint32_t>(asker + kAskerSide)), man_(man), number_(man <= 21 ? man % kTeamSize : 0) {}

  bool FindsThePartner() {
    partner_ = At<uint32_t>(side_object_ + kPartners + number_ * 4);
    return partner_ <= 21;
  }
  uint32_t Partner() const { return partner_; }
  bool TeamState(int which, int whom) { return Ask<bool>(pes_fn_140A63950, ai_, At<uint32_t>(asker_ + kAskerSide), which, whom); }
  bool HasTheFlag() const { return At<uint8_t>(side_object_ + kFlags + number_) != 0; }
  float FromThePointSquared() {
    const uint64_t at = Motion_(man_) + kMotionPosition;
    Ask(pes_fn_14063FDC0, frame_ + kPoint, At<uint64_t>(asker_));
    const float x = At<float>(at) - PointX(), z = At<float>(at + 8) - At<float>(frame_ + kPoint + 8);
    return z * z + x * x;
  }
  float PointX() const { return At<float>(frame_ + kPoint); }
  void LookAtThePartner() {
    partner_motion_ = Motion_(partner_);
    direction_ = At<uint8_t>(side_object_ + kDirection);
    line_ = At<float>(At<uint64_t>(ai_ + 0x18) + uint64_t(int64_t(int32_t(side_))) * 20 + kLineOfSide);
  }
  float Line() const { return line_; }
  float PartnerX() const { return At<float>(partner_motion_ + kMotionPosition); }
  float Direction() const { return float(int8_t(direction_)); }
  bool IsAhead(float line, float x, float margin) { return Ask<bool>(pes_fn_140A4C720, line, x, uint32_t(direction_), margin); }

  void LookAtTheMates() {
    Ask(pes_fn_140A4DB20, frame_ + kAngle, uint32_t(direction_));
    match_ = At<uint64_t>(Main() + kMainMatch);
    first_ = Ask<int32_t>(pes_fn_140A62960, ai_, side_);
    second_ = Ask<int32_t>(pes_fn_140A62690, ai_, side_);
  }
  uint32_t Mate(int k) const { return side_ * kTeamSize + uint32_t(k); }
  bool IsOnThePitch(uint32_t man) const { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kOnPitch + man) != 0); }
  bool IsOneOfTheThree(uint32_t man) const { return man == man_ || int64_t(man) == first_ || int64_t(man) == second_; }
  bool IsFree(int k) const { return At<int32_t>(side_object_ + kRoles + k * 4) == 0; }
  int Motion(uint32_t man) { return At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), man) + 1); }
  bool StandsInTheWay(uint32_t man, float across) {
    return Ask<bool>(pes_fn_140A53DA0, ai_, man, partner_motion_ + kMotionPosition, At<float>(frame_ + kAngle), kNumbers.mate_reach,
                     across, 0.f);
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion_(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t asker_, side_object_, frame_, ai_;
  const uint32_t side_, man_;
  const uint64_t number_;
  uint32_t partner_ = 0;
  uint64_t partner_motion_ = 0, match_ = 0;
  uint8_t direction_ = 0;
  float line_ = 0.f;
  int32_t first_ = 0, second_ = 0;
};

void PartnerWayReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP], frame = entry - kFrame;
  Move move(s, s.gpr[RCX], s.gpr[RDX], uint32_t(s.gpr[R8]), frame);
  const int mode = int32_t(uint32_t(s.gpr[R9]));
  s.gpr[RSP] = frame;
  const bool clear = IsClear(move, mode);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = clear;
}

}  // namespace

PES_REPLACE_ANSWERS(140633350, PartnerWayReplaced, 1)
