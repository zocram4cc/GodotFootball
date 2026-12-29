#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <optional>

#include "pes/saves/system_file.hpp"

namespace godot {

// system.conf on the disk, for Godot: the reader and writer are pes::saves::SystemFile's.
class PesSystemFile : public RefCounted {
  GDCLASS(PesSystemFile, RefCounted)

 public:
  // Reads the file; where there is none, makes it with every setting in it.
  Error open(const String& path);
  // What was not taken from the file, one line each.
  PackedStringArray problems() const { return problems_; }
  // What the file says, a word as its place among the choices; "" when it leaves the setting to PES.
  String value(const String& key) const;
  // Puts the value into the file and writes it; "" leaves the setting to PES.
  Error put(const String& key, const String& value);
  // The PES version a team file's `models` line names (14 to 21); 0 when it says none or the file cannot be read.
  int team_models(const String& team_file) const;

 protected:
  static void _bind_methods();

 private:
  Error Save() const;

  String path_;
  std::optional<pes::saves::SystemFile> file_;
  PackedStringArray problems_;
};

}  // namespace godot
