// Our SYSTEM file, system.conf (docs/system-file.md): every setting of the game and the match program, in plain words. The order a
// setting is taken in: the option on the command line, then this file, then PES's own default.
#pragma once

#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace pes::saves {

// One setting. `name` is what the file calls it under `section`; `key` is what the game calls it (the match program's option where
// there is one). A value is one of `words` (the game takes its place among them, from 0), a number from `first` to `last` with
// `alias` standing for `aliased`, or a text. "default" leaves the setting to PES.
struct SystemSetting {
  std::string_view section, name, key;
  enum Kind { kWords, kNumber, kText, kKey } kind;
  std::span<const std::string_view> words;
  long first = 0, last = 0;
  std::string_view alias;
  long aliased = 0;
  std::string_view fallback;  // what a new file says
  std::string_view help;      // the comment a new file gives it
};
std::span<const SystemSetting> SystemSettings();

class SystemFile {
 public:
  // The file's settings. `told` gets one line for everything that is not taken: the setting then has its default.
  static SystemFile Read(std::string_view text, std::vector<std::string>* told);
  // A file that names every setting, with its choices; `note`, when there is one, is one more line of its head.
  static SystemFile New(std::string_view note = {});

  // What the file says, in the game's terms: the word's place or the number, or the text. Empty when it says nothing or "default".
  std::optional<std::string> Value(std::string_view key) const;
  // Puts a value, in the same terms, where the file has the setting, or adds it to its section; the rest of the file stays as it is.
  // False when there is no such setting or value, or the file is not one this game writes (another version or kind).
  bool Set(std::string_view key, std::string_view value);

  std::string Text() const;
  bool Writable() const { return writable_; }

 private:
  struct Line {
    std::string text;
    int setting = -1;    // in SystemSettings(), when the line sets one
    std::string value;   // in the game's terms; empty for "default" or a value that was not taken
  };
  const Line* Find(std::string_view key) const;

  std::vector<Line> lines_;
  bool writable_ = true;
};

}  // namespace pes::saves
