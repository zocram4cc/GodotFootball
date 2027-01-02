// Between PES's match and box_claim.hpp (0x14058C910).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "box_claim.hpp"

#define PES_FUNCTIONS(X) X(140584EA0) X(140A6CF70) X(140A92D40) X(140A48A30) X(140A71440) X(140A489F0) X(14124DAD0) X(140A6D400) X(1406B3C50) X(140581B70) \
  X(1405082A0) X(140583EB0) X(140508600) X(140A3E190) X(141E532E0) X(1405912D0) X(140584480)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;
using pes::box_claim::Ball;
using pes::box_claim::Numbers;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x348;
constexpr uint64_t kArg5 = 0x28, kArg6 = 0x30, kArg8 = 0x40, kArg10 = 0x50;  // above the return address
constexpr uint64_t kKeeperMe = 0x04, kKeeperAi = 0x38, kAiAnalysis = 0x18, kAiEvents = 0xE0, kTeamForward = 0x254;
constexpr uint64_t kAnalysisKeepers = 0x24840, kRankOfMan = 0xB2, kEventKind = 0x1C;
constexpr uint64_t kInfoFlightTicks = 0x1394, kInfoHasHighest = 0x1391, kInfoHasLowest = 0x1392, kCardReach = 0x31;
constexpr uint64_t kFieldBoxHalfWidth = 0x1C, kFieldGoalHalfWidth = 0x08;

class Keeper {
 public:
  Keeper(PesState& s, const Numbers& n, uint64_t entry)
      : s_(s), entry_(entry), out_(s.gpr[RCX]), asked_(s.gpr[RDX]), near_(s.gpr[R8]), steps_(s.gpr[R9]), now_(At<uint64_t>(entry + kArg5)),
        keeper_(At<uint64_t>(entry + kArg10)), n_(n) {}

  // PES's opening question may settle the whole thing; the answer is then its own.
  bool IsSettledAtOnce(bool& answer) {
    s_.wr(out_, 0xFFFFFFFF, 4);
    s_.wr(Settled(), 0, 1);
    const bool yes = Call<bool>(s_, pes_fn_140584EA0, out_, Settled(), now_, keeper_);
    answer = yes;
    return IsSettled();
  }

