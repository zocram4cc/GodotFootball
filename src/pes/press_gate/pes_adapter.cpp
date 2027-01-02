// The press's gate where PES asks it: (the caller's object, the team block, a word, the man, a kind) -> yes or no.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "gate.hpp"

#define PES_FUNCTIONS(X) X(140A63950) X(140632C70) X(140A48A10) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::shape::Main;
using namespace pes::press_gate;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMainBall = 0x40, kBallHeight = 0x04, kTeamManForTheBall = 0x78, kTeamSaysYes = 0xA53C, kTeamCount = 0xB8A4,
                   kBodyFacing = 0x554, kSelfSide = 0x10;
constexpr int kNobody = 0xFF;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t self, uint64_t team, uint32_t word) : s_(s), self_(self), team_(team), word_(word) {}

  float BallHeight() override { return At<float>(At<uint64_t>(Main() + kMainBall) + kBallHeight); }
  uint32_t TeamsManForTheBall() override { return At<uint32_t>(team_ + kTeamManForTheBall); }
  bool TeamSaysYes() override { return At<uint8_t>(team_ + kTeamSaysYes) != 0; }
  bool AskedOfTheSide(int what) override {
    return Call<bool>(s_, pes_fn_140A63950, At<uint64_t>(self_), At<uint32_t>(self_ + kSelfSide), what, kNobody);
  }
  int TeamsCount() override { return At<int32_t>(team_ + kTeamCount); }
  bool AnotherTest(uint32_t player) override { return Call<bool>(s_, pes_fn_140632C70, self_, team_, word_, player); }
  float OffOurAttack(uint32_t player) override {
    const uint64_t body = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player);
    return Call<float>(s_, pes_fn_140481B00, body + kBodyFacing, At<float>(team_ + pes::defence::kTeamAttackHeading));
  }

 private:
  PesState& s_;
  const uint64_t self_, team_;
  const uint32_t word_;
};

void PressGate(PesState& s) {
  const uint32_t word = uint32_t(s.gpr[R8]), player = uint32_t(s.gpr[R9]);
  const int kind = At<int32_t>(s.gpr[4] + 0x28);
  const pes::StackRoom room(s, 0x28);
  PesMatch m(s, s.gpr[RCX], s.gpr[RDX], word);
  s.gpr[RAX] = Passes(m, player, kind, Numbers{});
}

}  // namespace

PES_REPLACE_ANSWERS(140632780, PressGate, 1)
