// Between PES's match and mate.hpp: the mate of the goalkeeper's short pass (0x142132660) and of his long one (0x142132020),
// and PES's copy of what it makes of a pass (0x142131F00).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "mate.hpp"

#define PES_FUNCTIONS(X)                                                                                                                                     \
  X(141E5D4C0) X(140A489F0) X(140A48A10) X(140A48A30) X(140A6CF70) X(141E532E0) X(140A71520) X(140439FE0) X(14043A0A0) X(140481B00) X(142118C90) X(142118D20) \
  X(14069A3E0) X(14063E890) X(142131F00) X(140A62180) X(140A57800) X(14063DE20) X(14063D8A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::kick::kBearingLists;
using pes::kick::kNearLists;
using pes::kick::NearTo;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kShortFrame = 0x308, kLongFrame = 0x1A8;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kPlayState = 0x116C;                      // of PES's match (INF)
constexpr uint64_t kTeamAttackBearing = 0x250, kTeamEnd = 0x254, kTeamNamedMan = 0x4B44;  // of a team's record; all three INF
constexpr uint64_t kRecordAt = 0x1414;                       // where he stands, in the record 0x140A489F0 gives
constexpr uint64_t kMotionFacing = 0x554, kMotionAt = 0x55C, kMotionVelocity = 0x574;  // velocity per frame
constexpr uint64_t kAnalysisLines = 0x00, kAnalysisLineBytes = 20, kAnalysisFirstLine = 3;  // a float for each side (INF)
constexpr uint32_t kNote = 0x22;

class Keeper {
 public:
  Keeper(PesState& s, uint64_t t_at)
      : s_(s), t_(At<Thought>(t_at)), me_(uint32_t(t_.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers),
        analysis_(At<uint64_t>(t_.teams + 0x18)) {}

  uint32_t Me() const { return me_; }
  uint32_t Side() const { return side_; }
  void NoteTheThought() { CallFromPesFrame(s_, pes_fn_141E5D4C0, t_.unknown_10, kNote); }  // OPEN what it notes
  bool CanGetIt(uint32_t mate) { return CallFromPesFrame<uint32_t>(s_, pes_fn_142118D20, t_.view + kViewPasses, mate % kTeamSize) == kCanGetIt; }
  uint32_t TicksPerSecond() { return CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0); }
  bool HasStyle(uint32_t mate, int style) { return CallFromPesFrame<bool>(s_, pes_fn_14063E890, t_.teams, mate, style); }

 protected:
  uint64_t Motion(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  uint64_t Ball() const { return At<uint64_t>(Main() + kMainBall); }
  float TurnBetween(float from, float to) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to)); }

  PesState& s_;
  const Thought& t_;
  const uint32_t me_, side_;
  const uint64_t analysis_;
};

class ShortKeeper : public Keeper {
 public:
  using Keeper::Keeper;

  void LookAtHimself() { record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), me_); }
  pes::keeper_mate::Spot BallAfter(uint32_t ticks) {
    const Vec3& ball = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, Ball(), ticks));
    return {ball.x, ball.z};
  }
  bool HoldsTheBall() const { return t_.senses->has_the_ball != 0; }
  pes::keeper_mate::Spot Stands() const { return {At<Vec3>(record_ + kRecordAt).x, At<Vec3>(record_ + kRecordAt).z}; }
  float HalfLength() const { return FieldAt(0x18); }  // INF
  float HalfWidth() const { return FieldAt(0x1C); }   // INF
  float BearingOut() {
    const uint64_t team = Team();
    return CallFromPesFrame<float>(s_, pes_fn_140A71520, analysis_, uint32_t(At<uint8_t>(team + kTeamEnd)));
  }

  void Take(uint32_t mate) {
    motion_ = Motion(mate);
    pass_ = &ToFeet(mate - side_ * kTeamSize);
  }
  float DistanceTo(uint32_t) const { return pass_->distance; }
  float MateFacesAway(uint32_t mate) {
    const float to_me = At<float>(analysis_ + kBearingLists + (int64_t(int32_t(mate)) * kPlayers + int32_t(me_)) * 4);
    return CallFromPesFrame<float>(s_, pes_fn_140481B00, motion_ + kMotionFacing, to_me);
  }
  float TurnedFromThePass(uint32_t) const { return pass_->from_his_facing; }
  int PlayState() const { return At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kPlayState); }
  int Room(uint32_t mate) { return Pressure(mate % kTeamSize).room; }
  pes::keeper_mate::Spot Ahead(uint32_t, uint32_t third) {
    const float ticks = float(TicksPerSecond() / third);
    const Vec3& at = At<Vec3>(motion_ + kMotionAt);
    const Vec3& velocity = At<Vec3>(motion_ + kMotionVelocity);
    return {ticks * velocity.x + at.x, ticks * velocity.z + at.z};
  }
  int Openness(uint32_t mate) { return ToFeet(mate % kTeamSize).openness; }
  float AngleFromTheWayOut(uint32_t mate, float way_out) {
    return TurnBetween(CallFromPesFrame<float>(s_, pes_fn_140439FE0, analysis_, me_, mate), way_out);
  }
  void SetAgainstTheFirst(uint32_t first, uint32_t mate) {
    PassTo his, its;
    CallFromPesFrame(s_, pes_fn_142131F00, AddressOf(his), AddressOf(ToFeet(first % kTeamSize)));
    CallFromPesFrame(s_, pes_fn_142131F00, AddressOf(its), AddressOf(ToFeet(mate % kTeamSize)));
    if (his.openness == its.openness) {
      Pressure(first % kTeamSize);  // PES asks for both and uses neither
      Pressure(mate % kTeamSize);
    }
  }

 private:
  const PassTo& ToFeet(uint32_t number) { return At<PassTo>(CallFromPesFrame<uint64_t>(s_, pes_fn_142118C90, t_.view + kViewPasses, number)); }
  const Pressed& Pressure(uint32_t number) { return At<Pressed>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, t_.view + kViewPressure, number)); }

  uint64_t record_ = 0, motion_ = 0;
  const PassTo* pass_ = nullptr;
};

