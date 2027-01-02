// Between PES's match and take.hpp. 0x140630BA0 is (what holds the match's AI and the side, spots, holders, man, which spot) -> yes or no.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "take.hpp"

void pes_fn_1406405C0(PesState& s);

namespace {

using pes::At;
using pes::take_spot::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kAskerTeams = 0x00, kAskerSide = 0x10, kSpots = 0x1C, kSpotBytes = 12, kHolders = 0x14, kFifth = 0x28;
constexpr uint64_t kBusy = 0x87D0, kAsksFirst = 0x8769, kTeamPart = 0xC48, kBoxLine = 0x18, kBoxHalfWidth = 0x1C;
constexpr uint64_t kFrame = 0x58;  // PES's own room below its caller

class Asked : public pes::take_spot::Match {
 public:
  Asked(PesState& s, uint64_t asker, uint64_t spots, uint64_t holders)
      : s_(s), teams_(At<uint64_t>(asker + kAskerTeams)), spots_(spots), holders_(holders),
        team_(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, pes::touch::Main(), At<int32_t>(asker + kAskerSide))) {}

  bool IsBusy(uint32_t number) override { return At<int32_t>(team_ + kBusy + 8 * uint64_t(number)) != 0; }
  bool TeamAsksFirst() override { return At<uint8_t>(team_ + kAsksFirst) > 3; }
  bool Check6405C0(uint32_t man) override {
    return pes::CallFromPesFrame<bool>(s_, pes_fn_1406405C0, teams_, team_ + kTeamPart, man, uint8_t{1});
  }
  float BoxLine() override { return At<float>(Field() + kBoxLine); }
  float BoxHalfWidth() override { return At<float>(Field() + kBoxHalfWidth); }
  float Forward() override { return At<int8_t>(team_ + pes::touch::kTeamForward); }
  Vec3 Ball() override { return At<Vec3>(At<uint64_t>(teams_ + pes::touch::kTeamsAnalysis) + pes::touch::kAnalysisBall); }
  Vec3 Spot(int32_t index) override { return At<Vec3>(spots_ + kSpots + kSpotBytes * int64_t(index)); }
  uint32_t HolderOf(int32_t index) override { return At<uint32_t>(holders_ + kHolders + 4 * int64_t(index)); }

 private:
  static uint64_t Field() { return At<uint64_t>(pes::touch::Main() + pes::touch::kMainField); }

  PesState& s_;
  const uint64_t teams_, spots_, holders_, team_;
};

void Run(PesState& s) {
  const uint64_t asker = s.gpr[RCX], spots = s.gpr[RDX], holders = s.gpr[R8], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[R9]);
  const int32_t index = At<int32_t>(entry + kFifth);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, asker, spots, holders);
  const bool yes = pes::take_spot::MayTakeSpot(match, man, index);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(140630BA0, Run, 1)
