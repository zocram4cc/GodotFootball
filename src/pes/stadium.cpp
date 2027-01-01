// Assembles one PES 2021 stadium's model placements from its fox2 data files
// (docs: docs/re/pes-re-stadium-camera.md 1.2-1.3, docs/re/pes-re-fox2-format.md).
#include "pes/inflate.hpp"
#include "pes/stadium.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <map>
#include <regex>
#include <string_view>

#include "pes/fpk.hpp"
#include "pes/fox2.hpp"
#include "pes/old_stadium.hpp"

namespace pes {
namespace {

// Stadium.bin: one fixed record per stadium (OBS: 55 records in a mod's raw
// file, 52 in vanilla's WESYS-wrapped one).
constexpr size_t kStadiumRecordBytes = 392;
constexpr size_t kStadiumIdOffset = 4;   // u16 stadium id
constexpr int kStadiumFolderDigits = 3;  // "st002" for id 2
constexpr size_t kTeamRecordBytes = 1532;    // Team.bin record (pes-re-stadium-cloth-vfx.md 1.1)
constexpr size_t kTeamIdOffset = 8;          // u32 team id
constexpr size_t kTeamStadiumOffset = 0x3C;  // u16 home stadium id
constexpr int kKonamiStadiumId = 29;         // PES's default stadium (pes-re-stadium-cloth-vfx.md 1.2)

// OBS: every stadium pack folder under Asset/model/bg is "st" + id zero-padded
// to 3 digits (vanilla st002 is the stadium with id 2).
std::string StadiumFolder(int id) {
  std::string s = std::to_string(id);
  if (static_cast<int>(s.size()) < kStadiumFolderDigits)
    s.insert(0, kStadiumFolderDigits - static_cast<int>(s.size()), '0');
  return "st" + s;
}

// The scene pack LoadStadiumScene requires: <folder>/#Win/<folder>.fpkd.
std::string SceneFpkdPath(int id) {
  const std::string folder = StadiumFolder(id);
  return "Asset/model/bg/" + folder + "/#Win/" + folder + ".fpkd";
}

// The fmdl a model places: its modelFile FilePtr resolved against the sibling
// .fpk's members. The FilePtr is "/Assets/.../x.fmdl"; FpkEntry::path is the
// same with the leading '/' stripped. Returns nullopt when the pack does not
// ship the fmdl — PES cannot place a model its pack lacks (e.g. a 4cc partial
// pack that defines a scene slot but ships only some of the meshes).
const FpkEntry* MemberFor(const FpkArchive& fpk, const Fox2Value& modelFile) {
  if (modelFile.s.empty()) return nullptr;
  std::string member = modelFile.s;
  member.erase(0, member.find_first_not_of('/'));
  for (const auto& e : fpk.entries)
    if (e.path == member) return &e;
  // A pack that was taken apart (stadium_pack.hpp) kept its files' names alone.
  const std::string name = member.substr(member.find_last_of('/') + 1);
  for (const auto& e : fpk.entries)
    if (e.path == name) return &e;
  return nullptr;
}

// Which materials of which models show a screen's picture, by the model entity's address: every StadiumTexture whose textureAlias is one of PES's four.
std::map<uint64_t, std::vector<ScreenMaterial>> ScreensByModel(const Fox2File& file) {
  static constexpr std::string_view kAliases[] = {"TV_BOX00", "TV_BOX01", "TV_LINE00", "TV_LINE01"};  // 0x143517540
  std::map<uint64_t, std::vector<ScreenMaterial>> out;
  for (const auto& ent : file.entities) {
    const Fox2Property* alias = ent.className == "StadiumTexture" ? ent.Find("textureAlias") : nullptr;
    const Fox2Property* materials = ent.Find("materialNames");
    const Fox2Property* models = ent.Find("models");
    if (!alias || alias->values.empty() || !materials || !models) continue;
    const auto screen = std::find(std::begin(kAliases), std::end(kAliases), alias->values[0].s);
    if (screen == std::end(kAliases)) continue;  // bottles and staff are bound the same way
    for (const auto& model : models->values)
      for (const auto& material : materials->values) {
        if (material.s.empty()) continue;  // the list is padded with the empty name
        auto& bound = out[model.u];
        // ponytail: one material bound to two screens (st080: BOX00 and BOX01) takes the first; PES gives BOX01 no picture at all (0x1419B0B8A).
        if (std::none_of(bound.begin(), bound.end(), [&](const ScreenMaterial& s) { return s.material == material.s; }))
          bound.push_back({material.s, int(screen - std::begin(kAliases))});
      }
  }
  return out;
}

// Adds every placed model from one data source: the .fpkd (the fox2) and its
// sibling .fpk (the fmdl pack). A missing source is skipped (PES did not ship
// it for this stadium); a corrupt fpkd/fox2 is an error. An empty (48-byte)
// override places nothing.
bool AddSource(const PesVfs& vfs, const std::string& fpkdPath,
               std::vector<PlacedModel>* out, std::string* error) {
  if (!vfs.Exists(fpkdPath)) return true;  // not shipped -> nothing to place
  const std::string fpkPath = fpkdPath.substr(0, fpkdPath.size() - 1);  // .fpkd->.fpk
  auto fpkdBlob = vfs.Read(fpkdPath, error);
  if (!fpkdBlob) return false;
  auto fpkd = FpkArchive::Parse(*fpkdBlob, error);
  if (!fpkd) return false;
  if (fpkd->entries.empty()) return true;  // 48-byte empty override
  auto fox2 = fpkd->Fox2Member(*fpkdBlob, error);
  if (!fox2) {
    *error = fpkdPath + ": " + *error;
    return false;
  }
  std::string ferr;
  auto file = ParseFox2(*fox2, &ferr);
  if (!file) {
    *error = fpkdPath + " fox2: " + ferr;
    return false;
  }
  FpkArchive fpk;
  if (vfs.Exists(fpkPath)) {
    auto fpkBlob = vfs.Read(fpkPath, error);
    if (!fpkBlob) return false;
    auto parsed = FpkArchive::Parse(*fpkBlob, error);
    if (!parsed) return false;
    fpk = std::move(*parsed);
  }
  const auto screens = ScreensByModel(*file);
  for (const auto& ent : file->entities) {
    const Fox2Property* mf = ent.Find("modelFile");
    if (!mf || mf->values.empty()) continue;
    const FpkEntry* member = MemberFor(fpk, mf->values[0]);
    if (!member) continue;  // fmdl not in the pack -> not placed
    PlacedModel m;
    if (const Fox2Property* n = ent.Find("name"))
      if (!n->values.empty() && !n->values[0].s.empty()) m.entityName = n->values[0].s;
    m.className = ent.className;
    m.fpk = fpkPath;
    m.member = member->path;
    m.transform = FoxTransform(*file, ent);
    if (const Fox2Property* p = ent.Find("kind"))
      if (!p->values.empty()) m.kind = static_cast<uint32_t>(p->values[0].i);
    if (const Fox2Property* p = ent.Find("direction"))
      if (!p->values.empty()) m.direction = static_cast<uint32_t>(p->values[0].i);
    if (const Fox2Property* p = ent.Find("flags"))
      if (!p->values.empty()) m.flags = static_cast<uint32_t>(p->values[0].u);
    if (const Fox2Property* p = ent.Find("guid"))
      if (!p->values.empty()) m.guid = p->values[0].s;
    if (const auto bound = screens.find(ent.address); bound != screens.end()) m.screens = bound->second;
    out->push_back(std::move(m));
  }
  return true;
}

// The corner-flag data source. A per-stadium override (the single .fpkd under
// <folder>/cornerflag/#Win/, whose NNNNN file number is a mined per-stadium id
// discovered by listing, never hard-coded) wins; otherwise the common pack.
std::string CornerFlagFpkd(const PesVfs& vfs, const std::string& folder) {
  const std::string per = "Asset/model/bg/" + folder + "/cornerflag/#Win/cornerflag";
  for (const auto& p : vfs.List(per))
    if (p.size() >= 5 && p.compare(p.size() - 5, 5, ".fpkd") == 0) return p;
  const std::string common = "Asset/model/bg/common/cornerflag/#Win/cornerflag.fpkd";
  return vfs.Exists(common) ? common : std::string();
}

// A weather-only layer's file name carries `_rain` or `_snow`. The scene pack
// places every weather's meshes: st029's puddle decal (one `rain` mesh) and its
// snow layer (one snow mesh) sit in the base pack, and PES draws each only in its
// own weather. Every other member is placed in every weather.
bool ShownInWeather(const std::string& member, int weather) {
  const std::string file = member.substr(member.find_last_of('/') + 1);
  if (file.find("_rain") != std::string::npos) return weather == kWeatherRain;
  if (file.find("_snow") != std::string::npos) return weather == kWeatherSnow;
  return true;
}

}  // namespace

// The model's TransformEntity: scale (WideVec3), rotation (Quat), translation
// (WideVec3). A missing or unresolvable transform is the Fox identity — PES
// leaves unrotated models exactly that way.
Transform FoxTransform(const Fox2File& file, const Fox2Entity& model) {
  Transform t;
  const Fox2Property* tr = model.Find("transform");
  if (!tr || tr->values.empty()) return t;
  const Fox2Entity* te = file.ByAddress(tr->values[0].u);
  if (!te) return t;
  if (const Fox2Property* p = te->Find("transform_scale"))
    if (!p->values.empty()) t.scale = p->values[0].v3;
  if (const Fox2Property* p = te->Find("transform_rotation_quat"))
    if (!p->values.empty()) t.rotation = p->values[0].q;
  if (const Fox2Property* p = te->Find("transform_translation"))
    if (!p->values.empty()) t.translation = p->values[0].v3;
  return t;
}

std::vector<StadiumInfo> ParseStadiumRecords(std::span<const uint8_t> blob,
                                             std::string* error) {
  std::vector<StadiumInfo> out;
  if (blob.size() % kStadiumRecordBytes != 0) {
    *error = "Stadium.bin size is not a multiple of the record size";
    return out;
  }
  for (size_t off = 0; off + kStadiumRecordBytes <= blob.size(); off += kStadiumRecordBytes) {
    const uint8_t* rec = blob.data() + off;
    StadiumInfo info;
    uint16_t id;
    std::memcpy(&id, rec + kStadiumIdOffset, sizeof id);
    info.id = id;
    out.push_back(std::move(info));
  }
  return out;
}

std::vector<StadiumInfo> ReadStadiumList(const PesVfs& vfs, std::string* error) {
  auto blob = vfs.Read("common/etc/pesdb/Stadium.bin", error);
  if (!blob) return {};
  auto data = UnwrapWesys(*blob, "Stadium", error);  // vanilla ships it WESYS-wrapped
  if (!data) return {};
  return ParseStadiumRecords(*data, error);
}

std::vector<TeamRecord> ParseTeamRecords(std::span<const uint8_t> blob, std::string* error) {
  std::vector<TeamRecord> out;
  if (blob.size() % kTeamRecordBytes != 0) {
    *error = "Team.bin size is not a multiple of the record size";
    return out;
  }
  for (size_t off = 0; off < blob.size(); off += kTeamRecordBytes) {
    const uint8_t* rec = blob.data() + off;
    uint32_t id;
    uint16_t stadium;
    std::memcpy(&id, rec + kTeamIdOffset, sizeof id);
    std::memcpy(&stadium, rec + kTeamStadiumOffset, sizeof stadium);
    out.push_back({static_cast<int>(id), stadium});
  }
  return out;
}

std::vector<TeamRecord> ReadTeamList(const PesVfs& vfs, std::string* error) {
  auto blob = vfs.Read("common/etc/pesdb/Team.bin", error);
  if (!blob) return {};
  auto data = UnwrapWesys(*blob, "Team", error);  // the 4cc override is raw; vanilla may be wrapped
  if (!data) return {};
  return ParseTeamRecords(*data, error);
}

int ResolveStadiumId(int storedId, const std::vector<int>& validIds) {
  if (storedId != 0 && std::find(validIds.begin(), validIds.end(), storedId) != validIds.end())
    return storedId;
  return kKonamiStadiumId;
}

std::vector<int> ValidStadiumIds(const PesVfs& vfs) {
  std::string err;
  std::vector<int> valid;
  for (const StadiumInfo& s : ReadStadiumList(vfs, &err))
    if (vfs.Exists(SceneFpkdPath(s.id))) valid.push_back(s.id);
  return valid;
}

int TeamStadiumId(const PesVfs& vfs, int teamId) {
  std::string err;
  const auto teams = ReadTeamList(vfs, &err);
  const auto team = std::find_if(teams.begin(), teams.end(),
                                 [&](const TeamRecord& t) { return t.id == teamId; });
  if (team == teams.end()) return kKonamiStadiumId;
  return ResolveStadiumId(team->stadiumId, ValidStadiumIds(vfs));
}

// Which hoardings stand round the pitch: PES's list, the first line that fits. Lines for a competition, language, region or title are passed over.
std::string HoardingSet(const PesVfs& vfs, int stadiumId, int homeTeam) {
  std::string err;
  const auto file = vfs.Read("common/bg/model/bg/bill/config/config.xml", &err);
  if (!file) return {};
  const std::string text(file->begin(), file->end());
  static const std::regex LINE(R"re((//)?[ \t]*<condition\s([^>]*)/>)re"), FIELD(R"re((\w+)="([^"]*)")re");
  for (std::sregex_iterator it(text.begin(), text.end(), LINE), end; it != end; ++it) {
    if ((*it)[1].matched) continue;
    const std::string fields = (*it)[2];
    std::string pattern;
    bool fits = true;
    for (std::sregex_iterator f(fields.begin(), fields.end(), FIELD); f != end; ++f) {
      const std::string name = (*f)[1], value = (*f)[2];
      if (name == "pattern") pattern = value;
      else if (name == "teamexclusion" || value == "-1") continue;
      else if (name == "stid") fits &= value == std::to_string(stadiumId);
      else if (name == "hometeamid") fits &= value == std::to_string(homeTeam);
      else fits = false;
    }
    if (fits) return pattern;
  }
  return {};
}

std::string ConditionSuffix(bool night, int weather) { return std::string(night ? "n" : "d") + (weather == kWeatherRain ? "r" : "f"); }

std::optional<std::vector<PlacedModel>> LoadStadiumScene(const PesVfs& vfs,
                                                         int stadiumId,
                                                         int weather,
                                                         bool night,
                                                         std::string* error, int homeTeam) {
  const std::string folder = StadiumFolder(stadiumId);
  const std::string bg = "Asset/model/bg/";
  std::vector<PlacedModel> models;
  // The scene is the stadium's own pack and is required.
  const std::string sceneFpkd = SceneFpkdPath(stadiumId);
  const int old = vfs.OldStadium();  // stands on this stadium's pitch, in place of its scene, ring and screens
  if (old) {
    auto parts = LoadOldStadium(vfs, old, weather, night, error);
    if (!parts) return std::nullopt;
    models = std::move(*parts);
  } else if (!vfs.Exists(sceneFpkd)) {
    *error = "scene fpkd not found: " + sceneFpkd;
    return std::nullopt;
  }
  // Goal placement source: docs/re/pes-re-stadium-camera.md 1.3 — the common
  // goal_post.fox2 places goal.fmdl twice (identity at -X, and a 180-degree
  // rotation about Y to mirror it for +X) plus its shadow; the nets are the
  // separate common goalnet_{l,r} packs.
  if (!old && !AddSource(vfs, sceneFpkd, &models, error)) return std::nullopt;
  // The rest are best-effort: a source PES did not ship for this stadium is
  // skipped, but a corrupt one is still an error.
  if (!old && !AddSource(vfs, bg + folder + "/#Win/" + folder + "_" + ConditionSuffix(night, weather) + ".fpkd", &models, error))
    return std::nullopt;  // what the time of day and the weather add: lit rooms and signs, glass
  // The ring of electronic advertising and the lights that come with it. ponytail: PES has other packs for some competitions (adkindcondition: _cl, _el,
  // _sc, _acl, _olc, _eu); every match here takes the one of a friendly.
  if (!old && !AddSource(vfs, bg + "common/ad/#Win/ad_" + folder + "_normal.fpkd", &models, error)) return std::nullopt;
  if (!old && !AddSource(vfs, bg + folder + "/tv/#Win/tv_" + folder + ".fpkd", &models, error)) return std::nullopt;  // the screens' pictures
  const bool has_pitch = std::any_of(models.begin(), models.end(), [](const PlacedModel& m) { return m.className == kOldPitchClass; });
  if (!has_pitch && !AddSource(vfs, bg + folder + "/pitch/#Win/pitch_" + folder + ".fpkd", &models, error))
    return std::nullopt;
  if (!AddSource(vfs, bg + "common/goal/#Win/goal_post.fpkd", &models, error))
    return std::nullopt;  // goal posts (+ shadow meshes)
  if (!AddSource(vfs, bg + "common/goal/#Win/goalnet_l.fpkd", &models, error))
    return std::nullopt;  // nets
  if (!AddSource(vfs, bg + "common/goal/#Win/goalnet_r.fpkd", &models, error))
    return std::nullopt;
  if (const std::string cflag = CornerFlagFpkd(vfs, folder); !cflag.empty())
    if (!AddSource(vfs, cflag, &models, error)) return std::nullopt;
  if (const std::string set = HoardingSet(vfs, stadiumId, homeTeam); !set.empty())
    if (!AddSource(vfs, bg + "common/bill/" + set + "/#Win/" + set + ".fpkd", &models, error)) return std::nullopt;
  std::erase_if(models, [weather](const PlacedModel& m) { return !ShownInWeather(m.member, weather); });
  return models;
}

std::string HoardingFilm(const PesVfs& vfs, const std::string& set, int weather, bool night) {
  const std::string folder = "common/bg/model/bg/bill/" + set + "/";
  std::string err;
  const auto file = vfs.Read(folder + set + "_" + ConditionSuffix(night, weather) + ".xml", &err);
  if (!file) return {};
  const std::string text(file->begin(), file->end());
  static const std::regex MOVIE(R"re(<movie\s+path="(?:\./)?([^"]+)")re");
  std::smatch found;
  if (!std::regex_search(text, found, MOVIE)) return {};
  const std::string path = folder + found[1].str();
  return vfs.Exists(path) ? path : std::string();
}

}  // namespace pes
