// The dribbler's searches in PES's memory. Each function stands for the translated one of the same address.
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "go_past.hpp"
#include "open_direction.hpp"
#include "run_on.hpp"
#include "opponents.hpp"

#define PES_FUNCTIONS(X)                                                                                                  \
  X(140A48A30) X(140A48A10) X(140477130) X(140481B00) X(140A8F7C0) X(141E532D0) X(140A900E0) X(140474C40) X(1405AEF10) \
  X(14043A0A0) X(140A92C80) X(14212E490) \
  X(141052E30) X(140698930) X(14063C930) X(140A48910) X(140A6E3C0) X(140A638C0) X(140A8F860) X(140A907C0) X(140A902D0) \
  X(140A489F0) X(140A3E190) X(140A60300) X(140A6C6D0) X(140A92D40) X(140A6CF70) X(140A57710) X(140458740) X(1404B6390) X(140A90D30)     \
  X(140A8F890) X(14063E960) X(142119D80) X(142119D90) X(142119E00) X(14212F1C0) \
  X(140A40BD0) X(140A60360) X(140A57650) X(14042D470) X(140A57450) X(14046F230) X(140A4DDC0) X(1421085B0) X(141587AA0) X(1405D06C0) \
  X(14063D2F0) X(14063E9F0) X(14043A020) X(140A714E0) X(1421B7D40)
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
constexpr uint64_t kListFrame = 0x180 + 4 * 8;  // OPEN until compared: PES's stack at its calls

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

}  // namespace

PES_REPLACE_ANSWERS(142131810, LetItRun, 1, {s.gpr[RDX], 0x14})
PES_REPLACE_ANSWERS(142130EE0, GoPast, 1, {s.gpr[RCX] + kTrickPause - 8, 12}, {s.gpr[RDX], sizeof(CarryAnswer)})
PES_REPLACE(14212DC80, ListOpponents, {s.gpr[RCX], sizeof(Opponents)})
PES_REPLACE(14212EC20, FindADirection, {s.gpr[RCX] + offsetof(Search, lean), sizeof(Search) - offsetof(Search, lean)})
