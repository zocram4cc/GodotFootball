// Teams of PES 17 to 21: the team file (docs/edit.md) and the EDIT saves (src/pes/saves/).
// Real data is given at run time only: PES_EDIT_SAVES (EDIT00000000 paths, ':' between them) and PES_4CC_SAMPLES (the
// tests/fixtures folder of 4cc-studio's pes_savefile, whose pesNN_parity.4ccs are 4ccEditor's own export of a team of the same save).

#include <gtest/gtest.h>
#include <zlib.h>

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

#include "pes/editsave.hpp"
#include "pes/player_skills/names.hpp"
#include "pes/saves/pes_system.hpp"
#include "pes/saves/save_data.hpp"

namespace {

using namespace pes::saves;

std::vector<uint8_t> Bytes(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  EXPECT_TRUE(in) << "cannot open " << path;
  return std::vector<uint8_t>(std::istreambuf_iterator<char>(in), {});
}

void ExpectSame(const Team& got, const Team& want) {
  EXPECT_EQ(got.pes, want.pes);
  EXPECT_EQ(got.models, want.models);
  EXPECT_EQ(got.number, want.number);
  EXPECT_EQ(got.name, want.name);
  EXPECT_EQ(got.short_name, want.short_name);
  ASSERT_EQ(got.players.size(), want.players.size());
  for (size_t i = 0; i < want.players.size(); ++i) EXPECT_TRUE(got.players[i] == want.players[i]) << "player " << i + 1 << " " << want.players[i].name;
  for (size_t p = 0; p < 3; ++p) EXPECT_TRUE(got.tactics.presets[p] == want.tactics.presets[p]) << "preset " << p + 1;
  EXPECT_TRUE(got.tactics == want.tactics) << "takers or automatic settings";
}

void ExpectRoundTrip(const Team& team) {
  SCOPED_TRACE("team " + std::to_string(team.number) + " " + team.name);
  const std::string text = WriteTeamFile(team);
  std::string error;
  const std::optional<Team> back = ReadTeamFile(text, &error);
  ASSERT_TRUE(back) << error << "\n" << text;
  ExpectSame(*back, team);
}

// Every shape a value can take: names a text format trips on, two men with one number, values without names, abilities a version
// lacks, a man with his own row of numbers, formations and presets that repeat and that do not.
Team AwkwardTeam() {
  Team team;
  team.pes = 17;
  team.models = 14;
  team.number = 711;
  team.name = " /a #1/ \"b\" ";
  team.short_name = "3\n";
  const std::string names[] = {"\x11" "cffb50effLORD",  "#REKT", "\"THAT\"", "I M A G I N E ", "two  spaces", "back\\slash", "",
                               "\xE6\x9A\x81 Records", "bad \xC3 byte", "@3", "a, b | c", "Twelve"};
  for (size_t i = 0; i < std::size(names); ++i) {
    Player p;
    p.id = uint32_t(71101 + i);
    p.shirt = uint16_t(i < 2 ? 7 : i + 1);  // the first two wear the same number
    p.name = names[i];
    p.shirt_name = names[std::size(names) - 1 - i];
    p.position = i == 0 ? 0 : uint16_t(1 + i % 12);
    p.ratings[p.position] = 2;
    p.age = 20;
    p.height_cm = 180;
    p.weight_kg = 75;
    for (size_t a = 0; a < kAbilityCount; ++a)
      if (a != kTightPossession && a != kAggression) p.abilities[a] = 77;
    team.players.push_back(p);
  }
  Player& odd = team.players[1];
  for (size_t a = 0; a < kAbilityCount; ++a)
    if (odd.abilities[a]) odd.abilities[a] = uint8_t(40 + a);  // a row of numbers
  odd.position = kUnknown + 14;
  odd.ratings = {};
  odd.ratings[3] = 1;
  odd.ratings[5] = 3;
  odd.style = kUnknown + 3;  // a number that PES21 has a name for, but this version does not
  odd.left_footed = true;
  odd.weak_foot_usage = 4;
  odd.form = 8;
  odd.injury_resistance = 3;
  Player& but = team.players[2];
  but.abilities[kSpeed] = 99;
  but.abilities[kTightPossession] = 80;  // PES 17 has none: it must be said
  but.abilities[kFinishing].reset();
  but.skills = uint64_t{1} << 0 | uint64_t{1} << 4 | uint64_t{1} << 40;
  but.com_styles = 0x41;
  but.style = 21;
  but.ratings[but.position] = 0;  // not even at his own position
  but.look = Look{7, 16383, 11, 3, 1, 2, true};

  Tactics& t = team.tactics;
  Preset& first = t.presets[0];
  first.switches = {1, 0, 1, 0, 1, 0, 2};
  first.support_range = 1;
  first.defensive_line = 10;
  first.numbers_in_attack = 3;
  first.numbers_in_defence = 0;
  first.fluid = true;
  for (size_t i = 0; i < 11; ++i) first.formations[0][i] = {uint16_t(i % 13), uint8_t(10 * i), uint8_t(4 * i)};
  first.formations[1] = first.formations[0];
  first.formations[2] = first.formations[0];
  first.formations[2][10] = {kUnknown + 200, 104, 52};
  first.attack = {Instruction{15, 11}, Instruction{8, kNobody}};
  first.defence = {Instruction{14, 9}, Instruction{kUnknown + 13, 200}};
  first.man_marking[4] = 10;
  t.presets[1] = first;
  t.presets[2].formations[0] = first.formations[0];
  t.presets[2].formations[1] = first.formations[2];
  t.presets[2].formations[2] = first.formations[2];
  t.presets[2].attack = {Instruction{1, kNobody}, Instruction{10, 0}};
  t.captain = 0;
  t.free_kick_long = 1;
  t.free_kick_short = 11;
  t.penalty = 5;
  t.join_attack = {2, 3, kNobody};
  t.auto_substitutions = 3;
  t.auto_offside_trap = true;
  t.auto_attack_level = true;
  t.auto_lineup = 2;
  return team;
}

TEST(TeamFile, KeepsEveryValue) { ExpectRoundTrip(AwkwardTeam()); }

// The setting freehand plays such a formation: eleven goalkeepers in the first preset; no goalkeeper, a man on each corner of the half and all on one
// spot in the second.
TEST(TeamFile, KeepsAnyPositionOnAnySpot) {
  Team team = AwkwardTeam();
  for (Formation& formation : team.tactics.presets[0].formations) formation.fill({0, 104, 52});
  for (Formation& formation : team.tactics.presets[1].formations) {
    formation.fill({12, 52, 24});
    formation[0] = {12, 0, 0}, formation[1] = {1, 104, 52};
  }
  ExpectRoundTrip(team);
}

TEST(TeamFile, KeepsAPes21TeamAndASwitchOnlyLaterVersionsHave) {
  Team team = AwkwardTeam();
  team.pes = 21;
  team.tactics.switch_presets = true;
  ExpectRoundTrip(team);
}

TEST(TeamFile, KeepsATeamWithNoSquad) {
  Team team;
  team.number = 100;
  team.name = "EMPTY";
  ExpectRoundTrip(team);
}

// A file as a person writes it, with the shorthands.
const char* const kByHand = R"(# a comment
version  v1alpha1
kind     team
team 900 "Test" short "TST" pes 2017
players
  1 90001 "One"    "ONE"    GK 25 190 80 right 2 2 4 1 all 70
  2 90002 "Two"    "TWO"    CB 20 180 75 left  1 1 4 1 all 77 but spd 80, fin 99
  3 90003 "Three"  "THREE"  CB 20 180 75 right 1 1 4 1 all 77
  4 90004 "Four"   "FOUR"   RB 20 180 75 right 1 1 4 1 all 77
  5 90005 "Five"   "FIVE"   LB 20 180 75 right 1 1 4 1 all 77
  6 90006 "Six"    "SIX"    DMF 20 180 75 right 1 1 4 1 all 77
  7 90007 "Seven"  "SEVEN"  CMF 20 180 75 right 1 1 4 1 all 77
  8 90008 "Eight"  "EIGHT"  AMF 20 180 75 right 1 1 4 1 all 77
  9 90009 "Nine"   "NINE"   SS 20 180 75 right 1 1 4 1 all 77
 10 90010 "Ten"    "TEN"    SS 20 180 75 right 1 1 4 1 all 77
 11 90011 "Eleven" "ELEVEN" CF 20 180 75 right 1 1 4 1 all 77
skills
  2 "Two"  Build Up | heading, long throw | com Trickster | also LB B
preset 1
  attacking style Possession Game
  build up short-pass
  attacking area Centre
  positioning flexible
  defensive style All-out Defence
  containment area Wide
  pressuring Conservative
  support range 3
  defensive line 7
  compactness 8
  numbers in attack many
  numbers in defence few
  fluid formation on
  attack 1 Counter Target 11
  attack 2 off
  defence 1 Tight Marking 4
  defence 2 Gegenpress
  formation kick-off in possession = kick-off
    1 GK 52 3   GK 52 3
    2 CB 63 10  CB 64 11
    3 CB 41 10  CB 41 10
    4 RB 89 12  RB 89 12
    5 LB 15 12  LB 15 12
    6 DMF 54 18 DMF 54 18
    7 CMF 37 26 CMF 37 26
    8 AMF 67 30 AMF 67 30
    9 SS 23 39  SS 23 39
    10 SS 81 39 SS 81 39
    11 CF 52 43 CF 52 45
preset 2 = preset 1
preset 3 = preset 1
set pieces long free kick 11, short free kick 10, 2nd taker 9, left corner 8, right corner 7
  penalty 11, captain 4, join attack 2 3 -
auto substitutions off, offside trap on, change preset tactics off, change attack/defence level off, lineup select 2
)";

