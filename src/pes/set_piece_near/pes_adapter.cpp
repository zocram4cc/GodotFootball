// Between PES's match and near.hpp: does a man take part in the marking at a stopped ball (0x14052C4E0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "near.hpp"

#define PES_FUNCTIONS(X) X(140A64260) X(14052A350) X(140A48A30) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x48;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kRecordTeams = 0x00, kRecordSide = 0x10, kTeamDirection = 0x254, kMotionAt = 0x55C, kFieldBoxLine = 0x18;
constexpr uint64_t kAnalysisRank = 0x247BE, kAnalysisSorted = 0x24710, kMatchState = 0x116C, kMatchStop = 0x1554, kMatchSpot = 0x155C;

class Man {
 public:
  Man(PesState& s, uint64_t record, int32_t man) : s_(s), record_(record), man_(man) {}
  void Look() {
    match_ = At<uint64_t>(Main() + kMainMatch);
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<int32_t>(record_ + kRecordSide));
    sign_ = At<int8_t>(team + kTeamDirection);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), uint32_t(man_));
  }
  float Sign() const { return float(sign_); }
  float Up() const { return At<float>(motion_ + kMotionAt); }
  float SpotUp() const { return At<float>(match_ + kMatchSpot); }
  float BoxLine() const { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxLine); }

 private:
  PesState& s_;
  const uint64_t record_;
  const int32_t man_;
  uint64_t match_ = 0, motion_ = 0;
  int8_t sign_ = 0;
};

// (the record, the man, the other) -> whether
void TakesPart(PesState& s) {
  const pes::set_piece_near::Numbers& n = pes::set_piece_near::kPes;
  const uint64_t entry = s.gpr[RSP], record = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  const uint32_t other = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  bool takes = false;
  const int stop = At<int32_t>(match + kMatchStop);
  if (At<int32_t>(match + kMatchState) == n.match_state && uint32_t(stop - 2) <= 3 &&
      CallFromPesFrame<bool>(s, pes_fn_140A64260, At<uint64_t>(record + kRecordTeams), uint32_t(man)) &&
      !CallFromPesFrame<bool>(s, pes_fn_14052A350, record, uint32_t(man), int(other <= uint32_t(kPlayers - 1)))) {
    const uint64_t analysis = At<uint64_t>(At<uint64_t>(record + kRecordTeams) + kTeamsAnalysis);
    float squared = 0;
    if (uint32_t(man) <= uint32_t(kPlayers - 1)) {
      const uint32_t rank = At<uint8_t>(analysis + kAnalysisRank + man) + (man < kTeamSize ? 0 : kTeamSize);
      squared = At<float>(analysis + kAnalysisSorted + uint64_t(rank) * 8);
    }
    Man he(s, record, man);
    takes = pes::set_piece_near::TakesPart(he, stop, squared, other == uint32_t(man) && other <= uint32_t(kPlayers - 1));
  }
  s.gpr[RSP] = entry;
  s.gpr[RAX] = takes;
}

}  // namespace

PES_REPLACE_ANSWERS(14052C4E0, TakesPart, 1)
