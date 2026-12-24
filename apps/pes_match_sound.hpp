#pragma once

#include <cstdint>
#include <cstdio>
#include <deque>
#include <string>
#include <utility>
#include <vector>

#include "pes_match_teams.hpp"

// PES's running sounds, in the place of its audio middleware (docs/ports/pes-port-MatchAudio.md): what PES starts gets a handle, plays for as long as
// its cue is in PES's own open cue sheet, and can be asked for, changed and stopped as in PES. Godot is told of it and makes it heard.
struct SoundEvent {
  enum Kind : uint32_t { kStart, kStop, kVolume, kControl } kind;
  uint64_t handle;   // PES's, of one sound: what PES asks of all or of a group is one event for each that plays
  float volume;      // kVolume, kControl: the new value; kStart: 1, an order has no volume
  int32_t ms;        // the way to it; kStart: the fade in; kStop: the fade out, 0 the cue's own release, -1 none at all
  std::string name;  // kStart: the cue; kControl: the AISAC control
  std::vector<std::pair<std::string, std::string>> labels;  // kStart: selector and label ("Match_Cheer", "Rival"), which choose among a cue's tracks
};
std::deque<SoundEvent>& SoundEvents();     // in order, for the reader to take; a sound that ends by itself is not in it
std::vector<std::string> OpenSoundBanks();  // the names of PES's open cue sheets ("SE_Movement" is SE_Movement.acb), the newest first
void SetSoundFrame(int frame);             // before each frame: how far the sounds have played
void TellMarks(PesCall call);              // and what their tracks tell PES on the way (the crowd's chant waits for the goal's timetable)
void WriteSounds(FILE* to);                // what plays, for a saved state
void ReadSounds(FILE* from);               // and from there: each sound comes as a start, with its levels behind it
