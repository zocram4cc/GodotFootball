// Between PES's match and hold.hpp: is a man still held by the dead ball (0x1409243F0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "hold.hpp"

#define PES_FUNCTIONS(X) X(140A489A0) X(140A489D0) X(140A3AEE0) X(141E532E0) X(141E532D0) X(140A73E30) X(140A73E20) X(140A4C610) X(140A4C580) X(140A4C680) X(140A4C6B0) X(140A4C540) X(140A3E3B0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x118;  // PES's stack below its caller's: what it calls runs there
// Where on it PES keeps the two numbers and its copy of the analysis' record, which it lends out.
constexpr uint64_t kFirst = 0x20, kSecond = 0x24, kRecord = 0x30, kRecordBytes = 0x88;
constexpr uint64_t kManPlayer = 0x18, kManTeams = 0x7E0, kAnalysisRecord = 0x24F2C, kTeamsEvents = 0xE0;
constexpr uint64_t kRecordSince = 0x08, kRecordSide = 0x14, kRecordMan = 0x18;  // from the record's start
constexpr uint64_t kMatchPlay = 0x116C, kMatchFrame = 0x1198, kEventForbids = 0x2C;
constexpr int kPlayStopped = 2;

class Man {
 public:
  Man(PesState& s, uint64_t self, uint64_t stack)
      : s_(s), self_(self), stack_(stack), teams_(At<uint64_t>(self + kManTeams)), me_(At<int32_t>(self + kManPlayer)) {
    const uint64_t analysis = At<uint64_t>(teams_ + kTeamsAnalysis);
    scene_ = Ask<uint64_t>(pes_fn_140A489A0, Main(), me_);
    match_ = At<uint64_t>(Main() + kMainMatch);
    std::memcpy(reinterpret_cast<void*>(stack + kRecord), reinterpret_cast<const void*>(analysis + kAnalysisRecord), kRecordBytes);
  }

  bool IsPlayStopped() const { return At<int32_t>(match_ + kMatchPlay) == kPlayStopped; }
  bool IsTheNamedManStill(int seconds) {
    const int side = me_ >= kTeamSize && me_ < kPlayers;
    if (At<int32_t>(stack_ + kRecord + kRecordSide) != side) return false;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A489D0, Main(), side);
    if (Ask<int32_t>(pes_fn_140A3AEE0, team, uint32_t(me_)) != At<int32_t>(stack_ + kRecord + kRecordMan)) return false;
    const uint32_t since = uint32_t(At<int32_t>(match_ + kMatchFrame)) - At<uint32_t>(stack_ + kRecord + kRecordSince);
    return since <= Ask<uint32_t>(pes_fn_141E532E0) * uint32_t(seconds);
  }
  bool SceneRuns() { return Ask<bool>(pes_fn_140A73E30, scene_); }  // INF
  int SceneNumber() { return At<int32_t>(Ask<uint64_t>(pes_fn_140A73E20, scene_)); }
  bool FirstTimeIsUnder(float seconds) {
    const float limit = Ask<float>(pes_fn_141E532D0) * seconds;
    const Held six(s_, 6, limit), seven(s_, 7, 10);  // PES holds both in registers its callees save
    At<float>(stack_ + kSecond) = 10;
    At<float>(stack_ + kFirst) = limit;
    const bool answers = Ask<bool>(pes_fn_140A4C610, teams_, stack_ + kFirst);
    return answers && limit > At<float>(stack_ + kFirst);
  }
  bool SecondNumberIsUnder(float limit) {
    const Held seven(s_, 7, limit);
    const bool answers = Ask<bool>(pes_fn_140A4C580, teams_, stack_ + kSecond);
    return answers && limit > At<float>(stack_ + kSecond);
  }
  bool EitherOfTwoSideTests() { return Ask<bool>(pes_fn_140A4C680, teams_) || Ask<bool>(pes_fn_140A4C6B0, teams_); }
  bool IsInSideState(int state) { return Ask<bool>(pes_fn_140A4C540, teams_, state); }
  bool TheEventForbidsIt() {
    return At<uint8_t>(Ask<uint64_t>(pes_fn_140A3E3B0, At<uint64_t>(teams_ + kTeamsEvents), stack_ + kRecord, 0) + kEventForbids) != 0;
  }

 private:
  class Held {
   public:
    Held(PesState& s, int which, float value) : s_(s), which_(which) {
      std::memcpy(saved_, &s.xmm[which], sizeof(saved_));
      s.xmm[which][0] = std::bit_cast<uint32_t>(value), s.xmm[which][1] = 0;
    }
    ~Held() { std::memcpy(&s_.xmm[which_], saved_, sizeof(saved_)); }

   private:
    PesState& s_;
    const int which_;
    uint64_t saved_[2];
  };
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t self_, stack_, teams_;
  const int32_t me_;
  uint64_t scene_ = 0, match_ = 0;
};

// (the man) -> whether
void Held(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  s.gpr[RSP] = entry - kFrame;
  Man he(s, s.gpr[RCX], entry - kFrame);
  const bool held = pes::dead_ball_hold::IsStillHeld(he);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = held;
}

}  // namespace

PES_REPLACE_ANSWERS(1409243F0, Held, 1)
