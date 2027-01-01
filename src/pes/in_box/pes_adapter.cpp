// Between PES's match and box.hpp (0x140A4C7A0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "box.hpp"

void pes_fn_140A48A30(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersField = 0x2AA8, kTeamDirection = 0x254;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;

class Field {
 public:
  Field(PesState& s, uint32_t side) : s_(s), side_(side) {}
  float BoxHalfWidth() const { return At<float>(Ground() + kFieldBoxHalfWidth); }
  float BoxLine() const { return At<float>(Ground() + kFieldBoxLine); }
  float HalfLength() const { return At<float>(Ground() + kFieldHalfLength); }
  int SidesDirection() {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, At<uint64_t>(kPlayers), side_);
    return At<uint8_t>(team + kTeamDirection);
  }

 private:
  static uint64_t Ground() { return At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersField); }
  PesState& s_;
  const uint32_t side_;
};

// (not read, the place, the side) -> yes or no
void IsInTheBox(PesState& s) {
  const uint64_t entry = s.gpr[RSP], place = s.gpr[RDX];
  Field field(s, uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  const bool in = pes::in_box::IsInTheSidesBox(field, At<float>(place), At<float>(place + 8));
  s.gpr[RSP] = entry;
  s.gpr[RAX] = in;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4C7A0, IsInTheBox, 1)
