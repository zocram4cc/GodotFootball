// The dribbler's searches in PES's memory. Each function stands for the translated one of the same address.
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "go_past.hpp"
#include "open_direction.hpp"
#include "run_on.hpp"
#include "way.hpp"
#include "opponents.hpp"

#define PES_FUNCTIONS(X)                                                                                                  \
  X(140A48A30) X(140A48A10) X(140477130) X(140481B00) X(140A8F7C0) X(141E532D0) X(140A900E0) X(140474C40) X(1405AEF10) \
  X(14043A0A0) X(140A92C80) X(14212E490) \
  X(141052E30) X(140698930) X(14063C930) X(140A48910) X(140A6E3C0) X(140A638C0) X(140A8F860) X(140A907C0) X(140A902D0) \
  X(140A489F0) X(140A3E190) X(140A60300) X(140A6C6D0) X(140A92D40) X(140A6CF70) X(140A57710) X(140458740) X(1404B6390) X(140A90D30)     \
  X(140A8F890) X(14063E960) X(142119D80) X(142119D90) X(142119E00) X(14212F1C0) \
  X(140A40BD0) X(140A60360) X(140A57650) X(14042D470) X(140A57450) X(14046F230) X(140A4DDC0) X(1421085B0) X(141587AA0) X(1405D06C0) \
  X(14063D2F0) X(14063E9F0) X(14043A020) X(140A714E0) X(1421B7D40) \
  X(140A58320) X(14212E970) X(140A6E300) X(14069A3E0) X(14063D3C0) X(140A57720) X(140A57800) X(1404BEF30) X(140A4C4E0) X(1404BEF90)  \
  X(14063CD90) X(140A53DF0) X(140698950)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::dribble_ways;
using carrier::AddressOf;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// PES's object of the dribble, as far as the search for a direction reads it
struct Search {
  uint8_t unknown_00[0x40];
  Vec3 from;               // where he is
  uint8_t unknown_4C[4];
  uint8_t opponents[0x214];  // the opponents where they will be, at +0x50
  uint32_t crossing_man;     // +0x264: a player's number
  uint8_t unknown_268[0x18];
  Vec3 side_point[2];        // +0x280, +0x28C: OPEN what they are
  float lean;                // +0x298: the direction he prefers
  uint8_t lean_worked_out;   // +0x29C
  uint8_t unknown_29D[3];
  float best;                // +0x2A0: the direction of least danger, -1 none
};
static_assert(offsetof(Search, crossing_man) == 0x264 && offsetof(Search, lean) == 0x298 && offsetof(Search, best) == 0x2A0);

constexpr uint64_t kManFacing = 0x554, kManPlace = 0x55C, kManVelocity = 0x574, kThoughtOfHim = 0x20, kLeanAllowed = 0x6C;
constexpr uint64_t kSearchFrame = 7 * 8 + 0x110;  // what PES's function has on the stack when it calls

class He {
 public:
  He(PesState& s, Search& self, uint64_t t) : s_(s), self_(self), t_(t) {
    const uint64_t who = At<uint64_t>(t);
    CallFromPesFrame(s_, pes_fn_140A48A30, carrier::Main(), At<uint32_t>(who + 8));  // its answer is not used
    him_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(At<uint64_t>(t)));
  }
  bool LeanWorkedOut() const { return self_.lean_worked_out != 0; }
  void SetLeanWorkedOut() { self_.lean_worked_out = 1; }
  float Lean() const { return self_.lean; }
  void SetLean(float angle) { self_.lean = angle; }
  void SetBestDirection(float angle) { self_.best = angle; }
  uint32_t CrossingMan() const { return self_.crossing_man; }
  bool LeanAllowed() const { return At<uint8_t>(At<uint64_t>(t_ + kThoughtOfHim) + kLeanAllowed) != 0; }
  void TakeTheCrossingMan() { man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), self_.crossing_man); }
  float CrossingManSpeed() { return CallFromPesFrame<float>(s_, pes_fn_140477130, man_); }  // km/h
  float HisFacingApartFrom(float course) { return CallFromPesFrame<float>(s_, pes_fn_140481B00, him_ + kManFacing, course); }
  Vec3 Place() const { return self_.from; }
  Vec3 CrossingManPlace() const { return At<Vec3>(man_ + kManPlace); }
  Vec3 CrossingManAfter(float ticks) const {
    const Vec3 at = At<Vec3>(man_ + kManPlace), by = At<Vec3>(man_ + kManVelocity);
    return {ticks * by.x + at.x, ticks * by.y + at.y, ticks * by.z + at.z};
  }
  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  void Move(Vec3& point, float angle, float length) {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(angle), length);
  }
  bool Cross(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A900E0, AddressOf(a), AddressOf(b), AddressOf(c), AddressOf(d));
  }
  float AngleBetweenRuns(const Vec3& theirs, const Vec3& later, const Vec3& mine, const Vec3& ahead) {
    float his = 0.f, own = 0.f;
    const auto a = CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(theirs), AddressOf(his), AddressOf(later));
    const auto b = CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(mine), AddressOf(own), AddressOf(ahead));
    return CallFromPesFrame<float>(s_, pes_fn_1405AEF10, b, a);
  }
  const Vec3& SidePoint(bool second) const { return self_.side_point[second]; }
  float AngleFromHim(const Vec3& to) {
    float angle = 0.f;
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(self_.from), AddressOf(angle), AddressOf(to)));
  }
  float Turn(float course, float toward) { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, course, toward); }
  float Sine(float angle, float length) { return CallFromPesFrame<float>(s_, pes_fn_140A92C80, angle, length); }
  float HalfLength() const { return carrier::FieldAt(0); }
  float HalfWidth() const { return carrier::FieldAt(4); }
  float DangerAt(const Vec3& point, float weight) {
    return CallFromPesFrame<float>(s_, pes_fn_14212E490, t_, AddressOf(self_.from), AddressOf(point), weight, AddressOf(self_.opponents));
  }

 private:
  PesState& s_;
  Search& self_;
  uint64_t t_, him_ = 0, man_ = 0;
};

