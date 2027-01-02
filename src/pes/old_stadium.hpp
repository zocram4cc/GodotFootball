// Stadiums of PES 2015 to 2017 (docs/re/pes-old-stadium.md): "model/bg/stadium/stNNN/" with .model, .mtl, .xml and .dds in place of Fox's packs.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "pes/stadium.hpp"
#include "pes/vfs.hpp"

namespace pes {

// Where the old games' "model/bg/..." lies in the file system.
inline constexpr const char* kOldStadiumRoot = "common/bg/";
std::string OldStadiumFolder(int number);  // "common/bg/model/bg/stadium/st002/"
std::string OldAudienceArea(int number);   // its crowd's audiarea.bin
// A path as the old files write it: "./x" beside the file it stands in, "model/..." from the root.
std::string OldPath(const std::string& written, const std::string& folder);

// The class of a part that is a pitch of the stadium's own design, in place of this game's grass.
inline constexpr const char* kOldPitchClass = "OldPitch";

// Its models for a time of day and a weather, and its screens'. None of them: nullopt.
std::optional<std::vector<PlacedModel>> LoadOldStadium(const PesVfs& vfs, int number, int weather, bool night, std::string* error);

// Its light_config: the sun of the day, as the light pictures on its walls were made with.
struct OldStadiumLight {
  Vec3 sun_travel = {0, -1, 0};
  Vec3 sun_colour = {0, 0, 0};  // black at night
  float least_exposure = 0, most_exposure = 0;  // 0: the file does not say
};
OldStadiumLight LoadOldStadiumLight(const PesVfs& vfs, int number, int weather, bool night);

}  // namespace pes
