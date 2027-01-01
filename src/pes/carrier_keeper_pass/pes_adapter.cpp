// Between PES's match and keeper_pass.hpp: the goalkeeper's thought of a long pass (0x142133120).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "keeper_pass.hpp"

#define PES_FUNCTIONS(X) X(141E5D4C0) X(140A48A30) X(140A48A10) X(140A48910) X(141E532E0) X(142132020)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
using pes::carrier_keeper_pass::Numbers;

constexpr uint64_t kFrame = 0x78;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kAnalysisNearestOpponent = 0x22E4C, kEachMan = 0xC8, kEachSide = 0x58;
constexpr uint64_t kSensesTicksWithBall = 0x0C, kSensesMayPass = 0x73, kThoughtMate = 0x40;
constexpr uint32_t kNote = 0x22;

class Keeper {
 public:
  Keeper(PesState& s, uint64_t thought, Answer& answer, const Thought& t, uint64_t t_at)
      : s_(s), mate_(At<uint32_t>(thought + kThoughtMate)), answer_(answer), t_(t), t_at_(t_at), me_(uint32_t(t.he->player)),
        side_(me_ >= kTeamSize && me_ < kPlayers) {}

  void NoteTheThought() {
    CallFromPesFrame(s_, pes_fn_141E5D4C0, t_.unknown_10, kNote);  // OPEN what it notes
    analysis_ = At<uint64_t>(t_.teams + kTeamsAnalysis);
    CallFromPesFrame(s_, pes_fn_140A48A30, Main(), side_);
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), me_);
    CallFromPesFrame(s_, pes_fn_140A48910, Main(), me_);
  }
  bool IsUrgent(const Numbers& n) {
    const uint32_t other = side_ < 2 ? side_ ^ 1 : 0;
    const uint64_t list = analysis_ + kAnalysisNearestOpponent + (int32_t(me_) < kPlayers ? int64_t(int32_t(me_)) * int64_t(kEachMan) : 0);
    const uint32_t opponent = At<uint32_t>(list + (other < 2 ? other * kEachSide : 0));
    if (!IsPlayer(opponent)) return false;
    const uint64_t his = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), opponent);
    const Vec3 him = PlaceInAQuarterSecond(his), me = PlaceInAQuarterSecond(motion_);
    const float x = me.x - him.x, y = me.y - him.y, z = me.z - him.z;
    const bool near = n.opponent_near_m * n.opponent_near_m > (y * y + x * x) + z * z;
    const uint32_t ticks = At<uint32_t>(AddressOf(*t_.senses) + kSensesTicksWithBall);
    const bool held_long = uint32_t(int64_t(float(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0)) * n.held_urgent_s)) < ticks;
    return near || held_long;
  }
  bool HasAMateInMind() const { return IsPlayer(mate_); }
  bool HasHeldTheBallASecond() {  // longer than a second
    if (t_.senses->has_the_ball == 0) return false;
    const uint32_t ticks = At<uint32_t>(AddressOf(*t_.senses) + kSensesTicksWithBall);
    return !(uint32_t(int64_t(float(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0)))) >= ticks);
  }
  bool IsTimeToLook(const Numbers& n) {
    const bool may = At<uint8_t>(AddressOf(*t_.senses) + kSensesMayPass) != 0;  // OPEN
    const uint32_t ticks = At<uint32_t>(AddressOf(*t_.senses) + kSensesTicksWithBall);
    return uint32_t(int64_t(float(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0)) * n.searches_after_s)) < ticks || may;
  }
  bool FindsAMate(bool urgent) {
    const uint32_t mate = CallFromPesFrame<uint32_t>(s_, pes_fn_142132020, t_at_, uint32_t(urgent), 0);
    if (!IsPlayer(mate)) return false;
    mate_ = mate;
    return true;
  }
  void PassHigh() {
    CallFromPesFrame(s_, pes_fn_140A48A10, Main(), mate_);  // PES asks and does not use it
    answer_.act = kPass, answer_.receiver = int32_t(mate_), answer_.how = kHigh;
    answer_.unknown_11 = 1;
  }

 private:
  Vec3 PlaceInAQuarterSecond(uint64_t motion) {
    const float t = float(CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) >> 2);
    const Vec3 &at = At<Vec3>(motion + kMotionPosition), &v = At<Vec3>(motion + kMotionVelocity);
    return {t * v.x + at.x, t * v.y + at.y, t * v.z + at.z};
  }

  PesState& s_;
  uint32_t& mate_;
  Answer& answer_;
  const Thought& t_;
  const uint64_t t_at_;
  const uint32_t me_, side_;
  uint64_t analysis_ = 0, motion_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfPlayingLong(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]), s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_keeper_pass::ThinkOfALongPass(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142133120, ThinkOfPlayingLong, {s.gpr[RCX] + kThoughtMate, 4}, {s.gpr[RDX], sizeof(Answer)})
