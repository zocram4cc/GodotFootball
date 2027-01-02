// Where PES asks for an angle, a distance or a step. Nearly every rule does.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "bearings.hpp"

#define DECLARE(va) void pes_fn_##va(PesState& s);
DECLARE(140A6C6D0)
DECLARE(141E532D0)
#undef DECLARE

namespace {

using namespace pes::bearings;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8 };
constexpr uint64_t kFifthArgument = 0x28;  // on the stack at entry
constexpr uint32_t kPlayers = 22;

struct Place {
  float along, up, across;
};
void Answer(PesState& s, float value) { s.xmm[0][0] = 0, s.xmm[0][1] = 0, s.set_x_f32(0, value); }

// (along, across) -> radians
void Angle(PesState& s) { Answer(s, AngleOf(s.x_f32(0), s.x_f32(1))); }

// (room for the answer, from, to) -> the same room
void BearingFromTo(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  const Place &from = At<Place>(s.gpr[RDX]), &to = At<Place>(s.gpr[R8]);
  const float bearing = Bearing(from.along, from.across, to.along, to.across);
  s.wr(out, std::bit_cast<uint32_t>(bearing), sizeof bearing);
  s.gpr[RAX] = out;
}
// (from, room for the answer, to) -> the same room
void BearingFromToOtherOrder(PesState& s) {
  const uint64_t out = s.gpr[RDX];
  const Place &from = At<Place>(s.gpr[RCX]), &to = At<Place>(s.gpr[R8]);
  const float bearing = Bearing(from.along, from.across, to.along, to.across);
  s.wr(out, std::bit_cast<uint32_t>(bearing), sizeof bearing);
  s.gpr[RAX] = out;
}
// (room for the answer, from along, from across, to along, to across) -> the same room
void BearingOfNumbers(PesState& s) {
  const uint64_t out = s.gpr[RCX];
  const float bearing = Bearing(s.x_f32(1), s.x_f32(2), s.x_f32(3), At<float>(s.gpr[RSP] + kFifthArgument));
  s.wr(out, std::bit_cast<uint32_t>(bearing), sizeof bearing);
  s.gpr[RAX] = out;
}
// (from, to) -> degrees, not brought below 360
void SumOfBearingFromTo(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const Place &from = At<Place>(s.gpr[RCX]), &to = At<Place>(s.gpr[RDX]);
  Answer(s, SumOfBearing(from.along, from.across, to.along, to.across));
}

void Turn(PesState& s) { Answer(s, TurnBetween(s.x_f32(0), s.x_f32(1))); }
// (a bearing, where another is kept)
void ApartFromKept(PesState& s) { Answer(s, Apart(s.x_f32(0), At<float>(s.gpr[RDX]))); }
// (where a bearing is kept, another)
void KeptApartFrom(PesState& s) { Answer(s, ApartFrom(At<float>(s.gpr[RCX]), s.x_f32(1))); }

void Step(PesState& s) { Answer(s, StepAlong(s.x_f32(0), s.x_f32(1))); }
// (a place, where a bearing is kept, metres): moves the place
void Advance(PesState& s) {
  Place& place = At<Place>(s.gpr[RCX]);
  const uint64_t bearing = s.gpr[RDX];
  const float metres = s.x_f32(2);
  place.along = StepAlong(At<float>(bearing), metres) + place.along;
  place.across = StepAlong(At<float>(bearing) + kQuarterTurn_deg, metres) + place.across;
}

// (a place, another) -> metres squared, on the ground
void SquaredApart(PesState& s) {
  const Place &a = At<Place>(s.gpr[RCX]), &b = At<Place>(s.gpr[RDX]);
  const float along = a.along - b.along, across = a.across - b.across;
  Answer(s, across * across + along * along);
}

// --- of a man's motion

