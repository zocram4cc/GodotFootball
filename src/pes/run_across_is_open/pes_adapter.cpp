// Between PES's match and open.hpp: 0x1405AC6A0, (the think, a player, a record with a place) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "open.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A63020) X(140A627E0) X(141E532D0) X(140A48A30) X(140A714E0) X(140A4C720) X(140A4E250) X(140A4E720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x128;
constexpr uint64_t kAnalysisTarget = 0x2482C, kTeamHeading = 0x250, kTeamDirection = 0x254, kFieldBoxHalfWidth = 0x1C;

class Man {
 public:
  Man(PesState& s)
      : s_(s), think_(s.gpr[RCX]), player_(s.gpr[RDX]), record_(s.gpr[R8]),
        side_(int32_t(s.gpr[RDX]) >= kTeamSize && int32_t(s.gpr[RDX]) < kPlayers) {}

  void Look() {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
  }
  float PlaceAcross(float seconds, float rounding) {
    other_end_ = Ask<uint32_t>(pes_fn_140A63020, think_, side_);
    const float target = At<float>(analysis_ + kAnalysisTarget + 8);
    const uint32_t holder = Ask<uint32_t>(pes_fn_140A627E0, think_, 0);
    if (holder >= uint32_t(kPlayers) || other_end_ >= uint32_t(kPlayers)) return target;
    const uint64_t ticks = uint64_t(Ask<float>(pes_fn_141E532D0) * seconds + rounding);
    const uint64_t his = Ask<uint64_t>(pes_fn_140A48A10, Main(), other_end_);
    return float(ticks) * At<float>(his + 0x57C) + At<float>(his + 0x564);
  }
  float HisZ() const { return Place(motion_).z; }
  float RecordZ() const { return At<float>(record_ + 8); }
  float BoxHalfWidth() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxHalfWidth); }
  void LookAtHisSide() {
    direction_ = At<uint8_t>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamDirection);
    heading_ = At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side_) + kTeamHeading);
  }
  uint32_t NthOfTheList(int nth) {
    const uint64_t list = Ask<uint64_t>(pes_fn_140A714E0, At<uint64_t>(think_ + kTeamsAnalysis), direction_);
    return At<uint32_t>(list + uint64_t(side_ * kTeamSize + nth) * 8);
  }
  bool IsHimOrTheOtherEnd(uint32_t other) const { return other == uint32_t(player_) || other == other_end_; }
  bool IsNotFarBehind(uint32_t other, float slack) {
    others_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), other);
    return Ask<uint8_t>(pes_fn_140A4C720, Place(motion_).x, Place(others_).x, direction_, slack) != 0;
  }
  float OtherZ() const { return Place(others_).z; }
  bool UnknownOfHim(uint32_t other, float number) { return Ask<uint8_t>(pes_fn_140A4E250, think_, other, number, 0) != 0; }
  bool SomebodyBeforeHim(uint32_t other, const pes::run_across_is_open::Numbers& n) {
    return Ask<uint8_t>(pes_fn_140A4E720, think_, other, heading_, n.cone_deg, n.cone_m, 0, 1, 0.0f) != 0;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static const Vec3& Place(uint64_t motion) { return At<Vec3>(motion + kMotionPosition); }

  PesState& s_;
  const uint64_t think_, player_, record_;
  const uint32_t side_;
  uint64_t motion_ = 0, analysis_ = 0, others_ = 0;
  uint32_t other_end_ = 0;
  uint8_t direction_ = 0;
  float heading_ = 0;
};

void TheWayAcross(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s);
  s.gpr[RSP] = entry - kFrame;
  const bool open = pes::run_across_is_open::IsTheWayAcrossOpen(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = open;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AC6A0, TheWayAcross, 1)
