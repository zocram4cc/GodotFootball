// Between PES's match and who.hpp. 0x140617CA0: (context, man, the four listed) -> the spot.
#include <cstddef>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"
#include "who.hpp"

#define PES_FUNCTIONS(X) X(140619000) X(140A48A30) X(140A48A10) X(1405A4830) X(140596C30) X(140A489F0) X(140A580A0) X(14061B660) X(140A79640)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::centering_who::Field;
using pes::centering_who::Marks;
using pes::centering_who::Vec3;
using pes::runs::Context;
using pes::shape::AddressOf;
using pes::shape::kMatchOnPitch;
using pes::shape::Main;

enum Register { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kBelow = 0x238;                 // seven registers and 0x200 bytes
constexpr uint64_t kPlaceAt = 0x48, kMarksAt = 0x80;  // in that frame, where PES has them
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kAnalysisBall = 0x2482C, kPositiveList = 142724,
                   kNegativeList = 142524, kBody = 0x55C;
constexpr uint64_t kPitchGoalHalfWidth = 0x08, kPitchHalfLength = 0x10, kPitchHalfWidth = 0x14, kPitchBoxLine = 0x18;
constexpr uint64_t kTeamRunNotes = 0x288, kTeamRunNoteBytes = 0x40, kTeamRoles = 0x4C00, kTeamStates = 0xA2A0;
constexpr int32_t kCenteringGet = 0x26;

class Match final : public pes::centering_who::Match {
 public:
  Match(PesState& s, const Context& c, uint64_t analysis)
      : s_(s), c_(c), analysis_(analysis), on_pitch_(At<uint64_t>(Main() + kMainMatch) + kMatchOnPitch) {}

  int32_t WayOf(uint32_t man) override {
    return CallFromPesFrame<int32_t>(s_, pes_fn_140619000, AddressOf(c_), man, listed_);
  }
  Vec3 Position(uint32_t man) override { return At<Vec3>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), man) + kBody); }
  bool OnPitch(uint32_t man) override { return man <= 21 && At<uint8_t>(on_pitch_ + man) != 0; }
  bool MaySetOff(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_1405A4830, c_.match_ai, man, 0, 1); }
  float PlaceAheadZ(uint32_t man) override {
    const uint64_t out = s_.gpr[RSP] + kPlaceAt;
    CallFromPesFrame(s_, pes_fn_140596C30, out, c_.match_ai, man);
    return At<float>(out + 8);
  }
  bool RunningInFor(uint32_t man, int32_t way) override {
    if (orders_ == 0) orders_ = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);  // first asked after the man's own spot
    const uint32_t k = man < 22 ? man % 11 : 0;
    return At<int32_t>(orders_ + kTeamStates + 4 * k) == kCenteringGet && At<uint8_t>(orders_ + kTeamRunNotes + kTeamRunNoteBytes * k) == way;
  }
  bool RecordSaysSo(uint32_t man) override {
    const uint64_t record = CallFromPesFrame<uint64_t>(s_, pes_fn_140A489F0, Main(), man);
    return CallFromPesFrame<uint8_t>(s_, pes_fn_140A580A0, record) >= pes::centering_who::kRecordAtLeast;
  }
  int32_t Role(uint32_t man) override { return At<int32_t>(c_.team + kTeamRoles + 4 * (man % 11)); }
  bool FarPostMan(uint32_t man) override { return CallFromPesFrame<bool>(s_, pes_fn_14061B660, c_.match_ai, man); }
  int32_t AboutTheBall(bool positive_z, int32_t side, int i) override {
    const uint64_t list = analysis_ + (positive_z ? kPositiveList : kNegativeList);
    return At<int32_t>(side < 2 && i < 11 ? list + (int64_t(side) * 11 + i) * 8 : list);
  }
  void Sort(Marks& marks) override { CallFromPesFrame(s_, pes_fn_140A79640, AddressOf(marks), 0); }

  uint64_t listed_ = 0;

 private:
  PesState& s_;
  const Context& c_;
  const uint64_t analysis_, on_pitch_;
  uint64_t orders_ = 0;
};

void WhichSpot(PesState& s) {
  const Context& c = At<const Context>(s.gpr[RCX]);
  const uint32_t player = uint32_t(s.gpr[RDX]);
  const uint64_t listed = s.gpr[R8];
  s.gpr[RSP] -= kBelow;
  const uint64_t analysis = At<uint64_t>(c.match_ai + kAnalysisOfMatchAi), pitch = At<uint64_t>(Main() + kMainPitch);
  Field field;
  field.ball_x = At<float>(analysis + kAnalysisBall);
  field.ball_z = At<float>(analysis + kAnalysisBall + 8);
  field.half_length = At<float>(pitch + kPitchHalfLength);
  field.half_width = At<float>(pitch + kPitchHalfWidth);
  field.goal_half_width = At<float>(pitch + kPitchGoalHalfWidth);
  field.ball_deep = float(At<int8_t>(c.team + pes::defence::kTeamForward)) * field.ball_x > At<float>(pitch + kPitchBoxLine);
  Match match(s, c, analysis);
  match.listed_ = listed;
  const int32_t spot = pes::centering_who::WhichSpot(match, field, c.side, player, &At<const uint32_t>(listed),
                                                     At<Marks>(s.gpr[RSP] + kMarksAt));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = uint32_t(spot);
}

}  // namespace

PES_REPLACE_ANSWERS(140617CA0, WhichSpot, 4)
