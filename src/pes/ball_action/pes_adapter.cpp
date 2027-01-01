// Between PES's match and choose.hpp.
#include <cstring>

#include "../marking/marking.hpp"
#include "../pes_replace.hpp"
#include "choose.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(140585020) X(1405863D0) X(1405879E0) X(140587EC0) X(140588B60) X(14058BCF0) X(14058C870) X(14058E680) X(14058F430) X(14058F600) \
  X(140A48910) X(140A48A10) X(140A57800) X(140A6E150) X(140A6E5E0) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::ball_action;
using pes::At;
using pes::carrier::AddressOf;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kData = 0x1436F3DC8, kDataBall = 0x40, kDataRecords = 0x180, kRecordBytes = 0x74, kRecordPlayer = 0x20;
constexpr int kRecords = 24;
constexpr uint64_t kCtxMan = 0x04, kCtxPlay = 0x38, kAnswerAction = 0x08;
constexpr uint64_t kPlayerMotion = 0x5D0, kBodyMotion = 0x1, kBodyFrames = 0x1A, kBodyEnd = 0x1C, kBodyTurn = 0x1312;
// the caller's record
constexpr uint64_t kOutTurn = 0xFD9, kOutFirst = 0x1995, kOutSecond = 0x1996, kOutThird = 0x1997, kOutBody = 0x1998, kOutKind = 0x1999,
                   kOutFourth = 0x199A, kOutPlace = 0x19A0;

struct TriesInPes : Tries {
  PesState& s;
  uint64_t ctx = 0, out = 0, fourth = 0, fifth = 0, sixth = 0, seventh = 0, eighth = 0;
  uint64_t body = 0;
  uint64_t play = 0, ball = 0;  // the context's +0x38 as it is on entry, and the match's ball as it is before 0x14058BCF0
  // what PES keeps on its stack for the tries
  int32_t first = 0, second = 0, early = 0;
  uint8_t b28 = 0, b27 = 0, b40 = 0, at21 = 0, second67 = 0;
  alignas(16) uint8_t place[16] = {};

  explicit TriesInPes(PesState& state) : s(state) {}

