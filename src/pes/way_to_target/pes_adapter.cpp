// Between PES's match and way.hpp: 0x140607E00, (the think, a player) -> yes or no.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "way.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A48A30) X(140A48A10) X(140A4C720) X(140A92D40) X(14043A0A0) X(140A71260) X(140A4E720) X(140A4FEA0) X(14059F250)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::way_to_target;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0xB8, kOneAt = 0x50, kOtherAt = 0x60;  // the last two from its stack pointer
constexpr uint64_t kTeamHeading = 0x250, kTeamDirection = 0x254, kAnalysisTarget = 0x2482C;

class Man {
 public:
  Man(PesState& s, uint64_t stack)
      : s_(s), stack_(stack), think_(s.gpr[RCX]), player_(uint32_t(s.gpr[RDX])),
        side_(int32_t(player_) >= kTeamSize && int32_t(player_) < kPlayers) {}

  void Look() {
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    direction_ = At<uint8_t>(team_ + kTeamDirection);
  }
  bool IsShortOfTheTarget(float metres) {
    return Ask<uint8_t>(pes_fn_140A4C720, Position().x, TargetX(), direction_, metres) != 0;
  }
  float TargetX() const { return At<float>(analysis_ + kAnalysisTarget); }
  float TargetZ() const { return At<float>(analysis_ + kAnalysisTarget + 8); }
  float HisZ() const { return Position().z; }
  int8_t Direction() const { return int8_t(direction_); }
  float BearingTo(float x, float z) {
    if (z == Position().z && x == Position().x) return 0;
    float radians = Ask<float>(pes_fn_140A92D40, x - Position().x, z - Position().z);
    if (0 > radians) radians += 6.28318548f;
    return radians * 57.2957764f;
  }
  float OffTheAttack(float bearing) { return Ask<float>(pes_fn_14043A0A0, At<float>(team_ + kTeamHeading), bearing); }
  float BearingOfTheirs() {
    const uint64_t bearings = Ask<uint64_t>(pes_fn_140A71260, analysis_, direction_);
    return At<float>(bearings + int64_t(int32_t(player_)) * 4);
  }
  bool SomebodyInTheCone(float bearing, const Numbers& n) {
    return Ask<uint8_t>(pes_fn_140A4E720, think_, player_, bearing, n.cone_deg, n.cone_m, 0, 0, n.unknown_1) != 0;
  }
  bool SomebodyFurtherOn(float bearing, const Numbers& n) {
    return Ask<uint8_t>(pes_fn_140A4FEA0, think_, side_, motion_ + kMotionPosition, bearing, n.far_m, n.cone_m, 0.0f, 1) != 0;
  }
  bool UnknownLastWord() {
    At<Vec3>(stack_ + kOtherAt) = Vec3{};
    At<Vec3>(stack_ + kOneAt) = Vec3{};
    return Ask<uint8_t>(pes_fn_14059F250, think_, player_, stack_ + kOtherAt, stack_ + kOneAt) != 0;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  const Vec3& Position() const { return At<Vec3>(motion_ + kMotionPosition); }

  PesState& s_;
  const uint64_t stack_, think_;
  const uint32_t player_, side_;
  uint64_t team_ = 0, analysis_ = 0, motion_ = 0;
  uint8_t direction_ = 0;
};

void TheWayToTheTarget(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const bool his = IsTheWayHis(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = his;
}

}  // namespace

PES_REPLACE_ANSWERS(140607E00, TheWayToTheTarget, 1)