// Where he is going, or looking while he stands: degrees. (the motion, metres a tick below which he stands)
void WayOfMotion(PesState& s) {
  const pes::StackRoom room(s, 0x48);
  const uint64_t motion = s.gpr[RCX];
  const float stands_below = s.x_f32(1);
  Place moved{};
  const Place& v = At<Place>(Call<uint64_t>(s, pes_fn_140A6C6D0, motion, uint64_t(reinterpret_cast<uintptr_t>(&moved)), stands_below));
  Answer(s, SumOfBearing(0.0f, 0.0f, v.along, v.across));
}
// His speed, km/h. (the motion)
void SpeedOfMotion(PesState& s) {
  const pes::StackRoom room(s, 0x78);
  const uint64_t motion = s.gpr[RCX];
  Place moved{};
  const float stands_below = kStandsBelow_mPerS / Call<float>(s, pes_fn_141E532D0);
  const Place v = At<Place>(Call<uint64_t>(s, pes_fn_140A6C6D0, motion, uint64_t(reinterpret_cast<uintptr_t>(&moved)), stands_below));
  const float ticks_a_second = Call<float>(s, pes_fn_141E532D0);
  const float per_tick = std::sqrt(v.up * v.up + v.along * v.along + v.across * v.across);
  Answer(s, ticks_a_second * kSecondsPerMinute * kMinutesPerHour / kMetresPerKilometre * per_tick);
}

// --- what the analysis of the match holds ready

// From one man to another, degrees. (the analysis, from whom, to whom)
void BearingBetweenMen(PesState& s) {
  const int32_t from = int32_t(s.gpr[RDX]), to = int32_t(s.gpr[R8]);
  constexpr uint64_t kTable = pes::touch::kAnalysisBearings;
  Answer(s, At<float>(s.gpr[RCX] + kTable + (from < int32_t(kPlayers) ? int64_t(from) * int64_t(pes::touch::kBearingsBytes) : 0) + int64_t(to) * 4));
}
// From a man straight away from the goal his side attacks. (the analysis, the way a side attacks, the man)
void BearingAwayFromGoal(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  constexpr uint64_t kOfThePositiveWay = 0x22C64, kOfTheOther = 0x22A7C;
  constexpr uint8_t kPositive = 1;
  const float kept = At<float>(s.gpr[RCX] + (uint8_t(s.gpr[RDX]) == kPositive ? kOfThePositiveWay : kOfTheOther) + int64_t(int32_t(s.gpr[R8])) * 4);
  const float turned = kept + kHalfTurn_deg;
  Answer(s, 0.0f > turned ? turned + kFullTurn_deg : turned >= kFullTurn_deg ? turned - kFullTurn_deg : turned);
}
// Between two men, metres. (the analysis, one, the other)
void DistanceBetweenMen(PesState& s) {
  const int32_t one = int32_t(s.gpr[RDX]);
  const uint32_t other = uint32_t(s.gpr[R8]);
  if (other >= kPlayers) return Answer(s, 0.0f);
  const uint64_t ranking = s.gpr[RCX] + pes::touch::kAnalysisDistances + (one < int32_t(kPlayers) ? int64_t(one) * int64_t(pes::touch::kDistancesBytes) : 0);
  const auto& by_distance = At<pes::touch::Ranking>(ranking);
  const int side = other >= uint32_t(pes::touch::kTeamSize);
  Answer(s, std::sqrt(by_distance.men[side][by_distance.place[other]].value));
}

}  // namespace

PES_REPLACE_ANSWERS(140A92D40, Angle, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140439E50, BearingFromTo, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(140474C40, BearingFromToOtherOrder, 8, {s.gpr[RDX], 4})
PES_REPLACE_ANSWERS(14046F260, BearingOfNumbers, 8, {s.gpr[RCX], 4})
PES_REPLACE_ANSWERS(140439EF0, SumOfBearingFromTo, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14043A0A0, Turn, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14043A020, ApartFromKept, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140481B00, KeptApartFrom, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140A92C80, Step, pes::kAnswersAFloat)
PES_REPLACE(140A8F7C0, Advance, {s.gpr[RCX], 12})
PES_REPLACE_ANSWERS(140A8F890, SquaredApart, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140458740, WayOfMotion, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140477130, SpeedOfMotion, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140439FE0, BearingBetweenMen, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(140439F90, BearingAwayFromGoal, pes::kAnswersAFloat)
PES_REPLACE_ANSWERS(14043B8B0, DistanceBetweenMen, pes::kAnswersAFloat)
