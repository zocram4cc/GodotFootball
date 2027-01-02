// Between PES's match and pick.hpp (0x1405204D0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "pick.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A489D0) X(140A489F0) X(14124DAD0) X(140A3AF60) X(140A3B520) X(141B59E20) X(1408C7580)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x108;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kStateTakesPart = 0x1748, kStateAway = 0x175E;
constexpr uint64_t kTeamGroup = 0x4C00, kBodyRecordMark = 0x01;

class Side {
 public:
  Side(PesState& s, int side) : s_(s), side_(side) {}

  void LooksUpTheSide() {
    state_ = At<uint64_t>(At<uint64_t>(kPlayers) + kPlayersMatch);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, At<uint64_t>(kPlayers), uint32_t(side_));
    of_side_ = Ask<uint64_t>(pes_fn_140A489D0, At<uint64_t>(kPlayers), uint32_t(side_));
  }
  bool IsInPlay(int place) const { return Flag(kStateTakesPart, place); }
  bool IsAway(int place) const { return Flag(kStateAway, place); }
  int Group(int place) const { return At<int32_t>(team_ + kTeamGroup + place * 4); }
  bool IsMarkedInRecord(int place) {
    const uint64_t body = Ask<uint64_t>(pes_fn_140A489F0, At<uint64_t>(kPlayers), uint32_t(side_ * 11 + place));
    return At<uint8_t>(Ask<uint64_t>(pes_fn_14124DAD0, body) + kBodyRecordMark) != 0;
  }
  bool Value(int place, uint16_t& value) {
    const uint64_t one = Ask<uint64_t>(pes_fn_140A3AF60, of_side_, uint32_t(place));
    if (!Ask<bool>(pes_fn_140A3B520, one)) return false;
    const uint64_t of_him = Ask<uint64_t>(pes_fn_141B59E20, one);
    value = uint16_t(Ask<uint32_t>(pes_fn_1408C7580, of_him, 0u));
    return true;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  // A side's man: false for a number outside the pitch's.
  bool Flag(uint64_t table, int place) const {
    const uint32_t man = uint32_t(side_ * 11 + place);
    return man <= 21 && At<uint8_t>(state_ + table + man) != 0;
  }

  PesState& s_;
  const int side_;
  uint64_t state_ = 0, team_ = 0, of_side_ = 0;
};

// (not read, the side) -> the place, or 255
void PickThePlace(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, int32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const int place = pes::pick_place::Pick(side);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = uint32_t(place);
}

}  // namespace

PES_REPLACE_ANSWERS(1405204D0, PickThePlace, 4)
