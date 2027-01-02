// Between PES's match and rating.hpp.
#include <bit>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "../carrier_memory.hpp"
#include "rating.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A3B250) X(140A3AF60) X(141B59E20) X(1408C7580) X(1408CB190) X(1408CB0E0) X(1408CAFA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kNoneId = 0x14351AE30, kNoneValue = 0x14351AE34;  // what 0x140A3B250 answers for nobody
constexpr uint64_t kFrame = 0x38, kScratch = 0x40, kMatchKind = 0x1168;

class PesMatch final : public pes::position_rating::Match {
 public:
  PesMatch(PesState& s, uint64_t info, uint64_t name) : s_(s), info_(info), name_(name) {}

  float Level(uint32_t position) override { return float(uint16_t(Ask<uint32_t>(pes_fn_1408C7580, info_, position))); }
  bool FullAt(uint32_t position) override { return Ask<bool>(pes_fn_1408CB190, name_, position); }
  bool PartAt(uint32_t position) override { return Ask<bool>(pes_fn_1408CB0E0, name_, position); }
  uint8_t Has8CAFA0(uint32_t position) override { return Ask<uint8_t>(pes_fn_1408CAFA0, name_, position); }
  bool Flag26() override { return (At<uint32_t>(name_ + 0x40) >> 26 & 1) != 0; }
  int MatchKind1168() override {
    return At<int32_t>(At<uint64_t>(At<uint64_t>(pes::carrier::kMatchMain) + pes::carrier::kMainMatch) + kMatchKind);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  uint64_t info_, name_;
};

// (record, side, man, position)
void Rate(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint32_t man = uint32_t(s.gpr[R8]), position = uint32_t(s.gpr[R9]);
  s.wr(out, 255, 8);
  s.wr(out + 0xC, 0, 4);
  s.wr(out + 8, 0, 1);
  if (side >= 2 || man - 11 > 28) return;

  s.gpr[RSP] -= kFrame;
  const uint64_t people = CallFromPesFrame<uint64_t>(s, pes_fn_140A489D0, At<uint64_t>(pes::carrier::kMatchMain), side);
  const uint64_t id = CallFromPesFrame<uint64_t>(s, pes_fn_140A3B250, people, s.gpr[RSP] + kScratch, man);
  const int32_t value = At<int32_t>(id + 4);
  const bool nobody = value == At<int32_t>(kNoneValue) && (value == 0 || At<uint16_t>(id) == At<uint16_t>(kNoneId));
  if (!nobody) {
    const uint64_t record = CallFromPesFrame<uint64_t>(s, pes_fn_140A3AF60, people, man);
    const uint64_t base = CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, record);
    s.wr(out, man, 4);
    const uint64_t info = CallFromPesFrame<uint64_t>(s, pes_fn_141B59E20, record);
    PesMatch match(s, info, base + 8);
    const float level = match.Level(position);
    s.wr(out + 0xC, std::bit_cast<uint32_t>(level), 4);
    s.wr(out + 4, match.FullAt(position), 1);
    s.wr(out + 5, match.Has8CAFA0(position), 1);
    pes::position_rating::Rate(match, position, {At<uint8_t>(out + 4), At<uint8_t>(out + 5), At<uint8_t>(out + 6), At<uint8_t>(out + 7),
                                                 At<uint8_t>(out + 8), At<float>(out + 0xC)});
  }
  s.gpr[RSP] += kFrame;
}

}  // namespace

PES_REPLACE(140522970, Rate, {s.gpr[RCX], 16})
