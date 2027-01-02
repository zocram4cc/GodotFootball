// Between PES's match and taken.hpp.
#include <cmath>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "taken.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A10) X(140A48A30) X(140A4F1E0) X(140A62180) X(1405A4830) X(14043A0A0) X(140439EF0) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::run_point;
using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kData = 0x1436F3DC8, kDataField = 0x2AA8, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kTeamsAnalysis = 0x18, kAnalysisBallX = 0x2482C, kAnalysisBallZ = 0x24834;
constexpr uint64_t kAskedSide = 0x00, kAskedHeading = 0x08, kAskedDistance = 0x14;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamPlaceSpots = 0x4B4C, kPlayerPosition = 0x55C;

struct TakenInPes : Questions {
  PesState& s;
  const uint64_t teams, asked, point;
  const uint32_t man;
  uint64_t analysis = 0, player = 0;
  uint8_t forward = 0;
  float heading = 0;

  TakenInPes(PesState& state, uint64_t t, uint64_t a, uint32_t man_, uint64_t p) : s(state), teams(t), asked(a), point(p), man(man_) {
    analysis = At<uint64_t>(teams + kTeamsAnalysis);
    player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), man);
    forward = At<uint8_t>(Team() + kTeamForward);
  }
  uint64_t Data() { return s.rd(kData, 8); }
  uint32_t SideAsked() { return At<uint32_t>(asked + kAskedSide); }
  uint64_t Team() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), SideAsked()); }
  float Apart(float a, float b) { return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b)); }

  bool Zoned() override {
    const bool zoned = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A4F1E0, player + kPlayerPosition, forward) != 0;
    heading = At<float>(Team() + kTeamHeading);
    return zoned;
  }
  float DistanceSquared() override { return At<float>(asked + kAskedDistance); }
  int Asks62180() override { return pes::CallFromPesFrame<int32_t>(s, pes_fn_140A62180, teams, SideAsked(), 1); }
  bool Asks5A4830() override { return pes::CallFromPesFrame<bool>(s, pes_fn_1405A4830, teams, man, 0, 1); }
  float TurnedFrom() override { return Apart(heading, At<float>(asked + kAskedHeading)); }
  float HisZ() override { return At<float>(player + kPlayerPosition + 8); }
  float PointZ() override { return At<float>(point + 8); }
  float BallZ() override { return At<float>(analysis + kAnalysisBallZ); }
  float BoxHalfWidth() override { return At<float>(At<uint64_t>(Data() + kDataField) + kFieldBoxHalfWidth); }
  float OffThePoint() override {
    const float way = pes::CallFromPesFrame<float>(s, pes_fn_140439EF0, player + kPlayerPosition, point);
    return Apart(heading, way);
  }
  float TurnedBack() override { return Apart(At<float>(asked + kAskedHeading), heading); }
  bool PastTheBall(float margin) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A4C720, At<float>(analysis + kAnalysisBallX), At<float>(player + kPlayerPosition),
                                          forward, margin) != 0;
  }
  float PlaceZ() override { return At<float>(Team() + kTeamPlaceSpots + 8 + 12 * (man <= 21 ? man % 11 : 0)); }
};

// (both teams, asked {side, heading, squared distance}, man, point) -> whether the point is taken
void TakenOf(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // five registers and 0x50 bytes
  const uint64_t teams = s.gpr[RCX], asked = s.gpr[RDX], point = s.gpr[R9];
  const uint32_t man = uint32_t(s.gpr[R8]);
  s.gpr[RSP] -= kBelow;
  TakenInPes questions(s, teams, asked, man, point);
  const bool taken = Taken(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = taken;
}

}  // namespace

PES_REPLACE_ANSWERS(14065FF20, TakenOf, 1)
