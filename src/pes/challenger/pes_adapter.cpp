// Between PES's match and choose.hpp (0x1406324A0).
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X)                                                                                                                     \
  X(140A627E0) X(140A48A30) X(140A57800) X(140A62960) X(140A48910) X(140A55D40) X(14044E0D0) X(140A48A10)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x78;  // PES's stack below its caller's
constexpr uint64_t kPlayers = 0x1436F3DC8, kPlayersBall = 0x40, kPlayersUnknown180 = 0x180;
constexpr uint64_t kAskMatch = 0x00, kAskSide = 0x10, kMatchAnalysis = 0x18, kAnalysisAim = 0x2482C, kAnalysisLists = 0x22E4C;
constexpr uint64_t kTeamManOfNote = 0x78, kTeamPlaceWords = 0x87D0, kTeamPlaceShut = 0xB8C4;
constexpr uint64_t kBallUnknown04 = 0x04, kBallUnknown18 = 0x18, kClipMotion = 0x01, kMotionPosition = 0x55C;

struct Vec {
  float x, y, z;
};

class Side {
 public:
  Side(PesState& s, uint64_t ask, uint64_t team) : s_(s), ask_(ask), team_(team), noted_(At<uint32_t>(team + kTeamManOfNote)) {}

  uint32_t HolderOrTheirManOfNote() {
    const uint32_t holder = Holder();
    if (holder <= 21) return holder;
    const uint32_t side = SideNumber();
    const uint32_t other = side == 0 ? 1 : 0;
    return At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A30, Players(), other) + kTeamManOfNote);
  }
  float BallUnknown04() const { return At<float>(Ball() + kBallUnknown04); }
  float BallUnknown18() const { return At<float>(Ball() + kBallUnknown18); }
  float BallHeightNow() { return At<Vec>(Ask<uint64_t>(pes_fn_140A57800, Ball())).y; }
  uint32_t NotedMan() const { return noted_; }
  uint32_t NamedMan() { return Ask<uint32_t>(pes_fn_140A62960, At<uint64_t>(ask_ + kAskMatch), SideNumber()); }
  uint32_t FirstNearHolder(uint32_t holder, uint32_t named) {
    const uint64_t list = Analysis() + kAnalysisLists + uint64_t(holder) * 200;
    const int side = int32_t(SideNumber());
    uint32_t man = At<uint32_t>(side < 2 ? list + int64_t(side) * 88 : list);
    if (named == man) man = At<uint32_t>(side < 2 ? list + int64_t(side) * 88 + 8 : list);
    return man;
  }
  int HoldersMotion(uint32_t holder) { return Motion(holder); }
  bool SideIsAsked(int what) {
    return Ask<bool>(pes_fn_140A55D40, At<uint64_t>(Players() + kPlayersUnknown180), SideNumber(), uint32_t(what));
  }
  bool PlaceIsShut(int place) const { return At<uint8_t>(team_ + kTeamPlaceShut + place) != 0; }
  bool PlaceHasAWord(int place) const { return At<uint32_t>(team_ + kTeamPlaceWords + place * 8) != 0; }
  int HisMotion(uint32_t man) { return int8_t(Motion(man)); }
  float FigureToTheBall(uint32_t man) {
    const float figure = Ask<float>(pes_fn_14044E0D0, Analysis(), man);
    if (Holder() <= 21) return figure;
    const Vec at = At<Vec>(Ask<uint64_t>(pes_fn_140A48A10, Players(), man) + kMotionPosition);
    const Vec aim = At<Vec>(Analysis() + kAnalysisAim);
    const float x = at.x - aim.x, z = at.z - aim.z;
    return std::sqrt(z * z + x * x);
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  static uint64_t Players() { return At<uint64_t>(kPlayers); }
  static uint64_t Ball() { return At<uint64_t>(Players() + kPlayersBall); }
  uint32_t SideNumber() const { return At<uint32_t>(ask_ + kAskSide); }
  uint64_t Analysis() const { return At<uint64_t>(At<uint64_t>(ask_ + kAskMatch) + kMatchAnalysis); }
  uint32_t Holder() { return Ask<uint32_t>(pes_fn_140A627E0, At<uint64_t>(ask_ + kAskMatch), 0u); }
  int Motion(uint32_t man) { return At<uint8_t>(Ask<uint64_t>(pes_fn_140A48910, Players(), man) + kClipMotion); }

  PesState& s_;
  const uint64_t ask_, team_;
  const uint32_t noted_;
};

// (the asker: its match at +0, its side at +0x10; its team's record) -> the man, or 255
void ChooseTheChallenger(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Side side(s, s.gpr[RCX], s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  const uint32_t man = pes::challenger::Choose(side);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = man;
}

}  // namespace

PES_REPLACE_ANSWERS(1406324A0, ChooseTheChallenger, 4)
