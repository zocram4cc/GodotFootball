// Between PES's match and two_places.hpp (0x14062CCF0).
#include <bit>
#include <cstdint>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "two_places.hpp"

#define PES_FUNCTIONS(X) X(140A48A30) X(14062FE00) X(14062FE40) X(141E5D4C0) X(140439E50) X(140A92D40) X(14043A0A0) X(140470EB0) X(14062D790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::two_places::Point;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFrame = 0x108, kAiTuning = 0x08, kAiSide = 0x10, kTeamForward = 0x254, kTeamFormationPlaces = 0x4B4C;
constexpr uint64_t kRecordThird = 0x04, kRecordThirdMan = 0x10, kRecordNumbers = 0x14, kRecordPlaces = 0x1C;
constexpr uint64_t kTuningTurn = 0x0C, kTuningAngle = 0x64;
constexpr uint32_t kTuningRecord = 0xBB;
constexpr float kDegreesPerRadian = 57.2957763671875f, kTwoPi = 6.2831854820251465f;

class Men {
 public:
  Men(PesState& s, uint64_t ai, uint64_t record, int which)
      : s_(s), ai_(ai), record_(record), out_(record + kRecordPlaces + 12 * int64_t(which)),
        number_(At<int32_t>(record + kRecordNumbers + 4 * int64_t(which))) {}

  int32_t HisNumber() const { return number_; }
  float Way() { return float(At<int8_t>(Team() + kTeamForward)); }
  Point HisFormationPlace() { return At<Point>(Team() + kTeamFormationPlaces + 12 * int64_t(number_)); }
  Point Out() const { return At<Point>(out_); }
  Point Third() const { return At<Point>(record_ + kRecordThird); }
  float Apart() { return CallFromPesFrame<float>(s_, pes_fn_14062FE00, ai_, record_ + kRecordThird); }
  bool IsFarther() { return CallFromPesFrame<bool>(s_, pes_fn_14062FE40, ai_, At<uint32_t>(record_ + kRecordThirdMan)); }  // OPEN
  void SetOutZ(float z) { Write(out_ + 8, z); }
  float BoxLine() const { return FieldAt(kFieldBoxLine); }
  void LooksUpTheRecord() { tuning_ = CallFromPesFrame<uint64_t>(s_, pes_fn_141E5D4C0, At<uint64_t>(ai_ + kAiTuning), kTuningRecord); }
  float TurnPercent() const { return At<float>(tuning_ + kTuningTurn); }
  float BearingToTheGoal(const Point& from) {
    const Point goal{-FieldAt(kFieldHalfLength), 0, 0};
    float bearing = 0;
    CallFromPesFrame(s_, pes_fn_140439E50, AddressOf(bearing), AddressOf(from), AddressOf(goal));
    return bearing;
  }
  float BearingFromTo(const Point& from) {  // to the place as it now is
    const Point to = Out();
    if (to.z == from.z && to.x == from.x) return 0;
    float radians = CallFromPesFrame<float>(s_, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
    if (0 > radians) radians += kTwoPi;
    return radians * kDegreesPerRadian;
  }
  float Angle() const { return At<float>(tuning_ + kTuningAngle); }
  float DegreesBetween(float from, float to) { return std::fabs(CallFromPesFrame<float>(s_, pes_fn_14043A0A0, from, to)); }
  void SetOut(const Point& p) { Write(out_ + 4, p.y), Write(out_, p.x), Write(out_ + 8, p.z); }
  void MoveOut(float bearing, float metres) { CallFromPesFrame(s_, pes_fn_140470EB0, out_, bearing, metres); }
  float LeastX() { return CallFromPesFrame<float>(s_, pes_fn_14062D790, ai_, record_); }
  float OutX() const { return At<float>(out_); }
  void SetOutX(float x) { Write(out_, x); }

 private:
  uint64_t Team() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), At<uint32_t>(ai_ + kAiSide)); }
  void Write(uint64_t at, float v) { s_.wr(at, std::bit_cast<uint32_t>(v), 4); }

  PesState& s_;
  const uint64_t ai_, record_, out_;
  const int32_t number_;
  uint64_t tuning_ = 0;
};

// (what the computer's team knows, the record of the three, which of the two)
void PlaceOneOfTwo(PesState& s) {
  const uint64_t ai = s.gpr[RCX], record = s.gpr[RDX], entry = s.gpr[RSP];
  const int which = int32_t(s.gpr[R8]);
  s.gpr[RSP] = entry - kFrame;
  Men men(s, ai, record, which);
  pes::two_places::Place(men, which, {});
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE(14062CCF0, PlaceOneOfTwo, {s.gpr[RDX] + kRecordPlaces, 24})