// (PES's object of the dribble, what he knows, his course, the weight)
void FindADirection(PesState& s) {
  Search& self = At<Search>(s.gpr[RCX]);
  const uint64_t t = s.gpr[RDX], entry = s.gpr[RSP];
  const float course = s.x_f32(2), weight = s.x_f32(3);
  s.gpr[RSP] = entry - kSearchFrame;
  He he(s, self, t);
  FindTheLeastDangerousDirection(he, Numbers{}, course, weight);
  s.gpr[RSP] = entry;
}

constexpr uint64_t kThoughtNear = 0x28, kThoughtLevel = 0x30, kThoughtAim = 0x38, kAimDirection = 0xC0;
constexpr uint64_t kWhoAbility = 0x24, kAbilityRange = 0x1EC, kInfoFlags = 8;
constexpr uint64_t kListFrame = 5 * 8 + 384;  // what PES's function has on the stack when it calls

class Lister {
 public:
  Lister(PesState& s, uint64_t t) : s_(s), t_(t) {
    him_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(At<uint64_t>(t)));
  }
  float BearingFromHim(const Vec3& to) { return Bearing(At<Vec3>(him_ + kManPlace), to); }
  float Bearing(const Vec3& from, const Vec3& to) {
    float angle = 0.f;
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(from), AddressOf(angle), AddressOf(to)));
  }
  int Level() { return CallFromPesFrame<int>(s_, pes_fn_141052E30, At<uint64_t>(t_ + kThoughtLevel)); }
  float RangeCentre() { return At<float>(Range() + 4); }
  float RangeWidth() { return At<float>(Range() + 8); }
  float Ability() const { return At<float>(At<uint64_t>(t_) + kWhoAbility); }
  uint32_t NearCount() const { return At<uint32_t>(At<uint64_t>(t_ + kThoughtNear)); }
  void TakeNear(uint32_t i) {
    near_ = CallFromPesFrame<uint64_t>(s_, pes_fn_14063C930, At<uint64_t>(t_ + kThoughtNear), i);
    man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(near_));
    info_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), At<uint32_t>(near_));
  }
  uint32_t NearPlayer() const { return At<uint32_t>(near_); }
  float NearDistance() const { return At<float>(near_ + 4); }
  Vec3 Place() const { return At<Vec3>(man_ + kManPlace); }
  Vec3 Velocity() const { return At<Vec3>(man_ + kManVelocity); }
  bool OutOfIt() {
    return CallFromPesFrame<bool>(s_, pes_fn_140A6E3C0, info_) || ((At<uint8_t>(info_ + kInfoFlags) >> 2) & 1) != 0;
  }
  bool Watched() { return CallFromPesFrame<bool>(s_, pes_fn_140A638C0, At<uint64_t>(t_ + 8), At<uint32_t>(near_)); }
  float Distance(const Vec3& a, const Vec3& b) { return CallFromPesFrame<float>(s_, pes_fn_140A8F860, AddressOf(a), AddressOf(b)); }
  float AttackingDirection() const { return At<float>(AimAddress()); }
  void Move(Vec3& point, float angle, float length) {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(angle), length);
  }
  int CircleHits(float& enters, float& leaves, const Vec3& from, const Vec3& to, const Vec3& centre, float radius) {
    return CallFromPesFrame<int>(s_, pes_fn_140A907C0, AddressOf(enters), AddressOf(leaves), AddressOf(from), AddressOf(to),
                                 AddressOf(centre), radius);
  }
  bool Tangents(Vec3 (&points)[2], const Vec3& from, const Vec3& centre, float radius) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A902D0, AddressOf(points), AddressOf(from), AddressOf(centre), radius);
  }

 private:
  uint64_t AimAddress() const { return At<uint64_t>(t_ + kThoughtAim) + kAimDirection; }
  uint64_t Range() {
    return CallFromPesFrame<uint64_t>(s_, pes_fn_140698930, At<uint64_t>(t_ + kThoughtNear) + kAbilityRange);
  }

  PesState& s_;
  uint64_t t_, him_ = 0, near_ = 0, man_ = 0, info_ = 0;
};

