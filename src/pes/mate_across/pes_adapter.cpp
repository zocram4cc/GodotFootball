// 0x1405AB180 as PES calls it: (match AI, man, asked with, spot, and on the stack: a mask of the team). Only this file reads PES.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "mate.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140596C30)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace across = pes::mate_across;
enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R9 = 9 };

constexpr uint64_t kTeamOrders = 0xA2A0, kTeamRankOfMen = 0xC112, kTeamRanked = 0xC064, kMainMatch = 0x270, kMatchOnPitch = 0x1748;

class Ask final : public across::Asks {
 public:
  Ask(PesState& s, uint64_t match_ai, int man, uint64_t spot) : s_(s), match_ai_(match_ai), man_(man), spot_(spot) {
    side_ = man >= 11 && man < 22;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    match_ = At<uint64_t>(Main() + kMainMatch);
  }
  bool IsAMate(int number) override {
    const int m = side_ * 11 + number;
    return (uint32_t(m) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + m) != 0) && m != man_;
  }
  int Order(int number) override { return At<int32_t>(team_ + kTeamOrders + 4 * number); }
  float Ranked(int number) override {
    const int m = side_ * 11 + number;
    const int64_t entry = int64_t(m >= 11 ? 11 : 0) + At<uint8_t>(team_ + kTeamRankOfMen + m);
    return At<float>(team_ + kTeamRanked + 8 * entry);
  }
  float TargetZ(int number) override {
    float out[4] = {};
    CallFromPesFrame(s_, pes_fn_140596C30, AddressOf(out), match_ai_, side_ * 11 + number);
    return out[2];
  }
  float SpotZ() override { return At<float>(spot_ + 8); }

 private:
  PesState& s_;
  const uint64_t match_ai_;
  const int man_;
  const uint64_t spot_;
  uint64_t team_ = 0, match_ = 0;
  int side_ = 0;
};

// al, set on the way out: what the function asks along the way writes RAX.
struct AnswerOnReturn {
  PesState& s;
  uint64_t value = 0;
  ~AnswerOnReturn() { s.gpr[RAX] = value; }
};

void MateAcross(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX], spot = s.gpr[R9], mask = At<uint64_t>(s.gpr[RSP] + 0x28);
  const int man = int(uint32_t(s.gpr[RDX]));
  const float asked_with = s.x_f32(2);
  const across::Numbers numbers;
  AnswerOnReturn answered{s};
  const pes::StackRoom room(s, 0xa8);
  if (numbers.least_asked > asked_with) return;
  Ask ask(s, match_ai, man, spot);
  const int number = across::MateGoingThere(ask, asked_with, numbers);
  if (number < 0) return;
  At<uint32_t>(mask) |= 1u << number;
  answered.value = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AB180, MateAcross, 1, {pes::At<uint64_t>(s.gpr[RSP] + 0x28), 4})
