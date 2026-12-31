// Between PES's match and side_has_ball.hpp: what a man does while his side has the ball (0x142111DB0), one of the three parts of his brain
// (0x1421019D0). The goalkeeper's part is written out here, step by step as PES goes, because what it looks at depends on what it found before.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "../think_memory.hpp"
#include "side_has_ball.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140509890) X(140A6E320) X(140A6E430) X(140A6E450) X(140A6E5A0) X(140A3E840) X(140A4DCC0) X(140439F90) X(14043A0A0) X(140A489D0) X(140A62E40)   \
  X(140481B00) X(140A3B320) X(1409E8840) X(140A4E250) X(1404C8EA0) X(140A92D40) X(140509F60) X(14050A210) X(14050A4A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using namespace pes::think;
using namespace pes::side_has_ball;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8 };

// What this part of his brain keeps.
constexpr uint64_t kPartAction = 0x08, kPartNext = 0x10;  // what he does now, and what he has made up his mind to do at his next think
constexpr int kNextFrom = 0x7E;                           // no action: forgotten
// What it tells the rest of him, in his record.
constexpr uint64_t kRecordLowKick = 0x1399, kRecordPlainKick = 0x139A, kRecordReceiver = 0x13A4;  // names INF
constexpr uint32_t kNobody = 0xFF;

constexpr uint64_t kTeamFlagB6EA = 0xB6EA, kTeamFlagB8A2 = 0xB8A2;  // OPEN what sets them
constexpr uint64_t kEventType = 0x00, kEventTeamMember = 0x08, kEventName_38 = 0x38;
constexpr int kEventPass = 3, kEventCaught = 8;                             // INF
constexpr uint64_t kMotionInHands = 0x08, kMotionUnknown40 = 0x40;         // the first a bit of the motion's flags (INF)
constexpr uint32_t kInHandsBit = 1u << 5;
constexpr uint64_t kBodyPlace = 0x55C;
constexpr uint64_t kPlayerAiCalls = 0x04, kPlayerAiPlace = 0x12B0;  // he asks for it (INF); the place he makes for (INF)
constexpr uint64_t kGiftsSkills = 0x40, kGiftsAbility31 = 0x31;
constexpr uint64_t kListTypes = 0x28, kListCount = 0x5B;  // the men the keeper may give it to: their numbers first, then these
constexpr int kListThrow = 0, kListPunt = 1;
constexpr int kPlayStopped = 2, kGoalKickStop = 5;

class Side : public Match {
 public:
  Side(PesState& s, const Turn& turn, uint64_t turn_at, uint64_t part, uint64_t record)
      : Match(s, turn.teams, SideOf(turn.player)), turn_at_(turn_at), part_(part), record_(record), me_(turn.player), nth_(NumberOf(turn.player)) {}

  void Act() {
    const uint64_t team = TeamOf(side_);
    const int position = At<int32_t>(team + kTeamPositions + 4 * nth_);
    if (Next() >= kNextFrom) Next() = 0;
    if (position != 0 || Call<bool>(s_, pes_fn_140509890, teams_, side_)) {
      Action() = FieldMan(At<int32_t>(team + kTeamOrders + 4 * nth_));
      return;
    }
    Action() = kKeeperBasePosition;
    if (LastTouch() == me_) HasTheBall();
    if (Action() == kKeeperAfterCatchMove) GiveItAway(team);
    else if (Action() == kKeeperPuntKick) Punting();
    else if (Action() == kNothing || Action() == kKeeperBasePosition) Waiting(team);
  }

 private:
  int32_t& Action() { return At<int32_t>(part_ + kPartAction); }
  int32_t& Next() { return At<int32_t>(part_ + kPartNext); }
  int Period() const { return At<int32_t>(match_ + kMatchPeriod); }
  uint64_t Motion_() { return Call<uint64_t>(s_, pes_fn_140A48910, Main(), me_); }
  int MotionKind() { return At<int8_t>(Motion_() + 1); }
  uint32_t SinceTheBallsLastEvent() { return Call<uint32_t>(s_, pes_fn_140A3E840, Events(), 0); }
  uint32_t Skills(uint64_t gifts) { return At<uint32_t>(gifts + kGiftsSkills); }
  bool IsSavingOrHandling(int kind) { return Call<bool>(s_, pes_fn_140A6E5A0, kind) || Call<bool>(s_, pes_fn_140A6E430, kind); }

