#pragma once

// FixDemo cut file (.fdc) reader: the container, the cut block's records (Camera and Timing decoded,
// every record's bytes claimed by its size) and its embedded resources. Layout and oracle:
// docs/re/pes-re-fdc-format.md. The coverage rule mirrors tools/dev/cutscene/fdc_parse.py
// (CutsceneSelect branch): every byte of a file is claimed once, or is a zero pool/padding byte.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "pes/vfs.hpp"

namespace pes::fdc {

// Record type bytes (docs/re/pes-re-fdc-format.md §2.1). 99 is the editor-disabled record.
inline constexpr uint8_t kCut = 0, kEnv = 1, kTiming = 2, kEffect = 3, kHuman = 4, kObject = 5, kCamera = 6,
                         kFunction = 7, kHumanControl = 8, kDisabled = 99;

// Nominal record size of a type byte, or 0 for a byte the loader does not know.
uint32_t NominalSize(uint8_t type);

struct Resource {
  std::string name;             // the entry's name (cpk path)
  bool external = false;        // size == 4: a stub that names a VFS file
  std::string vfsPath;          // external: the name with its leading cpk_dat/ stripped
  std::vector<uint8_t> data;    // embedded: the bytes
};

// Type 6, 284 bytes. Offsets from the record start.
struct CameraRecord {
  uint32_t key = 0;                      // +0x00: the map key (FUN_141f369f0 compares it)
  float startTime = 0;                   // +0x04: startCutTime, in 1/60 s ticks (docs; see report §3)
  uint16_t originalCameraId = 0;         // +0x08
  uint16_t envDataId = 0;                // +0x0a
  std::string animePath;                 // +0x0c char[128]: the CANM clip, "<cat>/canm/<clip>.canm"
  float animeStartTime = 0;              // +0x8c
  float nearClip = 0;                    // +0x90: overrides the clip's near channel
  float farClip = 0;                     // +0x94: overrides the clip's far channel
  float nearClipScale = 0;               // +0x98
  float correctRateForHeight = 0;        // +0xa0
  uint8_t timeMode = 0;                  // +0x9c: 0 = the player clock as is, else relative to startTime (0x141f421bb)
  uint8_t loop = 0;                      // +0x9d: wrap the frame at the clip length (0x141f7b4a0 +0x208)
  uint8_t useCutOffset = 0;              // +0xa6: the player's cut offset applies (0x141f39e56)
  uint32_t functionNo = 0;               // +0xa8
  std::array<uint8_t, 4> targetBytes{};  // +0xb0 raw: targetKind and targetNo[3] (0xff = none)
  uint32_t zoomingTimeRate = 0;          // +0xb4
  std::array<int32_t, 8> zoom{};         // +0xb8: ZOOM_HEADUP..FULLSHOT_X4, ticks, -1 = off
  // The record's bytes as stored (284): the procedural camera engine 0x141F7BFE0 reads the record in this layout through
  // FixDemoCamera+0x130 (mode +0xB0, target +0xB1, zoom stages +0xB8.., style bytes +0xD8..+0xEE, floats +0xFC..+0x114).
  std::vector<uint8_t> raw;
};

// Type 5, 444 bytes.
struct ObjectRecord {
  std::string model;                     // +0x20 char[128]: the .fpk, without the platform's folder; none: a ball
  std::string skeleton;                  // +0xa0 char[128]: none: it stands still
};

// Type 2, 92 bytes.
struct TimingRecord {
  uint32_t word0 = 0;                    // +0x00: type in the high 16 bits, id in the low 16 (INF)
  float startTime = 0, endTime = 0;      // +0x04, +0x08: ticks
  int32_t targetNo = 0, paramNo1 = 0, paramNo2 = 0;  // +0x0c, +0x10, +0x14
  float value = 0;                       // +0x18
  std::string actionName;                // +0x1c char[64]: e.g. demo_goal_level3
};

// Type 0, 64 bytes: the placement fields the player reads at cut start (0x141F2E11C..: the map node's +0x49 =
// record +0x19, +0x4C = +0x1C, +0x58 = +0x28, +0x5C = +0x2C; the node base is record - 0x30).
struct CutRecord {
  int32_t id = 0;                        // +0x00: the player's cut map key
  // The cut start 0x141F2DD80 (lines 184-185): player+0x70 (the clock's start jump) becomes the larger of its value and
  // node+0x34 = record +0x04. Ticks of 1/60 s.
  float startTime = 0;                   // +0x04
  // The step length (0x141F2DD80 -> player+0x64, lines 195-199 of its decompile): node +0x38/+0x3C = record +0x08/+0x0C,
  // node +0x40 = +0x10 (player+0xAA8 speed); the node base is record - 0x30. Ticks of 1/60 s.
  float minTime = 0, maxTime = 0;        // +0x08, +0x0C
  float playSpeed = 0;                   // +0x10
  uint32_t functionNo = 0;               // +0x38: the function-number term 0x141F31D80 may override min/max (not decoded)
  bool useOffset = false;                // +0x19
  std::array<float, 3> offsetPos{};      // +0x1C
  float offsetRotYDeg = 0;               // +0x28
  bool offsetFlipX = false;              // +0x2C
};

struct Coverage {
  size_t gapBytes = 0;                   // unclaimed, non-padding bytes
  size_t padBytes = 0;                   // zero bytes in the block's pool tail, unreferenced
  size_t overlapBytes = 0;               // bytes claimed twice
  std::vector<size_t> gapOffsets;        // the first gaps, for diagnosis (at most 8)
};

struct File {
  std::string name;                      // the cut block's own path (entry 0)
  std::vector<Resource> resources;       // entries 1..n-1
  std::vector<uint8_t> recordTypes;      // one per cut-block record, table order
  std::vector<CameraRecord> cameras;     // type 6, table order
  std::vector<CutRecord> cuts;           // type 0, table order
  std::vector<TimingRecord> timings;     // type 2, table order
  std::vector<ObjectRecord> objects;     // type 5, table order
  Coverage coverage;

  bool Consumed() const { return coverage.gapBytes == 0 && coverage.overlapBytes == 0; }
  bool HasRecordType(uint8_t type) const;
};

// Parses one .fdc. Returns false with *err set when a structure points outside the file or a record
// type is unknown. A file that parses but leaves bytes unclaimed returns true with Consumed() false.
bool Parse(const std::vector<uint8_t>& bytes, File* out, std::string* err);

// Every cut_data/*.fdc under common/demo/fixdemo in the mounted VFS, original-case paths.
std::vector<std::string> ListCutFiles(const PesVfs& vfs);

}  // namespace pes::fdc
