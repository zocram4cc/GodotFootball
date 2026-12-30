#include "pes_match_record.hpp"

#include <ctime>
#include <utility>

#ifndef _WIN32
#include <gnu/libc-version.h>
#endif

#include "build_commit.h"
#include "os/program.hpp"

namespace {
constexpr size_t kKept = 20;                // match files in the folder
constexpr int kCheckEvery_frames = 3000;    // a hash of where all stand, about a minute of play apart
}  // namespace

std::string ProgramName() { return PES_BUILD_COMMIT; }

std::string SystemName() {
#ifdef _WIN32
  return "windows";
#else
  return std::string("linux glibc ") + gnu_get_libc_version();  // its mathematics: the last digit of a sine differs from system to system
#endif
}

static std::string g_recorded_in;
std::string RecordedIn() { return g_recorded_in; }

MatchRecorder::MatchRecorder(std::filesystem::path folder, uint64_t image, const pes::saves::MatchStart& start) : folder_(std::move(folder)) {
  head_.program = ProgramName();
  head_.system = SystemName();
  head_.image = image;
  head_.start = start;
}

void MatchRecorder::Put(const std::string& line) {
  std::fwrite(line.data(), 1, line.size(), file_);
  std::fflush(file_);
}

void MatchRecorder::End() {
  if (!file_) return;
  if (last_.frame) Put(pes::saves::MatchFileLine(last_));
  std::fclose(file_);
  file_ = nullptr;
}

void MatchRecorder::Order(int frame, const std::string& order) {
  // These two end the match; the file ends with it, and what follows is for the next.
  if (order == "leave" || order.starts_with("match ")) {
    End();
    over_ = false;
    pending_.clear();
    return;
  }
  if (file_) Put(pes::saves::MatchFileLine(pes::saves::MatchOrder{frame, order}));
  else if (!over_) pending_.push_back({frame, order});
}

void MatchRecorder::Begin(MatchSettings used, uint64_t seed, std::array<pes::saves::MatchTeam, 2> teams, const std::array<uint32_t, 3>& officials) {
  End();
  pes::saves::MatchFile match = head_;
  match.seed = seed;
  match.officials = officials;
  match.teams = std::move(teams);
  for (const SettingName& setting : kSettingNames)
    if (used.*setting.value) match.settings.emplace_back(setting.name, *(used.*setting.value));
  if (matches_++) match.note = "a later match of one run of the program: it may not repeat";
  char stamp[20] = {};
  const tm now = os::LocalTime(std::time(nullptr));
  std::strftime(stamp, sizeof stamp, "%Y%m%d-%H%M%S", &now);
  const std::filesystem::path path = pes::saves::NewMatchFile(folder_, stamp, kKept);
  file_ = std::fopen(path.string().c_str(), "wb");
  over_ = false;
  last_ = {};
  if (!file_) {
    std::fprintf(stderr, "pes_match: the match is not recorded: %s cannot be written\n", path.string().c_str());
    return;
  }
  Put(pes::saves::MatchFileHead(match));
  for (const pes::saves::MatchOrder& order : std::exchange(pending_, {})) Put(pes::saves::MatchFileLine(order));
  g_recorded_in = path.string();
  std::fprintf(stderr, "pes_match: the match is recorded in %s\n", path.string().c_str());
}

void MatchRecorder::Frame(const pes::MatchFrame& frame) {
  if (!file_) return;
  last_ = pes::saves::MarkOf(frame);
  if (frame.over) {
    End();
    over_ = true;
  } else if (last_.frame % kCheckEvery_frames == 0) {
    Put(pes::saves::MatchFileLine(pes::saves::MatchMark{last_.frame, last_.places}));
  }
}