// (room for the list, what he knows, the place the dribble starts from, the frames a far man is led by)
void ListOpponents(PesState& s) {
  Opponents& list = At<Opponents>(s.gpr[RCX]);
  const uint64_t t = s.gpr[RDX], entry = s.gpr[RSP];
  const Vec3& from = At<const Vec3>(s.gpr[R8]);
  const uint32_t frames = uint32_t(s.gpr[R9]);
  s.gpr[RSP] = entry - kListFrame;
  Lister he(s, t);
  ListTheOpponents(he, Numbers{}, list, from, frames);
  s.gpr[RSP] = entry;
}

// the answer of the dribble: what he does (+0) and with what (+8)
struct CarryAnswer {
  int32_t what;
  uint32_t unknown_04;
  int32_t way;
  float angle;
  int8_t side;
  uint8_t unknown_11;
};
// an entry of the list of what he has just done
struct Done {
  int32_t kind;
  uint8_t unknown_04[0x34];
  int32_t step;
  int32_t unknown_3C;
  int32_t detail;
};
static_assert(offsetof(Done, step) == 0x38 && offsetof(Done, detail) == 0x40);

constexpr uint64_t kPastFrame = 8 * 8 + 344, kPastBase = 8 * 8 + 0x58;  // PES's stack below the entry, and its frame pointer
constexpr uint64_t kThoughtTeam = 0x18, kThoughtDone = 0xE0, kThoughtFrames = 0x3C, kOwnerCount = 0x4C;
constexpr uint64_t kBallSquared = 0x24710, kBallRank = 0x247BE;
constexpr uint64_t kTrickPause = 0x2B8, kTrickCourse = 0x2B0;

