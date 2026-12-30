#include "gdext/pes_system_file.hpp"

#include <cstdlib>
#include <fstream>
#include <iterator>

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "gdext/pes_library.hpp"
#include "pes/saves/pes_system.hpp"
#include "pes/saves/team.hpp"

namespace godot {
namespace {

// The user's documents, as make_state.py finds them: Windows keeps the folder where the user has put it.
std::filesystem::path Documents() {
#ifdef _WIN32
  const std::string folder = FromGd(OS::get_singleton()->get_system_dir(OS::SYSTEM_DIR_DOCUMENTS));
  return std::filesystem::path(std::u8string(folder.begin(), folder.end()));
#else
  const char* home = std::getenv("HOME");
  return std::filesystem::path(home ? home : ".") / "Documents";
#endif
}

// The system.conf of a first start: with PES 2021's own settings where the user has a save of them.
pes::saves::SystemFile FirstFile() {
  const std::filesystem::path save = pes::saves::PesSavesFolder(Documents()) / "SYSTEM00000000";
  std::ifstream in(save, std::ios::binary);
  if (!in) return pes::saves::SystemFile::New();
  const std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
  const std::u8string name = save.u8string();
  const std::string from(name.begin(), name.end());
  std::string why;
  if (std::optional<pes::saves::SystemFile> file = pes::saves::NewFromPesSystem(bytes, from, &why)) return *std::move(file);
  UtilityFunctions::push_warning(ToGd("PES 2021's settings were not taken from " + from + ": " + why + "; system.conf starts with the usual ones"));
  return pes::saves::SystemFile::New();
}

}  // namespace

void PesSystemFile::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "path"), &PesSystemFile::open);
  ClassDB::bind_method(D_METHOD("problems"), &PesSystemFile::problems);
  ClassDB::bind_method(D_METHOD("value", "key"), &PesSystemFile::value);
  ClassDB::bind_method(D_METHOD("put", "key", "value"), &PesSystemFile::put);
  ClassDB::bind_method(D_METHOD("team_models", "path"), &PesSystemFile::team_models);
}

Dictionary PesSystemFile::team_models(const String& path) const {
  std::vector<std::string> errors, warnings;  // the match program reads the same files and tells them
  std::vector<pes::saves::Team> teams;
  if (DirAccess::dir_exists_absolute(path)) {
    teams = pes::saves::ReadEditFolder(FromGd(path), &errors, &warnings);
  } else if (const Ref<FileAccess> in = FileAccess::open(path, FileAccess::READ); in.is_valid()) {
    teams = pes::saves::ReadTeamFiles(FromGd(in->get_as_text()), &errors, &warnings);
  }
  Dictionary models;
  for (const pes::saves::Team& team : teams)
    if (team.models) models[int64_t(team.number)] = int64_t(team.models);
  return models;
}

Error PesSystemFile::open(const String& path) {
  path_ = path;
  problems_.clear();
  if (!FileAccess::file_exists(path)) {
    file_ = FirstFile();
    return Save();
  }
  const Ref<FileAccess> in = FileAccess::open(path, FileAccess::READ);
  if (in.is_null()) return FileAccess::get_open_error();
  std::vector<std::string> told;
  file_ = pes::saves::SystemFile::Read(FromGd(in->get_as_text()), &told);
  for (const std::string& line : told) problems_.push_back(ToGd(line));
  return OK;
}

String PesSystemFile::value(const String& key) const {
  const std::optional<std::string> value = file_ ? file_->Value(FromGd(key)) : std::nullopt;
  return value ? ToGd(*value) : String();
}

Error PesSystemFile::put(const String& key, const String& value) {
  if (!file_) return ERR_UNCONFIGURED;
  const std::string before = file_->Text();
  if (!file_->Set(FromGd(key), FromGd(value))) return ERR_INVALID_PARAMETER;
  return file_->Text() == before ? OK : Save();
}

// Beside the file and over it, so that a game that dies meanwhile leaves the old one.
Error PesSystemFile::Save() const {
  const String beside = path_ + String(".new");
  {
    const Ref<FileAccess> out = FileAccess::open(beside, FileAccess::WRITE);
    if (out.is_null()) return FileAccess::get_open_error();
    out->store_string(ToGd(file_->Text()));
    if (out->get_error() != OK) return out->get_error();
  }
  return DirAccess::rename_absolute(beside, path_);
}

}  // namespace godot
