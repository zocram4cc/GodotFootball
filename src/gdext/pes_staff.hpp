#pragma once

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/variant/quaternion.hpp>

#include <string>
#include <vector>

#include "gdext/pes_library.hpp"
#include "pes/gani.hpp"
#include "pes/staff.hpp"

namespace godot {

// The people and things round a stadium's pitch (pes/staff.hpp): PES's models, dressed and lit like the rest of the stadium,
// where its fox2 files put them, the staff pack's men playing their clips. Men on the same clip at the same time share one posed
// skeleton, and every placement of a model shares its meshes.
class PesStaff : public Node3D {
  GDCLASS(PesStaff, Node3D)

 public:
  // Builds them as children; false when the install has neither pack for the stadium. Meta "placed": how many.
  bool build(const Ref<PesLibrary>& library, int stadium_id);
  // The fans' banners (the stadium's cheer packs) under it, lettered as PES composes them. `teams`: the two team numbers;
  // `colours`: home first, home second, away first, away second; `slogans`: home, away.
  void add_banners(const Ref<PesLibrary>& library, int stadium_id, const PackedInt32Array& teams, const PackedColorArray& colours,
                   const PackedInt32Array& slogans);
  // Once a frame: `seconds` on the match's clock, the ball the cameramen turn after, and what the scene switches off
  // (PesMatch.scene_hidden).
  void update(double seconds, const Vector3& ball, int64_t hidden);

 protected:
  static void _bind_methods();

 private:
  // `flag`: the bit of `hidden` that switches them all off; kShownFlags: each by its own kind and side.
  void Add(const Ref<PesLibrary>& library, const std::string& pack_path, uint32_t flag);
  struct Bone {
    int parent = -1;
    Vector3 anim;  // the clips' rest pose, model space
    pes::StaffTrack track;
  };
  struct Pose {
    Skeleton3D* skeleton = nullptr;
    int rig = 0, clip = 0;
    double start = 0;  // the clip's frame at second 0
  };
  struct Man {
    Node3D* node = nullptr;
    Transform3D placed;
    double yaw = 0, turned = 0, turn = 0, turn_speed = 0;  // radians, radians a second
    uint32_t flag = 0;                                     // its bit of `hidden`
  };
  std::vector<std::vector<Bone>> rigs_;
  std::vector<pes::Gani> clips_;
  std::vector<Pose> poses_;
  std::vector<Man> men_;
  double seconds_ = 0;
};

}  // namespace godot
