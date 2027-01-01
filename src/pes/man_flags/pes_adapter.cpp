// Between PES's match and flags.hpp.
#include <cmath>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "flags.hpp"

#define PES_FUNCTIONS(X)                                                                                                          \
  X(140A48A30) X(141F9C3B0) X(140A59EC0) X(1423E7FD0) X(140A43120) X(1421B7D40) X(140A6B1F0) X(140A627E0) X(140A3C950) X(141E532E0) \
  X(140A62690) X(14044E0D0) X(140A489F0) X(140A48A10) X(140A48910) X(140439E50) X(140A57710) X(140481B00) X(140A57800)            \
  X(140A3E190) X(140A62EA0) X(140A6E3F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::man_flags;
using pes::At;
using pes::carrier::AddressOf;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kData = 0x1436F3DC8, kDataBall = 0x40, kDataRecords = 0x180, kDataMatch = 0x270, kData310 = 0x310, kData3B0 = 0x3B0,
                   kData400 = 0x400;
constexpr uint64_t kMatchPeriod = 0x1168, kMatchPlay = 0x116C, kMatchStopped = 0x11A8;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamsEvents = 0xE0, kAnalysisManAngles = 0x247D4, kTeamChaser = 0x78;
constexpr uint64_t kPlayerPosition = 0x55C, kBodyMotion = 0x1, kBodyPoint = 5140;

struct FlagsInPes : Questions {
  PesState& s;
  const uint64_t man_at, teams, out;
  uint64_t events = 0, analysis = 0, match = 0, records = 0, team = 0;
  uint64_t ball = 0, thing = 0, player = 0, body = 0;

  FlagsInPes(PesState& state, uint64_t m, uint64_t t, uint64_t o) : s(state), man_at(m), teams(t), out(o) {
    events = At<uint64_t>(teams + kTeamsEvents);
    analysis = At<uint64_t>(teams + kTeamsAnalysis);
    match = At<uint64_t>(Data() + kDataMatch);
    records = At<uint64_t>(Data() + kDataRecords);
    team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), Own());
  }
  uint64_t Data() { return s.rd(kData, 8); }
  uint32_t Man() { return At<uint32_t>(man_at); }
  uint32_t Own() { return int32_t(Man()) >= 11 && int32_t(Man()) < 22 ? 1u : 0u; }
  void Set(int byte, uint8_t value) override { At<uint8_t>(out + byte) = value; }

  void Byte0() override {
    const uint64_t o = At<uint64_t>(Data() + kData400);
    if (o == 0 || !pes::CallFromPesFrame<bool>(s, pes_fn_141F9C3B0, o)) return;
    Set(0, pes::CallFromPesFrame<uint8_t>(s, pes_fn_140A59EC0, o, Man(), match));
  }
  void Byte1() override {
    const uint64_t o = At<uint64_t>(Data() + kData3B0);
    if (o == 0 || pes::CallFromPesFrame<uint8_t>(s, pes_fn_1423E7FD0, o) != 1) return;
    if (pes::CallFromPesFrame<int32_t>(s, pes_fn_140A43120, o, Man()) != 126) Set(1, 1);
  }
  bool Byte2() override {
    const uint64_t o = At<uint64_t>(Data() + kData310);
    if (uint32_t(At<int32_t>(match + kMatchPeriod) - 9) > 1 || o == 0) return false;
    if (pes::CallFromPesFrame<int32_t>(s, pes_fn_1421B7D40, o) == 0) return false;
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A6B1F0, o, Man());
  }
  bool InPlay() override { return At<int32_t>(match + kMatchPlay) == 1; }
  bool InAFreeRecord() override {
    const uint32_t man = Man();
    if (man > 21) return false;
    for (int j = 0; j < 24; ++j)
      if (At<uint32_t>(records + 0x74 * j + 0x20) == man) return At<uint8_t>(records + 0x74 * j + 0x0D) == 0;
    return false;
  }
  uint32_t BallMan() override { return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A627E0, teams, 0); }
  bool Asks3C950() override { return pes::CallFromPesFrame<bool>(s, pes_fn_140A3C950, match); }
  uint32_t StoppedFrames() override { return At<uint32_t>(match + kMatchStopped); }
  uint32_t Frames(uint32_t seconds) override { return seconds * pes::CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0); }
  bool IsBallMan(uint32_t ball_man) override { return ball_man == Man(); }
  bool NearHisOpponentWithBall(uint32_t ball_man, float metres) override {
    const int32_t theirs = int32_t(ball_man) >= 11 ? 1 : 0;
    if (theirs == int32_t(Own())) return false;
    const uint32_t man = Man();
    if (pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams, Own()) != man) return false;
    return metres > pes::CallFromPesFrame<float>(s, pes_fn_14044E0D0, analysis, man);
  }
  void Read() override {
    ball = At<uint64_t>(Data() + kDataBall);
    thing = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Data(), Man());
    player = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), Man());
    body = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), Man());
  }
  bool IsTeamChaser() override { return At<uint32_t>(team + kTeamChaser) == Man(); }
  bool FacingAway(float degrees) override {
    float unused = 0.0f;
    pes::CallFromPesFrame(s, pes_fn_140439E50, AddressOf(&unused), player + kPlayerPosition, thing + kBodyPoint);
    const float to = At<float>(analysis + kAnalysisManAngles + 4 * int64_t(int32_t(Man())));
    const uint64_t at = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball);
    return !(pes::CallFromPesFrame<float>(s, pes_fn_140481B00, at, to) <= degrees) ? true : false;
  }
  float FromBall2() override {
    const uint64_t at = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball);
    const float z = At<float>(player + kPlayerPosition + 8) - At<float>(at + 8);
    const float x = At<float>(player + kPlayerPosition) - At<float>(at);
    return z * z + x * x;
  }
  bool RecordSaysHim() override {
    const uint64_t record = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, events, 0);
    return pes::CallFromPesFrame<uint32_t>(s, pes_fn_140A62EA0, teams, At<uint64_t>(record + 4)) == Man();
  }
  bool MotionAllows() override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_140A6E3F0, int64_t(At<int8_t>(body + kBodyMotion)));
  }
};

// (man, both teams, five bytes)
void Flags(PesState& s) {
  constexpr uint64_t kBelow = 0x88;  // eight registers and 0x48 bytes
  const uint64_t man = s.gpr[RCX], teams = s.gpr[RDX], out = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  FlagsInPes questions(s, man, teams, out);
  Flag(questions, Numbers{});
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140927D50, Flags, {s.gpr[R8], 5})
