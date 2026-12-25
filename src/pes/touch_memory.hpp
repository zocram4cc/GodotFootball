// The match around the ball as PES's memory has it: what the adapters of ball_owner, trap_permission and first_touch share.
#pragma once
#include <cstddef>
#include <cstdint>

#include "ball_flight/pes_memory.hpp"
#include "pes_call.hpp"

void pes_fn_140A48A30(PesState& s);  // (match, side) -> its team
void pes_fn_140A48A10(PesState& s);  // (match, player) -> his motion
void pes_fn_140A48910(PesState& s);  // (match, player) -> what his body does
void pes_fn_140A489F0(PesState& s);  // (match, player) -> his info
void pes_fn_140A3E190(PesState& s);  // (events, how far back) -> the event
void pes_fn_140A62EA0(PesState& s);  // (teams, side and place) -> the player

namespace pes::touch {

using ball_flight::Vec3;

inline constexpr uint64_t kMatchMain = 0x1436F3DC8;
inline constexpr uint64_t kMainBall = 0x40, kMainPads = 0x180, kMainMatch = 0x270, kMainSettings = 0x2C0, kMainField = 0x2AA8;
inline constexpr uint64_t kMatchPlay = 0x116C, kMatchTick = 0x1198, kMatchTicksPlayed = 0x119C, kMatchRestarts = 0x1558, kMatchOnPitch = 0x1748;
enum Play : int32_t { kGoesOn = 1, kRestarts = 2, kUnknown3 = 3 };
inline constexpr uint64_t kTeamManForTheBall = 0x78, kTeamHeading = 0x250, kTeamForward = 0x254, kTeamHasTheBall = 0x255, kTeamPlaceKinds = 0x4C00;
inline constexpr int kGoalkeeper = 0;

inline constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0;
inline constexpr uint64_t kAnalysisHeadings = 0x228D4;     // of an attack towards -x, then towards +x
inline constexpr uint64_t kAnalysisDistances = 0x22E4C, kDistancesBytes = 200;  // a Ranking for each man: squared distances to him
inline constexpr uint64_t kAnalysisBearings = 0x23F7C, kBearingsBytes = 0x58;   // from each man to all
inline constexpr uint64_t kAnalysisNearest = 0x2470C;      // a Ranking: squared distances to the ball
inline constexpr uint64_t kAnalysisWayToHim = 0x247D4;     // INF: the direction of each man from the ball
inline constexpr uint64_t kAnalysisBall = 0x2482C, kAnalysisPassedTo = 0x2483C;
inline constexpr uint64_t kAnalysisSoonest = 0x24840;      // a Ranking: ticks until he can be at the ball
inline constexpr uint64_t kAnalysisManOnTheBall = 0x2601C;

inline constexpr uint32_t kTeamSize = 11, kPlayers = 2 * kTeamSize;
inline bool IsPlayer(uint32_t number) { return number < kPlayers; }
inline int SideOf(uint32_t player) { return player >= kTeamSize && player < kPlayers; }

// Both sides' men, each side in the order of the value.
struct Ranking {
  struct Man {
    uint32_t number;
    float value;
  };
  Man men[2][kTeamSize];
  uint8_t unknown_B0[2];
  uint8_t place[kPlayers];  // where a player stands in his side's

  uint32_t First(int side) const { return men[side][0].number; }
  float Of(uint32_t player) const { return men[SideOf(player)][place[player]].value; }
};
static_assert(offsetof(Ranking, place) == 0xB2);

struct Event {
  enum Kind : int32_t { kPass1 = 1, kPass2 = 2, kPass3 = 3, kShot = 5, kKind13 = 13, kPass16 = 16 };
  Kind kind;
  uint64_t who;  // side and place in it
  uint32_t unknown_0C, tick;
  uint8_t unknown_14[8];
  int32_t unknown_1C;
  uint8_t unknown_20[0x2D - 0x20], unknown_2D, unknown_2E[0x40 - 0x2E];
  int32_t unknown_40;

