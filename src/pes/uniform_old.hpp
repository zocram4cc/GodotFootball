// How PES 14 to 17 puts a man together, from their own XML files (docs/re/pes-old-looks.md).
#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "pes/uniform.hpp"
#include "pes/vfs.hpp"

namespace pes {

// The PES version of an install, from its program's name (PES2014.exe to PES2021.exe); nullopt when it has none.
std::optional<int> InstallVersion(const std::string& root);

// One <model> of PES's XML files: a .model with its .mtl, and the part of the man it is (the program's name for it).
// Both paths start "model/character/".
struct OldPart {
  std::string type, model, material;
};

// One of PES's XML files: character_config, uniform_config, face_config, hand_config, a face.xml or a glove.xml.
struct OldConfig {
  std::vector<OldPart> parts;                                          // outside any block
  std::map<std::pair<std::string, int>, std::vector<OldPart>> blocks;  // <shirt id="1">: {"shirt", 1}
  std::map<int, std::string> skins;                                    // skin colour -> texture
  std::string hands;                                                   // hand_config.xml: the XML that lists the hands
  std::vector<uint8_t> faceDiff;                                       // a face.xml's <dif>: a FACE block
};
// `folder` is the file's own under model/character/ ("uniform/"), where "./" starts.
OldConfig ParseOldConfig(std::string_view xml, const std::string& folder);

// The stock parts PES draws of a man in this kit with this look: body, shirt, shorts, socks, collar, sleeves.
std::vector<OldPart> OldStockParts(const OldConfig& character, const OldConfig& uniform, const KitConfig& kit, const PlayerLook& look);
// Those with a face folder's entries on them: one of a stock part's type takes its place, the rest are added.
std::vector<OldPart> OldWithFace(std::vector<OldPart> stock, const std::vector<OldPart>& face);

// A man of an older install: what to draw of him.
struct OldDressing {
  std::vector<OldPart> parts;
  std::string bodySkin, headSkin;  // "" when the install names none for his colour
  std::vector<uint8_t> faceDiff;   // empty without one
  bool madeFace = false;           // no face folder: his head is one of the face editor's, which `parts` leaves out
};

// The user's install of PES 14 to 17, mounted as the game reads it.
class OldInstall {
 public:
  static std::optional<OldInstall> Open(const std::string& root, std::string* error);
  int version() const { return version_; }
  const PesVfs& vfs() const { return vfs_; }
  // The file's content, unpacked when it is WESYS-packed.
  std::optional<std::vector<uint8_t>> Read(const std::string& path, std::string* error) const;
  // The VFS path of "model/character/...", with "*" for win32 and u0<team>p0 for the worn kit (`kitFile`, "u0711p2"); "" when the
  // install has no such file. character1/, PES's updates, comes before character0/.
  std::string Find(std::string_view path, const std::string& kitFile = {}) const;
  std::optional<KitConfig> Kit(int teamId, int kitIndex, bool goalkeeper, std::string* error) const;
  OldDressing Dress(const KitConfig& kit, const PlayerLook& look, int playerId) const;

 private:
  OldConfig Config(std::string_view path) const;  // empty when the install has none

  PesVfs vfs_;
  int version_ = 0;
  OldConfig character_, uniform_, face_, hands_;
  BootsList boots_;
};

}  // namespace pes
