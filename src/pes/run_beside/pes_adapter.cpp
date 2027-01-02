// Between PES's match and run.hpp. 0x140603370: (context, man, what the order is given) -> whether ordered.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "run.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A3E190) X(140A62EA0) X(140A48A10) X(1405969B0) X(140A4C720) X(140A4C9A0) X(140A53DA0) X(140A4F720) X(140A92D40) \
  X(140A4FEA0) X(14059ED10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::run_beside::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xB8;    // five registers and 0x90 bytes
constexpr uint64_t kPlaceAt = 0x40;  // in that frame
constexpr uint64_t kEventsOfMatchAi = 0xE0, kAnalysisOfMatchAi = 0x18, kEventFor = 0x04, kTeamForward = 0x254, kBody = 0x55C,
                   kMainPitch = 0x2AA8, kPitchBoxLine = 0x18, kAnalysisBallZ = 0x24834, kTheirLine = 0x40, kOwnLine = 0x38, kLineBytes = 0x14;

class Match final : public pes::run_beside::Match {
 public:
  Match(PesState& s, uint64_t match_ai, int side, uint32_t man, uint64_t given)
      : s_(s), match_ai_(match_ai), side_(side), man_(man), given_(given) {}
  uint32_t Mate() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, match_ai_, side_); }
  Vec3 Position(uint32_t man) override { return At<Vec3>(Body(man) + kBody); }
  bool Past(float a, float b, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, a, b, forward_, slack);
  }
  bool ManPast(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, match_ai_, man_, slack); }
  bool InCone(uint32_t who, const Vec3& from, float heading, float cone, float reach) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A53DA0, match_ai_, who, AddressOf(from), heading, cone, reach, 0.0f);
  }
  uint8_t AroundPlace(const Vec3& place, float radius) override {
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A4F720, match_ai_, AddressOf(place), side_, radius, uint8_t{0}, uint16_t{0});
  }
  uint8_t InTheWay(const Vec3& from, float heading, float cone, float reach) override {
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A4FEA0, match_ai_, side_, AddressOf(from), heading, cone, reach, 0.0f, uint8_t{1});
  }
  float Angle(float dx, float dz) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, dx, dz); }
  bool Order(const Vec3& place) override {
    using namespace pes::run_beside;
    return CallFromPesFrame<bool>(s_, pes_fn_14059ED10, match_ai_, man_, AddressOf(place), given_, kOrderUnknown20, kOrderUnknown28,
                                  kOrderUnknown30, kOrderUnknown38);
  }

  uint8_t forward_ = 0;

 private:
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  PesState& s_;
  const uint64_t match_ai_;
  const int side_;
  const uint32_t man_;
  const uint64_t given_;
};

void RunBeside(PesState& s) {
  const uint64_t context = s.gpr[RCX], given = s.gpr[R8];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
  s.gpr[RSP] -= kBelow;
  const uint64_t team = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), side);
  const uint64_t match_ai = At<uint64_t>(context);
  const uint64_t event = CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, At<uint64_t>(match_ai + kEventsOfMatchAi), 0);
  bool ordered = false;
  if (CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, match_ai, At<uint64_t>(event + kEventFor)) == man) {
    const uint64_t analysis = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
    const int other = uint32_t(side) < 2 ? side ^ 1 : 0;
    pes::run_beside::Scene scene;
    scene.forward = At<int8_t>(team + kTeamForward);
    scene.box_line = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchBoxLine);
    scene.ball_z = At<float>(analysis + kAnalysisBallZ);
    scene.their_line = At<float>(analysis + kTheirLine + kLineBytes * other);
    scene.own_line = At<float>(analysis + kOwnLine + kLineBytes * side);
    Match match(s, match_ai, side, man, given);
    match.forward_ = uint8_t(scene.forward);
    ordered = pes::run_beside::RunBeside(match, scene, man, At<Vec3>(s.gpr[RSP] + kPlaceAt));
  }
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = ordered;
}

}  // namespace

PES_REPLACE_ANSWERS(140603370, RunBeside, 1)
