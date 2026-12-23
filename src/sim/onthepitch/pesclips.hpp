#pragma once

// PES body clips played by the simulation, converted from the user's install
// at match start (nothing PES-derived is committed). The conversion is the
// verbatim one of AGENTS.md's skeleton section: the engine's skeleton IS the
// PES anim rig, so each joint's local rotation is carried across with the
// Fox -> engine basis map (x, y, z) -> (x, -z, y) and nothing else; the body
// joint takes RIG_ROOT o mover, and the player line the world translation
// (rig/clip_pose.hpp samples both, at PES_FRAME_S and the gameplay scale).
//
// Clips join the AnimCollection as `special` animations keyed by
// (specialvar1 = family, specialvar2 = the clip's motion number), so a
// command naming the pair plays exactly that clip.

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "onthepitch/pescontact.hpp"
#include "pes/exe.hpp"
#include "pes/gani.hpp"
#include "pes/vfs.hpp"
#include "rig/rig.hpp"

namespace blunted {
class Animation;
}

namespace pes {

// The specialvar1 families imported clips carry. Celebrations and cards use
// 1..3 (gamedefines.hpp), so imported families start well clear of them.
enum class PesClipFamily : int { kDodge = 100, kTackle = 101, kLocomotion = 102, kTrap = 103, kDribble = 104 };

struct PesClip {
  std::string name;
  int motionNo = -1;  // index in the exe's motion table (pes::MotionNames)
  PesClipFamily family = PesClipFamily::kDodge;
  Gani gani;
};

struct PreparedPesClips;  // animcollection.cpp

struct PesClipSet {
  std::vector<PesClip> clips;
  // What AnimCollection::AddPesClips made of the clips for the first match; the matches after it take copies. One thread builds matches.
  mutable std::shared_ptr<const PreparedPesClips> prepared;
};

// The clips of every family, by name prefix in the exe's motion table:
// family kDodge = the `dodge_`, `avoidjump_`, `avoidslide_`, `goalnet_`,
// `rapidstop_` and `rapid_3_2_dodge_` motions the Dodge action selects
// (docs/re/pes-re-contact-port.md pass 4 stage B);
// family kTackle = the `tacklefoot_` motions the Tackle action's sub-kind
// group tables select (stage C); family kTrap = every motion an Animetable cell names (the motions the Trap action's kind-0 chain
// can commit).
std::optional<PesClipSet> LoadPesClips(const PeImage& exe, const PesVfs& vfs, std::string* error);

// Loads one clip into an empty animation, at the engine's 10 ms frame.
void LoadPesClip(blunted::Animation& animation, const PesClip& clip, const pesrig::Rig& rig);

// The engine frame (10 ms) a HitData frame lands on. A hit's frame counts gani frames at 30 Hz (pesrig::PES_FRAME_S),
// the same clock LoadPesClip samples the clip on, so the touch and the clip's pose agree.
int PesTouchAnimFrame(int hitFrame);

// The clip time one engine frame of an imported clip stands for (LoadPesClip samples a clip at 10 ms per frame).
inline constexpr float kGfAnimFrame_s = 0.01f;

// The contact action of a player whose current clip is a Special command:
// a PES clip is the action its family names (the player carries which one in
// his PES challenge - SetPesChallenge at the command), and every other special
// animation is not a challenge. Without this the contact layer sees a dodger or
// a PES tackler as OTHER, so PES's dodge rules and the challenge count skip them.
inline bool IsPesClipFamily(int specialVar1) {
  return specialVar1 == int(PesClipFamily::kDodge) || specialVar1 == int(PesClipFamily::kTackle);
}

// PES's locomotion clips (the MOVESTEP handlers' rows, A-MOV) and its trap clips (the Animetable motions the Trap chain commits)
// are played as PES picked them. GF's pose matching (incoming velocity, body
// direction, side) is the stand-in that PES does not have, so it applies to the dodge and tackle families only.
inline bool IsPesLocomotionFamily(int specialVar1) {
  return specialVar1 == int(PesClipFamily::kLocomotion);
}
inline bool IsPesTrapFamily(int specialVar1) { return specialVar1 == int(PesClipFamily::kTrap); }
// The Dribble action's clips (the motions its sub-state handlers issue through SetMotion, FUN_1406F0F70): `dribble*` in the exe's table.
inline bool IsPesDribbleFamily(int specialVar1) { return specialVar1 == int(PesClipFamily::kDribble); }
inline bool PesFamilyPoseMatched(int specialVar1) {
  return !IsPesLocomotionFamily(specialVar1) && !IsPesTrapFamily(specialVar1) && !IsPesDribbleFamily(specialVar1);
}

inline ContactAction SpecialClipAction(int specialVar1, ContactAction challenge) {
  return IsPesClipFamily(specialVar1) ? challenge : ContactAction::kOther;
}

}  // namespace pes
