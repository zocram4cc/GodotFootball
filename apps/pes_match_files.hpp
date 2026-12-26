// The game's files, read out of the install for PES, and the work PES's file threads would do between two frames.
#pragma once
#include <cstdint>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

#include "pes/match_frame.hpp"
#include "pes/vfs.hpp"
#include "pes_match_debug.hpp"
#include "pes_native.hpp"

class GameFiles : public PesFileSource {
 public:
  struct Asked {  // the vtable the finished object has: another one there later means it was given back
    uint64_t handle, vtable;
    std::string path;
  };

  void Mount(const char* root);
  // A file the install lacks is never read: PES waits for it as long as it would for a slow disk, and goes on without it.
  void Queue(uint64_t handle, const char* path);
  static const char* InPacks(const char* path);  // without what PES puts before a file of its packs
  // From now on the file at `path` reads as if it said `now` where the install's says `was`.
  void Change(std::string path, std::string was, std::string now) { changes_.push_back({std::move(path), std::move(was), std::move(now)}); }
  bool Exists(const char* path) const { return vfs_.Exists(Installed(InPacks(path))); }
  bool Drop(uint64_t handle);  // PES cannot wait for it to be read between two frames; false: there is none, or the install lacks it
  std::vector<Asked> Take() { return std::exchange(waiting_, {}); }
  void Wait(Asked file) { waiting_.push_back(std::move(file)); }
  std::vector<uint64_t>& Absent() { return absent_; }  // files the install lacks that may still stand in the reader's list
  void TellCuts(pes::MatchCuts& cuts);
  MatchRun Report(float frame_ms) const;

  int64_t Size(const char* path) override;
  int64_t Read(const char* path, uint64_t offset, uint8_t* dst, uint64_t n) override;

 private:
  // The commentary's files are asked for in the folder "xxx", which stands for its language: the install has one of them.
  std::string Installed(const std::string& path) const { return path.starts_with("xxx/") ? language_ + path.substr(3) : path; }
  bool Load(const char* path);
  pes::PesVfs vfs_;
  struct Changed { std::string path, was, now; };
  std::vector<Changed> changes_;
  bool mounted_ = false;
  std::vector<Asked> waiting_;
  std::vector<uint64_t> absent_;
  std::string lacking_, scene_file_, language_;
  std::deque<std::string> opened_;  // cut files no frame has told of yet
  std::string loaded_;
  std::vector<uint8_t> bytes_;
};

extern GameFiles g_files;

// Before each frame: everything PES's own threads and main loop would have done with files since the last one.
void ReadFiles();
