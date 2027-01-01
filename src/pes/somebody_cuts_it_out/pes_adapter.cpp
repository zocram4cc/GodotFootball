// Between PES's match and cuts.hpp: 0x140A53690, (the think, a player, a tick, an angle, and whether the holder counts) -> yes or no.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "cuts.hpp"

#define PES_FUNCTIONS(X) X(140A489F0) X(140A48A10) X(140A6CF70) X(140A4EB80) X(140439E50) X(140A627E0) X(140A8FF10) X(140A4D350)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xD8, kAheadAt = 0x30, kPointAt = 0x40;  // from its stack pointer
constexpr uint64_t kNumberAbove = 0x18;                              // in its caller's room
constexpr uint64_t kAnalysisNearest = 0x2470C, kNearestBytes = 8, kVelocity = 0x574;

class Man {
 public:
  Man(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), stack_(entry - kFrame), think_(s.gpr[RCX]), player_(uint32_t(s.gpr[RDX])),
        angle_(s.x_f32(3)) {}

  void Look() {
    analysis_ = At<uint64_t>(think_ + kTeamsAnalysis);
    ball_ = At<uint64_t>(Main() + kMainBall);
    record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), player_);
    Ask<void>(pes_fn_140A48A10, Main(), player_);
    At<Vec3>(stack_ + kPointAt) = Vec3{};
  }
  void TakeTheBallAt(uint32_t tick) { At<Vec3>(stack_ + kPointAt) = At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick)); }
  float BallHeight() const { return Point().y; }
  float ReachOfTheMan(int which) {
    At<int32_t>(entry_ + kNumberAbove) = which;
    return Ask<float>(pes_fn_140A4EB80, record_, entry_ + kNumberAbove);
  }
  void BearingFromTheBallNow() {
    const uint64_t now = Ask<uint64_t>(pes_fn_140A6CF70, ball_, 1);
    bearing_ = At<float>(Ask<uint64_t>(pes_fn_140439E50, entry_ + kNumberAbove, stack_ + kPointAt, now));
  }
  float DistanceFromTheBallNow() {
    const Vec3& now = At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, 1));
    const float x = Point().x - now.x, z = Point().z - now.z;
    return distance_ = std::sqrt(z * z + x * x);
  }
  uint32_t Holder() { return Ask<uint32_t>(pes_fn_140A627E0, think_, 0); }
  uint32_t Listed(int side, int nth) {
    entry_of_list_ = analysis_ + kAnalysisNearest + uint64_t(side * kTeamSize + nth) * kNearestBytes;
    return At<uint32_t>(entry_of_list_);
  }
  uint32_t Player() const { return player_; }
  float ListedDistance() const { return At<float>(entry_of_list_ + 4); }
  bool IsOnTheWay(uint32_t other, float distance) {
    his_motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), other);
    his_record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), other);
    const Vec3& at = At<Vec3>(his_motion_ + kMotionPosition);
    const Vec3& v = At<Vec3>(his_motion_ + kVelocity);
    At<Vec3>(stack_ + kAheadAt) = {v.x + at.x, v.y + at.y, v.z + at.z};
    return Ask<uint8_t>(pes_fn_140A8FF10, stack_ + kAheadAt, stack_ + kPointAt, bearing_, angle_, distance, 0.0f) != 0;
  }
  float BallHeightWhenHeIsThere() {
    const uint32_t tick = Ask<uint32_t>(pes_fn_140A4D350, ball_, his_motion_ + kMotionPosition);
    At<int32_t>(entry_ + kNumberAbove) = 6;
    there_ = At<Vec3>(Ask<uint64_t>(pes_fn_140A6CF70, ball_, tick)).y;
    return there_;
  }
  float ReachOfTheOther(int which) {
    At<int32_t>(entry_ + kNumberAbove) = which;
    return Ask<float>(pes_fn_140A4EB80, his_record_, entry_ + kNumberAbove);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  const Vec3& Point() const { return At<Vec3>(stack_ + kPointAt); }

  PesState& s_;
  const uint64_t entry_, stack_, think_;
  const uint32_t player_;
  const float angle_;
  uint64_t analysis_ = 0, ball_ = 0, record_ = 0, entry_of_list_ = 0, his_motion_ = 0, his_record_ = 0;
  float bearing_ = 0, distance_ = 0, there_ = 0;
};

void CutsItOut(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint32_t tick = uint32_t(s.gpr[R8]);
  const bool also_the_holder = At<uint8_t>(entry + 0x28) != 0;
  Man he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  const bool cut = pes::somebody_cuts_it_out::DoesSomebodyCutItOut(he, tick, also_the_holder);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = cut;
}

}  // namespace

PES_REPLACE_ANSWERS(140A53690, CutsItOut, 1)