class Passer {
 public:
  Passer(PesState& s, Search& self, CarryAnswer& out, uint64_t t, const float& course, uint64_t entry)
      : s_(s), self_(self), out_(out), t_(t), course_(course), sp_(entry - kPastFrame), bp_(entry - kPastBase) {
    thought_ = At<uint64_t>(t + 8);
    team_ = At<uint64_t>(thought_ + kThoughtTeam);
    done_ = At<uint64_t>(thought_ + kThoughtDone);
    ball_ = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    me_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), MyNumber());
    CallFromPesFrame(s_, pes_fn_140A489F0, carrier::Main(), MyNumber());  // these three answers are not used
    CallFromPesFrame(s_, pes_fn_140A48910, carrier::Main(), MyNumber());
    CallFromPesFrame(s_, pes_fn_140A48A30, carrier::Main(), At<uint32_t>(At<uint64_t>(t) + 8));
    latest_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, done_, 0);
    before_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, done_, 1);
  }
  const Done& Latest() const { return At<const Done>(latest_); }
  bool LatestTwoAlike() {
    const Done &a = At<const Done>(latest_), &b = At<const Done>(before_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A60300, latest_ + 4, before_ + 4) && a.kind == b.kind && a.step == b.step &&
           a.detail == b.detail;
  }
  int LatestStep() const { return Latest().step; }
  uint32_t MyNumber() const { return At<uint32_t>(At<uint64_t>(t_)); }
  int HisCount() const { return At<int32_t>(At<uint64_t>(t_) + kOwnerCount); }
  uint32_t CrossingMan() const { return self_.crossing_man; }
  void TakeTheCrossingMan() {
    other_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), int64_t(int32_t(self_.crossing_man)));
  }
  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  void AskTheCrossingMansHeading(float walking) {
    CallFromPesFrame<float>(s_, pes_fn_140477130, me_);
    const float limit = walking / TicksPerSecond();
    Vec3 moving{};
    const Vec3& v = At<const Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, me_, AddressOf(moving), limit));
    if (v.z != 0.f || v.x != 0.f) CallFromPesFrame<float>(s_, pes_fn_140A92D40, v.x, v.z);  // not used either
  }
  int32_t FramesOfTheThought() const { return At<int32_t>(At<uint64_t>(t_ + kThoughtOfHim) + kThoughtFrames); }
  Vec3 OtherAfter(float ticks) const {
    const Vec3 at = At<Vec3>(other_ + kManPlace), by = At<Vec3>(other_ + kManVelocity);
    return {ticks * by.x + at.x, ticks * by.y + at.y, ticks * by.z + at.z};
  }
  Vec3 BallForTheDistance(uint32_t ticks) {  // PES keeps a copy in the slot of its first answer
    Vec3& slot = At<Vec3>(bp_ - 0x58);
    slot = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, ticks));
    return slot;
  }
  Vec3 BallAfter(uint32_t ticks) { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6CF70, ball_, ticks)); }
  Vec3& RoomForTheLane() { return At<Vec3>(bp_ - 0x58); }
  void LookAtTheBall() { CallFromPesFrame(s_, pes_fn_140A57710, ball_); }
  float OtherHeading(float walking) {
    const float limit = walking / TicksPerSecond();
    return CallFromPesFrame<float>(s_, pes_fn_140458740, other_, limit);
  }
  float SquaredToBall(uint32_t number) const {
    if (number > 21) return 0.f;
    const uint32_t first = int32_t(number) >= 11 ? 11 : 0;
    const uint32_t place = uint32_t(At<uint8_t>(team_ + number + kBallRank)) + first;
    return At<float>(team_ + kBallSquared + place * 8);
  }
  float Angle(const Vec3& from, const Vec3& to) {
    float angle = 0.f;
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, AddressOf(from), AddressOf(angle), AddressOf(to)));
  }
  float SignedFromCourse(float course, float angle) {
    return CallFromPesFrame<float>(s_, pes_fn_1404B6390, course, AddressOf(angle));
  }
  float ApartFromCourse(float angle) { return CallFromPesFrame<float>(s_, pes_fn_140481B00, AddressOf(course_), angle); }
  float HisFacingApartFromBest() { return CallFromPesFrame<float>(s_, pes_fn_140481B00, me_ + kManFacing, self_.best); }
  void Move(Vec3& point, float angle, float length) {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(angle), length);
  }
  void MoveAlongCourse(Vec3& point, float length) {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(course_), length);
  }
  Vec3 WhereTheyMeet(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d) {
    Vec3 room{};
    return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A90D30, AddressOf(room), AddressOf(a), AddressOf(b), AddressOf(c),
                                               AddressOf(d)));
  }
  float SquaredDistance(const Vec3& a, const Vec3& b) {
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, AddressOf(a), AddressOf(b));
  }
  const Vec3& SidePoint(int k) const { return self_.side_point[k]; }
  bool NoTrickPause() const { return At<int32_t>(AddressOf(self_) + kTrickPause) == 0; }
  bool HasTheSkill(int skill) { return CallFromPesFrame<bool>(s_, pes_fn_14063E960, thought_, MyNumber(), skill); }
  void RememberCourse(float course) { At<float>(AddressOf(self_) + kTrickCourse) = course; }

  int ChooseAWay(float course, float angle, float weight) {
    return CallFromPesFrame<int>(s_, pes_fn_14212F1C0, AddressOf(self_), t_, course, angle, weight, 255);
  }
  void Clear(Slot slot) { CallFromPesFrame(s_, pes_fn_142119D80, SlotAt(slot)); }
  void Answer(Slot slot, int way, float angle) {
    At<int32_t>(SlotAt(slot)) = way;
    At<float>(SlotAt(slot) + 4) = angle;
    CallFromPesFrame(s_, pes_fn_142119E00, AddressOf(out_), SlotAt(slot));
  }
  void BeginRunOn() {
    out_.what = 3;
    CallFromPesFrame(s_, pes_fn_142119D80, AddressOf(out_.way));
  }
  void AnswerRunOn(int way) {  // the angle is the course the dribble remembers
    out_.way = way;
    out_.angle = At<float>(AddressOf(self_) + kTrickCourse);
  }
  void AnswerTrick(float angle, int side) {
    out_.what = 4;
    CallFromPesFrame(s_, pes_fn_142119D90, AddressOf(out_.way));
    out_.way = 17;
    out_.unknown_11 = 0;
    out_.side = int8_t(side);
    out_.angle = angle;
  }

 private:
  uint64_t SlotAt(Slot slot) const { return bp_ - (slot == Slot::kFirst ? 0x58 : slot == Slot::kTurned ? 0x48 : 0x38); }

  PesState& s_;
  Search& self_;
  CarryAnswer& out_;
  uint64_t t_;
  const float& course_;
  uint64_t sp_, bp_, thought_, team_, done_, ball_, me_, latest_, before_, other_ = 0;
};

