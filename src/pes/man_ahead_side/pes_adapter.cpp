// 0x140618E40 as PES calls it: (context, man, answer). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "side.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A62850) X(140439EF0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::runs::Context;
using pes::shape::Main;
namespace ahead = pes::man_ahead_side;
enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kTeamHeading = 0x250, kTeamByte288 = 0x288, kTeamByteStride = 64, kTeamOrders = 0xA2A0, kAnalysisOfMatchAi = 0x18,
                   kAnalysisBall = 0x2482C, kBodyPlace = 0x55C;

class Ask final : public ahead::Asks {
 public:
  Ask(PesState& s, const Context& c, uint32_t man, uint64_t answer)
      : s_(s), c_(c), man_(man), answer_(answer), number_(man <= 21 ? man % 11 : 0) {}
  int Order() override { return At<int32_t>(Team() + kTeamOrders + 4 * number_); }
  int Byte288() override { return At<uint8_t>(Team() + kTeamByte288 + kTeamByteStride * number_); }
  float MyZ() override {
    if (!mine_) {
      analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
      mine_ = Body(man_) + kBodyPlace;
    }
    return At<float>(mine_ + 8);
  }
  bool ThereIsTheMan() override {
    other_ = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62850, c_.match_ai, man_);
    return other_ <= 21;
  }
  float OffTheHeading_deg() override {
    his_ = Body(other_) + kBodyPlace;
    const float heading = At<float>(Team() + kTeamHeading);
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439EF0, mine_, his_);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading, bearing);
  }
  float HisZ() override { return At<float>(his_ + 8); }
  float BallZ() override { return At<float>(analysis_ + kAnalysisBall + 8); }
  void Answer(int value) override { At<int32_t>(answer_) = value; }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side); }
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const Context& c_;
  const uint32_t man_;
  const uint64_t answer_;
  const uint32_t number_;
  uint64_t analysis_ = 0, mine_ = 0, his_ = 0;
  uint32_t other_ = 0;
};

void WhichSide(PesState& s) {
  const pes::StackRoom room(s, 0x38);
  Ask ask(s, At<Context>(s.gpr[RCX]), uint32_t(s.gpr[RDX]), s.gpr[R8]);
  const ahead::Numbers numbers;
  ahead::AnswerWhichSide(ask, numbers);
}

}  // namespace

PES_REPLACE(140618E40, WhichSide, {s.gpr[R8], 4})
