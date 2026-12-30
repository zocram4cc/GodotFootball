#pragma once

#include <utility>

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>

#include "gdext/pes_library.hpp"
#include "pes/lighting.hpp"

namespace godot {

// One stadium's match light rig (docs/re/pes-re-lighting.md §0-8): the sun
// from the rig's astronomical fit, the floodlights with their per-span
// groups, the reflection probes, the sky parameters and the shadow/fog
// recipe, as children of this node (lights and probes) plus a WorldEnvironment
// and a Camera3D whose compositor carries the PesPostEffect (godot/post), both
// found by name on siblings. The exposure and the grading pair are the post
// chain's: this hands it the rig's values for the span it sets up.
class PesLighting : public Node3D {
  GDCLASS(PesLighting, Node3D)

 public:
  // weather: 0 fine, 1 rain, 2 snow. time_zone: 0 day, 1 night. season: 0
  // summer, 1 winter. hour < 0 selects the span by time zone/season (§2.3);
  // otherwise the explicit-time span. Builds (or rebuilds) the rig nodes.
  // Returns false (and pushes an error) when the rig is missing/unreadable.
  bool setup(const Ref<PesLibrary>& library, int stadium_id, int weather, int time_zone,
             int season, int hour, int minute);

  // Works out the table of the sky of this stadium and weather, which is most of setup()'s work, for setup() to find. It
  // touches no node, so a thread may do it, as long as setup() waits for it.
  void prepare(const Ref<PesLibrary>& library, int stadium_id, int weather);

 protected:
  static void _bind_methods();

 private:
  Ref<ImageTexture> SkyTable(int stadium_id, bool rain, const pes::Atmosphere& atmosphere);

  Array mirrors_;  // the probes' cubemaps and their places, alive while the shaders read them
  Ref<ImageTexture> sky_table_;  // the last one worked out
  std::pair<int, bool> sky_table_of_ = {-1, false};  // its stadium and rain: all its atmosphere comes from
};

}  // namespace godot
