// Between PES's match and word_over.hpp (0x140592CF0).
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "word_over.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(140A48A10) X(140A4F1E0) X(140A4C720) X(1405A5240) X(140A62180) X(140A401C0) X(141E532D0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x98, kAiAnalysis = 0x18, kAnalysisBall = 0x2482C, kTeamForward = 0x254;
// Per side, 20 bytes apart. OPEN which lines of a side they are.
constexpr uint64_t kAnalysisLine38 = 0x38, kAnalysisLine3C = 0x3C, kAnalysisLine40 = 0x40, kAnalysisLineStride = 20;
constexpr uint64_t kAnalysisNearest = 0x22E4C, kNearestOfOneMan = 200, kNearestOfOneSide = 0x58;
constexpr uint64_t kTeamWordOfTheMan = 0xA2A0, kTeamWordRecord = 0xA2CC, kTeamWordRecordBytes = 0x34;

class Him {
 public:
  Him(PesState& s, uint64_t ai, uint32_t man, int32_t argument)
      : s_(s), ai_(ai), man_(man), side_(uint32_t(SideOf(man))), nth_(man <= 21 ? man % kTeamSize : 0), argument_(argument),
        team_(Call<uint64_t>(s, pes_fn_140A48A30, Main(), side_)) {}

  int32_t Word() const { return At<int32_t>(team_ + kTeamWordOfTheMan + 4 * nth_); }
  int32_t Argument() const { return argument_; }
  void Looks() {
    motion_ = Call<uint64_t>(s_, pes_fn_140A48A10, Main(), man_);
    analysis_ = At<uint64_t>(ai_ + kAiAnalysis);
    way_ = At<uint8_t>(team_ + kTeamForward);
    line_ = At<float>(analysis_ + kAnalysisLine3C + kAnalysisLineStride * side_);
  }
  bool IsClearOfTheLine() {
    const uint32_t count = Call<uint32_t>(s_, pes_fn_140A4F1E0, motion_ + kMotionPosition, way_);
    return Call<bool>(s_, pes_fn_140A4C720, line_, At<Vec3>(motion_ + kMotionPosition).x, way_, 0.f) || count == 0;
  }
  bool SaysItIsOver() { return Call<bool>(s_, pes_fn_1405A5240, ai_, side_); }  // INF
  bool IsTheBallBeyondTheFarLine() const {
    return Way() * Ball().x > Way() * At<float>(analysis_ + kAnalysisLine38 + kAnalysisLineStride * side_);
  }
  bool IsHeNearTheirLine(float margin) {
    const float line = At<float>(analysis_ + kAnalysisLine40 + kAnalysisLineStride * Other());
    return Call<bool>(s_, pes_fn_140A4C720, line, At<Vec3>(motion_ + kMotionPosition).x, way_, margin);
  }
  float SquaredToTheBall() const {
    const Vec3& at = At<Vec3>(motion_ + kMotionPosition);
    return Squared(Ball().x - at.x, Ball().z - at.z);
  }
  bool IsAnOpponentBySide() const {
    const uint64_t record = analysis_ + kAnalysisNearest + (int32_t(man_) < kPlayers ? int64_t(int32_t(man_)) * kNearestOfOneMan : 0);
    return At<uint32_t>(record + Other() * kNearestOfOneSide) < kPlayers;
  }
  bool HasNothingLeft() { return Call<uint32_t>(s_, pes_fn_140A62180, ai_, side_, 0) == 0; }  // OPEN
  uint32_t TicksSinceGiven() {
    const uint64_t record = Call<uint64_t>(s_, pes_fn_140A401C0, team_ + kTeamWordRecord + kTeamWordRecordBytes * nth_, 0);
    return At<uint32_t>(record + 8) - At<uint32_t>(record + 4);
  }
  uint32_t Ticks(float seconds) { return uint32_t(int64_t(Call<float>(s_, pes_fn_141E532D0) * seconds + 0.5f)); }
  uint32_t TicksASecond() { return Call<uint32_t>(s_, pes_fn_141E532E0); }
  bool IsTheBallShortOfHisLine() const { return Way() * line_ > Way() * Ball().x; }

 private:
  float Way() const { return float(int8_t(way_)); }
  uint32_t Other() const { return side_ ^ 1; }
  const Vec3& Ball() const { return At<Vec3>(analysis_ + kAnalysisBall); }

  PesState& s_;
  const uint64_t ai_;
  const uint32_t man_, side_, nth_;
  const int32_t argument_;
  const uint64_t team_;
  uint64_t motion_ = 0, analysis_ = 0;
  float line_ = 0;
  uint8_t way_ = 0;
};

// (what the computer's team knows, a man, what has happened)
void IsHisWordOver(PesState& s) {
  const uint64_t ai = s.gpr[RCX], entry = s.gpr[RSP];
  const uint32_t man = uint32_t(s.gpr[RDX]);
  const int32_t argument = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Him he(s, ai, man, argument);
  const bool over = pes::word_over::IsHisWordOver(he, {});
  s.gpr[RSP] = entry, s.gpr[RAX] = over;
}

}  // namespace

PES_REPLACE_ANSWERS(140592CF0, IsHisWordOver, 1)
