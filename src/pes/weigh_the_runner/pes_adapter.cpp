// Between PES's match and weigh.hpp: 0x140596AA0, (the think, a player, a record with the base) -> the weight.
#include <bit>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "weigh.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A4C9A0) X(140A48A30) X(140A489D0) X(140A64030) X(140A4F1E0) X(1405A0D20) X(140A50250)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x48, kBase = 0x08, kAnalysisOfSide = 0x44, kSideBytes = 20, kTeamDirection = 0x254;

class Man {
 public:
  Man(PesState& s)
      : s_(s), think_(s.gpr[RCX]), player_(s.gpr[RDX]), record_(s.gpr[R8]),
        side_(int32_t(s.gpr[RDX]) >= kTeamSize && int32_t(s.gpr[RDX]) < kPlayers) {}

  float Base() const { return At<float>(record_ + kBase); }
  float TheirNumber() const { return At<float>(At<uint64_t>(think_ + kTeamsAnalysis) + kAnalysisOfSide + uint64_t(side_ ^ 1) * kSideBytes); }
  void Look() { motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_); }
  bool UnknownOfTheLine(float slack) { return Ask<uint8_t>(pes_fn_140A4C9A0, think_, player_, slack) != 0; }
  float HisX() const { return At<Vec3>(motion_ + kMotionPosition).x; }
  bool UnknownOfHisSide(int number) {
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
    const uint64_t other = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    return Ask<uint8_t>(pes_fn_140A64030, player_, number, other, team_) != 0;
  }
  int32_t UnknownOfHisPlace() {
    return Ask<int32_t>(pes_fn_140A4F1E0, motion_ + kMotionPosition, uint32_t(At<uint8_t>(team_ + kTeamDirection)));
  }
  bool UnknownException() { return Ask<uint8_t>(pes_fn_1405A0D20, think_, player_) != 0; }
  int32_t CountOfHisSide(int which) { return Ask<int32_t>(pes_fn_140A50250, think_, side_, which); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t think_, player_, record_;
  const uint32_t side_;
  uint64_t motion_ = 0, team_ = 0;
};

void WeighTheRunner(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s);
  s.gpr[RSP] = entry - kFrame;
  const float weight = pes::weigh_the_runner::WeightOfTheRunner(he);
  s.gpr[RSP] = entry;
  s.xmm[0][0] = std::bit_cast<uint32_t>(weight);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(140596AA0, WeighTheRunner)
