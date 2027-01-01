// Between PES's match and choice.hpp: 0x14212C0F0 (the thought's object, what he knows) and 0x14212CB30 (the object, room for the
// answer, what he knows).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "choice.hpp"

#define PES_FUNCTIONS(X) \
  X(140A3E190) X(140A48910) X(140A489F0) X(140A48A10) X(140A48A30) X(140A4DCC0) X(140A60300) X(140A62FE0) X(140A6E300) X(140A6E320) \
  X(140A6E5E0) X(141052E30) X(141B92460) X(141E532E0) X(142119DF0) X(14212C2C0) X(14212C670) X(14212CC20) X(14212D180)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::feint_choice;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kMatchFrame = 0x1198, kSelfAimed = 0x40, kSelfAimedAt = 0x5C, kSelfSize = 0x64;
constexpr uint64_t kClipMotion = 0x01, kActionKind = 0x14, kMotionState = 0x5D0, kSensesAsks = 0x6C, kPlanForbids = 0xA0;

class Looker {
 public:
  Looker(PesState& s, uint64_t depth, uint64_t self, uint64_t t_at)
      : s_(s), entry_(s.gpr[RSP]), frame_(entry_ - depth), self_(self), t_at_(t_at), t_(At<Thought>(t_at)), player_(uint32_t(t_.he->player)) {
    s_.gpr[RSP] = frame_;
  }
  ~Looker() { s_.gpr[RSP] = entry_; }

 protected:
  uint32_t Side() const { return player_ >= kTeamSize && player_ < kPlayers; }
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t entry_, frame_, self_, t_at_;
  const Thought& t_;
  const uint32_t player_;
};

class Finder : public Looker {
 public:
  explicit Finder(PesState& s) : Looker(s, 0x58, s.gpr[RCX], s.gpr[RDX]) {}

  void LookHimUp() {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    action_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), player_);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), player_);
    Ask(pes_fn_140A48A30, Main(), Side());  // answer unused
    event_ = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(t_.teams + kTeamsBallEvents), 0);
    since_ = At<uint32_t>(match + kMatchFrame) - At<uint32_t>(self_ + kSelfAimedAt);
  }
  bool HasAnAimedMove() { return Ask<bool>(pes_fn_142119DF0, self_ + kSelfAimed) && At<int32_t>(self_ + kSelfAimed) == kNumbers.move_act; }
  uint32_t TicksPerSecond() { return Ask<uint32_t>(pes_fn_141E532E0); }
  uint32_t TicksSinceItWasAimed() const { return since_; }
  int Motion() const { return At<int32_t>(motion_ + kMotionState); }
  int Clip() const { return At<int8_t>(clip_ + kClipMotion); }
  bool ClipForbids() { return Ask<bool>(pes_fn_140A6E300, ClipArgument()); }
  bool ThePlanForbids() const {
    const uint64_t plans = AddressOf(*t_.plans);
    return plans && At<int32_t>(plans + kPlanForbids) != 0;
  }
  bool ClipAsksForAnEvent() { return Ask<bool>(pes_fn_140A6E5E0, ClipArgument()); }
  bool HasTheEvent() {
    if (!At<uint8_t>(AddressOf(*t_.senses) + kSensesAsks)) return false;
    At<uint64_t>(frame_ + 0x60) = Ask<uint64_t>(pes_fn_140A62FE0, t_.teams, player_);
    return Ask<bool>(pes_fn_140A60300, event_ + 4, frame_ + 0x60) && At<int32_t>(event_) == kNumbers.event_asked_for;
  }
  int Level() { return Ask<int32_t>(pes_fn_141B92460, kNumbers.level_index); }
  bool ActionForbids() { return Ask<bool>(pes_fn_140A6E320, At<uint32_t>(action_ + kActionKind)); }
  bool ClipForbidsAsAnAction() { return Ask<bool>(pes_fn_140A6E320, ClipArgument()); }
  float NearestOpponent() { return Ask<float>(pes_fn_140A4DCC0, t_.teams, Side() ^ 1, player_); }

 private:
  uint64_t ClipArgument() const { return uint64_t(int64_t(At<int8_t>(clip_ + kClipMotion))); }
  uint64_t motion_ = 0, action_ = 0, clip_ = 0, event_ = 0;
  uint32_t since_ = 0;
};

class Builder : public Looker {
 public:
  explicit Builder(PesState& s) : Looker(s, 0x28, s.gpr[RCX], s.gpr[R8]), answer_(s.gpr[RDX]) {}

  void LookUpHisSide() { Ask(pes_fn_140A48A30, Main(), Side()); }  // answer unused
  int AttackState() { return Ask<int32_t>(pes_fn_141052E30, t_.attack); }
  bool FirstWay() { return Ask<bool>(pes_fn_14212C2C0, self_, answer_, t_at_); }
  bool SecondWay() { return Ask<bool>(pes_fn_14212D180, self_, answer_, t_at_); }
  bool ThirdWay() { return Ask<bool>(pes_fn_14212C670, self_, answer_, t_at_); }
  bool FourthWay() { return Ask<bool>(pes_fn_14212CC20, self_, answer_, t_at_); }

 private:
  const uint64_t answer_;
};

void FindsReplaced(PesState& s) {
  bool found;
  {
    Finder he(s);
    found = FindsAFeint(he);
  }
  s.gpr[RAX] = found;
}
void BuildsReplaced(PesState& s) {
  bool built;
  {
    Builder he(s);
    built = BuildsAFeint(he);
  }
  s.gpr[RAX] = built;
}

}  // namespace

PES_REPLACE_ANSWERS(14212C0F0, FindsReplaced, 1)
PES_REPLACE_ANSWERS(14212CB30, BuildsReplaced, 1, {s.gpr[RCX], kSelfSize}, {s.gpr[RDX], sizeof(Answer)})
