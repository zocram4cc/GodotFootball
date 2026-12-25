// PES's match controller, which runs the match from the first kick-off to the end, and the match's record that everybody else reads: what the
// adapters of match_steps, match_periods and set_pieces share.
#pragma once
#include <cstddef>
#include <cstdint>

#include "match_periods/periods.hpp"
#include "match_steps/steps.hpp"
#include "match_steps/stoppages.hpp"
#include "pes_call.hpp"
#include "translated/pes_dispatch.hpp"

void pes_fn_140A489D0(PesState& s);
void pes_fn_140A3B370(PesState& s);
void pes_fn_140422F20(PesState& s);
void pes_fn_14042D400(PesState& s);
void pes_fn_141B4B560(PesState& s);
void pes_fn_141F9C3B0(PesState& s);
void pes_fn_1423E7FD0(PesState& s);

namespace pes::controller {

inline constexpr uint64_t kMatchMain = 0x1436F3DC8;
inline constexpr uint64_t kMainMatch = 0x270, kMainRules = 0x2C0, kMainDrill = 0x3B0, kMainTraining = 0x400;
inline constexpr uint64_t kOnlineSession = 0x1434A2D40;

inline uint64_t Main() { return At<uint64_t>(kMatchMain); }
inline uint64_t MatchRecord() { return At<uint64_t>(Main() + kMainMatch); }
inline uint64_t Rules() { return At<uint64_t>(Main() + kMainRules); }

using match_periods::Period;
enum class Play : int32_t { kRunning = 1, kStopped = 2, kAwaitsKick = 3 };

// The clock and what goes with it. The controller has its own (+0x2790) and copies it into the match's record (+0x1168) at the end of every frame.
struct Clock {
  Period period;
  Play play;
  float added;    // time added on, in 1/60 of a second of the match
  float stopped;  // time that ran while play was stopped, the same
  uint64_t checksum;
  uint32_t key, slot, packed[4];  // the time played, hidden from cheats (0x140A3C070 reads it, 0x140A3CBC0 writes it)
  struct Frames {
    int32_t all, running, unknown_08, awaiting_kick, stopped, taker_is_free;  // the last: he may kick, and does not
  } frames;
  uint8_t place_step;  // which man is put to his place (kPlacePlayers)
};
static_assert(offsetof(Clock, frames) == 0x30 && offsetof(Clock, place_step) == 0x48);

// The card kept back while the advantage is played: the judge has it, and the match's record.
struct KeptCard {
  int32_t fouler, victim, foulers_pad, victims_pad, card, frame;  // INF: card
};
inline constexpr int kNoPad = 24;

// The match's record.
inline constexpr uint64_t kMatchClock = 0x1168, kMatchFrame = 0x1198, kMatchPlaceStep = 0x11B0;
inline constexpr uint64_t kMatchStoppage = 0x1554, kMatchClips = 0x1690, kMatchKind = 0x1775, kMatchFastForward = 0x177F;
inline constexpr uint64_t kMatchHasKeptCard = 0x1789, kMatchKeptCard = 0x178C, kMatchCardKeptSince = 0x17A4;
inline constexpr uint64_t kMatchStartsPlaying = 0x175E, kMatchPlays = 0x1748;  // a byte for each of the 22
inline constexpr uint8_t kNoClip = 0x13;

// How play stopped (restart/pes_adapter.cpp writes it).
struct StoppageRecord {
  restart::Restart restart;
  int32_t side;
  restart::Spot spot, spot_again;
  match_steps::Reason reason;
  uint8_t unknown_24[0x10];
  int32_t foul_kind;
  uint8_t unknown_38[0x19], is_offside_goal;
};
static_assert(offsetof(StoppageRecord, reason) == 0x20 && offsetof(StoppageRecord, foul_kind) == 0x34 && offsetof(StoppageRecord, is_offside_goal) == 0x51);
inline constexpr int kOffside = 1;
inline constexpr int kTeamSize = 11, kPlayers = 2 * kTeamSize, kNobody = 255;

inline Clock& ClockOf(uint64_t match) { return At<Clock>(match + kMatchClock); }
inline StoppageRecord& StoppageOf(uint64_t match) { return At<StoppageRecord>(match + kMatchStoppage); }
inline match_steps::Stoppage Told(const StoppageRecord& r) {
  return {.reason = r.reason, .restart = r.restart, .is_offside = r.foul_kind == kOffside, .is_offside_goal = r.is_offside_goal != 0};
}

// The controller: the list of steps and the step that runs.
struct Steps {
  float hold_s;  // how long the step waits for its scene
  uint8_t unknown_86C[4], unknown_870, unknown_871[3];
  match_steps::Programme programme;
  match_steps::StepList list;
  uint8_t extra_frames, unknown_8F5[3];
  int32_t waited, unknown_8FC, frames;
  uint8_t has_stop_note;
};
static_assert(offsetof(Steps, list) == 0x10 && offsetof(Steps, extra_frames) == 0x8C && offsetof(Steps, frames) == 0x98 && offsetof(Steps, has_stop_note) == 0x9C);

inline constexpr uint64_t kSteps = 0x868, kClock = 0x2790, kJudge = 0x908;
inline constexpr uint64_t kNextStoppage = 0x49C0;  // the judge's word for the next one, a StoppageRecord
inline constexpr uint64_t kTeams = 0x17860;        // the address of the address of both teams
inline constexpr uint64_t kTakers = 0x4954, kAdvantageSignalled = 0x57F8;
inline constexpr uint64_t kPeriodBeganAt = kClock + 0x2F6C, kPlayersMayMove_INF = kClock + 0x2F70;
inline constexpr uint64_t kControllerBytes = 0x18000;

inline Steps& StepsOf(uint64_t controller) { return At<Steps>(controller + kSteps); }
inline Clock& OwnClock(uint64_t controller) { return At<Clock>(controller + kClock); }
inline StoppageRecord& NextStoppage(uint64_t controller) { return At<StoppageRecord>(controller + kNextStoppage); }
inline uint64_t TeamsOf(uint64_t controller) { return At<uint64_t>(At<uint64_t>(controller + kTeams)); }

// --- The other kinds of match that share the controller

inline uint64_t Drill() { return At<uint64_t>(Main() + kMainDrill); }
inline uint64_t Training() { return At<uint64_t>(Main() + kMainTraining); }  // INF: free training; the player chooses how many men take part
inline bool IsDrill(PesState& s) { return Drill() && Call<bool>(s, pes_fn_1423E7FD0, Drill()); }
inline bool IsTraining(PesState& s) { return Training() && Call<bool>(s, pes_fn_141F9C3B0, Training()); }

// --- Orders

// A function of one of PES's objects, by its place in the object's table.
template <typename Result = void, typename... Arguments>
Result CallOf(PesState& s, uint64_t object, uint64_t slot, Arguments... arguments) {
  return Call<Result>(s, pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(object) + slot)).fn, object, arguments...);
}

