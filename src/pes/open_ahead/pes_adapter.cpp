// Between PES's match and open.hpp. 0x14068A8C0: (teams, man, no) -> whether.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "open.hpp"

#define PES_FUNCTIONS(X)                                                                                                                   \
  X(140A48A10) X(140A4C9A0) X(140596C30) X(1405969B0) X(1404C8E60) X(140A92D40) X(140A4E720) X(140A48A30) X(140456EA0) X(1404C8EA0) \
  X(140439FE0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::open_ahead::Vec3;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xB8;  // two registers and 0xA8 bytes
constexpr uint64_t kPlaceAt = 0x40, kSideAt = 0xD0;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kMainPitch = 0x2AA8, kPitchHalfWidth = 0x14, kTeamHeading = 0x250,
                   kNearList = 142924, kNearListBytes = 200, kBody = 0x55C;

class Match final : public pes::open_ahead::Match {
 public:
  Match(PesState& s, uint64_t teams, int32_t man, int side) : s_(s), teams_(teams), man_(man), side_(side) {}
  Vec3 Position(uint32_t man) override { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBody); }
  bool ManPast(float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, teams_, man_, slack); }
  Vec3 PlaceToBe() override {
    const uint64_t out = s_.gpr[RSP] + kPlaceAt;
    CallFromPesFrame(s_, pes_fn_140596C30, out, teams_, man_);
    return At<Vec3>(out);
  }
  uint32_t Passer() override {
    At<int32_t>(s_.gpr[RSP] + kSideAt) = side_;
    return CallFromPesFrame<uint32_t>(s_, pes_fn_1405969B0, teams_, side_);
  }
  float PasserPressed(uint32_t passer) override {
    return CallFromPesFrame<float>(s_, pes_fn_1404C8E60, Analysis(), passer);
  }
  float Angle(float dx, float dz) override { return CallFromPesFrame<float>(s_, pes_fn_140A92D40, dx, dz); }
  bool SomeoneInView(uint32_t passer, float heading) override {
    using namespace pes::open_ahead;
    return CallFromPesFrame<bool>(s_, pes_fn_140A4E720, teams_, passer, heading, kViewCone_deg, kViewReach_m, uint8_t{0}, uint8_t{1}, 0.0f);
  }
  uint32_t NearOpponent(int i) override {
    if (theirs_ < 0) {
      heading_ = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamHeading);
      theirs_ = CallFromPesFrame<int32_t>(s_, pes_fn_140456EA0, s_.gpr[RSP] + kSideAt);
    }
    uint64_t list = Analysis() + (man_ < 22 ? int64_t(man_) * kNearListBytes + kNearList : kNearList);
    if (theirs_ < 2 && i < 11) list += (int64_t(theirs_) * 11 + i) * 8;
    return At<uint32_t>(list);
  }
  float Apart(uint32_t opponent) override { return CallFromPesFrame<float>(s_, pes_fn_1404C8EA0, Analysis(), man_, opponent); }
  float OffHeading(uint32_t opponent) override {
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439FE0, Analysis(), man_, opponent);
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading_, bearing);
  }

 private:
  uint64_t Analysis() const { return At<uint64_t>(teams_ + kAnalysisOfMatchAi); }
  PesState& s_;
  const uint64_t teams_;
  const int32_t man_;
  const int side_;
  int32_t theirs_ = -1;
  float heading_ = 0.0f;
};

void IsOpen(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const int32_t man = int32_t(s.gpr[RDX]);
  bool open = false;
  if (uint8_t(s.gpr[R8]) == 0) {
    s.gpr[RSP] -= kBelow;
    const Vec3 ball = At<Vec3>(At<uint64_t>(teams + kAnalysisOfMatchAi) + kAnalysisBall);
    const float half_width = At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchHalfWidth);
    Match match(s, teams, man, man >= 11 && man < 22 ? 1 : 0);
    open = pes::open_ahead::IsOpen(match, ball, half_width, uint32_t(man));
    s.gpr[RSP] += kBelow;
  }
  s.gpr[RAX] = open;
}

}  // namespace

PES_REPLACE_ANSWERS(14068A8C0, IsOpen, 1)
