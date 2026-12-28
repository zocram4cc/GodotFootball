// How PES 14 to 17 puts a man together, from their own XML files (docs/re/pes-old-looks.md). Their program's code is packed, so
// the rules are read off these files; where one is inferred the doc says so.
#include "pes/uniform_old.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <regex>
#include <set>

#include "pes/inflate.hpp"
#include "pes/pack_rules.hpp"
#include "pes/xml_tags.hpp"

namespace fs = std::filesystem;

namespace pes {
namespace {

constexpr std::string_view CHARACTER = "model/character/";
// Where "model/character/..." lies in the archives: PES's updates before its stock files.
constexpr const char* CHARACTER_ROOTS[] = {"common/character1/", "common/character0/"};
constexpr int FIRST_OLD = 14, LAST_OLD = 17;
// PES's sleeve code types (FUN_1419637c0).
constexpr int SLEEVE_LONG = 1, SLEEVE_HALF = 2, SLEEVE_INNER = 3;

std::string Lower(std::string s) {
  for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
  return s;
}

std::string Numbered(const char* format, int n) {
  char out[96];
  std::snprintf(out, sizeof out, format, n);
  return out;
}

std::vector<uint8_t> Base64(std::string_view text) {
  std::vector<uint8_t> out;
  uint32_t bits = 0;
  int held = 0;
  for (const char c : text) {
    int v;
    if (c >= 'A' && c <= 'Z') v = c - 'A';
    else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
    else if (c >= '0' && c <= '9') v = c - '0' + 52;
    else if (c == '+') v = 62;
    else if (c == '/') v = 63;
    else continue;  // spaces, line ends, padding
    bits = bits << 6 | uint32_t(v);
    if ((held += 6) >= 8) out.push_back(uint8_t(bits >> (held -= 8)));
  }
  return out;
}

// The same model under another name in the same folder.
OldPart Renamed(const OldPart& part, const std::string& name) {
  OldPart out = part;
  out.model = part.model.substr(0, part.model.rfind('/') + 1) + name + ".model";
  return out;
}

void Append(std::vector<OldPart>& out, const OldConfig& config, const char* block, int id) {
  if (const auto it = config.blocks.find({block, id}); it != config.blocks.end()) out.insert(out.end(), it->second.begin(), it->second.end());
}

const OldPart* OfType(const std::vector<OldPart>& parts, std::string_view type) {
  const auto it = std::find_if(parts.begin(), parts.end(), [&](const OldPart& p) { return p.type == type; });
  return it == parts.end() ? nullptr : &*it;
}

}  // namespace

std::optional<int> InstallVersion(const std::string& root) {
  static const std::regex PROGRAM(R"(pes(20\d\d)\.exe)", std::regex::icase);
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(root, ec)) {
    std::smatch m;
    if (const std::string name = entry.path().filename().string(); std::regex_match(name, m, PROGRAM)) return std::stoi(m[1].str()) - 2000;
  }
  return std::nullopt;
}

OldConfig ParseOldConfig(std::string_view xml, const std::string& folder) {
  OldConfig config;
  std::pair<std::string, int> block;  // empty name: outside any
  const auto full = [&](const std::string& written) {
    if (written.empty() || written.starts_with(CHARACTER)) return written;
    return std::string(CHARACTER) + folder + (written.starts_with("./") ? written.substr(2) : written);
  };
  XmlTags(xml, [&](std::string_view tag, size_t past) {
    if (tag.starts_with("?")) return;
    if (tag.starts_with("/")) {
      if (tag.substr(1).starts_with(block.first) && !block.first.empty()) block = {};
      return;
    }
    const std::string name(tag.substr(0, tag.find_first_of(" \t\r\n/")));
    if (name == "model") {
      const std::string level = XmlAttribute(tag, "level"), type = XmlAttribute(tag, "type");
      if ((!level.empty() && level != "0") || type == "shadow") return;  // OPEN: when PES draws its d/ and shadow models
      OldPart part{type, full(XmlAttribute(tag, "path")), full(XmlAttribute(tag, "material"))};
      (block.first.empty() ? config.parts : config.blocks[block]).push_back(std::move(part));
    } else if (name == "skin") {
      config.skins[XmlNumber(tag, "id")].colour = full(XmlAttribute(tag, "path"));
    } else if (name == "specular") {
      config.skins[XmlNumber(tag, "id")].specular = full(XmlAttribute(tag, "path"));
    } else if (name == "hand") {
      if (XmlNumber(tag, "id") == 0) config.hands = full(XmlAttribute(tag, "path"));
    } else if (name == "dif") {
      config.faceDiff = Base64(xml.substr(past, xml.find('<', past) - past));
    } else if (name != "config" && !tag.ends_with("/")) {
      block = {name, XmlNumber(tag, "id")};
      config.blocks[block];
    }
  });
  return config;
}

