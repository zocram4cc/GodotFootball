// Made-up cases for functions, or branches of them, that no match reaches. With PES_MADE_UP=N pes_match_check forks at every N-th frame for each case: the
// copy calls the function many times with what the case makes up, PES's side against ours (pes_replace.hpp), says what differed and is thrown away. The
// match never notices, and a case may write wherever it likes.
//
//   MADE_UP(140A621D0) { c.Call(c.Int(-2, 3)); }                         // between two frames
//   MADE_UP_AT(14063D1C0, 14063D2F0) { c.Call(c.Arg(1), ...); }          // where the match calls 14063D2F0, with that call's arguments at hand
//
// Between two frames PES's tables of teams, squads, motions and records are empty: a case that needs Team() and the like waits for a function that is called
// while the players think, such as 142110C90 (the start of a man's tick: his brain, what he knows). `ENDED` in the output is a case that crashed: as a
// rule its arguments are ones PES never gives, so look at them before the function.
//
// The body is one call, run kRounds times with other random numbers. Integers and addresses in `Call` go as integers, floats as floats.
#pragma once

#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <random>

#include "pes/pes_call.hpp"
#include "pes/pes_replace.hpp"

namespace pes {
extern bool g_is_a_copy;  // of the match, to be thrown away: what gives orders is compared like any other function (pes_check.cpp)
}

namespace pes::made_up {

constexpr int kRounds = 400;
constexpr uint64_t kMatchMain = 0x1436F3DC8;

class Case {
 public:
  Case(PesState& state, void (*function)(PesState&), uint64_t seed) : s(state), function_(function), random_(seed) {}

  PesState& s;  // as it was where the match was left: between two frames, or at the entry of the function the case waits for

  int64_t Int(int64_t low, int64_t high) { return std::uniform_int_distribution<int64_t>(low, high)(random_); }
  bool Chance(double p) { return std::bernoulli_distribution(p)(random_); }
  float Float(float low, float high) { return std::uniform_real_distribution<float>(low, high)(random_); }
  template <typename T>
  T One(std::initializer_list<T> of) { return *(of.begin() + Int(0, int64_t(of.size()) - 1)); }

  // Memory of the case's own, 16-aligned, full of random bytes (or of `fill`); it stays until the copy of the match is gone.
  uint64_t Room(uint64_t bytes);
  uint64_t Room(uint64_t bytes, uint8_t fill);
  template <typename T>
  void Poke(uint64_t at, T value) { At<T>(at) = value; }

  // The nth argument (from 1) of the call the case waits for.
  uint64_t Arg(int nth) const { return nth <= 4 ? s.gpr[kIntegers[nth - 1]] : At<uint64_t>(s.gpr[4] + 8 * uint64_t(nth)); }
  float ArgFloat(int nth) const { return nth <= 4 ? s.x_f32(nth - 1) : At<float>(s.gpr[4] + 8 * uint64_t(nth)); }

  uint64_t Main() const { return At<uint64_t>(kMatchMain); }
  // Not between two frames.
  uint64_t Team(int side) { return PartOf(0x1928, side); }
  uint64_t Squad(int side) { return PartOf(0x1978, side); }
  uint64_t Motion(int man) { return PartOf(0x1DD8, man); }  // the referees' too: up to 25
  uint64_t Record(int man) { return PartOf(0x25F8, man); }

  // What one of PES's own functions answers. The registers are put back, so that the call the case waits for keeps its arguments (Arg, CallAsGiven).
  template <typename Result = uint64_t, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    decltype(s.gpr) integers;
    decltype(s.xmm) floats;
    std::memcpy(integers, s.gpr, sizeof integers), std::memcpy(floats, s.xmm, sizeof floats);
    struct PutBack {
      PesState& s;
      const decltype(integers)& integers_;
      const decltype(floats)& floats_;
      ~PutBack() { std::memcpy(s.gpr, integers_, sizeof s.gpr), std::memcpy(s.xmm, floats_, sizeof s.xmm); }
    } const put_back{s, integers, floats};
    return pes::Call<Result>(s, function, arguments...);
  }
  template <typename... Arguments>
  void Call(Arguments... arguments) { pes::Call(s, function_, arguments...); }
  // With the arguments the match has just given, after the case has changed something.
  void CallAsGiven() { function_(s); }

 private:
  static constexpr int kIntegers[] = {1, 2, 8, 9};
  uint64_t PartOf(uint64_t table, int which);
  void (*function_)(PesState&);
  std::mt19937_64 random_;
};

using Body = void (*)(Case&);
bool List(const char* name, void (*function)(PesState&), Body body, const char* where);

// pes_match_check calls this after every frame.
void AfterFrame(PesState& s, int frame);

}  // namespace pes::made_up

#define MADE_UP_LISTED(va, where)                                                                                  \
  void pes_fn_##va(PesState& s);                                                                                   \
  static void MadeUp_##va(pes::made_up::Case& c);                                                                  \
  static const bool g_made_up_##va = pes::made_up::List(#va, pes_fn_##va, MadeUp_##va, where);                     \
  static void MadeUp_##va(pes::made_up::Case& c)
#define MADE_UP(va) MADE_UP_LISTED(va, nullptr)
#define MADE_UP_AT(va, where) MADE_UP_LISTED(va, #where)
