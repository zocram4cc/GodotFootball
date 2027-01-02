#include "pes_match_coach.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <functional>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "os/program.hpp"
#include "pes_match_camera.hpp"
#include "pes_match_memory.hpp"
#include "pes_match_pads.hpp"
#include "pes_match_process.hpp"
#include "pes_match_real.hpp"
#include "pes_match_teams.hpp"
#include "pes_state.hpp"
#include "pes/player_skills/give.hpp"

extern "C++" {
void pes_fn_140A3EFA0(PesState& s);
void pes_fn_140A3B000(PesState& s);
void pes_fn_14051B3F0(PesState& s);
void __real_team_tick(PesState& s) __asm__("__real__Z16pes_fn_1404F6C30R8PesState");
void __wrap_team_tick(PesState& s) __asm__("__wrap__Z16pes_fn_1404F6C30R8PesState");
void __real_give_plan(PesState& s) __asm__("__real__Z16pes_fn_141FC1590R8PesState");
void __wrap_give_plan(PesState& s) __asm__("__wrap__Z16pes_fn_141FC1590R8PesState");
}

namespace {

// registry::CursorInfo: who holds a pad. A slot whose "coach" byte is set plays no man; PES takes that side's orders from it (0x140A66F50).
constexpr uint64_t kGameSlot = 0x1436F3DC8, kGamePads = 0x180, kPadStride = 0x74, kPadSide = 0x00, kPadIsCoach = 0x06;
constexpr uint8_t kPadSideAway = 2;  // 0x140A66F50: 0 home, 2 away
constexpr int kPads = 24;
// registry::CommandInfo: what each pad asked for in this frame; its orders to the team stand at +0x70, the defensive line's at +0.
constexpr uint64_t kBrainSide = 0x08, kContextCommands = 0x68, kCommandStride = 0xB4, kPlayOrder = 0x00, kTeamOrder = 0x70, kOrderArgument = 4, kOrderBytes = 0x10;
// What match::pad::ThinkUnitTactics... make of the pad, and match::ai::Team's tick takes.
constexpr uint8_t kPlanOrder = 0x2E;         // Back and Next; argument: the plan, from 0 (0x140500B90)
constexpr uint8_t kInstructionOrder = 0x6B;  // Instruction; argument: which of the four, from 1 (0x1404FD4B0)
constexpr uint8_t kLevelOrder = 0x6C;        // AttackLevelUp, AttackLevelDown; argument 1 and 0 (0x1404F8350)
constexpr uint8_t kLineFrontOrder = 0x27, kLineBackOrder = 0x28;  // LineControlFront, LineControlBack (0x140501260)
constexpr int kPlans = 3, kInstructions = 4, kInstructionMost = 16, kMarkHard = 14;
constexpr int kForOneMan[] = {8, 10, kMarkHard, 15};  // the instructions' numbers: docs/re/pes-re-tactics.md 6.2

int g_given = 0;  // lines taken so far: the pads' orders and the game plan's go two ways into PES, and must arrive as they were given
struct Order { uint8_t id, argument; uint64_t at = kTeamOrder; int given = g_given; };
std::deque<Order> g_orders[2];  // the team tick takes one a frame, as from a pad

// registry::OrderInfo, a side's squad: the places' men (0 to 10 on the pitch, then the bench) as numbers of its player records.
constexpr uint64_t kSquads = 0x1978, kReferenceStride = 0x28, kSquadPlaces = 0x04, kSquadMen = 0xA8, kManStride = 0x128, kManShirt = 0xB6, kSquadSize = 0x2EE8;
constexpr uint64_t kManAvailable = 0x8C, kManStamina = 0x8D, kManId = 0x34, kManChanged = 0x120;  // the last: went off or came on
constexpr uint64_t kManYellow = 0x00, kManRed = 0x01, kManHurt = 0x18, kManCondition = 0x88;  // the condition: 0 the best, 4 the worst (0x141FC05A0)
constexpr uint8_t kWorstCondition = 4;
// The names PES's HUD and menus show (0x1414C2170, 0x1414C0280); the squad's own are the ones on the shirts.
constexpr uint64_t kDataSlot = 0x143705E10, kDataTeams = 0x50, kTeamsShown = 0x35960 + 0x1308, kShownStride = 0x188, kShownName = 0x38;
// The player's data in there: one of its 108 values (record, which, where to); which one says how well he knows a position; the hexagon's corners
// (record, corner, above 90 too), as PES's page fills it (0x140910C30).
constexpr uint64_t kPlayerValue = 0x1414C66C0, kKnowsPosition = 0x142978F90, kFigureCorner = 0x141513120, kRating = 0x1415130F0;  // (record, position, 2)
constexpr uint64_t kDutyRating = 0x14150FD00;  // (record, which): the takers' kinds, then who joins the attack
constexpr uint64_t kCaptaincy = 0x1415099A0;   // (record, 1)
constexpr uint32_t kOwnPosition = 0;
constexpr uint32_t kOnPitch = 11, kSquadMost = 40;
constexpr uint64_t kTeamsTactics = 0x35960 + 0x138 + 0x460, kTeamsTacticsStride = 0x690;  // of each side the presets PES calls "Default" (0x1408E1760)
constexpr uint64_t kTeamsPlans = 0x35960 + 0xE58, kTeamsPlansStride = 0x258, kTeamsPlanSide = 0x3C;  // its own game plan as the match begins with it
constexpr uint64_t kTeamsShirts = 0x35960 + 0x138 + 0x29A, kTeamsChanges = 0x35960 + 0x31;           // u16 a man; how many changes a side has
constexpr uint64_t kShownId = 0x30;
constexpr uint64_t kShownCondition = 0x144;  // bits 24 to 26, as 0x141526F70 rolls them: 0 the arrow down, 4 up (seen against the match's squad)
constexpr uint64_t kCopyData = 0x10, kSquadHead = 8, kTeamHead = 4;
// registry::TeamAIInfo: how many changes the side has left, and the ones waiting for the next stoppage, at most six (0x140A3EFA0).
constexpr uint64_t kTeams = 0x1928, kChangesLeft = 0x8D, kChanges = 0x90, kChangeStride = 0x0C, kChangeOff = 4, kChangeOn = 8;
// The side's team sheet (docs/re/pes-re-tactics.md 1). Its positions as the game plan has them; the match plays by a copy at +0x28, which PES makes at
// once or, while a change of men waits, with that change (0x1408C5920): which preset tactics are in use, and of each the sliders, styles, positions, instructions.
constexpr uint64_t kSheet = 0x8E08, kSheetSliders = 0x04, kSheetStyles = 0x13, kSheetPositions = 0x8C8, kSheetInstructions = 0xEF8, kSheetInstructionStride = 0x70,
                   kSheetInstructionOn = 0x30;
constexpr uint64_t kSheetChanges = 0x1460;  // PES's setting "automatic changes" (0x1408C4FF0): 0 off
constexpr uint64_t kMatchSetting = 0x2C0, kSettingHead = 4, kSettingChanges = 0x18;  // the match's settings: how many changes a side has
constexpr uint32_t kChangesMost = 3;  // late, usual, early (src/pes/computer_coach)
// On from the start: nobody sees the menu PES opens for a hurt man where it is off.
uint32_t g_computer_changes[2] = {1, 1};
constexpr uint64_t kSheetPlacesOf = 0x147C;  // a byte a man on the pitch: his place in the formation; positions and marks go by man, depth and width by place
constexpr uint64_t kSheetDepth = 0x1B4, kSheetWidth = 0x268, kSheetMarks = 0x844, kSheetFluid = 0x1469;
constexpr uint64_t kSheetMetres = 0xA54;  // three floats a man, preset and phase: his place in the formation on the pitch (0x1408C5E30)
constexpr uint64_t kSheetCaptain = 0x1438, kSheetTakers = 0x143C, kSheetJoiners = 0x1454, kSheetAutoTrap = 0x1464, kSheetAutoPreset = 0x1465, kSheetAutoLevel = 0x1466, kSheetPadPreset = 0x1468;
constexpr uint64_t kInstructionMen = 4, kInstructionOpponent = 0x2C;  // of an instruction: a byte a man of the side; the opponent, 0 to 21
constexpr uint32_t kChangeByCoach = 1;  // the kind PES's own screen for quick changes gives (0x1420ECD40); 2 to 6 are the computer's reasons
// A side's record between two frames, when the registry's reference is not bound: what its Copy, one word before it, holds, behind that type's head
// (4 bytes for TeamAIInfo in 0x14087B360, 8 for OrderInfo in 0x14042DC40). 0: there is none yet, a match is being made.
uint64_t RecordBetweenFrames(uint64_t entry, uint64_t head, int side) {
  const uint64_t game = At<uint64_t>(kGameSlot), copy = game ? At<uint64_t>(game + entry + kReferenceStride * uint64_t(side) - sizeof(uint64_t)) : 0;
  const uint64_t data = copy ? At<uint64_t>(copy + kCopyData) : 0;
  return data ? data + head : 0;
}
struct Change { int off, on; bool places; };  // places in the squad, else shirt numbers
std::vector<Change> g_changes[2];

// The game plan. PES's menu works on a record of its own: the match's owner fills it when the menu opens, and gives the sides what stands in it
// when the menu closes (0x141FCE150, 0x141FCF130). The coach's edits go the same way: open, change the record, close, go on.
constexpr uint64_t kMatchOwner = 0x1437F89E0, kOwnerState = 0x28, kOwnerStep = 0x29, kOwnerInMatch = 0xD7, kOwnerTakesPlans = 0xD9, kOwnerPlan = 0x110,
                   kOwnerBreakPlan = 0x118;
constexpr uint8_t kPlay = 0x10, kPlayRuns = 2;
constexpr uint32_t kPlanShut = 0, kPlanOpen = 2, kPlanGiven = 3, kPlanGivenLater = 6;  // owner +0x110: 3, or 4 to 6
constexpr uint32_t kOpenPlan = 0x1050012, kClosePlan = 0x1050013, kLeavePlan = 0x1050015;  // what the menu sends the owner
constexpr uint64_t kPlanSlot = 0x1436F38A0, kPlanSides = 0x14, kPlanSideStride = 0x248, kPlanChosen = 0xB34, kPlanChosenStride = 0xA8;
constexpr uint64_t kPresets = 0x04, kPresetStride = 0xA0, kPlaces = 0x1E4;  // of a side: three presets; the men by place, one byte each
// A preset: for each of the three phases (kick-off, with the ball, without it) eleven positions, then their places on the pitch; the seven
// either-or choices; four instructions (which, whose); five sliders. (0x1414C6180, 0x1414C61D0, 0x141FC26E0)
constexpr uint64_t kPhaseStride = 0x21, kPhasePlaces = 0x0B, kStyles = 0x63, kInstructionsAt = 0x6C, kInstructionStride = 8, kInstructionMan = 4, kSliders = 0x8C;
constexpr int kPhases = 3, kPositions = 13, kSliderMost = 10, kDepthMost = 52, kWidthMost = 104;
constexpr uint8_t kNobody = 0xFF;
constexpr uint64_t kPresetMarks = 0x91, kPresetFluid = 0x9C, kFormationBytes = kPhaseStride * 3;
// Of a side: men by their number in the squad.
constexpr uint64_t kPlanTakers = 0x20C, kPlanJoiners = 0x212, kPlanCaptain = 0x215, kPlanAutoChanges = 0x216, kPlanAutoTrap = 0x217, kPlanAutoPreset = 0x218,
                   kPlanPadPreset = 0x219, kPlanAutoLevel = 0x21A;  // PadPreset: "Switch Preset Tactics", whether the pad may
constexpr uint64_t kFormationOfList = 0x141523430;  // (preset, which, phase): one of the fourteen of PES's page "Change Formation"
constexpr int kListedFormations = 14, kMarkersMost = 3;  // 0x1426195B1
struct Word { const char* name; int number; };
constexpr Word kSliderWords[] = {{"support", 0}, {"line", 2}, {"compactness", 3}};
constexpr Word kStyleWords[] = {{"attack", 0}, {"build-up", 1}, {"area", 2}, {"positioning", 3}, {"defence", 4}, {"containment", 5}, {"pressure", 6}};
constexpr Word kPhaseWords[] = {{"kick-off", 0}, {"attack", 1}, {"defence", 2}};
constexpr Word kSwitchWords[] = {{"off", 0}, {"on", 1}};
constexpr Word kAutoWords[] = {{"level", int(kPlanAutoLevel)}, {"preset", int(kPlanAutoPreset)}, {"trap", int(kPlanAutoTrap)}, {"switch", int(kPlanPadPreset)}};
// What an order writes into the open game plan's record; false: it does not take, a man is not on the pitch.
struct PlanView {
  uint8_t* side[2];  // each side's part, laid out as in the menu's record
  uint32_t chosen[2];
};
struct Edit { int team, given; std::string text; std::function<bool(const PlanView& plan)> write; };
std::deque<Edit> g_edits;
constexpr int kPlanSettles_frames = 8;  // measured: from the menu's leaving until PES's plates name their men again
enum class Plan { kNone, kOpening, kClosing, kLeaving } g_plan = Plan::kNone;
std::vector<uint32_t> g_messages;

struct Line { int frame; std::string text; };

// A call of one of PES's functions from inside a frame, below the running function's stack; what it answered. The registers come back as they were.
uint64_t CallInside(PesState& s, void (*function)(PesState&), uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
  constexpr uint64_t kCall_bytes = 0x40;
  const PesState before = s;
  s.gpr[RSP] -= kCall_bytes;
  s.wr(s.gpr[RSP], 0, 8);  // the return address
  s.gpr[RCX] = a, s.gpr[RDX] = b, s.gpr[R8] = c, s.gpr[R9] = d;
  function(s);
  const uint64_t answer = s.gpr[RAX];
  s = before;
  return answer;
}

int NumberOf(const Word* from, const Word* to, const std::string& name) {
  for (; from != to; ++from)
    if (name == from->name) return from->number;
  return -1;
}

std::optional<NextMatch> g_next_match, g_match_comes;  // the second: until a frame brings no more lines, for the orders that follow it
bool g_skip = false, g_continue = false, g_breaks_wait = false, g_replay = false;
Highlights g_highlights = Highlights::kNone;

// "match HOME AWAY [NAME VALUE]..."
bool TakeMatchOrder(const std::string& text) {
  std::istringstream words(text);
  NextMatch next;
  std::string name;
  if (!(words >> name >> next.home >> next.away) || !next.home || !next.away) return false;
  while (words >> name) {
    std::optional<uint32_t>* const setting = Setting(next.settings, name);
    uint32_t value = 0;
    if (!setting || !(words >> value)) return false;
    *setting = value;
  }
  g_match_comes = next;
  return true;
}

// The orders a pad would give the team: "level|line up|down", "tactic N", "plan N".
bool QueuePadOrder(std::deque<Order>& orders, const std::string& is, const char* value) {
  const bool up = !std::strcmp(value, "up"), down = !std::strcmp(value, "down");
  if (is == "level" && (up || down)) return orders.push_back({kLevelOrder, uint8_t(up)}), true;
  if (is == "line" && (up || down)) return orders.push_back({up ? kLineFrontOrder : kLineBackOrder, 0, kPlayOrder}), true;
  int n = 0;
  if (std::sscanf(value, "%d", &n) != 1) return false;
  if (is == "tactic" && n >= 1 && n <= kInstructions) return orders.push_back({kInstructionOrder, uint8_t(n)}), true;
  if (is == "plan" && n >= 1 && n <= kPlans) return orders.push_back({kPlanOrder, uint8_t(n - 1)}), true;
  return false;
}

// ---- the orders that go through the game plan ----

// Which side's, and which preset tactics': -1 the ones in use.
struct Target { int team, preset; };

uint8_t* PresetAt(const PlanView& plan, const Target& target) {
  return plan.side[target.team] + kPresets + kPresetStride * uint64_t(target.preset >= 0 ? target.preset : int(plan.chosen[target.team]));
}
// The place in the plan of the man with this number in the squad, looked for on the pitch alone or on the bench too; -1: not there.
int PlaceOf(const PlanView& plan, int team, int number, uint32_t among = kOnPitch) {
  const uint8_t* const men = plan.side[team] + kPlaces;
  const uint8_t* const at = std::find(men, men + among, uint8_t(number));
  return at == men + among ? -1 : int(at - men);
}

// The men's numbers and shirts by their places: of the running match, or of the teams about to be loaded.
struct Squad {
  uint32_t men = 0;
  uint8_t number[kSquadMost] = {};
  uint16_t shirt[kSquadMost] = {};
};
std::optional<std::array<Squad, 2>> g_brought;  // set while orders go into the teams' data
uint32_t g_chosen_before[2];                    // the preset tactics the orders before the match chose

// PES's "Auto Lineup Select" of the support settings before a match (0x1409072E0): 0x1408FC3C0 picks the men by place and their duties in the
// menu's record. Before a match there is none: one of ours, made by PES's constructor, filled as the match's owner fills it (0x141FCE150).
// Its "Simple Settings" (0x1408FA730) is the same call with a choice, 1 to 11, which makes the style's preset tactics first; in an exhibition it
// picks the men with option 2, and the mode (0x1408EA680) is one whose default comes from the team's data.
constexpr uint64_t kMakePlanRecord = 0x1408E09B0, kAutoLineup = 0x1408FC3C0, kTeamOfSide = 0x1414C10B0, kMatchTeams = 0x35960;
constexpr uint64_t kRecordBytes = 0x1110, kRecordMode = 0x08, kRecordTeams = 0x1108;
constexpr uint64_t kPlanBytes = 0x21C;  // of a side in a team's own plan; the record's side is longer
constexpr uint64_t kPlanLineup = 0x21B;  // the method that was taken: 0 none, else 0x142621590's
constexpr uint32_t kExhibition = 1;
// The option of PES's list (0x142619DB8: Unedited, By Ability, No Preference, By Form) that a method stands for (0x1408FC2D0).
uint8_t LineupOption(uint8_t method) { return method >= 2 && method <= 4 ? uint8_t(method - 1) : 0; }
constexpr uint32_t kSimpleLineup = 2, kSimpleChoices = 11;

void AutoLineup(const PlanView& plan, int team, uint32_t option, uint32_t simple = 0) {
  alignas(16) static uint8_t record[kRecordBytes];
  const uint64_t at = reinterpret_cast<uint64_t>(record), before = At<uint64_t>(kPlanSlot);
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams);
  CallPes(kMakePlanRecord, {at});
  Store(kPlanSlot, at);
  Store(at + kRecordMode, kExhibition);
  for (int side = 0; side < 2; ++side) {
    int which = side;
    const uint64_t of = CallPes(kTeamOfSide, {data + kMatchTeams, reinterpret_cast<uint64_t>(&which)});
    Store(at + kRecordTeams + 4 * uint64_t(side), At<uint32_t>(of));
  }
  const uint64_t side = at + kPlanSides + kPlanSideStride * uint64_t(team), chosen = plan.chosen[team];
  std::memcpy(Bytes(side), plan.side[team], kPlanBytes);
  Store(at + kPlanChosen + kPlanChosenStride * uint64_t(team), uint32_t(chosen));
  CallPes(kAutoLineup, {uint64_t(team), side + kPlaces, side + kPresets + kPresetStride * chosen, chosen, option, simple, simple != 0});
  std::memcpy(plan.side[team], Bytes(side), kPlanBytes);
  Store(kPlanSlot, before);
}

