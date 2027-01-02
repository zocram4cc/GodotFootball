// Between PES's match and rule.hpp: (the man's object, who, the order record)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(141E532D0) X(140A62FE0) X(140A3E7D0) X(140A60300) X(140A85070) X(140A66FF0) X(140A6E6B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x58;
constexpr uint64_t kWhoPlayer = 0x04, kWhoMatch = 0x38, kMatchScene = 0xE0, kTeamFlag = 0x255, kPlayFrame = 0x1198;
constexpr uint64_t kManPads = 0x7E0, kPadsTable = 0x68, kMainControllers = 0x180, kPadShows = 0x10;

class Man {
 public:
  Man(PesState& s, uint64_t man, uint64_t who, uint64_t order) : s_(s), man_(man), who_(who), order_(order), me_(At<uint32_t>(who + kWhoPlayer)) {}

  void Look() {
    play_ = At<uint64_t>(Main() + kMainMatch);
    scene_ = At<uint64_t>(At<uint64_t>(who_ + kWhoMatch) + kMatchScene);
    const uint32_t side = int32_t(me_) >= kTeamSize && int32_t(me_) < kPlayers;
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side);
  }
  float FramesASecond() { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  uint32_t Frame() const { return At<uint32_t>(play_ + kPlayFrame); }
  bool SceneSaysOver() {
    uint64_t his = CallFromPesFrame<uint64_t>(s_, pes_fn_140A62FE0, At<uint64_t>(who_ + kWhoMatch), me_);
    uint64_t room[2] = {};
    const uint64_t entry = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E7D0, scene_, AddressOf(room), 0);
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A60300, entry, AddressOf(his)) != 0;
  }
  bool TeamFlag() const { return At<uint8_t>(team_ + kTeamFlag) != 0; }
  void TakeBack() { CallFromPesFrame(s_, pes_fn_140A85070, order_ + 4); }
  int PadShows() {
    const uint64_t table = At<uint64_t>(At<uint64_t>(man_ + kManPads) + kPadsTable);
    const uint64_t controllers = At<uint64_t>(Main() + kMainControllers);
    if (me_ > 21) return -1;
    uint32_t i = 0;
    while (i < uint32_t(kControllers) && At<Controller>(controllers + uint64_t(i) * sizeof(Controller)).player != me_) ++i;
    if (i >= uint32_t(kControllers)) return -1;
    const uint64_t pad = CallFromPesFrame<uint64_t>(s_, pes_fn_140A66FF0, table, i);
    if (pad == 0) return -1;
    shows_ = pad + kPadShows;
    const uint8_t byte = At<uint8_t>(shows_);
    return byte < 248 ? byte & 127 : -1;
  }
  int SecondReading() { return CallFromPesFrame<uint8_t>(s_, pes_fn_140A6E6B0, shows_); }

 private:
  PesState& s_;
  const uint64_t man_, who_, order_;
  const uint32_t me_;
  uint64_t play_ = 0, scene_ = 0, team_ = 0, shows_ = 0;
};

void NoteTheOrder(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  const uint64_t order = s.gpr[R8];
  Man he(s, s.gpr[RCX], s.gpr[RDX], order);
  s.gpr[RSP] = entry - kFrame;
  pes::orders_by_button::Note(he, {}, At<pes::orders_by_button::Order>(order));
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14092F390, NoteTheOrder, {s.gpr[R8], 0x14})
