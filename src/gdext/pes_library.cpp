#include "gdext/pes_library.hpp"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "gdext/pes_texture.hpp"
#include "pes/exe.hpp"
#include "pes/fdc.hpp"
#include "pes/fpk.hpp"
#include "pes/stadium.hpp"

namespace godot {
namespace {
constexpr const char* EXE_NAME = "PES2021.exe";
}  // namespace

TypedArray<PackedStringArray> PesLibrary::cut_models(const String& cut_file) const {
  std::string err;
  pes::fdc::File cut;
  TypedArray<PackedStringArray> out;
  const auto bytes = vfs_.Read(cut_file.utf8().get_data(), &err);
  if (!bytes || !pes::fdc::Parse(*bytes, &cut, &err)) return out;
  for (const auto& object : cut.objects)
    // Some records name the model's .xml or .skl; once PES has loaded it, its own record names the .fpk beside it.
    if (const String model = String::utf8(object.model.c_str()).trim_suffix(".xml").trim_suffix(".skl").trim_suffix(".fpk") + ".fpk"; !object.model.empty())
      out.push_back(PackedStringArray({model, String::utf8(object.skeleton.c_str())}));
  return out;
}

void PesLibrary::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "root"), &PesLibrary::open);
  ClassDB::bind_method(D_METHOD("mount_report"), &PesLibrary::mount_report);
  ClassDB::bind_method(D_METHOD("list", "prefix"), &PesLibrary::list);
  ClassDB::bind_method(D_METHOD("read", "path"), &PesLibrary::read);
  ClassDB::bind_method(D_METHOD("cut_models", "cut_file"), &PesLibrary::cut_models);
  ClassDB::bind_method(D_METHOD("load_edit_save", "path"), &PesLibrary::load_edit_save);
  ClassDB::bind_method(D_METHOD("load_texture", "path"), &PesLibrary::load_texture);
  ClassDB::bind_method(D_METHOD("stadium_packs", "folder"), &PesLibrary::stadium_packs);
  ClassDB::bind_method(D_METHOD("lay_stadium", "pack"), &PesLibrary::lay_stadium);
  ClassDB::bind_method(D_METHOD("stadium_pack_picture", "pack"), &PesLibrary::stadium_pack_picture);
  ClassDB::bind_method(D_METHOD("team_stadium", "team_id"), &PesLibrary::team_stadium);
  ClassDB::bind_method(D_METHOD("boots_id_of", "face_id"), &PesLibrary::boots_id_of);
  ClassDB::bind_method(D_METHOD("open_older", "root", "game"), &PesLibrary::open_older);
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
  if (exe) motionNames_ = pes::MotionNames(*exe, vfs_, &err);
  if (motionNames_) handSequences_ = pes::LoadHandSequences(vfs_, &*exe, &err);
  if (handSequences_) handPoses_ = pesrig::LoadHandPoses(vfs_, handSequences_->poses, &err);
  if (!handPoses_) UtilityFunctions::push_warning("PES21 hand rig unavailable, hands stay at rest: ", ToGd(err));
  hairNames_ = exe ? pes::HairNames::Read(*exe, &err) : std::nullopt;
  if (!hairNames_) UtilityFunctions::push_warning("PES21 hair names unavailable, edit faces not built: ", ToGd(err));
  auto glyphs = exe ? pes::ReadNameGlyphs(*exe, &err) : std::nullopt;
  auto nameFont = pes::LoadNameFontMap(vfs_, &err);
  if (glyphs && nameFont) markingFonts_ = MarkingFonts{std::move(*glyphs), std::move(*nameFont)};
  else UtilityFunctions::push_warning("PES21 name glyphs unavailable, names not drawn: ", ToGd(err));
  return OK;
}

Error PesLibrary::open_older(const String& root, const Ref<PesLibrary>& game) {
  if (game.is_null() || !game->rig()) {
    UtilityFunctions::push_error("an older install needs PES 2021's library open first");
    return ERR_UNCONFIGURED;
  }
  std::string err;
  older_ = pes::OldInstall::Open(FromGd(root), &err);
  if (!older_) {
    UtilityFunctions::push_error("older PES not mounted: ", ToGd(err));
    return ERR_FILE_NOT_FOUND;
  }
  game_ = game;
  const auto common = game->vfs().Read(pes::kCommonPackagePath, &err);
  const auto fpk = common ? pes::FpkArchive::Parse(*common, &err) : std::nullopt;
  restPose_.clear();
  if (fpk)
    for (const auto& entry : fpk->entries)
      if (entry.path.ends_with("/body.skl") || entry.path.ends_with("/hand_l.skl") || entry.path.ends_with("/hand_r.skl"))
        if (const auto bones = pes::ParseSkl(std::span(*common).subspan(entry.offset, entry.size), &err))
          restPose_.insert(restPose_.end(), bones->begin(), bones->end());
  if (restPose_.empty()) {
    UtilityFunctions::push_error("PES 2021's rest pose unreadable: ", ToGd(err));
    return ERR_PARSE_ERROR;
  }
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
  for (auto& [id, record] : save->appearances) appearances_[id] = record;  return OK;
}

String PesLibrary::mount_report() const { return ToGd(vfs_.MountReport()); }

PackedStringArray PesLibrary::list(const String& prefix) const {
  PackedStringArray out;
  for (const auto& p : vfs_.List(FromGd(prefix))) out.push_back(ToGd(p));
  return out;
}

PackedByteArray PesLibrary::read(const String& path) const {
  std::string err;
  PackedByteArray out;
  const auto file = vfs_.Read(FromGd(path), &err);
  if (!file) return out;
  out.resize(int64_t(file->size()));
  std::copy(file->begin(), file->end(), out.ptrw());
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

static pes::StadiumPack PackOf(const Dictionary& pack) { return {FromGd(pack["path"]), int(pack["slot"]), FromGd(pack["name"]), int(pack.get("old_number", 0))}; }

TypedArray<Dictionary> PesLibrary::stadium_packs(const String& folder) const {
  TypedArray<Dictionary> out;
  for (const pes::StadiumPack& pack : pes::FindStadiumPacks(FromGd(folder))) {
    Dictionary d;
    d["name"] = ToGd(pack.name);
    d["slot"] = pack.slot;
    d["old_number"] = pack.old_number;
    d["path"] = ToGd(pack.path);
    out.push_back(d);
  }
  return out;
}

Error PesLibrary::lay_stadium(const Dictionary& pack) {
  std::string err;
  if (pack.is_empty()) return vfs_.LayStadium(nullptr, &err) ? OK : FAILED;
  const pes::StadiumPack laid = PackOf(pack);
  if (vfs_.LayStadium(&laid, &err)) return OK;
  UtilityFunctions::push_error("the stadium pack does not load: ", ToGd(err));
  return ERR_CANT_OPEN;
}

Ref<Texture> PesLibrary::stadium_pack_picture(const Dictionary& pack) const {
  const pes::StadiumPack wanted = PackOf(pack);
  const std::string picture = "common/render/thumbnail/stadium/" + pes::StadiumFolderName(wanted.slot) + ".dds";
  pes::PesVfs alone;
  std::string err;
  return alone.LayStadium(&wanted, &err) && alone.Exists(picture) ? LoadPesTexture(alone, picture, &err) : Ref<Texture>();
}

}  // namespace godot