Squad SquadOf(int team) {
  if (g_brought) return (*g_brought)[size_t(team)];
  Squad out;
  const uint64_t squad = RecordBetweenFrames(kSquads, kSquadHead, team);
  if (!squad) return out;
  for (; out.men < std::min(At<uint32_t>(squad + kSquadSize), kSquadMost); ++out.men) {
    const uint32_t number = At<uint32_t>(squad + kSquadPlaces + 4 * out.men);
    if (number >= kSquadMost) break;
    out.number[out.men] = uint8_t(number), out.shirt[out.men] = At<uint16_t>(squad + kSquadMen + kManStride * number + kManShirt);
  }
  return out;
}

uint64_t ShownMan(int team, uint32_t number) {
  return At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams) + kTeamsShown + kShownStride * (kSquadMost * uint64_t(team) + number);
}

// The best man on the pitch by one of PES's ratings of them, the first of equals; `but` is left out.
template <class Rating>
uint8_t BestOnPitch(const PlanView& plan, int team, uint32_t from, int but, Rating rating) {
  uint8_t best = plan.side[team][kPlaces];
  uint64_t most = 0;
  for (uint32_t place = from; place < kOnPitch; ++place) {
    const uint8_t man = plan.side[team][kPlaces + place];
    if (man >= kSquadMost || man == but) continue;
    if (const uint64_t r = rating(ShownMan(team, man)); r > most) most = r, best = man;
  }
  return best;
}
uint64_t DutyRating(uint64_t man, uint32_t kind) { return uint8_t(CallPes(kDutyRating, {man, reinterpret_cast<uint64_t>(&kind)})); }

