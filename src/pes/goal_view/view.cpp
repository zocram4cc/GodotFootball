// UNPROVEN: not built, not compared.
#include "view.hpp"

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"

void pes_fn_140698320(PesState& s);
void pes_fn_140698910(PesState& s);
void pes_fn_140699610(PesState& s);

namespace pes::goal_view {

using pes::carrier::AddressOf;

void Clear(PesState& s, View& view) {
  view.age = -1.0f;
  view.unknown_174 = 0;
  view.first = 3;
  view.second = 3;
  view.flags = 0;
  constexpr float kSet[8] = {11, 12, 18, 24, 16, 22, 15, 40};
  for (int i = 0; i < 8; ++i) view.unknown_180[i] = kSet[i];
  for (Slot& slot : view.slots) pes::CallFromPesFrame(s, pes_fn_140698910, AddressOf(&slot));
}

void Make(PesState& s, View& view) {
  for (Slot& slot : view.slots) pes::CallFromPesFrame(s, pes_fn_140698320, AddressOf(&slot));
  pes::CallFromPesFrame(s, pes_fn_140699610, AddressOf(&view));
}

}  // namespace pes::goal_view
