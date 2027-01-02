// 0x140A7BEE0 as PES calls it: (picture's owner, ball, match, two lists by team, and on the stack: bodies, two lists by man, the two teams).
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "snapshot.hpp"

#define PES_FUNCTIONS(X)                                                                                                        \
  X(140A57800) X(140A81BD0) X(140A57720) X(140A81BB0) X(140A3AE30) X(140A81C40) X(140A81C10) X(140A81C90) X(140A81C60)        \
  X(140A81C20) X(140A58320) X(140A81C50) X(140A81BF0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
namespace picture_of = pes::match_snapshot;
enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPicture = 0x184, kTeamOrders = 0xA2A0, kTeamByte140 = 0x140, kMatchOnPitch = 0x1748, kRecordByte = 0x01,
                   kBodyPlace = 0x55C, kBodyStep = 0x574, kBodyFacing = 0x554, kBodyAction = 0x5D0;

class Ask final : public picture_of::Asks {
 public:
  explicit Ask(PesState& s)
      : s_(s),
        picture_(s.gpr[RCX] + kPicture),
        ball_(s.gpr[RDX]),
        match_(s.gpr[R8]),
        by_team_(s.gpr[R9]),
        bodies_(At<uint64_t>(s.gpr[RSP] + 0x28)),
        pads_(At<uint64_t>(s.gpr[RSP] + 0x30)),
        records_(At<uint64_t>(s.gpr[RSP] + 0x38)),
        teams_(At<uint64_t>(s.gpr[RSP] + 0x40)) {}

  void TakeTheBall() override {
    CallFromPesFrame(s_, pes_fn_140A81BD0, picture_, CallFromPesFrame<uint64_t>(s_, pes_fn_140A57800, ball_));
    CallFromPesFrame(s_, pes_fn_140A81BB0, picture_, CallFromPesFrame<uint64_t>(s_, pes_fn_140A57720, ball_));
  }
  bool TeamStartsFlagged(int team) override { return At<uint8_t>(Team(team) + kTeamByte140) > 0; }
  bool IsOnThePitch(int man) override { return (uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0); }
  void TakeAbsent(int man) override { CallFromPesFrame(s_, pes_fn_140A81C40, picture_, man, 255); }
  void TakeMan(int team, int number) override {
    const int man = team * 11 + number;
    const uint64_t value = CallFromPesFrame<uint64_t>(s_, pes_fn_140A3AE30, At<uint64_t>(by_team_ + 8 * team), number);
    CallFromPesFrame(s_, pes_fn_140A81C40, picture_, man, value);
    const uint64_t record = At<uint64_t>(records_ + 8 * man);
    CallFromPesFrame(s_, pes_fn_140A81C10, picture_, man, int(At<int8_t>(record + kRecordByte)));
    CallFromPesFrame(s_, pes_fn_140A81C90, picture_, man, Body(man) + kBodyPlace);
    CallFromPesFrame(s_, pes_fn_140A81C60, picture_, man, Body(man) + kBodyStep);
    CallFromPesFrame(s_, pes_fn_140A81C20, picture_, man, Body(man) + kBodyFacing);
    uint32_t of_pad = CallFromPesFrame<uint32_t>(s_, pes_fn_140A58320, At<uint64_t>(pads_ + 8 * man));
    CallFromPesFrame(s_, pes_fn_140A81C50, picture_, man, AddressOf(of_pad));
    uint32_t order = At<uint32_t>(Team(team) + kTeamOrders + 4 * number);
    CallFromPesFrame(s_, pes_fn_140A81BF0, picture_, man, AddressOf(order));
  }
  int Action(int man) override { return At<int32_t>(Body(man) + kBodyAction); }
  void SetTheTeamsFlag(int team) override { At<uint8_t>(picture_ + team) = 1; }

 private:
  uint64_t Team(int team) const { return At<uint64_t>(teams_ + 8 * team); }
  uint64_t Body(int man) const { return At<uint64_t>(bodies_ + 8 * man); }

  PesState& s_;
  const uint64_t picture_, ball_, match_, by_team_, bodies_, pads_, records_, teams_;
};

void TakeThePicture(PesState& s) {
  Ask ask(s);  // reads the arguments on the stack
  // PES keeps two distances between the caller's tables in its sixth and seventh argument slots, which it has read by now.
  const uint64_t entry = s.gpr[RSP], bodies = At<uint64_t>(entry + 0x28), pads = At<uint64_t>(entry + 0x30), records = At<uint64_t>(entry + 0x38);
  At<uint64_t>(entry + 0x30) = pads - bodies;
  At<uint64_t>(entry + 0x38) = records - pads;
  const picture_of::Numbers numbers;
  const pes::StackRoom room(s, 0x78);
  picture_of::Take(ask, numbers);
}

}  // namespace

PES_REPLACE(140A7BEE0, TakeThePicture, {s.gpr[RCX] + kPicture, 2}, {s.gpr[RSP] + 0x30, 16})