TEST(TeamFile, ReadsWhatAPersonWrites) {
  std::string error;
  const std::optional<Team> team = ReadTeamFile(kByHand, &error);
  ASSERT_TRUE(team) << error;
  const Player& two = team->players.at(1);
  EXPECT_EQ(two.abilities[kSpeed], 80);
  EXPECT_EQ(two.abilities[kFinishing], 99);
  EXPECT_EQ(two.abilities[kOffensiveAwareness], 77);
  EXPECT_FALSE(two.abilities[kTightPossession]) << "PES 17 has no tight possession";
  EXPECT_EQ(two.skills, uint64_t{1} << 6 | uint64_t{1} << 19);
  EXPECT_EQ(two.style, 18);
  EXPECT_EQ(two.com_styles, 1);
  EXPECT_EQ(two.ratings[1], 2) << "at his own position";
  EXPECT_EQ(two.ratings[2], 1);
  const Preset& preset = team->tactics.presets[0];
  EXPECT_EQ(preset.switches, (std::array<uint8_t, 7>{1, 1, 1, 1, 1, 1, 1}));
  EXPECT_EQ(preset.defensive_line, 7);
  EXPECT_EQ(preset.numbers_in_attack, 3);
  EXPECT_EQ(preset.numbers_in_defence, 1);
  EXPECT_EQ(preset.formations[1][10].y, 45);
  EXPECT_EQ(preset.formations[1][1].x, 64);
  EXPECT_TRUE(preset.formations[2] == preset.formations[0]);
  EXPECT_TRUE(preset.attack[0] == (Instruction{15, 10}));
  EXPECT_TRUE(preset.defence[0] == (Instruction{14, 4}));
  EXPECT_TRUE(team->tactics.presets[2] == preset);
  EXPECT_EQ(team->tactics.captain, 3);
  EXPECT_EQ(team->tactics.join_attack, (std::array<uint8_t, 3>{1, 2, kNobody}));
  EXPECT_FALSE(team->tactics.switch_presets);
}

