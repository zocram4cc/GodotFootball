// Which cue PES's sound plays: the condition trees of common/sound/config/Se/se_config.bin, asked about one frame of the match's records
// (docs/ports/pes-port-MatchAudio.md).
#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "pes/match_frame.hpp"

namespace pes {

struct SoundCue {
  std::string cue;
  std::string target;  // PES's position of it: SE_BALL_POS, SE_BALL_BOUND_POS, SE_REFEREE_POS, ...
};

class SoundRules {
 public:
  // config: se_config.bin as the game's files hold it.
  bool Load(std::span<const uint8_t> config, std::string* error);
  // What the trees say for this frame: every touch, a bounce, and the referee's whistle.
  std::vector<SoundCue> Frame(const MatchSound& frame) const;
  // Where the trees have this cue sound; empty: they do not name it.
  std::string Target(const std::string& cue) const;

 private:
  struct Condition { std::string name; std::vector<std::string> args; };
  struct Node {
    std::string cue, target;  // a leaf's
    std::vector<std::vector<Condition>> groups;  // any group, all of its conditions
    std::vector<uint32_t> children;
  };
  struct Tree { std::string name; uint32_t root = 0; };
  bool Walk(uint32_t node, const MatchSound& frame, const SoundTouch* touch, std::vector<SoundCue>* out) const;
  void Ask(const char* tree, const MatchSound& frame, const SoundTouch* touch, std::vector<SoundCue>* out) const;

  std::vector<Node> nodes_;
  std::vector<Tree> trees_;
};

}  // namespace pes
