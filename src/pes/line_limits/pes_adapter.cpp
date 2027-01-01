// Between PES's match and limits.hpp: 0x140631160(asked, line, which of the three).
#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "limits.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1406405C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::line_limits;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kAskContext = 0x00, kAskSide = 0x10, kContextAnalysis = 0x18, kAnalysisBallUp = 0x2482C;
constexpr uint64_t kTeamDirection = 0x254, kTeamPart = 0xC48, kTeamPlaceUp = 0x4B54, kPlaceBytes = 12;
constexpr uint64_t kLineKind = 0x10, kLineMen = 0x14, kLineValue = 0x1C, kLineUp = 0x24, kEntryBytes = 12;  // INF
constexpr uint64_t kPartMany = 0x7B21, kPartLineCount = 0x7B34, kPartMan = 0x7B88, kPartManRank = 0x7B8C, kPartLimit = 0x7C3C;  // OPEN
constexpr uint64_t kMainField = 0x2AA8, kFieldBoxLine = 0x18;

void Limit(PesState& s, uint64_t asked, uint64_t line, int32_t slot) {
  const Numbers& n = kPes;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(asked + kAskSide));
  const int64_t who = At<int32_t>(line + uint64_t(int64_t(slot) * 4) + kLineMen);
  const uint64_t entry = line + uint64_t(int64_t(slot) * 3 * 4);
  const uint8_t direction = At<uint8_t>(team + kTeamDirection);
  const uint64_t part = team + kTeamPart;
  const uint64_t man = part + uint64_t(who * 8);

  if (At<int32_t>(man + kPartMan) == 0 &&
      !(At<uint8_t>(part + kPartMany) > n.many &&
        CallFromPesFrame<bool>(s, pes_fn_1406405C0, At<uint64_t>(asked + kAskContext), part, uint32_t(At<int32_t>(asked + kAskSide) * 11 + int32_t(who)), 1))) {
    const float limit = At<float>(part + kPartLimit), value = At<float>(entry + kLineValue);
    if (value > limit) {
      const float box_line = At<float>(At<uint64_t>(Main() + kMainField) + kFieldBoxLine);
      const float ball_up = float(int8_t(direction)) * At<float>(At<uint64_t>(At<uint64_t>(asked + kAskContext) + kContextAnalysis) + kAnalysisBallUp);
      At<float>(entry + kLineValue) = DrawnBack(value, limit, ball_up, box_line);
    }
  }

  if (At<int32_t>(line + kLineKind) != 1) return;
  const float place = float(int8_t(direction)) * At<float>(team + uint64_t(who * 3 * 4) + kTeamPlaceUp);
  At<float>(entry + kLineUp) = Within(At<float>(entry + kLineUp), place, n.farthest);
  const int32_t kind = At<int32_t>(man + kPartMan);
  if (kind != At<int32_t>(line + kLineKind)) return;
  const uint8_t count = At<uint8_t>(part + kPartLineCount);
  const uint8_t rank = At<uint8_t>(man + kPartManRank);
  if (slot == 0) {
    if (rank != 0 || place > At<float>(entry + kLineUp)) return;
  } else if (slot == 1) {
    if (int(rank) != int(count) - 1 || At<float>(entry + kLineUp) > place) return;
  }
  At<float>(entry + kLineUp) = Within(At<float>(entry + kLineUp), place, n.nearest_of_end);
}

void LimitsTheLine(PesState& s) {
  const uint64_t asked = s.gpr[RCX], line = s.gpr[RDX];
  const int32_t slot = int32_t(s.gpr[R8]);
  s.gpr[RSP] -= 0x78;
  Limit(s, asked, line, slot);
  s.gpr[RSP] += 0x78;
}

}  // namespace

PES_REPLACE(140631160, LimitsTheLine, {s.gpr[RDX], 0x48})
