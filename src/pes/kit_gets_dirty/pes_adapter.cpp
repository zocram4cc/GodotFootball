// Between PES's match and rule.hpp: (the man's own record of the match)
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) X(140A48910) X(141EBD880) X(141EBD7A0) X(141EB51A0) X(141EB51F0) X(140924DE0) X(14092AD40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using namespace pes::kit_gets_dirty;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x108;
constexpr uint64_t kPlayer = 0x18, kMotion = 0x7D8, kGroundFeet = 0x824, kGroundBody = 0x82C;
constexpr uint64_t kBefore = 0x1A430, kMarks = 0x1A454, kPlaces = 0x1A45C, kContacts = 0x1A280;
constexpr uint64_t kActionBody = 0x70, kActionLeft = 0x94, kActionRight = 0xA0;

struct Named {  // what 0x140924DE0 says of one contact
  uint32_t count;
  uint8_t place[6];
};

void MarkTheContacts(PesState& s, uint64_t man, const Numbers& n) {
  // the second argument is what PES still has in rdx: the motion data
  if (!CallFromPesFrame<bool>(s, pes_fn_141EBD880, man + kContacts, At<uint64_t>(man + kMotion))) return;
  uint32_t contact = 0;
  while (CallFromPesFrame<bool>(s, pes_fn_141EBD7A0, man + kContacts, AddressOf(contact))) {
    float at[4], way[4];
    CallFromPesFrame(s, pes_fn_141EB51A0, At<uint64_t>(man + kMotion), AddressOf(at), contact);
    CallFromPesFrame(s, pes_fn_141EB51F0, At<uint64_t>(man + kMotion), AddressOf(way), contact, 0);
    Named named{};
    CallFromPesFrame(s, pes_fn_140924DE0, man, contact, At<uint64_t>(man + kMotion), AddressOf(named), At<uint32_t>(man + kPlayer),
                     AddressOf(at), AddressOf(way));
    for (uint32_t i = 0; i < named.count; ++i) Dirtier(At<uint8_t>(man + kPlaces + named.place[i]), n);
  }
}

void DirtyTheKit(PesState& s) {
  const Numbers n;
  const uint64_t entry = s.gpr[RSP], man = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  const uint64_t action = CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Main(), At<uint32_t>(man + kPlayer));
  if (At<uint64_t>(man + kMotion) != 0 && action != 0) {
    const Point right = At<Point>(action + kActionRight), left = At<Point>(action + kActionLeft), body = At<Point>(action + kActionBody);
    Before& before = At<Before>(man + kBefore);
    Marks& marks = At<Marks>(man + kMarks);
    bool left_below, left_down, right_below, right_down, body_below, body_down;
    Below(At<float>(man + kGroundFeet), left, before.left, left_below, left_down);
    Below(At<float>(man + kGroundFeet), right, before.right, right_below, right_down);
    Below(At<float>(man + kGroundBody), body, before.body, body_below, body_down);
    if (!body_below) marks = {1, 1};  // up again: both places may be marked anew

    MarkTheContacts(s, man, n);

    if ((body_below && left_down) || (left_below && body_down)) {
      if (marks.ready_first != 0) {
        Dirtier(At<uint8_t>(man + kPlaces + 5), n);
        marks.ready_first = 0;
        CallFromPesFrame(s, pes_fn_14092AD40, man, n.first);
      }
    }
    if ((body_below && right_down) || (right_below && body_down)) {
      if (marks.ready_second != 0) {
        Dirtier(At<uint8_t>(man + kPlaces + 4), n);
        marks.ready_second = 0;
        CallFromPesFrame(s, pes_fn_14092AD40, man, n.second);
      }
    }
    before = {right, left, body};
  }
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(14092F6D0, DirtyTheKit)