class LongKeeper : public Keeper {
 public:
  LongKeeper(PesState& s, uint64_t t_at, uint8_t flag) : Keeper(s, t_at), flag_(flag) {}

  void LookAtTheMatch() {
    team_ = Team();
    mine_ = Motion(me_);
  }
  int Tactic(int which) { return CallFromPesFrame<int>(s_, pes_fn_140A62180, t_.teams, side_, which); }
  void Take(uint32_t mate) {
    motion_ = Motion(mate);
    const NearTo& near = At<NearTo>(analysis_ + kNearLists + (int32_t(me_) < kPlayers ? int64_t(int32_t(me_)) * int64_t(sizeof(NearTo)) : 0));
    const uint64_t index = (int32_t(mate) >= kTeamSize ? kTeamSize : 0) + near.place[int32_t(mate)];
    squared_distance_ = (&near.others[0][0])[index].squared_distance;
  }
  float BearingTo(uint32_t mate) const {
    const int64_t row = int32_t(me_) < kPlayers ? int64_t(int32_t(me_)) * kPlayers : 0;
    return At<float>(analysis_ + kBearingLists + (row + int32_t(mate)) * 4);
  }
  float Forward() const { return t_.he->forward; }
  float LineOfTheOthers() const {
    const int other = side_ < 2 ? int(side_ ^ 1) : 0;
    return At<float>(analysis_ + kAnalysisLines + (other + kAnalysisFirstLine) * kAnalysisLineBytes);
  }
  const Vec3& Where(uint32_t) const { return pes::At<Vec3>(motion_ + kMotionAt); }
  const Vec3& Place() const { return pes::At<Vec3>(mine_ + kMotionAt); }
  float FieldSize4() const { return FieldAt(0x04); }  // OPEN which size
  float Wide() const { return FieldAt(0x14); }        // OPEN which line
  float AngleFromTheAttack(float bearing) { return TurnBetween(pes::At<float>(team_ + kTeamAttackBearing), bearing); }
  float SquaredDistanceTo(uint32_t) const { return squared_distance_; }
  bool LaneIsClear(const float& bearing, const pes::keeper_mate::LongNumbers& n) {
    const Vec3 ball = pes::At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, Ball()));
    const int32_t player = t_.he->player;
    const uint32_t ticks = TicksPerSecond() / n.lane_sixth;
    return CallFromPesFrame<bool>(s_, pes_fn_14063DE20, t_.teams, player, AddressOf(ball), AddressOf(bearing), n.lane_length, n.lane_angle,
                                  n.lane_width, 0, ticks, flag_, -1);
  }
  uint32_t NamedMan() const { return pes::At<uint32_t>(team_ + kTeamNamedMan); }
  float HowFarUp(uint32_t player, float forward) { return forward * pes::At<Vec3>(Motion(player) + kMotionAt).x; }
  int Attribute(uint32_t player, int which) { return CallFromPesFrame<uint8_t>(s_, pes_fn_14063D8A0, t_.teams, player, which); }

 private:
  const uint8_t flag_;  // handed on to the check of the lane (OPEN)
  uint64_t team_ = 0, mine_ = 0, motion_ = 0;
  float squared_distance_ = 0;
};

// (what every thought of his is given) -> the mate's number, 255: none
void FindAMateShort(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  ShortKeeper he(s, s.gpr[RCX]);
  s.gpr[RSP] = entry - kShortFrame;
  s.gpr[RAX] = pes::keeper_mate::ShortPassMate(he, {});
  s.gpr[RSP] = entry;
}

// (the same, is it urgent, a flag for the lane)
void FindAMateLong(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const bool urgent = uint8_t(s.gpr[RDX]) != 0;
  LongKeeper he(s, s.gpr[RCX], uint8_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kLongFrame;
  s.gpr[RAX] = pes::keeper_mate::LongPassMate(he, {}, urgent);
  s.gpr[RSP] = entry;
}

// (room, what PES makes of a pass) -> room
void CopyAPass(PesState& s) {
  const uint64_t to = s.gpr[RCX], from = s.gpr[RDX];
  std::memcpy(&At<uint8_t>(to), &At<uint8_t>(from), sizeof(PassTo));
  s.gpr[RAX] = to;
}

}  // namespace

PES_REPLACE_ANSWERS(142132660, FindAMateShort, 4)
PES_REPLACE_ANSWERS(142132020, FindAMateLong, 4)
PES_REPLACE_ANSWERS(142131F00, CopyAPass, 8, {s.gpr[RCX], sizeof(PassTo)})
