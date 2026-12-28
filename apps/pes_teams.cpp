// The teams of an EDIT save of PES 17 to 21, as team files (docs/team-files.md).
//   pes_teams SAVE                 lists the save's teams
//   pes_teams SAVE NUMBER [FILE]   writes one team, to FILE or to the screen
//   pes_teams --check FILE         reads a team file and says what is wrong with it

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "pes/saves/team.hpp"

namespace {

int Fail(const std::string& what) {
  std::fprintf(stderr, "pes_teams: %s\n", what.c_str());
  return 1;
}

bool Slurp(const std::filesystem::path& path, std::string* out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) return false;
  out->assign(std::istreambuf_iterator<char>(in), {});
  return true;
}

}  // namespace

int main(int argc, char** argv) {
  const std::vector<std::string> args(argv + 1, argv + argc);
  if (args.empty() || args.size() > 3 || (args[0] == "--check" && args.size() != 2))
    return Fail("usage: pes_teams SAVE [NUMBER [FILE.team]] | pes_teams --check FILE.team");
  std::string text, error;
  if (args[0] == "--check") {
    if (!Slurp(args[1], &text)) return Fail("cannot read " + args[1]);
    std::vector<std::string> errors, warnings;
    const std::vector<pes::saves::Team> teams = pes::saves::ReadTeamFiles(text, &errors, &warnings);
    for (const std::string& warning : warnings) std::fprintf(stderr, "%s: %s\n", args[1].c_str(), warning.c_str());
    for (const std::string& wrong : errors) std::fprintf(stderr, "%s: %s\n", args[1].c_str(), wrong.c_str());
    for (const auto& team : teams)
      std::printf("team %u %s, %zu players: fine\n", team.number, team.name.c_str(), team.players.size());
    return errors.empty() ? 0 : 1;
  }
  if (!Slurp(args[0], &text)) return Fail("cannot read " + args[0]);
  const auto save = pes::saves::OpenSave({reinterpret_cast<const uint8_t*>(text.data()), text.size()}, &error);
  if (!save) return Fail(args[0] + ": " + error);
  if (args.size() == 1) {
    std::printf("PES %d, %zu teams\n", 2000 + save->version, save->teams.size());
    for (const auto& team : save->teams) std::printf("%6u  %3zu players  %s\n", team.number, team.players.size(), team.name.c_str());
    return 0;
  }
  for (const auto& team : save->teams) {
    if (std::to_string(team.number) != args[1]) continue;
    const std::string out = pes::saves::WriteTeamFile(team);
    if (args.size() == 2) {
      std::fwrite(out.data(), 1, out.size(), stdout);
      return 0;
    }
    std::ofstream file(args[2], std::ios::binary);
    if (!file.write(out.data(), std::streamsize(out.size()))) return Fail("cannot write " + args[2]);
    return 0;
  }
  return Fail("the save has no team " + args[1]);
}
