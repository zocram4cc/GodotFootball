// "He is free near the ball" in PES's memory: stands for the translated 0x14068A730.
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "free_near_ball.hpp"

#define PES_FUNCTIONS(X) X(140A4C9A0) X(140A48A10) X(140A48A30) X(140A4E250) X(140A4C720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes;
using namespace pes::free_near_ball;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, RAX = 0 };

constexpr uint64_t kTeamsTeam = 0x18, kTeamPlace = 0x2482C, kManPlace = 0x55C, kSideAttack = 0x254, kFieldLine = 0x18;
constexpr uint64_t kFrame = 8 + 32;

class Reader {
 public:
  Reader(PesState& s, uint64_t teams, int man) : s_(s), teams_(teams), man_(man) {}
  bool BeforeTheLine(float margin) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, teams_, man_, margin); }
  void LookUpHim() {
    team_ = At<uint64_t>(teams_ + kTeamsTeam);
    me_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, carrier::Main(), man_);
    const int side = man_ >= 11 && man_ < 22;
    const uint64_t of = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, carrier::Main(), side);
    attack_ = At<int8_t>(of + kSideAttack);
  }
  carrier::Vec3 Place() const { return At<carrier::Vec3>(me_ + kManPlace); }
  carrier::Vec3 TeamsPlace() const { return At<carrier::Vec3>(team_ + kTeamPlace); }
  float Attack() const { return float(attack_); }
  float FieldLine() const { return carrier::FieldAt(kFieldLine); }
  bool OpponentWithin(float room) { return CallFromPesFrame<bool>(s_, pes_fn_140A4E250, teams_, man_, room, 0); }
  bool PlaceIsFartherUp(float mine, float theirs) {
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, mine, theirs, int(uint8_t(attack_)), 0.f);
  }

 private:
  PesState& s_;
  uint64_t teams_;
  int man_;
  uint64_t team_ = 0, me_ = 0;
  int8_t attack_ = 0;
};

// (the teams, the man, the kind of run)
void AskWhetherHeIsFree(PesState& s) {
  const uint64_t teams = s.gpr[RCX], entry = s.gpr[RSP];
  const int man = int(uint32_t(s.gpr[RDX])), run = int(uint32_t(s.gpr[R8]));
  s.gpr[RSP] = entry - kFrame;
  Reader he(s, teams, man);
  const bool free = IsHeFreeNearTheBall(he, Numbers{}, run);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = free;
}

}  // namespace

PES_REPLACE_ANSWERS(14068A730, AskWhetherHeIsFree, 1, {s.gpr[RCX], 1})