// (PES's object of the dribble, room for the answer, what he knows, his course)
void GoPast(PesState& s) {
  Search& self = At<Search>(s.gpr[RCX]);
  CarryAnswer& out = At<CarryAnswer>(s.gpr[RDX]);
  const uint64_t t = s.gpr[R8], entry = s.gpr[RSP];
  const float& course = At<float>(s.gpr[R9]);
  s.gpr[RSP] = entry - kPastFrame;
  Passer he(s, self, out, t, course, entry);
  MayHeGoPastHim(he, Numbers{}, course);
  s.gpr[RSP] = entry;
  s.gpr[0] = 1;  // it always answers
}

constexpr uint64_t kOnBase = 0xF8, kOnFrame = 7 * 8 + 448;  // PES's frame pointer and stack below the entry
constexpr uint64_t kSideAttack = 0x254, kSideDirection = 0x250, kThoughtPoint = 0x40, kMatchFlags = 0x1748;

class Watcher {
 public:
  Watcher(PesState& s, uint64_t out, uint64_t t, uint64_t entry) : s_(s), out_(out), t_(t), sp_(entry - kOnFrame), bp_(entry - kOnBase) {
    thought_ = At<uint64_t>(t + 8);
    team_ = At<uint64_t>(thought_ + kThoughtTeam);
    done_ = At<uint64_t>(thought_ + kThoughtDone);
    ball_ = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    match_ = At<uint64_t>(carrier::Main() + carrier::kMainMatch);
    side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), MyTeam());
    me_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), MyNumber());
    CallFromPesFrame(s_, pes_fn_140A48910, carrier::Main(), MyNumber());  // its answer is not used
  }
  bool SideHasFlag(int flag) {
    const auto of = CallFromPesFrame<uint64_t>(s_, pes_fn_140A40BD0, side_, sp_ + 0x78);
    return CallFromPesFrame<bool>(s_, pes_fn_140A60360, of, flag);
  }
  bool LatestIsOfHisSide(int kind) {
    const uint64_t latest = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, done_, 0);
    if (At<int32_t>(latest) != kind || At<uint32_t>(latest + 4) != MyTeam()) return false;
    attack_ = float(At<int8_t>(side_ + kSideAttack));  // PES reads it here
    return true;
  }
  bool LeanAllowed() const { return At<uint8_t>(At<uint64_t>(t_ + kThoughtOfHim) + kLeanAllowed) != 0; }
  float Attack() const { return attack_; }
  Vec3 Place() const { return At<Vec3>(me_ + kManPlace); }
  float HalfLength() const { return carrier::FieldAt(0); }
  float BallSpeed() {
    const float moved = CallFromPesFrame<float>(s_, pes_fn_140A57650, ball_, 0);
    return CallFromPesFrame<float>(s_, pes_fn_14042D470, moved);
  }
  float BallDirection() {
    const auto way = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, ball_, bp_ - 0x80, 0);
    going_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_14046F230, way, sp_ + 0x78));
    return going_;
  }
  float ApartFromAttack(float angle) {
    return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, At<float>(side_ + kSideDirection), angle));
  }
  float RoomAhead(float angle) {
    return CallFromPesFrame<float>(s_, pes_fn_140A4DDC0, thought_, At<uint64_t>(t_ + kThoughtOfHim) + kThoughtPoint, angle);
  }
  float SquaredToThePoint() {
    return CallFromPesFrame<float>(s_, pes_fn_140A8F890, me_ + kManPlace, At<uint64_t>(t_ + kThoughtOfHim) + kThoughtPoint);
  }
  uint32_t WhoGetsThere(float reach, float angle, float extra) {
    Search_(reach, angle, extra);
    return At<uint32_t>(bp_ - 0x30);
  }
  void TakeMan(uint32_t number) { man_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), number); }
  float NearestDistance() {  // PES cuts the squared distance to a whole number before the root
    CallFromPesFrame(s_, pes_fn_14063E9F0, bp_ - 0x30);
    return std::sqrt(float(uint32_t(int64_t(At<float>(bp_ - 0x24)))));
  }
  float ManSpeed() { return CallFromPesFrame<float>(s_, pes_fn_140477130, man_); }
  Vec3 ManPlace() const { return At<Vec3>(man_ + kManPlace); }
  float ManRunningOffHim() {
    const auto toward = CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, man_ + kManPlace, sp_ + 0x74, me_ + kManPlace);
    const float limit = Numbers{}.walking / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    const float heading = CallFromPesFrame<float>(s_, pes_fn_140458740, man_, limit);
    return CallFromPesFrame<float>(s_, pes_fn_14043A020, heading, toward);
  }
  uint32_t Mate(int k) {
    if (k == 0) mates_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), OtherSide());
    uint64_t entry = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, team_, int(At<uint8_t>(side_ + kSideAttack)));
    entry += uint64_t(int64_t(OtherSide()) * 11 + k) * 8;
    return At<uint32_t>(entry);
  }
  bool MateMayTakeIt(int k, uint32_t number) const {
    return At<uint8_t>(match_ + number + kMatchFlags) != 0 && At<uint32_t>(mates_ + 0x4C00 + 4 * k) != 0;
  }
  bool OnlyHeGetsThere(uint32_t who, float reach, float angle, float extra) {
    Search_(reach, angle, extra);
    const uint64_t list = bp_ - 0x2C;
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, list) == 0) return true;
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, list) == 0) return true;
    uint32_t i = 0;
    do {
      if (At<uint32_t>(bp_ - 0x28 + 8 * uint64_t(i)) != who) return false;
      ++i;
    } while (i < CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, list));
    return true;
  }
  void AnswerLetItRun() {
    const uint64_t slot = bp_ - 0x40;
    CallFromPesFrame(s_, pes_fn_142119D80, slot);
    At<int32_t>(slot) = 5;
    const auto way = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57450, ball_, bp_ - 0x80, 0);
    At<float>(slot + 4) = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_14046F230, way, sp_ + 0x78));
    At<uint8_t>(slot + 9) = 1;
    CallFromPesFrame(s_, pes_fn_142119E00, out_, slot);
  }

 private:
  uint32_t MyNumber() const { return At<uint32_t>(At<uint64_t>(t_)); }
  uint32_t MyTeam() const { return At<uint32_t>(At<uint64_t>(t_) + 8); }
  uint32_t OtherSide() const { return MyTeam() <= 1 ? MyTeam() == 0 : 0; }
  // who can get to where he stands: the nearest in bp-0x30, all of them in the list after it
  void Search_(float reach, float angle, float extra) {
    CallFromPesFrame(s_, pes_fn_1421085B0, bp_ - 0x2C);
    At<uint32_t>(bp_ - 0x30) = 255;
    CallFromPesFrame(s_, pes_fn_141587AA0, bp_ - 0x2C);
    const auto direction = CallFromPesFrame<uint64_t>(s_, pes_fn_1405D06C0, sp_ + 0x74, going_);
    At<Vec3>(bp_ - 0x80) = At<Vec3>(me_ + kManPlace);
    const Numbers n;
    const float ticks = CallFromPesFrame<float>(s_, pes_fn_141E532D0) * n.ahead_of_search + n.round;
    CallFromPesFrame(s_, pes_fn_14063D2F0, bp_ - 0x30, thought_, MyNumber(), OtherSide(), bp_ - 0x80, direction, reach, angle, extra, 1,
                     uint32_t(int64_t(ticks)), 0, uint32_t(-1));
  }

  PesState& s_;
  uint64_t out_, t_, sp_, bp_, thought_, team_, done_, ball_, match_, side_, me_, man_ = 0, mates_ = 0;
  float attack_ = 0.f, going_ = 0.f;
};

