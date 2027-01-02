// Between PES's match and two.hpp. 0x14063FBC0 is (unused, side, first, second) and answers nothing.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "two.hpp"

void pes_fn_140A79640(PesState& s);

namespace {

using pes::At;

enum { RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x138, kListAt = 0x20;  // PES's own room below its caller, and its list in it
constexpr uint64_t kEntries = 0x00, kEntryBytes = 8, kCounts = 0xB0, kPlaces = 0xB2;  // PES's list of all men by a value

class Asked : public pes::two_deepest::Match {
 public:
  Asked(PesState& s, int side) : s_(s), side_(side), list_(s.gpr[RSP] + kListAt) {
    forward_ = At<int8_t>(pes::CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, pes::touch::Main(), side_) + pes::touch::kTeamForward);
    match_ = pes::touch::Match();
    for (uint64_t i = 0; i < pes::two_deepest::kPlayers; ++i) At<uint64_t>(list_ + kEntries + kEntryBytes * i) = pes::two_deepest::kNobody;
    std::memset(reinterpret_cast<void*>(list_ + kCounts), 0, 2);
    std::memset(reinterpret_cast<void*>(list_ + kPlaces), 10, pes::two_deepest::kPlayers);
  }

  bool IsOnThePitch(uint32_t player) override { return (uint32_t(player) <= 21 && At<uint8_t>(match_ + pes::touch::kMatchOnPitch + player) != 0); }
  float Along(uint32_t player) override {
    const uint64_t motion = pes::CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, pes::touch::Main(), player);
    return float(forward_) * At<pes::touch::Motion>(motion).at.x;
  }
  void Enter(uint32_t player, float along) override {
    const uint32_t team = player >= pes::two_deepest::kTeamSize;
    const uint8_t count = At<uint8_t>(list_ + kCounts + team);
    const uint64_t entry = list_ + kEntries + kEntryBytes * uint8_t(count + team * pes::two_deepest::kTeamSize);
    At<uint32_t>(entry) = player;
    At<float>(entry + 4) = along;
    At<uint8_t>(list_ + kCounts + team) = uint8_t(count + 1);
  }
  void Sort() override { pes::CallFromPesFrame<void>(s_, pes_fn_140A79640, list_, 0); }
  uint32_t AtRank(uint32_t rank) override {
    // Signed, as PES: a side below nought indexes below the list.
    const uint64_t at = side_ < 2 ? uint64_t(int64_t(side_) * pes::two_deepest::kTeamSize) + rank : 0;
    return At<uint32_t>(list_ + kEntries + kEntryBytes * at);
  }

 private:
  PesState& s_;
  const int side_;
  const uint64_t list_;
  int8_t forward_ = 0;
  uint64_t match_ = 0;
};

void Run(PesState& s) {
  const int32_t side = int32_t(s.gpr[RDX]);
  const uint64_t first = s.gpr[R8], second = s.gpr[R9], entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Asked match(s, side);
  pes::two_deepest::TwoDeepest(match, side, At<uint32_t>(first), At<uint32_t>(second));
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14063FBC0, Run, {s.gpr[R8], 4}, {s.gpr[R9], 4})
