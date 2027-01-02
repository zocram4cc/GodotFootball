// The paths' crossing where PES asks it: (unused, a record to mark, two men, must be set, out: the crossing, out: ticks, out: ticks) -> they meet.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "cross.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A6E6B0) X(140A760B0) X(140A760D0) X(140A76210) X(140A75B00) X(140A75B80) X(140A756F0) X(14043C430) \
  X(140A90D80) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::runs_cross;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kMotionBytes = 0x554, kLegsByte = 0x2D4, kMarkByte = 0xA4, kMarkPoint = 0xA8;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint32_t one, uint32_t other) : s_(s), player_{one, other}, body_{Body(one), Body(other)} {}
  bool Found() const { return body_[0] != 0 && body_[1] != 0; }

  void Copy(Who who) override { std::memcpy(copy_[who], reinterpret_cast<const void*>(body_[who]), kMotionBytes); }
  int Points(Who who) override { return Call<uint8_t>(s_, pes_fn_140A6E6B0, Of(who)); }
  int Legs(Who who) override { return At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A760B0, Of(who)) + kLegsByte); }
  int EndOfLeg(Who who, int leg) override { return Call<uint8_t>(s_, pes_fn_140A760D0, Of(who), uint8_t(leg)); }
  Vec3 Point(Who who, int point) override { return At<Vec3>(Call<uint64_t>(s_, pes_fn_140A76210, Of(who), uint8_t(point))); }
  int FirstWord(Who who, int leg) override { return Call<int>(s_, pes_fn_140A75B00, Of(who), uint8_t(leg)); }
  int SecondWord(Who who, int leg) override { return Call<int>(s_, pes_fn_140A75B80, Of(who), uint8_t(leg)); }
  float SpeedATick(int first, int second) override {
    return Call<float>(s_, pes_fn_14043C430, Call<float>(s_, pes_fn_140A756F0, first, second));
  }
  bool Crossing(const Vec3& a, const Vec3& b, const Vec3& c, const Vec3& d, Vec3& at) override {
    const Vec3 from = a, to = b, his_from = c, his_to = d;
    return Call<bool>(s_, pes_fn_140A90D80, AddressOf(at), AddressOf(from), AddressOf(to), AddressOf(his_from), AddressOf(his_to));
  }
  float Fps() override { return Call<float>(s_, pes_fn_141E532D0); }

 private:
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Of(Who who) { return reinterpret_cast<uint64_t>(copy_[who]); }

  PesState& s_;
  const uint32_t player_[2];
  const uint64_t body_[2];
  alignas(16) uint8_t copy_[2][kMotionBytes];
};

void PathsCross(PesState& s) {
  const uint64_t record = s.gpr[RDX], men = s.gpr[R8], at = At<uint64_t>(s.gpr[4] + 0x28), one_out = At<uint64_t>(s.gpr[4] + 0x30),
                 other_out = At<uint64_t>(s.gpr[4] + 0x38);
  const bool asked = s.gpr[R9] != 0;
  const pes::StackRoom room(s, 0xC48);
  s.gpr[RAX] = 0;
  if (!asked || At<uint32_t>(men + 4) >= 22 || At<uint32_t>(men) >= 22) return;
  PesMatch m(s, At<uint32_t>(men + 4), At<uint32_t>(men));
  if (!m.Found()) return;
  Vec3& point = At<Vec3>(at);
  const Found found = DoTheyMeet(m, point, Numbers{});
  if (found.together) At<float>(one_out) = found.ticks_one, At<float>(other_out) = found.ticks_other;
  if (found.crossed) {
    At<uint8_t>(record + kMarkByte) = 1;
    if (found.together) At<uint8_t>(record + kMarkByte + 1) = 1;
    At<Vec3>(record + kMarkPoint) = point;
  }
  s.gpr[RAX] = found.together;
}

}  // namespace

PES_REPLACE_ANSWERS(1405BB480, PathsCross, 1, {s.gpr[RDX] + kMarkByte, 16}, {At<uint64_t>(s.gpr[4] + 0x28), 12},
                    {At<uint64_t>(s.gpr[4] + 0x30), 4}, {At<uint64_t>(s.gpr[4] + 0x38), 4})