  uint64_t Data() { return s.rd(kData, 8); }
  uint32_t Man() { return At<uint32_t>(ctx + kCtxMan); }
  uint64_t Body(uint32_t man) { return pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48910, Data(), man); }

  bool InARecord() override {
    const uint64_t records = At<uint64_t>(Data() + kDataRecords);
    const uint32_t man = Man();
    if (man > 21) return false;
    for (int j = 0; j < kRecords; ++j)
      if (At<uint32_t>(records + kRecordBytes * j + kRecordPlayer) == man) return true;
    return false;
  }
  bool Try587EC0() override {
    // in a record it leaves its number where the others do, over what is there (0x140587EC0 may keep that); out of one, apart, zeroed
    const bool in = InARecord();
    int32_t& into = in ? first : early;
    if (!in) into = 0;
    return pes::CallFromPesFrame<bool>(s, pes_fn_140587EC0, AddressOf(into), eighth, ctx);
  }
  bool Try58BCF0(bool in_record) override {
    second = At<int32_t>(fifth);
    first = 0;
    b40 = 0;
    (in_record ? b27 : b28) = 0;
    second67 = in_record ? 0 : 1;
    if (!in_record) ball = At<uint64_t>(Data() + kDataBall);
    const uint64_t a = AddressOf(in_record ? b40 : b28), b = AddressOf(in_record ? b27 : b40);
    return pes::CallFromPesFrame<bool>(s, pes_fn_14058BCF0, AddressOf(first), AddressOf(second), eighth, fifth, sixth, a, b, ctx, out, 0);
  }
  int32_t First() override { return first; }
  bool HisMotionIs62() override {
    return At<int32_t>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Data(), Man()) + kPlayerMotion) == 62;
  }
  bool Try585020(bool from_tail) override {
    uint8_t& into = from_tail ? b27 : b28;
    into = 0;
    at21 = from_tail ? 1 : 0;
    return pes::CallFromPesFrame<bool>(s, pes_fn_140585020, ctx, eighth, fifth, AddressOf(into));
  }
  bool OtherBodyIs4() override { return At<uint8_t>(Body(At<uint32_t>(seventh)) + kBodyMotion) == 4; }
  bool Try58F600() override { return pes::CallFromPesFrame<bool>(s, pes_fn_14058F600, ctx, out, eighth); }
  bool Refused58F430() override {
    const bool refused = pes::CallFromPesFrame<bool>(s, pes_fn_14058F430, play, Man(), uint32_t(uint8_t(first)));
    b27 = refused;
    return refused;
  }
  bool ByteOf6th() override { return At<uint8_t>(sixth) != 0; }
  bool Try58C870(bool& other) override {
    const bool yes = pes::CallFromPesFrame<bool>(s, pes_fn_14058C870, AddressOf(first), AddressOf(b27), AddressOf(b40), eighth, fifth,
                                                 sixth, ctx, out, 0);
    other = b27 != 0;
    return yes;
  }
  float BallHeight() override {
    return At<float>(pes::CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball) + 4);
  }
  bool Try58E680() override {
    return pes::CallFromPesFrame<bool>(s, pes_fn_14058E680, AddressOf(first), eighth, fifth, sixth, ctx, out, AddressOf(b40));
  }
  bool Try5879E0() override { return pes::CallFromPesFrame<bool>(s, pes_fn_1405879E0, AddressOf(first), eighth, ctx); }
  bool ByteOf4th() override {
    b27 = 0;
    return At<uint8_t>(fourth) != 0;
  }
  bool Try5863D0() override { return pes::CallFromPesFrame<bool>(s, pes_fn_1405863D0, ctx, fifth); }
  bool Try588B60() override {
    b28 = 0, b40 = 0, b27 = 0, first = 0;
    std::memset(place, 0, 12);
    return pes::CallFromPesFrame<bool>(s, pes_fn_140588B60, AddressOf(first), eighth, ctx, AddressOf(place), AddressOf(b28),
                                       AddressOf(b40), AddressOf(b27), 0);
  }
  bool MotionIsTurning() override {
    body = Body(Man());
    const uint8_t motion = At<uint8_t>(body + kBodyMotion);
    return motion == 8 || motion == 11;
  }
  uint16_t MotionLeft() override {
    const uint16_t end = At<uint16_t>(body + kBodyEnd), at = At<uint16_t>(body + kBodyFrames);
    return end > at ? uint16_t(end - at) : 0;
  }
  bool OtherMotionCounts(uint16_t& left) override {
    const uint64_t other = Body(At<uint32_t>(seventh));
    const int64_t motion = At<int8_t>(other + kBodyMotion);
    if (!pes::CallFromPesFrame<bool>(s, pes_fn_140A6E150, motion) && !pes::CallFromPesFrame<bool>(s, pes_fn_140A6E5E0, motion)) return false;
    const uint16_t end = At<uint16_t>(other + kBodyEnd);
    if (end != 0 && end >= At<uint16_t>(other + kBodyFrames))
      left = uint16_t(end - At<uint16_t>(other + kBodyFrames));
    else
      left = uint16_t(int64_t(pes::CallFromPesFrame<float>(s, pes_fn_141E532D0) * Numbers{}.answer_left_s));
    return true;
  }
  void Wrote(Action action) override {
    switch (action) {
      case k73: At<uint8_t>(out + kOutFirst) = uint8_t(InARecord() ? first : early); break;
      case k67:
        At<uint8_t>(out + kOutSecond) = second67 ? b28 : b40;
        At<uint8_t>(out + kOutFirst) = uint8_t(first);
        At<uint8_t>(out + kOutBody) = At<uint8_t>(eighth + kBodyTurn);
        break;
      case k21: At<uint8_t>(out + kOutSecond) = at21 ? b27 : b28; break;
      case k74:
        At<uint8_t>(out + kOutFirst) = uint8_t(first);
        At<uint8_t>(out + kOutKind) = 0;
        break;
      case k70:
      case k68: At<uint8_t>(out + kOutFirst) = uint8_t(first); break;
      case k72:
        At<uint8_t>(out + kOutFirst) = uint8_t(first);
        At<uint8_t>(out + kOutSecond) = b40;
        At<uint8_t>(out + kOutThird) = b27;
        At<uint8_t>(out + kOutFourth) = b28;
        std::memcpy(&At<uint8_t>(out + kOutPlace), place, 12);
        break;
      default: break;
    }
  }
  void Wrote74Other() override {
    At<uint8_t>(out + kOutFirst) = uint8_t(first);
    At<uint8_t>(out + kOutKind) = 1;
  }
  void WroteTurn() override { At<uint8_t>(out + kOutTurn) = 1; }
};

// (answer, context, caller's record, byte, number, byte, man, body)
void ChooseAction(PesState& s) {
  constexpr uint64_t kBelow = 0xA8;  // six registers and 0x78 bytes
  TriesInPes tries(s);
  const uint64_t answer = s.gpr[RCX];
  tries.action = &At<int32_t>(answer + kAnswerAction);
  tries.ctx = s.gpr[RDX], tries.out = s.gpr[R8], tries.fourth = s.gpr[R9];
  tries.play = At<uint64_t>(tries.ctx + kCtxPlay);
  tries.fifth = s.rd(s.gpr[RSP] + 0x28, 8), tries.sixth = s.rd(s.gpr[RSP] + 0x30, 8);
  tries.seventh = s.rd(s.gpr[RSP] + 0x38, 8), tries.eighth = s.rd(s.gpr[RSP] + 0x40, 8);
  s.gpr[RSP] -= kBelow;
  Choose(tries, Numbers{});
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(142113390, ChooseAction, {s.gpr[RCX] + kAnswerAction, 4}, {s.gpr[R8] + kOutTurn, 1}, {s.gpr[R8] + kOutFirst, 0x17})
