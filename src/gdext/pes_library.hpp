#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/texture.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <array>
#include <optional>
#include <span>

#include "pes/edit_face.hpp"
#include "pes/editsave.hpp"
#include "gdext/pes_marking.hpp"
#include "pes/handseq.hpp"
#include "rig/clip_pose.hpp"
#include "pes/skl.hpp"
#include "pes/uniform_old.hpp"
#include "pes/vfs.hpp"
#include "rig/rig.hpp"

namespace godot {

// The user's PES 2021 install: its file system and the animation rig built from it. Or, opened with open_older, an install of
// PES 14 to 17 that one side's looks come from.
class PesLibrary : public RefCounted {
  GDCLASS(PesLibrary, RefCounted)

 public:
  Error open(const String& root);
  // The faces, kits, boots and gloves of the older install at `root`; everything else is `game`'s. Only build_player takes it.
  Error open_older(const String& root, const Ref<PesLibrary>& game);
  const pes::OldInstall* older() const { return older_ ? &*older_ : nullptr; }
  // The PES 2021 library: this one, unless it is an older install's.
  const PesLibrary& game() const { return game_.is_valid() ? **game_ : *this; }
  // PES 2021's rest pose of the body and hands, for the older models.
  std::span<const pes::SklBone> rest_pose() const { return restPose_; }
  String mount_report() const;
  PackedStringArray list(const String& prefix) const;
  PackedByteArray read(const String& path) const;  // a file of the install, empty when it lacks it
  TypedArray<PackedStringArray> cut_models(const String& cut_file) const;  // of each object of a cut file (.fdc): its model, and the skeleton that moves it, if one does
  // The user's EDIT00000000: each player's appearance as the game shows it.
  // Without it, players fall back to PlayerAppearance.bin, as in the game.
  Error load_edit_save(const String& path);
  // A PES texture as the matching Godot type (ImageTexture, Texture2DArray,
  // Cubemap); null when missing or unreadable.
  Ref<Texture> load_texture(const String& path) const;
  // The stadium packs in a folder of the player's: name, slot (PES's stadium it stands in for), path (pes/stadium_pack.hpp).
  TypedArray<Dictionary> stadium_packs(const String& folder) const;
  // One of them, in front of the install's files of its slot until the next; an empty one: none.
  Error lay_stadium(const Dictionary& pack);
  Ref<Texture> stadium_pack_picture(const Dictionary& pack) const;  // the menus'; null without one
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

  const pes::PesVfs& vfs() const { return vfs_; }  // empty in an older install's library: older()->vfs() is its own
  const pesrig::Rig* rig() const { return rig_ ? &*rig_ : nullptr; }
  // Save over PlayerAppearance.bin, by player id.
  const pes::AppearanceTable& appearances() const { return appearances_; }
  // The pieces of PES's hair names (from PES2021.exe); null without the exe.
  const pes::HairNames* hair_names() const { return hairNames_ ? &*hairNames_ : nullptr; }
  // Hand rig: motionNo -> clip name (from PES2021.exe), per-clip hand timelines
  // and the 162 hand poses. Null when the install lacks them; hands then rest.
  const std::vector<std::string>* motion_names() const { return motionNames_ ? &*motionNames_ : nullptr; }
  const pes::HandSequences* hand_sequences() const { return handSequences_ ? &*handSequences_ : nullptr; }
  const pesrig::HandPoseLibrary* hand_poses() const { return handPoses_ ? &*handPoses_ : nullptr; }
  // Name glyphs (from PES2021.exe) and name folding; null without the exe.
  const MarkingFonts* marking_fonts() const { return markingFonts_ ? &*markingFonts_ : nullptr; }



 protected:
  static void _bind_methods();

 private:
  pes::PesVfs vfs_;
  std::optional<pes::OldInstall> older_;
  Ref<PesLibrary> game_;
  std::vector<pes::SklBone> restPose_;
  std::optional<pesrig::Rig> rig_;
  std::optional<pes::HairNames> hairNames_;
  pes::AppearanceTable appearances_;
  std::optional<std::vector<std::string>> motionNames_;
  std::optional<pes::HandSequences> handSequences_;
  std::optional<pesrig::HandPoseLibrary> handPoses_;
  std::optional<MarkingFonts> markingFonts_;
};

inline String ToGd(const std::string& s) { return String::utf8(s.c_str()); }
inline std::string FromGd(const String& s) { return s.utf8().get_data(); }

}  // namespace godot