std::vector<OldPart> OldStockParts(const OldConfig& character, const OldConfig& uniform, const KitConfig& kit, const PlayerLook& look) {
  // Long sleeves wear the kit's long code and its winter collar, as in PES 2021 (FUN_141a89120).
  const SleeveCode sleeve = look.longSleeves ? kit.longSleeves : kit.shortSleeves;
  const bool glove = look.gloveId != 0;
  const int socks = look.socks & 3;
  std::vector<OldPart> out;
  for (const OldPart& part : uniform.parts) {
    if (part.type == "pants_nocloth") {
      out.push_back(Renamed(part, Numbered("pants_%03d", kit.shortsModel)));
    } else if (part.type == "collar") {
      out.push_back(Renamed(part, Numbered("collar_%03d", look.longSleeves ? kit.winterCollar : kit.collar)));
    } else if (part.type == "sleeve_sub") {
      // PES's name for it: PES 2021 calls the inner one "s_inner", these versions "sleeve_inner".
      std::string name = SleeveModelName(sleeve, glove, look.captain, kit.tight);
      if (name.starts_with("s_")) name = "sleeve" + name.substr(1);
      // Under gloves only if the config lists a sleeve for them: the 4cc pack hides it by listing none.
      const auto gloved = uniform.blocks.find({"glove_sleeve", 0});
      if (!glove || sleeve.type != SLEEVE_LONG || (gloved != uniform.blocks.end() && !gloved->second.empty()))
        out.push_back(Renamed(part, name));
    }
  }
  Append(out, uniform, "shirt", (kit.tight ? 2 : 0) + (look.shirtTailOut ? 1 : 0));
  Append(out, uniform, "socks", socks);
  static constexpr const char* THIGHS[] = {"thigh_middle", "thigh_long", "thigh_short", "thigh_middle"};
  if (const OldPart* thigh = OfType(character.parts, THIGHS[socks])) out.push_back(*thigh);
  // No bare arm under a long or an inner sleeve (FUN_141a8d530).
  if (const OldPart* arm = OfType(character.parts, "arm"); arm && sleeve.type != SLEEVE_LONG && sleeve.type != SLEEVE_INNER) {
    out.push_back(sleeve.type == SLEEVE_HALF ? Renamed(*arm, "arm_half") : *arm);
    out.push_back(Renamed(*arm, "arm_cap"));
  }
  return out;
}

std::vector<OldPart> OldWithFace(std::vector<OldPart> stock, const std::vector<OldPart>& face) {
  std::set<std::string> replaced;
  for (const OldPart& part : face) {
    if (part.type == "parts") continue;
    if (part.type == "face_neck") replaced.insert({"neck", "head"});
    else if (part.type == "gloveL") replaced.insert({"gloveL", "handL"});
    else if (part.type == "gloveR") replaced.insert({"gloveR", "handR"});
    else replaced.insert(part.type);
  }
  std::erase_if(stock, [&](const OldPart& part) { return replaced.contains(part.type); });
  stock.insert(stock.end(), face.begin(), face.end());
  return stock;
}

std::optional<OldInstall> OldInstall::Open(const std::string& root, std::string* error) {
  const std::optional<int> version = InstallVersion(root);
  if (!version) {
    *error = root + " holds no PES program (PES20xx.exe)";
    return std::nullopt;
  }
  if (*version < FIRST_OLD || *version > LAST_OLD) {
    *error = root + " holds PES 20" + std::to_string(*version) + ", not PES 2014 to 2017";
    return std::nullopt;
  }
  OldInstall install;
  install.version_ = *version;
  if (!install.vfs_.Mount(root, error)) return std::nullopt;
  install.character_ = install.Config("model/character/character_config.xml");
  install.uniform_ = install.Config("model/character/uniform/uniform_config.xml");
  install.face_ = install.Config("model/character/face/face_config.xml");
  install.hands_ = install.Config(install.Config("model/character/hand/hand_config.xml").hands);
  if (install.uniform_.parts.empty() || install.character_.parts.empty()) {
    *error = root + ": no character_config.xml and uniform_config.xml in it";
    return std::nullopt;
  }
  if (const std::string path = install.Find("model/character/boots/BootsList.bin"); !path.empty()) {
    std::string why;
    if (const auto blob = install.vfs_.Read(path, &why))
      if (auto list = ParseBootsList(*blob, &why)) install.boots_ = std::move(*list);
  }
  return install;
}

