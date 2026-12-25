// Gives a character PES's build for one man: his size and the stretch of each of his bones.
#pragma once
#include <godot_cpp/classes/skeleton3d.hpp>

#include "pes/match_frame.hpp"
#include "rig/rig.hpp"

namespace godot {

// PES stretches a bone's mesh, not its children, so it goes into the skins (each character has its own) and costs nothing a frame. May be called again.
void BuildMan(Skeleton3D* skeleton, const pesrig::Rig& rig, const pes::MatchMan& man);

}  // namespace godot
