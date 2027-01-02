// May a man arrive at this place by the box (0x140596010), as the second-line run asks. See README.md.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X) \
  X(140A48A30) X(1405969B0) X(14043A0A0) X(140A48A10) X(140A62180) X(140A63950) X(140A489F0) X(140A4E250)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::box_arrival::kNumbers;
using pes::shape::Main;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kTeamHeading = 0x250, kTeamAttacks = 0x254, kBodyFacing = 0x554,
                   kThinkTarget = 0x12B0, kSeenBallAcross = 0x24834, kQuerySide = 0x0, kQueryAngle = 0x8;
constexpr uint64_t kFrame = 0x78;

class Question {
 public:
  Question(PesState& s, uint64_t match_ai, uint64_t query, uint32_t player, uint64_t place)
      : s_(s), match_ai_(match_ai), query_(query), player_(player), place_(place) {}

  bool May() {
    const uint64_t pitch = At<uint64_t>(Main() + kPitch);
    const float box = At<float>(pitch + pes::shape::kPitchBox);
    const uint64_t team = Ask<uint64_t>(pes_fn_140A48A30, Main(), Side());
    way_ = float(At<int8_t>(team + kTeamAttacks));
    if (!(box - kNumbers.short_of_box_m <= way_ * At<float>(place_))) return true;
    const float box_across = At<float>(pitch + pes::shape::kPitchBoxAcross), goal_area = At<float>(pitch + pes::shape::kPitchGoalAreaAcross);
    if ((box_across - goal_area) * kNumbers.wide_share / 100.0f + goal_area > std::fabs(At<float>(place_ + 8))) return true;

    const uint32_t carrier = Ask<uint32_t>(pes_fn_1405969B0, match_ai_, Side());
    if (carrier > 21) return false;
    if (kNumbers.heading_within_deg > Turn(At<float>(team + kTeamHeading), At<float>(query_ + kQueryAngle))) return true;
    const uint64_t body = Ask<uint64_t>(pes_fn_140A48A10, Main(), carrier);
    const float angle = At<float>(query_ + kQueryAngle);
    const uint64_t analysis = At<uint64_t>(match_ai_ + kAnalysisOfMatchAi);
    if (Turn(At<float>(body + kBodyFacing), angle) > kNumbers.carrier_turned_deg) return false;

    const uint32_t found = Ask<uint32_t>(pes_fn_140A62180, match_ai_, Side(), 2);
    if (!Ask<bool>(pes_fn_140A63950, match_ai_, Side(), 1, 255) && found != 0) {
      if (std::fabs(At<float>(analysis + kSeenBallAcross) - At<float>(place_ + 8)) > kNumbers.ball_across_m) return false;
    }
    return NotMakingForTheBox(box, box_across);
  }

 private:
  template <typename R, typename... A>
  R Ask(void (*function)(PesState&), A... arguments) {
    return CallFromPesFrame<R>(s_, function, arguments...);
  }
  uint32_t Side() const { return At<uint32_t>(query_ + kQuerySide); }
  float Turn(float from, float to) { return std::fabs(Ask<float>(pes_fn_14043A0A0, from, to)); }
  // Where he himself is making for is short of the box or outside it; else 0x140A4E250 decides.
  bool NotMakingForTheBox(float box, float box_across) {
    const uint64_t target = Ask<uint64_t>(pes_fn_140A489F0, Main(), player_) + kThinkTarget;
    if (way_ * At<float>(target) <= box - kNumbers.going_short_of_box_m) return true;
    if (box_across <= std::fabs(At<float>(target + 8))) return true;
    return Ask<bool>(pes_fn_140A4E250, match_ai_, player_, kNumbers.asked_ahead_m, 0);
  }

  PesState& s_;
  const uint64_t match_ai_, query_;
  const uint32_t player_;
  const uint64_t place_;
  float way_ = 0.0f;
};

// (match AI, query {side, ?, angle}, player, place)
void MayArrive(PesState& s) {
  const uint64_t rsp = s.gpr[RSP], match_ai = s.gpr[RCX], query = s.gpr[RDX], place = s.gpr[R9];
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RSP] = rsp - kFrame;
  const bool so = Question(s, match_ai, query, player, place).May();
  s.gpr[RSP] = rsp;
  s.gpr[RAX] = so;
}

}  // namespace

PES_REPLACE_ANSWERS(140596010, MayArrive, 1)
