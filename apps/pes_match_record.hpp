// --record and --repeat of pes_match: what a run plays into match files, and a file's match again (docs/match-file.md).
#pragma once

#include <array>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "pes/saves/match_file.hpp"
#include "pes_match_teams.hpp"

// The program's version and the system it runs on, as a match file names them.
std::string ProgramName();
std::string SystemName();
// The file the match that runs is being recorded in; "" without one.
std::string RecordedIn();

// Every match of the run into a file of its own in `folder`, of which the newest stay. Each line is out as soon as it is known.
class MatchRecorder {
 public:
  MatchRecorder(std::filesystem::path folder, uint64_t image, const pes::saves::MatchStart& start);
  void Order(int frame, const std::string& order);  // one ReadCoach took
  // A match has been laid down: `used` as SettingsInUse gives them.
  void Begin(MatchSettings used, uint64_t seed, std::array<pes::saves::MatchTeam, 2> teams, const std::array<uint32_t, 3>& officials);
  void Frame(const pes::MatchFrame& frame);

 private:
  void Put(const std::string& line);
  void End();  // the last frame's line, and the file is done

  std::filesystem::path folder_;
  pes::saves::MatchFile head_;  // what every match of this run shares
  std::vector<pes::saves::MatchOrder> pending_;  // taken before the match they are for was laid down
  pes::saves::MatchEnd last_;
  std::FILE* file_ = nullptr;
  bool over_ = false;  // the match of the last file has ended: what comes is nobody's
  int matches_ = 0;
};
