#pragma once

#include <godot_cpp/classes/skin.hpp>
#include <vector>

#include "pes/ask.hpp"
#include "pes/skl.hpp"

namespace godot {

// The skin of models made on `skl` for a skeleton whose bones are the clips' own, `names`, in their order, each posed in model space.
Ref<Skin> SkinOntoClips(const std::vector<pes::AskBone>& names, const std::vector<pes::SklBone>& skl);
// The same for a pose as PES itself makes it for a scene: each bone turned as in `skl`, its x axis along the bone, not as in the clips.
Ref<Skin> SkinOntoPose(const std::vector<pes::AskBone>& names, const std::vector<pes::SklBone>& skl);

}  // namespace godot
