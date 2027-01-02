// Between PES's match and keeper_carry.hpp: the goalkeeper's thought of carrying the ball out (0x142132E20).
#include <cstdint>
#include <cstring>

#include "../angles.hpp"

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "keeper_carry.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A48A30) X(140A48A10) X(140A714C0) X(1421334D0) X(140A4DDC0) X(140A8F7C0) X(141E532E0) X(140A4F720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
using pes::carrier_keeper_carry::Numbers;

constexpr uint64_t kFrame = 0xE8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kSpot = 0x30, kBearingAbove = 0x18;
constexpr uint64_t kTeamHeading = 0x250, kThoughtWays = 0x40, kRankByPlace = 0xB2, kSquaredFromGoal = 0x04;
constexpr uint64_t kWeighs = 0x142132000;  // the function of PES's that ranks the ways
constexpr uint32_t kNote = 0x22;
constexpr int kCarrying = 3, kCarry4 = 4;  // carrier_dribble's answer and move

struct Way {
  float bearing, value;
};

class Keeper {
 public:
  Keeper(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t entry)
      : s_(s), thought_(thought), answer_(answer), t_(t), entry_(entry), me_(uint32_t(t.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers) {}

  void NoteTheThought() {
    CallFromPesFrame(s_, pes_fn_141E5D4C0, t_.unknown_10, kNote);  // OPEN what it notes
    analysis_ = At<uint64_t>(t_.teams + kTeamsAnalysis);
    field_ = At<uint64_t>(Main() + kMainField);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), me_);
  }
  bool IsDeepEnough(const Numbers& n) const {
    return !(t_.he->forward * At<Vec3>(motion_ + kMotionPosition).x > n.beyond_the_box_line_m - At<float>(field_ + kFieldBoxLine));
  }
  bool IsNearEnoughHisGoal(const Numbers& n) {
    const uint64_t list = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714C0, analysis_, uint8_t(int(t_.he->forward)));
    if (me_ > 21) return true;  // as PES: one who is no player counts as near enough
    const uint32_t place = At<uint8_t>(list + kRankByPlace + me_) + (me_ >= uint32_t(kTeamSize) ? kTeamSize : 0);
    return !(At<float>(list + 8 * place + kSquaredFromGoal) > n.from_goal_at_most_m * n.from_goal_at_most_m);
  }
  void RankTheWays() { CallFromPesFrame(s_, pes_fn_1421334D0, thought_, At<float>(team_ + kTeamHeading), kWeighs); }
  float RankValue(int way) const { return WayAt(way).value; }
  float Bearing(int way) const { return WayAt(way).bearing; }
  bool HasRoomThatWay(int way, const Numbers& n) {
    return !(n.room_least_m > CallFromPesFrame<float>(s_, pes_fn_140A4DDC0, t_.teams, AddressOf(t_.senses->ball), Bearing(way)));
  }
  void StepThatWay(int way, const Numbers& n) {
    At<Vec3>(Stack() + kSpot) = t_.senses->ball;
    At<float>(entry_ + kBearingAbove) = pes::Wrapped(Bearing(way));
    CallFromPesFrame(s_, pes_fn_140A8F7C0, Stack() + kSpot, entry_ + kBearingAbove, n.step_m);
  }
  int OpponentsAtTheSpot(const Numbers& n) { return AtTheSpot(side_ < 2 ? side_ ^ 1 : 0, n); }
  int MatesAtTheSpot(const Numbers& n) { return AtTheSpot(side_, n); }
  void Carry(float bearing) {
    answer_.act = kCarrying, answer_.receiver = kCarry4;
    std::memcpy(&answer_.how, &bearing, sizeof(bearing));  // a carry keeps its direction where a pass keeps how
  }

 private:
  const Way& WayAt(int way) const { return At<Way>(thought_ + kThoughtWays + way * sizeof(Way)); }
  int AtTheSpot(uint32_t side, const Numbers& n) {
    const uint32_t ticks = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0);
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A4F720, t_.teams, Stack() + kSpot, side, n.opponents_within_m, uint32_t(uint8_t(ticks)), 0);
  }
  uint64_t Stack() const { return entry_ - kFrame; }

  PesState& s_;
  const uint64_t thought_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t entry_;
  const uint32_t me_, side_;
  uint64_t analysis_ = 0, field_ = 0, team_ = 0, motion_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfComingOut(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), entry);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_keeper_carry::ThinkOfCarryingItOut(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142132E20, ThinkOfComingOut, {s.gpr[RCX] + kThoughtWays, 32 * sizeof(Way)}, {s.gpr[RDX], sizeof(Answer)})