  void LooksAtHimself() {
    const uint32_t start = At<uint32_t>(now_);
    const uint64_t sim = At<uint64_t>(Main() + kMainBall);
    place_ = At<Vec3>(At<uint64_t>(entry_ + kArg6));
    sim_ = sim;
    const uint64_t first_ball = Call<uint64_t>(s_, pes_fn_140A6CF70, sim, start);
    TakesABearingOn(At<Ball>(first_ball).x, At<Ball>(first_ball).z);
    me_ = At<uint32_t>(keeper_ + kKeeperMe);
    ai_ = At<uint64_t>(keeper_ + kKeeperAi);
    const uint64_t analysis = At<uint64_t>(ai_ + kAiAnalysis);
    const uint8_t way = At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), SideOf(me_)) + kTeamForward);
    Call<uint64_t>(s_, pes_fn_140A71440, analysis, way);
    TakesABearingOn(way == 255 ? FieldAt(kFieldHalfLength) : -FieldAt(kFieldHalfLength), FieldAt(kFieldGoalHalfWidth));
    const uint64_t info = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), me_);
    const int32_t flight = At<int32_t>(info + kInfoFlightTicks) - 1;
    const uint64_t card = Call<uint64_t>(s_, pes_fn_14124DAD0, info);
    reach_ = float(At<uint8_t>(card + kCardReach)) / n_.reach_full;
    highest_ = n_.high_when_unlimited_m, lowest_ = n_.low_when_unlimited_m;
    if (flight > 0 && flight > At<int32_t>(now_)) {
      if (At<uint8_t>(info + kInfoHasHighest)) highest_ = Height(4);
      if (At<uint8_t>(info + kInfoHasLowest)) lowest_ = Height(2);
    }
    ranked_ = 0;
    if (me_ <= 21) {
      const uint64_t rank = At<uint8_t>(analysis + kAnalysisKeepers + kRankOfMan + me_) + (int32_t(me_) < kTeamSize ? 0 : kTeamSize);
      ranked_ = At<float>(analysis + kAnalysisKeepers + rank * 8 + 4);
    }
    Call(s_, pes_fn_1406B3C50, AddressOf(first_));
    Call(s_, pes_fn_140581B70, AddressOf(second_));
  }

  // PES works out the bearing from the place to a point at the start and for each tick it looks at, and drops every answer.
  void TakesABearingOn(float x, float z) {
    if (!(z == place_.z && x == place_.x)) Call<float>(s_, pes_fn_140A92D40, x - place_.x, z - place_.z);
  }

  int FirstStep() { return Call<uint8_t>(s_, pes_fn_1405082A0); }
  int32_t Steps() const { return At<int32_t>(steps_); }
  uint32_t Now() const { return At<uint32_t>(now_); }
  uint32_t& Tick() { return tick_; }
  const Ball* BallAt(uint32_t tick) {
    at_ = Call<uint64_t>(s_, pes_fn_140A6CF70, sim_, tick);
    return &At<Ball>(at_);
  }
  float BoxLine() const { return FieldAt(kFieldBoxLine); }
  float BoxHalfWidth() const { return FieldAt(kFieldBoxHalfWidth); }
  float HalfLength() const { return FieldAt(kFieldHalfLength); }
  float Highest() const { return highest_; }
  float Lowest() const { return lowest_; }
  float Height(int kind) { return Call<float>(s_, pes_fn_140A6D400, kind, reach_); }
  bool IsWorthALook(uint8_t& kind) {
    kind_ = 0;
    const bool worth = Call<bool>(s_, pes_fn_140583EB0, Settled(), out_, AddressOf(kind_), AddressOf(tick_), keeper_, AddressOf(place_),
                                  reach_, entry_ + kArg8);
    kind = kind_;
    return worth;
  }
  bool IsSettled() const { return At<uint8_t>(Settled()) != 0; }
  bool WasNear() const { return At<uint8_t>(near_) != 0; }
  void MarkNear() { s_.wr(near_, 1, 1); }
  bool IsNear(uint32_t tick) { return Call<bool>(s_, pes_fn_140508600, ai_, me_, tick); }
  int32_t LastEventKind() { return At<int32_t>(Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(ai_ + kAiEvents), 0) + kEventKind); }
  int32_t Found() const { return At<int32_t>(out_); }
  uint32_t TicksASecond() { return Call<uint32_t>(s_, pes_fn_141E532E0); }
  bool IsAnOpponentThere(const Ball* there, uint32_t tick, int how) {
    return Call<bool>(s_, pes_fn_1405912D0, keeper_, ranked_, me_, AddressOf(*there), tick, how, uint8_t{0}, 0, uint8_t{0});
  }
  bool Takes(bool& nothing_yet, uint8_t kind, uint8_t met) {
    uint8_t nothing = nothing_yet;
    const bool takes = Call<bool>(s_, pes_fn_140584480, Settled(), asked_, AddressOf(first_), AddressOf(second_), out_, AddressOf(nothing),
                                  kind, near_, AddressOf(tick_), At<uint32_t>(now_), keeper_, At<uint64_t>(entry_ + kArg6),
                                  entry_ + kArg8, met);
    nothing_yet = nothing != 0;
    return takes;
  }

 private:
  // The "settled" byte: PES keeps it in the slot of the tenth argument, over the keeper's thought it has already read.
  uint64_t Settled() const { return entry_ + kArg10; }

  PesState& s_;
  const uint64_t entry_, out_, asked_, near_, steps_, now_, keeper_;
  const Numbers& n_;
  Vec3 place_{};
  uint64_t sim_ = 0, ai_ = 0, at_ = 0;
  uint32_t me_ = 0, tick_ = 0;
  float reach_ = 0, highest_ = 0, lowest_ = 0, ranked_ = 0;
  uint8_t kind_ = 0;
  alignas(16) uint8_t first_[0x70]{};
  alignas(16) uint8_t second_[0x200]{};
};

// (room for the tick found, what is asked, whether the ball came near, the steps, now, the place, -, for 0x140583EB0, -, the keeper's thought)
void LooksForTheBallInHisBox(PesState& s) {
  const Numbers n;
  const uint64_t entry = s.gpr[RSP];
  Keeper he(s, n, entry);
  s.gpr[RSP] = entry - kFrame;
  bool answer = false;
  if (!he.IsSettledAtOnce(answer)) {
    he.LooksAtHimself();
    answer = pes::box_claim::LooksForATickToTakeIt(he, n);
  }
  s.gpr[RSP] = entry, s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14058C910, LooksForTheBallInHisBox, 1, {s.gpr[RCX], 4}, {s.gpr[R8], 1})