TEST(TeamFile, KeepsOurSkillsStarAndCelebrations) {
  Team team = AwkwardTeam();
  team.players[2].skills = uint64_t{1} << 3 | uint64_t{1} << 41 | uint64_t{1} << 63;  // a PES card, All Out, Robben Drive
  team.players[2].star = true;
  team.players[2].celebrations = {197, 12};
  team.players[3].celebrations = {0, 163};
  ExpectRoundTrip(team);
  const std::string text = WriteTeamFile(team);
  EXPECT_NE(text.find("Sombrero, All Out, Robben Drive, Star"), std::string::npos) << text;
}

TEST(TeamFile, KeepsTheBytesThatHaveNoName) {
  Team team = AwkwardTeam();
  team.players[0].rest.assign(312, 0);
  team.players[0].rest[4] = 0xAB;
  team.players[0].rest[8] = 1;  // a gap of three
  team.players[0].rest[311] = 0xFF;
  team.players[3].rest.assign(188, 0x5A);
  ExpectRoundTrip(team);
}

// A PES 21 man read from a save and laid out for PES again is the record the save held, byte for byte: nothing of it is lost.
TEST(SaveInstall, APes21PlayersEntryIsTheSavesOwnRecord) {
  const char* paths = std::getenv("PES_EDIT_SAVES");
  if (!paths) GTEST_SKIP() << "PES_EDIT_SAVES unset";
  std::istringstream list(paths);
  size_t men = 0;
  for (std::string path; std::getline(list, path, ':');) {
    std::string error;
    const std::vector<uint8_t> file = Bytes(path);
    const auto raw = pes::ReadEditSave(file, &error);
    if (!raw) continue;  // of another version
    const std::optional<Save> save = OpenSave(file, &error);
    ASSERT_TRUE(save) << error;
    std::unordered_map<uint32_t, const pes::EditPlayerRecord*> by_id;
    for (const pes::EditPlayerRecord& record : raw->players) {
      uint32_t id = 0;
      std::memcpy(&id, record.data(), 4);
      by_id[id] = &record;
    }
    for (const Team& team : save->teams)
      for (const Player& p : team.players) {
        const auto record = by_id.find(p.id);
        if (record == by_id.end()) continue;
        ++men;
        const std::array<uint8_t, 0x138> entry = Pes21PlayerEntry(p);
        for (size_t i = 0; i < entry.size(); ++i)
          ASSERT_EQ(entry[i], (*record->second)[i]) << "team " << team.number << ", " << p.name << ", byte " << i;
      }
  }
  EXPECT_GT(men, 100u);
}

// PES's skill word has 23 bits to spare: a card too many, or two on one bit, would silently give a man another card's rule.
TEST(TeamFile, EverySkillOfOursHasABitOfItsOwn) {
  std::string text = kByHand, all;
  for (const std::string_view name : pes::player_skills::kNames) all += ", " + std::string(name);
  text.insert(text.find("heading, long throw") + 19, all);
  std::string error;
  const std::optional<Team> team = ReadTeamFile(text, &error);
  ASSERT_TRUE(team) << error;
  EXPECT_EQ(team->players[1].skills & ~((uint64_t{1} << 41) - 1), ~((uint64_t{1} << 41) - 1));
}

// The export writes one file a team, keeps a user's file name, and writes over nothing unless told; the folder reads back whole.
TEST(EditFolder, ExportsWithoutWritingOverAndReadsBack) {
  const std::filesystem::path folder = std::filesystem::temp_directory_path() / "gf_edit_test";
  std::filesystem::remove_all(folder);
  Save save{17, {AwkwardTeam(), AwkwardTeam()}};
  save.teams[1].number = 712;
  save.teams[1].name = "/Cm/ & co";
  std::string error;
  ASSERT_TRUE(ExportTeams(save, folder, false, &error)) << error;
  EXPECT_TRUE(std::filesystem::exists(folder / "teams" / "712-cm-co.team"));
  std::filesystem::rename(folder / "teams" / "712-cm-co.team", folder / "teams" / "712-mine.team");
  EXPECT_FALSE(ExportTeams(save, folder, false, &error));
  EXPECT_NE(error.find("there already"), std::string::npos) << error;
  ASSERT_TRUE(ExportTeams(save, folder, true, &error)) << error;
  EXPECT_FALSE(std::filesystem::exists(folder / "teams" / "712-cm-co.team"));

  std::vector<std::string> errors, warnings;
  const std::vector<Team> back = ReadEditFolder(folder, &errors, &warnings);
  EXPECT_TRUE(errors.empty()) << errors[0];
  ASSERT_EQ(back.size(), 2u);
  ExpectSame(back[0], save.teams[0]);
  ExpectSame(back[1], save.teams[1]);

  std::filesystem::copy_file(folder / "teams" / "712-mine.team", folder / "teams" / "713-wrong.team");
  std::filesystem::copy_file(folder / "teams" / "712-mine.team", folder / "teams" / "twin.team");
  errors.clear();
  EXPECT_EQ(ReadEditFolder(folder, &errors, &warnings).size(), 2u);
  ASSERT_EQ(errors.size(), 2u);
  EXPECT_NE(errors[0].find("says team 713"), std::string::npos) << errors[0];
  EXPECT_NE(errors[1].find("twin.team: team 712 is in"), std::string::npos) << errors[1];
  std::filesystem::remove_all(folder);
}

