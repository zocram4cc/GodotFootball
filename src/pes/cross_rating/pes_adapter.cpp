// 0x14059A790 as PES calls it: (match AI, passer, area). Only this file reads PES.
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rating.hpp"

#define PES_FUNCTIONS(X)                                                                                                      \
  X(140A48A30) X(140A48A10) X(140A63020) X(140A627E0) X(141E532D0) X(140A714A0) X(140A714E0) X(140A638C0) X(1405A4830)       \
  X(140A4C720) X(140A62960) X(140456EA0) X(140A4F720)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::CallFromPesFrame;
using pes::At;
using pes::shape::AddressOf;
using pes::shape::Main;
namespace rating = pes::cross_rating;
enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kTeamForward = 0x254, kTeamNamedMan = 0x78, kTeamOrders = 0xA2A0, kTeamWordForMan = 0x558, kAnalysisOfMatchAi = 0x18,
                   kAnalysisBall = 0x2482C, kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14, kBodyPlace = 0x55C, kBodyStep = 0x574;

class Ask final : public rating::Asks {
 public:
  Ask(PesState& s, uint64_t match_ai, int passer, uint64_t area) : s_(s), match_ai_(match_ai), passer_(passer), area_(area) {
    side_ = passer >= 11 && passer < 22;
    other_ = uint32_t(side_) <= 1 ? side_ == 0 : 0;
    analysis_ = At<uint64_t>(match_ai + kAnalysisOfMatchAi);
    forward_ = At<uint8_t>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), side_) + kTeamForward);
    receiver_ = CallFromPesFrame<int>(s_, pes_fn_140A63020, match_ai_, side_);
    passer_place_ = Body(passer) + kBodyPlace;
  }

  rating::Area Target() override { return {At<float>(area_), At<float>(area_ + 8), At<float>(area_ + 0xC), At<float>(area_ + 0x10)}; }
  rating::Place Passer() override { return PlaceAt(passer_place_); }
  bool IsThePasser(int man) override { return man == passer_; }
  bool IsTheReceiver(int man) override { return man == receiver_; }
  rating::Place Expected(float seconds) override {
    const rating::Place ball = PlaceAt(analysis_ + kAnalysisBall);
    const uint32_t holder = CallFromPesFrame<uint32_t>(s_, pes_fn_140A627E0, match_ai_, 0);
    if (holder > 21 || uint32_t(receiver_) > 21) return ball;
    const int64_t frames = int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * seconds + 0.5f);
    const uint64_t body = Body(receiver_);
    const float count = float(frames);
    return {count * At<float>(body + kBodyStep) + At<float>(body + kBodyPlace),
            count * At<float>(body + kBodyStep + 8) + At<float>(body + kBodyPlace + 8)};
  }
  float Forward() override { return float(int8_t(forward_)); }
  bool Opponent(int place, int& man) override { return Listed(pes_fn_140A714A0, other_, place, man); }
  bool Mate(int place, int& man) override { return Listed(pes_fn_140A714A0, side_, place, man); }
  bool OpponentFromGoal(int place, int& man) override { return Listed(pes_fn_140A714E0, other_, place, man); }
  rating::Place Of(int man) override { return PlaceAt(Body(man) + kBodyPlace); }
  bool IsOut(int man) override { return CallFromPesFrame<bool>(s_, pes_fn_140A638C0, match_ai_, man); }
  bool IsRunning(int man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, match_ai_, man, 0, 1); }
  bool Past(float line, float along, float slack) override { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, line, along, forward_, slack); }
  bool IsTheirKeeper(int man) override {
    if (!keeper_asked_) {
      keeper_ = CallFromPesFrame<int>(s_, pes_fn_140A62960, match_ai_, other_);
      keeper_asked_ = true;
    }
    return man == keeper_;
  }
  bool IsTheirNamedMan(int man) override { return At<int32_t>(Their() + kTeamNamedMan) == man; }
  bool MarksSomebodyElse(int man, int marking_order) override {
    const int number = man % 11;
    if (number >= 11 || At<int32_t>(Their() + kTeamOrders + 4 * number) != marking_order) return false;
    int side = side_;
    const int whose = CallFromPesFrame<int>(s_, pes_fn_140456EA0, AddressOf(side));
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), whose);
    const int32_t word = number >= 0 ? At<int32_t>(team + kTeamWordForMan + 4 * number) : 255;
    return word != passer_;
  }
  bool LaneToTheAreaIsTaken(float metres) override {
    uint16_t without = uint16_t(1u << (uint32_t(passer_) <= 21 ? passer_ % 11 : 0));
    if (uint32_t(receiver_) <= 21) without |= uint16_t(1u << (receiver_ % 11));
    return CallFromPesFrame<bool>(s_, pes_fn_140A4F720, match_ai_, area_, side_, metres, 0, without);
  }
  bool LaneAcrossIsTaken(float metres) override {
    IsTheirKeeper(-1);
    uint16_t without = 0;
    if (uint32_t(keeper_) <= 21) without = uint16_t(1u << (keeper_ % 11));
    const float from[3] = {TheirLine(), 0.0f, At<float>(area_ + 8)};
    return CallFromPesFrame<bool>(s_, pes_fn_140A4F720, match_ai_, AddressOf(from), other_, metres, 0, without);
  }
  float TheirLine() override {
    return At<float>(At<uint64_t>(match_ai_ + kAnalysisOfMatchAi) + kAnalysisTheirLine + kAnalysisLineBytes * other_);
  }

 private:
  uint64_t Body(int man) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man); }
  uint64_t Their() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), other_); }
  static rating::Place PlaceAt(uint64_t at) { return {At<float>(at), At<float>(at + 8)}; }
  bool Listed(void (*list_of)(PesState&), int side, int place, int& man) {
    const uint64_t list = CallFromPesFrame<uint64_t>(s_, list_of, analysis_, forward_);
    man = At<int32_t>(list + (side < 2 && place < 11 ? 8 * (int64_t(side) * 11 + place) : 0));
    return uint32_t(man) <= 21;
  }

  PesState& s_;
  const uint64_t match_ai_;
  const int passer_;
  const uint64_t area_;
  uint64_t analysis_ = 0, passer_place_ = 0;
  int side_ = 0, other_ = 0, receiver_ = 0, keeper_ = 0;
  bool keeper_asked_ = false;
  uint8_t forward_ = 0;
};

void RateAnArea(PesState& s) {
  const pes::StackRoom room(s, 0x138);
  Ask ask(s, s.gpr[RCX], int(uint32_t(s.gpr[RDX])), s.gpr[R8]);
  const rating::Numbers numbers;
  s.gpr[RAX] = uint32_t(rating::RateTheArea(ask, numbers));
}

}  // namespace

PES_REPLACE_ANSWERS(14059A790, RateAnArea, 4)
