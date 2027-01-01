// 0x14212C670 as PES calls it: (_, answer, context). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "at_man.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A62FE0) X(140A48A30) X(140A489F0) X(140A48A10) X(140A48910) X(14063E960) X(140699710) X(1406997A0) X(140A6E150)        \
  X(140477130) X(140A3BFC0) X(140A3E8A0) X(1408C7290) X(1408C8F50) X(1408C9CF0) X(1408CA920) X(140A6E580) X(140A6E4B0)        \
  X(140A8F860) X(141E532D0) X(140A3C050) X(140A6BD60) X(1408C9DF0) X(142119D70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::Main;
namespace feint = pes::feint_at_man;
enum { RAX = 0, RDX = 2, R8 = 8 };

// The context: +0 the man's numbers {man, _, side}, +8 the match AI, +0x20 and +0x28 two objects of the move.
constexpr uint64_t kCtxWho = 0x00, kCtxMatchAi = 0x08, kCtxAllow = 0x20, kCtxMove = 0x28, kAllowByte = 0x6C, kMoveTimer = 2508;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kMainDraw = 0x360, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0,
                   kTeamForward = 0x254, kTeamBytes = 0xB6E8, kBodyPlace = 0x55C, kPitchFar = 0x18, kPitchLine1C = 0x1C, kPadWord14 = 0x14,
                   kMatchMode = 0x1168, kAnalysisNearestOpponent = 0x22E4C, kAroundBytes = 200, kSideBytes = 88,
                   kRecordMove = 0x64, kRecordFrames = 0x1A, kRecordBits = 0x08, kSideBlockBytes = 0x59650;

class Ask final : public feint::Asks {
 public:
  Ask(PesState& s, uint64_t ctx) : s_(s), ctx_(ctx) {
    who_ = At<uint64_t>(ctx + kCtxWho);
    match_ai_ = At<uint64_t>(ctx + kCtxMatchAi);
    style_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62FE0, match_ai_, At<int32_t>(who_));
    match_ = At<uint64_t>(Main() + kMainMatch);
    pitch_ = At<uint64_t>(Main() + kMainPitch);
    analysis_ = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    events_ = At<uint64_t>(match_ai_ + kEventsOfMatchAi);
    draw_ = At<uint64_t>(Main() + kMainDraw);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<int32_t>(who_ + 8));
    pad_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), At<int32_t>(who_));
    body_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), At<int32_t>(who_));
    record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), At<int32_t>(who_));
    forward_ = At<uint8_t>(team_ + kTeamForward);
  }

  bool IsAllowed() override { return At<uint8_t>(At<uint64_t>(ctx_ + kCtxAllow) + kAllowByte) != 0; }
  bool AnswersKind21() override { return CallFromPesFrame<bool>(s_, pes_fn_14063E960, match_ai_, At<int32_t>(who_), 21); }
  bool IsInTheZone() override {
    if (float(int8_t(forward_)) * At<float>(body_ + kBodyPlace) <= At<float>(pitch_ + kPitchFar)) return false;
    const float z = At<float>(body_ + kBodyPlace + 8);
    return !(At<float>(pitch_ + kPitchLine1C) <= (z < 0.0f ? -z : z));
  }
  void OutOfTheZone() override {
    if (CallFromPesFrame<bool>(s_, pes_fn_140699710, At<uint64_t>(ctx_ + kCtxMove) + kMoveTimer))
      CallFromPesFrame(s_, pes_fn_1406997A0, At<uint64_t>(ctx_ + kCtxMove) + kMoveTimer);
  }
  bool MyByteAnswers() override { return CallFromPesFrame<bool>(s_, pes_fn_140A6E150, int(At<int8_t>(record_ + 1))); }
  float OfMyBody() override { return CallFromPesFrame<float>(s_, pes_fn_140477130, body_); }
  bool PadWord14IsZero() override { return At<int32_t>(pad_ + kPadWord14) == 0; }
  bool TeamByteIsClear(int i) override { return At<uint8_t>(team_ + kTeamBytes + i) == 0; }
  uint8_t OfTheMatch() override {
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A3BFC0, At<uint64_t>(Main() + kMainMatch), At<int32_t>(who_ + 8));
  }
  bool RatingsAllow() override {
    event_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E8A0, events_);
    rating_ = CallFromPesFrame<uint64_t>(s_, pes_fn_1408C7290, event_, style_);
    const uint32_t first = CallFromPesFrame<uint32_t>(s_, pes_fn_1408C8F50, rating_, 60, 5);
    const uint32_t second = CallFromPesFrame<uint32_t>(s_, pes_fn_1408C8F50, rating_, 59, 5);
    return first >= second;
  }
  bool NothingAgainst() override {
    const uint64_t entry = CallFromPesFrame<uint64_t>(s_, pes_fn_1408C9CF0, rating_, uint32_t(style_ >> 32));
    return CallFromPesFrame<uint32_t>(s_, pes_fn_1408CA920, entry, 57, 5) == 0;
  }
  bool NearestOpponent(int& man, float& distance) override {
    const int side = At<int32_t>(who_ + 8);
    const int other = uint32_t(side) <= 1 ? side == 0 : 0;
    const int64_t me = At<int32_t>(who_);
    const uint64_t entry = analysis_ + kAnalysisNearestOpponent + (me < 22 ? me * int64_t(kAroundBytes) : 0) + kSideBytes * other;
    man = At<int32_t>(entry);
    if (uint32_t(man) > 21) return false;
    his_record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man);
    distance = At<float>(entry + 4);
    return true;
  }
  bool OpponentStandsToBeBeaten() override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E580, int(At<int8_t>(his_record_ + 1))) ||
           CallFromPesFrame<bool>(s_, pes_fn_140A6E4B0, int(At<int8_t>(his_record_ + 1)));
  }
  float FromHisMove() override { return CallFromPesFrame<float>(s_, pes_fn_140A8F860, his_record_ + kRecordMove, body_ + kBodyPlace); }
  uint16_t HisRecordFrames() override { return At<uint16_t>(his_record_ + kRecordFrames); }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  bool HisRecordBit15() override { return (At<uint32_t>(his_record_ + kRecordBits) >> 15) & 1; }
  int Mode() override { return At<int32_t>(match_ + kMatchMode); }
  int Time() override {
    const uint64_t clock = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3C050, match_ + kMatchMode);
    return CallFromPesFrame<int>(s_, pes_fn_140A6BD60, clock);
  }
  bool MySideIsNotAhead() override {
    const uint8_t mine = CallFromPesFrame<uint8_t>(s_, pes_fn_1408C9DF0, event_ + kSideBlockBytes * int64_t(At<int32_t>(who_ + 8)), 5);
    const uint8_t other = CallFromPesFrame<uint8_t>(s_, pes_fn_1408C9DF0, event_ + kSideBlockBytes, 5);
    return mine <= other;
  }
  float Draw() override { return float(At<uint8_t>(draw_ + 4)); }

 private:
  PesState& s_;
  const uint64_t ctx_;
  uint64_t who_ = 0, match_ai_ = 0, style_ = 0, match_ = 0, pitch_ = 0, analysis_ = 0, events_ = 0, draw_ = 0, team_ = 0, pad_ = 0, body_ = 0,
           record_ = 0, event_ = 0, rating_ = 0, his_record_ = 0;
  uint8_t forward_ = 0;
};

// al, set on the way out: what the function asks along the way writes RAX.
struct AnswerOnReturn {
  PesState& s;
  uint64_t value = 0;
  ~AnswerOnReturn() { s.gpr[RAX] = value; }
};

void AtTheMan(PesState& s) {
  const pes::StackRoom room(s, 0xa8);
  const uint64_t answer = s.gpr[RDX];
  Ask ask(s, s.gpr[R8]);
  const feint::Numbers numbers;
  int opponent = 0;
  AnswerOnReturn answered{s};
  if (!feint::TriesTheMove(ask, opponent, numbers)) return;
  At<int32_t>(answer) = numbers.answer_kind;
  CallFromPesFrame(s, pes_fn_142119D70, answer + 8);
  At<int32_t>(answer + 8) = opponent;
  answered.value = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(14212C670, AtTheMan, 1, {s.gpr[RDX], 4}, {s.gpr[RDX] + 8, 4})
