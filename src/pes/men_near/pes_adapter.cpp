// Between PES's match and count.hpp: (teams, spot, side, metres, frames, who is left out) -> how many
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "count.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A6C6D0(PesState& s);

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x78, kMotionAt = 0x55C;

class Match {
 public:
  explicit Match(PesState& s) : s_(s) {}

  // Where he will be if he keeps running as he does.
  pes::men_near::Flat Ahead(uint32_t man, uint8_t frames, float moving_mps) {
    const uint64_t motion = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man);
    const float t = float(int(frames));
    const float a_frame = moving_mps / CallFromPesFrame<float>(s_, pes_fn_141E532D0);
    Vec3 room;
    const Vec3& velocity = At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, motion, AddressOf(room), a_frame));
    const Vec3& at = At<Vec3>(motion + kMotionAt);
    return {t * velocity.x + at.x, t * velocity.z + at.z};
  }

 private:
  PesState& s_;
};

void CountTheMenNear(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const Vec3& spot = At<Vec3>(s.gpr[RDX]);
  const uint32_t side = uint32_t(s.gpr[R8]);
  float metres;
  std::memcpy(&metres, &s.xmm[3][0], 4);
  const uint8_t frames = At<uint8_t>(entry + 0x28);
  const uint16_t left_out = At<uint16_t>(entry + 0x30);
  Match match(s);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::men_near::Count(match, {}, {spot.x, spot.z}, side, metres, frames, left_out);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4F720, CountTheMenNear, 1)
