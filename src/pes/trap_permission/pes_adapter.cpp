// Where PES asks whether a man may take the ball: reads what permission.hpp asks for out of PES's match. Everything here knows PES's calling
// convention and addresses; nothing else in this directory does.
#include <cstdlib>

#include "../pes_math.hpp"
#include "../pes_replace.hpp"
#include "../touch_memory.hpp"
#include "../trap_memory.hpp"
#include "permission.hpp"

// PES's functions these call.
#define PES_FUNCTIONS(X)                                                                                                                   \
  X(141E5D4C0) /* (registry, number) -> the constants of that number */ X(14124DAD0) /* (info) -> his abilities */                          \
  X(140A627E0) /* (teams, how far back) -> who touched the ball */ X(140A3E150) /* (events, list, how far back) -> the entry */             \
  X(140A6C6D0) /* (motion, out, slowest) -> his way */ X(140A6C990) /* (motion, out, slowest) -> his way, none if he hardly moves */        \
  X(1406B3D60) /* (body, action, which) -> the tick its motion touches the ball */ X(141E532E0) /* -> ticks a second */                    \
  X(140A7A7B0) /* (keepers, teams, side, ticks ahead) -> he comes, and the ball is in a penalty area then */
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::trap_permission;
using pes::At;
using pes::Call;
namespace touch = pes::touch;

enum { RAX = 0, RCX = 1, RDX = 2, R8 = 8, R9 = 9 };

// What PES gives him to think with.
struct Thinks {
  uint32_t unknown_00;
  int32_t player;
  uint8_t unknown_08[0x20];
  const uint8_t* order_from_outside;
  uint64_t constants, teams;
  uint64_t body;
  uint8_t unknown_48;
};
static_assert(offsetof(Thinks, order_from_outside) == 0x28 && offsetof(Thinks, body) == 0x40 && offsetof(Thinks, unknown_48) == 0x48);

constexpr int kTackleConstants = 0x3C, kTrapConstants = 0x3E;
constexpr uint64_t kTackleFreeMoveMode = 0x84;
constexpr uint64_t kAnalysisKeepers = 0x251F8;
constexpr uint64_t kTeamUnknown6E7 = 0x6E7;
constexpr uint64_t kInfoWants = 0x20;
constexpr uint64_t kAbilityBallWinning = 0x1E;
constexpr uint64_t kFieldHalfLength = 0x00, kFieldHalfGoal = 0x08, kFieldBoxLine = 0x18, kFieldBoxHalfWidth = 0x1C;
constexpr uint64_t kPadBytes = 0x74, kPadUnknown0D = 0x0D, kPadPlayer = 0x20;
constexpr int kPads = 24;
constexpr uint64_t kTouchTick = 0x08;
constexpr float kSlowest = 0.6944444f;  // metres a second: a slower man goes where he looks

class Asked {
 public:
  Asked(PesState& s, const Thinks& he, int ticks_to_touch)
      : s_(s), he_(he), analysis_(At<uint64_t>(he.teams + touch::kTeamsAnalysis)), ball_(touch::TheBall()), ticks_(Call<float>(s, pes_fn_141E532D0)), ticks_to_touch_(ticks_to_touch) {}

  // Everything but the duel.
  Moment MomentOfIt() {
    const auto me = uint32_t(he_.player);
    const auto &soonest = At<touch::Ranking>(analysis_ + touch::kAnalysisSoonest), &nearest = At<touch::Ranking>(analysis_ + touch::kAnalysisNearest);
    const int side = touch::SideOf(me);
    const uint64_t team = touch::TeamOf(s_, side), field = At<uint64_t>(touch::Main() + touch::kMainField);
    Moment m = Beginning();
    for (int player = 0; player < kPlayers; ++player) m.men[player].wants = At<int32_t>(touch::InfoOf(s_, uint32_t(player)) + kInfoWants);
    m.last = EventOf(0);
    if (m.last.is_13) m.before_last = EventOf(1);
    m.his_ticks = soonest.Of(me), m.his_squared_distance = nearest.Of(me);
    m.is_steered = IsSteered(me);
    m.unknown_48 = he_.unknown_48 != 0;
    if (he_.order_from_outside) m.order_from_outside = *he_.order_from_outside;
    m.is_in_play = At<int32_t>(touch::Match() + touch::kMatchPlay) == touch::kGoesOn;
    for (int of : {0, 1}) m.sent_for_it[of] = PlayerOrNone(At<uint32_t>(touch::TeamOf(s_, of) + touch::kTeamManForTheBall));
    m.pitch = {.goal_x = float(At<int8_t>(team + touch::kTeamForward)) * At<float>(field + kFieldHalfLength),
               .half_goal = At<float>(field + kFieldHalfGoal),
               .box_line = At<float>(field + kFieldBoxLine),
               .box_half_width = At<float>(field + kFieldBoxHalfWidth)};
    m.keeper = {.ball_is_his_soon = Call<bool>(s_, pes_fn_140A7A7B0, analysis_ + kAnalysisKeepers, he_.teams, side, int(Call<uint32_t>(s_, pes_fn_141E532E0) / 3)),
                .may_not_be_disturbed = At<uint8_t>(team + kTeamUnknown6E7) != 0,
                .ball_when_he_gets_there = ball_.In(int(m.his_ticks))};
    return m;
  }

