// Where a man without the ball's orders stands against the man he marks (0x140628400, the choice of the place 0x140623750 and the four
// functions beside it).
#pragma once
#include "../marking/marking.hpp"

namespace pes::mark_place {

// 0x140628400: every frame, after the marking. Nothing while the period's frame has not come.
void PlaceMarkers(PesState& s, marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t period, uint32_t phase);
// 0x140625E00: the x of the place, held between two depths. `ahead` and `flag_cell` are PES's own addresses of the man's way and of the flag.
float BlendAlong(PesState& s, marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t man, uint64_t ahead, float rate, bool flag,
                 uint64_t flag_cell, float spot, float place_x, float place_z);
// 0x1406276B0: the z of the place, and with it the x once more. `target_cell` is PES's address of the man marked.
void BlendAcross(PesState& s, marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t man, uint64_t target_cell, float rate,
                 float z, float& x_cell, float& z_cell, bool danger);
// 0x1406216A0 and the two under it: of 100, how far he follows his man out of the formation.
float Rate(PesState& s, const marking::Side& side, uint64_t team, uint64_t man_cell, uint64_t target_cell, float ahead_frames, float& cell, bool danger);
void RateAtAFreeKick(PesState& s, const marking::Side& side, uint32_t man, uint32_t target, float& rate);
void RateAtAThrowIn(PesState& s, const marking::Side& side, uint64_t target_cell, float& rate);
// 0x140622A80: the x the formation lets him have. 0x140625A70: our last line as it stands. 0x140625B60: a corner or free kick just taken.
// 0x1406228E0: where he stands when his man takes a corner.
float FormationDepth(PesState& s, const marking::Side& side, uint64_t team, uint64_t man_cell, float back_line_x);
float BackLineNow(PesState& s, const marking::Side& side);
bool SetKickJustTaken(PesState& s, const marking::Side& side);
void PlaceForTheirCornerTaker(PesState& s, const marking::Side& side, uint32_t man, float& x, float& z);
// 0x140623750: the place against his man.
void Choose(PesState& s, marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t man, carrier::Vec3& out);
// 0x140625BF0: whether he has the man he marks in view; if so it is noted for the team.
bool Sees(PesState& s, uint64_t team, uint32_t man, uint32_t target);
// 0x1406291F0: keeps for him the man he marked, that man's run and the place found.
void Remember(PesState& s, marking::Marking& marking, int k, uint32_t target, const carrier::Vec3& place);
// 0x140628980: his man not looked at, he goes on as that man last ran.
void FollowTheRun(PesState& s, const marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t man, uint32_t target);
// 0x140628C80: his side has the ball and he keeps a man: goal side of him, a few metres off.
void WithTheBall(PesState& s, const marking::Marking& marking, const marking::Side& side, uint64_t team, uint32_t man, uint32_t target);

}  // namespace pes::mark_place
