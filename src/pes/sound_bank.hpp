// PES's sounds: CRI ADX2 cue sheets (.acb, a tree of @UTF tables), their AFS2 waveform archives (embedded or .awb) and the HCA waveforms in
// them (docs/ports/pes-port-MatchAudio.md).
#pragma once

#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "pes/file_view.hpp"

namespace pes {

// An HCA 2.0 wave without a cipher, which is what this game's sound banks hold, decoded a block at a time. The bytes must outlive it.
class HcaWave {
 public:
  static constexpr int kBlockFrames = 1024, kMaxChannels = 4;
  HcaWave();
  HcaWave(HcaWave&&) noexcept;
  HcaWave& operator=(HcaWave&&) noexcept;
  ~HcaWave();
  bool Open(std::span<const uint8_t> hca, std::string* error);
  // out: kBlockFrames frames of `channels` interleaved samples, 1 full scale. Each block overlaps the one decoded before it: after a jump, the
  // block ahead of the wanted one goes first. false: a damaged block.
  bool Block(int block, float* out);

  int channels = 0, rate = 0, blocks = 0;
  int delay = 0;                         // frames at the start of block 0 that are not of the wave
  int64_t frames = 0;                    // of the wave
  int64_t loop_begin = 0, loop_end = 0;  // in its frames; loop_end 0: it does not loop

 private:
  struct State;
  std::unique_ptr<State> state_;
};

// A volume curve (CRI's AISAC): over a control that the game moves, or over the time since the track began.
struct SoundCurve {
  struct Point { float at, volume; uint16_t shape; };  // shape: the way to the next point, as the bank has it
  uint32_t control = 0;  // the control's id; of a curve over time, 0
  int start_ms = 0;      // of a curve over time: when it begins, from the cue's start
  std::vector<Point> points;
  float At(float x) const;
};

// Where a wave goes on PES's mixer, gathered from the commands on the way to it.
struct SoundRoute {
  float volume = 1;                           // product of the cue's volume commands
  std::vector<uint32_t> categories;           // PES2021.acf category ids
  std::vector<std::pair<int, float>> sends;   // bus, level
  std::vector<SoundCurve> controls, envelopes;  // over a control; over time
  int attack_ms = 0, release_ms = 0;            // the fade in, and out once it is stopped
};

class SoundBank {
 public:
  // awb: the sibling archive of an acb whose waves stream from one; empty otherwise.
  bool Open(std::vector<uint8_t> acb, FileView awb, std::string* error);
  bool Has(const std::string& cue) const { return cues_.count(cue) != 0; }

  std::optional<uint32_t> IndexOf(const std::string& cue) const;
  struct Length {
    std::optional<int64_t> ms;  // none: until it is stopped
    std::string link;           // instead: as long as this cue of another bank
  };
  Length LengthOf(const std::string& cue) const;  // of a cue the bank has
  struct Mark {  // what a sequence's track tells the game when it gets there
    int ms;
    uint32_t number;
    std::string text;
  };
  std::vector<Mark> Marks(const std::string& cue) const;
  struct Wave {
    int delay_ms;               // from the cue's start
    uint32_t id;                // unique in this bank
    std::span<const uint8_t> hca;
    SoundRoute route;
    std::string link;  // instead of a wave: a cue of another bank (an outside link)
  };
  // What one play of the cue sounds: every track of a layered cue, one of a random or sequential one (pick chooses it).
  // labels: those that hold for this play, of a cue whose tracks are chosen by a selector.
  std::vector<Wave> Cue(const std::string& name, uint32_t pick, std::span<const std::string> labels = {}) const;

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
  void Curves(const Table& of, uint32_t row, int start_ms, SoundRoute* route) const;
  using Archive = std::unordered_map<uint32_t, std::span<const uint8_t>>;
  static bool ParseArchive(std::span<const uint8_t> afs2, Archive* out);
  void Walk(uint32_t kind, uint32_t index, uint32_t pick, int delay_ms, int depth, SoundRoute route, std::span<const std::string> labels,
            std::vector<Wave>* out) const;

  std::vector<uint8_t> acb_;
  FileView awb_;
  Table cue_, synth_, sequence_, track_, event_, wave_, strings_, synthCommands_, sequenceCommands_, trackCommands_;
  Table aisac_, graph_;
  Archive memory_, stream_;
  Table links_;
  std::unordered_map<std::string, uint32_t> cues_;  // name -> row of the cue table
};

// PES's mixer (common/sound/menu/PES2021.acf): category volumes and the buses' levels in its first setting.
class SoundMix {
 public:
  bool Open(std::vector<uint8_t> acf, std::string* error);
  // The linear level a wave reaches the output with: its own volume, its categories', and its loudest send's
  // way to the master bus. The buses' effects are not run. controls: where the game has them (0 if it never set one).
  float Gain(const SoundRoute& route, const std::unordered_map<uint32_t, float>& controls = {}) const;
  // What the player has set for a category ("DefVol_Chant"), times the mixer's own; false: there is none of this name.
  bool SetVolume(const std::string& category, float level);
  uint32_t ControlId(const std::string& name) const;  // 0: PES has none of this name

 private:
  struct Category {
    float volume = 1, set = 1;
  };
  std::unordered_map<uint32_t, Category> categories_;
  std::unordered_map<std::string, uint32_t> category_ids_;
  std::unordered_map<std::string, uint32_t> controls_;
  std::vector<float> buses_;  // by bus number: the level from this bus to the output
};

}  // namespace pes
