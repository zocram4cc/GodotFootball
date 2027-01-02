#include "pes/stadium_pack.hpp"

#include <algorithm>
#include <cstdio>
#include <map>
#include <regex>
#include <set>

#include "os/file.hpp"

namespace pes {
namespace {

namespace fs = std::filesystem;

std::string Lower(std::string text) {
  for (char& c : text) c = char(std::tolower(static_cast<unsigned char>(c)));
  return text;
}

}  // namespace

std::string StadiumFolderName(int slot) {
  char name[16];
  std::snprintf(name, sizeof name, "st%03d", slot);
  return name;
}

std::vector<std::string> CpksBeside(const std::string& cpk) {
  const fs::path own = os::PathOf(cpk);
  std::vector<std::string> out;
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(own.parent_path(), ec))
    if (entry.path().filename() != own.filename() && Lower(os::Utf8Of(entry.path().extension().u8string())) == ".cpk") out.push_back(os::Utf8Of(entry.path().u8string()));
  std::sort(out.rbegin(), out.rend());
  return out;
}

std::string OldStadiumPath(const std::string& packed) {
  const std::string path = Lower(packed);
  const size_t root = path.find("model/bg/");
  if (root == std::string::npos || (root > 0 && path[root - 1] != '/')) return {};
  const std::string below = path.substr(root);
  // Not its hoardings or its teams' flags: those would stand in front of this game's. Of every stadium: some are made of another's parts.
  for (const char* kind : {"stadium/", "sky/", "audi/area/", "pitch/"})
    if (below.starts_with(std::string("model/bg/") + kind)) return "common/bg/" + below;
  return {};
}

std::vector<StadiumPackFile> StadiumPackFiles(const StadiumPack& pack) {
  static const std::regex kTakenApart(R"(^(.*)_(fpkd?)_extracted/(.*)$)");
  const fs::path folder = os::PathOf(pack.path);
  const std::string home = "Asset/model/bg/" + StadiumFolderName(pack.slot) + "/";
  std::map<std::string, StadiumPackFile> apart;
  std::set<std::string> packed;
  std::vector<StadiumPackFile> out;
  std::error_code ec;
  for (auto it = fs::recursive_directory_iterator(folder, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec)) {
    if (!it->is_regular_file()) continue;
    std::string path = os::Utf8Of(fs::relative(it->path(), folder).generic_u8string());
    if (pack.old_number) {
      if (std::string at = OldStadiumPath(path); !at.empty()) out.push_back({std::move(at), {{{}, it->path()}}});
      continue;
    }
    std::smatch m;
    if (std::regex_match(path, m, kTakenApart)) {
      std::string member = m[3];
      if (member.ends_with(".fox2.xml")) member.resize(member.size() - 4);  // ParseFox2 reads either form
      auto& file = apart[home + m[1].str() + "." + m[2].str()];
      file.parts.push_back({member, it->path()});
      continue;
    }
    if (path.starts_with("thumb/")) path = "common/render/thumbnail/stadium/" + path.substr(6);
    else path = home + path;
    // The packs keep their pictures as .dds; the game asks for .ftex, and the reader of pictures takes either.
    if (path.find("/#windx11/") != std::string::npos && path.ends_with(".dds")) path.replace(path.size() - 4, 4, ".ftex");
    packed.insert(Lower(path));
    out.push_back({std::move(path), {{{}, it->path()}}});
  }
  for (auto& [path, file] : apart) {
    if (packed.contains(Lower(path))) continue;  // there is a whole one too
    file.path = path;
    std::sort(file.parts.begin(), file.parts.end(), [](const auto& a, const auto& b) { return a.member < b.member; });
    out.push_back(std::move(file));
  }
  return out;
}

}  // namespace pes
