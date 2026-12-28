#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>

#include "pes/fmdl.hpp"
#include "pes/skl.hpp"

namespace pes {

// A .model of PES 14 to 17 (WESYS-packed or plain) with its .mtl, as the engine's own model: bones,
// meshes and materials in Fmdl's terms and space, so the builder takes it like an .fmdl.
// - pes21Pose: the bones of the install's body.skl, hand_l.skl and hand_r.skl (common_package.fpk), in
//   any order. A .model carries its own rest pose; where a joint of it rests elsewhere than in
//   pes21Pose, the vertices are moved with it. The result is bound like a part without a skeleton of
//   its own, boots too (PES17's are made on boots.skl and come out on body.skl).
// - Bones carry PES21's names; a bone PES21 lacks keeps its own, but one resting at the origin (what 4cc
//   models weigh still parts to) is `static`.
// - A mesh without faces, or whose material the .mtl does not hold, is left out (4cc hides a part that way).
//   `mtl` may be two plain .mtl one after the other: the first material of a name counts.
// - A material's technique is the PES21 technique its .mtl shader was mapped to, its shader is the
//   .mtl's shader name, and its textures have PES21's role names (Base_Tex_SRGB, NormalMap_Tex_NRM,
//   SpecularMap_Tex_LIN, ...; a sampler without one keeps its .mtl name).
// - A texture is as the .mtl writes it ("./x.dds", "model/character/..."): `directory` up to and with
//   the last slash, `filename` after it. The caller resolves it.
std::optional<Fmdl> ParseOldModel(std::span<const uint8_t> model, std::span<const uint8_t> mtl,
                                  std::span<const SklBone> pes21Pose, std::string* error);

// For a model its face.xml lists as type "head" (and a hair): its meshes without a bone group are written in the head
// bone's own frame (x up, y back, z to his right). They are put on pes21Pose's sk_head and weighted to it whole; meshes
// with bones are left alone (docs/re/pes-old-model.md 4.3).
void HangOnHead(Fmdl& model, std::span<const SklBone> pes21Pose);

}  // namespace pes
