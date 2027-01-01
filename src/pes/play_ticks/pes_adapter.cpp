// Between PES's match and ticks.hpp: 0x140653480, (the teams, a player) -> ticks.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "ticks.hpp"

void pes_fn_141E532D0(PesState& s);
void pes_fn_140A48A10(PesState& s);
void pes_fn_140A48910(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28, kAnalysisTarget = 0x2482C, kClipKind = 0x01, kClipFrame = 0x1A, kClipContact = 0x1C;

class Man {
 public:
  Man(PesState& s) : s_(s), teams_(s.gpr[RCX]), player_(uint32_t(s.gpr[RDX])) {}

  float TicksPerSecondAsNumber() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float SquaredFromTheTarget() {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player_);
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    const Vec3& his = At<Vec3>(motion + kMotionPosition);
    const Vec3& target = At<Vec3>(analysis + kAnalysisTarget);
    const float x = his.x - target.x, z = his.z - target.z;
    return z * z + x * x;
  }
  bool IsAPlayer() const { return player_ < uint32_t(kPlayers); }
  int MotionKind() {
    clip_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, Main(), player_);
    return At<int8_t>(clip_ + kClipKind);
  }
  int32_t ContactFrame() const { return At<uint16_t>(clip_ + kClipContact); }
  int32_t Frame() const { return At<uint16_t>(clip_ + kClipFrame); }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t player_;
  uint64_t clip_ = 0;
};

void PlayTicks(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t ticks = pes::play_ticks::TicksBeforeHePlaysIt(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = ticks;
}

}  // namespace

PES_REPLACE_ANSWERS(140653480, PlayTicks, 4)
