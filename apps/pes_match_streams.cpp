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
// What a stream writes for a number, by its flags, precision and width, filled up on the left unless it is told otherwise.
void PutFormatted(PesState& s, std::string text) {
  constexpr uint64_t kFlags = 0x18, kBuffer = 0x48, kFill = 0x58;
  constexpr uint32_t kLeft = 0x40;
  const uint64_t stream = s.gpr[RCX], ios = stream + int32_t(At<uint32_t>(At<uint64_t>(stream) + 4)), buffer = At<uint64_t>(ios + kBuffer);
  const uint64_t width = At<uint64_t>(ios + kIosWidth);
  if (text.size() < width) text.insert(At<uint32_t>(ios + kFlags) & kLeft ? text.size() : 0, width - text.size(), char(At<uint8_t>(ios + kFill)));
  for (char c : text) Put(s, buffer, uint8_t(c));
  s.wr(ios + kIosWidth, 0, 8);
  s.gpr[RAX] = stream;
}
template <class Number>
void PutNumber(PesState& s) {
  constexpr uint64_t kFlags = 0x18, kPrecision = 0x20;
  constexpr uint32_t kUpper = 0x04, kOctal = 0x400, kHex = 0x800, kScientific = 0x1000, kFixed = 0x2000;
  const uint64_t stream = s.gpr[RCX], ios = stream + int32_t(At<uint32_t>(At<uint64_t>(stream) + 4));
  const uint32_t flags = At<uint32_t>(ios + kFlags);
  char text[400];
  if constexpr (std::is_floating_point_v<Number>) {
    Number value;
    std::memcpy(&value, s.xmm[1], sizeof value);
    const char* const how = flags & kFixed ? "%.*f" : flags & kScientific ? "%.*e" : "%.*g";
    std::snprintf(text, sizeof text, how, int(At<uint64_t>(ios + kPrecision)), double(value));
  } else {
    const auto value = Number(s.gpr[RDX]);
    using Bits = std::conditional_t<sizeof(Number) == 8, uint64_t, std::conditional_t<sizeof(Number) == 2, uint16_t, uint32_t>>;
    if (flags & (kHex | kOctal)) std::snprintf(text, sizeof text, flags & kOctal ? "%llo" : flags & kUpper ? "%llX" : "%llx", static_cast<unsigned long long>(Bits(value)));
    else std::snprintf(text, sizeof text, "%s", std::to_string(value).c_str());
  }
  PutFormatted(s, text);
}
template void PutNumber<int32_t>(PesState&);
template void PutNumber<uint32_t>(PesState&);
template void PutNumber<uint16_t>(PesState&);
template void PutNumber<uint64_t>(PesState&);
template void PutNumber<float>(PesState&);
template void PutNumber<double>(PesState&);
void PutBool(PesState& s) { PutFormatted(s, uint8_t(s.gpr[RDX]) ? "1" : "0"); }
// ostream << a function: one that takes the stream, or its ios_base (std::hex and its like). The answer is the stream.
void PutByStream(PesState& s) {
  const uint64_t stream = s.gpr[RCX];
  s.gpr[RAX] = (CallBack(s, s.gpr[RDX], stream, 0), stream);
}
void PutByIos(PesState& s) {
  const uint64_t stream = s.gpr[RCX];
  s.gpr[RAX] = (CallBack(s, s.gpr[RDX], stream + int32_t(At<uint32_t>(At<uint64_t>(stream) + 4)), 0), stream);
}
