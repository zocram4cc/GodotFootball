// The question in PES's memory: stands for the translated 0x1409F4A30.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "man_view.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(140A6E5E0) X(1409F8A50)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::man_view;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };

constexpr uint64_t kSelfMan = 4, kRecordState = 4, kViewAt = 0x874, kKeptB = 0x744, kKeptA = 0x748, kKeptC = 0x74C;
constexpr uint64_t kFrame = 8 + 96, kQuestionBelow = 8 + 0x40;

class Reader {
 public:
  Reader(PesState& s, uint64_t self, uint64_t view, uint64_t record, uint64_t entry)
      : s_(s), self_(self), view_(view), record_(record), entry_(entry) {
    info_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48910, carrier::Main(), At<uint32_t>(self + kSelfMan));
  }
  bool RecordSaysSo() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E5E0, At<uint32_t>(record_ + kRecordState)); }
  bool StateSaysSo() { return CallFromPesFrame<bool>(s_, pes_fn_140A6E5E0, int(At<int8_t>(info_ + 1))); }
  void Ask(Question& question) {  // the question lies on PES's stack
    const uint64_t at = entry_ - kQuestionBelow;
    At<Question>(at) = question;
    CallFromPesFrame(s_, pes_fn_1409F8A50, self_, view_ + kViewAt, view_, at);
    question = At<Question>(at);
  }
  void Keep(const Kept& kept) {
    At<float>(record_ + kKeptB) = kept.b;
    At<uint32_t>(record_ + kKeptA) = kept.a;
    At<uint8_t>(record_ + kKeptC) = kept.c;
    At<uint8_t>(record_ + kKeptC + 1) = kept.d;
    At<uint8_t>(record_ + kKeptC + 2) = kept.e;
  }

 private:
  PesState& s_;
  uint64_t self_, view_, record_, entry_, info_ = 0;
};

// (the object, the view, the man's record)
void RefreshTheView(PesState& s) {
  const uint64_t self = s.gpr[RCX], view = s.gpr[RDX], record = s.gpr[R8], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Reader he(s, self, view, record, entry);
  const bool said = RefreshTheMansView(he, Numbers{});
  s.gpr[RSP] = entry;
  s.gpr[RAX] = said;
}

}  // namespace

PES_REPLACE_ANSWERS(1409F4A30, RefreshTheView, 1, {s.gpr[R8] + kKeptB, 11})