TEST(TeamFile, SkipsWhatItDoesNotKnowAndSaysSo) {
  std::string text = kByHand;
  const auto add = [&](const char* after, const std::string& what) {
    const size_t at = text.find(after);
    ASSERT_NE(at, std::string::npos);
    text.insert(at + std::strlen(after), what);
  };
  add("heading, long throw", ", one tuch pass");
  add("  pressuring Conservative\n", "  offside line high\n");
  add("lineup select 2\n", "mascot\n  2 a duck\nauto\n");
  std::string error;
  std::vector<std::string> warnings;
  const std::optional<Team> team = ReadTeamFile(text, &error, &warnings);
  ASSERT_TRUE(team) << error;
  EXPECT_EQ(team->players[1].skills, uint64_t{1} << 6 | uint64_t{1} << 19);
  ASSERT_EQ(warnings.size(), 3u) << (warnings.empty() ? "" : warnings[0]);
  EXPECT_NE(warnings[0].find("did you mean 'One-touch Pass'?"), std::string::npos) << warnings[0];
  EXPECT_NE(warnings[1].find("unknown setting 'offside line high'"), std::string::npos) << warnings[1];
  EXPECT_NE(warnings[2].find("'mascot'"), std::string::npos) << warnings[2];
}

TEST(TeamFile, ReadsOnlyItsOwnVersionAndKind) {
  const struct {
    const char* from;
    const char* to;
    const char* said;
  } headers[] = {{"version  v1alpha1\n", "", "does not begin with 'version v1alpha1'"},
                 {"v1alpha1", "v2", "is of version 'v2'; this game reads version v1alpha1"},
                 {"kind     team\n", "", "the second line is not 'kind team'"},
                 {"kind     team", "kind     system", "is of kind 'system'"}};
  for (const auto& h : headers) {
    SCOPED_TRACE(h.said);
    std::string text = kByHand;
    text.replace(text.find(h.from), std::strlen(h.from), h.to);
    std::string error;
    EXPECT_FALSE(ReadTeamFile(text, &error));
    EXPECT_NE(error.find(h.said), std::string::npos) << error;
  }
}

TEST(TeamFile, HoldsSeveralTeamsAndLeavesOutOnlyTheBrokenOne) {
  Team first = AwkwardTeam(), second = AwkwardTeam();
  second.number = 712;
  const Team teams[] = {first, second};
  std::string text = WriteTeamFiles(teams);
  std::vector<std::string> errors, warnings;
  std::vector<Team> back = ReadTeamFiles(text, &errors, &warnings);
  ASSERT_EQ(back.size(), 2u) << (errors.empty() ? "" : errors[0]);
  ExpectSame(back[1], second);

  text.replace(text.find("defensive line      10"), 22, "defensive line      19");
  errors.clear();
  back = ReadTeamFiles(text, &errors, &warnings);
  ASSERT_EQ(back.size(), 1u);
  EXPECT_EQ(back[0].number, 712u);
  ASSERT_EQ(errors.size(), 1u);

  second.number = 711;
  const Team twins[] = {first, second};
  errors.clear();
  EXPECT_EQ(ReadTeamFiles(WriteTeamFiles(twins), &errors, &warnings).size(), 1u);
  ASSERT_EQ(errors.size(), 1u);
  EXPECT_NE(errors[0].find("second team 711"), std::string::npos) << errors[0];
}

TEST(TeamFile, SaysWhatIsWrongAndWhere) {
  struct Mistake {
    const char* from;
    const char* to;
    const char* said;
    const char* at;  // the text of the line the message names
  };
  const Mistake mistakes[] = {
      {"Possession Game", "Posession Game", "unknown attacking style 'posession game'", "attacking style"},
      {"support range 3", "support range 11", "support range must be 1 to 10", "support range"},
      {"    11 CF 52 43 CF 52 45\n", "", "has 10 formation lines", "preset 1"},
      {"  1 90001 \"One\"    \"ONE\"    GK 25 190 80 right 2 2 4 1 all 70\n", "", "the squad has 10 players", "players"},
      {"| heading, long throw", "| heading, long throw | celebration 198", "celebration must be 0 to 197", "2 \"Two\"  Build"},
      {"Build Up |", "Bild Up |", "did you mean 'Build Up'?", "| com Trickster"},
      {"team 900", "team 900 \"Twin\" short \"TWN\"\nplayers\nteam 901", "preset 1 is missing", "players"},
      {"captain 4", "captain 44", "no player wears number 44", "penalty 11"},
      {"all 77 but spd 80", "all 177 but spd 80", "all must be 40 to 99", "  2 90002"},
      {"pes 2017", "pes 2016", "pes must be 2017 to 2021", "team 900"},
      {"  build up short-pass\n", "", "preset 1 has no 'build up'", "preset 1"},
  };
  for (const Mistake& m : mistakes) {
    SCOPED_TRACE(m.said);
    std::string text = kByHand;
    const size_t at = text.find(m.from);
    ASSERT_NE(at, std::string::npos);
    text.replace(at, std::strlen(m.from), m.to);
    const size_t named = text.find(m.at);
    ASSERT_NE(named, std::string::npos);
    const auto line = 1 + std::count(text.begin(), text.begin() + std::ptrdiff_t(named), '\n');
    std::string error;
    EXPECT_FALSE(ReadTeamFile(text, &error));
    EXPECT_NE(error.find(m.said), std::string::npos) << error;
    EXPECT_EQ(error.rfind("line " + std::to_string(line) + ":", 0), 0u) << error;
  }
}

