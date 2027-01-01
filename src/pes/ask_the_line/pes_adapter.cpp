// Between PES's match and ask.hpp: 0x14211FAF0, (an object of the brain's, from, to, a player, a byte, a number).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "ask.hpp"

void pes_fn_140A48A30(PesState& s);
void pes_fn_140439E50(PesState& s);
void pes_fn_14063DE20(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x88, kFromAt = 0x60;      // from its stack pointer
constexpr uint64_t kBearingAbove = 0x08, kHandedAbove = 0x20;  // in its caller's room

class Way {
 public:
  Way(PesState& s, uint64_t entry)
      : s_(s), entry_(entry), self_(s.gpr[RCX]), from_(s.gpr[RDX]), to_(s.gpr[R8]), player_(int32_t(s.gpr[R9])),
        byte_(At<uint8_t>(entry + 0x28)), number_(At<uint32_t>(entry + 0x30)) {}

  void LookAtTheSide() {
    CallFromPesFrame(s_, pes_fn_140A48A30, Main(), uint32_t(player_ >= kTeamSize && player_ < kPlayers));
  }
  float BearingOfTheWay() {
    CallFromPesFrame(s_, pes_fn_140439E50, entry_ + kBearingAbove, from_, to_);
    return At<float>(entry_ + kBearingAbove);
  }
  Vec3 From() const { return At<Vec3>(from_); }
  Vec3 To() const { return At<Vec3>(to_); }
  void Ask(float bearing, float length, float one, float other) {
    const uint64_t stack = entry_ - kFrame;
    At<Vec3>(stack + kFromAt) = At<Vec3>(from_);
    At<float>(entry_ + kHandedAbove) = bearing;
    const uint32_t man = At<uint32_t>(At<uint64_t>(self_));
    CallFromPesFrame(s_, pes_fn_14063DE20, At<uint64_t>(self_ + 8), man, stack + kFromAt, entry_ + kHandedAbove, length, one, other, 0, 0,
                     uint32_t(byte_), number_);
  }

 private:
  PesState& s_;
  const uint64_t entry_, self_, from_, to_;
  const int32_t player_;
  const uint8_t byte_;
  const uint32_t number_;
};

void AskAboutTheWay(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Way way(s, entry);
  s.gpr[RSP] = entry - kFrame;
  pes::ask_the_line::AskTheWay(way);  // the answer stays where 0x14063DE20 left it
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(14211FAF0, AskAboutTheWay, 1)
