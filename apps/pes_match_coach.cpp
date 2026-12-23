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
#include <string>
#include <utility>
#include <vector>

#include "pes_state.hpp"

extern "C++" {
void pes_fn_140A3EFA0(PesState& s);
void __real_team_tick(PesState& s) __asm__("__real__Z16pes_fn_1404F6C30R8PesState");
void __wrap_team_tick(PesState& s) __asm__("__wrap__Z16pes_fn_1404F6C30R8PesState");
}

namespace {

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

// registry::CursorInfo: who holds a pad. A slot whose "coach" byte is set plays no man; PES takes that side's orders from it (0x140A66F50).
constexpr uint64_t kGameSlot = 0x1436F3DC8, kGamePads = 0x180, kPadStride = 0x74, kPadSide = 0x00, kPadIsCoach = 0x06;
constexpr uint8_t kPadSideAway = 2;  // 0x140A66F50: 0 home, 2 away
constexpr int kPads = 24;
// registry::CommandInfo: what each pad asked for in this frame; its orders to the team stand at +0x70.
constexpr uint64_t kBrainSide = 0x08, kContextCommands = 0x68, kCommandStride = 0xB4, kTeamOrder = 0x70, kOrderArgument = 4, kOrderBytes = 0x10;
// What match::pad::ThinkUnitTactics... make of the pad, and match::ai::Team's tick takes.
constexpr uint8_t kPlanOrder = 0x2E;         // Back and Next; argument: the plan, from 0 (0x140500B90)
constexpr uint8_t kInstructionOrder = 0x6B;  // Instruction; argument: which of the four, from 1 (0x1404FD4B0)
constexpr uint8_t kLevelOrder = 0x6C;        // AttackLevelUp, AttackLevelDown; argument 1 and 0 (0x1404F8350)
constexpr int kPlans = 3, kInstructions = 4;

struct Order { uint8_t id, argument; };
std::deque<Order> g_orders[2];  // the team tick takes one a frame, as from a pad

// registry::OrderInfo, a side's squad: the places' men (0 to 10 on the pitch, then the bench) as numbers of its player records.
constexpr uint64_t kSquads = 0x1978, kReferenceStride = 0x28, kSquadPlaces = 0x04, kSquadMen = 0xA8, kManStride = 0x128, kManShirt = 0xB6, kSquadSize = 0x2EE8;
constexpr uint32_t kOnPitch = 11, kSquadMost = 40;
// registry::TeamAIInfo: how many changes the side has left, and the ones waiting for the next stoppage, at most six (0x140A3EFA0).
constexpr uint64_t kChangesLeft = 0x8D, kChanges = 0x90;
constexpr uint32_t kChangeByCoach = 1;  // the kind PES's own screen for quick changes gives (0x1420ECD40); 2 to 6 are the computer's reasons
struct Change { int off, on; };         // shirt numbers
std::vector<Change> g_changes[2];

struct Line { int frame; std::string text; };

bool Take(const std::string& text) {
  int team = 0, n = 0;
  char what[16] = {}, value[16] = {};
  if (std::sscanf(text.c_str(), "%d %15s %15s", &team, what, value) != 3 || team < 1 || team > 2) return false;
  std::deque<Order>& orders = g_orders[team - 1];
  const std::string is = what;
  if (is == "level" && !std::strcmp(value, "up")) return orders.push_back({kLevelOrder, 1}), true;
  if (is == "level" && !std::strcmp(value, "down")) return orders.push_back({kLevelOrder, 0}), true;
  if (std::sscanf(value, "%d", &n) != 1) return false;
  if (int on; is == "change" && std::sscanf(text.c_str(), "%*d %*s %*s %d", &on) == 1) return g_changes[team - 1].push_back({n, on}), true;
  if (is == "tactic" && n >= 1 && n <= kInstructions) return orders.push_back({kInstructionOrder, uint8_t(n)}), true;
  if (is == "plan" && n >= 1 && n <= kPlans) return orders.push_back({kPlanOrder, uint8_t(n - 1)}), true;
  return false;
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

// The lines that have come in on the standard input since the last call; a terminal is not listened to.
std::vector<std::string> Arrived() {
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
void Inside(PesState& s, void (*function)(PesState&), uint64_t a, uint64_t b, uint64_t c, uint64_t d) {
  constexpr uint64_t kCall_bytes = 0x40;
  const PesState before = s;
  s.gpr[RSP] -= kCall_bytes;
  s.wr(s.gpr[RSP], 0, 8);  // the return address
  s.gpr[RCX] = a, s.gpr[RDX] = b, s.gpr[R8] = c, s.gpr[R9] = d;
  function(s);
  s = before;
}

void AskForChanges(PesState& s, uint32_t side, uint64_t team) {
  const uint64_t squad = At<uint64_t>(At<uint64_t>(kGameSlot) + kSquads + kReferenceStride * side);
  for (const Change& change : std::exchange(g_changes[side], {})) {
    uint32_t off = kSquadMost, on = kSquadMost;
    for (uint32_t place = 0; place < std::min(At<uint32_t>(squad + kSquadSize), kSquadMost); ++place) {
      const uint32_t man = At<uint32_t>(squad + kSquadPlaces + 4 * place);
      const int shirt = man < kSquadMost ? At<uint16_t>(squad + kSquadMen + kManStride * man + kManShirt) : -1;
      if (place < kOnPitch && shirt == change.off) off = man;
      if (place >= kOnPitch && shirt == change.on) on = man;
    }
    if (off == kSquadMost || on == kSquadMost || !At<uint8_t>(team + kChangesLeft)) {
      std::fprintf(stderr, "pes_match: side %u cannot bring %d on for %d\n", side, change.on, change.off);
      continue;
    }
    Inside(s, pes_fn_140A3EFA0, team + kChanges, kChangeByCoach, on, off);
  }
}

}  // namespace

void ReadCoach(int frame) {
  static const std::vector<Line> again = ReadLog(std::getenv("PES_COACH_PLAY"));
  static FILE* log = std::getenv("PES_COACH_LOG") ? std::fopen(std::getenv("PES_COACH_LOG"), "w") : nullptr;
  std::vector<std::string> lines = Arrived();
  for (const Line& l : again)
    if (l.frame == frame) lines.push_back(l.text);
  for (std::string& line : lines) {
    line.erase(line.find_last_not_of("\r\n ") + 1);
    if (!Take(line)) std::fprintf(stderr, "pes_match: frame %d: no such order: %s\n", frame, line.c_str());
    else if (log) std::fprintf(log, "%d %s\n", frame, line.c_str()), std::fflush(log);
  }
}

// match::ai::Team's tick (brain, context, team data): the side's next order stands where its coach's pad would have put it, for this tick only.
void __wrap_team_tick(PesState& s) {
  const uint64_t brain = s.gpr[RCX], commands = At<uint64_t>(s.gpr[RDX] + kContextCommands), pads = At<uint64_t>(At<uint64_t>(kGameSlot) + kGamePads);
  const uint32_t side = At<uint32_t>(brain + kBrainSide);
  if (side < 2 && !g_changes[side].empty()) AskForChanges(s, side, s.gpr[R8]);
  if (side > 1 || g_orders[side].empty() || !commands || !pads) return __real_team_tick(s);
  for (uint64_t pad = 0; pad < kPads; ++pad) {
    const uint64_t slot = pads + pad * kPadStride;
    if (!At<uint8_t>(slot + kPadIsCoach) || At<uint8_t>(slot + kPadSide) != (side ? kPadSideAway : 0)) continue;
    const Order order = g_orders[side].front();
    g_orders[side].pop_front();
    uint8_t* const at = reinterpret_cast<uint8_t*>(commands + pad * kCommandStride + kTeamOrder);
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
