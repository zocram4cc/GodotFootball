// Between PES's match and forward.hpp. 0x1405A2590: (teams, man, place) -> whether.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "forward.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(1405969B0) X(140A48A10) X(1405951B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::forward_at_spot::Vec3;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xB8;  // seven registers and 0x80 bytes
constexpr uint64_t kMainMatch = 0x270, kOnPitch = 0x1748, kKeptSet = 0xB8E8, kKeptMan = 0xB8D4, kTeamRoles = 0x4C00, kTeamSpots = 0x4B4C,
                   kBody = 0x55C;

class Match final : public pes::forward_at_spot::Match {
 public:
  Match(PesState& s, uint64_t teams, uint32_t man, int side)
      : s_(s), teams_(teams), man_(man), side_(side), on_pitch_(At<uint64_t>(Main() + kMainMatch) + kOnPitch),
        team_(CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side)) {}
  uint32_t Named() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, teams_, side_); }
  Vec3 Position(uint32_t man) override { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBody); }
  bool ManPast(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_1405951B0, teams_, man_, slack); }
  uint32_t Kept() override { return At<uint8_t>(team_ + kKeptSet) != 0 ? At<uint32_t>(team_ + kKeptMan) : 255; }
  bool OnPitch(uint32_t man) override { return man <= 21 && At<uint8_t>(on_pitch_ + man) != 0; }
  int32_t Role(int k) override { return At<int32_t>(team_ + kTeamRoles + 4 * k); }
  Vec3 Spot(int k) override { return At<Vec3>(team_ + kTeamSpots + 12 * k); }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const int side_;
  const uint64_t on_pitch_, team_;
};

void IsCovered(PesState& s) {
  const uint64_t teams = s.gpr[RCX], place = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  s.gpr[RSP] -= kBelow;
  Match match(s, teams, man, side);
  const bool covered = pes::forward_at_spot::IsCovered(match, side, man, At<const Vec3>(place));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = covered;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A2590, IsCovered, 1)
