// Between PES's match and clear.hpp: the thought of clearing the ball (0x142109EB0).
#include <cstdint>
#include <cstring>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "clear.hpp"

#define PES_FUNCTIONS(X) X(142108630)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x28;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kViewInDanger = 0x31C1;
constexpr int kClearance = 5;

class Clearing {
 public:
  Clearing(PesState& s, Answer& answer, const Thought& t) : s_(s), answer_(answer), t_(t) {}
  bool IsInDanger() const { return At<uint8_t>(t_.view + kViewInDanger) != 0; }
  void Clear() {
    answer_.act = kClearance;
    const float direction = CallFromPesFrame<float>(s_, pes_fn_142108630, t_.teams, uint32_t(t_.he->player), 0);
    std::memcpy(&answer_.receiver, &direction, sizeof(direction));  // a clearance keeps its direction where a pass keeps the mate
  }

 private:
  PesState& s_;
  Answer& answer_;
  const Thought& t_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfAClearance(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Clearing he(s, At<Answer>(s.gpr[RDX]), At<Thought>(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  pes::carrier_clear::ThinkOfClearing(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(142109EB0, ThinkOfAClearance, {s.gpr[RDX], sizeof(Answer)})