inline uint64_t Online() { return At<uint64_t>(kOnlineSession); }
inline bool IsOnline(PesState& s) {
  constexpr uint64_t kIsOnline = 0x88;
  return CallOf<bool>(s, Online(), kIsOnline);
}

// PES's message to all parts of the program. `messenger` is what every step gets from its caller; it may be missing.
inline void Tell(PesState& s, uint64_t messenger, uint32_t message) {
  constexpr uint64_t kAddressee = 8;
  if (messenger && At<uint64_t>(messenger + kAddressee))
    Call(s, pes_fn_141B4B560, At<uint64_t>(messenger + kAddressee), message, 0, 0, uint64_t{0}, uint64_t{0});
}

// The sign that an advantage is played goes on, or off. PES says both with the same words.
inline void TellOfAdvantage(PesState& s, uint64_t messenger) {
  constexpr uint32_t kAdvantage = 0x1050039;
  constexpr uint64_t kAddressee = 8, kSlot = 16;
  constexpr int kRsp = 4;
  constexpr int32_t kWord = 16;
  if (!messenger) return;
  s.gpr[kRsp] -= kSlot;  // the word lies on PES's stack
  At<int32_t>(s.gpr[kRsp]) = kWord;
  Call(s, pes_fn_141B4B560, At<uint64_t>(messenger + kAddressee), kAdvantage, 0, 0, s.gpr[kRsp], uint64_t{sizeof kWord});
  s.gpr[kRsp] += kSlot;
}

