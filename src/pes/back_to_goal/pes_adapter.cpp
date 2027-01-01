// Between PES's match and support.hpp. 0x140645920: (teams, man) -> whether.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "support.hpp"

#define PES_FUNCTIONS(X) X(140A627E0) X(140A3E840) X(141E532D0) X(140A48A30) X(140A48A10) X(140458740) X(14043A0A0) X(140439EF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::back_to_goal::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kBelow = 0x48;  // one register and 0x40 bytes
constexpr uint64_t kEventsOfTeams = 0xE0, kTeamHeading = 0x250, kTeamForward = 0x254, kMainPitch = 0x2AA8, kPitchInnerWidth = 0x1C,
                   kPitchBoxLine = 0x18, kPitchFarLine = 0x20, kBody = 0x55C;

class Match final : public pes::back_to_goal::Match {
 public:
  Match(PesState& s, uint64_t teams, int side) : s_(s), teams_(teams), side_(side) {}
  uint32_t Carrier() override { return CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, teams_, 0); }
  bool HeldLongEnough() override {
    const uint32_t held = CallFromPesFrame<uint32_t>(s_, pes_fn_140A3E840, At<uint64_t>(teams_ + kEventsOfTeams), 0);
    const float wanted = TicksPerSecond() * pes::back_to_goal::kHeldAtLeast_s + pes::back_to_goal::kHalf;
    return held >= uint32_t(int64_t(wanted));
  }
  int8_t Forward() override { return At<int8_t>(Side() + kTeamForward); }
  Vec3 Position(uint32_t man) override {
    const uint64_t body = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man);
    if (carrier_body_ == 0) carrier_body_ = body;  // the carrier is asked first
    return At<Vec3>(body + kBody);
  }
  float CarrierOffHeading() override {
    const float step = pes::back_to_goal::kHeadingStep / TicksPerSecond();
    const float moving = CallFromPesFrame<float>(s_, pes_fn_140458740, carrier_body_, step);
    heading_ = At<float>(Side() + kTeamHeading);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading_, moving);
  }
  float OffHeading(const Vec3& from, const Vec3& to) override {
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to));
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading_, bearing);
  }

 private:
  uint64_t Side() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  float TicksPerSecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  PesState& s_;
  const uint64_t teams_;
  const int side_;
  uint64_t carrier_body_ = 0;
  float heading_ = 0.0f;
};

void ServesTheMan(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kBelow;
  const uint64_t lines = At<uint64_t>(Main() + kMainPitch);
  const pes::back_to_goal::Pitch pitch = {At<float>(lines + kPitchInnerWidth), At<float>(lines + kPitchBoxLine),
                                          At<float>(lines + kPitchFarLine)};
  Match match(s, teams, int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0);
  const bool serves = pes::back_to_goal::ServesTheMan(match, pitch, man);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = serves;
}

}  // namespace

PES_REPLACE_ANSWERS(140645920, ServesTheMan, 1)