// An EDIT save of `title` with the given data block and empty other blocks, encrypted as PES writes it.
std::vector<uint8_t> Container(const std::u16string& title, size_t header_bytes, const std::vector<uint8_t>& data) {
  constexpr size_t kHeader = 0x140, kSalt = 0x40;
  std::vector<uint8_t> name;
  for (char16_t c : title) name.push_back(uint8_t(c)), name.push_back(uint8_t(c >> 8));
  const std::array<uint8_t, 64> digest = pes::Sha512(name);
  std::vector<uint8_t> head(kHeader, 0);
  for (size_t i = 0; i < kSalt; ++i) head[0x100 + i] = uint8_t(3 * i + 1);
  std::array<uint8_t, 64> key = digest, root{};
  for (size_t i = 0; i < kSalt; ++i) key[i] ^= head[0x100 + i];
  for (size_t i = 0; i < kHeader; ++i) root[i % 64] ^= head[i];
  std::vector<uint8_t> file = pes::CryptStream(key, head);
  std::copy(head.begin() + 0x100, head.end(), file.begin() + 0x100);
  const auto add = [&](uint64_t n, const std::vector<uint8_t>& plain) {
    std::array<uint8_t, 64> k = root;
    for (size_t i = 0; i < 64; ++i) k[i] ^= uint8_t(n >> (8 * (i % 8)));
    const std::vector<uint8_t> enc = pes::CryptStream(k, plain);
    file.insert(file.end(), enc.begin(), enc.end());
  };
  std::vector<uint8_t> fileHeader(header_bytes, 0);
  std::copy(digest.begin(), digest.end(), fileHeader.begin());
  const uint32_t size = uint32_t(data.size());
  std::memcpy(&fileHeader[0x40], &size, 4);
  add(header_bytes, fileHeader);
  add(2, data);
  return file;
}

TEST(EditContainer, OpensEveryVersionsHeaderAndSaysWhenItIsCutOrSomethingElse) {
  const std::vector<uint8_t> data = {1, 2, 3, 4, 5, 6, 7, 8, 9};
  const struct {
    const char16_t* title;
    size_t header_bytes;
    int version;
  } titles[] = {{u"Pro Evolution Soccer 2017", 0xB0, 17}, {u"PRO EVOLUTION SOCCER 2018", 0xD0, 18},
                {u"PRO EVOLUTION SOCCER 2019", 0xD0, 19}, {u"eFootball PES 2020", 0xD0, 20},
                {u"eFootball PES 2021 SEASON UPDATE", 0xD0, 21}};
  for (const auto& t : titles) {
    SCOPED_TRACE(t.version);
    std::vector<uint8_t> file = Container(t.title, t.header_bytes, data);
    std::string error;
    const auto opened = pes::DecryptEditContainer(file, &error);
    ASSERT_TRUE(opened) << error;
    EXPECT_EQ(opened->version, t.version);
    EXPECT_EQ(opened->blocks[2], data);
    file.resize(file.size() - 1);
    EXPECT_FALSE(pes::DecryptEditContainer(file, &error));
    EXPECT_NE(error.find("cut short"), std::string::npos) << error;
  }
  std::string error;
  EXPECT_FALSE(OpenSave(Container(u"Pro Evolution Soccer 2016", 0xB0, data), &error));
  EXPECT_NE(error.find("not an EDIT save"), std::string::npos) << error;
  EXPECT_FALSE(OpenSave(std::vector<uint8_t>(16, 7), &error));
  EXPECT_NE(error.find("not an EDIT save"), std::string::npos) << error;
  // A save of the right shape whose data holds no tables.
  EXPECT_FALSE(OpenSave(Container(u"eFootball PES 2020", 0xD0, data), &error));
  EXPECT_NE(error.find("tables"), std::string::npos) << error;
}

// The squad is told in line-up order, so whatever points at a man by his slot in the roster (captain, takers, the man of an
// instruction) has to follow him. A PES 17 data block of one team whose line-up is its roster backwards.
TEST(EditData, ReferencesFollowTheManWhenTheLineUpReordersTheSquad) {
  constexpr size_t kPlayers = 0x78, kTeams = 0x3C3E58, kRosters = 0x475A90, kTactics = 0x490640, kMen = 11;
  std::vector<uint8_t> data(kTactics + 628, 0);
  const auto put = [&](size_t at, uint32_t v, size_t bytes) { std::memcpy(&data[at], &v, bytes); };
  put(0x5C, kMen, 2);
  put(0x60, 1, 2);
  put(kTeams, 700, 4);
  put(kRosters, 700, 4);
  put(kTactics, 700, 4);
  for (size_t i = 0; i < kMen; ++i) {
    put(kPlayers + 188 * i, uint32_t(9000 + i), 4);
    put(kRosters + 4 + 4 * i, uint32_t(9000 + i), 4);
    data[kRosters + 4 + 4 * 32 + i] = uint8_t(20 + i);  // his shirt
    data[kTactics + 484 + i] = uint8_t(kMen - 1 - i);    // the line-up
  }
  data[kTactics + 516] = 2;       // long free kick: the man of slot 2
  data[kTactics + 525] = 3;       // captain
  data[kTactics + 4 + 108] = 12;  // PES 17's counter target, and his slot
  data[kTactics + 4 + 112] = 1;
  std::string error;
  const auto teams = TeamsFromData(17, data, &error);
  ASSERT_TRUE(teams) << error;
  const Team& team = teams->at(0);
  ASSERT_EQ(team.players.size(), kMen);
  EXPECT_EQ(team.players[0].id, 9010u);
  EXPECT_EQ(team.players[0].shirt, 30);
  EXPECT_EQ(team.players.at(team.tactics.free_kick_long).id, 9002u);
  EXPECT_EQ(team.players.at(team.tactics.captain).id, 9003u);
  EXPECT_EQ(team.tactics.presets[0].attack[0].what, 15) << "PES21's number for counter target";
  EXPECT_EQ(team.players.at(team.tactics.presets[0].attack[0].player).id, 9001u);
}

