// Between PES's match and request.hpp (0x1406B3DB0, 0x1406B3E40, 0x1406B3EE0, 0x1406B3F70, 0x1406B43E0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "request.hpp"

void pes_fn_1406D9010(PesState& s);

namespace {

using pes::At;
using pes::Call;
using pes::CallFromPesFrame;
using pes::order_makers::Numbers;
using pes::order_makers::Request;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x58;    // PES's stack below its caller's
constexpr uint64_t kRequest = 0x30;  // lent to the maker
constexpr uint64_t kMakers = 3136, kMake = 0x60;
// The further arguments, from the stack pointer at entry.
constexpr uint64_t kArgNumber = 0x28, kArgFirst = 0x30, kArgSecond = 0x38;

// (who asks, the man's motion, a word, a place, a number[, two bytes]) -> the maker's answer
void Make(PesState& s, uint32_t kind, bool with_bytes) {
  const uint64_t entry = s.gpr[RSP], asker = s.gpr[RCX], second = s.gpr[RDX], third = s.gpr[R8], place = s.gpr[R9];
  Request& request = At<Request>(entry - kFrame + kRequest);
  request.x = At<float>(place);
  request.y = At<float>(place + 4);
  request.z = At<float>(place + 8);
  request.number = At<float>(At<uint64_t>(entry + kArgNumber));
  request.first = with_bytes ? At<uint8_t>(entry + kArgFirst) : 0;
  request.second = with_bytes ? At<uint8_t>(entry + kArgSecond) : 0;
  s.gpr[RSP] = entry - kFrame;
  const uint64_t maker = CallFromPesFrame<uint64_t>(s, pes_fn_1406D9010, asker + kMakers, kind);
  const auto make = pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(maker) + kMake)).fn;
  CallFromPesFrame(s, make, maker, asker, second, third, entry - kFrame + kRequest);
  s.gpr[RSP] = entry;  // rax is the maker's own
}

void Make3db0(PesState& s) { Make(s, Numbers{}.at_3db0, false); }
void Make3e40(PesState& s) { Make(s, Numbers{}.at_3e40, true); }
void Make3ee0(PesState& s) { Make(s, Numbers{}.at_3ee0, false); }
void Make3f70(PesState& s) { Make(s, Numbers{}.at_3f70, false); }
void Make43e0(PesState& s) { Make(s, Numbers{}.at_43e0, false); }

}  // namespace

PES_REPLACE_ORDERS(1406B3DB0, Make3db0)
PES_REPLACE_ORDERS(1406B3E40, Make3e40)
PES_REPLACE_ORDERS(1406B3EE0, Make3ee0)
PES_REPLACE_ORDERS(1406B3F70, Make3f70)
PES_REPLACE_ORDERS(1406B43E0, Make43e0)
