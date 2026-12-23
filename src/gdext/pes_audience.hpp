#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>

#include "gdext/pes_library.hpp"

namespace godot {

// A stadium's spectators: PES's models on PES's seats (pes/audience.hpp), one MultiMesh per block of
// rows and model, posed in the vertex shader from PES's idle and goal motions.
class PesAudienceBuilder : public RefCounted {
  GDCLASS(PesAudienceBuilder, RefCounted)

 public:
  // `team_colours`: home first, home second, away first, away second. The node carries the one
  // ShaderMaterial as meta "material" (uniforms: clock, goal_at, goal_away) and "people". Null when
  // the install has no crowd for the stadium.
  Node3D* build(const Ref<PesLibrary>& library, int stadium_id, const PackedColorArray& team_colours) const;

 protected:
  static void _bind_methods();
};

}  // namespace godot
