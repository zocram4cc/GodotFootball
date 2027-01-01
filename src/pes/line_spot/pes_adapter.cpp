// Between PES's match and spot.hpp (0x1405A2F40).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

#define PES_FUNCTIONS(X) X(140599D90) X(140A48A10) X(140A48A30) X(140A4F210) X(140A8F7C0) X(1405A3080)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x68;  // PES's stack below its caller's
constexpr uint64_t kSpot = 0x30, kWay = 0x78;
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kTeamDirection = 0x254, kMotionZ = 0x564;

struct Vec {
  float x, y, z;
};

class Man {
 public:
  Man(PesState& s, uint64_t match, uint32_t man, uint64_t stack)
      : s_(s), match_(match), man_(man), side_(int(man) >= 11 && int(man) < 22 ? 1 : 0), stack_(stack) {}

  float LineX() { return CallFromPesFrame<float>(s_, pes_fn_140599D90, match_, side_); }
  float HisZ() {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Players(), man_);
    return At<float>(motion + kMotionZ);
  }
  void MovesPastTheLine(Vec&, float metres) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Players(), side_);
    const uint64_t way = CallFromPesFrame<uint64_t>(s_, pes_fn_140A4F210, stack_ + kWay, uint32_t(At<uint8_t>(team + kTeamDirection)));
    static_cast<void>(way);
    CallFromPesFrame(s_, pes_fn_140A8F7C0, stack_ + kSpot, stack_ + kWay, metres);
  }
  float HalfLength() const { return At<float>(At<uint64_t>(Players() + kPlayersField)); }
  bool Asks(Vec&) { return CallFromPesFrame<bool>(s_, pes_fn_1405A3080, match_, man_, stack_ + kSpot, 0u, 1u); }

 private:
  static uint64_t Players() { return At<uint64_t>(kPlayers); }

  PesState& s_;
  const uint64_t match_;
  const uint32_t man_, side_;
  const uint64_t stack_;
};

// (the match, the man) -> PES's answer about the spot
void AsksAboutThePlacePastTheLine(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]), entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  pes::line_spot::AsksAboutTheSpot(he, At<Vec>(entry - kFrame + kSpot));
  s.gpr[RSP] = entry;  // rax is the question's own
}

}  // namespace

PES_REPLACE_ANSWERS(1405A2F40, AsksAboutThePlacePastTheLine, 1)