// PES's page: who has the other of the two short free kicks' places makes room for the best of the rest (0x1408E3040).
void SetTaker(const PlanView& plan, int team, uint32_t kind, int man) {
  constexpr uint32_t kShort = 1, kSecond = 2;
  uint8_t* const takers = plan.side[team] + kPlanTakers;
  if (kind == kShort || kind == kSecond)
    if (const uint32_t other = kShort + kSecond - kind; takers[other] == man) takers[other] = BestOnPitch(plan, team, 0, man, [&](uint64_t he) { return DutyRating(he, kind); });
  takers[kind] = uint8_t(man);
}

// After men came in before a match: whoever has a duty and is not on the pitch any more hands it on, as on PES's page (0x1408EC600, 0x1408EED10).
void HandOnDuties(const PlanView& plan, int team) {
  constexpr uint32_t kCornerLeft = 3, kCornerRight = 4;  // not by the keeper
  uint8_t* const side = plan.side[team];
  if (PlaceOf(plan, team, side[kPlanCaptain]) < 0) side[kPlanCaptain] = BestOnPitch(plan, team, 0, -1, [](uint64_t he) { return uint64_t(uint8_t(CallPes(kCaptaincy, {he, 1}))); });
  for (uint32_t kind = 0; kind < uint32_t(pes::kTakers); ++kind)
    if (PlaceOf(plan, team, side[kPlanTakers + kind]) < 0)
      side[kPlanTakers + kind] = BestOnPitch(plan, team, kind == kCornerLeft || kind == kCornerRight, -1, [&](uint64_t he) { return DutyRating(he, kind); });
  if (side[kPlanTakers + 1] == side[kPlanTakers + 2]) SetTaker(plan, team, 1, side[kPlanTakers + 1]);
  for (uint64_t i = 0; i < pes::kJoiners; ++i)
    if (PlaceOf(plan, team, side[kPlanJoiners + i]) < 1) side[kPlanJoiners + i] = kNobody;
}

// A number between the two, or -1.
int NumberIn(std::istringstream& words, int least, int most) {
  int n = 0;
  return words >> n && n >= least && n <= most ? n : -1;
}
template <size_t N>
int WordIn(std::istringstream& words, const Word (&names)[N]) {
  std::string name;
  return words >> name ? NumberOf(std::begin(names), std::end(names), name) : -1;
}

// "SHIRT" or "#PLACE": the man's number in the squad, as it stands when the order comes; -1: there is none.
int ManIn(std::istringstream& words, int team) {
  std::string word;
  if (!(words >> word)) return -1;
  const Squad squad = SquadOf(team);
  const bool by_place = word[0] == '#';
  const int wanted = std::atoi(word.c_str() + by_place);
  for (uint32_t place = 0; place < squad.men; ++place)
    if (wanted == (by_place ? int(place) : squad.shirt[place])) return squad.number[place];
  return -1;
}
// The same, or "none": kNobody.
int ManOrNobodyIn(std::istringstream& words, int team) {
  const auto at = words.tellg();
  if (std::string word; words >> word && word == "none") return kNobody;
  words.clear(), words.seekg(at);
  return ManIn(words, team);
}

// "attack" and the like, or nothing: every phase. False: a word that is no phase.
bool PhasesIn(std::istringstream& words, uint64_t& from, uint64_t& to) {
  from = 0, to = uint64_t(kPhases);
  if ((words >> std::ws).eof()) return true;
  const int phase = WordIn(words, kPhaseWords);
  if (phase < 0) return false;
  from = uint64_t(phase), to = from + 1;
  return true;
}

using Writes = std::function<bool(const PlanView& plan)>;  // empty: the line is no order

// One of the side's bytes.
Writes SideByte(int team, uint64_t at, int value) {
  if (value < 0) return {};
  return [=](const PlanView& plan) { return plan.side[team][at] = uint8_t(value), true; };
}
// One of the side's duties, for a man on the pitch (PES's pages offer no others) or kNobody.
Writes Duty(int team, uint64_t at, int man) {
  if (man < 0) return {};
  return [=](const PlanView& plan) {
    if (man != kNobody && PlaceOf(plan, team, man) < 0) return false;
    plan.side[team][at] = uint8_t(man);
    return true;
  };
}
// One of the preset's.
Writes PresetByte(Target target, uint64_t at, int value) {
  if (value < 0) return {};
  return [=](const PlanView& plan) { return PresetAt(plan, target)[at] = uint8_t(value), true; };
}

Writes SliderOrder(Target target, std::istringstream& words) {
  const int which = WordIn(words, kSliderWords);
  return which < 0 ? Writes{} : PresetByte(target, kSliders + uint64_t(which), NumberIn(words, 1, kSliderMost));
}
Writes StyleOrder(Target target, std::istringstream& words) {
  const int which = WordIn(words, kStyleWords);
  return which < 0 ? Writes{} : PresetByte(target, kStyles + uint64_t(which), NumberIn(words, 0, 1));
}

// Which of the four; its number (0: none); for one man's, him.
Writes InstructionOrder(Target target, std::istringstream& words) {
  const int slot = NumberIn(words, 1, kInstructions), number = NumberIn(words, 0, kInstructionMost);
  if (slot < 0 || number < 0) return {};
  const int whose = number == kMarkHard ? 1 - target.team : target.team;  // marking hard names a man of the other side
  const bool for_one = std::count(std::begin(kForOneMan), std::end(kForOneMan), number) > 0;
  const int man = for_one ? ManIn(words, whose) : kNobody;
  if (man < 0) return {};
  return [=](const PlanView& plan) {
    if (for_one && PlaceOf(plan, whose, man) < 0) return false;
    uint8_t* const at = PresetAt(plan, target) + kInstructionsAt + kInstructionStride * uint64_t(slot - 1);
    at[0] = uint8_t(number), at[1] = at[2] = at[3] = 0;
    at[kInstructionMan] = uint8_t(man);
    return true;
  };
}

// Two men change places: on the pitch, or before a match with one from the bench too.
Writes SwapOrder(int team, int one, int other) {
  return [=](const PlanView& plan) {
    const int a = PlaceOf(plan, team, one, kSquadMost), b = PlaceOf(plan, team, other, kSquadMost);
    if (a < 0 || b < 0) return false;
    std::swap(plan.side[team][kPlaces + uint64_t(a)], plan.side[team][kPlaces + uint64_t(b)]);
    if (std::max(a, b) >= int(kOnPitch)) HandOnDuties(plan, team);
    return true;
  };
}

