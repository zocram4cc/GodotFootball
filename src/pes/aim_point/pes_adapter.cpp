// 0x1409F2990 as PES calls it: (context, input, order, body). The context holds the man's number at +4 and the match AI at +0x38.
#include <cstddef>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "aim.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A48910) X(140A48A30) X(140A48A10) X(140A6E3F0) X(140A8F7C0) X(140A6CF70) X(1409F4B30) X(140A57800) X(140439EF0)        \
  X(14043A0A0) X(140A92950) X(140470EB0) X(1404AB8E0) X(140439E50) X(140A6E050) X(1408BBF20) X(14043C430) X(141E532E0)        \
  X(140A75740) X(140A627E0) X(140A76240) X(141E532D0) X(140A6C6D0) X(140A92D40) X(1409F2820) X(140A6E1E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace aim = pes::aim_point;
enum { RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

static_assert(offsetof(aim::Order, aim) == 0x14 && offsetof(aim::Order, mark) == 0x20 && offsetof(aim::Order, aim_too) == 0x2C &&
              offsetof(aim::Order, way) == 0x50 && offsetof(aim::Order, situation) == 0x58);

constexpr uint64_t kCtxMan = 0x04, kCtxMatchAi = 0x38, kInput10EC = 0x10EC, kInput874 = 0x874, kInput878 = 0x878, kInputAngle = 0x1974;
constexpr uint64_t kMainBall = 0x40, kMainMatch = 0x270, kMainPitch = 0x2AA8, kMatchByte11B0 = 0x11B0, kMatchSpot = 0x155C,
                   kMatchMode = 0x1775, kTeamNamedMan = 0x78, kTeamForward = 0x254, kTeamByte255 = 0x255, kTeamPartner = 0x558,
                   kTeamRolesNow = 0x4C00, kRecordByte = 0x01, kRecordBits = 0x08, kBodyFacing = 0x554, kBodyPlace = 0x55C,
                   kBodyAction = 0x5D0, kBodySecondPlace = 0x5EC, kOrder5E4 = 0x5E4;

class Ask final : public aim::Asks {
 public:
  Ask(PesState& s, uint64_t ctx, uint64_t input, uint64_t order, uint64_t body)
      : s_(s), ctx_(ctx), input_(input), order_(order), body_(body), man_at_(ctx + kCtxMan) {
    match_ = At<uint64_t>(Main() + kMainMatch);
    pitch_ = At<uint64_t>(Main() + kMainPitch);
    ball_object_ = At<uint64_t>(Main() + kMainBall);
    record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), Man());
    side_ = Man() >= 11 && Man() < 22;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
  }

  int Man() override { return At<int32_t>(man_at_); }
  int MatchWord(aim::Match field) override { return At<int32_t>(match_ + uint32_t(field)); }
  int MatchByte11B0() override { return At<uint8_t>(match_ + kMatchByte11B0); }
  int Mode() override { return At<uint8_t>(match_ + kMatchMode); }
  aim::Point Spot() override { return At<aim::Point>(match_ + kMatchSpot); }
  float Forward() override { return float(At<int8_t>(team_ + kTeamForward)); }
  float PitchX0() override { return At<float>(pitch_); }
  aim::Point Mine() override { return At<aim::Point>(body_ + kBodyPlace); }
  aim::Point SecondPlace() override { return At<aim::Point>(body_ + kBodySecondPlace); }
  float Facing() override { return At<float>(body_ + kBodyFacing); }
  int BodyAction() override { return At<int32_t>(body_ + kBodyAction); }
  bool ByteAnswers3F0() override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E3F0, int(At<int8_t>(record_ + kRecordByte))); }
  int RecordByte() override { return At<uint8_t>(record_ + kRecordByte); }
  bool RecordBit0() override { return (At<uint8_t>(record_ + kRecordBits) & 1) != 0; }
  int KeepersNumber() override {
    for (int number = 0; number < 11; ++number)
      if (At<int32_t>(team_ + kTeamRolesNow + 4 * number) == 0) return number;
    return 255;
  }
  bool TeamByte255() override { return At<uint8_t>(team_ + kTeamByte255) != 0; }
  aim::Point BallAhead(int frames) override { return At<aim::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_object_, frames)); }
  aim::Point Ball() override { return At<aim::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall))); }
  bool AnswersF4B30() override { return CallFromPesFrame<bool>(s_, pes_fn_1409F4B30, ctx_); }
  int PartnersMan(int number) override { return At<int32_t>(team_ + kTeamPartner + 4 * number); }
  aim::Point PlaceOf(int man) override { return At<aim::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBodyPlace); }
  float Bearing(const aim::Point& from, const aim::Point& to) override {
    return CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to));
  }
  float BearingOf(const aim::Point& from, const aim::Point& to) override {
    float out[4] = {};
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140439E50, AddressOf(out), AddressOf(from), AddressOf(to)));
  }
  float Difference(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }
  float Toward(float from, float to, float by) override { return CallFromPesFrame<float>(s_, pes_fn_140A92950, from, to, by); }
  void Along(aim::Point& point, float angle, float metres) override {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(angle), metres);
  }
  void Along2(aim::Point& point, float angle, float metres) override { CallFromPesFrame(s_, pes_fn_140470EB0, AddressOf(point), angle, metres); }
  float Direction() override {
    float out[4] = {};
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_1404AB8E0, body_, AddressOf(out)));
  }
  bool InputNamesADirection(float& angle) override {
    const int32_t named = At<int32_t>(input_ + kInput10EC);
    const bool says = (named != 0 && CallFromPesFrame<bool>(s_, pes_fn_140A6E050, named)) ||
                      (At<int32_t>(input_ + kInput878) != 0 && At<int32_t>(input_ + kInput874) == 102);
    if (says) angle = At<float>(input_ + kInputAngle);
    return says;
  }
  int Awaited() override { return CallFromPesFrame<int>(s_, pes_fn_1408BBF20, At<uint64_t>(ctx_ + kCtxMatchAi)); }
  aim::Point Predicted(int man, float pace) override {
    const uint64_t his = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man);
    const float speed = CallFromPesFrame<float>(s_, pes_fn_14043C430, pace);
    const uint32_t frames = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0);
    aim::Point out{};
    CallFromPesFrame(s_, pes_fn_140A75740, his, AddressOf(out), frames, his + kBodyPlace, speed, 1);
    return out;
  }
  float OffsetBytes5E4() override { return At<float>(order_ + kOrder5E4); }
  int ManOnTheBall() override { return CallFromPesFrame<int>(s_, pes_fn_140A627E0, At<uint64_t>(ctx_ + kCtxMatchAi), 0); }
  int NamedManOfTheOtherSide() override {
    const int man = Man();
    const int other = man >= 11 ? man >= 22 : 1;
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), other) + kTeamNamedMan);
  }
  aim::Point OwnTarget() override { return At<aim::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, body_)); }
  aim::Point Step(float piece) override {
    float out[4] = {};
    return At<aim::Point>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, body_, AddressOf(out), piece));
  }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float Atan(float x, float z) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, x, z); }
  float TurnOf2820() override { return CallFromPesFrame<float>(s_, pes_fn_1409F2820, At<uint64_t>(ctx_ + kCtxMatchAi), man_at_); }
  bool ActionAnswers1E0(int action) override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E1E0, action); }

 private:
  PesState& s_;
  const uint64_t ctx_, input_, order_, body_, man_at_;
  uint64_t match_ = 0, pitch_ = 0, ball_object_ = 0, record_ = 0, team_ = 0;
  int side_ = 0;
};

void AimTheAction(PesState& s) {
  const pes::StackRoom room(s, 0x108);
  const uint64_t order = s.gpr[R8];
  Ask ask(s, s.gpr[RCX], s.gpr[RDX], order, s.gpr[R9]);
  const aim::Numbers numbers;
  aim::Aim(ask, At<aim::Order>(order), numbers);
}

}  // namespace

PES_REPLACE(1409F2990, AimTheAction, {s.gpr[R8] + 0x04, 4}, {s.gpr[R8] + 0x14, 0x24}, {s.gpr[R8] + 0x50, 8})
