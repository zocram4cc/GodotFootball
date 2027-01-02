// For a man in one of the states 0x140A6E5E0 names: ask 0x1409F8A50 afresh about the picture, and keep five of its answers in the
// man's record. What they are: OPEN.
#pragma once

#include <cstddef>
#include <cstdint>

#include "numbers.hpp"

namespace pes::man_view {

struct Question {
  uint32_t answer_a;
  uint8_t unknown_04[0x1C];
  float answer_b;
  int32_t asked;
  uint8_t unknown_28[0x0E];  // zero
  uint8_t answer_c, answer_e, unknown_38, answer_d, unknown_3A;
};
static_assert(offsetof(Question, answer_b) == 0x20 && offsetof(Question, answer_c) == 0x36 && offsetof(Question, answer_d) == 0x39);

struct Kept {
  float b;
  uint32_t a;
  uint8_t c, d, e;
};

template <typename He>
bool RefreshTheMansView(He& he, const Numbers& n) {
  if (he.RecordSaysSo() || he.StateSaysSo()) {
    Question question{};
    question.asked = n.asked;
    question.unknown_38 = uint8_t(n.first);
    he.Ask(question);
    he.Keep({question.answer_b, question.answer_a, question.answer_c, question.answer_d, question.answer_e});
  }
  return he.RecordSaysSo();
}

}  // namespace pes::man_view
