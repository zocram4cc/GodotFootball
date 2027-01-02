// The thought of a pass to a mate in front of the goal (0x14212ABA0) and to whom (0x1421265C0), written by hand.
#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A71260) X(140A489F0) X(14124DAD0) X(14063E960)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_in_front;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

class InFront : Man {
 public:
  InFront(PesState& s, const Thought& t) : Man(s, t) {}

  void Think(Answer& answer) {
    if (goal_.IsInFront() || HasAWayToTheGoal()) return;
    const uint32_t mate = Best();
    if (mate != kNobody) answer.act = kPass, answer.receiver = int32_t(mate), answer.how = kToFeet;
  }

  uint32_t Best() {
    const float turn = TurnAllowed();
    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      if (Mate(nth) == Me() || passes_.mate[nth] != kCanGetIt || !IsGood(nth, turn)) continue;
      if (best == kNobody || passes_.to_feet[nth].room > passes_.to_feet[Nth(best)].room) best = Mate(nth);
    }
    return best;
  }

 private:
  static constexpr const Numbers& n_ = kPes;

  bool HasAWayToTheGoal() {
    constexpr float kHalfTurn = 180;
    const auto& n = n_.way_to_goal;
    const float from_goal = At<float>(Call<uint64_t>(s_, pes_fn_140A71260, analysis_, Way()) + sizeof(float) * Me());  // to every man
    return IsFree(Me(), Place(Me()), pes::Wrapped(from_goal + kHalfTurn), n.length, n.angle, n.width, 0);
  }

  bool HasLowPass() {
    constexpr int kOneTouchPass = 12;
    constexpr uint64_t kLowPass = 0x1B;
    const uint64_t gifts = Call<uint64_t>(s_, pes_fn_14124DAD0, Call<uint64_t>(s_, pes_fn_140A489F0, Main(), Me()));
    const int adds = Call<bool>(s_, pes_fn_14063E960, teams_, Me(), kOneTouchPass) ? n_.one_touch_pass_adds : 0;
    return uint8_t(At<uint8_t>(gifts + kLowPass) + adds) > n_.low_pass;
  }

  float TurnAllowed() {
    if (!senses_.has_the_ball) return HasLowPass() ? n_.turned_first_time : n_.turned;
    constexpr uint64_t kNearest = 0x2128, kCount = 0x21D8, kOfASide = 0x58;
    const int others = SideOf(Me()) ^ 1;
    return At<uint8_t>(view_ + kCount + others) && At<float>(view_ + kNearest + kOfASide * others + 4) > n_.alone_squared ? n_.turned_alone : n_.turned;
  }

  bool IsGood(int nth, float turn) {
    const PassTo& pass = passes_.to_feet[nth];
    if (passes_.into_space[nth].difficulty > n_.difficulty) return false;
    if (!(pass.distance < n_.any_way) && pass.from_his_facing >= turn) return false;
    if (!(pass.distance > n_.farther_than) || !(pass.distance < n_.nearer_than)) return false;
    if (pass.openness < n_.openness || (pass.openness == n_.openness && pass.distance >= n_.open_enough_within)) return false;
    const Goal seen = GoalSeenBy(Mate(nth), TicksIn(n_.ahead_s));
    return seen.IsInFront() && seen.distance < n_.goal_within && PressureOn(view_, nth).room != 0;
  }
};

// (PES's thought of it, room for the answer, what he knows)
void ThinkOfAMateInFront(PesState& s) {
  Answer& answer = At<Answer>(s.gpr[RDX]);
  InFront(s, At<Thought>(s.gpr[R8])).Think(answer);
}
// (the same thought, what he knows, not read): the mate's number, 255 for nobody
void MateInFront(PesState& s) { s.gpr[RAX] = InFront(s, At<Thought>(s.gpr[RDX])).Best(); }

}  // namespace

PES_REPLACE(14212ABA0, ThinkOfAMateInFront, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE_ANSWERS(1421265C0, MateInFront, 4)
