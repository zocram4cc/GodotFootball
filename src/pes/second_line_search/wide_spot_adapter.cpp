// 0x140593E30 as PES calls it: (match AI, path, man, spot). The path is what 0x140591B70 filled: a side, then two angles.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "wide_spot.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A48A30) X(140A48A10) X(14043A0A0) X(140A4C720) X(140A4F210) X(14043C430) X(140A714E0) X(1405A4830) X(141E532D0) X(140458740) \
  X(140481B00) X(140A6C6D0)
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

constexpr uint64_t kTeamForward = 0x254, kTeamOrders = 0xA2A0, kTeamWord290 = 0x290, kTeamWordStride = 64, kMainMatch = 0x270,
                   kMainPitch = 0x2AA8, kMatchOnPitch = 0x1748, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C,
                   kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14, kBodyPlace = 0x55C, kPitchLine14 = 0x14, kPitchFar = 0x18,
                   kPitchLine1C = 0x1C;

class Ask final : public search::WideSpotAsks {
 public:
  Ask(PesState& s, uint64_t match_ai, uint64_t path, uint32_t man, uint64_t spot)
      : s_(s), match_ai_(match_ai), path_(path), man_(man), spot_(spot), number_(man <= 21 ? man % 11 : 0) {}

  int MyOrder() override { return At<int32_t>(Team() + kTeamOrders + 4 * number_); }
  int MyWord290() override { return At<int32_t>(Team() + kTeamWord290 + kTeamWordStride * number_); }
  search::Spot Wanted() override { return {At<float>(spot_), At<float>(spot_ + 8)}; }
  float PitchLine14() override { return At<float>(Pitch() + kPitchLine14); }
  float PitchLine1C() override { return At<float>(Pitch() + kPitchLine1C); }
  float MyZ() override {
    if (!mine_) mine_ = Body(man_) + kBodyPlace;
    return At<float>(mine_ + 8);
  }
  float PathAngle4_deg() override { return At<float>(path_ + 4); }
  float PathAngle8_deg() override { return At<float>(path_ + 8); }
  float Difference_deg(float one, float other) override { return CallFromPesFrame<float>(s_, pes_fn_14043A0A0, one, other); }
  search::Spot Ball() override {
    ReadSide();
    const uint64_t ball = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kAnalysisBall;
    return {At<float>(ball), At<float>(ball + 8)};
  }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack); }
  void ReadSideDirection() override { CallFromPesFrame(s_, pes_fn_140A4F210, AddressOf(heading_), forward_); }
  float PaceOf(float value) override {
    match_ = At<uint64_t>(Main() + kMainMatch);
    return CallFromPesFrame<float>(s_, pes_fn_14043C430, value);
  }
  bool NextMate(int place, int& man) override {
    const int side = At<int32_t>(path_);
    const uint64_t list = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, At<uint64_t>(match_ai_ + kAnalysisOfMatchAi), forward_);
    man = At<int32_t>(list + (side < 2 && place < 11 ? 8 * (int64_t(side) * 11 + place) : 0));
    return uint32_t(man) <= 21 && At<uint8_t>(match_ + kMatchOnPitch + man) != 0 && uint32_t(man) != man_;
  }
  search::Spot MatePlace(int man) override {
    if (man != mate_) {
      mate_ = man;
      mate_body_ = Body(man);
    }
    return {At<float>(mate_body_ + kBodyPlace), At<float>(mate_body_ + kBodyPlace + 8)};
  }
  float TheirLine() override { return their_line_; }
  bool IsRunning(int man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, match_ai_, man, 0, 1); }
  int MatesOrder(int man) override { return At<int32_t>(my_team_ + kTeamOrders + 4 * (man % 11)); }
  float FramesASecond() override { return CallFromPesFrame<float>(s_, pes_fn_141E532D0); }
  float MateOffHeading_deg(float step) override {
    const float angle = CallFromPesFrame<float>(s_, pes_fn_140458740, mate_body_, step);
    return CallFromPesFrame<float>(s_, pes_fn_140481B00, AddressOf(heading_), angle);
  }
  float MateSpeed(float step) override {
    float out[4] = {};
    const uint64_t v = CallFromPesFrame<uint64_t>(s_, pes_fn_140A6C6D0, mate_body_, AddressOf(out), step);
    const float x = At<float>(v), y = At<float>(v + 4), z = At<float>(v + 8);
    return std::sqrt(y * y + x * x + z * z);
  }
  float EndAlong() override { return float(int8_t(forward_)) * At<float>(Pitch() + kPitchFar); }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<int32_t>(path_)); }
  uint64_t Body(uint32_t man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Pitch() const { return At<uint64_t>(Main() + kMainPitch); }
  // Their line and my team's forward, read once the ball is first asked for.
  void ReadSide() {
    if (my_team_) return;
    const int side = At<int32_t>(path_);
    const int other = uint32_t(side) <= 1 ? side == 0 : 0;
    their_line_ = At<float>(At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kAnalysisTheirLine + kAnalysisLineBytes * other);
    my_team_ = Team();
    forward_ = At<uint8_t>(my_team_ + kTeamForward);
  }

  PesState& s_;
  const uint64_t match_ai_, path_;
  const uint32_t man_;
  const uint64_t spot_;
  const uint32_t number_;
  uint64_t mine_ = 0, match_ = 0, my_team_ = 0, mate_body_ = 0;
  int mate_ = -1;
  uint8_t forward_ = 0;
  float their_line_ = 0.0f;
  float heading_[4] = {};
};

void MayRunWide(PesState& s) {
  const pes::StackRoom room(s, 0x148);
  Ask ask(s, s.gpr[RCX], s.gpr[RDX], uint32_t(s.gpr[R8]), s.gpr[R9]);
  const search::WideSpotNumbers numbers;
  s.gpr[RAX] = search::MayRunOutWide(ask, numbers);
}

}  // namespace

PES_REPLACE_ANSWERS(140593E30, MayRunWide, 1)