// MAN POSITION DEPTH WIDTH [PHASE]. PES's page moves no man to or from goalkeeper, position 0, and not the man in place 0; freehand does.
Writes PlaceOrder(Target target, std::istringstream& words) {
  const int man = ManIn(words, target.team), position = NumberIn(words, Freehand() ? 0 : 1, kPositions - 1), depth = NumberIn(words, 0, kDepthMost),
            width = NumberIn(words, 0, kWidthMost);
  uint64_t from, to;
  if (man < 0 || position < 0 || depth < 0 || width < 0 || !PhasesIn(words, from, to)) return {};
  return [=](const PlanView& plan) {
    const int place = PlaceOf(plan, target.team, man);
    if (place < (Freehand() ? 0 : 1)) return false;
    for (uint64_t phase = from; phase < to; ++phase) {
      uint8_t* const at = PresetAt(plan, target) + kPhaseStride * phase;
      at[place] = uint8_t(position);
      at[kPhasePlaces + 2 * uint64_t(place)] = uint8_t(depth), at[kPhasePlaces + 2 * uint64_t(place) + 1] = uint8_t(width);
    }
    return true;
  };
}

// PES's "Default" for a preset: the match's data have two of them, and the third is the first (0x1408E1760).
const uint8_t* DefaultPreset(int team, uint64_t which) {
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams);
  return Bytes(data + kTeamsTactics + kTeamsTacticsStride * uint64_t(team) + (which == 1 ? kPresetStride : 0));
}

// WHICH [PHASE]: 1 to 14 of PES's list, 0 the team's own (its page "Change Formation": 0x1408ED5C0).
Writes FormationOrder(Target target, std::istringstream& words) {
  const int which = NumberIn(words, 0, kListedFormations);
  uint64_t from, to;
  if (which < 0 || !PhasesIn(words, from, to)) return {};
  return [=](const PlanView& plan) {
    uint8_t* const preset = PresetAt(plan, target);
    const uint8_t* const standard = DefaultPreset(target.team, uint64_t(preset - plan.side[target.team] - kPresets) / kPresetStride);
    for (uint64_t phase = from; phase < to; ++phase) {
      if (which > 0) CallPes(kFormationOfList, {reinterpret_cast<uint64_t>(preset), uint64_t(which - 1), phase});
      else std::memcpy(preset + kPhaseStride * phase, standard + kPhaseStride * phase, kPhaseStride);
    }
    return true;
  };
}

// MAN OPPONENT|none: PES keeps a mark by the two men's places, so it stays with the place when they change. A fourth man on one opponent takes the
// last one's mark away, as on PES's page (0x1408EE630).
Writes MarkOrder(Target target, std::istringstream& words) {
  const int man = ManIn(words, target.team), opponent = ManOrNobodyIn(words, 1 - target.team);
  if (man < 0 || opponent < 0) return {};
  return [=](const PlanView& plan) {
    const int place = PlaceOf(plan, target.team, man), his = opponent == kNobody ? kNobody : PlaceOf(plan, 1 - target.team, opponent);
    if (place < 0 || his < 0) return false;
    uint8_t* const marks = PresetAt(plan, target) + kPresetMarks;
    if (his != kNobody && marks[place] != his && std::count(marks, marks + kOnPitch, uint8_t(his)) >= kMarkersMost)
      for (int last = kOnPitch - 1; last > 0; --last)
        if (marks[last] == his) {
          marks[last] = kNobody;
          break;
        }
    marks[place] = uint8_t(his);
    return true;
  };
}

Writes CopyOrder(int team, std::istringstream& words) {
  const int from = NumberIn(words, 1, kPlans), to = NumberIn(words, 1, kPlans);
  if (from < 0 || to < 0) return {};
  return [=](const PlanView& plan) { return std::memmove(PresetAt(plan, {team, to - 1}), PresetAt(plan, {team, from - 1}), kPresetStride), true; };
}

Writes DefaultOrder(int team) {
  return [=](const PlanView& plan) {
    for (int which = 0; which < kPlans; ++which) std::memcpy(PresetAt(plan, {team, which}), DefaultPreset(team, uint64_t(which)), kPresetStride);
    return true;
  };
}

Writes AutoOrder(int team, std::istringstream& words) {
  const auto at = words.tellg();
  if (std::string word; words >> word && word == "changes") {
    const int when = NumberIn(words, 0, int(kChangesMost));
    if (when < 0) return {};
    return [=](const PlanView& plan) { return g_computer_changes[team] = uint32_t(when), plan.side[team][kPlanAutoChanges] = uint8_t(when), true; };
  }
  words.clear(), words.seekg(at);
  const int which = WordIn(words, kAutoWords);
  return which < 0 ? Writes{} : SideByte(team, uint64_t(which), WordIn(words, kSwitchWords));
}

Writes PlanOrder(Target target, const std::string& is, std::istringstream& words) {
  if (is == "slider") return SliderOrder(target, words);
  if (is == "style") return StyleOrder(target, words);
  if (is == "instruction") return InstructionOrder(target, words);
  if (is == "place") return PlaceOrder(target, words);
  if (is == "formation") return FormationOrder(target, words);
  if (is == "mark") return MarkOrder(target, words);
  if (is == "fluid") return PresetByte(target, kPresetFluid, WordIn(words, kSwitchWords));
  if (target.preset >= 0) return {};
  if (is == "copy") return CopyOrder(target.team, words);
  if (is == "default") return DefaultOrder(target.team);
  if (is == "auto") return AutoOrder(target.team, words);
  if (is == "captain") return Duty(target.team, kPlanCaptain, ManIn(words, target.team));
  if (is == "taker") {
    const int kind = NumberIn(words, 0, pes::kTakers - 1), man = ManIn(words, target.team), team = target.team;
    if (kind < 0 || man < 0) return {};
    return [=](const PlanView& plan) {
      if (PlaceOf(plan, team, man) < 0) return false;
      SetTaker(plan, team, uint32_t(kind), man);
      return true;
    };
  }
  if (is == "join") {
    const int which = NumberIn(words, 1, pes::kJoiners);
    return which < 0 ? Writes{} : Duty(target.team, kPlanJoiners + uint64_t(which - 1), ManOrNobodyIn(words, target.team));
  }
  return {};
}

bool QueueEdit(int team, const std::string& text, Writes writes) {
  if (!writes) return false;
  g_edits.push_back({team, g_given, text, std::move(writes)});
  return true;
}

// "swap MAN MAN": on the pitch through the game plan; with a man from the bench it is a change.
bool QueueSwap(int team, const std::string& text, std::istringstream& words) {
  const int one = ManIn(words, team), other = ManIn(words, team);
  if (one < 0 || other < 0) return false;
  const Squad squad = SquadOf(team);
  const auto place = [&](int man) { return int(std::find(squad.number, squad.number + squad.men, uint8_t(man)) - squad.number); };
  const int a = std::min(place(one), place(other)), b = std::max(place(one), place(other));
  if (a >= int(kOnPitch)) return false;
  if (b < int(kOnPitch)) return QueueEdit(team, text, SwapOrder(team, one, other));
  return g_changes[team].push_back({a, b, true}), true;
}

// "change #OFF #ON" by places in the squad, "change OFF ON" by shirt numbers.
bool QueueChange(int side, const char* value, const std::string& text) {
  int off = 0, on = 0;
  if (std::sscanf(text.c_str(), "%*d %*s #%d #%d", &off, &on) == 2) return g_changes[side].push_back({off, on, true}), true;
  if (std::sscanf(value, "%d", &off) != 1 || std::sscanf(text.c_str(), "%*d %*s %*s %d", &on) != 1) return false;
  return g_changes[side].push_back({off, on, false}), true;
}

// The orders that do not go through the game plan.
bool ByPad(const std::string& is) { return is == "change" || is == "level" || is == "line" || is == "tactic" || is == "plan"; }

// The sides' orders given before their match runs. Those of the game plan go into the teams' data (OrdersIntoTheTeams) when they are there in time, and
// the others, with those too late for that, count from the kick-off on.
std::deque<std::string> g_before_the_match;
bool g_match_ordered = false;  // and the one before it still stands

bool SidesStand() {
  constexpr uint8_t kDown = 0x15;  // the owner's states from the kick-off's on to this one
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  const bool run = owner && At<uint8_t>(owner + kOwnerState) >= kPlay && At<uint8_t>(owner + kOwnerState) < kDown;
  if (owner && At<uint8_t>(owner + kOwnerState) == 0) g_match_ordered = false;
  return run && !g_match_ordered && RecordBetweenFrames(kSquads, kSquadHead, 1);
}

// "TEAM [in N] WHAT": what is before an order's own words.
bool ReadHead(std::istringstream& words, Target& target, std::string& is) {
  int team = 0;
  if (!(words >> team >> is) || team < 1 || team > 2) return false;
  target = {team - 1, -1};
  if (is != "in") return true;
  const int preset = NumberIn(words, 1, kPlans);
  target.preset = preset - 1;
  return preset >= 1 && words >> is && !ByPad(is) && is != "swap";
}

