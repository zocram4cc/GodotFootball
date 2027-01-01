// Between PES's match and rule.hpp: (a side's marking: the teams first, the side at +0x10) -> yes or no
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

void pes_fn_140A3E190(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A57800(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x48;
constexpr uint64_t kMarkingSide = 0x10, kTeamsAnalysis = 0x18, kTeamsScene = 0xE0, kSceneState = 0x1C, kTeamEnd = 0x254, kAnalysisBall = 0x2482C;

class Side {
 public:
  Side(PesState& s, uint64_t marking) : s_(s), marking_(marking), teams_(At<uint64_t>(marking)) {}

  void LookAtTheScene() { scene_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsScene), 0); }
  int SceneState() const { return At<int32_t>(scene_ + kSceneState); }
  int SceneKind() const { return At<int32_t>(scene_); }
  void LookAtTheField() {
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(marking_ + kMarkingSide));
    end_ = At<int8_t>(team_ + kTeamEnd);
    at18_ = FieldAt(0x18), at1c_ = FieldAt(0x1C);
    ball_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
  }
  float End() const { return float(end_); }
  float FieldAt18() const { return at18_; }
  float FieldAt1C() const { return at1c_; }
  float BallX() const { return At<Vec3>(ball_).x; }
  float BallZ() const { return At<Vec3>(ball_).z; }
  float SeenBallX() const { return At<Vec3>(Seen()).x; }
  float SeenBallZ() const { return At<Vec3>(Seen()).z; }

 private:
  uint64_t Seen() const { return At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisBall; }

  PesState& s_;
  const uint64_t marking_, teams_;
  uint64_t scene_ = 0, team_ = 0, ball_ = 0;
  int8_t end_ = 0;
  float at18_ = 0, at1c_ = 0;
};

void IsADeepRestart(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::restart_deep_in_our_end::Is(side, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140529F60, IsADeepRestart, 1)