// (PES's object of the dribble, which is not read; room for the answer; what he knows)
void LetItRun(PesState& s) {
  const uint64_t out = s.gpr[RDX], t = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kOnFrame;
  Watcher he(s, out, t, entry);
  const bool yes = MayHeLetItRun(he, Numbers{});
  s.gpr[RSP] = entry;
  s.gpr[0] = yes;
}

constexpr uint64_t kWayBase = 0x128, kWayFrame = 7 * 8 + 496;
constexpr uint64_t kThoughtSetting = 0xA0, kAimFlags = 0x38;

class Chooser {
 public:
  Chooser(PesState& s, uint64_t t, uint64_t entry, uint32_t no_option)
      : s_(s), t_(t), sp_(entry - kWayFrame), bp_(entry - kWayBase), no_option_(no_option) {
    ball_ = At<uint64_t>(carrier::Main() + carrier::kMainBall);
    side_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), At<uint32_t>(Who() + 8));
    record_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, carrier::Main(), Number());
    me_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), Number());
    info_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), Number());
  }
  float MySpeed() { return CallFromPesFrame<float>(s_, pes_fn_140477130, me_); }
  void LookAtHisRecord() { CallFromPesFrame(s_, pes_fn_140A58320, record_); }  // its answer is not used
  float AttackDirection() const { return At<float>(side_ + kSideDirection); }
  float Turn(float from, float to) { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to); }
  float Attack() const { return At<float>(Who() + 0x14); }
  float MyX() const { return At<float>(me_ + kManPlace); }
  bool FarCheckSaysYes(float angle) { return CallFromPesFrame<bool>(s_, pes_fn_14212E970, t_, angle, no_option_); }
  bool SettingOneToThree() const { return At<uint32_t>(At<uint64_t>(t_ + kAimFlags) + kThoughtSetting) - 1 <= 2; }
  bool HisInfoSaysStrict() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E300, int(At<int8_t>(info_ + 1))); }
  int Level() { return CallFromPesFrame<int>(s_, pes_fn_141052E30, At<uint64_t>(t_ + kThoughtLevel)); }
  float HisAbility() const { return At<float>(Who() + kWhoAbility); }
  float NearValue() const { return At<float>(Near() + 0x244); }
  bool NearSaysNo() const { return At<float>(Near() + 0xB54) > At<float>(Near() + 0xB3C) && At<int32_t>(Near() + 0xB44) == 0; }
  int32_t SomeoneValue() {  // whose, and what: OPEN
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_14069A3E0, Near() + 0x2124, 255) + 0x10);
  }
  float HeadingOfHisRun() {  // degrees, 0 when he hardly moves
    const float limit = Numbers{}.walking / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    const Vec3& v = At<const Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, me_, sp_ + 0x78, limit));
    if (v.z == 0.f && v.x == 0.f) return 0.f;
    float a = CallFromPesFrame<float>(s_, pes_fn_140A92D40, v.x, v.z);
    if (0.f > a) a = a + Numbers{}.two_pi;
    return a * Numbers{}.degrees_per_radian;
  }
  float RoomFromHim(float angle) {
    return CallFromPesFrame<float>(s_, pes_fn_140A4DDC0, At<uint64_t>(t_ + 8), At<uint64_t>(t_ + kThoughtOfHim) + kThoughtPoint, angle);
  }
  void PutThePointAhead(float angle, float length) {
    At<Vec3>(sp_ + 0x60) = At<Vec3>(Who() + 0x18);
    At<float>(sp_ + 0x50) = angle;
    CallFromPesFrame(s_, pes_fn_140A8F7C0, sp_ + 0x60, sp_ + 0x50, length);
  }
  float DistanceToThePredictedPoint(int kind, float angle) {
    CallFromPesFrame(s_, pes_fn_14063D3C0, bp_ + 0x20, At<uint64_t>(t_ + 8), Number(), kind, angle);
    return CallFromPesFrame<float>(s_, pes_fn_140A8F860, sp_ + 0x60, bp_ + 0x30);
  }
  float RoomFromThePoint(float angle) {
    return CallFromPesFrame<float>(s_, pes_fn_140A4DDC0, At<uint64_t>(t_ + 8), sp_ + 0x60, angle);
  }
  void TakeTheBall() { state_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, ball_); }
  float BallsWay() {  // the way of the ball, or from the point to it: which, by the byte LeanAllowed reads
    const auto where = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_);
    CallFromPesFrame(s_, pes_fn_140474C40, sp_ + 0x60, sp_ + 0x50, where);
    if (At<uint8_t>(At<uint64_t>(t_ + kThoughtOfHim) + kLeanAllowed) == 0) return At<float>(sp_ + 0x50);
    return At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_14046F230, state_, bp_ - 0x74));
  }
  float Sine(float angle, float length) { return CallFromPesFrame<float>(s_, pes_fn_140A92C80, angle, length); }
  bool PointIsInside() {  // 0x140698950's box, then 0x140698930's line: what they are, OPEN
    const uint64_t point = At<uint64_t>(t_ + kThoughtOfHim) + kThoughtPoint;
    if (!CallFromPesFrame<bool>(s_, pes_fn_140698950, Near() + 0x128, point)) return false;
    const float along = At<float>(point) * Attack();
    return !(At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140698930, Near() + kAbilityRange)) > along);
  }
  // PES's sector, at bp-0x70: from, direction, length, how wide, extra
  void LayTheSector(float one_side, float other_side, float length) {
    const Numbers n;
    At<float>(sp_ + 0x54) = one_side;
    At<float>(sp_ + 0x50) = other_side;
    const auto between = CallFromPesFrame<uint64_t>(s_, pes_fn_1404BEF30, sp_ + 0x50, bp_ - 0x74, sp_ + 0x54);
    const auto part = CallFromPesFrame<uint64_t>(s_, pes_fn_140A4C4E0, between, bp_ - 0x50, n.middle_divisor);
    At<float>(bp_ - 0x78) = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_1404BEF90, sp_ + 0x54, sp_ + 0x70, part));
    At<Vec3>(sp_ + 0x78) = At<Vec3>(sp_ + 0x60);
    CallFromPesFrame(s_, pes_fn_140A8F7C0, sp_ + 0x78, bp_ - 0x78, length);
    const float wide = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_1404BEF30, sp_ + 0x50, sp_ + 0x70, sp_ + 0x54));
    float extra = 1.f;
    if (!(wide <= 0.f)) extra = !(wide >= n.spread_none) ? (wide - n.spread_none) / -n.spread_none : 0.f;
    At<Vec3>(bp_ - 0x70) = At<Vec3>(sp_ + 0x60);
    At<float>(bp_ - 0x64) = 0.f;
    At<float>(bp_ - 0x64) = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140474C40, sp_ + 0x60, sp_ + 0x70, sp_ + 0x78));
    At<float>(bp_ - 0x60) = CallFromPesFrame<float>(s_, pes_fn_140A8F860, sp_ + 0x60, sp_ + 0x78);
    At<float>(bp_ - 0x5C) = wide;
    At<float>(bp_ - 0x58) = extra + extra;
  }
  bool NobodyInTheSector() {
    const Numbers n;
    const uint64_t list = bp_ - 0x3C;
    CallFromPesFrame(s_, pes_fn_1421085B0, list);
    At<uint32_t>(bp_ - 0x40) = 255;
    CallFromPesFrame(s_, pes_fn_141587AA0, list);
    const float ticks = CallFromPesFrame<float>(s_, pes_fn_141E532D0) * n.search_ahead + n.halve;
    const uint32_t team = At<uint32_t>(Who() + 8);
    CallFromPesFrame(s_, pes_fn_14063CD90, bp_ - 0x40, At<uint64_t>(t_ + 8), Number(), team <= 1 ? int(team == 0) : 0, bp_ - 0x70, 1,
                     uint32_t(int64_t(ticks)), 0, uint32_t(-1));
    bool nobody = true;
    if (CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, list) == 0) return nobody;
    uint32_t i = 0;
    do {
      const auto man = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), At<uint32_t>(bp_ - 0x38 + 8 * uint64_t(i)));
      if (CallFromPesFrame<bool>(s_, pes_fn_140A53DF0, At<uint64_t>(t_ + 8), man + kManPlace, bp_ - 0x70, At<float>(bp_ - 0x64),
                                 At<float>(bp_ - 0x5C) + n.sector_wider, At<float>(bp_ - 0x60), 0.f))
        nobody = false;
      ++i;
    } while (i < CallFromPesFrame<uint32_t>(s_, pes_fn_1421B7D40, list));
    return nobody;
  }

 private:
  uint64_t Who() const { return At<uint64_t>(t_); }
  uint32_t Number() const { return At<uint32_t>(Who()); }
  uint64_t Near() const { return At<uint64_t>(t_ + kThoughtNear); }

  PesState& s_;
  uint64_t t_, sp_, bp_;
  uint32_t no_option_;
  uint64_t ball_, side_, record_, me_, info_, state_ = 0;
};