TEST(SaveInstall, EveryTeamOfEveryRealSaveSurvivesTheTeamFile) {
  const char* paths = std::getenv("PES_EDIT_SAVES");
  if (!paths) GTEST_SKIP() << "PES_EDIT_SAVES unset";
  std::istringstream list(paths);
  for (std::string path; std::getline(list, path, ':');) {
    SCOPED_TRACE(path);
    std::string error;
    const std::optional<Save> save = OpenSave(Bytes(path), &error);
    ASSERT_TRUE(save) << error;
    ASSERT_FALSE(save->teams.empty());
    for (const Team& team : save->teams) {
      ExpectRoundTrip(team);
      if (HasFatalFailure()) return;
    }
    std::printf("PES %d: %zu teams\n", 2000 + save->version, save->teams.size());
  }
}

std::vector<uint8_t> Inflate(const std::vector<uint8_t>& packed) {
  z_stream stream{};
  EXPECT_EQ(inflateInit(&stream), Z_OK);
  stream.next_in = const_cast<Bytef*>(packed.data());
  stream.avail_in = uInt(packed.size());
  std::vector<uint8_t> out;
  std::array<uint8_t, 1 << 16> chunk;
  int state = Z_OK;
  while (state == Z_OK) {
    stream.next_out = chunk.data();
    stream.avail_out = uInt(chunk.size());
    state = inflate(&stream, Z_NO_FLUSH);
    out.insert(out.end(), chunk.begin(), chunk.end() - stream.avail_out);
  }
  EXPECT_EQ(state, Z_STREAM_END);
  inflateEnd(&stream);
  return out;
}

std::string FromUtf16(const uint8_t* at, size_t bytes) {
  std::string out;
  for (size_t i = 0; i + 1 < bytes; i += 2) {
    uint32_t c = uint32_t(at[i]) | uint32_t(at[i + 1]) << 8;
    if (!c) break;
    if (c >= 0xD800 && c < 0xDC00 && i + 3 < bytes) {
      i += 2;
      c = 0x10000 + ((c - 0xD800) << 10) + ((uint32_t(at[i]) | uint32_t(at[i + 1]) << 8) - 0xDC00);
    }
    if (c < 0x80) out += char(c);
    else if (c < 0x800) out += {char(0xC0 | c >> 6), char(0x80 | (c & 63))};
    else if (c < 0x10000) out += {char(0xE0 | c >> 12), char(0x80 | (c >> 6 & 63)), char(0x80 | (c & 63))};
    else out += {char(0xF0 | c >> 18), char(0x80 | (c >> 12 & 63)), char(0x80 | (c >> 6 & 63)), char(0x80 | (c & 63))};
  }
  return out;
}

// A .4ccs is a second reader's answer: 4ccEditor's own struct per player, 356 bytes, after a five-byte tag, then forty u16 numbers.
TEST(SaveSamples, ReadAs4ccEditorReadsThem) {
  const char* folder = std::getenv("PES_4CC_SAMPLES");
  if (!folder) GTEST_SKIP() << "PES_4CC_SAMPLES unset";
  constexpr size_t kTag = 5, kRecord = 356, kNumbers = 80;
  // Where the struct keeps the abilities, in Ability's order.
  constexpr size_t kAbilityAt[kAbilityCount] = {8,  34, 11, 61, 14, 15, 13, 16, 58, 19, 68, 28, 27,
                                                37, 26, 25, 67, 9,  35, 62, 10, 20, 21, 22, 40};
  constexpr size_t kRatingIndex[13] = {12, 9, 10, 11, 5, 6, 7, 8, 4, 2, 3, 1, 0};  // of a position, in its array of thirteen
  // 4ccEditor's skill order in PES21's numbers, and its playing styles of PES 17-18 and 19 in PES21's.
  constexpr int kSkill[41] = {0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
                              21, 22, 23, 24, 25, 26, 27, 37, 38, 32, 31, 33, 34, 28, 35, 29, 30, 36, 39, 40};
  constexpr int kStyle18[18] = {0, 1, 2, 3, 6, 9, 10, 11, 14, 12, 19, 15, 17, 4, 5, 18, 20, 21};
  constexpr int kStyle19[22] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 18, 15, 16, 17, 19, 20, 21};
  for (int version = 17; version <= 21; ++version) {
    SCOPED_TRACE(version);
    const std::string base = std::string(folder) + "/pes" + std::to_string(version);
    const std::vector<uint8_t> data = Inflate(Bytes(base + "_payload.bin.zz")), ccs = Bytes(base + "_parity.4ccs");
    std::string error;
    const auto teams = TeamsFromData(version, data, &error);
    ASSERT_TRUE(teams) << error;
    for (const Team& team : *teams) {
      ExpectRoundTrip(team);
      if (HasFatalFailure()) return;
    }
    std::printf("PES %d sample: %zu teams\n", 2000 + version, teams->size());

    ASSERT_GT(ccs.size(), kTag + kNumbers);
    const size_t count = (ccs.size() - kTag - kNumbers) / kRecord;
    ASSERT_GE(count, 11u);
    size_t compared = 0;
    for (size_t r = 0; r < count; ++r) {
      const uint8_t* rec = &ccs[kTag + kRecord * r];
      const std::string name = FromUtf16(rec + 124, 122);
      const std::string shirt_name(reinterpret_cast<const char*>(rec + 246), strnlen(reinterpret_cast<const char*>(rec + 246), 21));
      const Player* mine = nullptr;
      for (const Team& team : *teams)
        for (const Player& p : team.players)
          if (!mine && p.name == name && p.shirt_name == shirt_name) mine = &p;
      ASSERT_TRUE(mine) << name;
      SCOPED_TRACE(name);
      ++compared;
      for (size_t a = 0; a < kAbilityCount; ++a) {
        if (mine->abilities[a]) EXPECT_EQ(*mine->abilities[a], rec[kAbilityAt[a]]) << "ability " << a;
      }
      EXPECT_EQ(mine->celebrations[0], rec[6]);
      EXPECT_EQ(mine->celebrations[1], rec[7]);
      EXPECT_EQ(mine->age, rec[31]);
      EXPECT_EQ(mine->height_cm, rec[4]);
      EXPECT_EQ(mine->weight_kg, rec[5]);
      EXPECT_EQ(mine->left_footed, rec[73] != 0);
      EXPECT_EQ(mine->weak_foot_usage, rec[41] + 1);
      EXPECT_EQ(mine->weak_foot_accuracy, rec[36] + 1);
      EXPECT_EQ(mine->form, rec[17] + 1);
      EXPECT_EQ(mine->injury_resistance, rec[23] + 1);
      EXPECT_EQ(mine->position, rec[32]);
      const int style = rec[33];
      EXPECT_EQ(mine->style, version <= 18 ? kStyle18[style] : version == 19 ? kStyle19[style] : style);
      for (size_t p = 0; p < 13; ++p) EXPECT_EQ(mine->ratings[p], rec[42 + kRatingIndex[p]]) << "position " << p;
      for (int k = 0; k < 7; ++k) EXPECT_EQ((mine->com_styles >> k & 1) != 0, rec[75 + k] != 0) << "com style " << k;
      for (int k = 0; k < 41; ++k) EXPECT_EQ((mine->skills >> kSkill[k] & 1) != 0, rec[82 + k] != 0) << "skill " << k;
      ASSERT_TRUE(mine->look);
      uint32_t boots = 0, gloves = 0;
      std::memcpy(&boots, rec + 272, 4);
      std::memcpy(&gloves, rec + 276, 4);
      EXPECT_EQ(mine->look->boots, boots);
      EXPECT_EQ(mine->look->gloves, gloves);
      EXPECT_EQ(mine->look->sleeves, rec[345]);
      EXPECT_EQ(mine->look->inners, rec[346]);
      EXPECT_EQ(mine->look->socks, rec[347]);
      EXPECT_EQ(mine->look->untucked, rec[349] != 0);
      EXPECT_EQ(mine->look->skin, rec[353]);
    }
    EXPECT_EQ(compared, count);
  }
}

