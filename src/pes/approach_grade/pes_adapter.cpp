// The grade in PES's memory: stands for the translated 0x140678990.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "approach_grade.hpp"

#define PES_FUNCTIONS(X) \
  X(141863350) X(140439E50) X(140A57800) X(140A48A10) X(140A57710) X(1404583B0) X(140A76240) X(14043B8B0) X(140A62610)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::approach_grade;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kFrame = 3 * 8 + 176;
constexpr uint64_t kSides = 0x18, kDirection = 0x38, kTeams = 0x40, kMatch = 0x50, kBall = 0x58, kNumber = 0x60;
constexpr uint64_t kManPlace = 0x55C, kManFacing = 0x554, kManState = 0x5D0, kThoughtKind = 0x1457, kKeptDirections = 0x247D4;
constexpr uint64_t kPlaying = 0x1748, kMarked = 0x78, kSideAttack = 0x254;

class Grader {
 public:
  Grader(PesState& s, uint64_t at, uint64_t flags, uint64_t value) : s_(s), at_(at), flags_(flags), value_(value) {
    man_ = At<uint64_t>(at);
    thought_ = At<uint64_t>(at + 8);
    number_ = At<int32_t>(at + kNumber);
  }
  uint32_t Flags() const { return At<uint32_t>(flags_); }
  float AngleFromHim(const carrier::Vec3& to) { return Angle(man_ + kManPlace, to); }
  float AngleFromTheBall(const carrier::Vec3& to) {
    const uint64_t from = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, At<uint64_t>(at_ + kBall));
    return Angle(from, to);
  }
  int OtherTeamOfHim() const { return number_ < 0 || number_ < 11 || number_ >= 22 ? 1 : 0; }
  bool Playing(uint32_t man) const { return At<uint8_t>(At<uint64_t>(at_ + kMatch) + man + kPlaying) != 0; }
  carrier::Vec3 PlaceOf(uint32_t man) {
    return At<carrier::Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), man) + kManPlace);
  }
  int State() const { return At<int32_t>(man_ + kManState); }
  uint8_t ThoughtKind() const { return At<uint8_t>(thought_ + kThoughtKind); }
  float HisKeptDirection() const { return At<float>(At<uint64_t>(at_ + kTeams) + int64_t(number_) * 4 + kKeptDirections); }
  float FacingOffTheBallsWay() {
    const uint64_t way = CallFromPesFrame<uint64_t>(s_, pes_fn_140A57710, At<uint64_t>(at_ + kBall));
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, man_ + kManFacing, way);
  }
  uint32_t MarkedManOfTheOtherTeam() const { return At<uint32_t>(Side(Team() < 2 ? Team() ^ 1 : 0) + kMarked); }
  bool IsTheMarkedManOfHisTeam() const { return At<uint32_t>(Side(Team()) + kMarked) == uint32_t(number_); }
  void TakeTheOtherMan(uint32_t man) { other_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), man); }
  float SquaredFromHimToTheOtherPlace() {  // a place 0x140A76240 says for him
    const uint64_t to = CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, man_);
    const carrier::Vec3 me = At<carrier::Vec3>(man_ + kManPlace), it = At<carrier::Vec3>(to);
    const float x = it.x - me.x, z = it.z - me.z;
    return z * z + x * x;
  }
  float HowSoon(uint32_t theirs) {
    return CallFromPesFrame<float>(s_, pes_fn_14043B8B0, At<uint64_t>(at_ + kTeams), number_, theirs);
  }
  float ApartFromTheOtherMan() {
    return CallFromPesFrame<float>(s_, pes_fn_1404583B0, man_ + kManFacing, other_ + kManFacing);
  }
  float DirectionValue() const { return At<float>(At<uint64_t>(at_ + kDirection)); }
  float DirectionValueBehind() const { return At<float>(At<uint64_t>(at_ + kDirection) + 0x20); }
  bool AttackIsTheOtherWay() const { return At<uint8_t>(Side(Team()) + kSideAttack) == 255; }
  uint32_t ManNamedFor() {
    const int team = Team();
    const int other = team < 2 ? team ^ 1 : 0;
    const uint32_t base = CallFromPesFrame<uint32_t>(s_, pes_fn_140A62610, other, At<uint64_t>(at_ + kMatch), Side(other));
    return base + uint32_t(other * 11);
  }
  float CallersValue() const { return At<float>(value_ + 4); }

 private:
  int Team() const { return number_ >= 11 && number_ < 22 ? 1 : 0; }
  uint64_t Side(int team) const { return At<uint64_t>(at_ + kSides + 8 * team); }
  float Angle(uint64_t from, const carrier::Vec3& to) {
    float angle = 0.f;
    CallFromPesFrame(s_, pes_fn_140439E50, carrier::AddressOf(angle), from, carrier::AddressOf(to));
    return angle;
  }

  PesState& s_;
  uint64_t at_, flags_, value_, man_ = 0, thought_ = 0, other_ = 0;
  int number_ = 0;
};

// (rcx: OPEN, what is known of him, the caller's flags, the point, on the stack: the caller's values)
void Grade(PesState& s) {
  const uint64_t context = s.gpr[RCX], at = s.gpr[RDX], flags = s.gpr[R8], point = s.gpr[R9], entry = s.gpr[RSP];
  const uint64_t value = At<uint64_t>(entry + 0x28);
  s.gpr[RSP] = entry - kFrame;
  if (CallFromPesFrame<bool>(s, pes_fn_141863350, context)) {  // what this sets aside, and its argument: OPEN
    const uint8_t said = uint8_t(CallFromPesFrame<uint32_t>(s, pes_fn_141863350, context));
    s.gpr[RAX] = uint32_t(said) - 1;
  } else {
    Grader he(s, at, flags, value);
    s.gpr[RAX] = uint32_t(GradeTheMan(he, Numbers{}, At<carrier::Vec3>(point)));
  }
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140678990, Grade, 4, {s.gpr[R8], 4})