// (PES's object of the dribble, which is not read; what he knows; his course; the angle asked about; the weight; an option)
void ChooseAWayForHim(PesState& s) {
  const uint64_t t = s.gpr[RDX], entry = s.gpr[RSP];
  const float course = s.x_f32(2), angle = s.x_f32(3);
  const float weight = At<float>(entry + 0x28);
  const uint32_t option = At<uint32_t>(entry + 0x30);
  s.gpr[RSP] = entry - kWayFrame;
  Chooser he(s, t, entry, option);
  const int way = ChooseTheWay(he, Numbers{}, course, angle, weight);
  s.gpr[RSP] = entry;
  s.gpr[0] = uint32_t(way);
}

}  // namespace

PES_REPLACE_ANSWERS(14212F1C0, ChooseAWayForHim, 4, {s.gpr[RCX], 1})
PES_REPLACE_ANSWERS(142131810, LetItRun, 1, {s.gpr[RDX], 0x14})
PES_REPLACE_ANSWERS(142130EE0, GoPast, 1, {s.gpr[RCX] + kTrickPause - 8, 12}, {s.gpr[RDX], sizeof(CarryAnswer)})
PES_REPLACE(14212DC80, ListOpponents, {s.gpr[RCX], sizeof(Opponents)})
PES_REPLACE(14212EC20, FindADirection, {s.gpr[RCX] + offsetof(Search, lean), sizeof(Search) - offsetof(Search, lean)})
