// What the adapters of this module share: PES's stack depth, calls from it, and the few things every search looks up.
#pragma once
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140A489D0(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140A64030(PesState& s);
void pes_fn_141E532D0(PesState& s);

namespace pes::chance_search {

// The team.
inline constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamPositions = 0x4C00, kTeamStateSince = 0xA2CC, kTeamStateSinceBytes = 0x34;
// The match and what is looked at.
inline constexpr uint64_t kMainMatch = 0x270, kMainBall = 0x40, kMainPitch = 0x2AA8, kPitchBox = 0x14 /* OPEN: a distance across */,
                          kPitchHalfLength = 0x18, kPitchHalfWidth = 0x1C, kMatchFrame = 0x1198, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0,
                          kEventMan = 0x04, kEventFrame = 0x10, kAnalysisLines = 0x44, kAnalysisLineBytes = 0x14, kAnalysisBall = 0x2482C,
                          kBodyFacing = 0x554, kBodyPlace = 0x55C, kBodyVelocity = 0x574, kBallHeight = 4;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

// PES's stack below its caller's, for each function: what it calls runs there.
class Frame {
 public:
  Frame(PesState& s, uint64_t bytes) : s_(s), entry_(s.gpr[RSP]) { s.gpr[RSP] = entry_ - bytes; }
  ~Frame() { s_.gpr[RSP] = entry_; }

 private:
  PesState& s_;
  const uint64_t entry_;
};

class Reading {
 protected:
  template <typename Result = uint64_t, typename... Arguments>
  Result Run(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  template <typename... Arguments>
  bool Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<bool>(s_, function, arguments...);
  }

  static int SideOf(uint32_t player) { return player >= uint32_t(shape::kTeamSize) && player < shape::kPlayers; }
  static int ManOf(uint32_t player) { return player < shape::kPlayers ? int(player % shape::kTeamSize) : 0; }
  static float Forward(uint64_t team) { return float(At<int8_t>(team + kTeamForward)); }
  static float Pitch(uint64_t which) { return At<float>(At<uint64_t>(shape::Main() + kMainPitch) + which); }
  static const Vec3& Ball(uint64_t matchAi) { return At<Vec3>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisBall); }
  static float TheirLine(uint64_t matchAi, int other) {
    return At<float>(At<uint64_t>(matchAi + kAnalysisOfMatchAi) + kAnalysisLines + kAnalysisLineBytes * other);
  }
  uint64_t Team(int side) { return Run(pes_fn_140A48A30, shape::Main(), side); }
  uint64_t SideObject(int side) { return Run(pes_fn_140A489D0, shape::Main(), side); }
  uint64_t Body(uint32_t player) { return Run(pes_fn_140A48A10, shape::Main(), player); }
  bool HasStyle(uint32_t player, int style, int side, uint64_t team) { return Ask(pes_fn_140A64030, player, style, SideObject(side), team); }
  float FrameRate() { return Run<float>(pes_fn_141E532D0); }

  explicit Reading(PesState& s) : s_(s) {}
  PesState& s_;
};


}  // namespace pes::chance_search
