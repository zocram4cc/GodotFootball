#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <array>
#include <map>
#include <string>
#include <vector>

#include "gdext/pes_library.hpp"
#include "pes/audience.hpp"

namespace godot {

// A stadium's spectators: PES's models on PES's seats (pes/audience.hpp), one MultiMesh per block of
// rows and model, posed in the vertex shader from PES's idle and goal motions.
class PesAudienceBuilder : public RefCounted {
  GDCLASS(PesAudienceBuilder, RefCounted)

 public:
  // `team_colours`: home first, home second, away first, away second. The node carries meta "people".
  // Null when the install has no crowd for the stadium. Keep the builder: update() moves the crowd.
  // `season`: 1 winter. `weather`: 0 fine; in any other PES dresses part of the crowd for rain. `kits`: the home team
  // and its kit's index, the away team and its.
  Node3D* build(const Ref<PesLibrary>& library, int stadium_id, const PackedColorArray& team_colours, int season, int weather,
                const PackedInt32Array& kits);
  // The picture's horizontal scale (the camera projection's [0][0]): which nodes can hold men of which of PES's levels.
  void view(double p00);
  // Once a frame, `seconds` on the match's clock.
  void update(double seconds);
  // A sound cue of the match: common/mob/control/mob_anime_control.xml names the anime set each side takes up
  // for it (nothing for most cues).
  void cue(const String& name);

 protected:
  static void _bind_methods();

 private:
  struct Graph {
    std::vector<pes::AnimeNode> nodes;
    std::vector<int> clips;  // by node, -1 none
    int blendFrames = 0;
  };
  struct Slot {
    pes::AnimePlayer player;
    int order = 0;
    const std::vector<Graph>*set = nullptr, *wanted = nullptr;
    double due = 0;  // motion frame the wanted set is taken up
  };
  std::map<std::string, std::vector<Graph>> sets_;  // by name, its graphs by order
  std::map<std::string, std::array<std::string, 2>> control_;  // cue -> home and away set
  std::vector<Slot> slots_;
  std::vector<int> lengths_, first_;  // by clip: frames, first row (its mirror image follows it)
  struct Node { uint64_t id; int band; float radius_m; };
  std::vector<Node> nodes_;
  double p00_ = 0;
  std::vector<Ref<ShaderMaterial>> materials_;  // by band of levels
  double now_ = 0;  // motion frames
};

}  // namespace godot
