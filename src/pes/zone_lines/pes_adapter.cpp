// The zones' lines where PES asks them: (the block, the table, out).
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "lines.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140687820) X(14063FDC0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::zone_lines;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kTableZones = 0x7B10, kTableZoneBytes = 20, kTableLines = 0x7D58;
constexpr uint64_t kBlockTeam = 0x10, kBlockMatch = 0x28, kBlockPointOf = 0xF8, kBlockSide = 0x110, kBlockPushed = 0x138;
constexpr uint64_t kTeamHoldsA = 0xB70D, kTeamHoldsB = 0xB70A;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t block, uint64_t table) : s_(s), block_(block), table_(table) {}

  float TableFirst(int zone) override { return At<float>(table_ + kTableZones + kTableZoneBytes * zone); }
  float TableSecond(int zone) override { return At<float>(table_ + kTableZones + kTableZoneBytes * zone + 4); }
  float Line(int which) override {
    const float line = Call<float>(s_, pes_fn_140687820, block_, table_, which);
    At<float>(table_ + kTableLines + 4 * which) = line;
    return line;
  }
  bool InPlay() override { return At<int32_t>(At<uint64_t>(block_ + kBlockMatch) + pes::shape::kMatchPlay) == pes::shape::kInPlay; }
  bool TeamHolds() override {
    const uint32_t side = At<uint32_t>(block_ + kBlockSide);
    return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamHoldsA) != 0 ||
           At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side) + kTeamHoldsB) != 0;
  }
  bool IsPushed() override { return At<uint8_t>(block_ + kBlockPushed) != 0; }
  float Forward() override { return float(At<int8_t>(At<uint64_t>(block_ + kBlockTeam) + pes::defence::kTeamForward)); }
  float PointUp() override {
    float out[4] = {};
    Call(s_, pes_fn_14063FDC0, AddressOf(out), At<uint64_t>(block_ + kBlockPointOf));
    return out[0];
  }
  bool IsBeyond(float a, float b) override {
    return Call<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(At<uint64_t>(block_ + kBlockTeam) + pes::defence::kTeamForward), 0.0f);
  }

 private:
  PesState& s_;
  const uint64_t block_, table_;
};

void ThreeZoneLines(PesState& s) {
  const pes::StackRoom room(s, 0x68);
  PesMatch m(s, s.gpr[RCX], s.gpr[RDX]);
  ZoneLines(m, *reinterpret_cast<Lines*>(s.gpr[R8]), Numbers{});
}

}  // namespace

PES_REPLACE(140687FB0, ThreeZoneLines, {s.gpr[R8], 24}, {s.gpr[RDX] + kTableLines, 8})
