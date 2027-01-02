// (the asker) -> the man, or 255.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "pick.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(141F9C3B0) X(141052E30) X(1405B5A00) X(1405B6490)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x68;  // PES's own room below its caller
constexpr uint64_t kAskerRecord = 0x3B8, kSettingsSides = 0x6E, kMainObject = 0x400, kLists = 0x253C4;
constexpr uint64_t kNearestOfEach = 0x2470C, kSecondSide = 0x58;

struct Match {
  PesState& s;
  const uint64_t asker, analysis, settings;

  bool Enabled(int side) { return At<uint8_t>(settings + kSettingsSides + uint64_t(side)) != 0; }
  bool Allows() {
    const uint64_t object = At<uint64_t>(pes::touch::Main() + kMainObject);
    if (object == 0 || !CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, object)) return true;
    return CallFromPesFrame<int32_t>(s, pes_fn_141052E30, object) != 0;
  }
  uint32_t List(int side, int n) { return At<uint32_t>(analysis + kLists + uint64_t(side * 4 + n) * 4); }
  bool Passes(uint32_t man) { return CallFromPesFrame<bool>(s, pes_fn_1405B5A00, asker, man); }
};

void Pick(PesState& s) {
  const uint64_t asker = s.gpr[RCX], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  const uint64_t teams = At<uint64_t>(At<uint64_t>(asker + kAskerRecord));
  Match match{s, asker, At<uint64_t>(teams + pes::touch::kTeamsAnalysis), At<uint64_t>(pes::touch::Main() + pes::touch::kMainSettings)};
  // PES first wants a man about the ball: the one on it, the one passed to, or the nearer of the two sides' nearest.
  uint32_t about = CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  if (about > 21) about = At<uint32_t>(match.analysis + pes::touch::kAnalysisPassedTo);
  if (about > 21) {
    const uint64_t nearest = match.analysis + kNearestOfEach;
    // The second side's also when one of the two distances is not a number.
    about = At<float>(nearest + kSecondSide + 4) > At<float>(nearest + 4) ? At<uint32_t>(nearest) : At<uint32_t>(nearest + kSecondSide);
  }
  const uint32_t found = about > 21 ? pes::referee_pick::kNobody : pes::referee_pick::Pick(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = found;
}

}  // namespace

PES_REPLACE_ANSWERS(1405B6490, Pick, 4)