  // What the duel needs of everybody, and no more.
  Moment Beginning() {
    Moment m{.he = he_.player, .ticks_per_second = ticks_, .ticks_to_touch = ticks_to_touch_};
    for (int player = 0; player < kPlayers; ++player) m.men[player] = ManOf(uint32_t(player));
    const auto root = [](float squared) { return std::sqrt(squared); };
    const Vec3& v = ball_.moves;
    m.ball = {.now = ball_.In(0),
              .next = ball_.In(1),
              .soon = ball_.In(int(int64_t(ticks_ * kPes.soon_s + 0.5f))),
              .at_a_quarter = ball_.In(ticks_to_touch_ * kPes.feet.ahead_percent / 100),
              .at_touch = ball_.In(ticks_to_touch_),
              .as_the_teams_see_it = At<Vec3>(analysis_ + touch::kAnalysisBall),
              .heading = ball_.heading,
              .speed = pes::Length(v),
              .speed_on_the_ground = root(v.z * v.z + v.x * v.x),
              .height_18 = ball_.unknown_0018,
              .rises = ball_.In(1).y - ball_.In(0).y};
    m.way = WayOf(touch::MotionOf(s_, uint32_t(he_.player)));
    return m;
  }

  bool IsOutOfIt() {
    const auto me = uint32_t(he_.player);
    return pes::trap_permission::IsOutOfIt(At<touch::Ranking>(analysis_ + touch::kAnalysisSoonest).place[me], At<touch::Ranking>(analysis_ + touch::kAnalysisNearest).place[me],
                                           touch::DoingOf(s_, me).action);
  }

  void AddTheLooseBall(Moment& m) {
    m.man_before = PlayerOrNone(Call<uint32_t>(s_, pes_fn_140A627E0, he_.teams, 1));
    const uint64_t touch_before = Call<uint64_t>(s_, pes_fn_140A3E150, At<uint64_t>(he_.teams + touch::kTeamsEvents), 1, 1);
    m.ticks_since_his_touch = int(Now() - At<uint32_t>(touch_before + kTouchTick));
    m.ball_winning = At<uint8_t>(Call<uint64_t>(s_, pes_fn_14124DAD0, touch::InfoOf(s_, uint32_t(he_.player))) + kAbilityBallWinning);
  }

  void AddTheDuel(Moment& m, uint32_t opponent) {
    constexpr int8_t kUnknown1 = 1, kUnknown4 = 4, kUnknown5 = 5;
    constexpr int kModeOn = 1;
    const auto &motion = touch::MotionOf(s_, opponent);
    const auto &his = touch::DoingOf(s_, opponent), &mine = touch::DoingOf(s_, uint32_t(he_.player));
    Vec3 pace;
    Call(s_, pes_fn_140A6C990, touch::AddressOf(motion), touch::AddressOf(pace), kSlowest / ticks_);
    m.man_on_the_ball = int(opponent);
    m.duel = {.opponents_contact = his.contact_frame,
              .opponents_frame = his.frame,
              .his_contact = Call<uint16_t>(s_, pes_fn_1406B3D60, he_.body, int(kFirstTouch), 0),
              .opponent_holds_still = pes::Length(pace) == 0 && !motion.unknown_004 && his.unknown_40 == kUnknown1,
              .opponent_shoots_in_a_special_way = his.action == kShoots && his.unknown_3C == kUnknown4,
              .opponent_feints_unstoppably = IsUnstoppableFeint(his.unknown_34),
              .opponents_plan_is_5 = his.unknown_40 == kUnknown5,
              .his_plan_is_1_or_5 = mine.unknown_40 == kUnknown1 || mine.unknown_40 == kUnknown5,
              .opponents_way = WayOf(motion),
              .bearing_to_him = At<float>(analysis_ + touch::kAnalysisBearings +
                                          (int32_t(he_.player) < 22 ? touch::kBearingsBytes * uint64_t(int64_t(int32_t(he_.player))) : 0) + sizeof(float) * opponent),
              .a_standing_ball_is_free = At<int32_t>(ConstantsOf(kTackleConstants) + kTackleFreeMoveMode) == kModeOn};
  }

  Tuning TuningOfPes() {
    const auto& c = At<const pes::trap::Constants>(ConstantsOf(kTrapConstants));
    return {.wait_s = {.mates = c.wait_s.mates, .theirs = c.wait_s.theirs, .theirs_at_the_feet = c.wait_s.theirs_at_the_feet, .shot = c.wait_s.shot, .fast_shot = c.wait_s.fast_shot},
            .feet = {.use = c.at_their_feet.use != 0, .ball_height = c.at_their_feet.ball_height, .reach = c.at_their_feet.reach, .ball_rises_kmh = c.at_their_feet.ball_rises_kmh}};
  }

