#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/classes/texture.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <array>
#include <optional>

#include "onthepitch/pestrapdata.hpp"
#include "pes/camera.hpp"
#include "pes/movestep_bundle.hpp"
#include "onthepitch/pescarrier.hpp"
#include "onthepitch/pesdefshape.hpp"
#include "onthepitch/pesdefenderdecisions.hpp"
#include "onthepitch/pescontact.hpp"
#include "onthepitch/pesevents.hpp"
#include "onthepitch/pesclips.hpp"
#include "onthepitch/pesdodge.hpp"
#include "onthepitch/pestackle.hpp"
#include "onthepitch/pespress.hpp"
#include "onthepitch/pesmarktable.hpp"
#include "onthepitch/pesstrategy.hpp"
#include "onthepitch/pesteamconcepts.hpp"
#include "onthepitch/pessubs.hpp"
#include "onthepitch/pesball.hpp"
#include "onthepitch/pesjudge.hpp"
#include "onthepitch/peskeeper.hpp"
#include "onthepitch/peskickmotion.hpp"
#include "onthepitch/pesstamina.hpp"
#include "onthepitch/pessetpiecetaker.hpp"
#include "onthepitch/pessetpieceteam.hpp"
#include "onthepitch/pesstoppage.hpp"
#include "onthepitch/pesforfeit.hpp"
#include "onthepitch/peskickerror.hpp"
#include "onthepitch/pesoffball.hpp"
#include "onthepitch/pesrandom.hpp"
#include "onthepitch/pesclock.hpp"
#include "pes/editsave.hpp"
#include "gdext/pes_marking.hpp"
#include "pes/handseq.hpp"
#include "rig/clip_pose.hpp"
#include "pes/vfs.hpp"
#include "pes/playerdb.hpp"
#include "pes/formation.hpp"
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
  // PES 2021's match-clock constants (from PES2021.exe, docs/re/pes-re-tactics-clock.md
  // 7.2). Always present once the library is open: a GfMatch cannot run without them.
  const pes::PesClockConstants* clock_constants() const {
    return clockConstants_ ? &*clockConstants_ : nullptr;
  }
  // Dynamic Wide broadcast camera tables (exe + constant_match.bin); null when missing.
  const pes::DynamicWideParams* camera_params() const { return cameraParams_ ? &*cameraParams_ : nullptr; }
  // PES 2021's ball physics constants (`ball.o` in constant_match.bin plus the
  // image values, docs/re/pes-re-ball-contact.md 6). Required by every GfMatch.
  const pes::PesBallConstants* ball_constants() const {
    return ballConstants_ ? &*ballConstants_ : nullptr;
  }
  // PES 2021's foul-decision constants (docs/re/pes-re-duels-fouls.md 2).
  const pes::JudgeConstants* judge_constants() const {
    return judgeConstants_ ? &*judgeConstants_ : nullptr;
  }
  // PES 2021's generator constants (docs/re/pes-re-rng.md 1).
  const pes::RngConstants* rng_constants() const {
    return rngConstants_ ? &*rngConstants_ : nullptr;
  }
  // The install's PES2021.exe (null when it did not open): PES's code tables the translated layer reads.
  const pes::PeImage* exe() const { return exe_ ? &*exe_ : nullptr; }
  // PES 2021's goalkeeper deflect point and post-catch distribution target
  // (docs/re/pes-re-keeper-port.md).
  const pes::KeeperConstants* keeper_constants() const {
    return keeperConstants_ ? &*keeperConstants_ : nullptr;
  }
  // PES 2021's stamina model (docs/re/pes-re-stamina-drain.md).
  const pes::StaminaConstants* stamina_constants() const {
    return staminaConstants_ ? &*staminaConstants_ : nullptr;
  }
  // The float constants of PES's FixDemoCamera pose maths (docs/re/pes-re-camera-pose.md), read from the exe.
  const pes::fdc::PoseConstants* cutscene_camera_constants() const {
    return cutsceneCameraConstants_ ? &*cutsceneCameraConstants_ : nullptr;
  }
  // PES 2021's formation tables (pesdb Tactics.bin, TacticsFormation.bin) and sheet constants (exe): the inputs of
  // the slot-point rows (docs/re/pes-re-sheet-triple.md). Required by the PES loop's team AI.
  const pes::formation::FormationTables* formation_tables() const {
    return formationTables_ ? &*formationTables_ : nullptr;
  }
  const pes::formation::SheetConstants* sheet_constants() const {
    return sheetConstants_ ? &*sheetConstants_ : nullptr;
  }
  // PES 2021's player database (docs/re/pes-re-matchlogic.md 1.2): each player's injury tier and stronger foot.
  const pes::PlayerDatabase* player_database() const {
    return playerDatabase_ ? &*playerDatabase_ : nullptr;
  }
  // PES 2021's ball-carrier decision layer (docs/re/pes-re-carrier-ai.md).
  const pes::CarrierConstants* carrier_constants() const {
    return carrierConstants_ ? &*carrierConstants_ : nullptr;
  }
  // PES 2021's open-play defensive shape (docs/re/pes-re-defensive-shape.md 6, 7, 14).
  const pes::DefensiveShapeConstants* defensive_shape_constants() const {
    return defensiveShapeConstants_ ? &*defensiveShapeConstants_ : nullptr;
  }
  // PES 2021's engaging-defender decisions (docs/re/pes-re-defender-decisions.md).
  const pes::DefenderDecisionConstants* defender_decision_constants() const {
    return defenderDecisionConstants_ ? &*defenderDecisionConstants_ : nullptr;
  }
  // PES 2021's contact reaction (docs/re/pes-re-contact.md).
  const pes::PesClipSet* pes_clips() const { return pesClips_ ? &*pesClips_ : nullptr; }
  const pes::DodgeConstants* dodge_constants() const {
    return dodgeConstants_ ? &*dodgeConstants_ : nullptr;
  }
  const pes::Animetable* animetable() const { return animetable_ ? &*animetable_ : nullptr; }
  const pes::Mbinfo* mbinfo() const { return mbinfo_ ? &*mbinfo_ : nullptr; }
  // PES 2021's standing-tackle sub-kind (docs/re/pes-re-contact-port.md stage C).
  const pes::TackleConstants* tackle_constants() const {
    return tackleConstants_ ? &*tackleConstants_ : nullptr;
  }
  const pes::ContactConstants* contact_constants() const {
    return contactConstants_ ? &*contactConstants_ : nullptr;
  }
  // PES 2021's event routing table and detector constants (docs/re/pes-re-gaps-a2.md).
  const pes::EventRingTable* event_ring_table() const {
    return eventRingTable_ ? &*eventRingTable_ : nullptr;
  }
  const pes::EventConstants* event_constants() const {
    return eventConstants_ ? &*eventConstants_ : nullptr;
  }
  // PES 2021's CPU strategy decider (docs/re/pes-re-match-management.md 1).
  const pes::StrategyConstants* strategy_constants() const {
    return strategyConstants_ ? &*strategyConstants_ : nullptr;
  }
  // PES 2021's team sheet defaults and transition concepts (docs/re/pes-re-tactics.md 2).
  const pes::TeamConceptConstants* team_concept_constants() const {
    return teamConceptConstants_ ? &*teamConceptConstants_ : nullptr;
  }
  // PES 2021's CPU substitutions (docs/re/pes-re-stamina-subs.md).
  const pes::SubstitutionConstants* substitution_constants() const {
    return substitutionConstants_ ? &*substitutionConstants_ : nullptr;
  }

  // PES 2021's set-piece taker wait (docs/re/pes-re-setpiece-choreography.md 9
  // item 2): the frame-rate multiples the AI holds a restart for.
  const pes::SetPieceTakerConstants* setpiece_taker_constants() const {
    return setPieceTakerConstants_ ? &*setPieceTakerConstants_ : nullptr;
  }
  // PES 2021's set-piece team AI (docs/re/pes-re-setpiece-choreography.md 11):
  // the jog budget, the wall and the free-kick taker waterfall.
  const pes::SetPieceTeamConstants* setpiece_team_constants() const {
    return setPieceTeamConstants_ ? &*setPieceTeamConstants_ : nullptr;
  }

  // PES 2021's restart timings (docs/re/pes-re-foul-choreography.md 9).
  const pes::StoppageConstants* stoppage_constants() const {
    return stoppageConstants_ ? &*stoppageConstants_ : nullptr;
  }
  // PES 2021's minimum-players and forfeit immediates (docs/re/pes-re-missing-systems.md 2.7, 2.13).
  const pes::ForfeitConstants* forfeit_constants() const {
    return forfeitConstants_ ? &*forfeitConstants_ : nullptr;
  }
  // PES 2021's restart-spot writer offsets (docs/re/pes-re-foul-choreography.md 9).
  const pes::RestartSpotConstants* restart_spot_constants() const {
    return restartSpotConstants_ ? &*restartSpotConstants_ : nullptr;
  }
  // PES 2021's kick execution error (docs/re/pes-re-kick-scatter.md).
  const pes::KickErrorConstants* kick_error_constants() const {
    return kickErrorConstants_ ? &*kickErrorConstants_ : nullptr;
  }
  // PES 2021's kick motion pick (docs/ports/pes-port-KickMotion.md).
  const pes::KickMotionConstants* kick_motion_constants() const {
    return kickMotionConstants_ ? &*kickMotionConstants_ : nullptr;
  }
  // PES 2021's off-ball run manager (docs/re/pes-re-off-ball.md).
  const pes::offball::OffBallConstants* off_ball_constants() const {
    return offBallConstants_ ? &*offBallConstants_ : nullptr;
  }
  // PES 2021's MOVESTEP handlers' install constants (docs/re/pes-re-anim-select.md).
  const pes::MoveStepConstants* movestep_constants() const {
    return moveStepConstants_ ? &*moveStepConstants_ : nullptr;
  }
  // PES 2021's presser picker and loose-ball PRESS chase (docs/re/pes-re-press-life.md).
  const pes::PressConstants* press_constants() const {
    return pressConstants_ ? &*pressConstants_ : nullptr;
  }
  // PES 2021's mark table (team-tick step 35, FUN_1404F61E0).
  const pes::marktable::Constants* mark_table_constants() const {
    return markTableConstants_ ? &*markTableConstants_ : nullptr;
  }
  // PES 2021's Trap action chain (pestrapdata.hpp).
  const pes::PesTrapSource* trap_source() const { return trapSource_ ? &*trapSource_ : nullptr; }
  // The install's table bytes the translated window runs read (pesimagetables.hpp).
  const pes::PesImageTables* image_tables() const { return imageTables_ ? &*imageTables_ : nullptr; }

 protected:
  static void _bind_methods();

 private:
  pes::PesVfs vfs_;
  std::optional<pes::PlayerDatabase> playerDatabase_;
  std::optional<pes::formation::FormationTables> formationTables_;
  std::optional<pes::formation::SheetConstants> sheetConstants_;
  std::optional<pesrig::Rig> rig_;
  pes::AppearanceTable appearances_;
  std::optional<std::vector<std::string>> motionNames_;
  std::optional<pes::HandSequences> handSequences_;
  std::optional<pesrig::HandPoseLibrary> handPoses_;
  std::optional<MarkingFonts> markingFonts_;
  std::optional<pes::DynamicWideParams> cameraParams_;
  std::optional<pes::PesClockConstants> clockConstants_;
  std::optional<pes::PesBallConstants> ballConstants_;
  std::optional<pes::JudgeConstants> judgeConstants_;
  std::optional<pes::CarrierConstants> carrierConstants_;
  std::optional<pes::DefensiveShapeConstants> defensiveShapeConstants_;
  std::optional<pes::DefenderDecisionConstants> defenderDecisionConstants_;
  std::optional<pes::ContactConstants> contactConstants_;
  std::optional<pes::EventRingTable> eventRingTable_;
  std::optional<pes::EventConstants> eventConstants_;
  std::optional<pes::PesClipSet> pesClips_;
  std::optional<pes::DodgeConstants> dodgeConstants_;
  std::optional<pes::Animetable> animetable_;
  std::optional<pes::Mbinfo> mbinfo_;
  std::optional<pes::TackleConstants> tackleConstants_;
  std::optional<pes::StrategyConstants> strategyConstants_;
  std::optional<pes::TeamConceptConstants> teamConceptConstants_;
  std::optional<pes::SubstitutionConstants> substitutionConstants_;
  std::optional<pes::RngConstants> rngConstants_;
  std::optional<pes::PeImage> exe_;
  std::optional<pes::KeeperConstants> keeperConstants_;
  std::optional<pes::StaminaConstants> staminaConstants_;
  std::optional<pes::fdc::PoseConstants> cutsceneCameraConstants_;
  std::optional<pes::StoppageConstants> stoppageConstants_;
  std::optional<pes::ForfeitConstants> forfeitConstants_;
  std::optional<pes::RestartSpotConstants> restartSpotConstants_;
  std::optional<pes::KickErrorConstants> kickErrorConstants_;
  std::optional<pes::KickMotionConstants> kickMotionConstants_;
  std::optional<pes::offball::OffBallConstants> offBallConstants_;
  std::optional<pes::MoveStepConstants> moveStepConstants_;
  std::optional<pes::PressConstants> pressConstants_;
  std::optional<pes::marktable::Constants> markTableConstants_;
  std::optional<pes::PesTrapSource> trapSource_;
  std::optional<pes::PesImageTables> imageTables_;
  std::optional<pes::SetPieceTakerConstants> setPieceTakerConstants_;
  std::optional<pes::SetPieceTeamConstants> setPieceTeamConstants_;
};

inline String ToGd(const std::string& s) { return String::utf8(s.c_str()); }
inline std::string FromGd(const String& s) { return s.utf8().get_data(); }

}  // namespace godot
