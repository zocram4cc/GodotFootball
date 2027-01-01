// Between PES's match and safe_pass.hpp: the thought of a safe pass (0x14212B520).
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../angles.hpp"
#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "safe_pass.hpp"

#define PES_FUNCTIONS(X) X(140A71260) X(140A714A0) X(14063DE20) X(142126B70) X(142128490) X(142128C10) X(142124950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_safe_pass;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0xF8;                    // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kBearing = 0x60, kPlace = 0x70;  // where on it PES keeps what it lends to its callee
constexpr uint64_t kViewInDanger = 0x31C1, kViewRuledOut = 0x31C0, kThoughtLaneIsLookedAt = 0x3D;

class Safe : Man {
 public:
  Safe(PesState& s, uint64_t thought, Answer& answer, uint64_t t, uint64_t stack)
      : Man(s, At<Thought>(t)), answer_(answer), t_(t), stack_(stack), lane_is_looked_at_(At<uint8_t>(thought + kThoughtLaneIsLookedAt)) {}

  bool IsInDanger() const { return At<uint8_t>(view_ + kViewInDanger) != 0; }
  bool IsSafePassRuledOut() const { return At<uint8_t>(view_ + kViewRuledOut) != 0; }  // OPEN what sets it
  uint32_t OpponentsInRing(int ring) const { return PressureOnTheCarrier(view_).within[ring]; }
  bool FacesMoreThanFromHisCourse(float degrees) const { return pes::AngleBetween(plans_.course, senses_.facing) > degrees; }

  // From him to the goal, as far as it is.
  bool TheWayToTheGoalIsFree(const Numbers& n) {
    constexpr float kBack = 180;
    const uint32_t me = Me();
    const float from_goal = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A71260, analysis_, Way()) + sizeof(float) * me);
    const float to_goal = pes::Wrapped(pes::Wrapped(from_goal + kBack));
    constexpr uint64_t kPlaceOf = 0xB2, kSquaredDistances = 0x04;
    const uint64_t by_distance = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, analysis_, Way());  // the men by their distance to the goal
    float squared = 0;
    if (IsPlayer(me)) {
      const uint32_t place = At<uint8_t>(by_distance + kPlaceOf + me) + (me >= uint32_t(kTeamSize) ? kTeamSize : 0);
      squared = At<float>(by_distance + 8 * place + kSquaredDistances);
    }
    At<float>(stack_ + kBearing) = to_goal;
    At<Vec3>(stack_ + kPlace) = Place(me);

    // PES holds these two in registers its callee saves on the stack, where a later one may read what it left unset.
    uint64_t preserved[2][2];
    std::memcpy(preserved[0], s_.xmm[6], sizeof(preserved[0]));
    std::memcpy(preserved[1], s_.xmm[8], sizeof(preserved[1]));
    s_.xmm[6][0] = std::bit_cast<uint32_t>(to_goal), s_.xmm[6][1] = 0;
    s_.xmm[8][0] = std::bit_cast<uint32_t>(squared), s_.xmm[8][1] = 0;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    const bool free = CallFromPesFrame<bool>(s_, pes_fn_14063DE20, teams_, me, stack_ + kPlace, stack_ + kBearing, std::sqrt(squared),
                                             n.lane_angle_deg, n.lane_width_m, 0, 0, 0, kNobodyLeftOut);
    std::memcpy(s_.xmm[6], preserved[0], sizeof(preserved[0]));
    std::memcpy(s_.xmm[8], preserved[1], sizeof(preserved[1]));
    return free;
  }

  // The mate PES would pass to, and the one it would send the ball on to when he is pressed (both INF: translated code picks them).
  uint32_t MateToPassTo() { return CallFromPesFrame<uint32_t>(s_, pes_fn_142126B70, t_, 1, 1, lane_is_looked_at_); }
  uint32_t MateToSendAway() { return CallFromPesFrame<uint32_t>(s_, pes_fn_142128490, t_, lane_is_looked_at_); }
  static bool IsAMate(uint32_t player) { return IsPlayer(player); }

  void PassIntoSpace(uint32_t mate) {
    Pass(mate, kThrough);
    answer_.into_space = 1;
  }
  void PassToFeet(uint32_t mate) {
    Pass(mate, kToFeet);
    if (CallFromPesFrame<bool>(s_, pes_fn_142128C10, t_, mate) && CallFromPesFrame<bool>(s_, pes_fn_142124950, t_, mate)) answer_.one_two = 1;
  }

 private:
  void Pass(uint32_t mate, How how) {
    answer_.act = kPass, answer_.receiver = int32_t(mate), answer_.how = how;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    std::memset(answer_.unknown_13, 0, 3);
  }

  Answer& answer_;
  const uint64_t t_, stack_;
  const uint8_t lane_is_looked_at_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfPlayingItSafe(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Safe he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), s.gpr[R8], entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  ThinkOfASafePass(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212B520, ThinkOfPlayingItSafe, {s.gpr[RDX], sizeof(Answer)})
