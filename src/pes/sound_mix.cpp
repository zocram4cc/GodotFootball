// PES's mixer, PES2021.acf: how loud each category and bus is, and so a route through them.
#include <algorithm>
#include <cstring>

#include "pes/big_endian.hpp"
#include "pes/sound_bank.hpp"

namespace pes {
namespace {

// A float column's value; 0 when the row has none. (A template, for SoundBank's tables are its own.)
template <class Table>
float FloatIn(const Table& table, uint32_t row, const char* column) {
  uint8_t type = 0;
  const uint8_t* v = table.Value(row, column, &type);
  const uint32_t bits = v ? Be(v, 4) : 0;
  float value = 0;
  std::memcpy(&value, &bits, 4);
  return value;
}

}  // namespace

bool SoundMix::Open(std::vector<uint8_t> acf, std::string* error) {
  const auto fail = [&](const char* what) {
    if (error) *error = std::string("PES2021.acf: ") + what;
    return false;
  };
  SoundBank::Table header, categories, commands, buses, links, settings, controls;
  if (!header.Parse(acf) || header.rows != 1) return fail("not an acf");
  if (!categories.Parse(header.Data(0, "CategoryTable")) || !commands.Parse(header.Data(0, "CommandTable")) ||
      !buses.Parse(header.Data(0, "BusTable")) || !links.Parse(header.Data(0, "BusLinkTable")) ||
      !settings.Parse(header.Data(0, "DspSettingTable")) || settings.rows == 0)
    return fail("no category or bus tables");
  controls_.clear();
  if (controls.Parse(header.Data(0, "AisacControlNameTable")))
    for (uint32_t i = 0; i < controls.rows; ++i) controls_[controls.Str(i, "AisacControlName")] = controls.Int(i, "AisacControlId");
  categories_.clear();
  category_ids_.clear();
  for (uint32_t i = 0; i < categories.rows; ++i) {
    SoundRoute route;
    SoundBank::Apply(commands, categories.Int(i, "CommandIndex", ~0u), &route);
    categories_[categories.Int(i, "Id")] = {.volume = route.volume};
  }
  if (SoundBank::Table names; names.Parse(header.Data(0, "CategoryNameTable")))
    for (uint32_t i = 0; i < names.rows; ++i) category_ids_[names.Str(i, "Name")] = categories.Int(names.Int(i, "Index"), "Id");
  const uint32_t first = settings.Int(0, "StartIndex"), count = settings.Int(0, "NumBuses");
  std::vector<float> volume(count, 0.0f);
  for (uint32_t i = 0; i < count && first + i < buses.rows; ++i) volume[i] = FloatIn(buses, first + i, "Volume");
  // A bus reaches the output itself (bus 0) or through its strongest link.
  buses_.assign(count, 0.0f);
  if (count == 0) return fail("no buses");
  buses_[0] = volume[0];
  for (uint32_t pass = 0; pass < count; ++pass)
    for (uint32_t i = 1; i < count; ++i) {
      const uint32_t from = buses.Int(first + i, "StartBusLinkIndex"), n = buses.Int(first + i, "NumBusLinks");
      for (uint32_t l = from; l < from + n && l < links.rows; ++l) {
        const uint32_t to = links.Int(l, "SendBusNo");
        const float level = FloatIn(links, l, "SendLevel");
        if (to < count) buses_[i] = std::max(buses_[i], volume[i] * level * buses_[to]);
      }
    }
  return true;
}

uint32_t SoundMix::ControlId(const std::string& name) const {
  const auto found = controls_.find(name);
  return found == controls_.end() ? 0 : found->second;
}

bool SoundMix::SetVolume(const std::string& category, float level) {
  const auto id = category_ids_.find(category);
  if (id == category_ids_.end()) return false;
  categories_[id->second].set = level;
  return true;
}

float SoundMix::Gain(const SoundRoute& route, const std::unordered_map<uint32_t, float>& controls) const {
  float gain = route.volume;
  for (const SoundCurve& curve : route.controls) {
    const auto set = controls.find(curve.control);
    gain *= curve.At(set == controls.end() ? 0.0f : set->second);
  }
  for (const uint32_t id : route.categories)
    if (const auto found = categories_.find(id); found != categories_.end()) gain *= found->second.volume * found->second.set;
  float path = 0;
  for (const auto& [bus, level] : route.sends)
    if (bus >= 0 && size_t(bus) < buses_.size()) path = std::max(path, level * buses_[bus]);
  if (route.sends.empty() && !buses_.empty()) path = buses_[0];
  return gain * path;
}

}  // namespace pes