// The match's record itself, not the copy that everybody reads: held while it is written.
class WritableRecord {
 public:
  WritableRecord(PesState& s, uint64_t controller) : s_(s), holder_(controller + kHolder), at(Call<uint64_t>(s, pes_fn_140422F20, holder_)) {}
  ~WritableRecord() { Call(s_, pes_fn_14042D400, holder_); }
  WritableRecord(const WritableRecord&) = delete;

 private:
  static constexpr uint64_t kHolder = 0x17DC8;
  PesState& s_;
  uint64_t holder_;

 public:
  uint64_t at;
};

// --- The men

struct Man {
  uint8_t yellow_cards, red_card;  // INF
  uint8_t unknown_02[0x0A];
  int32_t injury;  // INF: 1 a knock, more: he has to come off
  uint8_t unknown_10[8];
  int32_t has_left;  // INF: 1 hurt, others for other reasons
  uint8_t unknown_1C[4];
  int32_t condition;
  float left_at;  // the period's clock
  Period left_in;
  uint8_t unknown_2C[4];
  uint64_t identity;
  uint8_t position, can_play[13];  // PES's 13 positions; 2 well, 1 somewhat, 0 not at all
  uint8_t unknown_46[0x29], form;  // 0 to 7; PES shows 1 to 8
  uint8_t unknown_70[8];
  uint64_t skills;             // one bit each (player_skills/skills.hpp)
  uint8_t unknown_80[0x0C], may_play, unknown_8D[0x2B];
  uint8_t rating[13], overall;  // in each position, and in his own
  uint8_t set_piece[6];         // how good he is at each (set_pieces/takers.hpp)
  uint8_t unknown_CC[0x54], unknown_120, unknown_121[7];
};
static_assert(offsetof(Man, condition) == 0x20 && offsetof(Man, identity) == 0x30 && offsetof(Man, form) == 0x6F && offsetof(Man, skills) == 0x78);
static_assert(offsetof(Man, may_play) == 0x8C && offsetof(Man, rating) == 0xB8 && offsetof(Man, unknown_120) == 0x120 && sizeof(Man) == 0x128);
inline constexpr int kHurt = 3;

struct Squad {
  static constexpr int kMen = 40;
  int32_t side;
  uint32_t order[kMen];  // the first eleven play
  uint8_t unknown_A4[4];
  Man man[kMen];
  int32_t men, places;  // INF: how many the squad has, and how many of them the match
  int NumberAt(int place) const { return uint32_t(place) < kMen ? int(order[place]) : kNobody; }
  const Man& ByNumber(uint32_t number) const { return man[number < kMen ? number : 0]; }
  const Man& At(int place) const { return ByNumber(place < kMen ? order[place] : 0); }
};
static_assert(offsetof(Squad, man) == 0xA8 && offsetof(Squad, places) == 0x2EEC);
inline const Squad& SquadOf(PesState& s, int side) { return At<Squad>(Call<uint64_t>(s, pes_fn_140A489D0, Main(), side)); }

inline bool Plays(int player) { return player >= 0 && player < kPlayers && At<uint8_t>(MatchRecord() + kMatchPlays + player); }

// The first man on the pitch of whom something is true, home side first.
template <typename Question>
int FirstOnThePitch(PesState& s, Question is_it) {
  for (int side = 0; side < 2; ++side) {
    const Squad& squad = SquadOf(s, side);
    for (int place = 0; place < kTeamSize; ++place) {
      const Man& man = squad.At(place);
      if (!is_it(man)) continue;
      const int player = Call<int32_t>(s, pes_fn_140A3B370, reinterpret_cast<uint64_t>(&squad), man.identity);
      if (Plays(player)) return player;
    }
  }
  return kNobody;
}
inline int HurtMan(PesState& s) {
  return FirstOnThePitch(s, [](const Man& man) { return man.condition == kHurt; });
}

}  // namespace pes::controller
