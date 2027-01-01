// 0x140528070 as PES calls it: (caller, context, _, man). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "excused.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A48A30) X(140A40FD0) X(140A627E0) X(140A48910) X(141E532D0) X(140A48A10) X(140A6C6D0) X(141E5D4C0) X(140A53F90)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace excused = pes::man_excused;
enum { RAX = 0, RCX = 1, RDX = 2, R9 = 9 };

// The context: +0 the match AI, +8 the table owner, +0x10 the side.
constexpr uint64_t kCtxMatchAi = 0x00, kCtxTables = 0x08, kCtxSide = 0x10, kCallerWords = 0x84;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisMan = 0x2483C, kAnalysisBall = 0x2482C, kAnalysisTheirLine = 0x44,
                   kAnalysisLineBytes = 0x14, kMainMatch = 0x270, kMatchOnPitch = 0x1748, kMatchValue = 0x116C, kMatchMan = 0x173C,
                   kMatchOtherMan = 0x1740, kTeamForward = 0x254, kTeamRolesNow = 0x4C00, kRecordAction = 0x01, kRecord1A = 0x1A,
                   kRecord22 = 0x22, kBodyPlace = 0x55C;

class Ask final : public excused::Asks {
 public:
  Ask(PesState& s, uint64_t caller, uint64_t ctx, int man) : s_(s), caller_(caller), ctx_(ctx), man_(man) {
    match_ai_ = At<uint64_t>(ctx + kCtxMatchAi);
    side_ = At<int32_t>(ctx + kCtxSide);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    analysis_ = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    number_ = uint32_t(man) <= 21 ? man % 11 : 0;
  }
  bool IsTheTeamsMan() override { return CallFromPesFrame<int>(s_, pes_fn_140A40FD0, team_) == man_; }
  int CallersWord() override { return At<int32_t>(caller_ + kCallerWords + 4 * number_); }
  bool IsOnThePitch() override {
    match_ = At<uint64_t>(Main() + kMainMatch);
    return uint32_t(man_) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man_) != 0;
  }
  int MatchValue() override { return At<int32_t>(match_ + kMatchValue); }
  bool IsSomebodyNow() override {
    return CallFromPesFrame<int>(s_, pes_fn_140A627E0, match_ai_, 0) == man_ || At<int32_t>(analysis_ + kAnalysisMan) == man_ ||
           At<int32_t>(match_ + kMatchMan) == man_ || At<int32_t>(match_ + kMatchOtherMan) == man_;
  }
  int Action() override { return At<int8_t>(Record() + kRecordAction); }
  int Frames1A() override { return At<uint16_t>(record_ + kRecord1A); }
  int Frames22() override { return At<uint16_t>(record_ + kRecord22); }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float XAhead(float step, int table, float seconds) override {
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    float out[4] = {};
    const float piece = step / FramesASecond();
    CallFromPesFrame(s_, pes_fn_140A6C6D0, body, AddressOf(out), piece);
    CallFromPesFrame(s_, pes_fn_141E5D4C0, At<uint64_t>(ctx_ + kCtxTables), table);
    const float frames = float(int64_t(FramesASecond() * seconds + 0.5f));
    return out[0] * frames + At<float>(body + kBodyPlace);
  }
  int RoleOfTheirSameNumber() override {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), Other());
    return At<int32_t>(team + kTeamRolesNow + 4 * number_);
  }
  int AnswerOf53F90() override {
    int32_t who = 255;
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A53F90, match_ai_, AddressOf(who));
  }
  float Forward() override { return float(At<int8_t>(team_ + kTeamForward)); }
  float TheirLine() override { return At<float>(analysis_ + kAnalysisTheirLine + kAnalysisLineBytes * Other()); }
  float BallX() override { return At<float>(At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kAnalysisBall); }

 private:
  int Other() const { return uint32_t(side_) <= 1 ? side_ == 0 : 0; }
  uint64_t Record() {
    record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), man_);
    return record_;
  }

  PesState& s_;
  const uint64_t caller_, ctx_;
  const int man_;
  uint64_t match_ai_ = 0, team_ = 0, analysis_ = 0, match_ = 0, record_ = 0;
  int side_ = 0, number_ = 0;
};

void Excused(PesState& s) {
  const pes::StackRoom room(s, 0x88);
  Ask ask(s, s.gpr[RCX], s.gpr[RDX], int(uint32_t(s.gpr[R9])));
  const excused::Numbers numbers;
  s.gpr[RAX] = excused::IsExcused(ask, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(140528070, Excused, 1)
