// Between PES's match and chaser.hpp.
#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "chaser.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A48910)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::ball_chaser;
using pes::At;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kData = 0x1436F3DC8, kDataMatch = 0x270, kMatchOnPitch = 0x1748, kTeamsAnalysis = 0x18;
constexpr uint64_t kTeamChaser = 0x78, kTeamKinds = 0x4BD4, kPlayerDoing = 0x5D0, kBodyMotion = 0x1;
constexpr uint64_t kRanking = 149260, kChaserSets = 38129 * 4, kManSets = 0x253C4;

struct ChaserInPes : Questions {
  PesState& s;
  const uint64_t teams;  // the caller's object: the analysis is at +0x18 of what its first pointer leads to
  const int32_t side;
  uint64_t match = 0, team = 0;
  ChaserInPes(PesState& state, uint64_t t, int32_t sd) : s(state), teams(t), side(sd) {
    match = At<uint64_t>(Data() + kDataMatch);
    team = pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Data(), side);
  }
  uint64_t Data() { return s.rd(kData, 8); }
  uint64_t Analysis() { return At<uint64_t>(At<uint64_t>(teams) + kTeamsAnalysis); }
  static uint32_t SideOf(uint32_t man) { return int32_t(man) >= 11 ? 1u : 0u; }
  uint32_t TeamChaser() override { return At<uint32_t>(team + kTeamChaser); }
  bool ChaserInSet(int set, uint32_t man) override {
    const uint64_t base = kChaserSets + (int32_t(man) >= 11 ? 16 : 0);
    return (At<uint32_t>(Analysis() + base + 4 * set) >> (man & 31)) & 1;
  }
  uint32_t Ranked(int rank) override {
    uint64_t at = Analysis() + kRanking;
    if (side < 2) at += 8 * uint64_t(int64_t(side) * 11 + rank);
    return At<uint32_t>(at);
  }
  bool OnThePitch(uint32_t man) override { return (uint32_t(man) <= 21 && At<uint8_t>(match + kMatchOnPitch + man) != 0); }
  bool InSet(int set, uint32_t man) override {
    return (At<uint32_t>(Analysis() + kManSets + 16 * SideOf(man) + 4 * set) >> (man & 31)) & 1;
  }
  bool KindZero(uint32_t man) override { return At<int32_t>(team + kTeamKinds + 4 * (man % 11)) == 0; }
  uint32_t Doing(uint32_t man) override {
    return At<uint32_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), man) + kPlayerDoing);
  }
  int32_t Motion(uint32_t man) override {
    return At<int8_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), man) + kBodyMotion);
  }
};

// (both teams, side, flag) -> man or 255
void Ask(PesState& s) {
  constexpr uint64_t kBelow = 0x48;  // five registers and 0x20 bytes
  const uint64_t teams = s.gpr[RCX];
  const int32_t side = int32_t(s.gpr[RDX]);
  const bool flag = uint8_t(s.gpr[R8]) != 0;
  s.gpr[RSP] -= kBelow;
  ChaserInPes questions(s, teams, side);
  const uint32_t man = Chaser(questions, Numbers{}, flag);
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(14050F580, Ask, 4)
