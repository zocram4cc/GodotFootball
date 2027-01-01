// Between PES's match and turn.hpp: 0x140695310 (match AI, the man, the side of a run as +1 or -1).
#include <cmath>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "turn.hpp"

#define PES_FUNCTIONS(X) \
  X(140439EF0) X(14043A0A0) X(140458740) X(1405969B0) X(140A48A10) X(140A48A30) X(140A6C6D0) X(140A6E6B0) X(140A76240) X(140A92D40) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::run_side_turn;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x68, kVelocity = 0x20;  // PES's stack below its caller's; the velocity is put at +0x20
constexpr uint64_t kSideHeading = 0x250;

class Runner {
 public:
  explicit Runner(PesState& s)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - kFrame), ai_(s.gpr[RCX]), side_at_(s.gpr[R8]), man_(uint32_t(s.gpr[RDX])) {
    s_.gpr[RSP] = frame_;
  }
  ~Runner() { s_.gpr[RSP] = entry_; }

  void LookHimUp() { motion_ = Motion(man_); }
  float TicksPerSecond() { return Ask<float>(pes_fn_141E532D0); }
  float Speed() {
    const uint64_t v = Velocity();
    const float x = At<float>(v), z = At<float>(v + 8);
    return std::sqrt(z * z + x * x);
  }
  void LookUpHisSide() { heading_ = At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), TeamSide()) + kSideHeading); }
  float OffTheHeading() {
    const uint64_t v = Velocity();
    const float z = At<float>(v + 8), x = At<float>(v);
    float way = 0.f;
    if (!(z == 0.f && x == 0.f)) {
      way = Ask<float>(pes_fn_140A92D40, x, z);
      if (0.f > way) way += kNumbers.radians_turn;
      way *= kNumbers.degrees_per_radian;
    }
    return Ask<float>(pes_fn_14043A0A0, heading_, way);
  }
  float Side() const { return At<float>(side_at_); }
  void SetSide(float v) { At<float>(side_at_) = v; }
  bool FindsTheMate() {
    mate_ = Ask<uint32_t>(pes_fn_1405969B0, ai_, TeamSide());
    return mate_ <= 21;
  }
  float MateOffTheHeading() {
    const uint64_t m = Motion(mate_);
    float way;
    if (Ask<uint8_t>(pes_fn_140A6E6B0, m) <= 1) {
      const float walk = kNumbers.walk_per_s / TicksPerSecond();
      way = Ask<float>(pes_fn_140458740, m, walk);
    } else {
      const uint64_t goal = Ask<uint64_t>(pes_fn_140A76240, m);
      way = Ask<float>(pes_fn_140439EF0, m + kMotionPosition, goal);
    }
    return Ask<float>(pes_fn_14043A0A0, heading_, way);
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint32_t TeamSide() const { return man_ >= kTeamSize && man_ < kPlayers; }
  uint64_t Motion(uint32_t man) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), man); }
  uint64_t Velocity() {
    const float walk = kNumbers.walk_per_s / TicksPerSecond();
    return Ask<uint64_t>(pes_fn_140A6C6D0, motion_, frame_ + kVelocity, walk);
  }

  PesState& s_;
  const uint64_t entry_, frame_, ai_, side_at_;
  const uint32_t man_;
  uint64_t motion_ = 0;
  float heading_ = 0.f;
  uint32_t mate_ = 0;
};

void TurnReplaced(PesState& s) {
  Runner he(s);
  Turn(he);
}

}  // namespace

PES_REPLACE(140695310, TurnReplaced, {s.gpr[R8], 4})
