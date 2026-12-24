#include "gdext/pes_library.hpp"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "gdext/pes_texture.hpp"
#include "pes/exe.hpp"
#include "pes/fdc.hpp"
#include "pes/locomotion.hpp"
#include "pes/stadium.hpp"
#include "pes/playerdb.hpp"
#include "pes/formation.hpp"

namespace godot {
namespace {
constexpr const char* EXE_NAME = "PES2021.exe";
}  // namespace

PackedStringArray PesLibrary::cut_models(const String& cut_file) const {
  std::string err;
  pes::fdc::File cut;
  PackedStringArray out;
  const auto bytes = vfs_.Read(cut_file.utf8().get_data(), &err);
  if (!bytes || !pes::fdc::Parse(*bytes, &cut, &err)) return out;
  for (const auto& object : cut.objects)
    // Some records name the model's .xml; once PES has loaded it, its own record names the .fpk beside it.
    if (const String model = String::utf8(object.model.c_str()).trim_suffix(".xml").trim_suffix(".fpk") + ".fpk"; !object.model.empty() && object.skeleton.empty() && !out.has(model)) out.push_back(model);
  return out;
}

void PesLibrary::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "root"), &PesLibrary::open);
  ClassDB::bind_method(D_METHOD("mount_report"), &PesLibrary::mount_report);
  ClassDB::bind_method(D_METHOD("list", "prefix"), &PesLibrary::list);
  ClassDB::bind_method(D_METHOD("cut_models", "cut_file"), &PesLibrary::cut_models);
  ClassDB::bind_method(D_METHOD("load_edit_save", "path"), &PesLibrary::load_edit_save);
  ClassDB::bind_method(D_METHOD("load_texture", "path"), &PesLibrary::load_texture);
  ClassDB::bind_method(D_METHOD("team_stadium", "team_id"), &PesLibrary::team_stadium);
  ClassDB::bind_method(D_METHOD("boots_id_of", "face_id"), &PesLibrary::boots_id_of);
  ClassDB::bind_method(D_METHOD("set_appearance", "record"), &PesLibrary::set_appearance);
  ClassDB::bind_method(D_METHOD("glove_id_of", "face_id"), &PesLibrary::glove_id_of);
  ClassDB::bind_method(D_METHOD("boots_carries_body", "boots_id"), &PesLibrary::boots_carries_body);
}

