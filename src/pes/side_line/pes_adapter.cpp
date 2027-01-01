// Between PES's match and line.hpp: 0x14062ACF0 (the teams, the side) answers a float.
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "line.hpp"

#define PES_FUNCTIONS(X) \
  X(14062ADE0) X(140A48A30) X(140A62180) X(140A74EC0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::side_line;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's
constexpr uint64_t kSideHeld = 0xA53C, kSideSetting = 0xB8A4;

class Side {
 public:
  Side(PesState& s, uint64_t teams, uint32_t side) : s_(s), teams_(teams), side_(side) {}

  void AskFirst() { CallFromPesFrame(s_, pes_fn_140A62180, teams_, side_, 4); }  // answer unused
  void LookUpTheSide() { object_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  bool IsHeldAtTheEnd() const { return At<uint8_t>(object_ + kSideHeld) != 0; }
  bool IsEarly(uint32_t seconds) {
    const uint32_t ticks = CallFromPesFrame<uint32_t>(s_, pes_fn_140A74EC0, At<uint64_t>(teams_ + kTeamsBallEvents),
                                                      At<uint64_t>(Main() + kMainMatch));
    return ticks < CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) * seconds;
  }
  float FieldEnd() const { return At<float>(At<uint64_t>(Main() + kMainField)); }
  float Computed() { return CallFromPesFrame<float>(s_, pes_fn_14062ADE0, teams_, side_); }
  int Setting() const { return At<uint8_t>(object_ + kSideSetting); }

 private:
  PesState& s_;
  const uint64_t teams_;
  const uint32_t side_;
  uint64_t object_ = 0;
};

void LineReplaced(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const float line = Line(side);
  s.gpr[RSP] = entry;
  s.set_x_f32(0, line);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(14062ACF0, LineReplaced)