// One line of the coach's; false: it is no order.
bool Take(const std::string& text) {
  ++g_given;
  if (text == "skip") return g_skip = true;
  if (text == "highlights") return g_highlights = Highlights::kShow, true;
  if (text == "highlights next") return g_highlights = Highlights::kNext, true;
  if (text == "highlights end") return g_highlights = Highlights::kEnd, true;
  if (text == "continue") return g_continue = true;
  if (text == "replay") return g_replay = true;
  if (text == "breaks wait") return g_breaks_wait = true;
  if (text.starts_with("camera ")) return TakeCameraOrder(text);
  if (text.starts_with("pad ")) return TakePadOrder(text);
  if (text == "leave" || text.starts_with("match ")) g_computer_changes[0] = g_computer_changes[1] = 1;  // the next match starts anew
  if (text == "leave") return g_match_comes.reset(), g_next_match = NextMatch{}, true;
  if (text.starts_with("match ")) return TakeMatchOrder(text) && (g_before_the_match.clear(), g_match_ordered = true);
  std::istringstream words(text);
  Target target;
  std::string is;
  if (!ReadHead(words, target, is)) return false;
  if (!SidesStand()) return g_before_the_match.push_back(text), true;
  if (is == "swap") return QueueSwap(target.team, text, words);
  if (!ByPad(is)) return QueueEdit(target.team, text, PlanOrder(target, is, words));
  char value[16] = {};
  if (std::sscanf(text.c_str(), "%*d %*s %15s", value) != 1) return false;
  return is == "change" ? QueueChange(target.team, value, text) : QueuePadOrder(g_orders[target.team], is, value);
}

std::vector<Line> ReadLog(const char* path) {
  std::vector<Line> lines;
  FILE* from = path ? std::fopen(path, "r") : nullptr;
  if (path && !from) std::fprintf(stderr, "pes_match: cannot read the coach's log %s\n", path), std::_Exit(1);
  char text[256];
  while (from && std::fgets(text, sizeof text, from)) {
    int frame = 0, at = 0;
    if (std::sscanf(text, "%d %n", &frame, &at) == 1) lines.push_back({frame, text + at});
  }
  if (from) std::fclose(from);
  return lines;
}

// Whether this edit's turn has come: no order of that side's pad was given before it.
bool IsDue(const Edit& edit) { return g_orders[edit.team].empty() || g_orders[edit.team].front().given > edit.given; }

// The edits due, in the order they were given, into the record of PES's open game plan.
void WriteEdits(int frame) {
  const uint64_t record = At<uint64_t>(kPlanSlot);
  PlanView plan;
  for (uint64_t side = 0; side < 2; ++side)
    plan.side[side] = Bytes(record + kPlanSides + kPlanSideStride * side), plan.chosen[side] = At<uint32_t>(record + kPlanChosen + kPlanChosenStride * side);
  bool waits[2] = {};
  std::deque<Edit> later;
  for (Edit& edit : std::exchange(g_edits, {})) {
    if (waits[edit.team] |= !IsDue(edit)) later.push_back(std::move(edit));
    else if (!edit.write(plan)) std::fprintf(stderr, "pes_match: frame %d: the game plan does not take: %s\n", frame, edit.text.c_str());
  }
  g_edits = std::move(later);
}

void TickPlan(int frame) {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  if (!owner) return;
  const uint32_t state = At<uint32_t>(owner + kOwnerPlan);
  if (g_plan == Plan::kNone && std::any_of(g_edits.begin(), g_edits.end(), IsDue) && state == kPlanShut && !At<uint32_t>(owner + kOwnerBreakPlan) && At<uint8_t>(owner + kOwnerState) == kPlay &&
      At<uint8_t>(owner + kOwnerStep) == kPlayRuns && At<uint8_t>(owner + kOwnerInMatch) && At<uint8_t>(owner + kOwnerTakesPlans)) {
    g_messages.push_back(kOpenPlan), g_plan = Plan::kOpening;
  } else if (g_plan == Plan::kNone && state == kPlanOpen) {  // the match has opened it, for a side without a fit keeper (0x140448E50), and waits
    g_messages.push_back(kClosePlan), g_plan = Plan::kClosing;
  } else if (g_plan == Plan::kOpening && state == kPlanOpen) {
    WriteEdits(frame);
    g_messages.push_back(kClosePlan), g_plan = Plan::kClosing;
  } else if (g_plan == Plan::kClosing && (state == kPlanGiven || state == kPlanGivenLater)) {
    g_messages.push_back(kLeavePlan), g_plan = Plan::kLeaving;
  } else if (g_plan == Plan::kLeaving && state == kPlanShut) {
    g_plan = Plan::kNone;
  }
}

// The lines that have come in on the standard input since the last call; a terminal is not listened to.
std::vector<std::string> ArrivedLines() {
  static std::string pending;
  std::vector<std::string> lines;
  pending += os::ArrivedInput();
  for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) lines.push_back(pending.substr(0, end));
  return lines;
}

bool MayComeOn(uint64_t man) { return At<uint8_t>(man + kManAvailable) && !At<uint8_t>(man + kManChanged); }

// Freehand's formations: the record's, put on a side's sheet as they stand. The sheet keeps a place on the pitch for the men in places 1 to 10 only
// (0x1408C5D50, depth up to 48) and, for each man, that place in metres, which for the man in place 0 PES always makes his goal line (0x141FC1954).
// Where that man was put is kept here for the boards.
// ponytail: in the program's memory only, so a match resumed from a saved state shows him on the keeper's point until the plan is next shut (inferred,
// not tried: PES's record of the plan, which the state holds, keeps his spot); to keep it for the boards, it would have to go into start.txt.
std::optional<std::array<uint8_t, 2>> g_first_spot[2][kPlans][kPhases];  // by side, preset, phase: depth, width

void PutFreehand(PesState& s, uint64_t contexts, uint64_t sheet, uint64_t pitch, uint64_t record, int side) {
  const uint64_t of_side = record + kPlanSides + kPlanSideStride * uint64_t(side), context = At<uint64_t>(contexts + sizeof context * uint64_t(side));
  for (uint64_t preset = 0; preset < kPlans; ++preset) {
    const bool fluid = At<uint8_t>(sheet + kSheetFluid + preset);
    for (uint64_t place = 0; place < kOnPitch; ++place) {
      const uint64_t man = CallInside(s, pes_fn_140A3B000, context, At<uint8_t>(of_side + kPlaces + place), 0, 0) & 0xFFFFFFFF;
      if (man >= kOnPitch) continue;
      for (uint64_t phase = 0; phase < kPhases; ++phase) {
        const uint64_t formation = of_side + kPresets + kPresetStride * preset + kPhaseStride * (fluid ? phase : 0), spot = formation + kPhasePlaces + 2 * place;
        const uint64_t row = kPhases * (kOnPitch * preset + man) + phase;
        Store(sheet + kSheetPositions + 4 * row, uint32_t(At<uint8_t>(formation + place)));
        if (place) {
          const uint64_t at = 2 * (kPhases * ((kOnPitch - 1) * preset + place - 1) + phase);
          Store(sheet + kSheetDepth + at, uint16_t(At<uint8_t>(spot))), Store(sheet + kSheetWidth + at, uint16_t(At<uint8_t>(spot + 1)));
        } else {
          static float metres[3];
          CallInside(s, pes_fn_14051B3F0, reinterpret_cast<uint64_t>(metres), pitch, spot, 0);
          std::memcpy(Bytes(sheet + kSheetMetres + sizeof metres * row), metres, sizeof metres);
          g_first_spot[side][preset][phase] = {At<uint8_t>(spot), At<uint8_t>(spot + 1)};
        }
      }
    }
  }
}

void AskForChanges(PesState& s, uint32_t side, uint64_t team) {
  const uint64_t squad = At<uint64_t>(At<uint64_t>(kGameSlot) + kSquads + kReferenceStride * side);
  for (const Change& change : std::exchange(g_changes[side], {})) {
    uint32_t off = kSquadMost, on = kSquadMost;
    for (uint32_t place = 0; place < std::min(At<uint32_t>(squad + kSquadSize), kSquadMost); ++place) {
      const uint32_t man = At<uint32_t>(squad + kSquadPlaces + 4 * place);
      if (man >= kSquadMost) continue;
      const int is = change.places ? int(place) : At<uint16_t>(squad + kSquadMen + kManStride * man + kManShirt);
      if (place < kOnPitch && is == change.off) off = man;
      if (place >= kOnPitch && is == change.on && MayComeOn(squad + kSquadMen + kManStride * man)) on = man;
    }
    const uint32_t waiting = At<uint32_t>(team + kChanges);
    bool asked = waiting >= At<uint8_t>(team + kChangesLeft);
    for (uint64_t i = 0; i < waiting; ++i) {
      const uint64_t other = team + kChanges + 4 + kChangeStride * i;
      asked |= At<uint32_t>(other + kChangeOff) == off || At<uint32_t>(other + kChangeOn) == on;
    }
    if (off == kSquadMost || on == kSquadMost || asked) {
      std::fprintf(stderr, "pes_match: side %u cannot bring %d on for %d\n", side, change.on, change.off);
      continue;
    }
    CallInside(s, pes_fn_140A3EFA0, team + kChanges, kChangeByCoach, on, off);
  }
}

}  // namespace

namespace {
std::vector<pes::saves::MatchOrder> g_repeated;
int g_repeat_last = -1;
bool g_repeat_only = true;  // what comes in is not taken meanwhile
}  // namespace

void RepeatOrders(std::vector<pes::saves::MatchOrder> orders, int last) { g_repeated = std::move(orders), g_repeat_last = last, g_repeat_only = true; }
void ReleaseRepeat() { g_repeat_only = false; }

