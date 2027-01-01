#include "pes/stadium_pack.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <regex>
#include <set>

#include "os/file.hpp"
#include "pes/cpk.hpp"

namespace pes {
namespace {

namespace fs = std::filesystem;

constexpr const char* kPacked = "#Win";  // the folder of a stadium's .fpk files
constexpr int kDeepest = 3;              // folders in folders: "017 - planet namek/017 - planet namek"

std::string Lower(std::string text) {
  for (char& c : text) c = char(std::tolower(static_cast<unsigned char>(c)));
  return text;
}
std::string NameOf(const fs::path& path) { return os::Utf8Of(path.filename().u8string()); }

// "Slot: 43" and "Name: /vrg/ - Benuldy's" of a note.txt, in any case.
std::string NoteLine(const fs::path& note, const std::string& what) {
  std::ifstream in(note, std::ios::binary);
  for (std::string line; std::getline(in, line);) {
    if (line.starts_with("\xEF\xBB\xBF")) line.erase(0, 3);
    if (!Lower(line).starts_with(what + ":")) continue;
    const size_t from = line.find_first_not_of(" \t", what.size() + 1), to = line.find_last_not_of(" \t\r");
    return from == std::string::npos ? std::string() : line.substr(from, to - from + 1);
  }
  return {};
}

// The number in the names of the files below: "st043".
int SlotOfFiles(const fs::path& folder) {
  static const std::regex kNumber(R"((?:^|_)st(\d{3})(?:[_.]|$))");
  std::error_code ec;
  for (const auto& file : fs::recursive_directory_iterator(folder, ec)) {
    std::smatch m;
    const std::string name = Lower(NameOf(file.path()));
    if (std::regex_search(name, m, kNumber)) return std::atoi(m[1].str().c_str());
  }
  return 0;
}

void FindInFolder(const fs::path& folder, int depth, std::vector<StadiumPack>* out);

// A .cpk may hold several: as stNNN/#Win/..., or each as a stNNN.cpk of its own.
void FindInCpk(const fs::path& file, std::vector<StadiumPack>* out) {
  CpkArchive cpk;
  std::string error;
  if (!cpk.Open(os::Utf8Of(file.u8string()), &error)) return;
  static const std::regex kStadium(R"(^asset/model/bg/st(\d{3})(?:/#win/st\d{3}\.fpk|\.cpk)$)");
  std::set<int> slots;
  for (const CpkEntry& entry : cpk.Entries()) {
    std::smatch m;
    const std::string path = Lower(entry.path);
    if (std::regex_match(path, m, kStadium)) slots.insert(std::atoi(m[1].str().c_str()));
  }
  const std::string stem = os::Utf8Of(file.stem().u8string());
  for (const int slot : slots) out->push_back({os::Utf8Of(file.u8string()), slot, slots.size() == 1 ? stem : stem + " " + StadiumFolderName(slot)});
}

void FindInFolder(const fs::path& folder, int depth, std::vector<StadiumPack>* out) {
  std::error_code ec;
  if (fs::is_directory(folder / kPacked, ec)) {
    const fs::path note = folder / "note.txt";
    const int told = std::atoi(NoteLine(note, "slot").c_str());
    const std::string name = NoteLine(note, "name");
    if (const int slot = told > 0 ? told : SlotOfFiles(folder / kPacked); slot > 0)
      out->push_back({os::Utf8Of(folder.u8string()), slot, name.empty() ? NameOf(folder) : name});
    return;
  }
  for (const auto& entry : fs::directory_iterator(folder, ec)) {
    if (entry.is_directory(ec) && depth < kDeepest) FindInFolder(entry.path(), depth + 1, out);
    else if (Lower(os::Utf8Of(entry.path().extension().u8string())) == ".cpk") FindInCpk(entry.path(), out);
  }
}

}  // namespace

std::string StadiumFolderName(int slot) {
  char name[16];
  std::snprintf(name, sizeof name, "st%03d", slot);
  return name;
}

std::vector<StadiumPack> FindStadiumPacks(const std::string& folder) {
  std::vector<StadiumPack> out;
  FindInFolder(os::PathOf(folder), 0, &out);
  std::sort(out.begin(), out.end(), [](const StadiumPack& a, const StadiumPack& b) { return std::tie(a.name, a.path, a.slot) < std::tie(b.name, b.path, b.slot); });
  std::map<std::string, int> seen;
  for (StadiumPack& pack : out)
    if (const int nth = ++seen[pack.name]; nth > 1) pack.name += " (" + std::to_string(nth) + ")";
  return out;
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
