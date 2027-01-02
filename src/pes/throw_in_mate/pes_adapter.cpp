// Between PES's match and rule.hpp: (the thought, what every thought is given) -> the mate, 255: none
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../kick_memory.hpp"
#include "../pes_replace.hpp"
#include "rule.hpp"

#define PES_FUNCTIONS(X) \
  X(141E5D4C0) X(140A48A30) X(140A48A10) X(140A714A0) X(142118D20) X(14043B8B0) X(1405D06C0) X(141E532E0) X(14063DAB0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::kick::kNearLists;
using pes::kick::NearTo;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };
constexpr uint64_t kFrame = 0x178;
constexpr uint64_t kTeamsAnalysis = 0x18, kTeamEnd = 0x254, kTeamAllows = 0x4C00, kMotionAt = 0x55C;
constexpr uint64_t kAnalysisFromTheBall = 0x247D4;
constexpr uint64_t kNoteNearest = 0x20, kNoteFarthest = 0x24, kThoughtLaneFlag = 0x3D;

class Thrower {
 public:
  Thrower(PesState& s, uint64_t thought, uint64_t t_at)
      : s_(s), thought_(thought), t_(At<Thought>(t_at)), me_(uint32_t(t_.he->player)), side_(me_ >= kTeamSize && me_ < kPlayers) {}

  uint32_t Me() const { return me_; }
  void LookAtThem(uint32_t note) {
    note_ = CallFromPesFrame<uint64_t>(s_, pes_fn_141E5D4C0, t_.unknown_10, note);
    analysis_ = At<uint64_t>(t_.teams + kTeamsAnalysis);
    team_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_);
    mine_ = Motion(me_);
    end_ = At<uint8_t>(team_ + kTeamEnd);
    list_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, analysis_, uint32_t(end_));
  }
  uint32_t Listed(uint32_t i) const { return At<uint32_t>(list_ + uint64_t(side_ * kTeamSize + i) * 8); }
  bool CanGetIt(uint32_t mate) { return CallFromPesFrame<uint32_t>(s_, pes_fn_142118D20, t_.view + kViewPasses, mate % kTeamSize) == kCanGetIt; }
  bool TeamAllows(uint32_t mate) const { return At<uint32_t>(team_ + kTeamAllows + uint64_t(mate % kTeamSize) * 4) != 0; }
  void LookAt(uint32_t mate) { his_ = Motion(mate); }
  float DistanceTo(uint32_t mate) { return CallFromPesFrame<float>(s_, pes_fn_14043B8B0, analysis_, me_, mate); }
  float NearestThrow() const { return At<float>(note_ + kNoteNearest); }
  float FarthestThrow() const { return At<float>(note_ + kNoteFarthest); }
  float End() const { return float(int8_t(end_)); }
  float HisX() const { return At<float>(mine_ + kMotionAt); }
  float MateX() const { return At<float>(his_ + kMotionAt); }
  bool IsMarked(uint32_t mate, float squared) const {
    const uint32_t other = side_ < 2 ? side_ ^ 1u : 0;
    const NearTo& near = At<NearTo>(analysis_ + kNearLists + uint64_t(mate) * sizeof(NearTo));
    const NearTo::Man& first = near.others[other][0];
    return first.player <= 21 && squared > first.squared_distance;
  }
  bool IsTheWayClear(uint32_t mate, float room, const pes::throw_in_mate::Numbers& n) {
    float bearing = At<float>(analysis_ + kAnalysisFromTheBall + uint64_t(mate) * 4) + 180.f;
    if (0.f <= bearing) {
      if (!(bearing < 360.f)) bearing += -360.f;
    } else {
      bearing += 360.f;
    }
    float direction[2];
    const uint64_t way = CallFromPesFrame<uint64_t>(s_, pes_fn_1405D06C0, AddressOf(direction), bearing);
    const Vec3 at = At<Vec3>(his_ + kMotionAt);
    const int32_t player = t_.he->player;
    const uint32_t ticks = CallFromPesFrame<uint32_t>(s_, pes_fn_141E532E0) / n.quarter;
    return CallFromPesFrame<bool>(s_, pes_fn_14063DAB0, t_.teams, player, AddressOf(at), way, room, n.lane_angle, uint8_t(0), ticks,
                                  At<uint8_t>(thought_ + kThoughtLaneFlag), -1);
  }

 private:
  uint64_t Motion(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t thought_;
  const Thought& t_;
  const uint32_t me_, side_;
  uint64_t note_ = 0, analysis_ = 0, team_ = 0, mine_ = 0, his_ = 0, list_ = 0;
  uint8_t end_ = 0;
};

void WhomToThrowTo(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Thrower he(s, s.gpr[RCX], s.gpr[RDX]);
  s.gpr[RSP] = entry - kFrame;
  s.gpr[RAX] = pes::throw_in_mate::Mate(he, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ANSWERS(142135700, WhomToThrowTo, 4)
