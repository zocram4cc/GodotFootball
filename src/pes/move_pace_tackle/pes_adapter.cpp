// Between PES's match and the choice of how fast a man moves to his place (0x1405B9200, asked by 0x1405B98C0): by what the move is for, how far
// the place is, and whether he has to turn for it.
#include <cmath>
#include <cstdint>

#include "../carrier_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) X(140A48A10) X(140439E50) X(140A93F20) X(14042D470) X(140A62690) X(140A85A70)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;
using pes::move_pace::kPes;

enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kMoveGait = 4, kMoveAhead = 0x14, kMovePlace = 0x20, kMovePaceSet = 0x50, kMovePaceAsked = 0x5C;
constexpr uint64_t kPurpose = 8, kPurposePoint = 0xC, kManIndex = 4, kManPoint = 0x18, kManMayHurry = 0x3C;
enum Purpose : int32_t { kNoPurpose = 0, kApproach = 1, kTurnTo = 2, kHeadOff = 3 };  // INF

template <typename T>
uint64_t AddressOf(T& object) {
  return reinterpret_cast<uint64_t>(&object);
}

void Choose(PesState& s, uint64_t purpose, uint64_t move, uint64_t line, uint64_t who, uint64_t teams) {
  const auto main = [] { return At<uint64_t>(kMatchMain); };
  const uint64_t place = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, main(), At<uint32_t>(who + kManIndex)) + kMotionPosition;
  int32_t pace = At<int32_t>(move + kMovePaceAsked);
  if (pace == 0) pace = kPes.usual;
  const int32_t before = At<int32_t>(move + kMoveGait);
  int32_t gait = before;
  const auto quicker = [&] { pace = int32_t(uint8_t(pace)) + 1; };

  switch (At<int32_t>(purpose + kPurpose)) {
    case kNoPurpose:
      pace = kPes.usual;
      break;
    case kApproach:
      gait = kPes.gait_steady;
      if (pace < kPes.fastest) quicker();
      if (pace >= kPes.usual) {
        if (pace == kPes.fastest) gait = kPes.gait_running;
      } else {
        pace = kPes.usual;
      }
      break;
    case kTurnTo: {
      float angle;  // PES asks and does not use it
      CallFromPesFrame(s, pes_fn_140439E50, AddressOf(angle), place, purpose + kPurposePoint);
      if (pace < kPes.usual) quicker();
      gait = kPes.gait_steady;
      break;
    }
    case kHeadOff: {
      const float off = CallFromPesFrame<float>(s, pes_fn_140A93F20, who + kManPoint, line + 0x50, line + 0x44);
      if (0.0f <= off || std::isnan(off)) {
        if (pace < kPes.usual) quicker();
      } else if (!(CallFromPesFrame<float>(s, pes_fn_14042D470, float(std::fabs(double(off)))) > kPes.time_left)) {
        if (pace < kPes.usual) quicker();
      } else if (pace > kPes.slow) {
        pace = int32_t(uint8_t(pace)) - 1;
      }
      break;
    }
    default:
      break;
  }

  const auto squared = [&] {
    const float x = At<float>(place) - At<float>(move + kMovePlace), z = At<float>(place + 8) - At<float>(move + kMovePlace + 8);
    return z * z + x * x;
  };
  const auto by_the_distance = [&] {
    const float d = squared();
    if (kPes.there_m2 > d) {
      gait = kPes.gait_steady;
      pace = kPes.slowest;
    } else if (kPes.near_m2 > d) {
      gait = kPes.gait_steady;
      pace = kPes.slow;
    } else if (kPes.closing_m2 > d && pace > kPes.usual) {
      pace = int32_t(uint8_t(pace)) - 1;
    }
  };
  if (At<uint8_t>(who + kManMayHurry) == 0 || At<int32_t>(purpose + kPurpose) != kNoPurpose) {
    by_the_distance();
  } else {
    const int32_t man = At<int32_t>(who + kManIndex);
    const uint32_t side = man >= 11 && man < 22;
    if (CallFromPesFrame<uint32_t>(s, pes_fn_140A62690, teams, side) == At<uint32_t>(who + kManIndex)) {
      by_the_distance();
    } else {
      const float d = squared();
      if (kPes.at_once_m2 > d) {
        pace = kPes.slow;
      } else if (kPes.near_m2 > d) {
        pace = kPes.usual;
      } else {
        // PES: also when the distance is no number.
        pace = kPes.fastest;
        gait = kPes.gait_running;
      }
    }
  }

  if (before != gait && gait == kPes.gait_steady) {
    float to_point, to_ahead;
    CallFromPesFrame(s, pes_fn_140439E50, AddressOf(to_point), place, purpose + kPurposePoint);
    CallFromPesFrame(s, pes_fn_140439E50, AddressOf(to_ahead), place, move + kMoveAhead);
    float turn = to_ahead - to_point;
    if (std::fabs(turn) > 180.0f) turn -= (0.0f <= turn ? 1.0f : -1.0f) * 360.0f;
    if (kPes.same_way_deg > std::fabs(turn)) gait = kPes.gait_running;
  }
  if (pace == kPes.fastest) gait = kPes.gait_running;
  CallFromPesFrame(s, pes_fn_140A85A70, move + kMovePaceSet, uint32_t(pace));
  At<int32_t>(move + kMoveGait) = gait;
}
// (purpose, move, line, who, teams)
void AskChoose(PesState& s) {
  constexpr uint64_t kBelow = 0x78;  // seven registers and 64 bytes
  const uint64_t purpose = s.gpr[RCX], move = s.gpr[RDX], line = s.gpr[R8], who = s.gpr[R9];
  const uint64_t teams = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kBelow;
  Choose(s, purpose, move, line, who, teams);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(1405B9200, AskChoose, {s.gpr[RDX] + kMoveGait, 4}, {s.gpr[RDX] + kMovePaceSet, 4})
