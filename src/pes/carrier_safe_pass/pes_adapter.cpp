// Between PES's match and safe_pass.hpp: the thought of a safe pass (0x14212B520).
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../angles.hpp"
#include "../carrier_man.hpp"
#include "../defence_memory.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "feet.hpp"
#include "space.hpp"
#include "safe_pass.hpp"

#define PES_FUNCTIONS(X)                                                                                                                       \
  X(140A71260) X(140A714A0) X(14063DE20) X(142126B70) X(142128490) X(142128C10) X(142124950) X(140A62690) X(140A4EE40) X(140587E70)          \
  X(14057D930) X(14063E140) X(140A4C8E0) X(141052E30) X(1404C8DC0) X(140A6D0D0) X(140A57650) X(140A8F7C0) X(140474C40) X(14063DAB0)          \
  X(140A8F860) X(140A4FEA0) X(14043A020) X(14043A0A0) X(140481B00) X(140A48910)          \
  X(140A714C0) X(140507740) X(1421226C0) X(141E532E0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_safe_pass;
using pes::At;
using pes::CallFromPesFrame;

enum { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0xF8;                    // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kBearing = 0x60, kPlace = 0x70;  // where on it PES keeps what it lends to its callee
constexpr uint64_t kViewInDanger = 0x31C1, kViewRuledOut = 0x31C0, kThoughtLaneIsLookedAt = 0x3D;

class Safe : Man {
 public:
  Safe(PesState& s, uint64_t thought, Answer& answer, uint64_t t, uint64_t stack)
      : Man(s, At<Thought>(t)), answer_(answer), t_(t), stack_(stack), lane_is_looked_at_(At<uint8_t>(thought + kThoughtLaneIsLookedAt)) {}

  bool IsInDanger() const { return At<uint8_t>(view_ + kViewInDanger) != 0; }
  bool IsSafePassRuledOut() const { return At<uint8_t>(view_ + kViewRuledOut) != 0; }  // OPEN what sets it
  uint32_t OpponentsInRing(int ring) const { return PressureOnTheCarrier(view_).within[ring]; }
  bool FacesMoreThanFromHisCourse(float degrees) const { return pes::AngleBetween(plans_.course, senses_.facing) > degrees; }

  // From him to the goal, as far as it is.
  bool TheWayToTheGoalIsFree(const Numbers& n) {
    constexpr float kBack = 180;
    const uint32_t me = Me();
    const float from_goal = At<float>(CallFromPesFrame<uint64_t>(s_, pes_fn_140A71260, analysis_, Way()) + sizeof(float) * me);
    const float to_goal = pes::Wrapped(pes::Wrapped(from_goal + kBack));
    constexpr uint64_t kPlaceOf = 0xB2, kSquaredDistances = 0x04;
    const uint64_t by_distance = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, analysis_, Way());  // the men by their distance to the goal
    float squared = 0;
    if (IsPlayer(me)) {
      const uint32_t place = At<uint8_t>(by_distance + kPlaceOf + me) + (me >= uint32_t(kTeamSize) ? kTeamSize : 0);
      squared = At<float>(by_distance + 8 * place + kSquaredDistances);
    }
    At<float>(stack_ + kBearing) = to_goal;
    At<Vec3>(stack_ + kPlace) = Place(me);

    // PES holds these two in registers its callee saves on the stack, where a later one may read what it left unset.
    uint64_t preserved[2][2];
    std::memcpy(preserved[0], s_.xmm[6], sizeof(preserved[0]));
    std::memcpy(preserved[1], s_.xmm[8], sizeof(preserved[1]));
    s_.xmm[6][0] = std::bit_cast<uint32_t>(to_goal), s_.xmm[6][1] = 0;
    s_.xmm[8][0] = std::bit_cast<uint32_t>(squared), s_.xmm[8][1] = 0;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    const bool free = CallFromPesFrame<bool>(s_, pes_fn_14063DE20, teams_, me, stack_ + kPlace, stack_ + kBearing, std::sqrt(squared),
                                             n.lane_angle_deg, n.lane_width_m, 0, 0, 0, kNobodyLeftOut);
    std::memcpy(s_.xmm[6], preserved[0], sizeof(preserved[0]));
    std::memcpy(s_.xmm[8], preserved[1], sizeof(preserved[1]));
    return free;
  }

  // The mate PES would pass to, and the one it would send the ball on to when he is pressed (both INF: translated code picks them).
  uint32_t MateToPassTo() { return CallFromPesFrame<uint32_t>(s_, pes_fn_142126B70, t_, 1, 1, lane_is_looked_at_); }
  uint32_t MateToSendAway() { return CallFromPesFrame<uint32_t>(s_, pes_fn_142128490, t_, lane_is_looked_at_); }
  static bool IsAMate(uint32_t player) { return IsPlayer(player); }

  void PassIntoSpace(uint32_t mate) {
    Pass(mate, kThrough);
    answer_.into_space = 1;
  }
  void PassToFeet(uint32_t mate) {
    Pass(mate, kToFeet);
    if (CallFromPesFrame<bool>(s_, pes_fn_142128C10, t_, mate) && CallFromPesFrame<bool>(s_, pes_fn_142124950, t_, mate)) answer_.one_two = 1;
  }

 private:
  void Pass(uint32_t mate, How how) {
    answer_.act = kPass, answer_.receiver = int32_t(mate), answer_.how = how;
    answer_.one_two = 0, answer_.unknown_11 = 0, answer_.into_space = 0;
    std::memset(answer_.unknown_13, 0, 3);
  }

  Answer& answer_;
  const uint64_t t_, stack_;
  const uint8_t lane_is_looked_at_;
};

// (PES's object of the thought, room for the answer, what he knows)
void ThinkOfPlayingItSafe(PesState& s) {
  const uint64_t entry = s.gpr[RSP];
  Safe he(s, s.gpr[RCX], At<Answer>(s.gpr[RDX]), s.gpr[R8], entry - kFrame);
  s.gpr[RSP] = entry - kFrame;
  ThinkOfASafePass(he);
  s.gpr[RSP] = entry;
}


// Whom the pass goes to at his feet (0x142126B70); feet.hpp has the questions.
class Feet : Man {
 public:
  Feet(PesState& s, uint64_t t, uint64_t stack) : Man(s, At<Thought>(t)), t_(At<Thought>(t)), stack_(stack) {}

  // The number of the mate, kNobody if none will do. `scored`: how far he may turn is asked; `lane`: the way is looked at.
  uint32_t Choose(bool scored, bool lane) {
    const FeetNumbers& n = kFeet;
    const uint64_t team = Team(SideOf(Me()));
    const uint32_t keeper = Ask<uint32_t>(pes_fn_140A62690, teams_, SideOf(Me()));
    const uint32_t soon = TicksIn(n.look_ahead_s);
    const Vec3 me_then = PlaceIn(Me(), soon);
    const uint32_t nearest = Ask<uint32_t>(pes_fn_140A4EE40, teams_, Others(), AddressOf(me_then), uint32_t{0});
    if (!IsPlayer(nearest)) return kNobody;
    const Vec3 nearest_then = PlaceIn(nearest, soon);
    const float his_room2 = SquaredTo(me_then, nearest_then);
    const bool hemmed = IsHemmedIn(PressureOnTheCarrier(view_).room, PressureOnTheCarrier(view_).within[1]);

    uint32_t best = kNobody;
    for (int nth = 0; nth < kTeamSize; ++nth) {
      const uint32_t mate = Mate(nth);
      if (!IsPlayer(mate) || mate == Me()) continue;
      const bool is_keeper = At<int32_t>(team + pes::touch::kTeamPlaceKinds + 4 * nth) == pes::touch::kGoalkeeper;
      const PassTo& pass = passes_.to_feet[nth];
      const bool backwards = pass.from_attack > n.turned_from_attack, little = n.turning > pass.from_attack;
      if (passes_.mate[nth] != kCanGetIt) continue;

      if (is_keeper) {
        if (!IsInDanger() && PressureOnTheCarrier(view_).within[0] == 0) continue;
        if (!MayGoBackToTheKeeper(pass, n)) continue;
      } else if (!senses_.has_the_ball && n.own_goal_squared > Ask<float>(pes_fn_140587E70, analysis_, Way(), mate)) {
        continue;
      }

      const Pressed& pressed = PressureOnTheCarrier(view_);
      if (scored && IsAskedHowFarHeMayTurn(pressed.within[0], pass.openness, pass.distance)) {
        const float most = HowFarHeMayTurn({Kmh(Me()), pass.distance, pass.openness, IsInDanger(), is_keeper});
        if (pass.from_his_facing > most) continue;
        if (backwards && TurnsHisBodyTheWrongWay(team)) continue;
      }
      if (HowNearTheMateMayBe(is_keeper) > pass.distance) continue;
      const float farthest = HowFarTheMateMayBe(
          backwards, {pass.from_his_facing, pass.openness, he_.forward * senses_.ball.x, is_keeper}, Ask<int32_t>(pes_fn_141052E30, t_.attack));
      if (pass.distance > farthest || pass.difficulty > n.difficulty) continue;
      if (n.very_near > pass.distance && Kmh(mate) > n.very_near_mate_kmh) continue;

      const int of_the_team = Nth(mate);
      const uint32_t frames = uint32_t(int64_t(passes_.to_feet[of_the_team].distance / Ask<float>(pes_fn_1404C8DC0, n.ball_kmh)));
      const Vec3 mate_then = PlaceIn(mate, frames);
      const uint32_t opponent = Ask<uint32_t>(pes_fn_140A4EE40, teams_, Others(), AddressOf(mate_then), uint32_t{0});
      const bool asks_nothing = hemmed && n.hemmed_off_attack > pass.from_attack && pass.distance > n.hemmed_far;
      if (!asks_nothing) {
        if (IsPlayer(opponent) && !IsOpponentFarEnough(opponent, mate, mate_then, frames, pass, is_keeper, little, n)) continue;
        if (IsPlayer(opponent) && !HasMoreRoomThanHe(opponent, mate, mate_then, frames, his_room2, backwards, is_keeper)) continue;
        if (!little && !IsFreerThanHim(PressureOn(view_, of_the_team).room, PressureOnTheCarrier(view_).room, pass.distance, hemmed, backwards))
          continue;
      }
      if (OpennessNeededAtFeet(hemmed, little, is_keeper) > pass.openness) continue;
      if (!little && !IsTheWayFree(pass, lane)) continue;
      if (is_keeper && IsAnOpponentBeforeTheKeeper(mate)) continue;

      if (!IsPlayer(best)) {
        best = mate;
        continue;
      }
      best = Preferred(best, mate, of_the_team, keeper, is_keeper, n);
    }
    return best;
  }

 private:
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return pes::Call<Result>(s_, function, arguments...);
  }
  bool IsInDanger() const { return At<uint8_t>(view_ + kViewInDanger) != 0; }
  float Bearing(const Vec3& from, const Vec3& to) {
    return At<float>(Ask<uint64_t>(pes_fn_140474C40, AddressOf(from), stack_, AddressOf(to)));
  }

  // The goalkeeper when he may be given it: without the ball, a near one not too fast, and a far one not past his side's line or out of a pressed man.
  bool MayGoBackToTheKeeper(const PassTo& pass, const FeetNumbers& n) {
    const uint64_t ball = At<uint64_t>(Main() + kMainBall);
    const float kmh = ticks_s_ * 60.0f * 60.0f / 1000.0f * Ask<float>(pes_fn_140A57650, ball, uint32_t{0});
    if (!senses_.has_the_ball && n.keeper_ball_within > pass.distance) {
      if (Ask<bool>(pes_fn_140A6D0D0, ball)) return false;
      if (kmh > n.keeper_ball_kmh) return false;
    }
    if (senses_.has_the_ball) return true;
    if (pass.distance > n.keeper_far) {
      const float line = At<float>(analysis_ + pes::defence::kAnalysisOffsideLines + pes::defence::kOffsideLineBytes * uint64_t(SideOf(Me())));
      if (he_.forward * At<Vec3>(Motion(Me()) + kMotionPosition).x > he_.forward * line + n.keeper_beyond_line) return false;
    }
    if (senses_.meets_the_ball && senses_.ball.y >= n.keeper_ball_height) return false;
    return PressureOnTheCarrier(view_).room == 0;
  }

  // His body goes against the attack and away from where he faces.
  bool TurnsHisBodyTheWrongWay(uint64_t team) {
    constexpr uint64_t kDoingBearing = 0x124;  // INF: the bearing of what his body does
    const float body = At<float>(Ask<uint64_t>(pes_fn_140A48910, Main(), Me()) + kDoingBearing);
    const float off_facing = Ask<float>(pes_fn_140481B00, AddressOf(senses_.facing), body);
    const float off_attack = std::fabs(Ask<float>(pes_fn_14043A0A0, At<float>(team + pes::touch::kTeamHeading), body));
    return TurnsAgainstHisBody(off_attack, off_facing);
  }

  bool IsOpponentFarEnough(uint32_t opponent, uint32_t mate, const Vec3& mate_then, uint32_t frames, const PassTo& pass, bool is_keeper, bool little,
                           const FeetNumbers& n) {
    bool near_goal = is_keeper;
    if (!near_goal) near_goal = n.near_own_goal > Ask<float>(pes_fn_14057D930, analysis_, Way(), mate);
    // Else only a pass that turns, to a mate 0x14063E140 says no of (INF: one no opponent can shoot from), asks for this.
    if (!near_goal && (little || Ask<bool>(pes_fn_14063E140, teams_, mate, uint32_t{0}))) return true;
    const float reach = OpponentsReach(pass.distance, near_goal);
    const Vec3 opponent_then = PlaceIn(opponent, frames);
    return !(reach * reach >= SquaredTo(mate_then, opponent_then));
  }

  bool HasMoreRoomThanHe(uint32_t opponent, uint32_t mate, const Vec3& mate_then, uint32_t frames, float his_room2, bool backwards, bool is_keeper) {
    const Vec3 opponent_then = PlaceIn(opponent, frames);
    const float mates2 = SquaredTo(mate_then, opponent_then);
    const float more = RoomAskedBesideHisOwn(he_.forward * At<Vec3>(Motion(mate) + kMotionPosition).x, backwards, is_keeper);
    const float asked = std::sqrt(his_room2) + more;
    return !(asked * asked > mates2);
  }

  bool IsTheWayFree(const PassTo& pass, bool lane) {
    const FeetNumbers& n = kFeet;
    Vec3& end = At<Vec3>(stack_ + kEndAt);
    end = senses_.ball;
    Ask<void>(pes_fn_140A8F7C0, AddressOf(end), AddressOf(pass.direction), pass.distance);
    const float width = WidthOfTheWay(pass.distance);
    const float& back = At<float>(Ask<uint64_t>(pes_fn_140474C40, AddressOf(end), stack_, AddressOf(senses_.ball)));
    Vec3& copy = At<Vec3>(stack_ + kCopyAt);
    copy = end;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    return Ask<bool>(pes_fn_14063DAB0, teams_, he_.player, AddressOf(copy), AddressOf(back), width, n.way_angle, uint8_t{0},
                     pes::Call<uint32_t>(s_, pes_fn_141E532E0) >> 2, uint8_t(lane), kNobodyLeftOut);
  }

  bool IsAnOpponentBeforeTheKeeper(uint32_t mate) {
    const FeetNumbers& n = kFeet;
    const Vec3 then = PlaceIn(mate, pes::Call<uint32_t>(s_, pes_fn_141E532E0) >> 2);
    Vec3& at = At<Vec3>(stack_ + kEndAt);
    at = then;
    const float to_him = Bearing(senses_.ball, at);
    const float distance = Ask<float>(pes_fn_140A8F860, AddressOf(senses_.ball), AddressOf(at));
    return Ask<bool>(pes_fn_140A4FEA0, teams_, Others(), AddressOf(senses_.ball), to_him, n.keeper_way_cone, distance, n.keeper_way_from, uint8_t{1});
  }

  // Of the best so far and one more who will do.
  uint32_t Preferred(uint32_t best, uint32_t mate, int nth, uint32_t keeper, bool is_keeper, const FeetNumbers& n) {
    const PassTo &so_far = passes_.to_feet[Nth(best)], &pass = passes_.to_feet[nth];
    if (Ask<bool>(pes_fn_140A4C8E0, teams_, Me()) &&
        Ask<float>(pes_fn_14043A020, At<float>(Team(SideOf(Me())) + pes::touch::kTeamHeading), AddressOf(senses_.facing)) > n.dribbler_turned) {
      const auto& to_the_ball = At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisNearest);
      if (n.ball_marked_squared >= to_the_ball.men[Others()][0].value) {
        if (so_far.from_his_facing > pass.from_his_facing) return mate;
        return keeper == best ? mate : best;
      }
    }
    if (is_keeper) return best;
    if (keeper == best) return mate;
    const Vec3 own_goal{int8_t(int(he_.forward)) == -1 ? HalfLength() : -HalfLength(), 0, 0};
    const float to_goal2 = SquaredTo(senses_.ball, own_goal);
    const uint64_t best_motion = Motion(best), mate_motion = Motion(mate);
    // PES reads the list of the man's own side here, not the opponents'.
    const auto nearest = [&](uint32_t who) {
      return std::sqrt(At<pes::touch::Ranking>(analysis_ + pes::touch::kAnalysisDistances + who * uint64_t(pes::touch::kDistancesBytes))
                           .men[SideOf(Me())][0]
                           .value);
    };
    const float best_room = nearest(best), mate_room = nearest(mate);
    const float best_up = he_.forward * At<Vec3>(best_motion + kMotionPosition).x, mate_up = he_.forward * At<Vec3>(mate_motion + kMotionPosition).x;
    if (n.own_goal_near_squared > to_goal2)
      return IsPreferredByOwnGoal({so_far.openness, best_room, best_up}, {pass.openness, mate_room, mate_up}) ? mate : best;
    return mate_up > best_up ? mate : best;
  }

  float HalfLength() { return At<float>(At<uint64_t>(Main() + kMainField) + kFieldHalfLength); }

  static constexpr uint64_t kEndAt = 0x10, kCopyAt = 0x20;  // of the stack it lends PES
  const Thought& t_;
  const uint64_t stack_;
};

