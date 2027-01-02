// Between PES's match and gap.hpp. 0x1405A6910: (teams, man, place) -> whether.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "gap.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A489D0) X(140A64030) X(140A48A10) X(140439EF0) X(14043A0A0) X(140599D90) X(140A4C720) X(140A714E0) X(140A638C0) \
  X(140456EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::gap_pass::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0xE8;    // three registers and 0xD0 bytes
constexpr uint64_t kSideAt = 0x100;  // in the caller's home slots, as PES has it
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kMainPitch = 0x2AA8, kPitchBoxLine = 0x18, kTeamHeading = 0x250,
                   kTeamForward = 0x254, kTeamRoles = 0x4C00, kTeamOccupied = 0x87D0, kBody = 0x55C;

class Match final : public pes::gap_pass::Match {
 public:
  Match(PesState& s, uint64_t teams, uint32_t man, int side) : s_(s), teams_(teams), man_(man), side_(side), team_(Side(side)) {}
  bool MayFromBack() override {
    const uint32_t k = man_ <= 21 ? man_ % 11 : 0;
    if (At<int32_t>(team_ + kTeamRoles + 4 * k) >= pes::gap_pass::kFirstForwardRole) return true;
    const uint64_t team = Side(side_);
    const uint64_t other = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489D0, Main(), side_);
    return CallFromPesFrame<bool>(s_, pes_fn_140A64030, man_, pes::gap_pass::kAskedOfOthers, other, team);
  }
  int8_t Forward() override { return At<int8_t>(team_ + kTeamForward); }
  Vec3 Position() override {
    body_ = Body(man_);
    return At<Vec3>(body_ + kBody);
  }
  float HeadingOff(const Vec3& from, const Vec3& to) override {
    const float heading = At<float>(team_ + kTeamHeading);
    const float bearing = CallFromPesFrame<float>(s_, pes_fn_140439EF0, AddressOf(from), AddressOf(to));
    return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, heading, bearing);
  }
  float Line() override { return CallFromPesFrame<float>(s_, pes_fn_140599D90, teams_, side_); }
  bool Past(float a, float b, float slack) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(team_ + kTeamForward), slack);
  }
  void OrderThem() override {
    list_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, At<uint64_t>(teams_ + kAnalysisOfMatchAi),
                                       At<uint8_t>(team_ + kTeamForward));
  }
  uint32_t Opponent(int k) override {
    const int other = uint32_t(side_) <= 1 ? side_ == 0 : 0;
    return At<uint32_t>(list_ + (other * 11 + k) * 8);
  }
  bool LeftOut(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_140A638C0, teams_, man); }
  Vec3 PositionOf(uint32_t man) override { return At<Vec3>(Body(man) + kBody); }
  bool Occupied(uint32_t opponent) override {
    const uint64_t side_at = s_.gpr[RSP] + kSideAt;
    At<int32_t>(side_at) = side_;
    const uint32_t theirs = CallFromPesFrame<uint32_t>(s_, pes_fn_140456EA0, side_at);
    return At<int32_t>(Side(int(theirs)) + kTeamOccupied + 8 * (opponent % 11)) != 0;
  }

 private:
  uint64_t Side(int side) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  PesState& s_;
  const uint64_t teams_;
  const uint32_t man_;
  const int side_;
  const uint64_t team_;
  uint64_t body_ = 0, list_ = 0;
};

void InAGap(PesState& s) {
  const uint64_t teams = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const Vec3& place = At<const Vec3>(s.gpr[R8]);
  bool in = false;
  if (!(std::fabs(place.z) > pes::gap_pass::kCentral_m)) {
    const int side = int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0;
    s.gpr[RSP] -= kBelow;
    const uint64_t analysis = At<uint64_t>(teams + kAnalysisOfMatchAi);
    const pes::gap_pass::Scene scene = {At<Vec3>(analysis + kAnalysisBall), At<float>(At<uint64_t>(Main() + kMainPitch) + kPitchBoxLine)};
    Match match(s, teams, man, side);
    in = pes::gap_pass::InAGap(match, scene, place);
    s.gpr[RSP] += kBelow;
  }
  s.gpr[RAX] = in;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A6910, InAGap, 1)
