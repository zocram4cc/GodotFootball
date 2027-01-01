// May a run under way be given up (0x1405A8DF0), read from PES's memory. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A48A30) X(140A401C0) X(141E532D0) X(140A62850) X(140A4C9A0) X(1404C8EA0) X(1405A7FE0) X(140A48A10) X(1405A9050) X(1405A9430)                 \
  X(140A6C6D0) X(1404C8DC0) X(140A627E0) X(140439FE0) X(14043A0A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::run_given_up::kNumbers;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4 };

constexpr uint64_t kFrameBytes = 0x48;
constexpr uint64_t kAnalysisOfMatchAi = 0x18, kBodyHeading = 0x554, kBodyPlace = 0x55C, kTeamForward = 0x254;
constexpr uint64_t kTeamStates = 0xA2A0, kTeamHistory = 0xA2CC, kHistoryBytes = 0x34, kHistorySince = 0x4, kHistoryNow = 0x8;
constexpr uint64_t kPitch = 0x2AA8, kPitchHalfLength = 0x18;

class Run {
 public:
  Run(PesState& s, uint64_t match_ai, uint32_t player) : s_(s), match_ai_(match_ai), player_(player) {}

  bool MayBeGivenUp() {
    const uint32_t side = int32_t(player_) > 10 && int32_t(player_) < kPlayers;
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), side);
    const uint32_t man = player_ < uint32_t(kPlayers) ? player_ % kTeamSize : 0;
    if (uint32_t(At<int32_t>(team + kTeamStates + 4 * man) - kNumbers.first_running_state) > 1) return false;
    const uint64_t latest = Ask<uint64_t>(pes_fn_140A401C0, team + kTeamHistory + kHistoryBytes * man, 0);
    const uint32_t now = At<uint32_t>(latest + kHistoryNow), since = At<uint32_t>(latest + kHistorySince);
    if (now - since < uint32_t(int64_t(Ask<float>(pes_fn_141E532D0) * kNumbers.run_age_s + 0.5f))) return false;

    const uint32_t other = Ask<uint32_t>(pes_fn_140A62850, match_ai_, player_);
    if (other >= uint32_t(kPlayers)) return false;
    if (!Ask<bool>(pes_fn_140A4C9A0, match_ai_, player_, kNumbers.gap_short_of_m)) return false;
    if (Ask<bool>(pes_fn_140A4C9A0, match_ai_, player_, kNumbers.gap_past_m)) return false;
    const uint64_t analysis = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    if (Ask<float>(pes_fn_1404C8EA0, analysis, player_, other) > kNumbers.man_near_m2) return false;
    if (Ask<bool>(pes_fn_1405A7FE0, match_ai_, player_, uint8_t(1))) return false;

    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), player_);
    const float along = float(At<int8_t>(team + kTeamForward)) * At<float>(body + kBodyPlace);
    if (At<float>(At<uint64_t>(Main() + kPitch) + kPitchHalfLength) - kNumbers.deep_margin_m > along) return Either();

    const float ticks = Ask<float>(pes_fn_141E532D0);
    Vec3 unused{};
    const Vec3& v = At<Vec3>(Ask<uint64_t>(pes_fn_140A6C6D0, body, AddressOf(unused), kNumbers.heading_speed / ticks));
    const float speed = std::sqrt(v.z * v.z + v.x * v.x);
    if (Ask<float>(pes_fn_1404C8DC0, kNumbers.slow_kmh) > speed) return Either();
    const uint32_t holder = Ask<uint32_t>(pes_fn_140A627E0, match_ai_, 0);
    if (holder >= uint32_t(kPlayers)) return Either();
    const float to_him = Ask<float>(pes_fn_140439FE0, analysis, holder, player_);
    const uint64_t holders_body = Ask<uint64_t>(pes_fn_140A48A10, Main(), holder);
    if (std::fabs(Ask<float>(pes_fn_14043A0A0, At<float>(holders_body + kBodyHeading), to_him)) > kNumbers.holder_turned_away_deg)
      return Either();
    return false;
  }

 private:
  bool Either() { return Ask<bool>(pes_fn_1405A9050, match_ai_, player_) || Ask<bool>(pes_fn_1405A9430, match_ai_, player_); }

  template <typename R, typename... A>
  R Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<R>(s_, f, a...);
  }

  PesState& s_;
  const uint64_t match_ai_;
  const uint32_t player_;
};

// (the match's AI, the man) -> true: his run may be given up
void MayGiveUpTheRun(PesState& s) {
  const uint64_t match_ai = s.gpr[RCX];
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RSP] -= kFrameBytes;
  const bool answer = Run(s, match_ai, player).MayBeGivenUp();
  s.gpr[RSP] += kFrameBytes;
  s.gpr[RAX] = answer;
}

}  // namespace

PES_REPLACE_ANSWERS(1405A8DF0, MayGiveUpTheRun, 1)