void FeetChoice(PesState& s) {
  constexpr uint64_t kFeetFrame = 0x200, kLent = 0x80;
  const uint64_t t = s.gpr[RCX], entry = s.gpr[RSP];
  const bool scored = uint8_t(s.gpr[RDX]) != 0, lane = uint8_t(s.gpr[R9]) != 0;
  s.gpr[RSP] = entry - kFeetFrame;
  Feet feet(s, t, entry - kFeetFrame + kLent);
  const uint32_t whom = feet.Choose(scored, lane);
  s.gpr[RSP] = entry;
  s.gpr[0] = whom;
}

// Whom the pass is sent away to (0x142128490); space.hpp has the questions.
class Space : Man {
 public:
  Space(PesState& s, uint64_t t, uint64_t stack) : Man(s, At<Thought>(t)), thought_(t), stack_(stack) {}

  uint32_t Choose(bool lane) {
    const SpaceNumbers& n = kSpace;
    const int side = SideOf(Me());
    const uint64_t team = Team(side);
    const Pressed& pressed = PressureOnTheCarrier(view_);
    const auto& about_him = At<pes::touch::Ranking>(view_ + kViewRanking);  // INF: both teams by their distance to him
    if (!IsHemmedAfterLongPeace(At<uint32_t>(AddressOf(pressed) + kFramesUnpressed), TicksIn(n.unpressed_s), about_him.men[Others()][0].value)) {
      if (!IsPlayer(Me())) return kNobody;
      const uint64_t goals = pes::Call<uint64_t>(s_, pes_fn_140A714C0, analysis_, Way());
      const auto& from_goal = At<pes::touch::Ranking>(goals);
      const float squared = (&from_goal.men[0][0])[from_goal.place[Me()] + (Me() < kTeamSize ? 0 : kTeamSize)].value;
      const float line = At<float>(analysis_ + kAnalysisLineBehind + pes::defence::kOffsideLineBytes * uint64_t(side));
      if (!IsFarEnoughUp(squared, he_.forward, Place(Me()).x, line)) return kNobody;
    }
    const uint64_t rankings = pes::Call<uint64_t>(s_, pes_fn_140507740, analysis_, Me());
    for (int rank = 0; rank < kTeamSize; ++rank) {
      const auto& entry = At<pes::touch::Ranking>(rankings).men[side][rank];
      const uint32_t mate = entry.number;
      if (!IsPlayer(mate) || IsTooFarToSendAway(entry.value)) return kNobody;  // the list is by distance
      const int nth = Nth(mate);
      if (At<int32_t>(team + pes::touch::kTeamPlaceKinds + 4 * nth) == pes::touch::kGoalkeeper) continue;
      const float kmh = Kmh(mate);
      if (!(n.running_kmh > kmh) &&
          RunsTheWrongWay(kmh, std::fabs(pes::Call<float>(s_, pes_fn_14043A0A0, RunsTo(mate), At<float>(team + pes::touch::kTeamHeading)))))
        continue;
      if (passes_.mate[nth] != kCanGetIt) continue;
      if (IsWorthSending(mate, passes_.into_space[nth], team) && IsTheWayBeyondFree(mate, passes_.into_space[nth], team, lane)) return mate;
    }
    return kNobody;
  }

