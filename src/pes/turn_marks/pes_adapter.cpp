// Marks by how a body part is turned (0x140924DE0), read from and written to PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

void pes_fn_140A93070(PesState& s);
void pes_fn_140A92C80(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::turn_marks::kNumbers;
using pes::shape::AddressOf;
using pes::shape::Vec3;

enum { RDX = 2, RSP = 4, R9 = 9 };

constexpr uint64_t kFrameBytes = 0x98, kSeventhArgument = 0x38, kMarks = 0x4;

class Marks {
 public:
  Marks(PesState& s, uint64_t turn, uint64_t list) : s_(s), turn_(turn), list_(list) {}

  void Add(int32_t which) {
    if (which == 0) {
      if (!(Upness({0.0f, 1.0f, 0.0f}) > 0.0f)) return;
      const float up = Upness({0.0f, 0.0f, -1.0f});
      if (up >= Of(kNumbers.third_from)) Put(3);
      if (Of(kNumbers.second_up_to) >= up) Put(2);
    } else if (which == kNumbers.asked_second) {
      const float up = Upness({0.0f, -1.0f, 0.0f});
      if (Of(kNumbers.one_up_to) >= up) Put(1);
      if (up >= Of(kNumbers.nought_from)) Put(0);
    }
  }

 private:
  // How far up the axis points after the turn, as a unit vector. An unordered number does not pass "above 0", as in PES.
  float Upness(Vec3 axis) {
    Vec3 out{};
    CallFromPesFrame(s_, pes_fn_140A93070, turn_, AddressOf(out), AddressOf(axis));
    const float length = std::sqrt(out.y * out.y + out.x * out.x + out.z * out.z);
    if (length != 0.0f) out = {out.x / length, out.y / length, out.z / length};
    return out.x * 0.0f + out.y + out.z * 0.0f;
  }
  float Of(float angle) { return CallFromPesFrame<float>(s_, pes_fn_140A92C80, angle, 1.0f); }
  void Put(uint8_t mark) {
    const uint32_t count = At<uint32_t>(list_);
    At<uint8_t>(list_ + kMarks + count) = mark;
    At<uint32_t>(list_) += 1;
  }

  PesState& s_;
  const uint64_t turn_, list_;
};

// (?, which question, ?, the list of marks, .., .., the turn) -> marks added
void MarksByTheTurn(PesState& s) {
  const int32_t which = int32_t(s.gpr[RDX]);
  const uint64_t list = s.gpr[R9], turn = At<uint64_t>(s.gpr[RSP] + kSeventhArgument);
  s.gpr[RSP] -= kFrameBytes;
  Marks(s, turn, list).Add(which);
  s.gpr[RSP] += kFrameBytes;
}

}  // namespace

PES_REPLACE(140924DE0, MarksByTheTurn, {s.gpr[R9], 12})
