// (the asker, _, the record) -> whether.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "note.hpp"

void pes_fn_140A6E450(PesState& s);
void pes_fn_141E532D0(PesState& s);
void pes_fn_1409F44B0(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x60, kAskerMan = 0x04, kAskerTeams = 0x38, kRecordMotion = 0x04, kNext = 0x03, kTakesOver = 0x145;

struct Says {
  PesState& s;
  const uint64_t asker;
  uint64_t doing = 0, match = 0;

  uint8_t Kind(int motion) { return CallFromPesFrame<uint8_t>(s, pes_fn_140A6E450, motion); }
  int HisMotion() {
    doing = pes::touch::AddressOf(pes::touch::DoingOf(s, At<uint32_t>(asker + kAskerMan)));
    return At<int8_t>(doing + 1);
  }
  uint32_t TicksSinceTouch() {
    match = pes::touch::Match();
    const uint64_t teams = At<uint64_t>(asker + kAskerTeams);
    const uint32_t tick = At<uint32_t>(match + pes::touch::kMatchTick);
    return tick - pes::touch::EventBack(s, teams, 0).tick;
  }
  float Frames() { return CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  int HisNext() { return At<int8_t>(doing + kNext); }
  bool TakesOver() { return At<uint8_t>(doing + kTakesOver) != 0; }
};

void Note(PesState& s) {
  const uint64_t asker = s.gpr[RCX], record = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Says says{s, asker};
  int32_t motion = At<int32_t>(record + kRecordMotion);
  const bool of_the_kind = pes::motion_note::Note(says, motion);
  if (of_the_kind) At<int32_t>(record + kRecordMotion) = motion;
  s.gpr[RSP] = entry;
  s.gpr[RAX] = of_the_kind;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F44B0, Note, 1)
