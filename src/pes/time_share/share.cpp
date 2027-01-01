// UNPROVEN: not built, not compared.
#include "share.hpp"

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140A6BD80(PesState& s);

namespace pes::time_share {

using pes::carrier::AddressOf;

void Write(PesState& s, uint64_t record, int32_t which) {
  constexpr float kMost = 0.4f, kShort = 3000, kLong = 6000;  // of the share; seconds: 50 and 100 minutes
  for (uint32_t k = 0; k < kCount; ++k) {
    alignas(16) uint32_t minutes[4] = {}, seconds[4] = {};
    pes::CallFromPesFrame(s, pes_fn_140A6BD80, At<float>(record + kTime), AddressOf(minutes), AddressOf(seconds));
    const float share = (float(minutes[0]) * 60.0f + float(seconds[0])) / (k == 4 || k == 5 ? kShort : kLong);
    const float kept = share > kMost ? kMost : 0.0f > share ? 0.0f : share;
    if (which != int32_t(k) && which != kCount) continue;
    const int32_t byte = int32_t(kept * 255.0f);
    At<uint8_t>(record + kShares + k) = byte < 255 ? uint8_t(byte) : uint8_t(255);
  }
}

}  // namespace pes::time_share
