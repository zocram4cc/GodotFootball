#include "gdext/pes_system_file.hpp"

#include <godot_cpp/classes/dir_access.hpp>
#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "gdext/pes_library.hpp"
#include "pes/saves/team.hpp"

namespace godot {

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
    file_ = pes::saves::SystemFile::New();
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
