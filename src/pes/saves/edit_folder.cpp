// The EDIT folder: one file a team, teams/NUMBER-name.team (docs/team-files.md).

#include <algorithm>
#include <fstream>
#include <iterator>
#include <map>
#include <system_error>

#include "pes/saves/team.hpp"

namespace pes::saves {
namespace {

namespace fs = std::filesystem;

constexpr std::string_view kTeams = "teams", kEnding = ".team";

// The number a file's name begins with, 0 when it does not begin with one.
uint32_t NumberOfName(const fs::path& file) {
  const std::string name = file.filename().string();
  uint64_t number = 0;
  for (size_t i = 0; i < name.size() && name[i] >= '0' && name[i] <= '9' && number <= UINT32_MAX; ++i)
    number = 10 * number + uint64_t(name[i] - '0');
  return number <= UINT32_MAX ? uint32_t(number) : 0;
}

// The team files of the folder, by name; empty when it has no teams folder.
std::vector<fs::path> TeamFiles(const fs::path& folder) {
  std::vector<fs::path> files;
  std::error_code problem;
  for (fs::directory_iterator it(folder / kTeams, problem), end; !problem && it != end; it.increment(problem))
    if (it->path().extension() == kEnding) files.push_back(it->path());
  std::sort(files.begin(), files.end());
  return files;
}

// "711-cgl.team": the number, then what is left of the name in small letters and digits.
std::string FileName(const Team& team) {
  std::string name;
  for (const char c : team.name) {
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
      name += c;
    else if (c >= 'A' && c <= 'Z')
      name += char(c - 'A' + 'a');
    else if (!name.empty() && name.back() != '-')
      name += '-';
  }
  while (!name.empty() && name.back() == '-') name.pop_back();
  return std::to_string(team.number) + (name.empty() ? "" : "-" + name) + std::string(kEnding);
}

}  // namespace

std::vector<Team> ReadEditFolder(const fs::path& folder, std::vector<std::string>* errors, std::vector<std::string>* warnings) {
  std::vector<Team> teams;
  std::map<uint32_t, std::string> file_of;  // a team's number, the file it was read from
  const std::vector<fs::path> files = TeamFiles(folder);
  if (files.empty()) errors->push_back(folder.string() + ": there is no " + std::string(kTeams) + "/*" + std::string(kEnding));
  for (const fs::path& file : files) {
    const std::string name = std::string(kTeams) + "/" + file.filename().string();
    std::ifstream in(file, std::ios::binary);
    if (!in) {
      errors->push_back(name + ": cannot be read");
      continue;
    }
    const std::string text(std::istreambuf_iterator<char>(in), {});
    std::vector<std::string> wrong, skipped;
    std::vector<Team> read = ReadTeamFiles(text, &wrong, &skipped);
    for (const std::string& what : wrong) errors->push_back(name + ": " + what);
    for (const std::string& what : skipped) warnings->push_back(name + ": " + what);
    const uint32_t named = NumberOfName(file);
    if (named && read.size() == 1 && read[0].number != named) {
      errors->push_back(name + ": the file's name says team " + std::to_string(named) + ", its 'team' line " + std::to_string(read[0].number));
      continue;
    }
    for (Team& team : read) {
      const auto [first, is_new] = file_of.emplace(team.number, name);
      if (is_new)
        teams.push_back(std::move(team));
      else
        errors->push_back(name + ": team " + std::to_string(team.number) + " is in " + first->second + " already");
    }
  }
  return teams;
}

bool ExportTeams(const Save& save, const fs::path& folder, bool force, std::string* error) {
  std::error_code problem;
  fs::create_directories(folder / kTeams, problem);
  if (problem) return *error = "cannot make " + (folder / kTeams).string() + ": " + problem.message(), false;
  std::map<uint32_t, fs::path> there;
  for (const fs::path& file : TeamFiles(folder)) there.emplace(NumberOfName(file), file);
  std::vector<fs::path> targets;
  for (const Team& team : save.teams) {
    const auto old = there.find(team.number);
    if (old != there.end() && !force)
      return *error = old->second.string() + " is there already; nothing was written. --force writes over such files", false;
    targets.push_back(old != there.end() ? old->second : folder / kTeams / FileName(team));
  }
  for (size_t i = 0; i < save.teams.size(); ++i) {
    const std::string text = WriteTeamFile(save.teams[i]);
    std::ofstream out(targets[i], std::ios::binary);
    if (!out.write(text.data(), std::streamsize(text.size())).flush()) return *error = "cannot write " + targets[i].string(), false;
  }
  return true;
}

}  // namespace pes::saves
