#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <shared_mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "pes/cpk.hpp"
#include "pes/stadium_pack.hpp"

namespace pes {

// The PES 2021 file system as the game sees it: the game's own cpks, Data/ then download/ (the later cpk
// winning on equal paths, so download/ beats Data/ as PES does). With VfsOptions::sider, sider's live layer
// answers first: the Lua modules of sider.ini (first listed module that has the file wins), then its cpk.root
// folders (first listed wins). Paths are case-insensitive, '/'-separated, no leading '/'.
struct VfsOptions {
  // sider's live layer. Off by default: GF resolves files as stock PES does (owner ruling 30-10-26). Tools that
  // must see what sider serves opt in.
  bool sider = false;
  // The gameplay mod GameplayLoader.lua answers for: a sider selection, so it needs sider. PES re-rolls its
  // choice at every match when is_random_gameplay_mod_enabled is set (os.clock seeded), so GF takes it as an
  // input. Unset = "No Mod": the loader answers nothing and the game's own cpks decide.
  std::optional<std::string> gameplayMod;
};

class PesVfs {
 public:
  bool Mount(const std::string& root, std::string* error, const VfsOptions& options = {});
  bool Exists(const std::string& path) const;
  std::optional<uint64_t> Size(const std::string& path) const;  // decompressed size
  std::optional<std::vector<uint8_t>> Read(const std::string& path, std::string* error) const;
  std::optional<FileView> View(const std::string& path, std::string* error) const;  // CpkArchive::View
  // Original-case paths of every file whose folded path starts with the folded prefix.
  std::vector<std::string> List(const std::string& prefix) const;
  // A stadium pack in front of the install's files of its slot, in place of the one laid before; null: none. What the pack lacks is still the
  // install's, but for what PES adds to its own scene by time of day and weather, when the pack has a scene of its own. Threads may be reading.
  bool LayStadium(const StadiumPack* pack, std::string* error);
  int OldStadium() const { return old_stadium_; }  // the laid one's number in its own game, if it is of PES 2015 to 2017; else 0
  const std::string& MountReport() const { return report_; }
  const std::string& Root() const { return root_; }
  // The gameplay mod GameplayLoader.lua has selected for this mount ("No Mod" = none).
  const std::string& GameplayMod() const { return gameplayMod_; }

  static std::string Fold(const std::string& path);

 private:
  static constexpr int32_t LOOSE = -1, PACK_FILE = -2;
  struct Source {
    int32_t archive;  // index into archives_, or LOOSE, or PACK_FILE
    uint32_t entry;   // entry index in that archive, or index into loose_ or pack_files_
  };
  void Add(const std::string& path, Source source);
  void MountCpk(const std::string& file, const std::string& label);
  // `accept` (optional) keeps a file only when it returns true for the root-relative path.
  void MountLooseRoot(const std::string& dir, const std::function<bool(const std::string&)>& accept = {},
                      const std::string& label = "sider");
  // sider.ini modules, listed order; mounts so the first listed answers first.
  void MountData();
  void MountDownload();
  // sider's layer (vfs_sider.cpp).
  bool MountSider(const VfsOptions& options, std::string* error);
  void MountCpkRoots(const std::vector<std::string>& roots);
  bool MountModules(const std::vector<std::string>& modules, const VfsOptions& options, std::string* error);
  bool MountGameplayLoader(const std::string& source, const std::string& label, const VfsOptions& options, std::string* error);
  void MountNetblock(const std::string& source, const std::string& label);
  const std::string& OriginalPath(const Source& s) const;
  std::optional<std::vector<uint8_t>> ReadNow(const std::string& path, std::string* error) const;  // under laying_

  std::string root_, report_, gameplayMod_ = "No Mod";
  std::vector<CpkArchive> archives_;
  std::vector<std::string> loose_;  // root-relative original path
  std::vector<std::string> looseRoots_;
  std::vector<uint32_t> looseRootOf_;
  std::unordered_map<std::string, Source> index_;
  std::vector<StadiumPackFile> pack_files_;  // of the laid stadium's folder
  std::vector<std::pair<std::string, std::optional<Source>>> covered_;  // what the laid stadium stands in front of, newest last
  std::unique_ptr<std::shared_mutex> laying_ = std::make_unique<std::shared_mutex>();
  int old_stadium_ = 0;
  size_t archives_below_ = 0;  // how many there are without the laid stadium's
};

}  // namespace pes
