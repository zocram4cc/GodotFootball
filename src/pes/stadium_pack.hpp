// Stadiums beyond those of the install: folders as the packs come (a note.txt with slot and name, "#Win" and the rest beside it), and .cpk files.
// Each is made for one of PES's numbers. It stands in for that stadium while it is played in, so any number of them may share one.
#pragma once

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace pes {

// What an old game's stadium stands in for: PES's own default, Konami Stadium.
inline constexpr int kOldStadiumSlot = 29;

struct StadiumPack {
  std::string path;  // its folder, or the .cpk it lies in
  int slot = 0;      // PES's stadium it stands in for
  std::string name;
  int old_number = 0;  // not 0: a stadium of PES 2015 to 2017 (old_stadium.hpp), by its number there
};

// Every pack in the folder or below it, in the order of their names, no two of which are the same.
std::vector<StadiumPack> FindStadiumPacks(const std::string& folder);

// "st043"
std::string StadiumFolderName(int slot);

// A folder's files as the game would find them: a path of the game, and the files it is made of. More than one, or a `member`: an .fpk that the pack
// has only taken apart ("x_fpk_extracted/").
struct StadiumPackFile {
  struct Part {
    std::string member;  // its path within the .fpk
    std::filesystem::path file;
  };
  std::string path;
  std::vector<Part> parts;
};
std::vector<StadiumPackFile> StadiumPackFiles(const StadiumPack& pack);

// The other .cpk files in the folder of this one, the last by name first.
std::vector<std::string> CpksBeside(const std::string& cpk);

// Where the game finds a file of an old pack ("common/bg/model/bg/..."), or "" for one that is no part of a stadium.
std::string OldStadiumPath(const std::string& packed);

}  // namespace pes
