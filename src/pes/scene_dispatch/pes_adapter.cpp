// PES 0x1409266E0 (asked by 0x140926B00): which of three handlers a man gets, by who runs the scene: the set piece of period 9, a practice, or
// the object at +0x3B0 of the match's main record (INF: a scene or a drill).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"

#define PES_FUNCTIONS(X)                                                                                                       \
  X(1423E7FD0) X(140A44070) X(140A60F00) X(140A610B0) X(140A43180) X(140A61740) X(140926A60) X(140926690) X(141F9C3B0)          \
  X(140A59EC0) X(140926940) X(1421B7D40) X(140A6B390) X(1409269C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kSelfMan = 0x18, kRecordPeriod = 0x1168, kMainPracticeRun = 0x400, kMainScene = 0x3B0, kMainPeriod9 = 0x310;

void ByTheScene(PesState& s, uint64_t self, uint64_t record, uint64_t third, uint64_t scene) {
  if (scene == 0 || !CallFromPesFrame<bool>(s, pes_fn_1423E7FD0, scene)) return;
  const auto of_scene = [&] { return CallFromPesFrame<uint64_t>(s, pes_fn_140A44070, scene); };
  const auto kind = [&] { return CallFromPesFrame<uint32_t>(s, pes_fn_140A60F00, of_scene()); };
  // PES asks the kind again for each number. Of 2 to 5 the man the scene is about is told apart; of any other nobody is.
  const bool has_a_man = kind() == 5 || kind() == 4 || kind() == 3 || kind() == 2;
  if (has_a_man && CallFromPesFrame<uint32_t>(s, pes_fn_140A610B0, of_scene()) == At<uint32_t>(self + kSelfMan)) {
    CallFromPesFrame(s, pes_fn_140926690, self, third);
    return;
  }
  if (!CallFromPesFrame<bool>(s, pes_fn_140A43180, scene, At<uint32_t>(self + kSelfMan))) return;
  if (CallFromPesFrame<uint8_t>(s, pes_fn_140A61740, of_scene()) != 1)
    CallFromPesFrame(s, pes_fn_140926A60, self, record, third);
  else
    CallFromPesFrame(s, pes_fn_140926690, self, third);
}

void Dispatch(PesState& s, uint64_t self, uint64_t record, uint64_t third) {
  const bool period9 = At<int32_t>(record + kRecordPeriod) == 9;
  const uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t practice = At<uint64_t>(main + kMainPracticeRun), scene = At<uint64_t>(main + kMainScene);
  if (!period9) {
    if (practice == 0 || !CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, practice)) {
      ByTheScene(s, self, record, third, scene);
    } else if (!CallFromPesFrame<bool>(s, pes_fn_140A59EC0, practice, At<uint32_t>(self + kSelfMan), record)) {
      CallFromPesFrame(s, pes_fn_140926940, self, record, third);
    }
    return;
  }
  const uint64_t other = At<uint64_t>(main + kMainPeriod9);
  if (other != 0 && CallFromPesFrame<uint32_t>(s, pes_fn_1421B7D40, other) != 0 &&
      CallFromPesFrame<bool>(s, pes_fn_140A6B390, other, At<uint32_t>(self + kSelfMan)))
    CallFromPesFrame(s, pes_fn_1409269C0, self, record, third);
}
// (self, record, third)
void AskDispatch(PesState& s) {
  constexpr uint64_t kBelow = 0x28;  // one register and 32 bytes
  const uint64_t self = s.gpr[RCX], record = s.gpr[RDX], third = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  Dispatch(s, self, record, third);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE_ORDERS(1409266E0, AskDispatch)
