// Between PES's match and renew.hpp.
#include <cmath>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "renew.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A92D40) X(141E532D0) X(140A6C6D0) X(14043A0A0) X(140A401C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::renew_action;
using pes::At;
using pes::carrier::AddressOf;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kData = 0x1436F3DC8, kCtxMan = 0x04, kCtxTeams = 0x38, kTeamsAnalysis = 0x18, kBallX = 0x2482C, kBallZ = 0x24834;
constexpr uint64_t kPlayerX = 0x55C, kPlayerZ = 0x564, kPlayerFacing = 0x554, kTeamHeading = 0x250, kTeamActions = 0xA2A0;
constexpr uint64_t kTeamRunRecords = 41676, kRunRecordBytes = 52;
constexpr uint64_t kStateAction = 0x874, kStateKind = 0x878, kStateOther = 0x1978;
constexpr float kTurn = 6.2831854820251465f, kDegrees = 57.2957763671875f;

struct RenewInPes : Questions {
  PesState& s;
  const uint64_t ctx, state;
  const uint32_t man, place;
  uint64_t player = 0, analysis = 0, team = 0;
  float team_heading = 0;

  RenewInPes(PesState& st, uint64_t c, uint64_t state_) : s(st), ctx(c), state(state_), man(At<uint32_t>(c + kCtxMan)),
                                                          place(man < 22 ? man % 11 : 0) {
    player = Player();
    analysis = At<uint64_t>(At<uint64_t>(ctx + kCtxTeams) + kTeamsAnalysis);
    team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), int32_t(man) >= 11 && int32_t(man) < 22 ? 1 : 0);
    team_heading = At<float>(team + kTeamHeading);
  }
  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Player() { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), man); }
  float Degrees(float dx, float dz) {
    float turn = pes::CallFromPesFrame<float>(s, pes_fn_140A92D40, dx, dz);
    if (0.0f > turn) turn += kTurn;
    return turn * kDegrees;
  }
  float Apart(float a, float b) { return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, a, b)); }

  float HeadingFromBall() override {
    const float z = At<float>(player + kPlayerZ), bz = At<float>(analysis + kBallZ);
    const float x = At<float>(player + kPlayerX), bx = At<float>(analysis + kBallX);
    return z != bz || x != bx ? Degrees(x - bx, z - bz) : 0.0f;
  }
  float HeadingMoving() override {
    const uint64_t again = Player();
    const float fps = pes::CallFromPesFrame<float>(s, pes_fn_141E532D0);
    alignas(16) float run[4] = {};
    const uint64_t out = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, again, AddressOf(run), Numbers{}.pace_m_s / fps);
    const float z = At<float>(out + 8), x = At<float>(out);
    return z != 0.0f || x != 0.0f ? Degrees(x, z) : 0.0f;
  }
  int32_t StateKind() override { return At<int32_t>(state + kStateKind); }
  float OffTeamHeading(float heading) override { return Apart(team_heading, heading); }
  float OffFacing(float heading) override {
    const uint64_t again = Player();
    return Apart(heading, At<float>(again + kPlayerFacing));
  }
  int32_t Action() override { return At<int32_t>(state + kStateAction); }
  int32_t Other() override { return At<int32_t>(state + kStateOther); }
  int32_t TeamAction() override { return place < 11 ? At<int32_t>(team + kTeamActions + 4 * place) : 0; }
  uint64_t record = 0;
  uint32_t RunFor() override {
    record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A401C0, team + kTeamRunRecords + kRunRecordBytes * place, 0);
    return At<uint32_t>(record + 8) - At<uint32_t>(record + 4);
  }
  uint32_t Frames(float seconds) override {
    return uint32_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * seconds + 0.5f));
  }
};

// (context, state) -> whether
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x98;  // three registers and 0x80 bytes
  const uint64_t ctx = s.gpr[RCX], state = s.gpr[RDX];
  s.gpr[RSP] -= kBelow;
  RenewInPes questions(s, ctx, state);
  const bool may = MayRenew(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140928440, Ask, 1)
