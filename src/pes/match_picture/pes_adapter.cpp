// Between PES's match and picture.hpp: 0x1405B8A00, (the picture to fill).
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "picture.hpp"

#define PES_FUNCTIONS(X)                                                                                                    \
  X(140A57800) X(140A81BD0) X(140A57720) X(140A81BB0) X(140A489D0) X(140A48A10) X(140A48910) X(140A489F0) X(140A3AE30)     \
  X(140A81C40) X(140A81C10) X(140A81C90) X(140A81C60) X(140A81C20) X(140A58320) X(140A81C50) X(140A48A30) X(140A81BF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::match_picture;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RSP = 4 };
constexpr uint64_t kFrame = 0x78, kNumberAt = 0x20;      // from its stack pointer
constexpr uint64_t kTeamAbove = 0x18, kValueAbove = 0x20;  // in its caller's room

class Picture {
 public:
  Picture(PesState& s, uint64_t entry) : s_(s), entry_(entry), picture_(s.gpr[RCX]) {}

  void TakeTheBall() {
    const uint64_t ball = At<uint64_t>(Main() + kMainBall);
    const uint64_t place = Ask<uint64_t>(pes_fn_140A57800, ball);
    Ask<void>(pes_fn_140A81BD0, picture_, place);
    const uint64_t velocity = Ask<uint64_t>(pes_fn_140A57720, ball);
    Ask<void>(pes_fn_140A81BB0, picture_, velocity);
    At<int32_t>(entry_ + kTeamAbove) = 0;
    match_ = At<uint64_t>(Main() + kMainMatch);
  }
  void LookAtTheTeam(uint32_t team) {
    At<uint32_t>(entry_ + kTeamAbove) = team;
    squad_ = Ask<uint64_t>(pes_fn_140A489D0, Main(), team);
  }
  void Find(uint32_t player) {
    motion_ = Ask<uint64_t>(pes_fn_140A48A10, Main(), player);
    clip_ = Ask<uint64_t>(pes_fn_140A48910, Main(), player);
    record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), player);
  }
  bool IsOnThePitch(uint32_t player) const { return At<uint8_t>(match_ + player + kMatchOnPitch) != 0; }
  void TakeTheMan(uint32_t player, uint32_t team, uint32_t nth) {
    const uint64_t man = Ask<uint64_t>(pes_fn_140A3AE30, squad_, nth);
    Ask<void>(pes_fn_140A81C40, picture_, player, man);
    Ask<void>(pes_fn_140A81C10, picture_, player, uint64_t(int64_t(At<int8_t>(clip_ + kClipKind))));
    Ask<void>(pes_fn_140A81C90, picture_, player, motion_ + kMotionPlace);
    Ask<void>(pes_fn_140A81C60, picture_, player, motion_ + kMotionVelocity);
    Ask<void>(pes_fn_140A81C20, picture_, player, motion_ + kMotionFacing);
    At<uint32_t>(entry_ + kValueAbove) = Ask<uint32_t>(pes_fn_140A58320, record_);
    Ask<void>(pes_fn_140A81C50, picture_, player, entry_ + kValueAbove);
    const uint64_t numbers = Ask<uint64_t>(pes_fn_140A48A30, Main(), team);
    At<uint32_t>(entry_ - kFrame + kNumberAt) = At<uint32_t>(numbers + kTeamNumbers + 4 * uint64_t(nth));
    Ask<void>(pes_fn_140A81BF0, picture_, player, entry_ - kFrame + kNumberAt);
  }
  void TakeNobody(uint32_t player) { Ask<void>(pes_fn_140A81C40, picture_, player, kNobody); }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t entry_, picture_;
  uint64_t match_ = 0, squad_ = 0, motion_ = 0, clip_ = 0, record_ = 0;
};

void MatchPicture(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Picture he(s, entry);
  s.gpr[RSP] = entry - kFrame;
  TakeThePicture(he);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(1405B8A00, MatchPicture, {s.gpr[RCX], 8})