 private:
  bool IsWorthSending(uint32_t mate, const PassTo& pass, uint64_t team) {
    const SpaceNumbers& n = kSpace;
    Vec3& place = At<Vec3>(stack_ + kMovedAt);
    place = pass.to;
    float& way = At<float>(stack_ + kWayAt);
    way = pes::Wrapped(At<float>(team + pes::touch::kTeamHeading));
    pes::Call<void>(s_, pes_fn_140A8F7C0, AddressOf(place), AddressOf(way), pass.distance * n.moved_on_part);
    const float seen = At<float>(pes::Call<uint64_t>(s_, pes_fn_140474C40, AddressOf(senses_.ball), stack_, AddressOf(place)));
    const float off = std::fabs(pes::Call<float>(s_, pes_fn_14043A0A0, At<float>(team + pes::touch::kTeamHeading), seen));
    const float from_ball = SquaredTo(senses_.ball, place);
    if (!IsAPlaceToSendHim({off, pass.openness, pass.difficulty, pass.from_his_facing, he_.forward, place.x, senses_.ball.x, from_ball}))
      return false;
    return pes::Call<bool>(s_, pes_fn_1421226C0, thought_, mate, uint32_t{0});
  }

  // From where the pass would go, the way of the attack.
  bool IsTheWayBeyondFree(uint32_t mate, const PassTo& pass, uint64_t team, bool lane) {
    const SpaceNumbers& n = kSpace;
    float& way = At<float>(stack_ + kWayAt);
    way = pes::Wrapped(At<float>(team + pes::touch::kTeamHeading));
    Vec3& from = At<Vec3>(stack_ + kPassAt);
    from = pass.to;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    return pes::Call<bool>(s_, pes_fn_14063DE20, teams_, mate, AddressOf(from), AddressOf(way), n.way_length, n.way_angle, n.way_width, 0,
                           TicksIn(n.way_ahead_s), uint8_t(lane), kNobodyLeftOut);
  }

