// The foul PES's judge keeps until he whistles, as it lies in his memory. Whoever finds one writes it here: a contact, a dive.
#pragma once
#include <cstddef>
#include <cstdint>

#include "pes_call.hpp"

void pes_fn_140A81860(PesState& s);
void pes_fn_1405B8A00(PesState& s);
void pes_fn_140A81AC0(PesState& s);
void pes_fn_14043B870(PesState& s);
void pes_fn_14050CD70(PesState& s);
void pes_fn_141E532E0(PesState& s);

namespace pes {

struct Position {
  float x = 0, y = 0, z = 0;  // metres
};

struct PendingFoul {
  int32_t fouler, victim;          // 255: nobody
  int32_t foulers_pad, victims_pad;  // 24: none
  int32_t restart;
  int32_t kind;
  int32_t level;
  uint8_t points;
  uint8_t unused_1D[3];
  Position spot;
  uint32_t frame;
  uint32_t moment;  // of the replay: which of PES's kept ones
  uint8_t on_a_diver;
  uint8_t unused_35[3];
  float offside_line;        // INF: its x when he was found beyond it
  int32_t offside_degree;  // 4: no offside
  uint8_t warned_before;
  uint8_t contact_kind;  // a contact's: slide, tackle and so on
};
static_assert(offsetof(PendingFoul, spot) == 0x20 && offsetof(PendingFoul, on_a_diver) == 0x34 && offsetof(PendingFoul, contact_kind) == 0x41);

inline constexpr int kFreeKick = 5, kPenalty = 6, kNoOffside = 4;
inline constexpr int kOffsideFoul = 1, kDirectFoul = 2, kSimulation = 3;

// Of an offside: it happened when the ball was played, not when it is judged.
struct WhenOffside {
  uint32_t frame;
  uint64_t moment;  // what PES kept of it for the replay
  float line;
  int degree;
};
// What makes a foul: the rest is known to the judge.
struct NewFoul {
  int fouler, victim, restart, kind, level;
  uint8_t points = 0;
  Position spot;
  bool on_a_diver = false, warned_before = false;
  uint8_t contact_kind = 0;
  const WhenOffside* offside = nullptr;
};

inline uint64_t KeptMoments(uint64_t judge) { return At<uint64_t>(judge + 0x3C0) + 0x148; }  // in the match's record

// Hands the match as it stands to the keeper of the replay's moments. PES takes it on its stack: bytes it never sets go into the replay's memory with it.
inline uint32_t KeepThisMoment(PesState& s, uint64_t judge, void (*keep)(PesState&)) {
  constexpr uint64_t kTeams = 0x3B8, kMomentBytes = 0x3F0;
  constexpr int kRsp = 4;
  const uint64_t rsp = s.gpr[kRsp], taken = s.gpr[kRsp] = (rsp - kMomentBytes) & ~uint64_t{15};
  Call(s, pes_fn_140A81860, taken);
  Call(s, pes_fn_1405B8A00, taken, At<uint64_t>(At<uint64_t>(judge + kTeams)));
  const uint32_t moment = Call<uint32_t>(s, keep, KeptMoments(judge), taken);
  s.gpr[kRsp] = rsp;
  return moment;
}

inline void KeepFoul(PesState& s, uint64_t judge, const NewFoul& f) {
  constexpr uint64_t kMain = 0x1436F3DC8, kMainPads = 0x180, kMainMatch = 0x270, kMatchFrame = 0x1198;
  constexpr uint64_t kIsPending = 0x08, kHold = 0x10, kFoul = 0x14;
  const uint64_t main = At<uint64_t>(kMain), pads = At<uint64_t>(main + kMainPads);
  const uint32_t moment = f.offside ? Call<uint32_t>(s, pes_fn_140A81AC0, KeptMoments(judge), f.offside->moment) : KeepThisMoment(s, judge, pes_fn_140A81AC0);
  PendingFoul& kept = At<PendingFoul>(judge + kFoul);
  kept.fouler = f.fouler, kept.victim = f.victim;
  kept.foulers_pad = Call<int32_t>(s, pes_fn_14043B870, pads, f.fouler), kept.victims_pad = Call<int32_t>(s, pes_fn_14043B870, pads, f.victim);
  kept.restart = f.restart, kept.kind = f.kind, kept.level = f.level, kept.points = f.points;
  kept.spot = f.spot;
  kept.frame = f.offside ? f.offside->frame : At<uint32_t>(At<uint64_t>(main + kMainMatch) + kMatchFrame), kept.moment = moment;
  kept.on_a_diver = f.on_a_diver;
  kept.offside_line = f.offside ? f.offside->line : 0, kept.offside_degree = f.offside ? f.offside->degree : kNoOffside;
  kept.warned_before = f.warned_before, kept.contact_kind = f.contact_kind;
  // The whistle comes after 0.8 s, for an offside after half a second.
  At<uint32_t>(judge + kHold) = f.offside ? Call<uint32_t>(s, pes_fn_141E532E0) / 2 : Call<uint16_t>(s, pes_fn_14050CD70);
  At<uint8_t>(judge + kIsPending) = 1;
}

// The penalty mark of the half a point lies in.
inline Position PenaltyMark(uint64_t field, float x) {
  constexpr uint64_t kFieldPenaltyMark = 0x20;
  return {At<float>(field + kFieldPenaltyMark) * (x >= 0 ? 1.0f : -1.0f), 0, 0};
}

}  // namespace pes
