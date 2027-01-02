// Between PES's match and ruled_out.hpp.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "ruled_out.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(1405A0D20) X(140439EF0) X(14043A0A0) X(140456EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::spot_measure::Measure;
using pes::spot_measure::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBall = 0x2482C, kMotionPosition = 0x55C, kTeamHeading = 0x250, kMatchOnPitch = 0x1748;
constexpr uint64_t kFrame = 0xE8, kSideSlot = 0x108;  // the fourth argument's home slot holds the side, whose address PES hands on

class PesMatch final : public pes::spot_measure::RuleMatch {
 public:
  PesMatch(PesState& s, uint64_t teams) : s_(s), teams_(teams) {}

  float BoxHalfWidth() override { return At<float>(Field() + 0x1C); }
  float HalfWidth() override { return At<float>(Field() + 0x04); }
  const Vec3& Ball() override { return At<Vec3>(At<uint64_t>(teams_ + kTeamsAnalysis) + kAnalysisBall); }
  float SideHeading(int side) override {
    s_.wr(s_.gpr[RSP] + kSideSlot, uint32_t(side), 4);
    return At<float>(Ask<uint64_t>(pes_fn_140A48A30, Main(), side) + kTeamHeading);
  }
  bool Check5A0D20(uint32_t man) override { return Ask<bool>(pes_fn_1405A0D20, teams_, man); }
  const Vec3& Place(uint32_t man) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A48A10, Main(), man) + kMotionPosition); }
  float Direction(const Vec3& from, const Vec3& to) override {
    return Ask<float>(pes_fn_140439EF0, reinterpret_cast<uint64_t>(&from), reinterpret_cast<uint64_t>(&to));
  }
  float AngleBetween(float a, float b) override { return Ask<float>(pes_fn_14043A0A0, a, b); }
  uint32_t OtherSide() override { return Ask<uint32_t>(pes_fn_140456EA0, s_.gpr[RSP] + kSideSlot); }
  bool OnPitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(At<uint64_t>(Main() + pes::carrier::kMainMatch) + kMatchOnPitch + man) != 0); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Main() { return At<uint64_t>(pes::carrier::kMatchMain); }
  static uint64_t Field() { return At<uint64_t>(Main() + pes::carrier::kMainField); }

  PesState& s_;
  uint64_t teams_;
};

// (teams, measure, man, spot) -> al
void SpotRuledOut(PesState& s) {
  const uint64_t teams = s.gpr[RCX], measure = s.gpr[RDX], spot = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kFrame;
  PesMatch match(s, teams);
  const bool out = pes::spot_measure::SpotRuledOut(match, pes::spot_measure::kStock, man, At<Measure>(measure), At<Vec3>(spot));
  s.gpr[RSP] += kFrame;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140671440, SpotRuledOut, 1)