  bool IsPass() const { return kind == kPass1 || kind == kPass2 || kind == kPass3 || kind == kPass16; }
} __attribute__((packed));
static_assert(offsetof(Event, who) == 0x04 && offsetof(Event, tick) == 0x10 && offsetof(Event, unknown_1C) == 0x1C && offsetof(Event, unknown_40) == 0x40);

// What a man's body does.
struct Doing {
  uint8_t unknown_00;
  int8_t action;
  uint8_t unknown_02[6];
  uint32_t flags;
  uint8_t unknown_0C[0x1A - 0x0C];
  uint16_t frame, contact_frame;
  uint8_t unknown_1E[0x34 - 0x1E];
  uint16_t unknown_34;
  uint8_t unknown_36[6];
  int8_t unknown_3C;
  uint8_t unknown_3D[3];
  int8_t unknown_40;

  bool TouchIsDone() const { return flags >> 22 & 1; }  // INF, these two bits
  bool KickIsDone() const { return flags >> 9 & 1; }
};
static_assert(offsetof(Doing, frame) == 0x1A && offsetof(Doing, unknown_34) == 0x34 && offsetof(Doing, unknown_3C) == 0x3C && offsetof(Doing, unknown_40) == 0x40);

struct Motion {
  uint8_t unknown_000[4], unknown_004, unknown_005[0x554 - 5];
  float facing;
  uint8_t unknown_558[4];
  Vec3 at;
  uint8_t unknown_568[0x574 - 0x568];
  Vec3 moves;  // metres a tick
  uint8_t unknown_580[0x5D0 - 0x580];
  int32_t order;
};
static_assert(offsetof(Motion, facing) == 0x554 && offsetof(Motion, at) == 0x55C && offsetof(Motion, moves) == 0x574 && offsetof(Motion, order) == 0x5D0);

// The ball: now, and one place a tick from here on.
struct Ball {
  uint8_t unknown_0000[4];
  float unknown_0004;          // INF: its height
  uint8_t unknown_0008[0x10];
  float unknown_0018;          // INF: the height it was played from
  uint8_t unknown_001C[0x80 - 0x1C], unknown_0080, unknown_0081[7];
  struct Place {
    Vec3 at;
    uint8_t unknown_0C[0x28 - 0x0C];
  } track[250];
  uint8_t unknown_2798[0x2944 - 0x2798];
  float heading;
  Vec3 moves;                  // metres a second

  const Vec3& In(int ticks) const { return track[unsigned(ticks) < std::size(track) ? ticks : int(std::size(track)) - 1].at; }
};
static_assert(offsetof(Ball, unknown_0018) == 0x18 && offsetof(Ball, unknown_0080) == 0x80 && offsetof(Ball, track) == 0x88 && offsetof(Ball, heading) == 0x2944 && offsetof(Ball, moves) == 0x2948);

inline uint64_t AddressOf(const auto& v) { return reinterpret_cast<uint64_t>(&v); }
inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline uint64_t Match() { return At<uint64_t>(Main() + kMainMatch); }
inline const Ball& TheBall() { return At<Ball>(At<uint64_t>(Main() + kMainBall)); }
inline uint64_t TeamOf(PesState& s, int side) { return Call<uint64_t>(s, pes_fn_140A48A30, Main(), side); }
inline const Motion& MotionOf(PesState& s, uint32_t player) { return At<Motion>(Call<uint64_t>(s, pes_fn_140A48A10, Main(), player)); }
inline const Doing& DoingOf(PesState& s, uint32_t player) { return At<Doing>(Call<uint64_t>(s, pes_fn_140A48910, Main(), player)); }
inline uint64_t InfoOf(PesState& s, uint32_t player) { return Call<uint64_t>(s, pes_fn_140A489F0, Main(), player); }
inline const Event& EventBack(PesState& s, uint64_t teams, int how_far) { return At<Event>(Call<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(teams + kTeamsEvents), how_far)); }
inline uint32_t PlayerOf(PesState& s, uint64_t teams, const Event& event) { return Call<uint32_t>(s, pes_fn_140A62EA0, teams, uint64_t(event.who)); }

}  // namespace pes::touch
