// Puts a function written by hand in the place of a translated one. The layer's build (tools/dev/translate/build_layer.py) finds the
// PES_REPLACE lines and makes those functions, and only those, weak: the one defined here is then everybody's.
#pragma once
#include <cstdint>
#include <functional>
#include <initializer_list>

#include "translated/pes_dispatch.hpp"
#include "translated/pes_state.hpp"

namespace pes {

struct Written {  // memory a function writes for its caller
  uint64_t at;
  uint64_t bytes;
  bool scratch = false;  // an argument's own place on the stack, which PES's function uses up: put back between the two, not compared
};

// The check build (target pes_match_check): PES's function and ours one after the other on the same state. They have to leave the same
// memory and the registers a caller relies on. `written` is what the function writes for its caller, and is compared as a whole. Whatever
// else PES's stores (the functions it calls write caches and scratch of their own) is put back before ours runs, and ours has to store it
// too, with the same value at the end; neither may store anywhere the other does not, but on a stack and in a block of the heap it takes and
// gives back within the call (a block is zeroed when it is taken, so nobody finds them there). A block the function keeps is given back after
// PES's side; ours has to keep the same blocks with the same bytes, and to give back the same older ones. The match goes on with ours.
// Only stores through PesMem are seen (the translated code's, and s.wr): a store of ours straight through At<T>() outside `written` is neither
// logged nor reported. A whole match compared with the translated one is what catches that. A function written by hand that ours calls stores
// its `written` that way: those bytes count as stored by ours, and have to hold what PES's left there.
void CheckReplaced(PesState& s, const char* name, void (*theirs)(PesState&), void (*ours)(PesState&), std::initializer_list<Written> written,
                   int answer_bytes = 0);
// For a function that gives orders to the rest of the match (starts a film, sends a message, writes the next step): carried out twice they would
// change the match. PES's runs where PES's side of another check asks for it, ours everywhere else, and nothing is compared.
void CheckNothing(PesState& s, void (*theirs)(PesState&), void (*ours)(PesState&), const char* name, std::initializer_list<Written> written,
                  int answer_bytes = 0);
inline constexpr int kAnswersAFloat = -1;  // instead of answer_bytes: the answer is a float in xmm0
// For cases made up in the middle of a match (tests/made_up): told of every call that is about to be checked; the counts so far are forgotten; they are told.
inline void (*g_before_call)(PesState& s, const char* name) = nullptr;
void StartTallyAnew();
void KeepLineCounts();  // in a build that counts lines (GF_PES_COUNT_LINES): writes them down; else nothing
void ForTallies(const std::function<void(const char* name, uint64_t calls, uint64_t differ, uint64_t by_itself)>& told);
uint64_t ReplacedDiffer();  // the calls so far that left something else
// Set by the match's heap, so that the check can put it back as it was between the two sides: what PES's side kept is given back, what it gave
// back of older blocks is taken again.
inline void (*g_heap_give_back)(uint64_t at) = nullptr;
inline void (*g_heap_take_again)(uint64_t at) = nullptr;
#ifdef PES_CHECK
void HeapTaken(uint64_t at, uint64_t bytes);  // the match's heap tells the check
void HeapGivenBack(uint64_t at);
void TellWhichOfOurs();  // the function written by hand that runs now, for a crash
void ReportReplaced();  // every function's calls and differences, to stderr: for an end that runs no atexit
#else
inline void TellWhichOfOurs() {}
inline void ReportReplaced() {}
inline void HeapTaken(uint64_t, uint64_t) {}
inline void HeapGivenBack(uint64_t) {}
#endif

}  // namespace pes

// PES_REPLACE(address, our function, {memory it writes}...): the last may use the registers of `s` at entry.
#ifdef PES_CHECK
#define PES_REPLACE(va, ours, ...)       \
  void pes_generated_##va(PesState& s);  \
  void pes_fn_##va(PesState& s) { pes::CheckReplaced(s, #va, pes_generated_##va, ours, {__VA_ARGS__}); }
// As above, for a function whose caller reads that many bytes of rax.
#define PES_REPLACE_ANSWERS(va, ours, bytes, ...) \
  void pes_generated_##va(PesState& s);           \
  void pes_fn_##va(PesState& s) { pes::CheckReplaced(s, #va, pes_generated_##va, ours, {__VA_ARGS__}, bytes); }
// As PES_REPLACE, for a function that gives orders: pes_match_check does not compare it. How it was proven belongs into the module's README.
#define PES_REPLACE_ORDERS(va, ours, ...) \
  void pes_generated_##va(PesState& s);   \
  void pes_fn_##va(PesState& s) { pes::CheckNothing(s, pes_generated_##va, ours, #va, {__VA_ARGS__}); }
// One that gives orders and whose caller reads that many bytes of rax.
#define PES_REPLACE_ORDERS_ANSWERS(va, ours, bytes, ...) \
  void pes_generated_##va(PesState& s);                  \
  void pes_fn_##va(PesState& s) { pes::CheckNothing(s, pes_generated_##va, ours, #va, {__VA_ARGS__}, bytes); }
// And for one whose answer is a float.
#define PES_REPLACE_ANSWERS_A_FLOAT(va, ours, ...) PES_REPLACE_ANSWERS(va, ours, pes::kAnswersAFloat, __VA_ARGS__)
#else
#define PES_REPLACE(va, ours, ...) \
  void pes_fn_##va(PesState& s) { ours(s); }
#define PES_REPLACE_ANSWERS(va, ours, bytes, ...) PES_REPLACE(va, ours)
#define PES_REPLACE_ORDERS(va, ours, ...) PES_REPLACE(va, ours)
#define PES_REPLACE_ORDERS_ANSWERS(va, ours, bytes, ...) PES_REPLACE(va, ours)
#define PES_REPLACE_ANSWERS_A_FLOAT(va, ours, ...) PES_REPLACE(va, ours)
#endif
// For a function PES2021.exe does not hold as it runs: there is no PES's to compare with, so ours alone runs in the check build too.
#define PES_REPLACE_MISSING(va, ours) \
  void pes_fn_##va(PesState& s) { ours(s); }
