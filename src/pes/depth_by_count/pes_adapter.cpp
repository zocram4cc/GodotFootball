// 0x14062ADE0: a depth (m along the pitch) between two ends, further the higher a count of the team's record (+0x8E08, asked through
// 0x1408C52E0; OPEN what it counts), full at ten. With order 4 of 0x140A62180 the ends are -8 and 22, else 20 and the half length.
#include <bit>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_1408C52E0(PesState& s);
void pes_fn_140A62180(PesState& s);

namespace {

constexpr uint64_t kTeamCount = 0x8E08, kField = 0x2AA8;
constexpr uint64_t kEntryBelow = 0x48;  // one register and 0x40 bytes
constexpr float kFullCount = 10.0f, kPercent = 100.0f, kOrderedLow = -8.0f, kOrderedHigh = 22.0f, kLow = 20.0f;

// (teams, side) -> m
void Depth(PesState& s) {
  using pes::At;
  using pes::carrier::Main;
  enum Register { RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t teams = s.gpr[RCX];
  const uint32_t side = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kEntryBelow;
  const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const float count = float(pes::CallFromPesFrame<uint8_t>(s, pes_fn_1408C52E0, record + kTeamCount, 2, 3));
  float share = 0.0f;
  if (0.0f < count) share = count < kFullCount ? count / kFullCount : 1.0f;
  float high = At<float>(At<uint64_t>(Main() + kField));
  float low = kLow;
  if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62180, teams, side, 4) != 0) {
    low = kOrderedLow;
    high = kOrderedHigh;
  }
  share *= kPercent;
  high -= low;
  high *= share;
  high /= kPercent;
  high += low;
  s.gpr[RSP] += kEntryBelow;
  s.xmm[0][0] = std::bit_cast<uint32_t>(high);
  s.xmm[0][1] = 0;
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14062ADE0, Depth, {s.gpr[1], 0})
