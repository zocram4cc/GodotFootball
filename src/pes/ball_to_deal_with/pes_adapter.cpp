// Between PES's match and rule.hpp: (byte out, touches, second byte out, frames, his turn, spot, seconds, his facing) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A6CF70) X(140A57650) X(141E532D0) X(140A92D40) X(14043A0A0) X(140A62780) X(140A57450) X(140A48A30) X(140A71440) \
  X(140A3E190) X(140A6CBD0) X(140A6CF90) X(140A57800) X(14046F230) X(140A71520) X(14044E020) X(140A48910) X(140A6E450)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::ball_to_deal_with::Spot;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xF8;
constexpr uint64_t kTurnPlayer = 0x04, kTurnMatch = 0x38, kMatchAnalysis = 0x18, kMatchScene = 0xE0, kSceneSpot = 0x50;
constexpr uint64_t kAnalysisFromTheBall = 0x247D4, kAnalysisReach = 0x24840, kTeamEnd = 0x254, kActionMotion = 0x01;

class Man {
 public:
  Man(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), out_(s.gpr[RCX]), touches_(s.gpr[RDX]), second_(s.gpr[R8]), frames_(s.gpr[R9]), turn_(At<uint64_t>(entry + 0x28)),
        facing_(At<uint64_t>(entry + 0x40)), match_(At<uint64_t>(turn_ + kTurnMatch)), me_(At<uint32_t>(turn_ + kTurnPlayer)),
        side_(int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers) {}

  void LookAtTheBall() {
    s_.wr(entry_ + 0x28, match_, 8);  // PES keeps the match in the slot of the fifth argument, over the turn it has already read
    ball_ = At<uint64_t>(Main() + kMainBall);
    then_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, At<uint32_t>(frames_));
  }
  const Spot& BallThen() const { return At<Spot>(then_); }
  float SpeedThen() { return CallFromPesFrame<float>(s_, pes_fn_140A57650, ball_, At<uint32_t>(frames_)); }
  float FramesASecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float Atan2(float x, float z) { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }
  float Apart(float from, float to) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to)); }
  float Facing() const { return At<float>(facing_); }
  int Touches() const { return At<int32_t>(touches_); }
  void SayRightAway() { At<uint8_t>(out_) = 1; }
  void SaySecond() { At<uint8_t>(second_) = 1; }
  void LookAtTheField() {
    field_ = At<uint64_t>(Main() + kMainField);
    CallFromPesFrame(s_, pes_fn_140A62780, AddressOf(spot_), match_, side_);
  }
  float OtherSidesSpotX() const { return spot_[0]; }
  float HalfLength() const { return At<float>(field_); }
  float PostAcross() const { return At<float>(field_ + 8); }
  float BarHeight() const { return At<float>(field_ + 0x0C); }
  float OverTheBar() const { return At<float>(field_ + 0x3C); }
  float HeightChange() {
    return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, ball_, AddressOf(velocity_), At<uint32_t>(frames_))).y;
  }
  float FromTheBall() const { return At<float>(Analysis() + kAnalysisFromTheBall + int64_t(int32_t(me_)) * 4); }
  void LookAtTheScene() {
    CallFromPesFrame(s_, pes_fn_140A71440, Analysis(), uint32_t(End()));  // PES asks and does not use it
    const uint64_t scene = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(match_ + kMatchScene), 0);
    CallFromPesFrame(s_, pes_fn_140A6CBD0, scene + kSceneSpot, AddressOf(velocity_));  // nor this
  }
  const Spot& BallAfterSeconds(float seconds) {
    const uint32_t frames = CallFromPesFrame<uint32_t>(s_, pes_fn_140A6CF90, ball_, seconds);
    return At<Spot>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, frames));
  }
  float BallFlightBearing() {
    CallFromPesFrame(s_, pes_fn_140A57800, ball_);
    const uint64_t flight = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, ball_, AddressOf(velocity_), 0);
    // PES has the answer written over the slot of the eighth argument, whose pointer it has already read.
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_14046F230, flight, entry_ + 0x40));
  }
  float WayOutOfHisEnd() {
    const uint8_t end = End();
    CallFromPesFrame(s_, pes_fn_140A71440, Analysis(), uint32_t(end));
    return CallFromPesFrame<float>(s_, pes_fn_140A71520, Analysis(), uint32_t(end));
  }
  // The frames the other side needs to the ball.
  float TheirFrames() const { return At<float>(Analysis() + (side_ ? 0 : 88) + kAnalysisReach + 4); }
  float MyFrames() { return CallFromPesFrame<float>(s_, pes_fn_14044E020, Analysis() + kAnalysisReach, me_); }
  bool IsCommitted() {
    const uint64_t action = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), me_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E450, int32_t(At<int8_t>(action + kActionMotion)));
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(match_ + kMatchAnalysis); }
  uint8_t End() { return At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamEnd); }

  PesState& s_;
  const uint64_t entry_, out_, touches_, second_, frames_, turn_, facing_, match_;
  const uint32_t me_, side_;
  uint64_t ball_ = 0, then_ = 0, field_ = 0;
  float spot_[4] = {}, velocity_[4] = {};
};

void HasHeToDealWithIt(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, entry);
  const Spot& spot = At<Spot>(At<uint64_t>(entry + 0x30));
  const float seconds = At<float>(entry + 0x38);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::ball_to_deal_with::MustHe(he, {}, spot, seconds);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140583EB0, HasHeToDealWithIt, 1, {s.gpr[RCX], 1}, {s.gpr[R8], 1})
