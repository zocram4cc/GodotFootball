// The C++ library's text streams (MSVCP140): the fields its constructors set, in its classes' places. The class tables PES writes
// itself right after; the locale stays 0.
#include "pes_match_streams.hpp"

#include <cstring>
#include <string>

#include "pes_dispatch.hpp"
#include "pes_match_process.hpp"

namespace {

constexpr uint64_t kIosWidth = 0x28;

bool Put(PesState& s, uint64_t buffer, uint8_t c) {  // streambuf::sputc: into the room the buffer has, else to its owner's overflow
  constexpr uint64_t kNext = 0x40, kLeft = 0x58, kOverflow = 3 * 8;
  constexpr uint32_t kEof = ~0u;
  const uint64_t next = At<uint64_t>(buffer + kNext), left = At<uint64_t>(buffer + kLeft);
  if (!At<uint64_t>(next) || int32_t(At<uint32_t>(left)) <= 0) return uint32_t(CallBack(s, At<uint64_t>(At<uint64_t>(buffer) + kOverflow), buffer, c)) != kEof;
  s.wr(At<uint64_t>(next), c, 1);
  s.wr(next, At<uint64_t>(next) + 1, 8), s.wr(left, At<uint32_t>(left) - 1, 4);
  return true;
}

}  // namespace

void MakeStreambuf(PesState& s) {
  constexpr uint64_t kFields = 0x08, kPointers = 0x18, kCounts = 0x48, kCountPointers = 0x50, kEnd = 0x68;
  const uint64_t self = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(self + kFields), 0, kEnd - kFields);
  constexpr uint64_t kPointsTo[][2] = {{0, 0x08}, {8, 0x10}, {0x20, 0x28}, {0x28, 0x30}};  // from kPointers on: read and write, first and next
  for (const auto& p : kPointsTo) s.wr(self + kPointers + p[0], self + p[1], 8);
  s.wr(self + kCountPointers, self + kCounts, 8), s.wr(self + kCountPointers + 8, self + kCounts + 4, 8);
  s.gpr[RAX] = self;
}
void MakeOstream(PesState& s) {  // (stream, streambuf, standard); its table of bases names the place of the ios
  constexpr uint64_t kState = 0x10, kFormat = 0x18, kPrecision = 0x20, kBuffer = 0x48, kFill = 0x58, kIosBytes = 0x60;
  constexpr uint32_t kBad = 4, kSkipDecimal = 0x201;
  constexpr uint64_t kDigits = 6;
  const uint64_t ios = s.gpr[RCX] + int32_t(At<uint32_t>(At<uint64_t>(s.gpr[RCX]) + 4));
  std::memset(reinterpret_cast<void*>(ios + 8), 0, kIosBytes - 8);
  s.wr(ios + kState, s.gpr[RDX] ? 0 : kBad, 4), s.wr(ios + kFormat, kSkipDecimal, 4), s.wr(ios + kPrecision, kDigits, 8);
  s.wr(ios + kBuffer, s.gpr[RDX], 8), s.wr(ios + kFill, ' ', 1);
  s.gpr[RAX] = s.gpr[RCX];
}
void MakeIostream(PesState& s) {  // (stream, streambuf, standard): the count of what was read last, then as the other
  s.wr(s.gpr[RCX] + 8, 0, 8);
  MakeOstream(s);
}
void Unmake(PesState&) {}
void Sputc(PesState& s) {
  const uint8_t c = uint8_t(s.gpr[RDX]);
  s.gpr[RAX] = Put(s, s.gpr[RCX], c) ? c : ~0u;
}
void Sputn(PesState& s) {
  const uint64_t buffer = s.gpr[RCX], from = s.gpr[RDX], size = s.gpr[R8];
  uint64_t put = 0;
  while (put < size && Put(s, buffer, At<uint8_t>(from + put))) ++put;
  s.gpr[RAX] = put;
}
void ForwardSputn(PesState& s) {
  constexpr uint64_t kXsputn = 9 * 8;
  pes_dispatch_lookup(At<uint64_t>(At<uint64_t>(s.gpr[RCX]) + kXsputn)).fn(s);
}  // streambuf::sputn: xsputn of the buffer's class
void Setstate(PesState& s) {  // (ios, state, throw again): PES asks for no exceptions
  constexpr uint64_t kState = 0x10;
  s.wr(s.gpr[RCX] + kState, At<uint32_t>(s.gpr[RCX] + kState) | uint32_t(s.gpr[RDX]), 4);
}
void Setw(PesState& s) {
  s.wr(s.gpr[RCX], kSetw, 8), s.wr(s.gpr[RCX] + 8, uint64_t(int64_t(int32_t(s.gpr[RDX]))), 8);
  s.gpr[RAX] = s.gpr[RCX];
}
void SetWidth(PesState& s) { s.wr(s.gpr[RCX] + kIosWidth, s.gpr[RDX], 8); }
// ostream << a whole number of 32 bits, as the streams of MakeOstream are set: decimal, filled up on the left. Whether PES's entry takes signed ones is not
// known, and the one caller seen writes a stadium's number.
void PutNumber(PesState& s) {
  constexpr uint64_t kBuffer = 0x48, kFill = 0x58;
  const uint64_t stream = s.gpr[RCX], ios = stream + int32_t(At<uint32_t>(At<uint64_t>(stream) + 4)), buffer = At<uint64_t>(ios + kBuffer);
  if (int32_t(s.gpr[RDX]) < 0) Die("a stream is given a number above 31 bits", s.gpr[RDX]);
  std::string digits = std::to_string(uint32_t(s.gpr[RDX]));
  const uint64_t width = At<uint64_t>(ios + kIosWidth);
  if (digits.size() < width) digits.insert(0, width - digits.size(), char(At<uint8_t>(ios + kFill)));
  for (char c : digits) Put(s, buffer, uint8_t(c));
  s.wr(ios + kIosWidth, 0, 8);
  s.gpr[RAX] = stream;
}