std::vector<std::string> ReadCoach(int frame) {
  static const std::vector<Line> again = ReadLog(std::getenv("PES_COACH_PLAY"));
  static FILE* log = std::getenv("PES_COACH_LOG") ? std::fopen(std::getenv("PES_COACH_LOG"), "w") : nullptr;
  std::vector<std::string> lines = ArrivedLines(), taken;
  if (frame <= g_repeat_last) {
    static bool told = false;
    if (g_repeat_only) {
      if (!lines.empty() && !std::exchange(told, true)) std::fprintf(stderr, "pes_match: frame %d: the match is being repeated; orders are not taken\n", frame);
      lines.clear();
    }
    for (const pes::saves::MatchOrder& order : g_repeated)
      if (order.frame == frame) lines.push_back(order.text);
  }
  for (const Line& l : again)
    if (l.frame == frame) lines.push_back(l.text);
  if (SidesStand())
    for (const std::string& line : std::exchange(g_before_the_match, {}))
      if (!Take(line)) std::fprintf(stderr, "pes_match: frame %d: no such order: %s\n", frame, line.c_str());
  for (std::string& line : lines) {
    line.erase(line.find_last_not_of("\r\n ") + 1);
    if (!Take(line)) {
      std::fprintf(stderr, "pes_match: frame %d: no such order: %s\n", frame, line.c_str());
      continue;
    }
    if (log) std::fprintf(log, "%d %s\n", frame, line.c_str()), std::fflush(log);
    taken.push_back(line);
  }
  if (lines.empty() && g_match_comes) g_next_match = std::exchange(g_match_comes, std::nullopt);
  TickPlan(frame);
  return taken;
}

bool CoachPlanOpen() {
  static int frames = 0;
  frames = g_plan != Plan::kNone ? kPlanSettles_frames : std::max(frames - 1, 0);
  return frames > 0;
}

namespace {

// Whom one of PES's instructions is about, by his place: a mark on each man of the side; for marking hard the opponent's number, 0 to 21.
uint8_t InstructionMan(uint64_t instruction) {
  const uint8_t number = At<uint8_t>(instruction);
  if (number == kMarkHard) {
    const uint32_t opponent = At<uint32_t>(instruction + kInstructionOpponent);
    return opponent < 2 * kOnPitch ? uint8_t(opponent % kOnPitch) : pes::kNobody;
  }
  if (!std::count(std::begin(kForOneMan), std::end(kForOneMan), number)) return pes::kNobody;
  const uint8_t* const men = Bytes(instruction + kInstructionMen);
  const auto he = std::find_if(men, men + kOnPitch, [](uint8_t is) { return is != 0; });
  return he == men + kOnPitch ? pes::kNobody : uint8_t(he - men);
}

void ReadBoardPreset(uint64_t sheet, int side, uint64_t plan, pes::CoachPreset& preset) {
  constexpr std::array<uint8_t, 2> kKeeper = {3, 52};  // the sheet has none for him; in all of PES's formations it is this (0x143508980)
  for (uint64_t man = 0; man < kOnPitch; ++man) {
    const uint64_t place = At<uint8_t>(sheet + kSheetPlacesOf + man), row = kOnPitch * plan + man;
    for (uint64_t phase = 0; phase < pes::kPlanPhases; ++phase) {
      pes::CoachFormation& f = preset.phase[phase];
      f.position[man] = At<uint8_t>(sheet + kSheetPositions + 4 * (kPhases * row + phase));
      const uint64_t at = 2 * (kPhases * ((kOnPitch - 1) * plan + place - 1) + phase);
      const bool in_field = place >= 1 && place < kOnPitch;
      const std::array<uint8_t, 2> first = Freehand() ? g_first_spot[side][plan][phase].value_or(kKeeper) : kKeeper;
      f.depth[man] = in_field ? At<uint8_t>(sheet + kSheetDepth + at) : first[0], f.width[man] = in_field ? At<uint8_t>(sheet + kSheetWidth + at) : first[1];
    }
    const uint32_t opponent = At<uint32_t>(sheet + kSheetMarks + 4 * row);
    preset.mark[man] = opponent < kOnPitch ? uint8_t(opponent) : pes::kNobody;
  }
  preset.fluid = At<uint8_t>(sheet + kSheetFluid + plan);
  std::memcpy(preset.slider, Bytes(sheet + kSheetSliders + sizeof preset.slider * plan), sizeof preset.slider);
  std::memcpy(preset.style, Bytes(sheet + kSheetStyles + sizeof preset.style * plan), sizeof preset.style);
  for (uint64_t i = 0; i < pes::kInstructions; ++i) {
    const uint64_t at = sheet + kSheetInstructions + kSheetInstructionStride * (pes::kInstructions * plan + i);
    preset.instruction[i] = At<uint8_t>(at), preset.instruction_on[i] = At<uint8_t>(at + kSheetInstructionOn), preset.instruction_man[i] = InstructionMan(at);
  }
}

void ReadBoardSheet(uint64_t sheet, int side, pes::MatchCoach& board) {
  board.plan = uint8_t(std::min<uint32_t>(At<uint32_t>(sheet), kPlans - 1));
  for (uint64_t plan = 0; plan < pes::kPlanPresets; ++plan) ReadBoardPreset(sheet, side, plan, board.preset[plan]);
  std::memcpy(board.place_of, Bytes(sheet + kSheetPlacesOf), sizeof board.place_of);
  const pes::CoachPreset& used = board.preset[board.plan];
  std::memcpy(board.slider, used.slider, sizeof board.slider), std::memcpy(board.style, used.style, sizeof board.style);
  std::memcpy(board.instruction, used.instruction, sizeof board.instruction), std::memcpy(board.instruction_on, used.instruction_on, sizeof board.instruction_on);
  board.auto_changes = At<uint8_t>(sheet + kSheetChanges), board.auto_level = At<uint8_t>(sheet + kSheetAutoLevel);
  board.auto_preset = At<uint8_t>(sheet + kSheetAutoPreset), board.auto_trap = At<uint8_t>(sheet + kSheetAutoTrap);
  board.pad_preset = At<uint8_t>(sheet + kSheetPadPreset);
}

// Captain, takers and joiners, in the sheet by their numbers in the squad.
void ReadBoardDuties(uint64_t sheet, const uint8_t (&place_of)[kSquadMost], pes::MatchCoach& board) {
  const auto place = [&](uint64_t at) {
    const uint32_t number = At<uint32_t>(sheet + at);
    return number < kSquadMost ? place_of[number] : pes::kNobody;
  };
  board.captain = place(kSheetCaptain);
  for (uint64_t i = 0; i < pes::kTakers; ++i) board.taker[i] = place(kSheetTakers + 4 * i);
  for (uint64_t i = 0; i < pes::kJoiners; ++i) board.joiner[i] = place(kSheetJoiners + 4 * i);
}

// What of a man never changes while he plays; asked of PES once for each.
struct Gifts { uint32_t id = 0; uint8_t own_position = 0, rating[pes::kPositions] = {}, aptitude[pes::kPositions] = {}, figure[pes::kFigureCorners] = {}, duty[pes::kDuties] = {}; pes::CoachDetails details; };
// The four pages "Player Details" (0x140911C90 and on). value: one of the 108 of the player's record.
template <class Value>
pes::CoachDetails DetailsOf(uint64_t shown, Value value) {
  constexpr uint32_t kAge = 0x2D, kLeftFoot = 0x2A;
  constexpr uint64_t kSizeValues = 0x142979058, kAbilityValues = 0x142978FD0, kSkillValues = 0x142979100, kComStyleValues = 0x1429790D8;  // which value, a u32 each
  constexpr uint64_t kPlayingStyle = 0x1414C0300, kStyleFits = 0x1414C0460, kInspire = 0x141513A50;  // (record); (style, position); (record, which)
  constexpr int kSteps = 4;  // the last four abilities are steps from 0, which the page counts from 1
  const auto from = [&](uint64_t table, uint64_t i) { return value(At<uint32_t>(table + 4 * i)); };
  pes::CoachDetails out;
  out.age = value(kAge), out.height_cm = from(kSizeValues, 0), out.weight_kg = from(kSizeValues, 1), out.left_footed = value(kLeftFoot);
  out.playing_style = uint8_t(CallPes(kPlayingStyle, {shown}));
  for (uint64_t p = 0; p < pes::kPositions; ++p) out.style_fits |= uint16_t(uint16_t(uint8_t(CallPes(kStyleFits, {out.playing_style, p})) != 0) << p);
  for (uint64_t i = 0; i < std::size(out.inspire); ++i) out.inspire[i] = uint8_t(CallPes(kInspire, {shown, i}));
  for (uint64_t i = 0; i < pes::kAbilities; ++i) out.ability[i] = uint8_t(from(kAbilityValues, i) + (i + kSteps >= pes::kAbilities));
  for (uint64_t i = 0; i < pes::kSkills; ++i) out.skills |= uint64_t(from(kSkillValues, i) != 0) << i;
  for (uint64_t i = 0; i < pes::kComStyles; ++i) out.com_styles |= uint8_t((from(kComStyleValues, i) != 0) << i);
  return out;
}

const Gifts& GiftsOf(int side, uint32_t number, uint32_t id, uint64_t shown) {
  static Gifts known[2][kSquadMost];
  Gifts& of = known[side][number];
  if (of.id == id) return of;
  of.id = id;
  const auto value = [&](uint32_t which) {
    uint32_t v = 0;
    CallPes(kPlayerValue, {shown, which, reinterpret_cast<uint64_t>(&v)});
    return uint8_t(v);
  };
  of.own_position = value(kOwnPosition);
  constexpr uint64_t kAsTheMenus = 2;
  for (uint32_t p = 0; p < uint32_t(pes::kPositions); ++p) {
    of.aptitude[p] = value(At<uint32_t>(kKnowsPosition + 4 * p));
    of.rating[p] = uint8_t(CallPes(kRating, {shown, reinterpret_cast<uint64_t>(&p), kAsTheMenus}));
  }
  for (uint32_t c = 0; c < uint32_t(pes::kFigureCorners); ++c) of.figure[c] = uint8_t(CallPes(kFigureCorner, {shown, reinterpret_cast<uint64_t>(&c), 0}));
  of.details = DetailsOf(shown, value);
  of.details.skills |= pes::player_skills::SkillsOf(id);  // the page shows ours behind PES's 41
  for (uint32_t d = 0; d < uint32_t(pes::kDuties); ++d) of.duty[d] = uint8_t(CallPes(kDutyRating, {shown, reinterpret_cast<uint64_t>(&d)}));
  return of;
}

void SetGifts(const Gifts& gifts, pes::CoachMan& man) {
  man.own_position = gifts.own_position;
  std::memcpy(man.rating, gifts.rating, sizeof man.rating), std::memcpy(man.aptitude, gifts.aptitude, sizeof man.aptitude);
  std::memcpy(man.figure, gifts.figure, sizeof man.figure), std::memcpy(man.duty, gifts.duty, sizeof man.duty);
  man.details = gifts.details;
}

void ReadBoardMan(uint64_t from, uint64_t place, const Gifts& gifts, pes::CoachMan& man) {
  man.shirt = At<uint16_t>(from + kManShirt), man.stamina = At<uint8_t>(from + kManStamina), man.may_play = place < kOnPitch || MayComeOn(from);
  man.id = At<uint32_t>(from + kManId);
  if (const uint32_t condition = At<uint32_t>(from + kManCondition); condition <= kWorstCondition) man.condition = uint8_t(kWorstCondition - condition);
  man.yellow = At<uint8_t>(from + kManYellow), man.red = At<uint8_t>(from + kManRed), man.hurt = At<uint32_t>(from + kManHurt) != 0;
  if (At<uint8_t>(from + kManChanged)) (place < kOnPitch ? man.came_on : man.went_off) = 1;
  SetGifts(gifts, man);
}

// The squad in the places' order; place_of: where each of the squad's records stands.
void ReadBoardSquad(uint64_t squad, int side, pes::MatchCoach& board, uint8_t (&place_of)[kSquadMost]) {
  std::fill(std::begin(place_of), std::end(place_of), pes::kNobody);
  const uint64_t shown = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams) + kTeamsShown + kShownStride * kSquadMost * uint64_t(side);
  for (uint64_t place = 0; place < std::min<uint64_t>(At<uint32_t>(squad + kSquadSize), pes::kSquadMen); ++place) {
    const uint32_t number = At<uint32_t>(squad + kSquadPlaces + 4 * place);
    if (number >= kSquadMost) break;
    place_of[number] = uint8_t(place);
    const uint64_t from = squad + kSquadMen + kManStride * number, he = shown + kShownStride * number;
    pes::CoachMan& man = board.man[board.men++];
    ReadBoardMan(from, place, GiftsOf(side, number, At<uint32_t>(from + kManId), he), man);
    if (place < kOnPitch) man.position = board.preset[board.plan].phase[0].position[place];
    std::strncpy(man.name, Text(he + kShownName), sizeof man.name - 1);
  }
}

