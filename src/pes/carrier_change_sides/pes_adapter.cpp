// Between PES's match and change_sides.hpp: the thought of switching the play (0x14212B8B0).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "change_sides.hpp"

#define PES_FUNCTIONS(X) X(142118C90) X(1404583B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x38;  // PES's stack below its caller's: what it calls runs there
constexpr int kSideChange = 7;

class Switching {
 public:
  Switching(PesState& s, Answer& answer, const Thought& t) : s_(s), answer_(answer), t_(t) {}

  bool PlansASideChange() const { return t_.plans->chosen == kSideChange; }
  bool HasTheBall() const { return t_.senses->has_the_ball != 0; }
  bool AimsAtAMan() {
    target_ = uint32_t(t_.plans->aims_at);
    if (!IsPlayer(target_)) return false;
    pass_ = CallFromPesFrame<uint64_t>(s_, pes_fn_142118C90, t_.view + kViewPasses, target_ % kTeamSize);  // the pass to his feet
    return true;
  }
  float PassDistance() const { return At<PassTo>(pass_).distance; }
  bool FacesMoreThanFromThePass(float degrees) {
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, AddressOf(t_.senses->facing), AddressOf(At<PassTo>(pass_).direction)) > degrees;
  }
  void PassHighToHim() {
    answer_.act = kPass, answer_.receiver = int32_t(target_), answer_.how = kHigh;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    std::memset(answer_.unknown_13, 0, 3);
  }

 private:
  PesState& s_;
  Answer& answer_;
  const Thought& t_;
  uint32_t target_ = 0;
  uint64_t pass_ = 0;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfASideChange(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Switching he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_change_sides::ThinkOfSwitchingThePlay(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14212B8B0, ThinkOfASideChange, {s.gpr[RDX], sizeof(Answer)})
