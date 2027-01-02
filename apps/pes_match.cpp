// pes_match: PES's own match, run by the translated C++, one pes::MatchFrame per logic frame on the standard output.
//
//   pes_match STATE_DIR PES_EXE [PES_ROOT] [--teams | --menu | [--plan] --home TEAM --away TEAM] [--seed N] [--edit FOLDER]
//   pes_match STATE_DIR PES_EXE [PES_ROOT] --repeat MATCH_FILE [--check]
//
// --home-file, --away-file: a team file whose squad, players and tactics stand in place of the install's team of its number (docs/edit.md).
// --record FOLDER: every match the run plays is written into a file of its own there; the newest 20 stay (docs/match-file.md).
// --repeat FILE: plays such a file's match again, teams, settings, seed and orders, and says at its recorded end whether it was the same match.
// It takes no orders until then, or until the match is seen to be another one. Refused, with 2, when the image or the state is not the file's; --check asks only that.
// --system FILE: the match's settings that no option gives are taken from this system.conf (docs/system-file.md).
// --teams: lists the install's teams by number, and exits with 3 when no match runs in the state. --menu: the same for the menus before a match (pes_match_teams.hpp). --plan: both teams' game plans in place of a match (docs/ports/pes-port-CoachMode.md 9a). --home, --away: the numbers of two of them. PES takes the state's match down and loads theirs (docs/ports/pes-port-AnyTeams.md).
// --order TEXT, with --plan: a coach's order for the teams' plans, as before a match; may repeat.
// --edit: an EDIT folder (docs/edit.md): the sides' teams come from it when it has them, else from the install.
// PES_ROOT: the game's directory, for the files the match reads while it plays (a goal's scenes). Without it PES waits for them and goes on.
// STATE_DIR holds the match's memory: native_maps.txt and native_ctx.bin (native_replay.py writes both), mem.bin, and start.txt, whose lines are
//   set ADDRESS VALUE   a 4-byte word the state did not hold, both hex
//   at FRAME ADDRESS VALUE   a 4-byte word set before that frame (decimal, from 1)
//   post FRAME MESSAGE  a message PES's menus send into the match, sent in that frame
//   call FIRST LAST FUNCTION RCX   a function of PES's called before each of these frames
//   changes SIDE VALUE  the computer's changes of men on a side (order "auto changes"), as a saved state has it
// PES_EXE is PES2021.exe.
//
// The memory sits at the addresses it had in the game, which only a process of its own can promise. No page of it is executable: every
// instruction that runs is this program's. The pipe is the clock: a frame is computed as soon as there is room for it, so the match stays a
// few frames ahead of its reader, on a core of its own, and ends with it.
//
// Its parts, each in pes_match_NAME.cpp: state (the state directory), heap, files, crt and streams (the system PES calls), overrides
// (PES functions written out), dispatch (which code a call runs), answers (in place of the menus), flow (the match's course), frame,
// men, hud and people (what Godot is told), and coach, sound, popups, teams, record (match files), light, nets, objects, drawing, debug, emulate.
//
// The state is PES's own start's (tools/pes21_import/make_state.py), or was taken out of a running PES.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "os/fixed_memory.hpp"
#include "os/program.hpp"
#include "pes/cutscenes/chosen.hpp"
#include "pes/match_frame.hpp"
#include "pes/saves/match_file.hpp"
#include "pes/player_skills/give.hpp"
#include "pes/pes_replace.hpp"
#include "pes/player_skills/names.hpp"
#ifdef PES_CHECK
#include "../tests/made_up/made_up.hpp"
#endif
#include "pes_match_addresses.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_boot.hpp"
#include "pes_match_camera.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_drawing.hpp"
#include "pes_match_files.hpp"
#include "pes_match_flow.hpp"
#include "pes_match_frame.hpp"
#include "pes_match_light.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_pads.hpp"
#include "pes_match_popups.hpp"
#include "pes_match_process.hpp"
#include "pes_match_real.hpp"
#include "pes_match_record.hpp"
#ifdef PES_READS
#include "pes_match_reads.hpp"
#endif
#include "pes_match_sound.hpp"
#include "pes_match_state.hpp"
#include "pes_match_system.hpp"
#include "pes_match_team_file.hpp"
#include "pes_match_teams.hpp"
#include "pes/saves/system_file.hpp"
#include "pes/vfs.hpp"

