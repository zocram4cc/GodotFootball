// Between PES's match and keeper_short.hpp: the goalkeeper's thought of a short pass (0x1421333F0).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "keeper_short.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A48A10) X(140A48A30) X(14069A3E0) X(141E532E0) X(142132660)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kSensesTicksWithBall = 0x0C, kThoughtMate = 0x40;
constexpr uint32_t kNote = 0x22;

class Keeper {
 public:
  Keeper(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at)
      : s_(s), thought_(thought), answer_(answer), t_(t), t_at_(t_at), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers) {}

  void NoteTheThought() {
    CallFromPesFrame(s_, pes_fn_141E5D4C0, t_.unknown_10, kNote);  // OPEN what it notes
    CallFromPesFrame(s_, pes_fn_140A48A10, Main(), me_);           // PES asks for both and uses neither
    CallFromPesFrame(s_, pes_fn_140A48A30, Main(), side_);
  }
  int Room() {
    return At<Pressed>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, t_.view + kViewPressure, uint32_t(0xFF))).room;
  }
  bool HasHeldTheBallASecond() {
    if (t_.senses->has_the_ball == 0) return false;
    const uint32_t ticks = At<uint32_t>(AddressOf(*t_.senses) + kSensesTicksWithBall);
    return !(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) > ticks);
  }
  bool FindsAMate() {
    const uint32_t mate = CallFromPesFrame<uint32_t>(s_, pes_fn_142132660, t_at_, 0);
    At<uint32_t>(thought_ + kThoughtMate) = mate;
    return IsPlayer(mate);
  }
  void PassToHim() { answer_.act = kPass, answer_.receiver = At<int32_t>(thought_ + kThoughtMate), answer_.how = kToFeet; }

 private:
  PesState& s_;
  const uint64_t thought_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
  const uint32_t me_, side_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfPlayingShort(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_keeper_short::ThinkOfAShortPass(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1421333F0, ThinkOfPlayingShort, {s.gpr[RCX] + kThoughtMate, 4}, {s.gpr[RDX], sizeof(Answer)})
