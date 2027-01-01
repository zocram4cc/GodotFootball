// The overlap (action 0x27): who goes round the man on the ball (0x140601580) and when he stops (0x1406013D0), with the searches the two ask:
// is the man fit to set off (0x140641690), must he stop (0x140640CC0), is the man on the ball facing so that he can be used (0x140641F80), is the
// run by the corner of the box over (0x140642370), is a mate already making for the far post (0x1406421A0). See README.md.
#include <cmath>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../player_skills/on_the_pitch.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140CA1A50) X(1405969B0) X(140A48910) X(140A48A30) X(140A48A10) X(140A489D0) X(140A489F0) X(140A58320) X(140A3E190) X(140A4C720)   \
  X(1405A2540) X(140439F90) X(14043A020) X(140A627E0) X(140A40000) X(140A4D2C0) X(140439FE0) X(140A64030) X(140481B00) X(14043A0A0) X(14043B8B0)   \
  X(140A42940) X(140A42A30) X(140A76240) X(1405A4830) X(140A4C9A0) X(141E532D0) X(141E532E0) X(140A6C6D0) X(14043C430) X(140A63950) X(140A53460)   \
  X(1405A7FE0) X(140A62EA0) X(140A50250) X(140A401C0) X(1404A53E0) X(1405A40A0) X(140A62360) X(140A62180) X(140A62D90) X(1405A2F40) X(140A92D40)   \
  X(1405A4790)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::Call;
using pes::defence::kTeamAttackHeading;
using pes::defence::kTeamForward;
using pes::defence::kTeamGoesForTheBall;
using pes::defence::kTeamHasTheBall;
using pes::runs::Context;
using pes::runs::kBodyAction;
using pes::runs::kBodyX;
using pes::runs::kHistoryBytes;
using pes::runs::kHistoryNow;
using pes::runs::kHistorySince;
using pes::runs::kOverlap;
using pes::runs::kPassGet;
using pes::runs::kTeamHistory;
using pes::runs::kTeamStates;
using pes::shape::AddressOf;
using pes::shape::kInPlay;
using pes::shape::kMatchOnPitch;
using pes::shape::kMatchPlay;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::kWholeTeam;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

constexpr int kRunSwitch = 0x1D;  // 0x140CA1A50 says yes to it in the finished game
constexpr int kRoles3[] = {2, 5, 8};  // full back, side midfielder, winger
// The match and its analysis.
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kMatchThrowKind = 0x11D4,
                   kMatchClock = 0x1198, kAnalysisBall = 0x2482C, kAnalysisManOnTheBall = 0x2483C, kAnalysisTheirLine = 0x44,
                   kAnalysisLineBytes = 0x14, kAnalysisMarkers = 0x22E4C, kAnalysisMarkerBytes = 0xC8;
// The team.
constexpr uint64_t kTeamRoles = 0x4C00, kTeamPassed = 0xB6F6, kTeamUnknownB6DF = 0xB6DF, kTeamConcept = 0xB748, kTeamSide = 0xB824,
                   kTeamLevel = 0xB8A4, kTeamOverlapper = 0x8D40, kTeamUnknownA508 = 0xA508, kTeamUnknownA50C = 0xA50C, kTeamRunNotes = 0x288,
                   kTeamRunNoteBytes = 0x40;
constexpr uint32_t kNoConcept = 0x30;
constexpr int kNote_Wait = 8, kNote_Time = 4, kRunNoteInside = 0x10;  // of a man's note: two bytes of it, and the note the choice may give
constexpr int kOrderKeeps = 8, kOrderUrged = 5, kOrderStays = 4, kOrderAll = 3;  // instructions of the coach (OPEN what each says)
constexpr int kStyle10 = 0x10, kStyle11 = 0x11, kStyle12 = 0x12;  // playing styles by their bits
constexpr uint32_t kRobertoCarlos = 1624;                         // the player PES lets go without the two tests; Storming Full-back counts like him
constexpr int kPassSupport = 0x22, kActionThrow = 0x10, kThrowIn = 2, kMotionThrow = 0x28, kPositionClass4 = 4;
// The latest ball event (0x140A3E190).
constexpr uint64_t kEventKind = 0x00, kEventFrame = 0x10, kEventUnknown1C = 0x1C, kEventPlayer = 0x38;
// The pitch's lines.
constexpr uint64_t kPitchHalfWidth = 0x04, kPitchGoalLine = 0x10, kPitchWidthLine = 0x14, kPitchBoxLine = 0x18, kPitchSixLine = 0x1C;
constexpr uint64_t kBodyFacing = 0x554, kRecordTargetZ = 0x12B8, kMotionCode = 0x01;

