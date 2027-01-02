// 0x14058BCF0, 0x14058C870, 0x14058E680: each hands out one of the three ways of 0x140582E10, which is run again if this frame's has
// not been made. 0x14058EB90: the same for a fourth record (+0x1330), made by 0x14058EC10.
#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"

void pes_fn_140582E10(PesState& s);
void pes_fn_14058EC10(PesState& s);

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::Main;

constexpr uint64_t kMatch = 0x270, kFrame = 0x1198, kMade = 0x1304;
constexpr uint64_t kBelow = 0x38, kBelowShort = 0x28;  // one register and 0x30 or 0x20 bytes

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

uint64_t Argument(PesState& s, int nth) { return s.rd(s.gpr[RSP] + 8 * uint64_t(nth), 8); }  // from the fifth on

uint32_t Frame() { return At<uint32_t>(At<uint64_t>(Main() + kMatch) + kFrame); }

void MakeIfOld(PesState& s, uint64_t record, uint64_t asked, uint64_t flag, uint64_t who, uint64_t taker) {
  if (At<uint32_t>(record + kMade) == Frame()) return;
  s.gpr[RSP] -= kBelow;
  CallFromPesFrame(s, pes_fn_140582E10, asked, flag, who, taker, record);
  s.gpr[RSP] += kBelow;
}

// (out, out, record, asked, flag, out, out, who, taker) -> whether
void FirstWay(PesState& s) {
  const uint64_t first = s.gpr[RCX], second = s.gpr[RDX], record = s.gpr[R8], asked = s.gpr[R9];
  const uint64_t flag = Argument(s, 5), third = Argument(s, 6), fourth = Argument(s, 7);
  MakeIfOld(s, record, asked, flag, Argument(s, 8), Argument(s, 9));
  At<uint32_t>(first) = At<uint32_t>(record + 0x1308);
  At<uint32_t>(second) = At<uint32_t>(record + 0x130C);
  At<uint8_t>(third) = At<uint8_t>(record + 0x1310);
  At<uint8_t>(fourth) = At<uint8_t>(record + 0x1329);
  s.gpr[RAX] = At<uint8_t>(record + 0x1311);
}

// (out, out, out, record, asked, flag, who, taker) -> whether
void SecondWay(PesState& s) {
  const uint64_t first = s.gpr[RCX], second = s.gpr[RDX], third = s.gpr[R8], record = s.gpr[R9];
  MakeIfOld(s, record, Argument(s, 5), Argument(s, 6), Argument(s, 7), Argument(s, 8));
  At<uint32_t>(first) = At<uint32_t>(record + 0x131C);
  At<uint8_t>(second) = At<uint8_t>(record + 0x1320);
  At<uint8_t>(third) = At<uint8_t>(record + 0x1329);
  s.gpr[RAX] = At<uint8_t>(record + 0x1321);
}

// (out, record, asked, flag, who, taker) -> whether
void ThirdWay(PesState& s) {
  const uint64_t first = s.gpr[RCX], record = s.gpr[RDX];
  MakeIfOld(s, record, s.gpr[R8], s.gpr[R9], Argument(s, 5), Argument(s, 6));
  At<uint32_t>(first) = At<uint32_t>(record + 0x1324);
  s.gpr[RAX] = At<uint8_t>(record + 0x1328);
}

// (out, record) -> whether
void FourthRecord(PesState& s) {
  const uint64_t out = s.gpr[RCX], record = s.gpr[RDX], third = s.gpr[R8], fourth = s.gpr[R9];
  if (At<uint32_t>(record + 0x1330) != Frame()) {
    s.gpr[RSP] -= kBelowShort;
    At<uint8_t>(record + 0x1338) = CallFromPesFrame<uint8_t>(s, pes_fn_14058EC10, record + 0x1334, record + 0x133A, third, fourth);
    s.gpr[RSP] += kBelowShort;
    At<uint32_t>(record + 0x1330) = Frame();
  }
  At<uint32_t>(out) = At<uint32_t>(record + 0x1334);
  s.gpr[RAX] = At<uint8_t>(record + 0x1338);
}

}  // namespace

PES_REPLACE_ANSWERS(14058BCF0, FirstWay, 1, {s.gpr[8] + kMade, 0x90}, {s.gpr[1], 4}, {s.gpr[2], 4}, {s.rd(s.gpr[4] + 0x30, 8), 1}, {s.rd(s.gpr[4] + 0x38, 8), 1})
PES_REPLACE_ANSWERS(14058C870, SecondWay, 1, {s.gpr[9] + kMade, 0x90}, {s.gpr[1], 4}, {s.gpr[2], 1}, {s.gpr[8], 1})
PES_REPLACE_ANSWERS(14058E680, ThirdWay, 1, {s.gpr[2] + kMade, 0x90}, {s.gpr[1], 4})
PES_REPLACE_ANSWERS(14058EB90, FourthRecord, 1, {s.gpr[2] + kMade, 0x90}, {s.gpr[1], 4})