namespace {

constexpr uint64_t kKernelFrame = 0x141B55FB0;                           // the caller of kGraphRun, which readies the graph first
constexpr uint64_t kGraphWorkers = 0x78;                                 // graph: how many workers share the next run (0: the caller does it all)
#ifdef PES_CHECK  // every call compared: a frame may run both sides of thousands, on a busy PC
constexpr unsigned kFrameLimit_s = 600;
#else
constexpr unsigned kFrameLimit_s = 20;  // a frame takes milliseconds, the first one reads its pages from the disk: one that takes this long loops
#endif
constexpr uint64_t kSceneCameraKey = 0x14213A180;  // the first function only a goal's scene reaches: a camera key between two others

constexpr int kNoMatch = 3;  // what --teams and --menu exit with for such a state
constexpr int kRefused = 2;  // --repeat: this match file is not to be played here

constexpr const char* kUsage =
    "usage: pes_match STATE_DIR PES_EXE [PES_ROOT] [--teams | --menu | [--plan] --home TEAM --away TEAM] [--seed N] [--one-match] [--edit FOLDER]\n"
    "       [--home-file TEAM_FILE] [--away-file TEAM_FILE] [--system SYSTEM_CONF] [--record FOLDER] | --repeat MATCH_FILE [--check]\n"
    "       the next match's settings: [--minutes N] [--extra-time 0|1] [--shoot-out 0|1] [--stadium N] [--ball N] [--night 0|1] [--weather 0|1|2] [--season 0|1] [--grass 0|1|2] [--pitch 0|1|2]\n"
    "       [--level N] [--injuries 0|1] [--all-styles 0|1] [--freehand 0|1] [--substitutions N] [--extra-substitutions N] [--home-condition N] [--away-condition N] [--home-kit N] [--away-kit N]\n"
    "       [--referee N] [--assistant-1 N] [--assistant-2 N]";

struct Options {
  const char* state_dir = nullptr;
  const char* image = nullptr;
  const char* game_root = nullptr;  // the third argument, when there is one
  bool reads_game_files = false;    // it is PES_ROOT, not an option
  uint32_t home = 0, away = 0;
  std::optional<uint64_t> seed;
  MatchSettings settings;
  bool one_match = false, teams_only = false, for_menus = false;
  bool plans_only = false;          // both teams' pes::MatchCoach on the standard output, in place of a match
  const char* edit_folder = nullptr;
  const char* team_files[2] = {};  // --home-file, --away-file: that side's team in place of the install's of its number
  std::vector<std::string> orders;  // --order: the coaches' orders the plans are to hold
  const char* stadium_pack = nullptr;  // its light with the stadium of this folder or .cpk (pes/stadium_pack.hpp) in place of PES's
  const char* light_file = nullptr;  // only work out the light of --stadium, for --night, --weather and --season, into this file
  const char* system_file = nullptr;
  const char* record_folder = nullptr;  // --record: where the match files go
  const char* repeat_file = nullptr;    // --repeat: the match file to play again
  bool check_only = false;              // --check: only whether it can be
};

Options ParseOptions(int argc, char** argv) {
  Options options;
  int plain = argc;  // the arguments before the first option
  for (int i = 1; i < argc; ++i) {
    const std::string_view option = argv[i];
    if (option == "--one-match" || option == "--check") {
      (option == "--check" ? options.check_only : options.one_match) = true, plain = std::min(plain, i);
      continue;
    }
    if (option == "--teams" || option == "--menu") {
      (option == "--teams" ? options.teams_only : options.for_menus) = true, plain = std::min(plain, i);
      continue;
    }
    if (option == "--plan") {
      options.plans_only = true, plain = std::min(plain, i);
      continue;
    }
    if (option == "--stadium-light" || option == "--stadium-pack" || option == "--edit" || option == "--home-file" || option == "--away-file" || option == "--system" ||
        option == "--record" || option == "--repeat") {
      plain = std::min(plain, i);
      if (++i == argc) break;
      (option == "--edit"        ? options.edit_folder
       : option == "--home-file" ? options.team_files[0]
       : option == "--away-file" ? options.team_files[1]
       : option == "--system"    ? options.system_file
       : option == "--record"    ? options.record_folder
       : option == "--repeat"    ? options.repeat_file
       : option == "--stadium-pack" ? options.stadium_pack
                                 : options.light_file) = argv[i];
      continue;
    }
    std::optional<uint32_t>* const setting = option.starts_with("--") ? Setting(options.settings, option.substr(2)) : nullptr;
    if (option != "--home" && option != "--away" && option != "--seed" && option != "--order" && !setting) continue;
    plain = std::min(plain, i);
    if (++i == argc) break;
    if (option == "--order") {
      options.orders.push_back(argv[i]);
      continue;
    }
    const uint64_t value = std::strtoull(argv[i], nullptr, 10);
    if (setting) *setting = uint32_t(value);
    else if (option == "--seed") options.seed = value;
    else (option == "--home" ? options.home : options.away) = uint32_t(value);
  }
  if ((plain != 3 && plain != 4) || !options.home != !options.away || (options.plans_only && !options.home) || (options.check_only && !options.repeat_file)) Die(kUsage);
  options.state_dir = argv[1];
  options.image = argv[2];
  options.game_root = argc > 3 ? argv[3] : nullptr;
  options.reads_game_files = plain == 4;
  return options;
}

// The settings and the EDIT folder of system.conf, under those the command line gives.
void TakeSystemFile(Options& options) {
  const char* const path = options.system_file;
  if (!path) return;
  std::ifstream file(path);
  if (!file) Die("cannot read the system file");
  const std::string text(std::istreambuf_iterator<char>(file), {});
  std::vector<std::string> told;
  const pes::saves::SystemFile system = pes::saves::SystemFile::Read(text, &told);
  for (const std::string& line : told) std::fprintf(stderr, "pes_match: %s, %s\n", path, line.c_str());
  for (const SettingName& setting : kSettingNames)
    if (!(options.settings.*setting.value))
      if (const std::optional<std::string> value = system.Value(setting.name)) options.settings.*setting.value = uint32_t(std::strtoul(value->c_str(), nullptr, 10));
  static const std::optional<std::string> edit = system.Value("edit");  // the options point into it for the run
  if (!options.edit_folder && edit) options.edit_folder = edit->c_str();
}

void OnTrouble(const char* what, uint64_t at, bool time_ran_out) {
  char line[128];
  pes::TellWhichOfOurs();
  std::snprintf(line, sizeof line, "pes_match: frame %d: %s at %#llx\n", g_frame_number, time_ran_out ? "loops" : what, static_cast<unsigned long long>(at));
  std::fputs(line, stderr);
  std::_Exit(1);
}

uint64_t ClockMs() {
  return uint64_t(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count());
}

// PES's functions run on the captured thread's block, on memory where every address is itself.
void SetUpCpu() {
  g_cpu.gs_base = g_capture.teb;
  g_cpu.mem.flat = reinterpret_cast<uint8_t*>(1);
  g_cpu.mem.flat_base = 1;
  g_cpu.mem.flat_size = ~0ULL >> 1;
  ListenForRefused();
}

// What was asked of this run's matches, on the command line and by the coaches, and how far it is carried out.
struct Orders {
  uint32_t home = 0, away = 0;
  MatchSettings settings;
  bool one_match = false;   // the program ends with its match
  bool teams_wait = false;  // two teams are to be loaded as soon as no match stands
  bool leaving = false, skip = false, left = false;
};

// --record's files, and --repeat's match until it has begun and ended.
struct Session {
  std::optional<MatchRecorder> recorder;
  std::optional<pes::saves::MatchFile> repeated;
  std::optional<pes::saves::MatchComparison> comparison;
  bool repeat_begins = false;  // the next match laid down is the file's
};

void ChooseCutscenes(const MatchSettings& settings) {
  pes::cutscenes::Choose({settings.entrance_scene.value_or(0), settings.entrance_cup.value_or(0), settings.entrance_stage.value_or(0)},
                         {settings.ending_scene.value_or(0), settings.ending_cup.value_or(0), settings.ending_stage.value_or(0)});
}

void TakeOrders(Orders& orders, Session& session) {
  for (const std::string& order : ReadCoach(g_frame_number))
    if (session.recorder) session.recorder->Order(g_frame_number, order);
  if (const auto next = AskedMatch()) {
    orders.home = next->home, orders.away = next->away, Update(orders.settings, next->settings), orders.teams_wait = orders.home != 0, orders.leaving = true,
    orders.left = !orders.teams_wait;
    ChooseCutscenes(orders.settings);
  }
  if (orders.one_match && orders.left && NoMatchStands()) {  // left at its end, or by the order "leave"; without the option the program waits for another match
    std::fprintf(stderr, "pes_match: frame %d: the match is taken down\n", g_frame_number);
    WriteRefused();
    pes::ReportReplaced();
    std::_Exit(0);
  }
  if (orders.one_match && !orders.left && WaitsAfterTheMatch()) orders.leaving = orders.left = true;  // its replays are over; nobody will come and leave
  orders.skip |= AskedSkip();
}

// What a team file gives a man that PES's record cannot hold: our skills, Star and a player's own goal celebration.
void GiveOurs(const pes::saves::Player& player) {
  uint32_t celebrated = 0;
  for (const uint8_t c : player.celebrations)
    if (!celebrated && c > pes::player_skills::kPesCelebrations &&
        c <= pes::player_skills::kPesCelebrations + std::size(pes::player_skills::kCelebrated))
      celebrated = pes::player_skills::kCelebrated[c - pes::player_skills::kPesCelebrations - 1];
  pes::player_skills::Give(player.id, player.skills & ~pes::player_skills::kPesSkills, celebrated, player.star);
}

// The teams that files have given, by number, as a match file holds them.
std::map<uint32_t, std::string> g_given_teams;

// A file's team into the install's records, which keep it for every match of this run.
void PutOwnTeam(const pes::saves::Team& team, const char* from) {
  g_given_teams[team.number] = pes::saves::MatchTeamText(team);
  std::string error;
  if (!PutTeamFile(CallPes, team, &error)) {
    std::fprintf(stderr, "pes_match: %s, team %u: %s\n", from, team.number, error.c_str());
    Die("cannot take a team file");
  }
  for (const pes::saves::Player& player : team.players) GiveOurs(player);
}

// --home-file, --away-file: those files' teams. Their numbers, so that the EDIT folder does not go over them.
uint32_t g_file_teams[2] = {};
void PutTeamFiles(const Options& options) {
  for (int side = 0; side < 2; ++side) {
    const char* path = options.team_files[side];
    if (!path) continue;
    std::ifstream file(path);
    if (!file) Die("cannot read a team file");
    const std::string text(std::istreambuf_iterator<char>(file), {});
    std::string error;
    std::vector<std::string> warnings;
    const std::optional<pes::saves::Team> team = pes::saves::ReadTeamFile(text, &error, &warnings);
    for (const std::string& warning : warnings) std::fprintf(stderr, "pes_match: %s: %s\n", path, warning.c_str());
    if (!team) {
      std::fprintf(stderr, "pes_match: %s: %s\n", path, error.c_str());
      Die("cannot take a team file");
    }
    const uint32_t asked = side ? options.away : options.home;
    if (asked && team->number != asked)
      std::fprintf(stderr, "pes_match: %s holds team %u, and team %u was asked for\n", path, team->number, asked);
    PutOwnTeam(*team, path);
    g_file_teams[side] = team->number;
  }
}

// --edit: the folder's teams of these two numbers, or all of them for 0 and 0. A team without a squad stays the install's.
void PutFromEdit(const char* folder, uint32_t home, uint32_t away) {
  static std::vector<pes::saves::Team> teams;
  static std::vector<std::string> errors;
  static bool read = false;
  if (!folder) return;
  if (!read) {
    std::vector<std::string> warnings;
    teams = pes::saves::ReadEditFolder(folder, &errors, &warnings);
    for (const std::string& what : warnings) std::fprintf(stderr, "pes_match: %s\n", what.c_str());
    for (const std::string& what : errors) std::fprintf(stderr, "pes_match: %s\n", what.c_str());
    read = true;
  }
  for (const uint32_t asked : {home, away})  // a broken file may be the one that holds a side's team
    if (asked && !errors.empty() && std::none_of(teams.begin(), teams.end(), [&](const auto& t) { return t.number == asked; }))
      Die("the EDIT folder has files that cannot be read, and a side's team is in none of the others");
  for (const pes::saves::Team& team : teams) {
    const bool wanted = (!home && !away) || team.number == home || team.number == away;
    if (wanted && !team.players.empty() && team.number != g_file_teams[0] && team.number != g_file_teams[1]) PutOwnTeam(team, folder);
  }
}

// A team of the match as it is played: the file's that gave it, else the install's as its records hold it.
pes::saves::MatchTeam TeamOfTheMatch(uint32_t number) {
  if (const auto given = g_given_teams.find(number); given != g_given_teams.end()) return {true, given->second};
  return {false, pes::saves::MatchTeamText(ReadTeamRecords(CallPes, number))};
}

// The match file's teams into the records, where the install here does not hold them as they are.
void PutRepeatedTeams(const pes::saves::MatchFile& match) {
  for (const pes::saves::MatchTeam& team : match.teams) {
    std::string error;
    const std::optional<pes::saves::Team> read = pes::saves::ReadMatchTeam(team.text, &error);
    if (!team.from_file) {
      if (pes::saves::MatchTeamText(ReadTeamRecords(CallPes, read->number)) == team.text) continue;
      std::fprintf(stderr, "pes_match: team %u of this PES install differs from the match file's: the file's team plays, and it may not be the same match\n", read->number);
    }
    PutOwnTeam(*read, "the match file");
  }
}

// Every match of a run is another one, as in PES. Played alone with --seed and the number told here, a later one gets the same random numbers; that it is
// not always the same match to its end is open (docs/ports/pes-port-SimSpeed.md).
void NextSeed() {
  static bool first = true;
  if (!std::exchange(first, false)) {
    ++g_seed;
    std::fprintf(stderr, "pes_match: the next match has the seed %llu\n", static_cast<unsigned long long>(g_seed));
  }
  SeedProgram(g_seed);
}

void CarryOutOrders(Orders& orders, const char* edit_folder, Session& session) {
  if (orders.skip) orders.skip = !SkipScene();
  if (orders.leaving) SkipScene(true);  // PES leaves a match from its kick-off on
  if (orders.leaving && MatchRuns()) SendToMatch(kLeaveMatch);
  orders.leaving = orders.leaving && !MatchRuns() && !NoMatchStands();
  if (orders.teams_wait && NoMatchStands()) {
    PutFromEdit(edit_folder, orders.home, orders.away);
    if (session.repeat_begins) PutRepeatedTeams(*session.repeated);
    NextSeed();
    std::array<pes::saves::MatchTeam, 2> teams;
    if (session.recorder) teams = {TeamOfTheMatch(orders.home), TeamOfTheMatch(orders.away)};
    if (!PutTeams(CallPes, orders.home, orders.away, orders.settings)) Die("the install lacks a team, or both");
    AppointOfficials(orders.settings, g_seed);
    if (std::exchange(session.repeat_begins, false)) SetOfficials(session.repeated->officials);
    if (OrdersIntoTheTeams()) RefillPlan(CallPes);
    StartMatch(CallPes);
    if (session.recorder) session.recorder->Begin(SettingsInUse(orders.settings), g_seed, std::move(teams), Officials());
    g_match_is_new = true;
    orders.teams_wait = false;
  }
}

// --repeat: the file, if its match can be played with this image and state; its settings, teams and seed in place of the options'.
void TakeMatchFile(Options& options, Session& session) {
  const auto refuse = [&](const std::string& why) {
    std::fprintf(stderr, "pes_match: %s: %s\n", options.repeat_file, why.c_str());
    std::_Exit(kRefused);
  };
  std::ifstream file(options.repeat_file, std::ios::binary);
  if (!file) refuse("cannot be read");
  const std::string text(std::istreambuf_iterator<char>(file), {});
  std::string error;
  session.repeated = pes::saves::ReadMatchFile(text, &error);
  if (!session.repeated) refuse(error);
  const pes::saves::MatchFile& match = *session.repeated;
  if (const std::string why = pes::saves::MatchRefusal(match, pes::saves::ExeId(options.image), pes::saves::StateOf(options.state_dir)); !why.empty())
    refuse(why);
  MatchSettings settings;
  for (const auto& [name, value] : match.settings)
    if (std::optional<uint32_t>* const setting = Setting(settings, name)) *setting = value;
    else refuse("this version has no setting " + name);
  uint32_t teams[2] = {};
  for (int side = 0; side < 2; ++side) {
    const std::optional<pes::saves::Team> team = pes::saves::ReadMatchTeam(match.teams[side].text, &error);
    if (!team) refuse("a team cannot be read: " + error);
    teams[side] = team->number;
  }
  for (const std::string& note : pes::saves::MatchNotes(match, ProgramName(), SystemName())) std::fprintf(stderr, "pes_match: %s\n", note.c_str());
  if (!match.end && match.checks.empty()) std::fprintf(stderr, "pes_match: the file ends before there is anything to compare the match with\n");
  options.settings = settings;
  options.home = teams[0], options.away = teams[1];
  options.seed = match.seed;
  options.edit_folder = nullptr;
  options.team_files[0] = options.team_files[1] = nullptr;
  session.comparison.emplace(match);
  session.repeat_begins = true;
  RepeatOrders(match.orders, session.comparison->LastFrame());
}

// --stadium-light: the light of the asked stadium into the file, in place of a match.
void SolveLight(const Options& options) {
  pes::PesVfs vfs;
  std::string error;
  const MatchSettings& settings = options.settings;
  const StadiumLightWish wish{int(settings.stadium.value_or(0)), int(settings.season.value_or(0)), settings.night.value_or(0) != 0, settings.weather.value_or(0) != 0};
  const pes::StadiumPack pack{options.stadium_pack ? options.stadium_pack : "", wish.stadium, {}};
  if (!vfs.Mount(options.game_root, &error) || (options.stadium_pack && !vfs.LayStadium(&pack, &error)) || !SolveStadiumLight(g_cpu, vfs, wish, options.light_file, &error)) Die(error.c_str());
}

// --plan: how the two teams would come into a match.
void WritePlans(const Options& options) {
  if (!NoMatchStands()) Die("a match stands in this state: its frames hold the plans");
  if (!PutTeams(CallPes, options.home, options.away, options.settings, false)) Die("the install lacks a team, or both");
  for (const std::string& line : options.orders) OrderBeforeTheMatch(line);
  OrdersIntoTheTeams();
  static pes::MatchCoach plans[2];
  ReadPlansBeforeTheMatch(plans, options.settings.condition_seed.has_value());
  os::WriteOut(plans, sizeof plans);
}

// One logic frame after another until the reader goes, each sent to it.
int PlayFrames(const Options& options, const StartScript& script, Orders& orders, Session& session) {
  const uint64_t graph = g_capture.gpr[RCX];
  const Call whole_frame = {kKernelFrame, g_capture.gpr[RBX], g_capture.gpr[RDI]};  // its two arguments, which it held there when it called the graph
  Call frame = g_frame_number ? whole_frame : Call{kGraphRun, graph, g_capture.gpr[RDX]};  // the capture was taken inside a frame, a saved state after one
  for (++g_frame_number;; ++g_frame_number) {
    os::EndAfter(kFrameLimit_s);
    SetPopupFrame(g_frame_number);
    SetSoundFrame(g_frame_number);
    const auto began = std::chrono::steady_clock::now();
#ifdef PES_READS
    GuardStateAgain();
#endif
    script.Apply(g_frame_number);
    TakeOrders(orders, session);
    CarryOutOrders(orders, options.edit_folder, session);
    FeedReplay();
    SetCamera();
    AnswerLightPackages();
    StopMovies();
    ReadFiles();
    Store(graph + kGraphWorkers, uint32_t{0});  // one frame's setting: the graph takes it and leaves "all"
    if (options.light_file) {
      SolveLight(options);
      return 0;
    }
    RunFrame(frame);
    frame = whole_frame;
    if (!BesideReal()) StepNets(g_cpu, kDrawStep_s);  // PES's go on a thread of their own: a state from between two frames may hold one half done
    StepSounds();
    PressContinue();
    PlayReplay();
    SaveStateIfAsked();
#ifdef PES_CHECK
    StartFromCapture();
    pes::made_up::AfterFrame(g_cpu, g_frame_number);
#endif
    const float frame_ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - began).count();
    os::EndAfter(0);  // waiting for the reader is not looping
#ifdef PES_EMULATE
    TraceOwner();
#endif
    WriteRefused();  // before the frame goes: the reader may end the program by leaving
    if (const pes::MatchFrame* const sent = SendFrame(g_frame_number, frame_ms)) {
      if (session.recorder) session.recorder->Frame(*sent);
      if (session.comparison) {
        if (const std::optional<std::string> told = session.comparison->At(pes::saves::MarkOf(*sent))) std::fprintf(stderr, "pes_match: %s\n", told->c_str());
        if (session.comparison->Parted()) ReleaseRepeat();
      }
    }
  }
}

}  // namespace

