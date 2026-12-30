// Which men of a team PES counts as its defence, midfield and attack, and in what order across the pitch: 0x1405F9CD0 and the comparison it sorts by,
// 0x1405F6380. Everything here knows PES's calling convention and addresses. See README.md.
#include <cstring>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

void pes_fn_141E53540(PesState& s);  // the C library's qsort, as PES links it

namespace {

using namespace pes::men_by_lines;
using namespace pes::shape;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// Left before right; of two men level with each other, the one whose kind has the higher number stands further right. It never answers "equal":
// two men of one kind who are level are each "before" the other, and where they end up is the doing of PES's sort, which therefore has to be the one
// that runs.
int Order(const MenOfALine::Man& a, const MenOfALine::Man& b) {
  const float apart = a.across - b.across;
  if (apart == 0.0f) return a.kind > b.kind ? 1 : -1;
  return apart > 0.0f ? 1 : -1;
}

// Every man but the goalkeeper into the line of his kind, in the order of the team's places.
void Gather(const Shape& shape, int which_places, uint64_t team_copy, const uint8_t (&unwritten)[2], MenByLines& lines) {
  const Vec3(&places)[kTeamSize] = At<Vec3[2][kTeamSize]>(team_copy + kTeamPlacesMoved)[which_places];
  for (int place = 0; place < kTeamSize; ++place) {
    const int kind = shape.kinds[place];
    if (kind == 0) continue;
    MenOfALine& line = lines.line[LineOf(kind)];
    MenOfALine::Man& man = line.man[line.men++];
    man.place = uint8_t(place);
    man.kind = uint8_t(kind);
    std::memcpy(man.unknown_02, unwritten, sizeof(man.unknown_02));
    man.across = places[place].z - line.left;
    if (shape.IsOnThePitch(place)) ++line.on_the_pitch;
  }
}

// 0x1405F9CD0 (this, which of the two sets of places: 0 in play, 1 at a stoppage, team's copy, lines)
void SortMenByLines(PesState& s) {
  const Shape& shape = At<Shape>(s.gpr[RCX]);
  const int which_places = int32_t(s.gpr[RDX]);
  const uint64_t team_copy = s.gpr[R8];  // the sort's calls use these registers
  MenByLines& lines = At<MenByLines>(s.gpr[R9]);
  Gather(shape, which_places, team_copy, At<uint8_t[2]>(s.gpr[RSP] + kUnwrittenOfAMan), lines);
  for (MenOfALine& line : lines.line)
    Call(s, pes_fn_141E53540, reinterpret_cast<uint64_t>(line.man), uint64_t{line.men}, uint64_t{sizeof(MenOfALine::Man)}, kOrderOfMen);
  Bands& bands = BandsOf(team_copy, shape);
  for (int which = 0; which < kLines; ++which) {
    bands.line[which].men = lines.line[which].men;
    bands.line[which].on_the_pitch = lines.line[which].on_the_pitch;
  }
}

// 0x1405F6380 (man, man)
void OrderOfMen(PesState& s) {
  s.gpr[RAX] = uint32_t(Order(At<MenOfALine::Man>(s.gpr[RCX]), At<MenOfALine::Man>(s.gpr[RDX])));
}

}  // namespace

PES_REPLACE(1405F9CD0, SortMenByLines, {s.gpr[R9], sizeof(MenByLines)}, {s.gpr[R8] + pes::shape::kTeamBands, 2 * sizeof(pes::shape::Bands)})
PES_REPLACE_ANSWERS(1405F6380, OrderOfMen, sizeof(int32_t))
