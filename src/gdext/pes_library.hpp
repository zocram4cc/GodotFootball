#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/texture.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <array>
#include <optional>

#include "pes/camera.hpp"
#include "pes/editsave.hpp"
#include "gdext/pes_marking.hpp"
#include "pes/handseq.hpp"
#include "rig/clip_pose.hpp"
#include "pes/vfs.hpp"
#include "pes/playerdb.hpp"
#include "pes/fdc.hpp"
#include "rig/rig.hpp"

namespace godot {

// The user's PES 2021 install: its file system and the animation rig built from it.
class PesLibrary : public RefCounted {
  GDCLASS(PesLibrary, RefCounted)

 public:
  Error open(const String& root);
  String mount_report() const;
  PackedStringArray list(const String& prefix) const;
  PackedStringArray cut_models(const String& cut_file) const;  // the models of the rigid objects a cut file (.fdc) names; may run in a thread
  // The user's EDIT00000000: each player's appearance as the game shows it.
  // Without it, players fall back to PlayerAppearance.bin, as in the game.
  Error load_edit_save(const String& path);
  // A PES texture as the matching Godot type (ImageTexture, Texture2DArray,
  // Cubemap); null when missing or unreadable.
  Ref<Texture> load_texture(const String& path) const;
  // PES's home stadium for a PES team id: its Team.bin stadium when the match
  // resolver accepts it, else 29 (pes::TeamStadiumId).
  int team_stadium(int team_id) const;
  // The boots id a player wears: the save/file appearance's id, or its
  // BootsList entry when that is 0 (pes::ResolveBootsId, FUN_1414e03c0).
  int boots_id_of(int face_id) const;
  // Takes one of PES's 72-byte appearance records (pes::AppearanceRecord) over the save's and the file's; an empty one changes nothing.
  void set_appearance(const PackedByteArray& record);
  // The glove id a player wears: the save/file appearance's glove, 0 for none
  // (pes::DecodeLook; FUN_141a80010 reads the same field, pes-kit-assembly.md 8.3).
  int glove_id_of(int face_id) const;
  // True when that boots pack holds a whole body, not boots
  // (pes::BootsPackCarriesBody, pes-re-whole-body-uniform.md 3).
  bool boots_carries_body(int boots_id) const;

  const pes::PesVfs& vfs() const { return vfs_; }
  const pesrig::Rig* rig() const { return rig_ ? &*rig_ : nullptr; }
  // Save over PlayerAppearance.bin, by player id.
  const pes::AppearanceTable& appearances() const { return appearances_; }
  // Hand rig: motionNo -> clip name (from PES2021.exe), per-clip hand timelines
  // and the 162 hand poses. Null when the install lacks them; hands then rest.
  const std::vector<std::string>* motion_names() const { return motionNames_ ? &*motionNames_ : nullptr; }
  const pes::HandSequences* hand_sequences() const { return handSequences_ ? &*handSequences_ : nullptr; }
  const pesrig::HandPoseLibrary* hand_poses() const { return handPoses_ ? &*handPoses_ : nullptr; }
  // Name glyphs (from PES2021.exe) and name folding; null without the exe.
  const MarkingFonts* marking_fonts() const { return markingFonts_ ? &*markingFonts_ : nullptr; }
  // Dynamic Wide broadcast camera tables (exe + constant_match.bin); null when missing.
  const pes::DynamicWideParams* camera_params() const { return cameraParams_ ? &*cameraParams_ : nullptr; }
  // The install's PES2021.exe (null when it did not open): PES's code tables the translated layer reads.
  const pes::PeImage* exe() const { return exe_ ? &*exe_ : nullptr; }
  // The float constants of PES's FixDemoCamera pose maths (docs/re/pes-re-camera-pose.md), read from the exe.
  const pes::fdc::PoseConstants* cutscene_camera_constants() const {
    return cutsceneCameraConstants_ ? &*cutsceneCameraConstants_ : nullptr;
  }
  // PES 2021's player database (docs/re/pes-re-matchlogic.md 1.2): each player's injury tier and stronger foot.
  const pes::PlayerDatabase* player_database() const {
    return playerDatabase_ ? &*playerDatabase_ : nullptr;
  }



 protected:
  static void _bind_methods();

 private:
  pes::PesVfs vfs_;
  std::optional<pes::PlayerDatabase> playerDatabase_;
  std::optional<pesrig::Rig> rig_;
  pes::AppearanceTable appearances_;
  std::optional<std::vector<std::string>> motionNames_;
  std::optional<pes::HandSequences> handSequences_;
  std::optional<pesrig::HandPoseLibrary> handPoses_;
  std::optional<MarkingFonts> markingFonts_;
  std::optional<pes::DynamicWideParams> cameraParams_;
  std::optional<pes::PeImage> exe_;
  std::optional<pes::fdc::PoseConstants> cutsceneCameraConstants_;
};

inline String ToGd(const std::string& s) { return String::utf8(s.c_str()); }
inline std::string FromGd(const String& s) { return s.utf8().get_data(); }

}  // namespace godot
