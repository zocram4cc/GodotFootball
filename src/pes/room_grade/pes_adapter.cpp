// The room grade where PES asks it: (the caller's object, out, whether to do it out of turn). Each man's is redone every eleventh tick.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "grade.hpp"

void pes_fn_1404C8EA0(PesState& s);
void pes_fn_140923FB0(PesState& s);

namespace {

using pes::At;
using pes::Call;
using pes::shape::Main;
using namespace pes::room_grade;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr uint64_t kMainMatch = 0x270, kMatchClock = 0x1198, kSelfMan = 0x18, kSelfAi = 0x7E0, kAiAnalysis = 0x18,
                   kAnalysisNearest = 0x22E4C, kAnalysisNearestBytes = 0xC8, kAnalysisSideBytes = 0x58, kOutRoom = 0x54, kOutOther = 0x55;
constexpr uint32_t kPlayers = 22, kTeamSize = 11;

void RoomGrade(PesState& s) {
  const pes::StackRoom room(s, 0x28);
  const uint64_t self = s.gpr[RCX], out = s.gpr[RDX], analysis = At<uint64_t>(At<uint64_t>(self + kSelfAi) + kAiAnalysis);
  const int32_t man = At<int32_t>(self + kSelfMan);
  if (uint8_t(s.gpr[R8]) == 0) {
    const uint32_t clock = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchClock);
    const uint32_t number = uint32_t(man) < kPlayers ? uint32_t(man) % kTeamSize : 0;
    if (clock % kTeamSize != number) return;
  }
  const uint64_t opposite = man >= int(kTeamSize) && man < int(kPlayers) ? 0 : kAnalysisSideBytes;
  const uint64_t list = kAnalysisNearest + (man < int(kPlayers) ? kAnalysisNearestBytes * uint64_t(int64_t(man)) : 0);
  const uint32_t nearest = At<uint32_t>(analysis + list + opposite);
  if (nearest < kPlayers) {
    const float squared = Call<float>(s, pes_fn_1404C8EA0, analysis, uint32_t(man), nearest);
    At<uint8_t>(out + kOutRoom) = OfDistance(std::sqrt(squared), Numbers{});
  } else {
    At<uint8_t>(out + kOutRoom) = 100;
  }
  At<uint8_t>(out + kOutOther) = Call<uint8_t>(s, pes_fn_140923FB0, At<uint32_t>(self + kSelfMan), At<uint64_t>(self + kSelfAi));
}

}  // namespace

PES_REPLACE(14092F5B0, RoomGrade, {s.gpr[RDX] + kOutRoom, 2})
