// Between PES's match and box_run.hpp: (the asker's record, the man) -> whether, writing nothing but its own stack.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "box_run.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140615180) X(1406138B0) X(140A63950) X(140A714E0) X(140A4C9A0) X(1405A3080) X(140A62850) X(141E532D0) X(140A6C6D0) X(140A75740)  \
  X(1405A4830) X(140A4C720) X(140655660) X(140A76240) X(140A92D40) X(14043A0A0) X(140A6E6B0) X(140A58320) X(1404C8EA0) X(140612D70)  \
  X(140616CB0) X(140616490) X(140615AC0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::box_run::Vec3;
using pes::touch::AddressOf;
using pes::touch::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrame = 0x180, kVelocityAt = 0x50, kAheadAt = 0x60, kPointAt = 0x80, kOtherAt = 0x90;  // of our stack
constexpr uint64_t kAskerTeams = 0x00, kAskerPlaces = 0x08, kAskerNumber = 0x18;  // of the asker's record
constexpr uint64_t kPlannedPlaces = 0x48F4, kPlaceBytes = 12;                    // by a man's number
constexpr uint64_t kMayNotAsk = 0x24D38, kMayNotAskMen = 0x24D44, kSidesLine = 0x44, kSidesLineBytes = 20;  // of the analysis
constexpr uint64_t kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;

class Memory : public pes::box_run::Match {
 public:
  Memory(PesState& s, uint64_t asker, uint32_t man)
      : s_(s), asker_(asker), teams_(At<uint64_t>(asker + kAskerTeams)), man_(man),
        analysis_(At<uint64_t>(teams_ + pes::touch::kTeamsAnalysis)), side_(man >= pes::box_run::kTeamSize && man < pes::box_run::kPlayers) {}

  uint32_t Man() const override { return man_; }
  float Forward() override { return ForwardByte(); }
  float Heading() override { return At<float>(Team() + pes::touch::kTeamHeading); }
  float BoxLine() override { return At<float>(Field() + kFieldBoxLine); }
  float BoxHalfWidth() override { return At<float>(Field() + kFieldBoxHalfWidth); }
  Vec3 Ball() override { return At<Vec3>(analysis_ + pes::touch::kAnalysisBall); }
  Vec3 Position(uint32_t player) override { return MotionOf(player).at; }
  bool Flag() override { return Ask(pes_fn_140615180, asker_, man_); }
  uint32_t RunsOff() override { return Ask<uint32_t>(pes_fn_1406138B0, asker_); }
  bool HeldToHisPlace() override {
    return Ask(pes_fn_140A63950, teams_, At<uint32_t>(asker_ + kAskerNumber), pes::box_run::kNumbers.places_kind, man_);
  }
  float PlannedZ() override {
    const uint64_t number = man_ < pes::box_run::kPlayers ? man_ % pes::box_run::kTeamSize : 0;
    return At<Vec3>(At<uint64_t>(asker_ + kAskerPlaces) + number * kPlaceBytes + kPlannedPlaces).z;
  }
  uint32_t Mate(int at) override {
    return At<pes::touch::Ranking>(Ask<uint64_t>(pes_fn_140A714E0, analysis_, uint8_t(ForwardByte()))).men[side_][at].number;
  }
  bool IsBeyond(uint32_t player, float margin) override { return Ask(pes_fn_140A4C9A0, teams_, player, margin); }
  bool IsToldNotToAsk() override {
    if (At<uint8_t>(analysis_ + kMayNotAsk) == 0) return false;
    const uint32_t number = man_ < pes::box_run::kPlayers ? man_ % pes::box_run::kTeamSize : 0;
    return At<int32_t>(analysis_ + kMayNotAskMen) >> number & 1;
  }
  bool FarPointIsTaken() override {
    const int other = side_ ^ 1;
    At<Vec3>(Slot(kPointAt)) = {At<float>(analysis_ + kSidesLine + uint64_t(other) * kSidesLineBytes), 0, Ball().z};
    return Ask(pes_fn_1405A3080, teams_, man_, Slot(kPointAt), uint8_t{1}, uint8_t{1});
  }
  uint32_t NearestOpponent() override { return Ask<uint32_t>(pes_fn_140A62850, teams_, man_); }
  float HisSpeed() override {
    const Vec3 v = Velocity(man_);
    return std::sqrt(v.z * v.z + v.x * v.x);
  }
  float FramesPerSecond() override { return Ask<float>(pes_fn_141E532D0); }
  Vec3 Ahead(int ticks, float speed) override {
    const pes::touch::Motion& motion = MotionOf(man_);
    Ask<void>(pes_fn_140A75740, AddressOf(motion), Slot(kAheadAt), ticks, AddressOf(motion.at), speed, uint8_t{0});
    return At<Vec3>(Slot(kAheadAt));
  }
  bool CanTakePart() override { return Ask(pes_fn_1405A4830, teams_, man_, uint8_t{0}, uint8_t{1}); }
  bool IsPast(float of, float than, float margin) override { return Ask(pes_fn_140A4C720, of, than, uint8_t(ForwardByte()), margin); }
  uint32_t TicksTo(uint32_t player, const Vec3& point) override {
    At<Vec3>(Slot(kOtherAt)) = point;
    return Ask<uint32_t>(pes_fn_140655660, teams_, player, Slot(kOtherAt), uint8_t{0}, uint8_t{0});
  }
  Vec3 Aim(uint32_t player) override { return At<Vec3>(Ask<uint64_t>(pes_fn_140A76240, AddressOf(MotionOf(player)))); }
  Vec3 Velocity(uint32_t player) override {
    const pes::touch::Motion& motion = MotionOf(player);
    const float per_tick = pes::box_run::kNumbers.walking_m_s / FramesPerSecond();
    return At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, AddressOf(motion), Slot(kVelocityAt), per_tick));
  }
  float Atan2(float along_x, float along_z) override { return Ask<float>(pes_fn_140A92D40, along_x, along_z); }
  float Turn(float from, float to) override { return Ask<float>(pes_fn_14043A0A0, from, to); }
  int GaitOf(uint32_t player) override { return Ask<uint8_t>(pes_fn_140A6E6B0, AddressOf(MotionOf(player))); }
  int RankOfHisState(uint32_t player) override { return Ask<int32_t>(pes_fn_140A58320, pes::touch::InfoOf(s_, player)); }
  float DistanceSquared(uint32_t a, uint32_t b) override { return Ask<float>(pes_fn_1404C8EA0, analysis_, a, b); }
  bool LastA(uint32_t player) override { return Ask(pes_fn_140612D70, asker_, player); }
  bool LastB(uint32_t player) override { return Ask(pes_fn_140616CB0, asker_, player); }
  bool LastC(uint32_t player) override { return Ask(pes_fn_140616490, asker_, player); }

 private:
  template <class R = bool, class... A>
  R Ask(void (*fn)(PesState&), A... args) { return CallFromPesFrame<R>(s_, fn, args...); }
  const pes::touch::Motion& MotionOf(uint32_t player) { return pes::touch::MotionOf(s_, player); }
  uint64_t Team() { return pes::touch::TeamOf(s_, side_); }
  int8_t ForwardByte() { return At<int8_t>(Team() + pes::touch::kTeamForward); }
  static uint64_t Field() { return At<uint64_t>(Main() + pes::touch::kMainField); }
  uint64_t Slot(uint64_t at) { return s_.gpr[RSP] + at; }

  PesState& s_;
  const uint64_t asker_, teams_;
  const uint32_t man_;
  const uint64_t analysis_;
  const int side_;
};

void MayRunInTheBox(PesState& s) {
  const uint64_t asker = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  Memory match(s, asker, man);
  const bool may = pes::box_run::MayRunInTheBox(match);
  s.gpr[RSP] = entry;
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(140615AC0, MayRunInTheBox, 1)
