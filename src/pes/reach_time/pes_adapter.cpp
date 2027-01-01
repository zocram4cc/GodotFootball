// The amount where PES asks it: (the caller's object, unused, unused, must be set, a record, the man, whether a fast man counts) -> a float. One
// rule with its reads: a scale of the caller's times the record's word, or times a figure of PES's for a fast man or a set piece of state 2.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "../vectors.hpp"
#include "numbers.hpp"

void pes_fn_140A48A10(PesState& s);
void pes_fn_140A75BE0(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_140A6C6D0(PesState& s);
void pes_fn_14043C430(PesState& s);

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::reach_time;

enum { RCX = 1, R9 = 9 };

constexpr uint64_t kMainMatch = 0x270, kPlay = 0x116C, kSetState = 0x11D4, kSelfScale = 0x20, kRecordWord = 0x0C;
constexpr float kVelocity = 0.6944444444444444f;

void ReachAmount(PesState& s) {
  constexpr Numbers n{};
  const uint64_t self = s.gpr[RCX], record = At<uint64_t>(s.gpr[4] + 0x28);
  const uint32_t player = At<uint32_t>(s.gpr[4] + 0x30);
  const uint8_t fast_counts = At<uint8_t>(s.gpr[4] + 0x38);
  const pes::StackRoom room(s, 0x48);
  float amount = n.unknown;
  if (s.gpr[R9] != 0 && record != 0 && player < 22) {
    const uint64_t body = Call<uint64_t>(s, pes_fn_140A48A10, Main(), player);
    if (body != 0) {
      bool fast = false;
      if (Call<int>(s, pes_fn_140A75BE0, body) == n.motion_kind) {
        const float per = kVelocity / Call<float>(s, pes_fn_141E532D0);
        Vec3 out{};
        const Vec3 v = At<Vec3>(Call<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(out), per));
        const float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
        fast = !(speed < Call<float>(s, pes_fn_14043C430, n.fast_kmh)) && fast_counts != 0;
      }
      amount = fast ? At<float>(self + kSelfScale) * n.fast : At<float>(record + kRecordWord) * At<float>(self + kSelfScale);
    }
  }
  const uint64_t match = At<uint64_t>(Main() + kMainMatch);
  if (At<int32_t>(match + kPlay) == 2 && At<int32_t>(match + kSetState) == 2) amount = At<float>(self + kSelfScale) * n.set_piece;
  s.set_x_f32(0, amount);
}

}  // namespace

PES_REPLACE_ANSWERS_A_FLOAT(1405BBAB0, ReachAmount)
