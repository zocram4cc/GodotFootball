#pragma once

#include <cstdint>
#include <initializer_list>

#include "pes/movestep.hpp"

// The words of a MOVESTEP request written as a list: MoveReq req = Request({U(kKind, 2), F(kFacing, 10.0f), B(kReorientFlag, 1)}).
namespace pestest {

struct RequestWord {
  int word;
  enum { kUnsigned, kFloat, kByte } type;
  uint32_t u;
  float f;
};

inline RequestWord U(int word, uint32_t v) { return {word, RequestWord::kUnsigned, v, 0.0f}; }
inline RequestWord F(int word, float v) { return {word, RequestWord::kFloat, 0, v}; }
inline RequestWord B(int word, uint8_t v) { return {word, RequestWord::kByte, v, 0.0f}; }

inline void Set(pes::MoveReq& req, std::initializer_list<RequestWord> words) {
  for (const RequestWord& w : words) {
    if (w.type == RequestWord::kUnsigned) req.SetU(w.word, w.u);
    if (w.type == RequestWord::kFloat) req.SetF(w.word, w.f);
    if (w.type == RequestWord::kByte) req.SetByte(w.word, static_cast<uint8_t>(w.u));
  }
}

// A request with these words; the others are zero.
inline pes::MoveReq Request(std::initializer_list<RequestWord> words) {
  pes::MoveReq req;
  Set(req, words);
  return req;
}

}  // namespace pestest