  void Waiting(uint64_t team) {
    if (At<int32_t>(team + kTeamOrders + 4 * nth_) == kRealData) Action() = kRealData;  // a replayed match says where he goes
    else if (Period() == kShootOutPeriod && Play() == kPlayStopped) Action() = kDemoOutOfPlay;
    else Action() = kKeeperBasePosition;
  }

  // He is the last to have touched it.
  void HasTheBall() {
    const uint64_t motion = Motion_();
    if ((At<uint8_t>(motion + kMotionInHands) & kInHandsBit) == 0) {
      const uint64_t event = Event(0);
      const uint64_t side = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side_);
      const uint32_t man = Call<uint32_t>(s_, pes_fn_140A62E40, side, At<uint64_t>(event + kEventName_38));
      if (At<int32_t>(event + kEventType) == kEventPass && man < kPlayers) Action() = kPlayLongPass;  // played to him: he kicks it long
      return;
    }
    const int8_t kind = At<int8_t>(motion + 1);
    if (Call<bool>(s_, pes_fn_140A6E320, int(kind)) && At<int8_t>(motion + 1) == kKeeperDropBallMotion) return;
    Action() = kKeeperAfterCatchMove;
    if (SinceTheBallsLastEvent() >= uint32_t(Fps()) * kHeldAtMost_s && Play() == kInPlay) {
      Action() = kKeeperPuntKick;
      if (Call<float>(s_, pes_fn_140A4DCC0, teams_, side_ == 0, me_) > kNobodyNear_m && At<uint8_t>(motion + kMotionUnknown40) == 1) Action() = kKeeperDropBall;
    } else if (Period() == kShootOutPeriod) {
      if (Play() == kPlayStopped) Action() = kDemoOutOfPlay;
    } else if (Play() == kPlayStopped && At<int32_t>(match_ + kMatchStopReason) == kGoalKickStop) {
      const uint64_t team = TeamOf(side_);
      const float way = Call<float>(s_, pes_fn_140439F90, At<uint64_t>(teams_ + kTeamsAnalysis), At<uint8_t>(team + kTeamForward), me_);
      const float off = Call<float>(s_, pes_fn_14043A0A0, way, Facing(Body(me_)));
      if (std::fabs(off) < kFacingItAway_deg) Action() = kKeeperThrowing;
    }
  }

  void Punting() {
    if (IsSavingOrHandling(MotionKind())) return;
    if (Next() != 0) {
      Action() = Next();
      Next() = 0;
      return;
    }
    Next() = kKeeperPuntKick;
    At<uint32_t>(record_ + kRecordReceiver) = kNobody;
    At<uint8_t>(record_ + kRecordLowKick) = 0;
    Action() = kKeeperAfterCatchMove;
  }

  // What he will do at his next think, and to whom.
  void MakeUpHisMind(int action, uint32_t to) {
    Next() = action;
    At<uint32_t>(record_ + kRecordReceiver) = to;
  }

  void GiveItAway(uint64_t team) {
    const uint64_t body = Body(me_);
    const bool flag_b6ea = At<uint8_t>(team + kTeamFlagB6EA) != 0;
    if (Next() != 0) {
      Action() = Next();
      Next() = 0;
      return;
    }
    if (!flag_b6ea && Call<float>(s_, pes_fn_140481B00, body + kMotionFacing, At<float>(team + kTeamAttackHeading)) > kTurnedForward_deg) return;
    const uint64_t event = Event(0);
    const uint32_t held = uint32_t(Now()) - At<uint32_t>(event + kEventFrame);
    if (float(uint32_t(Fps())) > float(held) && !flag_b6ea) return;  // not yet a second
    if (At<int32_t>(event + kEventType) != kEventCaught) return;
    const uint64_t side = Call<uint64_t>(s_, pes_fn_140A489D0, Main(), side_);
    if (Call<uint32_t>(s_, pes_fn_140A3B320, side, At<int32_t>(event + kEventTeamMember)) != me_) return;
    const int kind = MotionKind();
    if (IsSavingOrHandling(kind) || kind == kKeeperCatch) return;
    At<uint16_t>(record_ + kRecordLowKick) = 0;  // both flags of the kick
    static_assert(kRecordPlainKick == kRecordLowKick + 1);

    const uint64_t gifts = Gifts(me_);
    float best_ability = 0;
    uint32_t best = kNobody;
    const uint32_t first = uint32_t(side_ * kTeamSize);
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t mate = first + i;
      if (mate == me_) continue;
      if (At<int32_t>(team + kTeamPositions + 4 * i) >= kForwardPositions) {
        const float ability = At<uint8_t>(Gifts(mate) + kGiftsAbility31);
        if (ability >= best_ability) best = mate, best_ability = ability;
      }
      if (At<uint8_t>(Think(mate) + kPlayerAiCalls) != 0) return ToTheManWhoAsks(gifts, mate);
    }

    const uint64_t list = Call<uint64_t>(s_, pes_fn_1409E8840, team, me_);
    for (uint8_t i = 0; i < At<uint8_t>(list + kListCount); ++i) {
      const int type = At<int32_t>(list + kListTypes + 4 * i);
      if (type != kListThrow && !(type == kListPunt && flag_b6ea)) continue;
      const uint32_t man = At<uint32_t>(list + 4 * i);
      if (man >= kPlayers) continue;
      // The first of them settles it, one way or the other.
      return type == kListThrow ? ThrowToListed(man, body, flag_b6ea) : PuntToListed(man, body);
    }

    if (Play() == kInPlay) {
      if (flag_b6ea) return;
      if (At<uint8_t>(team + kTeamFlagB8A2) != 0 && best < kPlayers) {
        MakeUpHisMind(kKeeperPuntKick, best);
        const bool low = (Skills(gifts) & kGkLowPunt) != 0 && kHigherThanThis_loses > best_ability;
        At<uint8_t>(record_ + (low ? kRecordLowKick : kRecordPlainKick)) = 1;
        return;
      }
      if ((Skills(gifts) & kGkLongThrow) != 0) {
        const uint32_t man = Call<uint32_t>(s_, pes_fn_140509F60, turn_at_);
        if (man < kPlayers) return MakeUpHisMind(kKeeperThrowingThrough, man);
      }
      if ((Skills(gifts) & kGkLowPunt) != 0) {
        const uint32_t man = Call<uint32_t>(s_, pes_fn_14050A210, turn_at_);
        if (man < kPlayers) {
          Next() = kKeeperPuntKick;
          At<uint8_t>(record_ + kRecordLowKick) = 1;
          At<uint32_t>(record_ + kRecordReceiver) = man;
          return;
        }
      }
      if (Call<bool>(s_, pes_fn_140A6E450, kind)) return;
    } else if (SinceTheBallsLastEvent() < uint32_t(Fps()) * kWaitsWhileOut_s) {
      return;
    }
    const uint32_t man = Call<uint32_t>(s_, pes_fn_14050A4A0, turn_at_);
    if (man < kPlayers) MakeUpHisMind(kKeeperThrowing, man);
  }

  // A man of his side asks for it: throw if he is within a throw's reach, punt if not.
  void ToTheManWhoAsks(uint64_t gifts, uint32_t mate) {
    const float reach = (Skills(gifts) & kGkLongThrow) != 0 ? kLongThrowReach_m : kThrowReach_m;
    const float apart_squared = Call<float>(s_, pes_fn_1404C8EA0, At<uint64_t>(teams_ + kTeamsAnalysis), me_, mate);
    const bool in_reach = reach * reach > apart_squared;
    MakeUpHisMind(in_reach ? kKeeperThrowing : kKeeperPuntKick, mate);
    if (!in_reach && (Skills(gifts) & kGkLowPunt) != 0) At<uint8_t>(record_ + kRecordLowKick) = 1;
    Action() = kKeeperAfterCatchMove;
  }

  bool IsMarked(uint32_t man, float by_m) {
    return Call<bool>(s_, pes_fn_140A4E250, teams_, man, by_m, int64_t(FpsAsFloat() * kFreeAhead_s + 0.5f));
  }
  static float Squared(float a, float b) { return a * a + b * b; }
  bool IsNearHisPlace(uint32_t man, const Vec3& his) {
    const Vec3& going = At<Vec3>(Think(man) + kPlayerAiPlace);
    return !(Squared(his.x - going.x, his.z - going.z) > kNearHisPlace_m * kNearHisPlace_m);
  }

  void ThrowToListed(uint32_t man, uint64_t body, bool flag_b6ea) {
    const float apart_squared = Call<float>(s_, pes_fn_1404C8EA0, At<uint64_t>(teams_ + kTeamsAnalysis), me_, man);
    const bool near_and_early = kNearThrow_squared > apart_squared && SinceTheBallsLastEvent() < uint32_t(Fps()) * kWaitsForTheNear_s;
    if (!flag_b6ea) {
      if (near_and_early) return;
      MakeUpHisMind(kKeeperThrowingThrough, man);
    } else {
      if (IsMarked(man, kFreeToThrow_m)) return;
      const Vec3 his = At<Vec3>(Body(man) + kBodyPlace);
      if (!IsNearHisPlace(man, his)) return;
      if (apart_squared > kNearThrow_squared) return;
      if (!FacesHim(his, body)) return;
      MakeUpHisMind(kKeeperThrowing, man);
    }
    Action() = kKeeperAfterCatchMove;
  }

  void PuntToListed(uint32_t man, uint64_t body) {
    if (IsMarked(man, kFreeToKick_m)) return;
    const Vec3 his = At<Vec3>(Body(man) + kBodyPlace);
    if (!IsNearHisPlace(man, his) || !FacesHim(his, body)) return;
    MakeUpHisMind(kKeeperPuntKick, man);
    At<uint8_t>(record_ + kRecordLowKick) = 1;
    Action() = kKeeperAfterCatchMove;
  }

  bool FacesHim(const Vec3& his, uint64_t body) {
    const Vec3& mine = At<Vec3>(body + kBodyPlace);
    float way_deg = 0;
    if (!(his.z == mine.z && his.x == mine.x)) {
      constexpr float kWholeTurn_rad = 6.2831854820251465f, kDegreesPerRadian = 57.2957763671875f;
      float way = Call<float>(s_, pes_fn_140A92D40, his.x - mine.x, his.z - mine.z);
      if (0.0f > way) way += kWholeTurn_rad;
      way_deg = way * kDegreesPerRadian;
    }
    return !(Call<float>(s_, pes_fn_140481B00, body + kMotionFacing, way_deg) > kFacingHim_deg);
  }

  const uint64_t turn_at_, part_, record_;
  const uint32_t me_, nth_;
};

// (his brain's part, his turn, a record of his) -> true: there is an answer
void Attack(PesState& s) {
  const uint64_t part = s.gpr[RCX], turn_at = s.gpr[RDX], record = s.gpr[R8];
  Side(s, At<Turn>(turn_at), turn_at, part, record).Act();
  s.gpr[RAX] = 1;
}

}  // namespace

PES_REPLACE_ANSWERS(142111DB0, Attack, 1, {s.gpr[RCX] + kPartAction, 4}, {s.gpr[RCX] + kPartNext, 4}, {s.gpr[R8] + kRecordLowKick, 2},
                    {s.gpr[R8] + kRecordReceiver, 4})
