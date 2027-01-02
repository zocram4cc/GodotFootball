// Looking through a folder for stadium packs: the game's part alone, for it unpacks files (the match program has no zlib).
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <regex>
#include <set>
#include <string_view>

#include "os/file.hpp"
#include "pes/cpk.hpp"
#include "pes/inflate.hpp"
#include "pes/stadium_pack.hpp"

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

// "common/bg/model/bg/stadium/st002/st_df.xml": an old stadium's list of parts says that there is one.
int OldNumberOf(const std::string& path) {
  static const std::regex kList(R"((?:^|.*/)model/bg/stadium/st(\d{3})/st_df\.xml)");
  std::smatch m;
  const std::string low = Lower(path);
  return std::regex_match(low, m, kList) ? std::atoi(m[1].str().c_str()) : 0;
}

std::optional<std::vector<uint8_t>> FileOf(const fs::path& path) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return std::nullopt;
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

// A list may name no part at all: 4cc's packs empty a stadium that way.
bool NamesParts(std::optional<std::vector<uint8_t>> list) {
  std::string error;
  if (list && IsWesys(*list)) list = UnwrapWesys(*list, "st_df.xml", &error);
  return list && std::string_view(reinterpret_cast<const char*>(list->data()), list->size()).find("<model") != std::string_view::npos;
}

void AddOld(const std::string& path, const std::string& name, const std::set<int>& numbers, std::vector<StadiumPack>* out) {
  for (const int number : numbers) out->push_back({path, kOldStadiumSlot, numbers.size() == 1 ? name : name + " " + StadiumFolderName(number), number});
}

// A .cpk may hold several: as stNNN/#Win/..., or each as a stNNN.cpk of its own.
void FindInCpk(const fs::path& file, std::vector<StadiumPack>* out) {
  CpkArchive cpk;
  std::string error;
  if (!cpk.Open(os::Utf8Of(file.u8string()), &error)) return;
  static const std::regex kStadium(R"(^asset/model/bg/st(\d{3})(?:/#win/st\d{3}\.fpk|\.cpk)$)");
  std::set<int> slots, old;
  for (const CpkEntry& entry : cpk.Entries()) {
    std::smatch m;
    const std::string path = Lower(entry.path);
    if (std::regex_match(path, m, kStadium)) slots.insert(std::atoi(m[1].str().c_str()));
    if (const int number = OldNumberOf(path); number && NamesParts(cpk.Read(entry, &error))) old.insert(number);
  }
  const std::string stem = os::Utf8Of(file.stem().u8string());
  for (const int slot : slots) out->push_back({os::Utf8Of(file.u8string()), slot, slots.size() == 1 ? stem : stem + " " + StadiumFolderName(slot)});
  AddOld(os::Utf8Of(file.u8string()), stem, old, out);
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
  static constexpr const char* kOldRoots[] = {"common/bg/model/bg/stadium", "bg/model/bg/stadium", "model/bg/stadium"};
  for (const char* root : kOldRoots) {
    if (!fs::is_directory(folder / root, ec)) continue;
    std::set<int> old;
    for (const auto& entry : fs::directory_iterator(folder / root, ec))
      if (const int number = OldNumberOf(std::string(root) + "/" + NameOf(entry.path()) + "/st_df.xml"); number && NamesParts(FileOf(entry.path() / "st_df.xml"))) old.insert(number);
    const std::string name = NoteLine(folder / "note.txt", "name");
    AddOld(os::Utf8Of(folder.u8string()), name.empty() ? NameOf(folder) : name, old, out);
    return;
  }
  for (const auto& entry : fs::directory_iterator(folder, ec)) {
    if (entry.is_directory(ec) && depth < kDeepest) FindInFolder(entry.path(), depth + 1, out);
    else if (Lower(os::Utf8Of(entry.path().extension().u8string())) == ".cpk") FindInCpk(entry.path(), out);
  }
}

}  // namespace

std::vector<StadiumPack> FindStadiumPacks(const std::string& folder) {
  std::vector<StadiumPack> out;
  FindInFolder(os::PathOf(folder), 0, &out);
  std::sort(out.begin(), out.end(), [](const StadiumPack& a, const StadiumPack& b) { return std::tie(a.name, a.path, a.slot) < std::tie(b.name, b.path, b.slot); });
  std::map<std::string, int> seen;
  for (StadiumPack& pack : out)
    if (const int nth = ++seen[pack.name]; nth > 1) pack.name += " (" + std::to_string(nth) + ")";
  return out;
}

}  // namespace pes