// The changes waiting for the next stoppage, by place.
void ReadBoardChanges(uint64_t team, const uint8_t (&place_of)[kSquadMost], pes::MatchCoach& board) {
  for (uint64_t i = 0; i < std::min<uint64_t>(At<uint32_t>(team + kChanges), pes::kChangesWaiting); ++i) {
    const uint64_t change = team + kChanges + 4 + kChangeStride * i;
    const uint32_t off = At<uint32_t>(change + kChangeOff), on = At<uint32_t>(change + kChangeOn);
    if (off >= kSquadMost || on >= kSquadMost || place_of[off] == pes::kNobody || place_of[on] == pes::kNobody) continue;
    board.off[board.waiting] = place_of[off], board.on[board.waiting++] = place_of[on];
  }
}

// Three formations as the game plan's record keeps them.
void ReadFormations(uint64_t preset, pes::CoachFormation (&phases)[pes::kPlanPhases]) {
  for (uint64_t phase = 0; phase < pes::kPlanPhases; ++phase)
    for (uint64_t place = 0; place < kOnPitch; ++place) {
      const uint8_t* const at = Bytes(preset + kPhaseStride * phase);
      phases[phase].position[place] = at[place];
      phases[phase].depth[place] = at[kPhasePlaces + 2 * place], phases[phase].width[place] = at[kPhasePlaces + 2 * place + 1];
    }
}

// The presets of a side of the record, which names men by number, and with them everything else that is a preset's.
void ReadPlanPreset(uint64_t preset, const uint8_t (&place_of)[2][kSquadMost], int side, pes::CoachPreset& out) {
  ReadFormations(preset, out.phase);
  std::memcpy(out.slider, Bytes(preset + kSliders), sizeof out.slider), std::memcpy(out.style, Bytes(preset + kStyles), sizeof out.style);
  for (uint64_t i = 0; i < kOnPitch; ++i) out.mark[i] = Bytes(preset + kPresetMarks)[i] < kOnPitch ? Bytes(preset + kPresetMarks)[i] : pes::kNobody;
  out.fluid = Bytes(preset + kPresetFluid)[0];
  for (uint64_t i = 0; i < pes::kInstructions; ++i) {
    const uint8_t* const at = Bytes(preset + kInstructionsAt + kInstructionStride * i);
    const bool for_one = std::count(std::begin(kForOneMan), std::end(kForOneMan), at[0]) > 0;
    const uint8_t man = for_one ? at[kInstructionMan] : kNobody;
    out.instruction[i] = at[0], out.instruction_on[i] = at[0] != 0;
    out.instruction_man[i] = man < kSquadMost ? place_of[at[0] == kMarkHard ? 1 - side : side][man] : pes::kNobody;
  }
}

void ReadPlanMen(uint64_t data, int side, const uint8_t* men, bool conditions_rolled, pes::MatchCoach& board, uint8_t (&place_of)[kSquadMost]) {
  std::fill(std::begin(place_of), std::end(place_of), pes::kNobody);
  constexpr uint8_t kFresh = 100;
  for (uint64_t place = 0; place < pes::kSquadMen && men[place] < kSquadMost; ++place) {
    const uint8_t number = men[place];
    const uint64_t he = data + kTeamsShown + kShownStride * (kSquadMost * uint64_t(side) + number);
    const uint32_t id = At<uint32_t>(he + kShownId);
    if (!id) break;
    place_of[number] = uint8_t(place);
    pes::CoachMan& man = board.man[board.men++];
    man.id = id, man.stamina = kFresh, man.may_play = 1;
    man.shirt = At<uint16_t>(data + kTeamsShirts + kTeamsTacticsStride * uint64_t(side) + 2 * uint64_t(number));
    SetGifts(GiftsOf(side, number, id, he), man);
    std::strncpy(man.name, Text(he + kShownName), sizeof man.name - 1);
    if (const uint32_t condition = At<uint32_t>(he + kShownCondition) >> 24 & 7; conditions_rolled && condition <= kWorstCondition)
      man.condition = uint8_t(condition);
  }
}

}  // namespace

bool OrdersIntoTheTeams() {
  if (g_before_the_match.empty()) return false;
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams);
  PlanView plan = {};
  g_brought.emplace();
  // Who stands where, for the orders that name a man.
  const auto bring = [&](int side) {
    Squad& squad = (*g_brought)[size_t(side)];
    for (squad.men = 0; squad.men < pes::kSquadMen; ++squad.men) {
      const uint8_t number = plan.side[side][kPlaces + squad.men];
      if (number >= kSquadMost || !At<uint32_t>(ShownMan(side, number) + kShownId)) break;
      squad.number[squad.men] = number;
      squad.shirt[squad.men] = At<uint16_t>(data + kTeamsShirts + kTeamsTacticsStride * uint64_t(side) + 2 * uint64_t(number));
    }
  };
  for (int side = 0; side < 2; ++side) {
    plan.side[side] = Bytes(data + kTeamsPlans + kTeamsPlansStride * uint64_t(side) + kTeamsPlanSide);
    bring(side);
  }
  g_chosen_before[0] = g_chosen_before[1] = 0;
  for (const std::string& line : std::exchange(g_before_the_match, {})) {
    std::istringstream words(line);
    Target target;
    std::string is;
    int preset = 0;
    ReadHead(words, target, is);
    if (ByPad(is)) {  // for the match itself; but what follows a preset's choice is meant for that preset
      if (is == "plan" && (preset = NumberIn(words, 1, kPlans)) > 0) g_chosen_before[target.team] = plan.chosen[target.team] = uint32_t(preset - 1);
      g_before_the_match.push_back(line);
      continue;
    }
    if (is == "lineup" || is == "simple") {
      const int value = NumberIn(words, 1, is == "lineup" ? 3 : int(kSimpleChoices));
      if (value <= 0) std::fprintf(stderr, "pes_match: the teams' plans do not take: %s\n", line.c_str());
      else if (is == "lineup") AutoLineup(plan, target.team, uint32_t(value)), bring(target.team);
      else AutoLineup(plan, target.team, kSimpleLineup, uint32_t(value)), bring(target.team);
      continue;
    }
    const auto swap = [&] {
      const int one = ManIn(words, target.team), other = ManIn(words, target.team);
      return one < 0 || other < 0 ? Writes{} : SwapOrder(target.team, one, other);
    };
    const Writes writes = is == "swap" ? swap() : PlanOrder(target, is, words);
    if (!writes || !writes(plan)) std::fprintf(stderr, "pes_match: the teams' plans do not take: %s\n", line.c_str());
  }
  g_brought.reset();
  return true;
}

