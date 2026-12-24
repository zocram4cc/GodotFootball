// PES's sounds: CRI ADX2 cue sheets (.acb, a tree of @UTF tables), their AFS2 waveform archives (embedded or .awb) and the HCA waveforms in
// them (docs/ports/pes-port-MatchAudio.md).
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace pes {

struct Pcm {
  int channels = 0, rate = 0;
  std::vector<int16_t> samples;           // interleaved
  uint32_t loop_begin = 0, loop_end = 0;  // in frames; loop_end 0: the wave does not loop
};

// HCA 2.0 without a cipher, which is what this game's sound banks hold.
std::optional<Pcm> DecodeHca(std::span<const uint8_t> hca, std::string* error);

// Where a wave goes on PES's mixer, gathered from the commands on the way to it.
struct SoundRoute {
  float volume = 1;                           // product of the cue's volume commands
  std::vector<uint32_t> categories;           // PES2021.acf category ids
  std::vector<std::pair<int, float>> sends;   // bus, level
};

class SoundBank {
 public:
  // awb: the sibling archive of an acb whose waves stream from one; empty otherwise.
  bool Open(std::vector<uint8_t> acb, std::vector<uint8_t> awb, std::string* error);
  bool Has(const std::string& cue) const { return cues_.count(cue) != 0; }

  std::optional<uint32_t> IndexOf(const std::string& cue) const;
  struct Length {
    std::optional<int64_t> ms;  // none: until it is stopped
    std::string link;           // instead: as long as this cue of another bank
  };
  Length LengthOf(const std::string& cue) const;  // of a cue the bank has
  struct Wave {
    int delay_ms;               // from the cue's start
    uint32_t id;                // unique in this bank
    std::span<const uint8_t> hca;
    SoundRoute route;
    std::string link;  // instead of a wave: a cue of another bank (an outside link)
  };
  // What one play of the cue sounds: every track of a layered cue, one of a random or sequential one (pick chooses it).
  std::vector<Wave> Cue(const std::string& name, uint32_t pick) const;

 private:
  struct Table {
    struct Column { std::string name; uint8_t type, storage; uint32_t at; };  // at: in the row, or in the table for a constant
    std::span<const uint8_t> bytes;
    std::vector<Column> columns;
    uint32_t rows = 0, rows_at = 0, row_size = 0, strings_at = 0, data_at = 0;
    bool Parse(std::span<const uint8_t> utf);
    const uint8_t* Value(uint32_t row, const char* column, uint8_t* type) const;
    uint32_t Int(uint32_t row, const char* column, uint32_t otherwise = 0) const;
    std::string Str(uint32_t row, const char* column) const;
    std::span<const uint8_t> Data(uint32_t row, const char* column) const;
  };
  friend class SoundMix;
  static void Apply(const Table& commands, uint32_t row, SoundRoute* route);
  using Archive = std::unordered_map<uint32_t, std::span<const uint8_t>>;
  static bool ParseArchive(std::span<const uint8_t> afs2, Archive* out);
  void Walk(uint32_t kind, uint32_t index, uint32_t pick, int delay_ms, int depth, SoundRoute route, std::vector<Wave>* out) const;

  std::vector<uint8_t> acb_, awb_;
  Table cue_, synth_, sequence_, track_, event_, wave_, strings_, synthCommands_, sequenceCommands_, trackCommands_;
  Archive memory_, stream_;
  Table links_;
  std::unordered_map<std::string, uint32_t> cues_;  // name -> row of the cue table
};

// PES's mixer (common/sound/menu/PES2021.acf): category volumes and the buses' levels in its first setting.
class SoundMix {
 public:
  bool Open(std::vector<uint8_t> acf, std::string* error);
  // The linear level a wave reaches the output with: its own volume, its categories', and its loudest send's
  // way to the master bus. The buses' effects are not run.
  float Gain(const SoundRoute& route) const;

 private:
  std::unordered_map<uint32_t, float> categories_;
  std::vector<float> buses_;  // by bus number: the level from this bus to the output
};

}  // namespace pes
