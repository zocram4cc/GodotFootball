// Between PES's match and nearest.hpp. 0x140A4EEF0 is (unused, side, point, bearing, cone, least, most) -> a man's number, 255 for nobody.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "nearest.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140439E50) X(140A4C4E0) X(141E53540)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::ring_man::Vec3;

enum { RAX = 0, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFifth = 0x28, kSixth = 0x30, kSeventh = 0x38;
constexpr uint64_t kFrame = 0x200, kBearingAt = 0x40, kHalfAt = 0x48, kListAt = 0x60, kEntryBytes = 8;
constexpr uint64_t kByValue = 0x142132000;  // PES's order of the list's entries, handed to its sort

class Asked : public pes::ring_man::Match {
 public:
  Asked(PesState& s, uint64_t cone) : s_(s), cone_(cone) {
    for (uint32_t i = 0; i < pes::ring_man::kTeamSize; ++i) At<uint64_t>(Slot(kListAt) + kEntryBytes * i) = pes::ring_man::kNobody;
  }

  bool Where(uint32_t player, Vec3& at) override {
    const uint64_t motion = Ask<uint64_t>(pes_fn_140A48A10, pes::touch::Main(), player);
    if (motion == 0) return false;
    record_ = &At<pes::touch::Motion>(motion).at;
    at = *record_;
    return true;
  }
  float BearingTo(const Vec3& from, uint32_t) override {
    return At<float>(Ask<uint64_t>(pes_fn_140439E50, Slot(kBearingAt), pes::touch::AddressOf(from), pes::touch::AddressOf(*record_)));
  }
  float HalfWidth() override {
    return At<float>(Ask<uint64_t>(pes_fn_140A4C4E0, cone_, Slot(kHalfAt), pes::ring_man::kWidthArgument));
  }
  void Enter(uint32_t number, uint32_t player, float value) override {
    At<uint32_t>(Slot(kListAt) + kEntryBytes * number) = player;
    At<float>(Slot(kListAt) + kEntryBytes * number + 4) = value;
  }
  uint32_t FirstSorted() override {
    Ask<void>(pes_fn_141E53540, Slot(kListAt), uint64_t{pes::ring_man::kTeamSize}, kEntryBytes, kByValue);
    return At<uint32_t>(Slot(kListAt));
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Slot(uint64_t at) const { return s_.gpr[RSP] + at; }

  PesState& s_;
  const uint64_t cone_;
  const Vec3* record_ = nullptr;
};

void Run(PesState& s) {
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint64_t point = s.gpr[R8], bearing = s.gpr[R9], entry = s.gpr[RSP];
  const uint64_t cone = At<uint64_t>(entry + kFifth);
  const float least = At<float>(entry + kSixth), most = At<float>(entry + kSeventh);
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, cone);
  const uint32_t man = pes::ring_man::Nearest(match, side, At<Vec3>(point), At<float>(bearing), least, most);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(140A4EEF0, Run, 4)