// PES21's own reader of a player's fields (editsave.hpp, checked against the exe) reads the entry we make.
TEST(Pes21, APlayersEntryReadsBackThroughThePes21Reader) {
  const Team team = AwkwardTeam();
  Player p = team.players[2];
  p.skills = uint64_t{1} << 0 | uint64_t{1} << 37;
  p.style = 14;
  const std::array<uint8_t, 0x138> entry = Pes21PlayerEntry(p);
  pes::EditPlayerRecord record;
  std::copy(entry.begin(), entry.end(), record.begin());
  const pes::EditRow row = pes::DecodeEditRow(record);
  EXPECT_EQ(row.byte[pes::kRowPosition], p.position);
  EXPECT_EQ(row.byte[pes::kRowSpeed], 99);
  EXPECT_EQ(row.byte[pes::kRowHeightCm], 180);
  EXPECT_EQ(row.skills, p.skills);
  EXPECT_FALSE(row.set[0x1A]) << "an ability the man lacks is left to PES";
  pes::AppearanceRecord appearance;
  std::copy(entry.begin() + 0xF0, entry.end(), appearance.begin());
  const pes::PlayerLook look = pes::DecodeLook(appearance);
  EXPECT_EQ(look.bootsId, 16383);
  EXPECT_EQ(look.gloveId, 11);
  EXPECT_EQ(look.skin, 7);
  EXPECT_EQ(look.socks, 2);
  EXPECT_TRUE(look.shirtTailOut);
}

// --- PES 2021's SYSTEM save (docs/re/pes-re-system-save.md): 0x50 bytes of its own, then the head of PES's record of settings.

constexpr size_t kRecordAt = 0x50, kRecordBytes = 0x35960;

std::vector<uint8_t> SystemData(const std::vector<std::pair<size_t, std::vector<uint8_t>>>& record) {
  std::vector<uint8_t> data(kRecordAt + kRecordBytes, 0);
  const uint32_t head[] = {0x10, uint32_t(kRecordAt), uint32_t(kRecordBytes), 10100};
  std::memcpy(data.data(), head, sizeof head);
  for (const auto& [at, bytes] : record) std::copy(bytes.begin(), bytes.end(), data.begin() + ptrdiff_t(kRecordAt + at));
  return data;
}

std::vector<uint8_t> SystemSave(const std::vector<uint8_t>& data) { return Container(u"eFootball PES 2021 SEASON UPDATE", 0xD0, data); }

