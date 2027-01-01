// Between PES's match and corner_near.hpp (0x1406228E0).
#include <bit>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "corner_near.hpp"

#define PES_FUNCTIONS(X) X(140A57800) X(140A48A30) X(140A4F720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x78, kAiSide = 0x10, kTeamForward = 0x254, kFieldBoxHalfWidth = 0x1C, kFieldHalfWidth = 0x04;

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man) : s_(s), ai_(ai), man_(man) {
    ball_ = Call<uint64_t>(s, pes_fn_140A57800, At<uint64_t>(Main() + kMainBall));
    way_ = At<int8_t>(Call<uint64_t>(s, pes_fn_140A48A30, Main(), At<uint32_t>(ai + kAiSide)) + kTeamForward);
  }
  float Way() const { return float(way_); }
  float BallX() const { return At<Vec3>(ball_).x; }
  float BallZ() const { return At<Vec3>(ball_).z; }
  float BoxHalfWidth() const { return FieldAt(kFieldBoxHalfWidth); }
  float HalfWidth() const { return FieldAt(kFieldHalfWidth); }
  bool IsAMateThere(float x, float z, float within_m) {
    const Vec3 at{x, 0, z};
    const uint16_t left_out = uint16_t(1u << (man_ <= 21 ? man_ % kTeamSize : 0));  // himself
    return Call<uint8_t>(s_, pes_fn_140A4F720, At<uint64_t>(ai_), AddressOf(at), At<uint32_t>(ai_ + kAiSide), within_m, uint8_t{0}, left_out) != 0;
  }

 private:
  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_;
  uint64_t ball_;
  int8_t way_;
};

// (what the computer's team knows, the man, room for x, room for z)
void PlaceAtTheCorner(PesState& s) {
  const uint64_t ai = s.gpr[RCX], x = s.gpr[R8], z = s.gpr[R9], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man);
  const pes::corner_near::Spot spot = pes::corner_near::PlaceAtTheCorner(he, {});
  s.gpr[RSP] = entry;
  s.wr(x, std::bit_cast<uint32_t>(spot.x), 4);
  s.wr(z, std::bit_cast<uint32_t>(spot.z), 4);
}

}  // namespace

PES_REPLACE(1406228E0, PlaceAtTheCorner, {s.gpr[R8], 4}, {s.gpr[R9], 4})
