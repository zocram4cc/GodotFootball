// Between PES's match and spot.hpp.
#include <cmath>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "spot.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48910) X(140A6E340) X(140A48A10) X(140A4C720) X(140458740) X(14043A0A0) X(140A6C6D0) X(14043C430) X(141E532D0) X(140643F50)  \
  X(140A4C9A0) X(14059F9A0) X(1406405C0) X(140A4E720) X(1405A3080) X(1405969B0) X(140A71560) X(140A7B2C0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::cutback_spot;
using pes::At;
using pes::carrier::AddressOf;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kData = 0x1436F3DC8, kDataMatch = 0x270, kDataField = 0x2AA8, kMatchOnPitch = 0x1748;
constexpr uint64_t kAskedTeams = 0x00, kAskedTeam = 0x08, kAskedSide = 0x18, kTeamsAnalysis = 0x18;
constexpr uint64_t kBall = 0x2482C, kLanes = 152440, kPlayer = 0x55C, kBodyMotion = 0x1;
constexpr uint64_t kTeamHeading = 0x250, kTeamForward = 0x254, kTeamShape = 0xC48, kTeamPlaceKinds = 0x4C00, kTeamByte = 0x87CC;

struct SpotInPes : Questions {
  PesState& s;
  const uint64_t asked, teams, team;
  const uint32_t man;
  const uint8_t forward;
  uint64_t player = 0, ball = 0;
  uint32_t excused = 0;
  float heading = 0;
  alignas(16) float spot[4] = {};

  SpotInPes(PesState& state, uint64_t a, uint32_t man_)
      : s(state), asked(a), teams(At<uint64_t>(a + kAskedTeams)), team(At<uint64_t>(a + kAskedTeam)), man(man_),
        forward(At<uint8_t>(At<uint64_t>(a + kAskedTeam) + kTeamForward)) {}

  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Player(uint32_t number) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), number); }
  float Fps() { return pes::CallFromPesFrame<float>(s, pes_fn_141E532D0); }
  int32_t SideAsked() { return At<int32_t>(asked + kAskedSide); }

  bool MotionRefuses() override {
    const uint64_t body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), man);
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A6E340, int64_t(At<int8_t>(body + kBodyMotion)));
  }
  void ReadHim() override {
    player = Player(man);
    ball = At<uint64_t>(teams + kTeamsAnalysis) + kBall;
  }
  bool Beyond(float margin) override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A4C720, At<float>(ball), At<float>(player + kPlayer), forward, margin) != 0;
  }
  Point Him() override { return {At<float>(player + kPlayer), At<float>(player + kPlayer + 8)}; }
  Point Ball() override { return {At<float>(ball), At<float>(ball + 8)}; }
  float Turned() override {
    heading = At<float>(team + kTeamHeading);
    const float fps = Fps();
    const float goes = pes::CallFromPesFrame<float>(s, pes_fn_140458740, player, Numbers{}.pace_m_s / fps);
    return std::fabs(pes::CallFromPesFrame<float>(s, pes_fn_14043A0A0, heading, goes));
  }
  bool Faster(float than) override {
    alignas(16) float run[4] = {};
    const float fps = Fps();
    const uint64_t out = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, player, AddressOf(run), Numbers{}.pace_m_s / fps);
    const float x = At<float>(out), z = At<float>(out + 8);
    const float speed = std::sqrt(z * z + x * x);
    return speed > pes::CallFromPesFrame<float>(s, pes_fn_14043C430, than);
  }
  int32_t Kind() override {
    const uint32_t place = man < 22 ? man % 11 : 0;
    return At<int32_t>(team + kTeamPlaceKinds + 4 * place);
  }
  float Field(uint64_t at) override { return At<float>(At<uint64_t>(Data() + kDataField) + at); }
  bool Asks643F50() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140643F50, teams, SideAsked()); }
  bool Asks4C9A0(uint32_t number, float margin) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A4C9A0, teams, number, margin);
  }
  uint32_t Man() override { return man; }
  Point FindSpot(float to_side) override {
    spot[0] = spot[1] = spot[2] = 0.0f;
    pes::CallFromPesFrame(s, pes_fn_14059F9A0, teams, man, AddressOf(spot), to_side);
    return {spot[0], spot[2]};
  }
  uint8_t TeamByte87CC() override { return At<uint8_t>(team + kTeamByte); }
  bool Asks6405C0() override { return pes::CallFromPesFrame<bool>(s, pes_fn_1406405C0, teams, team + kTeamShape, man, 0); }
  float Forward() override { return float(int8_t(forward)); }
  bool Faces(float degrees, float other) override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A4E720, teams, man, heading, degrees, other, 0, 0, 0.0f);
  }
  bool Asks5A3080() override { return pes::CallFromPesFrame<bool>(s, pes_fn_1405A3080, teams, man, AddressOf(spot), 1, 1); }
  void Excused() override { excused = pes::CallFromPesFrame<uint32_t>(s, pes_fn_1405969B0, teams, SideAsked()); }
  bool Mate(int i, uint32_t& number, Point& at) override {
    const uint64_t match = At<uint64_t>(Data() + kDataMatch);
    number = uint32_t(SideAsked() * 11 + i);
    if (number > 21 || At<uint8_t>(match + kMatchOnPitch + number) == 0 || number == man || number == excused) return false;
    const uint64_t p = Player(number);
    at = {At<float>(p + kPlayer), At<float>(p + kPlayer + 8)};
    return true;
  }
  int SpotLane() override {
    return pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A71560, Field(0x04), AddressOf(spot));
  }
  uint8_t Lane(int lane) override {
    const uint32_t other = SideAsked() == 0 ? 1u : 0u;
    return At<uint8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A7B2C0, At<uint64_t>(teams + kTeamsAnalysis) + kLanes, other, lane));
  }
};

// (asked {both teams, team, side}, man) -> whether he has a spot
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0xF8;  // three registers and 0xE0 bytes
  const uint64_t asked = s.gpr[RCX];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  SpotInPes questions(s, asked, man);
  s.gpr[RSP] -= kBelow;
  const bool has = HasSpot(questions, Numbers{});
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = has;
}

}  // namespace

PES_REPLACE_ANSWERS(140604A00, Ask, 1)
