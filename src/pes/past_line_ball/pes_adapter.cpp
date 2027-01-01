// 0x14058EC10 as PES calls it: (frame out, word out, context, flag). The context holds the man at +4, the match AI at +0x38.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../types.hpp"
#include "reach.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A3E190) X(140A4DCC0) X(140A48A10) X(1406B3C50) X(140581B70) X(1405082A0) X(140508280) X(140A6CF70) X(1406B4580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace late = pes::past_line_ball;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kCtxMan = 0x04, kCtxMatchAi = 0x38, kCtxMoves = 0x40, kEventsOfMatchAi = 0xE0, kEventSide = 0x04, kMainBall = 0x40,
                   kMainPitch = 0x2AA8, kPitchEnd = 0x18, kPitchZ1C = 0x1C, kBodyPlace = 0x55C, kBodyFacing = 0x554, kBodyStep = 0x574;
// The request 0x1406B4580 takes, and its answer.
constexpr uint64_t kRequestBall = 0x44, kRequestPlace = 0x50, kRequestStep = 0x5C, kRequestFacing = 0x68, kRequestZero = 0x6C,
                   kRequestFrame = 0x6E, kAnswerWord = 0x18, kAnswerValue = 0x4C;

class Ask final : public late::Asks {
 public:
  Ask(PesState& s, uint64_t ctx, uint64_t flag) : s_(s), ctx_(ctx), flag_(flag) {
    match_ai_ = At<uint64_t>(ctx + kCtxMatchAi);
    const int32_t man = At<int32_t>(ctx + kCtxMan);
    side_ = man >= 11 && man < 22;
  }
  bool MayAsk() override {
    if (At<uint8_t>(flag_) == 0) return true;
    const uint64_t event = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(match_ai_ + kEventsOfMatchAi), 0);
    return At<int32_t>(event + kEventSide) == side_;
  }
  float OtherSideNear() override {
    const int other = uint32_t(side_) < 2 ? side_ ^ 1 : 0;
    return CallFromPesFrame<float>(s_, pes_fn_140A4DCC0, match_ai_, other, At<int32_t>(ctx_ + kCtxMan));
  }
  void Prepare() override {
    body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), At<int32_t>(ctx_ + kCtxMan));
    CallFromPesFrame(s_, pes_fn_1406B3C50, AddressOf(result_));
    CallFromPesFrame(s_, pes_fn_140581B70, AddressOf(request_));
    Request<pes::Vec3>(kRequestPlace) = At<pes::Vec3>(body_ + kBodyPlace);
    Request<float>(kRequestFacing) = At<float>(body_ + kBodyFacing);
    Request<pes::Vec3>(kRequestStep) = At<pes::Vec3>(body_ + kBodyStep);
    Request<uint16_t>(kRequestZero) = 0;
    ball_ = At<uint64_t>(Main() + kMainBall);
    pitch_ = At<uint64_t>(Main() + kMainPitch);
  }
  int FirstFrame() override { return CallFromPesFrame<uint8_t>(s_, pes_fn_1405082A0); }
  int EndFrame() override { return CallFromPesFrame<uint8_t>(s_, pes_fn_140508280); }
  void ReadBall(int frame, float& x, float& z) override {
    at_ = At<pes::Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, frame));
    x = at_.x;
    z = at_.z;
  }
  float PitchEnd() override { return At<float>(pitch_ + kPitchEnd); }
  float PitchZ1C() override { return At<float>(pitch_ + kPitchZ1C); }
  float PitchFirst() override { return At<float>(pitch_); }
  late::Try TryAt(int frame, int action) override {
    Request<pes::Vec3>(kRequestBall) = at_;
    Request<uint16_t>(kRequestFrame) = uint16_t(frame);
    const bool taken = CallFromPesFrame<bool>(s_, pes_fn_1406B4580, At<uint64_t>(ctx_ + kCtxMoves), action, body_, AddressOf(request_), AddressOf(result_));
    return {taken, Result<int32_t>(0), Result<int32_t>(4), Result<float>(kAnswerValue), Result<uint16_t>(kAnswerWord)};
  }

 private:
  template <class T>
  T& Request(uint64_t offset) { return At<T>(AddressOf(request_) + offset); }
  template <class T>
  T Result(uint64_t offset) const { return At<T>(AddressOf(result_) + offset); }

  PesState& s_;
  const uint64_t ctx_, flag_;
  uint64_t match_ai_ = 0, body_ = 0, ball_ = 0, pitch_ = 0;
  int side_ = 0;
  pes::Vec3 at_{};
  alignas(16) uint8_t result_[0x70] = {};
  alignas(16) uint8_t request_[0x150] = {};
};

void PastTheLine(PesState& s) {
  const pes::StackRoom room(s, 0x268);
  const uint64_t frame_out = s.gpr[RCX], word_out = s.gpr[RDX];
  Ask ask(s, s.gpr[R8], s.gpr[R9]);
  At<int32_t>(frame_out) = -1;
  const late::Numbers numbers;
  const late::Answer answer = late::FirstFrameHeCanTake(ask, numbers);
  if (answer.writes_frame) At<int32_t>(frame_out) = answer.frame;
  if (answer.found) At<uint16_t>(word_out) = answer.word;
  s.gpr[RAX] = answer.found;
}

}  // namespace

PES_REPLACE_ANSWERS(14058EC10, PastTheLine, 1, {s.gpr[RCX], 4}, {s.gpr[RDX], 2})