constexpr float kVelocity = 0.6944444444444444f;  // over the frames of a second: what the predictions look ahead
constexpr float kTurn_deg = 360.0f, kHalfTurn_deg = 180.0f, kTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;
// The choice.
constexpr float kFacingAway_deg = 30.0f, kAngle_deg = 120.0f, kAngleAtAThrow_deg = 130.0f, kClose2 = 100.0f, kByTheLine_m = 6.0f;
constexpr float kBlocked_deg = 20.0f, kBlocked_m = 4.0f, kTurnedBack_deg = 135.0f;
// The stop.
constexpr float kShadow = -4.0f, kJog_kmh = 22.5f, kJogShare = 0.8f;
// Fit to set off.
constexpr float kShortOfTheLine_m = 15.0f, kShortOfBox_m = 10.0f, kApart_m = -5.0f, kWidest_m = 23.0f, kWidestFreed_m = 28.0f,
                kWidestMarked_m = 15.0f, kBeside_m = 4.0f, kBehind_m = -4.0f, kMate_m = 8.0f, kCarrier_m = 5.0f, kOverlapping_m = 10.0f;
// Must he stop.
constexpr float kSlow_kmh = 32.7f, kBeyondLine_m = 2.0f, kTooFarOn_m = 20.0f, kFacingElsewhere_deg = 100.0f, kRunsOn_deg = 22.5f,
                kRunsAt_kmh = 17.7f, kFastMate_m = 5.0f, kSlackCarrier_m = 3.0f, kSlackStyled_m = 1.0f, kSlackOther_m = 5.0f, kSlackNear_m = 8.0f;
// By the corner of the box, and for the far post.
constexpr float kBeforeBox_m = 4.0f, kWideOfSix_m = 2.0f, kShortOfGoal_m = 5.0f, kPast_m = 2.0f;

class Overlap {
 public:
  Overlap(PesState& s, uint64_t match_ai) : s_(s), ai_(match_ai) {}

