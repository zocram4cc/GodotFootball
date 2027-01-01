// Between PES's match and fitness.hpp: whether a man is one for a run of a kind (0x1405C0F00).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "fitness.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A489D0) X(140A64030) X(140A4C9A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there

class Man {
 public:
  Man(PesState& s, uint64_t match_ai, uint32_t player) : s_(s), match_ai_(match_ai), player_(player) {
    const int side = int32_t(player) >= kTeamSize && int32_t(player) < kPlayers;
    team_ = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
    his_team_ = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, Main(), side);
    CallFromPesFrame(s, pes_fn_140A48A30, Main(), side);  // PES asks again and does not use it
  }
  bool Answers(int question) { return CallFromPesFrame<bool>(s_, pes_fn_140A64030, player_, question, his_team_, team_); }
  bool IsRuledOut(float behind_by) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, match_ai_, player_, behind_by); }  // OPEN

 private:
  PesState& s_;
  const uint64_t match_ai_;
  const uint32_t player_;
  uint64_t team_ = 0, his_team_ = 0;
};

// (the match's AI, the man, the kind) -> whether
void IsOne(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const int kind = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Man he(s, match_ai, player);
  const bool is = pes::run_fitness::IsOneFor(he, kind);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = is;
}

}  // namespace

PES_REPLACE_ANSWERS(1405C0F00, IsOne, 1)
