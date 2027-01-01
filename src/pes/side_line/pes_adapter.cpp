// Between PES's match and line.hpp (0x140599D90).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "line.hpp"

void pes_fn_140A627E0(PesState& s);
void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140A4C720(PesState& s);
void pes_fn_140A76240(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kMatchAnalysis = 0x18, kAnalysisLines = 0x44, kLineBytes = 20, kAnalysisAim = 0x2482C;
constexpr uint64_t kTeamDirection = 0x254, kTeamManOfNote = 0x78, kMotionAction = 0x5D0;

class Side {
 public:
  Side(PesState& s, uint64_t match, uint32_t side) : s_(s), match_(match), side_(side), analysis_(At<uint64_t>(match + kMatchAnalysis)) {}

  float OtherSidesLine() const { return At<float>(analysis_ + kAnalysisLines + (side_ == 0 ? 1 : 0) * kLineBytes); }
  uint32_t Holder() { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, match_, 0u); }
  void LooksUpHisTeam() { direction_ = At<uint8_t>(Team() + kTeamDirection); }
  float AimX() const { return At<float>(analysis_ + kAnalysisAim); }
  bool IsFurther(float line, float x) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, x, direction_, 0.0f); }
  uint32_t ManOfNote() { return At<uint32_t>(Team() + kTeamManOfNote); }
  int MansAction(uint32_t man) { return At<int32_t>(Motion(man) + kMotionAction); }
  const float* WhereHeHeadsX(uint32_t man) {
    const uint64_t motion = Motion(man);
    return &At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, motion));
  }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side_); }
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kPlayers), man); }

  PesState& s_;
  const uint64_t match_;
  const uint32_t side_;
  const uint64_t analysis_;
  uint32_t direction_ = 0;
};

// (the match, the side) -> x
void LineToRunPast(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const float x = pes::side_line::LineX(side);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, x);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140599D90, LineToRunPast)