  static constexpr uint64_t kViewRanking = 0x2128, kFramesUnpressed = 0x20;  // OPEN both
  static constexpr uint64_t kAnalysisLineBehind = 0x3C;                     // a line of each side, OPEN, one OffsideLine before +0x40
  static constexpr uint64_t kMovedAt = 0x10, kPassAt = 0x20, kWayAt = 0x30;  // of the stack it lends PES
  const uint64_t thought_, stack_;
};

void SpaceChoice(PesState& s) {
  constexpr uint64_t kSpaceFrame = 0x200, kLent = 0x80;
  const uint64_t t = s.gpr[RCX], entry = s.gpr[RSP];
  const bool lane = uint8_t(s.gpr[RDX]) != 0;
  s.gpr[RSP] = entry - kSpaceFrame;
  Space space(s, t, entry - kSpaceFrame + kLent);
  const uint32_t whom = space.Choose(lane);
  s.gpr[RSP] = entry;
  s.gpr[0] = whom;
}
}  // namespace

PES_REPLACE(14212B520, ThinkOfPlayingItSafe, {s.gpr[RDX], sizeof(Answer)})
PES_REPLACE_ANSWERS(142126B70, FeetChoice, 1)
PES_REPLACE_ANSWERS(142128490, SpaceChoice, 1)