std::optional<std::vector<uint8_t>> OldInstall::Read(const std::string& path, std::string* error) const {
  auto blob = vfs_.Read(path, error);
  return blob && IsWesys(*blob) ? UnwrapWesys(*blob, path.c_str(), error) : blob;
}

std::string OldInstall::Find(std::string_view path, const std::string& kitFile) const {
  if (!path.starts_with(CHARACTER)) return {};
  std::string written(path);
  if (const size_t star = written.find('*'); star != std::string::npos) written.replace(star, 1, "win32");
  const size_t name = written.rfind('/') + 1, dot = std::min(written.rfind('.'), written.size());
  std::string worn = written;
  if (dot > name) worn.replace(name, dot - name, WornKitStem(written.substr(name, dot - name), kitFile));
  for (const std::string& candidate : {worn, written})
    for (const char* root : CHARACTER_ROOTS)
      if (std::string at = root + candidate; vfs_.Exists(at)) return at;
  return {};
}

OldConfig OldInstall::Config(std::string_view path) const {
  const std::string at = Find(path);
  std::string error;
  const auto text = at.empty() ? std::nullopt : Read(at, &error);
  if (!text) return {};
  const std::string_view folder = path.substr(CHARACTER.size(), path.rfind('/') + 1 - CHARACTER.size());
  return ParseOldConfig(std::string_view(reinterpret_cast<const char*>(text->data()), text->size()), std::string(folder));
}

std::optional<KitConfig> OldInstall::Kit(int teamId, int kitIndex, bool goalkeeper, std::string* error) const {
  const std::string name = RealUniName(teamId, kitIndex, goalkeeper);
  const std::string at = Find("model/character/uniform/team/" + std::to_string(teamId) + "/" + name);
  if (at.empty()) {
    *error = "the older install has no " + name;
    return std::nullopt;
  }
  const auto record = Read(at, error);
  return record ? ParseRealUni(*record, error) : std::nullopt;
}

OldDressing OldInstall::Dress(const KitConfig& kit, const PlayerLook& look, int playerId) const {
  OldDressing man;
  const std::string folder = "face/real/" + std::to_string(playerId) + "/";
  const OldConfig face = Config(std::string(CHARACTER) + folder + "face.xml");
  man.madeFace = face.parts.empty();
  std::vector<OldPart> parts = OldStockParts(character_, uniform_, kit, look);
  if (look.gloveId) {
    const OldConfig glove = Config(Numbered("model/character/glove/g%04d/glove.xml", look.gloveId));
    parts.insert(parts.end(), glove.parts.begin(), glove.parts.end());
  } else {
    parts.insert(parts.end(), hands_.parts.begin(), hands_.parts.end());
  }
  const std::string boots = Numbered("model/character/boots/k%04d/", ResolveBootsId(look.bootsId, playerId, boots_));
  parts.push_back({"boots", boots + "boots.model", boots + "boots.mtl"});
  parts.insert(parts.end(), face_.parts.begin(), face_.parts.end());  // eyes, mouth, neck, head
  if (!man.madeFace) {
    std::vector<OldPart> own = face.parts;
    // PES loads the hair by its name; face.xml does not list it.
    const std::string hair = std::string(CHARACTER) + folder + "hair_high_win32.model";
    if (!Find(hair).empty()) own.push_back({"hair", hair, std::string(CHARACTER) + folder + "hair.mtl"});
    parts = OldWithFace(std::move(parts), own);
    man.faceDiff = face.faceDiff;
    if (const std::string at = Find(std::string(CHARACTER) + folder + "face_diff.bin"); man.faceDiff.empty() && !at.empty()) {
      std::string error;
      if (auto blob = Read(at, &error)) man.faceDiff = std::move(*blob);
    }
  }
  man.parts = std::move(parts);
  const auto skin = [&](const OldConfig& config) {
    const auto it = config.skins.find(look.skin);
    return it == config.skins.end() ? OldSkin{} : it->second;
  };
  man.body = skin(character_);
  man.head = skin(face_);
  return man;
}

}  // namespace pes
