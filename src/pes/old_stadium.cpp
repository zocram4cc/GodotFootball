#include "pes/old_stadium.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <regex>

#include "pes/inflate.hpp"

namespace pes {
namespace {

constexpr const char* kPitchList = "pitch_s";  // summer's; winter's grass is this game's

std::string TextOf(const PesVfs& vfs, const std::string& path) {
  std::string error;
  auto file = vfs.Exists(path) ? vfs.Read(path, &error) : std::nullopt;
  if (file && IsWesys(*file)) file = UnwrapWesys(*file, path.c_str(), &error);
  return file ? std::string(file->begin(), file->end()) : std::string();
}

std::string Attribute(const std::string& tag, const std::string& name) {
  std::smatch m;
  return std::regex_search(tag, m, std::regex("\\s" + name + "\\s*=\\s*\"([^\"]*)\"")) ? m[1].str() : std::string();
}

std::vector<std::string> Tags(const std::string& text, const std::string& name) {
  const std::regex tag("<" + name + "\\s[^>]*>");
  std::vector<std::string> out;
  for (std::sregex_iterator it(text.begin(), text.end(), tag), end; it != end; ++it) out.push_back(it->str());
  return out;
}

// StadiumModel's kind and direction (PesMatch::stand_shown) of "bg_front_lower".
void Stand(const std::string& type, PlacedModel* model) {
  enum { kGame = 14, kScene = 15, kAlways = 17, kNoSide = 5 };
  static constexpr const char* kSides[] = {"front", "back", "left", "right", "center"};
  static constexpr const char* kTiers[] = {"lower", "middle", "upper"};
  model->direction = kNoSide;
  model->kind = type == "bg_game" ? kGame : type == "bg_demo" ? kScene : kAlways;
  for (uint32_t side = 0; side < std::size(kSides); ++side)
    for (uint32_t tier = 0; tier < std::size(kTiers); ++tier)
      if (type == std::string("bg_") + kSides[side] + "_" + kTiers[tier]) model->kind = tier, model->direction = side;
}

// Which materials of a .mtl show a screen's picture: a sampler's path is its name, "%TV_BOX00".
std::vector<ScreenMaterial> ScreensOf(const std::string& mtl) {
  static constexpr const char* kScreens[] = {"%TV_BOX00", "%TV_BOX01", "%TV_LINE00", "%TV_LINE01"};
  static const std::regex kTag("<(?:material|sampler)\\s[^>]*>");
  std::vector<ScreenMaterial> out;
  std::string material;
  for (std::sregex_iterator it(mtl.begin(), mtl.end(), kTag), end; it != end; ++it) {
    const std::string tag = it->str();
    if (tag.starts_with("<material")) material = Attribute(tag, "name");
    for (int i = 0; i < int(std::size(kScreens)); ++i)
      if (Attribute(tag, "path") == kScreens[i]) out.push_back({material, i});
  }
  return out;
}

}  // namespace

std::string OldStadiumFolder(int number) { return std::string(kOldStadiumRoot) + "model/bg/stadium/" + StadiumFolderName(number) + "/"; }
std::string OldAudienceArea(int number) { return std::string(kOldStadiumRoot) + "model/bg/audi/area/" + StadiumFolderName(number) + "/data/audiarea.bin"; }

std::string OldPath(const std::string& written, const std::string& folder) {
  if (written.starts_with("./")) return folder + written.substr(2);
  return written.starts_with("model/") ? kOldStadiumRoot + written : folder + written;
}

std::optional<std::vector<PlacedModel>> LoadOldStadium(const PesVfs& vfs, int number, int weather, bool night, std::string* error) {
  const std::string folder = OldStadiumFolder(number), condition = ConditionSuffix(night, weather), dry = ConditionSuffix(night, kWeatherFine);
  std::vector<PlacedModel> out;
  const auto add = [&](const std::string& list, const std::string& from) {
    std::string text;
    for (const std::string& c : {condition, dry, std::string("df")})  // a pack may bring fewer
      if (text.find("<model") == std::string::npos) text = TextOf(vfs, from + list + "_" + c + ".xml");
    for (const std::string& tag : Tags(text, "model")) {
      if (Attribute(tag, "path").empty()) continue;
      PlacedModel model;
      model.className = "StadiumModel";
      model.member = model.fpk = OldPath(Attribute(tag, "path"), from);
      model.mtl = OldPath(Attribute(tag, "material"), from);
      if (!vfs.Exists(model.member) || !vfs.Exists(model.mtl)) continue;  // a pack names parts it does not bring
      Stand(Attribute(tag, "type"), &model);
      const std::string mtl = TextOf(vfs, model.mtl);
      model.screens = ScreensOf(mtl);
      if (list == kPitchList) {
        // Grass is this game's. The old one lies under it, for it may reach further than the pitch; anything else is a design of the stadium's own.
        constexpr float kUnderTheGrass_m = -0.01f;
        const auto materials = Tags(mtl, "material");
        const bool is_grass = std::all_of(materials.begin(), materials.end(), [](const std::string& m) { return Attribute(m, "shader").starts_with("Turf"); });
        if (is_grass) model.transform.translation.y = kUnderTheGrass_m;
        else model.className = kOldPitchClass;
      }
      out.push_back(std::move(model));
    }
  };
  add("st", folder);
  if (out.empty()) {
    *error = "no stadium in " + folder;
    return std::nullopt;
  }
  add("tv", folder);
  add(kPitchList, std::string(kOldStadiumRoot) + "model/bg/pitch/" + StadiumFolderName(number) + "/");
  // A sky of its own, where the pack brings one; else this game's stands.
  add("sky", std::string(kOldStadiumRoot) + "model/bg/sky/" + StadiumFolderName(number) + "/");
  return out;
}

OldStadiumLight LoadOldStadiumLight(const PesVfs& vfs, int number, int weather, bool night) {
  OldStadiumLight light;
  const std::string text = TextOf(vfs, OldStadiumFolder(number) + "etc/light_config_" + ConditionSuffix(night, weather) + ".xml");
  const auto one = [&](const char* tag) {
    const auto tags = Tags(text, tag);
    return tags.empty() ? 0.0f : std::strtof(Attribute(tags[0], "value").c_str(), nullptr);
  };
  light.least_exposure = one("ExposureMin"), light.most_exposure = one("ExposureMax");
  const size_t from = text.find("<Parallel>"), to = text.find("</Parallel>");
  if (from == std::string::npos || to == std::string::npos) return light;
  const std::string sun = text.substr(from, to - from);
  const auto three = [&](const char* tag, const char* x, const char* y, const char* z, Vec3* value) {
    const auto tags = Tags(sun, tag);
    if (tags.empty() || Attribute(tags[0], x).empty()) return;
    *value = {std::strtof(Attribute(tags[0], x).c_str(), nullptr), std::strtof(Attribute(tags[0], y).c_str(), nullptr),
              std::strtof(Attribute(tags[0], z).c_str(), nullptr)};
  };
  three("Direction", "X", "Y", "Z", &light.sun_travel);
  three("Color", "R", "G", "B", &light.sun_colour);
  // Some packs write the way as a place far off, and the strength beside the colour.
  Vec3& way = light.sun_travel;
  if (const float length = std::hypot(way.x, way.y, way.z); length > 0) way = {way.x / length, way.y / length, way.z / length};
  if (const auto strength = Tags(sun, "Intensity"); !strength.empty() && !Attribute(strength[0], "value").empty()) {
    const float times = std::strtof(Attribute(strength[0], "value").c_str(), nullptr);
    light.sun_colour = {light.sun_colour.x * times, light.sun_colour.y * times, light.sun_colour.z * times};
  }
  return light;
}

}  // namespace pes