  // 0x140601580
  void Choose(uint64_t orders, const Context& c) {
    if (!Switch()) return;
    const uint32_t ref = c.reference;
    if (ref >= kPlayers) return;
    const uint32_t on_ball = At<uint32_t>(Analysis() + kAnalysisManOnTheBall);
    if (on_ball < kPlayers && int(on_ball >= kTeamSize) != c.side) return;
    bool at_a_throw = false;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (At<int32_t>(match + kMatchPlay) != kInPlay) {
      if (At<int32_t>(match + kMatchThrowKind) != kThrowIn) return;
      const uint32_t taker = Call<uint32_t>(s_, pes_fn_1405969B0, ai_, c.side);
      if (taker >= kPlayers || At<uint8_t>(Call<uint64_t>(s_, pes_fn_140A48910, Main(), taker) + kMotionCode) != kMotionThrow) return;
      at_a_throw = true;
    }
    const uint64_t team = Team(c.side);
    if (At<uint8_t>(team + kTeamHasTheBall) == 0) return;
    const float f = float(At<int8_t>(team + kTeamForward));
    if (c.limit <= 0 || c.unknown_28 != 0) return;
    int under_way = 0;
    for (int man = 0; man < kTeamSize; ++man)
      if (At<int32_t>(team + kTeamStates + 4 * man) == kOverlap && c.limit <= int(uint8_t(++under_way))) return;
    const uint64_t event = Event();
    if (At<int32_t>(event + kEventKind) == 3 && At<int32_t>(event + kEventUnknown1C) == 3) return;

    const uint64_t carrier_body = Body(ref);
    const int8_t forward = int8_t(f);
    if (Past(f * At<float>(Pitch() + kPitchBoxLine), At<float>(carrier_body + kBodyX), uint8_t(forward), 0.0f)) return;
    if (c.limit <= 1 && Call<bool>(s_, pes_fn_1405A2540, c.team, int(kOverlap), 0)) return;
    if (!at_a_throw && Call<int>(s_, pes_fn_140A58320, Record(ref)) == kPositionClass4) {
      const float to_goal = Call<float>(s_, pes_fn_140439F90, Analysis(), At<uint8_t>(team + kTeamForward), ref);
      if (kFacingAway_deg > Call<float>(s_, pes_fn_14043A020, to_goal, carrier_body + kBodyFacing)) return;
    }
    const uint32_t carrier = Call<uint32_t>(s_, pes_fn_140A627E0, ai_, 0);
    const int32_t flank = At<int32_t>(team + kTeamSide);
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), c.side);

    for (int man = 0; man < kTeamSize; ++man) {
      const uint32_t player = uint32_t(c.side * kTeamSize + man);
      const int32_t action = At<int32_t>(c.team + kTeamStates + 4 * man);
      if (!Call<bool>(s_, pes_fn_140A40000, action, int(kOverlap), player, orders)) continue;
      if (action == kActionThrow) {
        const uint64_t latest = Event();
        if (At<int32_t>(latest + kEventKind) == 3 && At<int32_t>(latest + kEventUnknown1C) == 5) continue;
      }
      if (At<uint32_t>(team + kTeamConcept + 4 * man) != kNoConcept && action == kPassSupport) continue;
      if (flank != 3 && flank != 0) {
        const uint8_t way = At<uint8_t>(team + kTeamForward);
        if (Call<int>(s_, pes_fn_140A4D2C0, ai_, Body(player) + kBodyX, way) == flank) continue;
      }
      if (!Fit(player, ref, false)) continue;
      const uint64_t he = Body(player);
      if (At<uint32_t>(team + kTeamOverlapper) != player) continue;
      if (carrier < kPlayers) {
        const float facing = At<float>(carrier_body + kBodyFacing);
        const float to_him = Call<float>(s_, pes_fn_140439FE0, Analysis(), ref, player);
        if (std::fabs(At<float>(he + kBodyX + 8)) > std::fabs(At<float>(carrier_body + kBodyX + 8))) {
          float most = at_a_throw ? kAngleAtAThrow_deg : kAngle_deg;
          if (Styled(player, kStyle10, styles, team)) most = kHalfTurn_deg;
          float way = 0.0f > to_him ? to_him + kTurn_deg : to_him >= kTurn_deg ? to_him - kTurn_deg : to_him;
          if (std::fabs(Fold(way - facing)) > most) continue;
        }
      }
      if (!CanBeUsed(player, ref)) continue;
      const float dx = At<float>(carrier_body + kBodyX) - At<float>(he + kBodyX), dz = At<float>(carrier_body + kBodyX + 8) - At<float>(he + kBodyX + 8);
      if (kClose2 > dz * dz + dx * dx &&
          Call<float>(s_, pes_fn_140481B00, he + kBodyFacing, At<float>(team + kTeamAttackHeading)) > kAngleAtAThrow_deg)
        continue;
      if (MustStop(player)) continue;
      const uint8_t note = GoInside(team, c.side, ref, carrier_body, he) ? kRunNoteInside : 0;
      Call(s_, pes_fn_140A42940, orders, man, int(kOverlap));
      Call(s_, pes_fn_140A42A30, orders, man, note);
      return;  // one at a time
    }
  }

  // 0x1406013D0
  bool Stops(const Context& c, uint32_t player) {
    const int32_t flank = At<int32_t>(c.team + kTeamSide);
    const uint64_t was = Call<uint64_t>(s_, pes_fn_140A76240, Body(player));
    const uint8_t forward = At<uint8_t>(c.team + kTeamForward);
    const int lane = Call<int>(s_, pes_fn_140A4D2C0, ai_, Body(player) + kBodyX, forward);
    const int lane_before = Call<int>(s_, pes_fn_140A4D2C0, ai_, was, forward);
    if (lane == flank || lane_before == flank) {
      if (At<uint32_t>(c.team + kTeamConcept + 4 * pes::defence::NumberOf(player)) == kNoConcept && At<uint8_t>(c.team + kTeamPassed) == 0) {
        if (!Call<bool>(s_, pes_fn_1405A4830, ai_, player, 0, 1)) return true;
        if (!Call<bool>(s_, pes_fn_140A4C9A0, ai_, player, kShadow)) return true;
        const float speed = Speed(Body(player));
        if (Call<float>(s_, pes_fn_14043C430, kJog_kmh) * kJogShare > speed) return true;
      }
    }
    return MustStop(player);
  }

  // 0x140640CC0
  bool MustStop(uint32_t player) {
    if (!Switch()) return true;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (At<int32_t>(match + kMatchPlay) != kInPlay && At<int32_t>(match + kMatchThrowKind) != kThrowIn) return true;
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    if (At<uint8_t>(team + kTeamHasTheBall) == 0) return true;
    if (Ordered(side, kOrderKeeps, player)) return false;
    const uint32_t man = player < kPlayers ? player % kTeamSize : 0;
    if (At<uint32_t>(Body(player) + kBodyAction) == kPassGet || Call<bool>(s_, pes_fn_140A53460, ai_, player)) return true;
    if (Call<bool>(s_, pes_fn_1405A7FE0, ai_, player, uint8_t(1))) return false;
    const uint64_t now = At<uint64_t>(Main() + kMainMatch);
    const uint64_t pitch = Pitch();
    const uint64_t event = Event();
    const int32_t kind = At<int32_t>(event + kEventKind);
    if ((uint32_t(kind - 1) <= 2 || kind == 0x10) && Call<uint32_t>(s_, pes_fn_140A62EA0, ai_, At<uint64_t>(event + kEventPlayer)) == player) {
      if (At<int32_t>(event + kEventKind) != 2) return true;
      const int since = int(std::fabs(float(int32_t(At<uint32_t>(now + kMatchClock) - At<uint32_t>(event + kEventFrame)))));
      return since >= int(Call<uint32_t>(s_, pes_fn_141E532E0) / 3);
    }
    if (Call<bool>(s_, pes_fn_140A4C9A0, ai_, player, 0.0f)) {
      Vec3 moves{};
      const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, Body(player), AddressOf(moves), PerFrame()));
      if (Call<int>(s_, pes_fn_140A58320, Record(player)) <= 2) {
        const float speed = std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
        if (Call<float>(s_, pes_fn_14043C430, kSlow_kmh) > speed) return true;
      }
    }
    if (ByTheBox(player)) return true;

    const float f = float(At<int8_t>(team + kTeamForward));
    const float their_line = At<float>(Analysis() + kAnalysisTheirLine + kAnalysisLineBytes * (side == 0));
    const uint64_t he = Body(player);
    const float hx = f * At<float>(he + kBodyX);
    if (hx > their_line * f + kBeyondLine_m) return true;
    if (0.0f > At<float>(pitch + kPitchGoalLine) - hx) return true;
    const uint32_t ref = Call<uint32_t>(s_, pes_fn_1405969B0, ai_, side);
    if (ref >= kPlayers) return false;
    const int32_t action = man < uint32_t(kTeamSize) ? At<int32_t>(team + kTeamStates + 4 * man) : 0;
    bool urged = false;
    const uint64_t note = team + kTeamRunNotes + kTeamRunNoteBytes * man;
    if (action == kOverlap && At<uint8_t>(note + kNote_Wait) != 0) urged = At<uint32_t>(team + kTeamConcept + 4 * man) != kNoConcept;
    if (Ordered(side, kOrderUrged, kWholeTeam)) urged = true;
    if (Call<int>(s_, pes_fn_140A50250, ai_, side, 1) >= 2) urged = true;
    const uint64_t c = Body(ref);
    const auto sign = [](float v) { return 0.0f > v ? -1.0f : 1.0f; };

    bool goes_on_as_before = false;
    if (action == kOverlap && At<int32_t>(note + kNote_Time) != 0) {
      const uint64_t latest = Call<uint64_t>(s_, pes_fn_140A401C0, team + kTeamHistory + kHistoryBytes * man, 0);
      const uint32_t since = At<uint32_t>(latest + kHistorySince), at = At<uint32_t>(latest + kHistoryNow);
      // Two seconds into it, with the man on the ball out on the other side of the pitch.
      if (at - since > uint32_t(Call<int>(s_, pes_fn_141E532E0)) * 2) {
        const float cz = At<float>(c + kBodyX + 8);
        if (sign(cz) != sign(At<float>(he + kBodyX + 8)) && std::fabs(cz) > At<float>(Pitch() + kPitchHalfWidth) / 3.0f) return true;
      }
      goes_on_as_before = true;
    }
    if (!goes_on_as_before) {
      if (f * At<float>(he + kBodyX) - f * At<float>(c + kBodyX) > kTooFarOn_m) return true;
      if (!urged && At<uint32_t>(team + kTeamOverlapper) != player) {
        if (!Ordered(side, kOrderStays, kWholeTeam)) return true;
        if (sign(At<float>(c + kBodyX + 8)) != sign(At<float>(he + kBodyX + 8))) {
          float facing = At<float>(c + kBodyFacing);
          const float to_him = Call<float>(s_, pes_fn_140439FE0, Analysis(), ref, player);
          if (Call<float>(s_, pes_fn_140481B00, AddressOf(facing), to_him) > kFacingElsewhere_deg) return true;
        }
      }
      const float heading = At<float>(team + kTeamAttackHeading);
      Vec3 moves{};
      const uint64_t v = Call<uint64_t>(s_, pes_fn_140A6C6D0, c, AddressOf(moves), PerFrame());
      float bearing = 0.0f;
      const uint64_t way = Call<uint64_t>(s_, pes_fn_1404A53E0, AddressOf(bearing), v);
      const bool carried_on = kRunsOn_deg > Call<float>(s_, pes_fn_140481B00, way, heading);
      // He runs straight at their goal with the ball, and both are already at the box.
      if (carried_on && Faster(c, kRunsAt_kmh)) {
        const float box = At<float>(Pitch() + kPitchBoxLine);
        if (f * At<float>(c + kBodyX) > box && f * At<float>(he + kBodyX) > box) return true;
      }
      if (std::fabs(At<float>(he + kBodyX + 8)) > At<float>(Pitch() + kPitchHalfWidth) && f * At<float>(c + kBodyX) > f * At<float>(he + kBodyX) &&
          Faster(c, kRunsAt_kmh))
        return true;
    }
    if (FarPostTaken(player) && !urged && action == kOverlap && Call<bool>(s_, pes_fn_1405A40A0, ai_, player)) return true;
    AskForTheCarrier();
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side);
    const bool marked = Call<uint32_t>(s_, pes_fn_140A62360, ai_, side, uint8_t(1)) == player;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t mate = uint32_t(side * kTeamSize + k);
      const uint64_t m = Body(mate);
      if (mate == player || mate >= kPlayers || At<uint8_t>(now + kMatchOnPitch + mate) == 0) continue;
      float slack = mate == ref ? kSlackCarrier_m : kSlackOther_m;
      if (Styled(player, kStyle10, styles, team)) slack = kSlackStyled_m;
      else if (Styled(player, kStyle12, styles, team)) slack = 0.0f;
      const float his = f * At<float>(he + kBodyX), mates = f * At<float>(m + kBodyX);
      const float mz = At<float>(m + kBodyX + 8), hz = At<float>(he + kBodyX + 8);
      if (marked) {
        if (mates >= his && kSlackNear_m > std::fabs(mz - hz)) return true;
      } else if (mates > his && std::fabs(mz) > At<float>(Pitch() + kPitchHalfWidth) - slack && sign(hz) == sign(mz)) {
        return true;
      }
    }
    return false;
  }

  // 0x140641690: may this man go round the one on the ball? `freed`: without the tests of where the two are.
  bool Fit(uint32_t player, uint32_t ref, bool freed) {
    if (ref == player || ref >= kPlayers) return false;
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    const float f = float(At<int8_t>(team + kTeamForward));
    if (At<uint32_t>(team + kTeamGoesForTheBall) == player) return false;
    if (Ordered(side, kOrderKeeps, player)) return false;
    if (Call<bool>(s_, pes_fn_140A53460, ai_, player)) return false;
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    if (player >= kPlayers || At<uint8_t>(match + kMatchOnPitch + player) == 0) return false;
    const uint64_t c = Body(ref);
    const int32_t role = At<int32_t>(team + kTeamRoles + 4 * (player % kTeamSize));
    if (role != kRoles3[0] && role != kRoles3[1] && role != kRoles3[2]) return false;
    if (Call<int>(s_, pes_fn_140A62180, ai_, side, 0) == 1 && At<uint8_t>(team + kTeamUnknownB6DF) != 0 &&
        At<int32_t>(Team(side == 0) + kTeamUnknownA50C) == 0)
      return false;
    const uint64_t he = Body(player);
    const bool marked = Call<uint32_t>(s_, pes_fn_140A62360, ai_, side, uint8_t(1)) == player;

    // The attack level says how far up the man on the ball must be.
    const uint8_t level = At<uint8_t>(team + kTeamLevel);
    if (level == 0) return false;
    const auto short_of_their_line = [&] {
      const float line = At<float>(Analysis() + kAnalysisTheirLine + kAnalysisLineBytes * (side == 0));
      Call<int>(s_, pes_fn_140A50250, ai_, side, 1);
      return line * f - kShortOfTheLine_m;
    };
    if (level == 1) {
      if (At<float>(Pitch() + kPitchBoxLine) - kShortOfBox_m > f * At<float>(c + kBodyX)) return false;
    } else if (level == 2) {
      if (0.0f > f * At<float>(c + kBodyX)) return false;
      const float line = short_of_their_line(), at = f * At<float>(c + kBodyX);
      if (line > at && (!marked || kShortOfTheLine_m > at)) return false;
    } else if (level == 3) {
      const float line = At<float>(Analysis() + kAnalysisTheirLine + kAnalysisLineBytes * (side == 0));
      const int grade = Call<int>(s_, pes_fn_140A50250, ai_, side, 1);
      const float limit = line * f - kShortOfTheLine_m, at = f * At<float>(c + kBodyX);
      if (limit > at && ((grade < 2 && !marked) || kShortOfTheLine_m > at)) return false;
    }

    if (!freed && !Storming(player) && f * At<float>(he + kBodyX) > f * At<float>(c + kBodyX)) return false;
    if (At<uint32_t>(team + kTeamOverlapper) != player) return false;
    const float apart = std::fabs(At<float>(he + kBodyX + 8) - At<float>(c + kBodyX + 8)) + kApart_m;
    float widest = freed ? kWidestFreed_m : kWidest_m;
    if (marked) widest = kWidestMarked_m;
    const uint64_t asked = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side);
    if (Call<int>(s_, pes_fn_140A50250, ai_, side, 1) >= 2) Styled(player, kStyle10, asked, team);  // asked, not used
    if (apart > widest) return false;
    if (At<float>(Pitch() + kPitchWidthLine) > std::fabs(At<float>(he + kBodyX + 8))) return false;
    const uint64_t styles = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side);
    if (Call<bool>(s_, pes_fn_1405A2F40, ai_, player)) return false;
    const float hz = At<float>(he + kBodyX + 8), cz = At<float>(c + kBodyX + 8);
    float across = hz;  // the side the overlap is on
    if (std::fabs(cz) > std::fabs(hz)) {
      if (kBeside_m > std::fabs(At<float>(he + kBodyX) - At<float>(c + kBodyX))) return false;
      across = (cz + hz) * 0.5f;
    }
    if (Styled(player, kStyle11, styles, team)) {
      if (At<int32_t>(team + kTeamUnknownA508) != 2) return false;
    } else if (At<int32_t>(team + kTeamUnknownA508) == 0) {
      return false;
    }
    if (freed || Storming(player)) return true;

    AskForTheCarrier();
    const auto sign = [](float v) { return 0.0f > v ? -1.0f : 1.0f; };
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t mate = uint32_t((side != 0 ? kTeamSize : 0) + k);
      if (mate == player || mate >= kPlayers || At<uint8_t>(match + kMatchOnPitch + mate) == 0) continue;
      const uint64_t m = Body(mate);
      const float mz = At<float>(m + kBodyX + 8);
      if (0.0f > Sign(across) * sign(mz)) continue;
      if (kBehind_m > (At<float>(m + kBodyX) - At<float>(he + kBodyX)) * f) continue;
      float slack = mate == ref ? kCarrier_m : kMate_m;
      if (Styled(player, kStyle12, styles, team)) slack = 0.0f;
      const float his = f * At<float>(he + kBodyX), mates = f * At<float>(m + kBodyX);
      if (marked) {
        if (mates >= his && kOverlapping_m > std::fabs(mz - At<float>(he + kBodyX + 8))) return false;
      } else if (mates >= his && std::fabs(mz) > At<float>(Pitch() + kPitchHalfWidth) - slack && sign(At<float>(he + kBodyX + 8)) == sign(mz)) {
        return false;
      }
    }
    if (Ordered(side, kOrderAll, kWholeTeam)) return true;
    const int them = side == 0;
    int level_or_goal_side = 0;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t other = uint32_t(them * kTeamSize + k);
      if (other >= kPlayers) continue;
      const uint64_t o = Body(other);
      if (f * At<float>(he + kBodyX) > f * At<float>(o + kBodyX)) continue;
      const float z = At<float>(he + kBodyX + 8), oz = At<float>(o + kBodyX + 8);
      if (sign(z) == sign(oz) && std::fabs(oz) > std::fabs(z) && ++level_or_goal_side >= 2) return false;
    }
    return true;
  }

  // 0x140641F80: the man on the ball is not turned away from the middle while he is the wider of the two and out wide.
  bool CanBeUsed(uint32_t player, uint32_t ref) {
    if (ref >= kPlayers) return false;
    const uint64_t he = Body(player), c = Body(ref);
    const float cz = std::fabs(At<float>(c + kBodyX + 8));
    if (!(cz > std::fabs(At<float>(he + kBodyX + 8)))) return true;
    if (!(cz > At<float>(Pitch() + kPitchSixLine))) return true;
    const float z = At<float>(c + kBodyX + 8), x = At<float>(c + kBodyX), facing = At<float>(c + kBodyFacing);
    float way = 0.0f;
    if (!(0.0f == z && x == x)) {
      way = Call<float>(s_, pes_fn_140A92D40, x - x, 0.0f - z);
      if (0.0f > way) way += kTurn_rad;
      way *= kDegreesPerRadian;
    }
    return !(std::fabs(Call<float>(s_, pes_fn_14043A0A0, facing, way)) > kTurnedBack_deg);
  }

  // 0x140642370: wide by the box with the ball wide too, and past it.
  bool ByTheBox(uint32_t player) {
    const uint64_t pitch = Pitch();
    const uint64_t team = Team(SideOf(player));
    const uint64_t he = Body(player) + kBodyX;
    const uint8_t forward = At<uint8_t>(team + kTeamForward);
    const float hx = At<float>(he), f = float(int8_t(forward));
    if (At<float>(pitch + kPitchBoxLine) - kBeforeBox_m > hx * f) return false;
    const float six = At<float>(pitch + kPitchSixLine);
    if (six + kWideOfSix_m > std::fabs(At<float>(he + 8))) return false;
    const uint64_t ball = Analysis() + kAnalysisBall;
    const float bx = At<float>(ball);
    if (At<float>(pitch + kPitchGoalLine) - kShortOfGoal_m > bx * f) return false;
    if (six > std::fabs(At<float>(ball + 8))) return false;
    return Past(hx, bx, forward, kPast_m);
  }

  // 0x1406421A0: one of his side near him is on a run, and he is himself making for a spot beyond the six-yard line's width on his side.
  bool FarPostTaken(uint32_t player) {
    const int side = SideOf(player);
    const uint64_t team = Team(side);
    const uint64_t body = Body(player);
    const uint64_t record = Record(player);
    const uint64_t analysis = Analysis();
    const uint64_t pitch = Pitch();
    const uint64_t list = analysis + kAnalysisMarkers + (int32_t(player) < kPlayers ? kAnalysisMarkerBytes * uint64_t(int64_t(int32_t(player))) : 0);
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = At<uint32_t>(list + 8 * uint64_t(side * kTeamSize + i));
      if (mate >= kPlayers || mate == player) continue;
      const uint32_t man = mate % kTeamSize;
      const int32_t action = At<int32_t>(team + kTeamStates + 4 * man);
      if (!Call<bool>(s_, pes_fn_1405A4790, ai_, action, 0, uint8_t(1), 0)) continue;
      const float to = At<float>(record + kRecordTargetZ);
      if ((0.0f > to ? -1.0f : 1.0f) != (0.0f > At<float>(body + kBodyX + 8) ? -1.0f : 1.0f)) continue;
      if (std::fabs(to) > At<float>(pitch + kPitchSixLine)) return true;
    }
    return false;
  }

 private:
  static int SideOf(uint32_t player) { return int(player) >= kTeamSize && int(player) < kPlayers; }
  bool Switch() { return Call<bool>(s_, pes_fn_140CA1A50, kRunSwitch); }
  uint64_t Analysis() const { return At<uint64_t>(ai_ + kAnalysisOfMatchAi); }
  static uint64_t Pitch() { return At<uint64_t>(Main() + kMainPitch); }
  uint64_t Team(int side) { return Call<uint64_t>(s_, pes_fn_140A48A30, Main(), side); }
  uint64_t Body(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  uint64_t Record(uint32_t player) { return Call<uint64_t>(s_, pes_fn_140A489F0, Main(), player); }
  uint64_t Event() { return Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(ai_ + kEventsOfMatchAi), 0); }
  bool Ordered(int side, int what, uint32_t whom) { return Call<bool>(s_, pes_fn_140A63950, ai_, side, what, whom); }
  bool Styled(uint32_t player, int style, uint64_t styles, uint64_t team) { return Call<bool>(s_, pes_fn_140A64030, player, style, styles, team); }
  bool Past(float a, float b, uint8_t forward, float slack) { return Call<bool>(s_, pes_fn_140A4C720, a, b, forward, slack); }
  bool Storming(uint32_t player) {  // PES asks the man's number
    return Call<uint32_t>(s_, pes_fn_140A62D90, ai_, player, 0) == kRobertoCarlos ||
           pes::player_skills::HasOnThePitch(s_, player, pes::player_skills::Skill::kStormingFullBack);
  }
  static float Fold(float deg) {
    if (!(std::fabs(deg) > kHalfTurn_deg)) return deg;
    return deg - (0.0f > deg ? -1.0f : 1.0f) * kTurn_deg;
  }
  static float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }  // 0x1404F6700
  float PerFrame() { return kVelocity / Call<float>(s_, pes_fn_141E532D0); }
  float Speed(uint64_t body) {
    Vec3 moves{};
    const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(moves), PerFrame()));
    return std::sqrt(v.y * v.y + v.x * v.x + v.z * v.z);
  }
  bool Faster(uint64_t body, float kmh) {
    Vec3 moves{};
    const Vec3 v = At<Vec3>(Call<uint64_t>(s_, pes_fn_140A6C6D0, body, AddressOf(moves), PerFrame()));
    const float limit = Call<float>(s_, pes_fn_14043C430, kmh);
    return v.y * v.y + v.x * v.x + v.z * v.z > limit * limit;
  }
  void AskForTheCarrier() {  // PES looks for a carrier through its places 1 to 9 and does nothing with him
    for (int place = 1; place < 10; ++place)
      if (Call<uint32_t>(s_, pes_fn_140A627E0, ai_, place) < kPlayers) break;
  }
  // Inside him rather than outside: the man on the ball is by the touchline, wider than the runner, and an opponent stands just that way.
  bool GoInside(uint64_t team, int side, uint32_t ref, uint64_t carrier_body, uint64_t he) {
    const float cz = std::fabs(At<float>(carrier_body + kBodyX + 8));
    if (!(cz > At<float>(Pitch() + kPitchHalfWidth) - kByTheLine_m && cz > std::fabs(At<float>(he + kBodyX + 8)))) return false;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t other = uint32_t((side == 0) * kTeamSize + k);
      if (other >= kPlayers) continue;
      const float forward = Call<float>(s_, pes_fn_140439F90, Analysis(), At<uint8_t>(team + kTeamForward), ref);
      const uint64_t analysis = Analysis();
      const float to_him = Call<float>(s_, pes_fn_140439FE0, analysis, ref, other);
      if (kBlocked_deg > std::fabs(Call<float>(s_, pes_fn_14043A0A0, forward, to_him)) &&
          kBlocked_m > Call<float>(s_, pes_fn_14043B8B0, analysis, ref, other))
        return true;
    }
    return false;
  }

  PesState& s_;
  const uint64_t ai_;
};

