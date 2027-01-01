// The dribbler's searches in PES's memory. Each function stands for the translated one of the same address.
#include <cstddef>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "open_direction.hpp"
#include "opponents.hpp"

#define PES_FUNCTIONS(X)                                                                                                  \
  X(140A48A30) X(140A48A10) X(140477130) X(140481B00) X(140A8F7C0) X(141E532D0) X(140A900E0) X(140474C40) X(1405AEF10) \
  X(14043A0A0) X(140A92C80) X(14212E490) \
  X(141052E30) X(140698930) X(14063C930) X(140A48910) X(140A6E3C0) X(140A638C0) X(140A8F860) X(140A907C0) X(140A902D0)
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

}  // namespace

PES_REPLACE(14212DC80, ListOpponents, {s.gpr[RCX], sizeof(Opponents)})
PES_REPLACE(14212EC20, FindADirection, {s.gpr[RCX] + offsetof(Search, lean), sizeof(Search) - offsetof(Search, lean)})
