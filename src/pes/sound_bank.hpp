// PES's sounds: CRI ADX2 cue sheets (.acb, a tree of @UTF tables), their AFS2 waveform archives (embedded or .awb) and the HCA waveforms in
// them (docs/ports/pes-port-MatchAudio.md).
#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <vector>

namespace pes {

struct Pcm {
  int channels = 0, rate = 0;
  std::vector<int16_t> samples;           // interleaved
  uint32_t loop_begin = 0, loop_end = 0;  // in frames; loop_end 0: the wave does not loop
};

// HCA 2.0 without a cipher, which is what this game's sound banks hold.
std::optional<Pcm> DecodeHca(std::span<const uint8_t> hca, std::string* error);

class SoundBank {
 public:
  // awb: the sibling archive of an acb whose waves stream from one; empty otherwise.
  bool Open(std::vector<uint8_t> acb, std::vector<uint8_t> awb, std::string* error);
  bool Has(const std::string& cue) const { return cues_.count(cue) != 0; }

  struct Wave {
    int delay_ms;               // from the cue's start
    uint32_t id;                // unique in this bank
    std::span<const uint8_t> hca;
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
  using Archive = std::unordered_map<uint32_t, std::span<const uint8_t>>;
  static bool ParseArchive(std::span<const uint8_t> afs2, Archive* out);
  void Walk(uint32_t kind, uint32_t index, uint32_t pick, int delay_ms, int depth, std::vector<Wave>* out) const;

  std::vector<uint8_t> acb_, awb_;
  Table cue_, synth_, sequence_, track_, event_, wave_, strings_;
  Archive memory_, stream_;
  std::unordered_map<std::string, uint32_t> cues_;  // name -> row of the cue table
};

}  // namespace pes