void ReadPlansBeforeTheMatch(pes::MatchCoach (&out)[2], bool conditions_rolled) {
  const uint64_t data = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams);
  uint8_t place_of[2][kSquadMost];
  const auto plan = [&](int side) { return data + kTeamsPlans + kTeamsPlansStride * uint64_t(side) + kTeamsPlanSide; };
  for (int side = 0; side < 2; ++side) out[side] = {}, ReadPlanMen(data, side, Bytes(plan(side) + kPlaces), conditions_rolled, out[side], place_of[side]);
  for (int side = 0; side < 2; ++side) {
    pes::MatchCoach& board = out[side];
    const auto place = [&](uint64_t at) {
      const uint8_t number = Bytes(plan(side) + at)[0];
      return number < kSquadMost ? place_of[side][number] : pes::kNobody;
    };
    for (uint64_t which = 0; which < pes::kPlanPresets; ++which) ReadPlanPreset(plan(side) + kPresets + kPresetStride * which, place_of, side, board.preset[which]);
    board.plan = uint8_t(g_chosen_before[side]);
    const pes::CoachPreset& used = board.preset[board.plan];
    std::memcpy(board.slider, used.slider, sizeof board.slider), std::memcpy(board.style, used.style, sizeof board.style);
    std::memcpy(board.instruction, used.instruction, sizeof board.instruction), std::memcpy(board.instruction_on, used.instruction_on, sizeof board.instruction_on);
    for (uint8_t i = 0; i < kOnPitch; ++i) board.place_of[i] = i, board.man[i].position = used.phase[0].position[i];
    board.captain = place(kPlanCaptain);
    for (uint64_t i = 0; i < pes::kTakers; ++i) board.taker[i] = place(kPlanTakers + i);
    for (uint64_t i = 0; i < pes::kJoiners; ++i) board.joiner[i] = place(kPlanJoiners + i);
    board.auto_changes = uint8_t(g_computer_changes[side]), board.auto_level = Bytes(plan(side) + kPlanAutoLevel)[0];
    board.auto_preset = Bytes(plan(side) + kPlanAutoPreset)[0], board.auto_trap = Bytes(plan(side) + kPlanAutoTrap)[0];
    board.pad_preset = Bytes(plan(side) + kPlanPadPreset)[0];
    board.lineup = LineupOption(Bytes(plan(side) + kPlanLineup)[0]);
    board.changes_allowed = board.changes_left = At<uint8_t>(data + kTeamsChanges);
    board.freehand = Freehand();
    ReadFormations(data + kTeamsTactics + kTeamsTacticsStride * uint64_t(side), board.standard);
  }
}

uint64_t SquadRecord(int side) { return RecordBetweenFrames(kSquads, kSquadHead, side); }

void ReadCoachBoard(pes::MatchCoach (&out)[2]) {
  for (int side = 0; side < 2; ++side) {
    pes::MatchCoach& board = out[side];
    board = {};
    const uint64_t team = RecordBetweenFrames(kTeams, kTeamHead, side), squad = RecordBetweenFrames(kSquads, kSquadHead, side), sheet = team + kSheet;
    if (!team || !squad) continue;
    board.changes_left = At<uint8_t>(team + kChangesLeft);
    board.freehand = Freehand();
    if (const uint64_t setting = RecordBetweenFrames(kMatchSetting, kSettingHead, 0)) {
      board.changes_allowed = At<uint8_t>(setting + kSettingChanges);
      board.changes_used = uint8_t(std::max(board.changes_allowed - board.changes_left, 0));
    }
    ReadBoardSheet(sheet, side, board);
    uint8_t place_of[kSquadMost] = {};
    ReadBoardSquad(squad, side, board, place_of);
    ReadBoardDuties(sheet, place_of, board);
    ReadFormations(At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams) + kTeamsTactics + kTeamsTacticsStride * uint64_t(side), board.standard);
    ReadBoardChanges(team, place_of, board);
  }
}

uint32_t ComputerChanges(int side) { return g_computer_changes[side]; }
void SetComputerChanges(int side, uint32_t when) { g_computer_changes[side] = std::min(when, kChangesMost); }

void OrderBeforeTheMatch(const std::string& line) { g_before_the_match.push_back(line); }
bool AskedContinue() { return std::exchange(g_continue, false); }
bool AskedReplay() { return std::exchange(g_replay, false); }
bool BreaksWait() { return g_breaks_wait; }
bool AskedSkip() { return std::exchange(g_skip, false); }
Highlights AskedHighlights() { return std::exchange(g_highlights, Highlights::kNone); }

std::optional<NextMatch> AskedMatch() { return std::exchange(g_next_match, std::nullopt); }
std::vector<uint32_t> CoachMessages() { return std::exchange(g_messages, {}); }
bool CoachWaits() { return g_match_comes || !g_before_the_match.empty() || !g_orders[0].empty() || !g_orders[1].empty() || !g_changes[0].empty() || !g_changes[1].empty() || !g_edits.empty() || g_plan != Plan::kNone; }

// 0x141FC1590(the sides' contexts, a side's team data, the pitch, -, the game plan's record, flags, the side): puts the record's formations on the
// side's team sheet (+0x8E08 of the team data) and then holds each to PES's limits, changing positions until it has one goalkeeper, the man in place
// 0; two to five defenders (CB, LB, RB); one to six midfielders (DMF to AMF); one to five forwards (LWF to CF). Freehand puts the record's formations
// back over that.
void __wrap_give_plan(PesState& s) {
  const uint64_t contexts = s.gpr[RCX], team = s.gpr[RDX], pitch = s.gpr[R8], fourth = s.gpr[R9];
  const uint64_t record = At<uint64_t>(s.gpr[RSP] + 0x28), flags = At<uint64_t>(s.gpr[RSP] + 0x30);
  const uint32_t side = At<uint32_t>(s.gpr[RSP] + 0x38);
  __real_give_plan(s);
  // what it returns without doing anything for
  if (!Freehand() || !contexts || !At<uint64_t>(contexts) || !At<uint64_t>(contexts + 8) || !team || !pitch || !fourth || !record || !flags || side > 1) return;
  PutFreehand(s, contexts, team + kSheet, pitch, record, int(side));
}

// match::ai::Team's tick (brain, context, team data): the side's next order stands where its coach's pad would have put it, for this tick only.
void __wrap_team_tick(PesState& s) {
  const uint64_t brain = s.gpr[RCX], commands = At<uint64_t>(s.gpr[RDX] + kContextCommands), pads = At<uint64_t>(At<uint64_t>(kGameSlot) + kGamePads);
  const uint32_t side = At<uint32_t>(brain + kBrainSide);
  // PES's own coach changes his men, hurt ones first of all (0x140521000, 0x140523910), also where a pad coaches the side. The setting has to stand
  // in this record: the copy the others read is made from it in every frame of play (0x1404161E0).
  if (side < 2 && !BesideReal()) Store(s.gpr[R8] + kSheet + kSheetChanges, g_computer_changes[side]);
  if (side < 2 && !g_changes[side].empty()) AskForChanges(s, side, s.gpr[R8]);
  // Not into an open game plan, which gives the side its preset back when it closes, nor before an edit that was given first.
  const auto first = side < 2 ? std::find_if(g_edits.begin(), g_edits.end(), [&](const Edit& e) { return e.team == int(side); }) : g_edits.end();
  const bool waits = g_plan != Plan::kNone || (side < 2 && first != g_edits.end() && !g_orders[side].empty() && first->given < g_orders[side].front().given);
  if (side > 1 || waits || g_orders[side].empty() || !commands || !pads) return __real_team_tick(s);
  for (uint64_t pad = 0; pad < kPads; ++pad) {
    const uint64_t slot = pads + pad * kPadStride;
    if (!At<uint8_t>(slot + kPadIsCoach) || At<uint8_t>(slot + kPadSide) != (side ? kPadSideAway : 0)) continue;
    const Order order = g_orders[side].front();
    g_orders[side].pop_front();
    uint8_t* const at = reinterpret_cast<uint8_t*>(commands + pad * kCommandStride + order.at);
    uint8_t before[kOrderBytes];
    std::memcpy(before, at, sizeof before);
    std::memset(at, 0, sizeof before);
    at[0] = order.id, at[kOrderArgument] = order.argument;
    __real_team_tick(s);
    std::memcpy(at, before, sizeof before);
    return;
  }
  std::fprintf(stderr, "pes_match: side %u has no coach in this match; its order is dropped\n", side);
  g_orders[side].clear();
  __real_team_tick(s);
}