TEST(PesSystem, FillsSystemConfFromAnExhibitionMatchesSettings) {
  const std::vector<uint8_t> save = SystemSave(SystemData({
      {0x13040, {7, 0, 9, 9, 9}},                                    // another way of playing: its camera does not count
      {0x13040 + 6 * 14, {6, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9}},         // Dynamic Wide Custom: its own three
      {0x130A4, {2, 25, 0, 1, 5, 1, 0, 7, 3}},                       // level, minutes, injuries, conditions, ET, shoot-out, substitutions
      {0x13100, {0xFF, 0xFF, 2, 3, 0, 2, 1, 1, 18, 0, 1, 1, 0, 1, 2, 0}},  // an empty place, then the stadium last played in
      {0x13158, {22, 0}},
      {0x1300C, {2}}, {0x13010, {1}}, {0x13012, {0}}, {0x13014, {1}},
      {0x1301A, {1, 2, 3, 4, 5, 6, 15}},
  }));
  std::string why;
  const auto file = NewFromPesSystem(save, "/saves/SYSTEM00000000", &why);
  ASSERT_TRUE(file) << why;
  std::vector<std::string> told;
  const SystemFile read = SystemFile::Read(file->Text(), &told);  // as the next start reads it
  EXPECT_TRUE(told.empty()) << told.front();
  const std::pair<const char*, const char*> wanted[] = {
      {"camera", "4"}, {"camera-zoom", "4"}, {"camera-height", "5"}, {"camera-angle", "6"},
      {"level", "2"}, {"minutes", "25"}, {"injuries", "0"}, {"home-condition", "1"}, {"away-condition", "5"},
      {"extra-time", "1"}, {"shoot-out", "0"}, {"substitutions", "7"}, {"extra-substitutions", "3"},
      {"stadium", "18"}, {"night", "1"}, {"weather", "1"}, {"season", "1"}, {"grass", "2"}, {"pitch", "0"}, {"ball", "22"},
      {"radar", "0"}, {"plates", "0"}, {"names", "1"}, {"score", "0"},
      {"menu-sounds", "1"}, {"music", "2"}, {"commentary", "3"}, {"crowd", "4"}, {"announcer", "5"}, {"stadium-music", "6"},
      {"pitch-sounds", "15"},
  };
  for (const auto& [key, value] : wanted) EXPECT_EQ(read.Value(key), std::optional<std::string>(value)) << key;
  EXPECT_NE(file->Text().find("from /saves/SYSTEM00000000\n"), std::string::npos);
}

TEST(PesSystem, LeavesWhatPesLeavesToChanceOrWeLackAsANewFileHasIt) {
  const std::vector<uint8_t> save = SystemSave(SystemData({
      {0x13040 + 6 * 14, {10, 0, 11, 11, 11}},                  // PES's Player camera, which we lack, and steps out of range
      {0x13100, {0xFE, 0xFF, 2, 3, 0, 2, 1, 1}},                // random stadium, time, weather and season
      {0x13158, {0xFD, 0xFF}},                                  // random ball
      {0x1301A, {16}},
  }));
  std::string why;
  const auto file = NewFromPesSystem(save, "x", &why);
  ASSERT_TRUE(file) << why;
  const SystemFile fresh = SystemFile::New();
  for (const char* key : {"camera", "camera-zoom", "camera-height", "camera-angle", "stadium", "night", "weather", "season", "ball", "menu-sounds"})
    EXPECT_EQ(file->Value(key), fresh.Value(key)) << key;
  EXPECT_EQ(file->Value("grass"), std::optional<std::string>("1"));
}

TEST(PesSystem, AStadiumCameraTakesTheStepsOfItsCustomCamera) {
  const std::vector<uint8_t> save = SystemSave(SystemData({{0x13040 + 6 * 14, {12, 0, 1, 1, 1, 2, 2, 2, 7, 8, 9}}}));
  std::string why;
  const auto file = NewFromPesSystem(save, "x", &why);
  ASSERT_TRUE(file) << why;
  EXPECT_EQ(file->Value("camera"), std::optional<std::string>("0"));
  EXPECT_EQ(file->Value("camera-zoom"), std::optional<std::string>("7"));
  EXPECT_EQ(file->Value("camera-angle"), std::optional<std::string>("9"));
}

TEST(PesSystem, ReadsNothingFromACutSaveAnotherVersionOrAnotherLayout) {
  const std::vector<uint8_t> data = SystemData({});
  std::vector<uint8_t> cut = SystemSave(data);
  cut.resize(cut.size() - 1000);
  std::vector<uint8_t> moved = data;
  moved[12] += 1;
  const struct {
    std::vector<uint8_t> save;
    const char* said;
  } broken[] = {{cut, "cut off"},
                {std::vector<uint8_t>(235984, 0), "not a PES 2021 SYSTEM save"},
                {Container(u"eFootball PES 2020", 0xD0, data), "PES 2020"},
                {SystemSave(moved), "does not know"}};
  for (const auto& b : broken) {
    std::string why;
    EXPECT_FALSE(NewFromPesSystem(b.save, "x", &why)) << b.said;
    EXPECT_NE(why.find(b.said), std::string::npos) << why;
    EXPECT_EQ(why.find('\n'), std::string::npos) << why;
  }
}

TEST(PesSystem, TakesTheSavesOfTheAccountThatPlayedLast) {
  if (std::getenv("PES_SAVES")) GTEST_SKIP() << "PES_SAVES names the folder";
  const std::filesystem::path documents = std::filesystem::temp_directory_path() / "gf_pes_saves_folder_test";
  const std::filesystem::path game = documents / "KONAMI" / "eFootball PES 2021 SEASON UPDATE";
  std::filesystem::remove_all(documents);
  EXPECT_TRUE(PesSavesFolder(documents).empty());
  const auto now = std::filesystem::file_time_type::clock::now();
  for (const auto& [account, age] : {std::pair{"1", 2}, std::pair{"2", 1}, std::pair{"3", 3}}) {
    std::filesystem::create_directories(game / account / "save");
    std::ofstream(game / account / "save" / "SYSTEM00000000") << 'x';
    std::filesystem::last_write_time(game / account / "save" / "SYSTEM00000000", now - std::chrono::hours(age));
  }
  EXPECT_EQ(PesSavesFolder(documents), game / "2" / "save");
  std::filesystem::remove_all(documents);
}

}  // namespace
