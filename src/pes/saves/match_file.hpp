// A match file: everything a match is decided by, and what was done in it, so that it can be played again (docs/match-file.md).
// Its head is written as the match begins, then a line for each order as it is taken, so a file cut off plays up to there.
#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes/saves/team.hpp"

namespace pes::saves {

// Where the match began: PES's own start (its frame and its clock, both given to another such start), or a saved state, which only itself repeats.
struct MatchStart {
  bool pes = true;
  uint32_t frame = 0;
  uint64_t clock = 0;
  uint64_t state = 0;  // of a saved state: what it is, by its lists
  bool operator==(const MatchStart&) const = default;
};

struct MatchTeam {
  bool from_file = false;  // a team file or the EDIT folder gave it; else the install did
  std::string text;        // the team as a team file (docs/edit.md)
  bool operator==(const MatchTeam&) const = default;
};

struct MatchOrder {
  int frame = 0;
  std::string text;
  bool operator==(const MatchOrder&) const = default;
};

// The hash of where the ball and the men are (PlacesHash) after a frame.
struct MatchMark {
  int frame = 0;
  uint64_t places = 0;
  bool operator==(const MatchMark&) const = default;
};

struct MatchEnd {
  int frame = 0;
  std::array<uint8_t, 2> score{};
  std::optional<std::array<uint8_t, 2>> shoot_out;
  uint64_t places = 0;
  bool operator==(const MatchEnd&) const = default;
};

struct MatchFile {
  std::string program, system;  // the program's version; the system and its mathematics
  uint64_t image = 0;           // ImageId
  MatchStart start;
  uint64_t seed = 0;
  std::array<uint32_t, 3> officials{};  // the referee and his assistants
  std::string note;                     // why it may not repeat, "" when nothing speaks against it
  std::vector<std::pair<std::string, uint32_t>> settings;  // by their names in the match program
  std::array<MatchTeam, 2> teams;                          // home, away
  std::vector<MatchOrder> orders;
  std::vector<MatchMark> checks;
  std::optional<MatchEnd> end;
  bool operator==(const MatchFile&) const = default;
};

// The file up to and with the heading of its orders; then its lines.
std::string MatchFileHead(const MatchFile& match);
std::string MatchFileLine(const MatchOrder& order);
std::string MatchFileLine(const MatchMark& check);
std::string MatchFileLine(const MatchEnd& end);
// Empty, and `error` says why, when this is no match file of this version or it ends before the match began. A last line without its end of
// line was cut off and is left out.
std::optional<MatchFile> ReadMatchFile(std::string_view text, std::string* error);

// Why `match` cannot be repeated with this image and state, in one line; "" when it can.
std::string MatchRefusal(const MatchFile& match, uint64_t image, const MatchStart& state);
// What differs and may change the match, a line each.
std::vector<std::string> MatchNotes(const MatchFile& match, std::string_view program, std::string_view system);

// A repeated match against what was recorded. Give it every mark of the repeat; it answers with one line, once, at the recorded end, or at
// the last recorded mark of a file that was cut off.
class MatchComparison {
 public:
  explicit MatchComparison(const MatchFile& match);
  std::optional<std::string> At(const MatchEnd& here);
  // The last frame the file says anything about.
  int LastFrame() const { return last_; }
  bool Parted() const { return off_ != 0; }  // a mark was not met: this is another match

 private:
  const MatchFile& match_;
  int last_ = 0, off_ = 0;  // off_: the first recorded mark that was not met; 0: none
  bool told_ = false;
};

// The image by the sections that are the same in every dump of the game (tools/pes21_import/image_hashes.json); 0 when the file is no image.
uint64_t ImageId(const std::filesystem::path& image);
// A state directory: PES's own start's (tools/pes21_import/make_state.py writes imports.txt), else what its lists hold.
MatchStart StateOf(const std::filesystem::path& state);
// Where the ball and every man stand.
uint64_t PlacesHash(const pes::MatchFrame& frame);
// What a match file says of the match at a frame: its score and PlacesHash.
MatchEnd MarkOf(const pes::MatchFrame& frame);

// A team as a match file holds it: a team file without its first lines. Empty, and `error` says why, when the text is no team.
std::string MatchTeamText(const Team& team);
std::optional<Team> ReadMatchTeam(std::string_view text, std::string* error);

// A new file's path in `folder` for a match begun at `stamp` (YYYYMMDD-HHMMSS). Of the files this made before, only the newest keep - 1 stay,
// so that the new one makes `keep`; a file renamed or not of this format is never touched.
std::filesystem::path NewMatchFile(const std::filesystem::path& folder, const std::string& stamp, size_t keep);

}  // namespace pes::saves
