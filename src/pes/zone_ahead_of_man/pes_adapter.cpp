// Between PES's match and zone.hpp: 0x14063E270, (the teams, a player, ticks).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "zone.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_14063C560(PesState& s);
void pes_fn_140698320(PesState& s);
void pes_fn_140698340(PesState& s);
void pes_fn_140698C30(PesState& s);
void pes_fn_140699820(PesState& s);

namespace {

using namespace pes::carrier;
using namespace pes::zone_ahead_of_man;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x418, kVelocity = 0x574;

class Man {
 public:
  Man(PesState& s, uint64_t stack) : s_(s), stack_(stack), teams_(s.gpr[RCX]), player_(s.gpr[RDX]) {}

  void TakeHisView() {
    motion_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player_);
    CallFromPesFrame(s_, pes_fn_14063C560, stack_ + kWhoseView, teams_, player_);
  }
  Vec3 Position() const { return At<Vec3>(motion_ + kMotionPosition); }
  Vec3 Velocity() const { return At<Vec3>(motion_ + kVelocity); }
  Vec3& Point() { return At<Vec3>(stack_ + kPoint); }
  void MakeTheAreas() {
    for (int nth = 0; nth < kAreaCount; ++nth) CallFromPesFrame(s_, pes_fn_140698320, stack_ + kAreas + nth * kAreaBytes);
    CallFromPesFrame(s_, pes_fn_140698340, stack_ + kAreas, teams_, stack_ + kWhoseView, 0);
  }
  void BuildTheZone() {
    CallFromPesFrame(s_, pes_fn_140698C30, stack_ + kZone, teams_, stack_ + kWhoseView, stack_ + kPoint, stack_ + kAreas, 0);
  }
  uint64_t JudgeTheZone() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140699820, stack_ + kZone); }

 private:
  PesState& s_;
  const uint64_t stack_, teams_, player_;
  uint64_t motion_ = 0;
};

void ZoneAhead(PesState& s) {
  const uint64_t entry = s.gpr[RSP], ticks = uint32_t(s.gpr[R8]);
  Man he(s, entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  const uint64_t answer = AskTheZoneAhead(he, ticks);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(14063E270, ZoneAhead, 1)
