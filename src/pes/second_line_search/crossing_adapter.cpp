// 0x1405A2850 as PES calls it: (match AI, man, spot, mate).
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "crossing.hpp"

#define PES_FUNCTIONS(X)                                                                                                            \
  X(140A48A10) X(140A48A30) X(140A4F210) X(1405A4830) X(140596C30) X(1405976D0) X(140596560) X(140A4C9A0) X(140A92D40) X(140A76240) \
  X(140439EF0) X(14043A0A0) X(140A90D80) X(140A8F7C0) X(140A4C720) X(14043C430) X(141E532D0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace search = pes::second_line_search;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr uint64_t kTeamForward = 0x254, kAnalysisOfMatchAi = 0x18, kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14, kBodyPlace = 0x55C;

class Ask final : public search::Crossing {
 public:
  Ask(PesState& s, uint64_t match_ai, int man, uint64_t spot, int mate) : s_(s), match_ai_(match_ai), man_(man), mate_(mate), spot_(spot) {
    mine_ = Body(man) + kBodyPlace;
    side_ = man >= 11 && man < 22;
    forward_ = At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamForward);
  }

  float Heading_deg() override {
    CallFromPesFrame(s_, pes_fn_140A4F210, AddressOf(heading_), forward_);
    return heading_[0];
  }
  bool IsRunning(bool mate) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, match_ai_, mate ? mate_ : man_, 0, 1); }
  search::Point3 MyTarget() override {
    search::Point3 target{};
    if (!IsRunning(false)) {
      float out[4] = {};
      target = At<search::Point3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140596C30, AddressOf(out), match_ai_, man_));
    } else if (!CallFromPesFrame<bool>(s_, pes_fn_1405976D0, match_ai_, man_, mine_, spot_, AddressOf(heading_), 10.0f, AddressOf(target))) {
      target = At<search::Point3>(spot_);
      CallFromPesFrame(s_, pes_fn_140596560, match_ai_, man_, AddressOf(target), -1.0f);
    }
    return target;
  }
  bool BehindTheBall(bool mate, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C9A0, match_ai_, mate ? mate_ : man_, slack); }
  search::Point3 Mine() override { return At<search::Point3>(mine_); }
  search::Point3 Mates() override { return At<search::Point3>(mates_); }
  search::Point3 MatesTarget() override { return At<search::Point3>(mates_target_); }
  float Bearing_deg(const search::Point3& from, const search::Point3& to) override {
    if (to.z == from.z && to.x == from.x) return 0.0f;
    float turn = CallFromPesFrame<float>(s_, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0.0f > turn) turn += 6.2831854820251465f;
    return turn * 57.2957763671875f;
  }
  float MateBearing_deg() override {
    mates_ = Body(mate_) + kBodyPlace;
    mates_target_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A76240, Body(mate_));
    return CallFromPesFrame<float>(s_, pes_fn_140439EF0, mates_, mates_target_);
  }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }
  bool Cross(search::Point3& at, const search::Point3& a, const search::Point3& b, const search::Point3& c,
             const search::Point3& d) override {
    return CallFromPesFrame<bool>(s_, pes_fn_140A90D80, AddressOf(at), AddressOf(a), AddressOf(b), AddressOf(c), AddressOf(d));
  }
  void Move(search::Point3& point, float bearing, float metres) override {
    CallFromPesFrame(s_, pes_fn_140A8F7C0, AddressOf(point), AddressOf(bearing), metres);
  }
  bool PastTheirLine(float along, float slack) override {
    const uint64_t analysis = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    const int other = uint32_t(side_) < 2 ? side_ ^ 1 : 0;
    const float line = At<float>(analysis + kAnalysisTheirLine + kAnalysisLineBytes * other);
    return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack);
  }
  float Pace(float value) override { return CallFromPesFrame<float>(s_, pes_fn_14043C430, value); }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }

 private:
  uint64_t Body(int man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }

  PesState& s_;
  const uint64_t match_ai_;
  const int man_, mate_;
  const uint64_t spot_;
  uint64_t mine_ = 0, mates_ = 0, mates_target_ = 0;
  int side_ = 0;
  uint8_t forward_ = 0;
  float heading_[4] = {};
};

void MatesWayFirst(PesState& s) {
  const pes::StackRoom room(s, 0x118);
  Ask ask(s, s.gpr[RCX], int(uint32_t(s.gpr[RDX])), s.gpr[R8], int(uint32_t(s.gpr[R9])));
  const search::CrossingNumbers numbers;
  s.gpr[RAX] = search::AMatesWayComesFirst(ask, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(1405A2850, MatesWayFirst, 1)
