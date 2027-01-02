// Between PES's match and rule.hpp: (the teams and side, the asker, a record with a switch at +0x7C) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A4C720(PesState& s);
void pes_fn_140A4DB20(PesState& s);
void pes_fn_140A4FEA0(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xA8;
constexpr uint64_t kWhoSide = 0x10, kAskerState = 0x10, kRecordSwitch = 0x7C, kTeamsAnalysis = 0x18, kTeamEnd = 0x254;
constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisLines = 0x40, kAnalysisSecondLines = 0x3C, kAnalysisLineBytes = 20;

class Side {
 public:
  Side(PesState& s, uint64_t who, uint64_t asker, uint64_t record) : s_(s), who_(who), asker_(asker), record_(record) {}

  bool IsAsked() const { return At<uint8_t>(record_ + kRecordSwitch) != 0; }
  int State() const { return At<int32_t>(asker_ + kAskerState); }
  void Look() {
    analysis_ = At<uint64_t>(At<uint64_t>(who_) + kTeamsAnalysis);
    side_ = At<int32_t>(who_ + kWhoSide);
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), uint32_t(side_));
    end_ = At<int8_t>(team + kTeamEnd);
    line_ = LineAt(kAnalysisLines);
  }
  float End() const { return float(end_); }
  float Line() const { return line_; }
  float SecondLine() const { return LineAt(kAnalysisSecondLines); }
  float BallX() const { return At<float>(analysis_ + kAnalysisBall); }
  bool LineAllows(float line, float slack) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, BallX(), uint8_t(end_), slack);
  }
  // How many of the side are free from the ball towards its goal.
  uint8_t Free(float metres, float way_deg) {
    float goalward[2] = {};
    CallFromPesFrame(s_, pes_fn_140A4DB20, AddressOf(goalward), uint32_t(uint8_t(end_)));
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A4FEA0, At<uint64_t>(who_), uint32_t(side_), analysis_ + kAnalysisBall, goalward[0],
                                     way_deg, metres, 0.f, uint8_t(0));
  }
  float FieldAt18() const { return FieldAt(0x18); }

 private:
  float LineAt(uint64_t first) const { return At<float>(analysis_ + uint64_t(int64_t(side_) * int64_t(kAnalysisLineBytes)) + first); }

  PesState& s_;
  const uint64_t who_, asker_, record_;
  uint64_t analysis_ = 0;
  int32_t side_ = 0;
  int8_t end_ = 0;
  float line_ = 0;
};

void IsItSo(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX], s.gpr[RDX], s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::ball_against_the_lines::Is(side, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(1406309A0, IsItSo, 1)
