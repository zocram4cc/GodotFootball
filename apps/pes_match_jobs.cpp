#include <cstdint>

#include "pes_dispatch.hpp"
#include "pes_state.hpp"

// PES packs and unpacks a replay's recordings on two threads (0x141B3A100), which nobody runs here: whoever waited for one waited for ever, as the
// replay after a late card did. Here the threads' work is done when somebody asks whether a job still runs, and the answer comes from the job, not
// from its event.
void __wrap_job_runs(PesState& s) __asm__("__wrap__Z16pes_fn_141B3BD20R8PesState");

namespace {

constexpr int RAX = 0, RCX = 1, RSP = 4;
constexpr uint64_t kThreads[] = {0x1437F05F0, 0x1437F05F8}, kFirst = 0x50, kTail = 0x58;  // the threads' objects, and their lists
constexpr uint64_t kNext = 0x10, kReferences = 0x08, kFinished = 0x60;                       // of a job
// A job's functions. The first thread (0x141B3A3D0) begins it and, if there is work, hands it to the second (0x141B3A3B0), which does it.
constexpr uint64_t kDelete = 0x00, kGivenUp = 0x40, kDrop = 0x48, kBegin = 0x50, kWork = 0x58, kHasWork = 0x60;

uint64_t Call(PesState& s, uint64_t object, uint64_t function) {
  constexpr uint64_t kRoom = 0x40;
  s.gpr[RSP] -= kRoom;
  s.wr(s.gpr[RSP], 0, 8);
  s.gpr[RCX] = object;
  const uint64_t va = s.rd(s.rd(object, 8) + function, 8);
  const PesDispatch found = pes_dispatch_lookup(va);
  if (!found.fn) pes_dispatch_missing(va);
  found.fn(s);
  s.gpr[RSP] += kRoom;
  return s.gpr[RAX];
}

void Work(PesState& s, uint64_t thread, bool begins) {
  uint64_t job = s.rd(thread + kFirst, 8);
  s.wr(thread + kFirst, 0, 8), s.wr(thread + kTail, thread + kFirst, 8);
  while (job) {
    if (uint32_t(Call(s, job, kGivenUp))) {
      Call(s, job, kDrop);
    } else {
      if (begins) Call(s, job, kBegin);
      if (!begins || uint8_t(Call(s, job, kHasWork))) Call(s, job, kWork);
    }
    const uint64_t next = s.rd(job + kNext, 8), others = s.rd(job + kReferences, 4);  // how many hold it besides the thread
    s.wr(job + kReferences, others - 1, 4);
    if (!others) Call(s, job, kDelete);
    job = next;
  }
}

}  // namespace

void __wrap_job_runs(PesState& s) {
  const PesState before = s;
  for (const uint64_t& slot : kThreads)
    if (const uint64_t thread = s.rd(slot, 8)) Work(s, thread, &slot == kThreads);
  s = before;
  s.gpr[RAX] = !s.rd(s.gpr[RCX] + kFinished, 4);
}
