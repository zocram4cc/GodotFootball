// 0x1405A0EC0: whether the man 0x140A627E0 names for a team is within four and a half metres of a point.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_140A627E0(PesState& s);
void pes_fn_140A48A10(PesState& s);

namespace {

constexpr uint64_t kBodyPlace = 0x55C;
constexpr uint64_t kEntryBelow = 0x28;  // one register and 0x20 bytes
constexpr float kNearSquared = 20.25f;  // (4.5 m)²

// (teams, point) -> whether
void IsHeNear(PesState& s) {
  using pes::At;
  using pes::carrier::Vec3;
  enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
  const uint64_t teams = s.gpr[RCX];
  const Vec3& point = At<const Vec3>(s.gpr[RDX]);
  s.gpr[RSP] -= kEntryBelow;
  const uint32_t man = pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0);
  bool near = false;
  if (man <= 21) {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, pes::carrier::Main(), man);
    const Vec3& his = At<Vec3>(body + kBodyPlace);
    const float dx = his.x - point.x, dz = his.z - point.z;
    near = kNearSquared > dz * dz + dx * dx;
  }
  s.gpr[RSP] += kEntryBelow;
  s.gpr[RAX] = near;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A0EC0, IsHeNear, 1)