Error PesLibrary::open(const String& root) {
  std::string err;
  if (!vfs_.Mount(FromGd(root), &err)) {
    UtilityFunctions::push_error("PES21 mount failed: ", ToGd(err));
    return ERR_FILE_NOT_FOUND;
  }
  rig_ = pesrig::BuildRig(vfs_, &err);
  if (!rig_) {
    UtilityFunctions::push_error("PES21 rig failed: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  auto file = vfs_.Read(pes::kPlayerAppearancePath, &err);
  auto table = file ? pes::ParsePlayerAppearanceFile(*file, &err) : std::nullopt;
  if (table) appearances_ = std::move(*table);
  else UtilityFunctions::push_warning("PES21 PlayerAppearance.bin unreadable: ", ToGd(err));
  // Hand rig. The motion name table lives in the game's executable.
  auto exe = pes::PeImage::Open(FromGd(root) + "/" + EXE_NAME, &err);
  if (exe) exe_ = *exe;  // kept: FixDemo selection maps the evaluator's switch tables from it
  if (exe) motionNames_ = pes::MotionNames(*exe, vfs_, &err);
  if (motionNames_) handSequences_ = pes::LoadHandSequences(vfs_, &*exe, &err);
  if (handSequences_) handPoses_ = pesrig::LoadHandPoses(vfs_, handSequences_->poses, &err);
  if (!handPoses_) UtilityFunctions::push_warning("PES21 hand rig unavailable, hands stay at rest: ", ToGd(err));
  if (exe) cameraParams_ = pes::LoadDynamicWide(*exe, vfs_, &err);
  // PES 2021's match-clock constants, from the same exe (docs/re/pes-re-tactics-clock.md
  // 7.2: every clock value lives in the image). Required by every GfMatch.
  if (exe) clockConstants_ = pes::LoadPesClockConstants(*exe, &err);
  if (!clockConstants_) {
    UtilityFunctions::push_error("PES21 match-clock constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's ball physics: the `ball.o` record of constant_match.bin plus the
  // image values (docs/re/pes-re-ball-contact.md 6).
  if (exe) ballConstants_ = pes::LoadPesBallConstants(*exe, vfs_, &err);
  if (!ballConstants_) {
    UtilityFunctions::push_error("PES21 ball physics constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) judgeConstants_ = pes::LoadJudgeConstants(*exe, &err);
  if (!judgeConstants_) {
    UtilityFunctions::push_error("PES21 foul-decision constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) rngConstants_ = pes::LoadRngConstants(*exe, &err);
  if (!rngConstants_) {
    UtilityFunctions::push_error("PES21 RNG constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's goalkeeper deflect point and post-catch distribution target
  // (docs/re/pes-re-keeper-port.md).
  if (exe) keeperConstants_ = pes::LoadKeeperConstants(*exe, &err);
  if (!keeperConstants_) {
    UtilityFunctions::push_error("PES21 keeper constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's stamina, fatigue and injury model
  // (docs/re/pes-re-stamina-drain.md).
  if (exe) staminaConstants_ = pes::LoadStaminaConstants(*exe, &err);
  if (!staminaConstants_) {
    UtilityFunctions::push_error("PES21 stamina constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES's FixDemoCamera pose constants (docs/re/pes-re-camera-pose.md).
  if (exe) cutsceneCameraConstants_ = pes::fdc::LoadPoseConstants(*exe, &err);
  if (!cutsceneCameraConstants_) {
    UtilityFunctions::push_error("PES21 cutscene camera constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's player database (docs/re/pes-re-matchlogic.md 1.2): the injury tier and stronger foot of each player.
  playerDatabase_ = pes::PlayerDatabase::Load(vfs_, &err);
  if (!playerDatabase_) {
    UtilityFunctions::push_error("PES21 player database unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's formation tables and sheet constants: the slot-point rows' inputs (docs/re/pes-re-sheet-triple.md).
  // The PES loop's team AI writes the rows every tick, so they are required, as the player database is.
  formationTables_ = pes::formation::FormationTables::Load(vfs_, &err);
  if (!formationTables_) {
    UtilityFunctions::push_error("PES21 formation tables unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) sheetConstants_ = pes::formation::ReadSheetConstants(*exe, &err);
  if (!sheetConstants_) {
    UtilityFunctions::push_error("PES21 sheet constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's ball-carrier decision layer (docs/re/pes-re-carrier-ai.md).
  if (exe) carrierConstants_ = pes::LoadCarrierConstants(*exe, &err);
  if (!carrierConstants_) {
    UtilityFunctions::push_error("PES21 carrier-decision constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's open-play defensive shape (docs/re/pes-re-defensive-shape.md 6, 7, 14).
  if (exe) defensiveShapeConstants_ = pes::LoadDefensiveShapeConstants(*exe, &err);
  if (!defensiveShapeConstants_) {
    UtilityFunctions::push_error("PES21 defensive-shape constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) defenderDecisionConstants_ = pes::LoadDefenderDecisionConstants(*exe, vfs_, &err);
  if (!defenderDecisionConstants_) {
    UtilityFunctions::push_error("PES21 defender-decision constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) pesClips_ = pes::LoadPesClips(*exe, vfs_, &err);
  if (!pesClips_) {
    UtilityFunctions::push_error("PES21 body clips unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) dodgeConstants_ = pes::LoadDodgeConstants(*exe, &err);
  if (!dodgeConstants_) {
    UtilityFunctions::push_error("PES21 dodge constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) animetable_ = pes::LoadAnimetable(*exe, vfs_, &err);
  if (!animetable_) {
    UtilityFunctions::push_error("PES21 animetable unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) mbinfo_ = pes::LoadMbinfo(vfs_, *exe, &err);
  if (exe) tackleConstants_ = pes::LoadTackleConstants(*exe, &err);
  if (!mbinfo_) {
    UtilityFunctions::push_error("PES21 mbinfo unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) contactConstants_ = pes::LoadContactConstants(*exe, vfs_, &err);
  if (!contactConstants_) {
    UtilityFunctions::push_error("PES21 contact constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) eventRingTable_ = pes::LoadEventRingTable(*exe, &err);
  if (!eventRingTable_) {
    UtilityFunctions::push_error("PES21 event ring table unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) eventConstants_ = pes::LoadEventConstants(*exe, &err);
  if (!eventConstants_) {
    UtilityFunctions::push_error("PES21 event constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) strategyConstants_ = pes::LoadStrategyConstants(*exe, &err);
  if (!strategyConstants_) {
    UtilityFunctions::push_error("PES21 strategy constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) teamConceptConstants_ = pes::LoadTeamConceptConstants(*exe, vfs_, &err);
  if (!teamConceptConstants_) {
    UtilityFunctions::push_error("PES21 team concept constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) substitutionConstants_ = pes::LoadSubstitutionConstants(*exe, &err);
  if (!substitutionConstants_) {
    UtilityFunctions::push_error("PES21 substitution constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's off-ball run manager (docs/re/pes-re-off-ball.md).
  if (exe) offBallConstants_ = pes::offball::LoadOffBallConstants(*exe, vfs_, &err);
  if (!offBallConstants_) {
    UtilityFunctions::push_error("PES21 off-ball constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's MOVESTEP handlers' install constants (docs/re/pes-re-anim-select.md).
  if (exe) moveStepConstants_ = pes::LoadMoveStepConstants(*exe, vfs_, &err);
  if (!moveStepConstants_) {
    UtilityFunctions::push_error("PES21 movestep constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's presser picker and loose-ball PRESS chase (docs/re/pes-re-press-life.md).
  if (exe) pressConstants_ = pes::LoadPressConstants(*exe, &err);
  if (!pressConstants_) {
    UtilityFunctions::push_error("PES21 press constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's mark table (team-tick step 35, FUN_1404F61E0).
  if (exe) markTableConstants_ = pes::marktable::LoadMarkTableConstants(*exe, &err);
  if (!markTableConstants_) {
    UtilityFunctions::push_error("PES21 mark table constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's Trap action chain: the image slice, the actor constants and the loader data (pestrapdata.hpp).
  const char* imagePath = std::getenv("PES_EXE");  // the memory dump of the running game (tools/pes21_import/README.md)
  if (exe && imagePath != nullptr && *imagePath != '\0') trapSource_ = pes::LoadTrapSource(*exe, vfs_, imagePath, &err);
  else if (exe) err = "PES_EXE (the game's memory dump) is not set";
  if (!trapSource_) {
    UtilityFunctions::push_error("PES21 trap data unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // The install's table bytes the translated window runs read (pesimagetables.hpp).
  if (exe) imageTables_ = pes::LoadPesImageTables(*exe, &err);
  if (!imageTables_) {
    UtilityFunctions::push_error("PES21 image tables unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) stoppageConstants_ = pes::LoadStoppageConstants(*exe, &err);
  if (!stoppageConstants_) {
    UtilityFunctions::push_error("PES21 stoppage constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) forfeitConstants_ = pes::LoadForfeitConstants(*exe, &err);
  if (!forfeitConstants_) {
    UtilityFunctions::push_error("PES21 forfeit constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) restartSpotConstants_ = pes::LoadRestartSpotConstants(*exe, &err);
  if (!restartSpotConstants_) {
    UtilityFunctions::push_error("PES21 restart spot constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) kickErrorConstants_ = pes::LoadKickErrorConstants(*exe, &err);
  if (!kickErrorConstants_) {
    UtilityFunctions::push_error("PES21 kick error constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (exe) kickMotionConstants_ = pes::LoadKickMotionConstants(*exe, vfs_, &err);
  if (!kickMotionConstants_) {
    UtilityFunctions::push_error("PES21 kick motion constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's set-piece taker wait: the corner/free-kick/penalty gates
  // (docs/re/pes-re-setpiece-choreography.md 9 item 2).
  if (exe) setPieceTakerConstants_ = pes::LoadSetPieceTakerConstants(vfs_, *exe, &err);
  if (!setPieceTakerConstants_) {
    UtilityFunctions::push_error("PES21 set-piece taker constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  // PES 2021's set-piece team AI: the jog budget, the wall and the free-kick
  // taker waterfall (docs/re/pes-re-setpiece-choreography.md 11).
  if (exe) setPieceTeamConstants_ = pes::LoadSetPieceTeamConstants(*exe, &err);
  if (!setPieceTeamConstants_) {
    UtilityFunctions::push_error("PES21 set-piece team constants unavailable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  if (!cameraParams_) UtilityFunctions::push_warning("PES21 broadcast camera tables unavailable: ", ToGd(err));
  auto glyphs = exe ? pes::ReadNameGlyphs(*exe, &err) : std::nullopt;
  auto nameFont = pes::LoadNameFontMap(vfs_, &err);
  if (glyphs && nameFont) markingFonts_ = MarkingFonts{std::move(*glyphs), std::move(*nameFont)};
  else UtilityFunctions::push_warning("PES21 name glyphs unavailable, names not drawn: ", ToGd(err));
  return OK;
}

Error PesLibrary::load_edit_save(const String& path) {
  const PackedByteArray bytes = FileAccess::get_file_as_bytes(path);
  if (bytes.is_empty()) {
    UtilityFunctions::push_error("EDIT save unreadable: ", path);
    return ERR_FILE_CANT_OPEN;
  }
  std::string err;
  auto save = pes::ReadEditSave(std::span(bytes.ptr(), size_t(bytes.size())), &err);
  if (!save) {
    UtilityFunctions::push_error("EDIT save rejected: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
  for (auto& [id, record] : save->appearances) appearances_[id] = record;  // the save wins
  // The save's records win over Player.bin for Speed, Jump, Height, the stronger foot, the injury tier and Form (the roster's source).
  if (playerDatabase_) playerDatabase_->ApplyEditSave(*save);
  return OK;
}

String PesLibrary::mount_report() const { return ToGd(vfs_.MountReport()); }

PackedStringArray PesLibrary::list(const String& prefix) const {
  PackedStringArray out;
  for (const auto& p : vfs_.List(FromGd(prefix))) out.push_back(ToGd(p));
  return out;
}

int PesLibrary::team_stadium(int team_id) const { return pes::TeamStadiumId(vfs_, team_id); }

void PesLibrary::set_appearance(const PackedByteArray& record) {
  pes::AppearanceRecord r;
  if (record.size() != int64_t(r.size())) return;
  std::memcpy(r.data(), record.ptr(), r.size());
  uint32_t id;
  std::memcpy(&id, r.data(), sizeof id);
  if (id != 0) appearances_[id] = r;
}

int PesLibrary::boots_id_of(int face_id) const {
  std::string err;
  auto blob = vfs_.Read(pes::kBootsListPath, &err);
  auto list = blob ? pes::ParseBootsList(*blob, &err) : std::nullopt;
  const pes::BootsList none;
  auto it = appearances_.find(uint32_t(face_id));
  const pes::PlayerLook look = it != appearances_.end() ? pes::DecodeLook(it->second) : pes::PlayerLook{};
  return pes::ResolveBootsId(look.bootsId, pes::WornId(appearances_, face_id), list ? *list : none);
}

int PesLibrary::glove_id_of(int face_id) const {
  auto it = appearances_.find(uint32_t(face_id));
  return it != appearances_.end() ? pes::DecodeLook(it->second).gloveId : 0;
}

bool PesLibrary::boots_carries_body(int boots_id) const {
  return pes::BootsPackCarriesBody(vfs_, pes::BootsPackPath(boots_id));
}

Ref<Texture> PesLibrary::load_texture(const String& path) const {
  std::string err;
  Ref<Texture> t = LoadPesTexture(vfs_, FromGd(path), &err);
  if (t.is_valid()) t->set_name(path);
  return t;
}

}  // namespace godot
