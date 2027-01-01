// Between PES's match and records.hpp: 0x14063C4B0, 0x14063C560, 0x14063C660, 0x14063C910, 0x14063C930.
#include <cstdint>
#include <cstring>

#include "../pes_replace.hpp"
#include "../pes_call.hpp"
#include "numbers.hpp"
#include "records.hpp"

void pes_fn_14063A370(PesState& s);
void pes_fn_140DD39D0(PesState& s);
void pes_fn_14063C9F0(PesState& s);

namespace {

using namespace pes::spot_records;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kViewFrame = 0x28;

void SwapTheSpots(PesState& s) { Swap(At<Spot>(s.gpr[RCX]), At<Spot>(s.gpr[RDX])); }

// (the view, the teams, a player) -> the view, made anew.
void MakeTheView(PesState& s) {
  const uint64_t entry = s.gpr[RSP], view = s.gpr[RCX], teams = s.gpr[RDX], player = s.gpr[R8];
  s.gpr[RSP] = entry - kViewFrame;
  std::memset(reinterpret_cast<void*>(view + kViewClearedFrom), 0, 4);
  std::memset(reinterpret_cast<void*>(view + kViewClearedOne), 0, 0x34 - kViewClearedOne);
  CallFromPesFrame(s, pes_fn_14063A370, view + kViewPartOne);
  CallFromPesFrame(s, pes_fn_140DD39D0, view + kViewPartOther);
  CallFromPesFrame(s, pes_fn_14063C9F0, view, teams, player);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = view;
}

void PutOnTheGround(PesState& s) { At<Ground>(s.gpr[RCX]) = OnTheGround(At<Vec3>(s.gpr[RDX])); }

void LiftFromTheGround(PesState& s) {
  At<Vec3>(s.gpr[RDX]) = FromTheGround(At<Ground>(s.gpr[RCX]));
  s.gpr[RAX] = s.gpr[RDX];
}

void NthSpot(PesState& s) {
  const uint64_t list = s.gpr[RCX];
  const uint32_t nth = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = nth < At<uint32_t>(list) ? list + offsetof(Spots, spot) + uint64_t(nth) * sizeof(Spot) : kNoSpot;
}

}  // namespace

PES_REPLACE(14063C4B0, SwapTheSpots, {s.gpr[RCX], sizeof(pes::spot_records::Spot)}, {s.gpr[RDX], sizeof(pes::spot_records::Spot)})
PES_REPLACE_ANSWERS(14063C560, MakeTheView, 8, {s.gpr[RCX], 0x34})
PES_REPLACE(14063C660, PutOnTheGround, {s.gpr[RCX], 8})
PES_REPLACE_ANSWERS(14063C910, LiftFromTheGround, 8, {s.gpr[RDX], 12})
PES_REPLACE_ANSWERS(14063C930, NthSpot, 8)