 private:
  static bool IsUnstoppableFeint(uint16_t kind) { return kind == 0x49 || kind == 0x4A || kind == 0x4D || kind == 0x4E; }  // INF: PES's numbers of feints

  static std::optional<int> PlayerOrNone(uint32_t player) { return touch::IsPlayer(player) ? std::optional(int(player)) : std::nullopt; }
  static uint32_t Now() { return At<uint32_t>(touch::Match() + touch::kMatchTick); }

  Man ManOf(uint32_t player) {
    const auto& motion = touch::MotionOf(s_, player);
    const auto& doing = touch::DoingOf(s_, player);
    return {.at = motion.at,
            .moves = motion.moves,
            .facing = motion.facing,
            .action = doing.action,
            .touch_is_done = doing.TouchIsDone(),
            .kick_is_done = doing.KickIsDone(),
            .to_contact = int(doing.contact_frame) - int(doing.frame),
            .order = motion.order,
            // A man from 22 on (signed) has man 0's list, as PES.
            .squared_from_him = At<touch::Ranking>(analysis_ + touch::kAnalysisDistances +
                                                   (int32_t(he_.player) < 22 ? touch::kDistancesBytes * uint64_t(int64_t(int32_t(he_.player))) : 0))
                                    .Of(player)};
  }

  Event EventOf(int how_far_back) {
    const touch::Event& event = touch::EventBack(s_, he_.teams, how_far_back);
    const uint32_t player = touch::PlayerOf(s_, he_.teams, event);
    return {.is_pass = event.IsPass(),
            .is_shot = event.kind == touch::Event::kShot,
            .is_pass_3 = event.kind == touch::Event::kPass3,
            .is_13 = event.kind == touch::Event::kKind13,
            .player = int(player),
            .side = touch::SideOf(player),
            .ticks_ago = int(Now() - event.tick)};
  }

  Vec3 WayOf(const touch::Motion& motion) {
    Vec3 way;
    Call(s_, pes_fn_140A6C6D0, touch::AddressOf(motion), touch::AddressOf(way), kSlowest / ticks_);
    return way;
  }

  // PES looks for the first pad with his number.
  static bool IsSteered(uint32_t player) {
    const uint64_t pads = At<uint64_t>(touch::Main() + touch::kMainPads);
    for (int pad = 0; pad < kPads; ++pad)
      if (At<uint32_t>(pads + kPadBytes * uint64_t(pad) + kPadPlayer) == player) return At<uint8_t>(pads + kPadBytes * uint64_t(pad) + kPadUnknown0D) == 0;
    return false;
  }

  uint64_t ConstantsOf(int number) { return Call<uint64_t>(s_, pes_fn_141E5D4C0, he_.constants, number); }

  PesState& s_;
  const Thinks& he_;
  const uint64_t analysis_;
  const touch::Ball& ball_;
  const float ticks_;
  const int ticks_to_touch_;
};

// (what he thinks with, unused, the man on the ball, ticks until his motion touches the ball) -> he may
void MayHeTakeTheBall(PesState& s) {
  const Thinks& he = At<Thinks>(s.gpr[RCX]);
  const uint32_t man_on_the_ball = At<uint32_t>(s.gpr[R8]);
  Asked asked(s, he, int(s.gpr[R9]));
  if (asked.IsOutOfIt()) {
    s.gpr[RAX] = false;
    return;
  }
  Moment moment = asked.MomentOfIt();
  if (man_on_the_ball == uint32_t(he.player)) moment.man_on_the_ball = he.player;
  else if (touch::IsPlayer(man_on_the_ball)) asked.AddTheDuel(moment, man_on_the_ball);
  else asked.AddTheLooseBall(moment);
  const bool may = MayTakeTheBall(moment, asked.TuningOfPes());
  s.gpr[RAX] = may;
}

// (what he thinks with, the man on the ball, ticks until his motion touches the ball) -> he may
void MayHeTakeItOffHisFeet(PesState& s) {
  const Thinks& he = At<Thinks>(s.gpr[RCX]);
  const uint32_t opponent = At<uint32_t>(s.gpr[RDX]);
  Asked asked(s, he, int(s.gpr[R8]));
  Moment moment = asked.Beginning();
  asked.AddTheDuel(moment, opponent);
  const bool may = MayTakeItOffHisFeet(moment, asked.TuningOfPes());
  s.gpr[RAX] = may;
}

}  // namespace

PES_REPLACE_ANSWERS(1409FA720, MayHeTakeTheBall, 1)
PES_REPLACE_ANSWERS(1409F9600, MayHeTakeItOffHisFeet, 1)
