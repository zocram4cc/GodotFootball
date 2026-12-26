#include "pes/staff.hpp"

#include <cstdio>
#include <cstring>
#include <unordered_map>

#include "pes/fox2.hpp"
#include "pes/fpk.hpp"
#include "pes/strcode.hpp"

namespace pes {
namespace {

// A FilePtr is "/Assets/...", a pack member the same without the slash.
std::string Member(const Fox2Value& file) {
  std::string path = file.s;
  path.erase(0, path.find_first_not_of('/'));
  return path;
}

std::string FirstMember(const Fox2Entity& e, const char* name) {
  const Fox2Property* p = e.Find(name);
  return p && !p->values.empty() ? Member(p->values[0]) : std::string();
}

uint32_t Number(const Fox2Entity& e, const char* name) {
  const Fox2Property* p = e.Find(name);
  return p && !p->values.empty() ? uint32_t(p->values[0].i) : 0;
}

float Decimal(const Fox2Entity& e, const char* name) {
  const Fox2Property* p = e.Find(name);
  return p && !p->values.empty() ? float(p->values[0].d) : 0;
}

// One fox2: its models are men, its animes say who plays what, its links who turns after the ball.
void AddScene(const Fox2File& file, Staff* out) {
  std::unordered_map<uint64_t, size_t> man;  // entity address -> Staff::men
  for (const Fox2Entity& e : file.entities) {
    if (e.className != "StadiumModel") continue;
    const std::string model = FirstMember(e, "modelFile");
    if (model.empty()) continue;
    StaffMan m;
    m.model = model;
    m.transform = FoxTransform(file, e);
    m.kind = Number(e, "kind");
    m.group = Number(e, "demoGroup");
    m.direction = Number(e, "direction");
    man.emplace(e.address, out->men.size());
    out->men.push_back(std::move(m));
  }
  for (const Fox2Entity& e : file.entities) {
    if (e.className == "StadiumAnime") {
      StaffAnime anime;
      if (const Fox2Property* p = e.Find("animeFiles"))
        for (const Fox2Value& v : p->values) anime.clips.push_back(Member(v));
      anime.skeleton = FirstMember(e, "sklFile");
      anime.animSkeleton = FirstMember(e, "anmSklFile");
      anime.rig = FirstMember(e, "rigFile");
      if (const Fox2Property* p = e.Find("models")) {
        int place = 0;
        for (const Fox2Value& v : p->values)
          if (const auto it = man.find(v.u); it != man.end()) {
            out->men[it->second].anime = int(out->animes.size());
            out->men[it->second].place = place++;
          }
      }
      out->animes.push_back(std::move(anime));
    } else if (e.className == "LimitedRotatableObjectLinks") {
      // PES's four limits are equal in every file of the install, so one range and one speed.
      const float range = Decimal(e, "maxRotDegreeLeft"), speed = Decimal(e, "maxRotSpeedLeft");
      if (const Fox2Property* p = e.Find("links"))
        for (const Fox2Value& v : p->values)
          if (const auto it = man.find(v.u); it != man.end()) out->men[it->second].turn_deg = range, out->men[it->second].turn_degps = speed;
    }
  }
}

uint32_t Le32(const uint8_t* p) { uint32_t v; std::memcpy(&v, p, 4); return v; }
uint16_t Le16(const uint8_t* p) { uint16_t v; std::memcpy(&v, p, 2); return v; }

}  // namespace

std::array<std::string, 2> StaffPacks(int stadiumId) {
  std::array<std::string, 2> packs;
  for (size_t i = 0; i < packs.size(); ++i) {
    const char* const name = i == 0 ? "staff" : "scarecrow";
    char path[96];
    std::snprintf(path, sizeof path, "Asset/model/bg/st%03d/%s/#Win/%s_st%03d.fpk", stadiumId, name, name, stadiumId);
    packs[i] = path;
  }
  return packs;
}

std::string CheerPack(int stadiumId) {
  char path[96];
  std::snprintf(path, sizeof path, "Asset/model/bg/st%03d/cheer/#Win/cheer_st%03d_h_a1.fpk", stadiumId, stadiumId);
  return path;
}

std::optional<Staff> ReadStaff(std::span<const uint8_t> fpkd, std::string* error) {
  const auto pack = FpkArchive::Parse(fpkd, error);
  if (!pack) return std::nullopt;
  Staff out;
  for (const FpkEntry& e : pack->entries) {
    if (!e.path.ends_with(".fox2")) continue;
    const auto file = ParseFox2(fpkd.subspan(e.offset, e.size), error);
    if (!file) {
      *error = e.path + ": " + *error;
      return std::nullopt;
    }
    AddScene(*file, &out);
  }
  return out;
}

std::optional<std::vector<StaffTrack>> ParseStaffRig(std::span<const uint8_t> frig, std::span<const AskBone> skeleton,
                                                     std::string* error) {
  // Header: u32 at +0x0C units, +0x18 bone map (u32 count, then u32 number from 1, u32 StrCode32), unit offsets from +0x20.
  // Unit: u32 type, u16 segments, u16 bones, u16 parent bone, u16 parent unit, 8 zero bytes; u16 bones, u16 segments.
  constexpr size_t kHeader = 0x20, kUnitHeader = 0x10, kUnits = 0x0C, kBoneMap = 0x18;
  const auto fail = [&](const char* why) -> std::optional<std::vector<StaffTrack>> { *error = why; return std::nullopt; };
  const uint8_t* d = frig.data();
  if (frig.size() < kHeader) return fail("frig truncated");
  const size_t units = Le32(d + kUnits), map = Le32(d + kBoneMap);
  if (kHeader + 4 * units > frig.size() || map + 4 > frig.size()) return fail("frig truncated");
  const size_t mapped = Le32(d + map);
  if (map + 4 + 8 * mapped > frig.size()) return fail("frig bone map truncated");
  std::vector<int> bone(mapped, -1);  // map entry -> skeleton bone
  for (size_t i = 0; i < mapped; ++i)
    for (size_t b = 0; b < skeleton.size(); ++b)
      if (StrCode32(skeleton[b].name) == Le32(d + map + 8 + 8 * i)) bone[i] = int(b);
  std::vector<StaffTrack> out(skeleton.size());
  for (size_t u = 0; u < units; ++u) {
    const size_t at = Le32(d + kHeader + 4 * u);
    if (at + kUnitHeader + 2 > frig.size()) return fail("frig unit truncated");
    const uint32_t type = Le32(d + at);
    if (Le16(d + at + 6) == 0) continue;  // the rig's own root: the mover, which these clips leave where it is
    const size_t k = Le16(d + at + kUnitHeader);
    if (k >= mapped || bone[k] < 0) return fail("frig bone not in the skeleton");
    StaffTurn turn;
    if (type == 2) turn = StaffTurn::Model;
    else if (type == 4) turn = StaffTurn::Local;
    else if (type == 5 || type == 7) turn = StaffTurn::ModelPlaced;
    else return fail("frig unit type not known");
    out[size_t(bone[k])] = {turn, int(u)};
  }
  return out;
}

}  // namespace pes