// (the kind's object, the team's orders, what the manager handed out)
void OverlapChoose(PesState& s) {
  const uint64_t orders = s.gpr[RDX];
  const Context& c = At<Context>(s.gpr[R8]);
  Overlap(s, c.match_ai).Choose(orders, c);
}

// (the kind's object, what the manager handed out, the man) -> true: he stops
void OverlapStops(PesState& s) {
  const Context& c = At<Context>(s.gpr[RDX]);
  const uint32_t player = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Overlap(s, c.match_ai).Stops(c, player);
}

// (the match's AI, the man)
void OverlapMustStop(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Overlap(s, s.gpr[RCX]).MustStop(player);
}

// (the match's AI, the man, the man on the ball, freed)
void OverlapFit(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]), ref = uint32_t(s.gpr[R8]);
  const bool freed = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RAX] = Overlap(s, s.gpr[RCX]).Fit(player, ref, freed);
}

// (the match's AI, the man, the man on the ball)
void OverlapCanBeUsed(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]), ref = uint32_t(s.gpr[R8]);
  s.gpr[RAX] = Overlap(s, s.gpr[RCX]).CanBeUsed(player, ref);
}

// (the match's AI, the man)
void OverlapByTheBox(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Overlap(s, s.gpr[RCX]).ByTheBox(player);
}

void OverlapFarPost(PesState& s) {
  const uint32_t player = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = Overlap(s, s.gpr[RCX]).FarPostTaken(player);
}

}  // namespace

PES_REPLACE(140601580, OverlapChoose, {s.gpr[RDX], pes::runs::kTeamBytes})
PES_REPLACE_ANSWERS(1406013D0, OverlapStops, 1)
PES_REPLACE_ANSWERS(140640CC0, OverlapMustStop, 1)
PES_REPLACE_ANSWERS(140641690, OverlapFit, 1)
PES_REPLACE_ANSWERS(140641F80, OverlapCanBeUsed, 1)
PES_REPLACE_ANSWERS(140642370, OverlapByTheBox, 1)
PES_REPLACE_ANSWERS(1406421A0, OverlapFarPost, 1)
