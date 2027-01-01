// Between PES's match and mates.hpp: how many of his side will be near a man, in a sector (0x140A4E7C0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "mates.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(141E532D0) X(140A6C6D0) X(140A48A30) X(140A92D40) X(140A4C4E0) X(140481B00)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x108;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kVelocity = 0x20, kHalfWidth = 0x118;  // on it, and in its caller's room above
constexpr uint64_t kMotionAt = 0x55C, kTeamFlags = 0x4BD4;
constexpr float kStill_m_per_s = 0.6944444179534912f;

class Men {
 public:
  Men(PesState& s, uint64_t entry) : s_(s), stack_(entry - kFrame), man_(int32_t(s.gpr[RDX])), heading_(s.gpr[R8]), width_(s.gpr[R9]),
        radius_(At<float>(entry + 0x28)), lead_(float(At<uint8_t>(entry + 0x30))), side_(man_ >= kTeamSize) {}

  void LookAtHim() { here_ = PlaceInALead(uint32_t(man_)); }
  bool IsAnotherMan(int i) const {
    const int other = side_ * kTeamSize + i;
    return uint32_t(other) <= uint32_t(kPlayers - 1) && other != man_;
  }
  bool HasTheSidesFlag(int i) {
    return At<int32_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamFlags + 4 * uint64_t(i)) != 0;
  }
  bool IsNearAhead(int i) {
    there_ = PlaceInALead(uint32_t(side_ * kTeamSize + i));
    const float x = here_.x - there_.x, z = here_.z - there_.z;
    return !(z * z + x * x >= radius_ * radius_);
  }
  bool IsInTheSector() {
    float bearing = 0;
    if (there_.z != here_.z || there_.x != here_.x) {
      bearing = CallFromPesFrame<float>(s_, pes_fn_140A92D40, there_.x - here_.x, there_.z - here_.z);
      if (0 > bearing) bearing += 6.2831854820251465f;
      bearing *= 57.2957763671875f;
    }
    const uint64_t most = CallFromPesFrame<uint64_t>(s_, pes_fn_140A4C4E0, width_, stack_ + kHalfWidth, 2.0f);
    return !(CallFromPesFrame<float>(s_, pes_fn_140481B00, heading_, bearing) > At<float>(most));
  }

 private:
  struct Place {
    float x, z;
  };
  Place PlaceInALead(uint32_t who) {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), who);
    const float still = kStill_m_per_s / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    CallFromPesFrame(s_, pes_fn_140A6C6D0, motion, stack_ + kVelocity, still);
    const Vec3 &v = At<Vec3>(stack_ + kVelocity), &at = At<Vec3>(motion + kMotionAt);
    return {lead_ * v.x + at.x, lead_ * v.z + at.z};
  }

  PesState& s_;
  const uint64_t stack_;
  const int32_t man_;
  const uint64_t heading_, width_;
  const float radius_, lead_;
  const int side_;
  Place here_{}, there_{};
};

// (-, the man, the heading, the sector's width, the radius, the lead in ticks, marked or not) -> the count
void Count(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  if (uint32_t(s.gpr[RDX]) > uint32_t(kPlayers - 1)) {
    s.gpr[RAX] = 0;
    return;
  }
  const bool all = At<uint8_t>(entry + 0x38) != 0;
  Men men(s, entry);
  s.gpr[RSP] = entry - kFrame;
  men.LookAtHim();
  const int count = pes::mates_in_sector::CountOf(men, all);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint8_t(count);
}

}  // namespace

PES_REPLACE_ANSWERS(140A4E7C0, Count, 1)