int main(int argc, char** argv) {
  Options options = ParseOptions(argc, argv);
  if (!os::KeepClear(argv)) Die("cannot fix the address layout");  // may start the program anew
  TakeSystemFile(options);
  static Session session;
  if (options.repeat_file) TakeMatchFile(options, session);
  if (options.check_only) return 0;
  os::OnTrouble(OnTrouble);
  LoadState(options.state_dir, options.image);
#ifdef PES_READS
  GuardState();
#endif
  if (options.teams_only) return ListTeams(), NoMatchStands() ? kNoMatch : 0;
  ReadRuntimeSlots();
  if (options.reads_game_files) {  // a layer without the scenes' functions plays on without their files
    if (LayerHolds(kSceneCameraKey)) g_files.Mount(options.game_root);
    else std::fprintf(stderr, "pes_match: the layer holds no goal scenes; they are not played\n");
  }
  std::optional<uint64_t> seed = options.seed;
  StartScript script = ReadStartScript(options.state_dir, seed);
  g_seed = seed ? *seed : ClockMs();
  // PES's own start: a repeat goes on from the file's frame and clock, so that any such start gives the same match.
  if (session.repeated && session.repeated->start.pes) g_frame_number = int(session.repeated->start.frame), script.own_clock_ms = session.repeated->start.clock;
  if (options.record_folder && !session.repeated) {
    pes::saves::MatchStart start = pes::saves::StateOf(options.state_dir);
    if (start.pes) start.frame = uint32_t(g_frame_number), start.clock = script.own_clock_ms;
    session.recorder.emplace(options.record_folder, pes::saves::ExeId(options.image), start);
  }
  std::fprintf(stderr, "pes_match: a match loaded in this run has the seed %llu\n", static_cast<unsigned long long>(g_seed));

  SetUpCpu();
  if (std::getenv("PES_BOOT")) return SetInstall(options.game_root), BootPes(options.state_dir), 0;
  if (script.own_clock_ms) GoOnFromOwnStart(options.state_dir, script.own_clock_ms);
  PutTeamFiles(options);
  if (options.for_menus) PutFromEdit(options.edit_folder, 0, 0);
  else if (options.home) PutFromEdit(options.edit_folder, options.home, options.away);
  if (options.for_menus) return ListForMenus(CallPes), NoMatchStands() ? kNoMatch : 0;
  if (options.plans_only) return WritePlans(options), 0;
  if (g_capture.entry != kGraphRun) Die("the state is not one of a frame about to run its graph", g_capture.entry);
  Orders orders{options.home, options.away, options.settings, options.one_match, options.home != 0};
  ChooseCutscenes(orders.settings);
  if (!options.light_file && (!orders.teams_wait && NoMatchStands())) Die("no match runs in this state: name two teams with --home and --away");
  if (orders.teams_wait && !NoMatchStands()) SendToMatch(kLeaveMatch);
  return PlayFrames(options, script, orders, session);
}
