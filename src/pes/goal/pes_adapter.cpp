// Where PES asks who scored and who assisted: reads what goal.hpp asks for out of PES's list of ball events. What is known of them:
// docs/re/pes-re-duels-fouls.md 2.9.
#include <cstring>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "goal.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A3E190) X(140A3E890) X(140A3E8C0) X(140A48A30) X(140A57800) X(140A60530) X(140A62EA0) X(140A62FE0) X(140A6CBD0) X(140A6CD70)          \
  X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::goal;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainBall = 0x40, kMainMatch = 0x270, kMainField = 0x2AA8, kMatchFrame = 0x1198;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldGoalHalfWidth = 0x08, kTeamAttacks = 0x254, kTeamsBallEvents = 0xE0;
constexpr int kEventsKept = 8, kTeamSize = 11, kPlayers = 22;

struct Event {
  int32_t kind;
  Man man;
  int32_t unknown_0C;
  uint32_t frame;
  uint8_t unknown_14[0x18];
  uint8_t is_marked;
  uint8_t unknown_2D[0x23];
  int16_t spot[3];
  uint8_t unknown_56[0x0E];
};
static_assert(offsetof(Event, is_marked) == 0x2C && offsetof(Event, spot) == 0x50 && sizeof(Event) == 0x64);

Touch Read(PesState& s, const Event& event) {
  float spot[3];
  Call(s, pes_fn_140A6CBD0, reinterpret_cast<uint64_t>(event.spot), reinterpret_cast<uint64_t>(spot));
  return {.kind = Kind(event.kind), .by_a_man = Call<bool>(s, pes_fn_140A60530, reinterpret_cast<uint64_t>(&event.man)), .man = event.man,
          .frame = event.frame, .x = spot[0], .z = spot[2], .is_marked = event.is_marked != 0};
}

struct Touches {
  const Event* event[kEventsKept];
  Touch touch[kEventsKept];
  Touches(PesState& s, uint64_t events, int count) {
    for (int i = 0; i < count; ++i) event[i] = &At<Event>(Call<uint64_t>(s, pes_fn_140A3E190, events, i)), touch[i] = Read(s, *event[i]);
  }
};

void Copy(uint64_t to, const Event& event) { std::memcpy(&At<uint8_t>(to), &event, sizeof event); }
void Answer(PesState& s, bool answer) { s.gpr[RAX] = (s.gpr[RAX] & ~uint64_t{0xFF}) | answer; }

// (room for the event, the judge's pointer to the teams)
void FindScorer(PesState& s) {
  const uint64_t to = s.gpr[RCX], teams = At<uint64_t>(s.gpr[RDX]), events = At<uint64_t>(teams + kTeamsBallEvents), main = At<uint64_t>(kMatchMain);
  Touches touches(s, events, kEventsKept);
  // Him by his place in the teams' list, which the own-goal test asks about.
  const auto list = [&](const Event& event, Touch& touch) {
    uint64_t man;
    std::memcpy(&man, &event.man, sizeof man);
    const int index = Call<int32_t>(s, pes_fn_140A62EA0, teams, man);
    const uint64_t listed = Call<uint64_t>(s, pes_fn_140A62FE0, teams, uint32_t(index));
    std::memcpy(&touch.listed, &listed, sizeof listed);
    touch.listed_side = index >= kTeamSize && index < kPlayers;
  };
  for (int i = 0; i < kEventsKept; ++i)
    if (touches.touch[i].by_a_man) list(*touches.event[i], touches.touch[i]);
  const Event& last = At<Event>(Call<uint64_t>(s, pes_fn_140A3E890, events));
  const uint64_t field = At<uint64_t>(main + kMainField);
  Situation at = {.touches = touches.touch, .half_length = At<float>(field + kFieldHalfLength), .goal_half_width = At<float>(field + kFieldGoalHalfWidth),
                  .ball_x = At<float>(Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(main + kMainBall))),
                  .frames_per_second = Call<float>(s, pes_fn_141E532D0), .now = At<uint32_t>(At<uint64_t>(main + kMainMatch) + kMatchFrame)};
  for (const int side : {0, 1, 2}) {
    const uint64_t team = Call<uint64_t>(s, pes_fn_140A48A30, main, side);  // for side 2: the two teams' own object
    at.forward[side] = team ? At<int8_t>(team + kTeamAttacks) : 0;
  }
  Touch last_touch = Read(s, last);
  list(last, last_touch);
  const int goal = WhoScored(at, last_touch);
  Copy(to, goal == kLastTouch ? last : *touches.event[goal]);
  Answer(s, true);
}

// (room for the assist, room for the touch after it, the events, the scorer); the statistics ask it for every shot
void FindAssist(PesState& s) {
  const uint64_t to = s.gpr[RCX], after = s.gpr[RDX], events = s.gpr[R8], who = s.gpr[R9];
  Call(s, pes_fn_140A6CD70, to);
  const int count = Call<int32_t>(s, pes_fn_140A3E8C0, events, 0);
  const Touches touches(s, events, count);
  Man scorer;
  std::memcpy(&scorer, &who, sizeof scorer);
  const int assist = WhoAssisted({touches.touch, size_t(count)}, scorer, Call<uint32_t>(s, pes_fn_141E532E0));
  if (assist != kNoAssist) Copy(to, *touches.event[assist]), Copy(after, *touches.event[assist - 1]);
  Answer(s, assist != kNoAssist);
}

}  // namespace

PES_REPLACE_ANSWERS(14050CDA0, FindScorer, 1, {s.gpr[RCX], sizeof(Event)})
PES_REPLACE_ANSWERS(140A3CED0, FindAssist, 1, {s.gpr[RCX], sizeof(Event)}, {s.gpr[RDX], sizeof(Event)})
