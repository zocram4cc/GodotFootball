// The end of a run ahead of the ball where PES asks it: what stop.hpp's Match asks, read out of PES's memory, and PES's functions.
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../team_shape.hpp"
#include "stop.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140A48A30) X(140A534A0) X(140439EF0) X(14043A0A0) X(140A4C720) X(140A513A0) X(140A627E0) X(140A4FEA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::Vec3;
using pes::runs::kBodyX;
using pes::shape::AddressOf;
using pes::shape::Main;
using namespace pes::ahead_stop;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kAnalysisLine = 0x44, kAnalysisLineBytes = 20,
                   kAnalysisNearest = 0x22E4C, kAnalysisNearestBytes = 0xC8, kAnalysisSideBytes = 0x58;
constexpr uint64_t kStackBytes = 0xA8;  // PES's stack below its caller's
constexpr uint64_t kRecordWho = 0x00, kRecordValue = 0x18, kBodyFacing = 0x554;

class PesMatch : public Match {
 public:
  PesMatch(PesState& s, uint64_t ai, uint64_t record, uint32_t player)
      : s_(s), ai_(ai), record_(record), side_(int32_t(player) >= int(kTeamSize) && int32_t(player) < int(kPlayers)) {}

  bool CanStillPlay(uint32_t player) override { return Call<bool>(s_, pes_fn_140A534A0, ai_, player); }
  float Value() override { return At<float>(record_ + kRecordValue); }
  float AttackHeading() override { return At<float>(Team() + pes::defence::kTeamAttackHeading); }
  Vec3 Place(uint32_t player) override { return At<Vec3>(Body(player) + kBodyX); }
  Vec3 BallPlace() override { return At<Vec3>(Analysis() + kAnalysisBall); }
  float BearingFromBall(uint32_t player) override {
    const uint64_t body = Body(player);
    At<uint64_t>(s_.gpr[4] + kStackBytes + 0x28) = Analysis() + kAnalysisBall;  // PES keeps it in its fifth argument's place
    return Call<float>(s_, pes_fn_140439EF0, Analysis() + kAnalysisBall, body + kBodyX);
  }
  float Turn(float from, float to) override { return Call<float>(s_, pes_fn_14043A0A0, from, to); }
  float BoxLine() override { return At<float>(At<uint64_t>(Main() + kMainPitch) + 0x18); }
  float Forward() override { return float(At<int8_t>(Team() + pes::defence::kTeamForward)); }
  bool IsBeyondTheirLine(uint32_t player, float margin) override {
    const float line = At<float>(Analysis() + kAnalysisLine + kAnalysisLineBytes * uint64_t(Other()));
    return Past(line, At<float>(Body(player) + kBodyX), margin);
  }
  bool IsBeyondTheOtherLine(uint32_t player, float margin) override {
    const float line = Call<float>(s_, pes_fn_140A513A0, ai_, At<uint32_t>(record_ + kRecordWho));
    return Past(line, At<float>(Body(player) + kBodyX), margin);
  }
  bool NearestOpponent(uint32_t player, float& squared) override {
    const uint64_t list = Analysis() + kAnalysisNearest +
                          (int32_t(player) < int(kPlayers) ? kAnalysisNearestBytes * uint64_t(int64_t(int32_t(player))) : 0) +
                          kAnalysisSideBytes * uint64_t(Other());
    if (At<uint32_t>(list) >= kPlayers) return false;
    squared = At<float>(list + 4);
    return true;
  }
  uint32_t Carrier() override { return Call<uint32_t>(s_, pes_fn_140A627E0, ai_, 0); }
  bool OpponentTheWayFromTheBall(float cone, float reach) override {
    return Call<bool>(s_, pes_fn_140A4FEA0, ai_, Other(), Analysis() + kAnalysisBall, AttackHeading(), cone, reach, 0.0f, uint8_t(1));
  }
  float Facing(uint32_t player) override { return At<float>(Body(player) + kBodyFacing); }

 private:
  int Other() const { return side_ ^ 1; }
  uint64_t Team() { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side_); }
  uint64_t Analysis() const { return At<uint64_t>(ai_ + kAnalysisOfMatchAi); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  bool Past(float a, float b, float slack) {
    return Call<bool>(s_, pes_fn_140A4C720, a, b, At<uint8_t>(Team() + pes::defence::kTeamForward), slack);
  }

  PesState& s_;
  const uint64_t ai_, record_;
  const int side_;
};

// (the match's AI, the record, the man, unused, the flags) -> true: over
void AheadRunIsOver(PesState& s) {
  const uint64_t ai = s.gpr[RCX], record = s.gpr[RDX], flags = At<uint64_t>(s.gpr[4] + 0x28);
  const uint32_t player = uint32_t(s.gpr[R8]);
  const pes::StackRoom room(s, kStackBytes);
  PesMatch m(s, ai, record, player);
  s.gpr[RAX] = IsOver(m, player, At<Flags>(flags), Numbers{});
}

}  // namespace

PES_REPLACE_ANSWERS(140670230, AheadRunIsOver, 1, {s.gpr[4] + 0x28, 8})
