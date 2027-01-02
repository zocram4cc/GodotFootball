// Between PES's match and level.hpp (0x1405AC500).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "level.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140439EF0(PesState& s);
void pes_fn_14043A0A0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kMatchAnalysis = 0x18, kAnalysisAim = 0x2482C;
constexpr uint64_t kTeamHeading = 0x250, kMotionPosition = 0x55C, kFieldLine14 = 0x14;

class Man {
 public:
  Man(PesState& s, uint64_t match, int man) : s_(s), match_(match), man_(man) {}

  void LooksUp() {
    const uint32_t side = man_ >= 11 && man_ < 22 ? 1 : 0;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side);
    position_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, At<uint64_t>(kPlayers), uint32_t(man_)) + kMotionPosition;
  }
  float HisZ() const { return At<float>(position_ + 8); }
  float FieldLine14() const { return At<float>(At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersField) + kFieldLine14); }
  float AimZ() const { return At<float>(Aim() + 8); }
  float TurnedFromHeading() {
    const float heading = At<float>(team_ + kTeamHeading);
    const float way = CallFromPesFrame<float>(s_, pes_fn_140439EF0, Aim(), position_);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading, way);
  }

 private:
  uint64_t Aim() const { return At<uint64_t>(match_ + kMatchAnalysis) + kAnalysisAim; }

  PesState& s_;
  const uint64_t match_;
  const int man_;
  uint64_t team_ = 0, position_ = 0;
};

// (the match, the man) -> yes or no
void IsHeLevelWithTheAim(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], int32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const bool level = pes::level_with_aim::IsLevelWithTheAim(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = level;
}

}  // namespace

PES_REPLACE_ANSWERS(1405AC500, IsHeLevelWithTheAim, 1)
