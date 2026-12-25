#include "pes_match_coach.hpp"

#include <poll.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "pes_match_memory.hpp"
#include "pes_state.hpp"

extern "C++" {
void pes_fn_140A3EFA0(PesState& s);
void __real_team_tick(PesState& s) __asm__("__real__Z16pes_fn_1404F6C30R8PesState");
void __wrap_team_tick(PesState& s) __asm__("__wrap__Z16pes_fn_1404F6C30R8PesState");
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

struct Order { uint8_t id, argument; uint64_t at = kTeamOrder; };
std::deque<Order> g_orders[2];  // the team tick takes one a frame, as from a pad

// registry::OrderInfo, a side's squad: the places' men (0 to 10 on the pitch, then the bench) as numbers of its player records.
constexpr uint64_t kSquads = 0x1978, kReferenceStride = 0x28, kSquadPlaces = 0x04, kSquadMen = 0xA8, kManStride = 0x128, kManShirt = 0xB6, kSquadSize = 0x2EE8;
constexpr uint64_t kManAvailable = 0x8C, kManStamina = 0x8D, kManId = 0x34, kManChanged = 0x120;  // the last: went off or came on
// The names PES's HUD and menus show (0x1414C2170, 0x1414C0280); the squad's own are the ones on the shirts.
constexpr uint64_t kDataSlot = 0x143705E10, kDataTeams = 0x50, kTeamsShown = 0x35960 + 0x1308, kShownStride = 0x188, kShownName = 0x38;
constexpr uint32_t kOnPitch = 11, kSquadMost = 40;
constexpr uint64_t kCopyData = 0x10, kSquadHead = 8, kTeamHead = 4;
// registry::TeamAIInfo: how many changes the side has left, and the ones waiting for the next stoppage, at most six (0x140A3EFA0).
constexpr uint64_t kTeams = 0x1928, kChangesLeft = 0x8D, kChanges = 0x90, kChangeStride = 0x0C, kChangeOff = 4, kChangeOn = 8;
// The side's team sheet (docs/re/pes-re-tactics.md 1): which preset tactics are in use, and of each the sliders, styles, positions, instructions.
constexpr uint64_t kSheet = 0x8E08, kSheetSliders = 0x04, kSheetStyles = 0x13, kSheetPositions = 0x28, kSheetInstructions = 0xEF8, kSheetInstructionStride = 0x70,
                   kSheetInstructionOn = 0x30;
constexpr uint64_t kSheetChanges = 0x1460;  // PES's setting "automatic changes" (0x1408C4FF0): 0 off
constexpr uint32_t kChangesAutomatic = 1;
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
struct Word { const char* name; int number; };
constexpr Word kSliderWords[] = {{"support", 0}, {"line", 2}, {"compactness", 3}};
constexpr Word kStyleWords[] = {{"attack", 0}, {"build-up", 1}, {"area", 2}, {"positioning", 3}, {"defence", 4}, {"containment", 5}, {"pressure", 6}};
struct Edit { int team; std::string what, value; int n[4]; };
std::vector<Edit> g_edits;
constexpr int kPlanSettles_frames = 8;  // measured: from the menu's leaving until PES's plates name their men again
enum class Plan { kNone, kOpening, kClosing, kLeaving } g_plan = Plan::kNone;
std::vector<uint32_t> g_messages;

struct Line { int frame; std::string text; };

int NumberOf(const Word* from, const Word* to, const std::string& name) {
  for (; from != to; ++from)
    if (name == from->name) return from->number;
  return -1;
}

std::optional<NextMatch> g_next_match;
bool g_skip = false, g_continue = false, g_breaks_wait = false;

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
  g_next_match = next;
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

bool ChangesThePlan(const std::string& is) { return is == "slider" || is == "style" || is == "instruction" || is == "swap" || is == "place"; }

void QueuePlanEdit(int side, const std::string& is, const char* value, const std::string& text) {
  Edit edit{side, is, value, {-1, -1, -1, -1}};
  std::sscanf(text.c_str(), "%*d %*s %*s %d %d %d %d", &edit.n[0], &edit.n[1], &edit.n[2], &edit.n[3]);
  g_edits.push_back(edit);
}

// "change #OFF #ON" by places in the squad, "change OFF ON" by shirt numbers.
bool QueueChange(int side, const char* value, const std::string& text) {
  int off = 0, on = 0;
  if (std::sscanf(text.c_str(), "%*d %*s #%d #%d", &off, &on) == 2) return g_changes[side].push_back({off, on, true}), true;
  if (std::sscanf(value, "%d", &off) != 1 || std::sscanf(text.c_str(), "%*d %*s %*s %d", &on) != 1) return false;
  return g_changes[side].push_back({off, on, false}), true;
}

// One line of the coach's; false: it is no order.
bool Take(const std::string& text) {
  if (text == "skip") return g_skip = true;
  if (text == "continue") return g_continue = true;
  if (text == "breaks wait") return g_breaks_wait = true;
  if (text == "leave") return g_next_match = NextMatch{}, true;
  if (text.starts_with("match ")) return TakeMatchOrder(text);
  int team = 0;
  char what[16] = {}, value[16] = {};
  if (std::sscanf(text.c_str(), "%d %15s %15s", &team, what, value) != 3 || team < 1 || team > 2) return false;
  const int side = team - 1;
  const std::string is = what;
  if (ChangesThePlan(is)) return QueuePlanEdit(side, is, value, text), true;
  if (is == "change") return QueueChange(side, value, text);
  return QueuePadOrder(g_orders[side], is, value);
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

// The place in the plan of the man with this shirt, or -1.
int PlaceOf(uint64_t side, int team, int shirt, int from, int to) {
  const uint64_t squad = RecordBetweenFrames(kSquads, kSquadHead, team);
  for (int place = from; place < to; ++place)
    if (const uint8_t man = Bytes(side + kPlaces)[place]; man < kSquadMost && At<uint16_t>(squad + kSquadMen + kManStride * man + kManShirt) == shirt) return place;
  return -1;
}

bool SetSlider(uint8_t* preset, const Edit& edit) {
  const int which = NumberOf(std::begin(kSliderWords), std::end(kSliderWords), edit.value);
  if (which < 0 || edit.n[0] < 1 || edit.n[0] > kSliderMost) return false;
  preset[kSliders + uint64_t(which)] = uint8_t(edit.n[0]);
  return true;
}

bool SetStyle(uint8_t* preset, const Edit& edit) {
  const int which = NumberOf(std::begin(kStyleWords), std::end(kStyleWords), edit.value);
  if (which < 0 || edit.n[0] < 0 || edit.n[0] > 1) return false;
  preset[kStyles + uint64_t(which)] = uint8_t(edit.n[0]);
  return true;
}

// VALUE: which of the four; then its number (0: none) and, for one man's, his shirt.
bool SetInstruction(uint8_t* preset, uint64_t plan, const Edit& edit) {
  const int value = std::atoi(edit.value.c_str());
  if (value < 1 || value > kInstructions || edit.n[0] < 0 || edit.n[0] > kInstructionMost) return false;
  const int whose = edit.n[0] == kMarkHard ? 1 - edit.team : edit.team;  // marking hard names a man of the other side
  const uint64_t of = plan + kPlanSides + kPlanSideStride * uint64_t(whose);
  const int place = edit.n[1] < 0 ? -1 : PlaceOf(of, whose, edit.n[1], 0, kOnPitch);
  if (place < 0 && std::count(std::begin(kForOneMan), std::end(kForOneMan), edit.n[0])) return false;
  uint8_t* const at = preset + kInstructionsAt + kInstructionStride * uint64_t(value - 1);
  at[0] = uint8_t(edit.n[0]), at[1] = at[2] = at[3] = 0;
  at[kInstructionMan] = place < 0 ? kNobody : Bytes(of + kPlaces)[place];
  return true;
}

// VALUE and the first number: the two shirts.
bool SwapMen(uint64_t side, const Edit& edit) {
  const int a = PlaceOf(side, edit.team, std::atoi(edit.value.c_str()), 0, kOnPitch), b = PlaceOf(side, edit.team, edit.n[0], 0, kOnPitch);
  if (a < 0 || b < 0) return false;
  std::swap(Bytes(side + kPlaces)[a], Bytes(side + kPlaces)[b]);
  return true;
}

// SHIRT POSITION DEPTH WIDTH, in all three phases; not for the keeper, who has place 0.
bool MoveMan(uint8_t* preset, uint64_t side, const Edit& edit) {
  const int place = PlaceOf(side, edit.team, std::atoi(edit.value.c_str()), 1, kOnPitch);
  if (place < 0 || edit.n[0] < 1 || edit.n[0] >= kPositions || edit.n[1] < 0 || edit.n[1] > kDepthMost || edit.n[2] < 0 || edit.n[2] > kWidthMost) return false;
  for (uint64_t phase = 0; phase < kPhases; ++phase) {
    uint8_t* const at = preset + kPhaseStride * phase;
    at[place] = uint8_t(edit.n[0]);
    at[kPhasePlaces + 2 * uint64_t(place)] = uint8_t(edit.n[1]), at[kPhasePlaces + 2 * uint64_t(place) + 1] = uint8_t(edit.n[2]);
  }
  return true;
}

// Into the record of PES's open game plan, on the side's chosen preset; false: the edit does not take.
bool Write(const Edit& edit) {
  const uint64_t plan = At<uint64_t>(kPlanSlot), side = plan + kPlanSides + kPlanSideStride * uint64_t(edit.team);
  uint8_t* const preset = Bytes(side + kPresets + kPresetStride * At<uint32_t>(plan + kPlanChosen + kPlanChosenStride * uint64_t(edit.team)));
  if (edit.what == "slider") return SetSlider(preset, edit);
  if (edit.what == "style") return SetStyle(preset, edit);
  if (edit.what == "instruction") return SetInstruction(preset, plan, edit);
  if (edit.what == "swap") return SwapMen(side, edit);
  return MoveMan(preset, side, edit);
}

void TickPlan(int frame) {
  const uint64_t owner = At<uint64_t>(kMatchOwner);
  if (!owner) return;
  const uint32_t state = At<uint32_t>(owner + kOwnerPlan);
  if (g_plan == Plan::kNone && !g_edits.empty() && state == kPlanShut && !At<uint32_t>(owner + kOwnerBreakPlan) && At<uint8_t>(owner + kOwnerState) == kPlay &&
      At<uint8_t>(owner + kOwnerStep) == kPlayRuns && At<uint8_t>(owner + kOwnerInMatch) && At<uint8_t>(owner + kOwnerTakesPlans)) {
    g_messages.push_back(kOpenPlan), g_plan = Plan::kOpening;
  } else if (g_plan == Plan::kNone && state == kPlanOpen) {  // the match has opened it, for a side without a fit keeper (0x140448E50), and waits
    g_messages.push_back(kClosePlan), g_plan = Plan::kClosing;
  } else if (g_plan == Plan::kOpening && state == kPlanOpen) {
    for (const Edit& edit : std::exchange(g_edits, {}))
      if (!Write(edit)) std::fprintf(stderr, "pes_match: frame %d: the plan of side %d does not take: %s %s\n", frame, edit.team, edit.what.c_str(), edit.value.c_str());
    g_messages.push_back(kClosePlan), g_plan = Plan::kClosing;
  } else if (g_plan == Plan::kClosing && (state == kPlanGiven || state == kPlanGivenLater)) {
    g_messages.push_back(kLeavePlan), g_plan = Plan::kLeaving;
  } else if (g_plan == Plan::kLeaving && state == kPlanShut) {
    g_plan = Plan::kNone;
  }
}

// The lines that have come in on the standard input since the last call; a terminal is not listened to.
std::vector<std::string> ArrivedLines() {
  static bool open = [] {
    struct stat s;
    return fstat(STDIN_FILENO, &s) == 0 && (S_ISFIFO(s.st_mode) || S_ISSOCK(s.st_mode));
  }();
  static std::string pending;
  std::vector<std::string> lines;
  for (pollfd in = {STDIN_FILENO, POLLIN, 0}; open && poll(&in, 1, 0) == 1;) {
    char bytes[512];
    const ssize_t n = read(STDIN_FILENO, bytes, sizeof bytes);
    if (n <= 0) open = false;
    else pending.append(bytes, size_t(n));
  }
  for (size_t end; (end = pending.find('\n')) != std::string::npos; pending.erase(0, end + 1)) lines.push_back(pending.substr(0, end));
  return lines;
}

// A call of one of PES's functions from inside a frame, below the running function's stack; the registers come back as they were.
void CallInside(PesState& s, void (*function)(PesState&), uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
  constexpr uint64_t kCall_bytes = 0x40;
  const PesState before = s;
  s.gpr[RSP] -= kCall_bytes;
  s.wr(s.gpr[RSP], 0, 8);  // the return address
  s.gpr[RCX] = a, s.gpr[RDX] = b, s.gpr[R8] = c, s.gpr[R9] = d;
  function(s);
  s = before;
}

bool MayComeOn(uint64_t man) { return At<uint8_t>(man + kManAvailable) && !At<uint8_t>(man + kManChanged); }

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

void ReadCoach(int frame) {
  static const std::vector<Line> again = ReadLog(std::getenv("PES_COACH_PLAY"));
  static FILE* log = std::getenv("PES_COACH_LOG") ? std::fopen(std::getenv("PES_COACH_LOG"), "w") : nullptr;
  std::vector<std::string> lines = ArrivedLines();
  for (const Line& l : again)
    if (l.frame == frame) lines.push_back(l.text);
  for (std::string& line : lines) {
    line.erase(line.find_last_not_of("\r\n ") + 1);
    if (!Take(line)) std::fprintf(stderr, "pes_match: frame %d: no such order: %s\n", frame, line.c_str());
    else if (log) std::fprintf(log, "%d %s\n", frame, line.c_str()), std::fflush(log);
  }
  TickPlan(frame);
}

bool CoachPlanOpen() {
  static int frames = 0;
  frames = g_plan != Plan::kNone ? kPlanSettles_frames : std::max(frames - 1, 0);
  return frames > 0;
}

namespace {

// The preset in use: its sliders, styles and instructions.
void ReadBoardSheet(uint64_t sheet, pes::MatchCoach& board) {
  board.plan = uint8_t(std::min<uint32_t>(At<uint32_t>(sheet), kPlans - 1));
  const uint64_t plan = board.plan;
  std::memcpy(board.slider, Bytes(sheet + kSheetSliders + sizeof board.slider * plan), sizeof board.slider);
  std::memcpy(board.style, Bytes(sheet + kSheetStyles + sizeof board.style * plan), sizeof board.style);
  for (uint64_t i = 0; i < pes::kInstructions; ++i) {
    const uint64_t at = sheet + kSheetInstructions + kSheetInstructionStride * (pes::kInstructions * plan + i);
    board.instruction[i] = At<uint8_t>(at), board.instruction_on[i] = At<uint8_t>(at + kSheetInstructionOn);
  }
}

// The squad in the places' order; place_of: where each of the squad's records stands.
void ReadBoardSquad(uint64_t squad, uint64_t sheet, int side, pes::MatchCoach& board, uint8_t (&place_of)[kSquadMost]) {
  const uint64_t shown = At<uint64_t>(At<uint64_t>(kDataSlot) + kDataTeams) + kTeamsShown + kShownStride * kSquadMost * uint64_t(side);
  for (uint64_t place = 0; place < std::min<uint64_t>(At<uint32_t>(squad + kSquadSize), pes::kSquadMen); ++place) {
    const uint32_t number = At<uint32_t>(squad + kSquadPlaces + 4 * place);
    if (number >= kSquadMost) break;
    place_of[number] = uint8_t(place);
    const uint64_t from = squad + kSquadMen + kManStride * number;
    pes::CoachMan& man = board.man[board.men++];
    man.shirt = At<uint16_t>(from + kManShirt), man.stamina = At<uint8_t>(from + kManStamina), man.may_play = place < kOnPitch || MayComeOn(from);
    if (place < kOnPitch) man.position = At<uint8_t>(sheet + kSheetPositions + 4 * kPhases * (kOnPitch * board.plan + place));
    man.id = At<uint32_t>(from + kManId);
    std::strncpy(man.name, Text(shown + kShownStride * number + kShownName), sizeof man.name - 1);
  }
}

// The changes waiting for the next stoppage, by place.
void ReadBoardChanges(uint64_t team, const uint8_t (&place_of)[kSquadMost], pes::MatchCoach& board) {
  for (uint64_t i = 0; i < std::min<uint64_t>(At<uint32_t>(team + kChanges), pes::kChangesWaiting); ++i) {
    const uint64_t change = team + kChanges + 4 + kChangeStride * i;
    const uint32_t off = At<uint32_t>(change + kChangeOff), on = At<uint32_t>(change + kChangeOn);
    if (off >= kSquadMost || on >= kSquadMost) continue;
    board.off[board.waiting] = place_of[off], board.on[board.waiting++] = place_of[on];
  }
}

}  // namespace

void ReadCoachBoard(pes::MatchCoach (&out)[2]) {
  for (int side = 0; side < 2; ++side) {
    pes::MatchCoach& board = out[side];
    board = {};
    const uint64_t team = RecordBetweenFrames(kTeams, kTeamHead, side), squad = RecordBetweenFrames(kSquads, kSquadHead, side), sheet = team + kSheet;
    if (!team || !squad) continue;
    board.changes_left = At<uint8_t>(team + kChangesLeft);
    ReadBoardSheet(sheet, board);
    uint8_t place_of[kSquadMost] = {};
    ReadBoardSquad(squad, sheet, side, board, place_of);
    ReadBoardChanges(team, place_of, board);
  }
}

bool AskedContinue() { return std::exchange(g_continue, false); }
bool BreaksWait() { return g_breaks_wait; }
bool AskedSkip() { return std::exchange(g_skip, false); }

std::optional<NextMatch> AskedMatch() { return std::exchange(g_next_match, std::nullopt); }
std::vector<uint32_t> CoachMessages() { return std::exchange(g_messages, {}); }
bool CoachWaits() { return !g_orders[0].empty() || !g_orders[1].empty() || !g_changes[0].empty() || !g_changes[1].empty() || !g_edits.empty() || g_plan != Plan::kNone; }

// match::ai::Team's tick (brain, context, team data): the side's next order stands where its coach's pad would have put it, for this tick only.
void __wrap_team_tick(PesState& s) {
  const uint64_t brain = s.gpr[RCX], commands = At<uint64_t>(s.gpr[RDX] + kContextCommands), pads = At<uint64_t>(At<uint64_t>(kGameSlot) + kGamePads);
  const uint32_t side = At<uint32_t>(brain + kBrainSide);
  // PES's own coach changes his men, hurt ones first of all (0x140521000, 0x140523910), also where a pad coaches the side. The setting has to stand
  // in this record: the copy the others read is made from it in every frame of play (0x1404161E0).
  std::memcpy(Bytes(s.gpr[R8] + kSheet + kSheetChanges), &kChangesAutomatic, sizeof kChangesAutomatic);
  if (side < 2 && !g_changes[side].empty()) AskForChanges(s, side, s.gpr[R8]);
  if (side > 1 || g_orders[side].empty() || !commands || !pads) return __real_team_tick(s);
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
