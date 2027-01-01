// Between PES's match and allows.hpp (0x140607BC0).
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "allows.hpp"

#define PES_FUNCTIONS(X) X(140A63950) X(140A489D0) X(140A41B30) X(140A63FE0) X(140A42170) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x68;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersMatch = 0x270, kStateTakesPart = 0x1748;
constexpr uint64_t kAskerMatch = 0x00, kAskerTeam = 0x08, kAskerSide = 0x18, kMatchAnalysis = 0x18, kAnalysisAimZ = 0x24834;
constexpr uint64_t kMotionZ = 0x564;

class Man {
 public:
  Man(PesState& s, uint64_t asker, uint32_t man) : s_(s), asker_(asker), man_(man) {}

  int Me() const { return int(man_); }
  bool AsksAboutTen(int ten) {
    return Ask<bool>(pes_fn_140A63950, At<uint64_t>(asker_ + kAskerMatch), Side(), uint32_t(ten), man_);
  }
  void LooksUpHisSide() {
    place_ = man_ <= 21 ? man_ % 11 : 0;
    of_side_ = Ask<uint64_t>(pes_fn_140A489D0, Players(), Side());
  }
  bool Has(int instruction) { return Ask<bool>(pes_fn_140A41B30, Team(), uint32_t(instruction), place_); }
  bool Part(int part) { return Ask<bool>(pes_fn_140A63FE0, place_, uint32_t(part), of_side_, Team()); }
  int FirstOfHisSide() const { return int(Side()) * 11; }
  bool IsInPlay(int mate) const { return At<uint8_t>(At<uint64_t>(Players() + kPlayersMatch) + kStateTakesPart + mate) != 0; }
  bool Pairs(int mate, int instruction) {
    return Ask<bool>(pes_fn_140A42170, Team(), uint32_t(instruction), man_, uint32_t(mate));
  }
  float AimZ() const { return At<float>(At<uint64_t>(At<uint64_t>(asker_ + kAskerMatch) + kMatchAnalysis) + kAnalysisAimZ); }
  float MateZ(int mate) { return At<float>(Ask<uint64_t>(pes_fn_140A48A10, Players(), uint32_t(mate)) + kMotionZ); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  uint32_t Side() const { return At<uint32_t>(asker_ + kAskerSide); }
  uint64_t Team() const { return At<uint64_t>(asker_ + kAskerTeam); }

  PesState& s_;
  const uint64_t asker_;
  const uint32_t man_;
  uint32_t place_ = 0;
  uint64_t of_side_ = 0;
};

// (the asker, the man) -> yes or no
void IsHeSent(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Man he(s, s.gpr[RCX], uint32_t(s.gpr[RDX]));
  s.gpr[RSP] = entry - kFrame;
  const bool sent = pes::instruction_allows::IsSent(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = sent;
}

}  // namespace

PES_REPLACE_ANSWERS(140607BC0, IsHeSent, 1)
