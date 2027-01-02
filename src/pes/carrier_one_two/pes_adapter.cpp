// The one-two, written by hand: whether the man on the ball can run on after his pass (0x142128C10), and whether a mate can give it back (0x142124950).
#include <algorithm>

#include "../carrier_man.hpp"
#include "../pes_replace.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                                         \
  X(140A489F0) X(140A58320) X(140A40BD0) X(140587E70) X(140A3E190) X(140A62EA0) X(140481B00) X(14063CD90) X(1404C8EA0) X(140439FE0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using namespace pes::carrier_one_two;
using pes::At;
using pes::Call;

enum { RAX = 0, RCX = 1, RDX = 2 };
constexpr int kAttackInTheMiddle = 2, kAttackAtTheFront[] = {3, 4};

class OneTwo : Man {
 public:
  OneTwo(PesState& s, const Thought& t) : Man(s, t), stage_(At<int32_t>(t.attack + 0x08)) {}

  bool CanRunOn() {
    const auto& n = n_.runner;
    const Vec3& at = Place(Me());
    constexpr uint64_t kOwnLine = 0x3C, kOfASide = 0x14;  // INF: how far up the team's own men stand
    if (At<float>(analysis_ + kOwnLine + kOfASide * uint64_t(he_.side)) * he_.forward > he_.forward * at.x) return false;
    if (he_.forward * at.x > FieldAt(kFieldBoxLine) + n.beyond_box_line) return false;
    const uint64_t team = Team(he_.side);
    if (Level(team) < n.team_level || (!IsAtTheFront() && Position(team) < n.position)) return false;
    if (Call<float>(s_, pes_fn_140587E70, analysis_, Way(), Me()) < n.from_own_goal_squared) return false;
    if (goal_.IsClose() || HasItFromARunner() || Runners(team) >= RunnersAllowed(team)) return false;
    constexpr int kNone = 0, kNotThis = 4, kLast = 6;  // INF: what he makes of the defence before him
    if (plans_.unknown_C4 <= kNone || plans_.unknown_C4 == kNotThis || plans_.unknown_C4 > kLast) return false;
    const uint64_t gifted = Call<uint64_t>(s_, pes_fn_140A489F0, Main(), Me());
    if (!(n.fast > Kmh(Me())) && Call<int>(s_, pes_fn_140A58320, gifted) > n.marks && Off(plans_.course, RunsTo(Me())) > n.turned) return false;
    if (!IsSomeoneAhead(at)) return false;
    const float beyond = BeyondTheDefence(at);
    return !(beyond >= 0) && !(-n.before_the_defence > beyond);  // PES's sides for a NaN
  }

  bool CanGiveItBack(uint32_t mate) {
    const auto& n = n_.mate;
    if (!IsPlayer(mate) || mate == Me()) return false;
    const PassTo& pass = passes_.to_feet[mate % kTeamSize];
    if (passes_.mate[mate % kTeamSize] != kCanGetIt || !IsOnThePitch(mate) || Action(mate) == kOneTwoRun) return false;
    const bool is_near = pass.distance < n.near && pass.from_his_facing < n.near_turned;
    if (pass.difficulty > (is_near ? n.difficulty_near : n.difficulty)) return false;
    if (!IsBesideHimAtTheFront(mate) && Off(senses_.facing, Bearing(Me(), mate)) > (Kmh(Me()) > n.runs ? n.turned_in_a_run : n.turned)) return false;
    // A NaN distance, or a NaN turn from where he looks, is out.
    const float reach = Reach(pass);
    if (!(pass.distance >= (n.nearest < reach ? n.nearest : reach)) || !(std::max(reach, n.nearest) >= pass.distance)) return false;
    if (Off(At<float>(Motion(mate) + kMotionFacing), Bearing(mate, Me())) >= n.back_to_the_ball) return false;
    return !(n.beside_the_attack >= Off(he_.heading, Bearing(Me(), mate))) && pass.openness >= n.openness;
  }

 private:
  static constexpr const Numbers& n_ = kPes;

  float Off(const float& direction, float bearing) { return Call<float>(s_, pes_fn_140481B00, AddressOf(direction), bearing); }
  float Bearing(uint32_t from, uint32_t to) { return Call<float>(s_, pes_fn_140439FE0, analysis_, from, to); }
  bool IsAtTheFront() const { return stage_ == kAttackAtTheFront[0] || stage_ == kAttackAtTheFront[1]; }

  int Level(uint64_t team) {  // PES keeps it in hundreds
    int32_t level;
    Call(s_, pes_fn_140A40BD0, team, AddressOf(level));
    return level / 100;
  }
  int Position(uint64_t team) const {
    constexpr uint64_t kPositions = 0x4C00;  // 0 goalkeeper, 1 and 2 defence, 3 defensive midfield, 4 to 6 midfield, 7 to 9 attack
    return At<int32_t>(team + kPositions + sizeof(int32_t) * Nth(Me()));
  }

  // The ball is still coming from a mate who has started such a run himself.
  bool HasItFromARunner() {
    constexpr int kAPass = 1;
    if (senses_.has_the_ball) return false;
    const uint64_t event = Call<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(teams_ + kTeamsBallEvents), 0);
    if (At<int32_t>(event) != kAPass || At<int32_t>(event + 4) != he_.side) return false;
    const uint32_t from = Call<uint32_t>(s_, pes_fn_140A62EA0, teams_, At<uint64_t>(event + 4));
    return IsPlayer(from) && Action(from) == kOneTwoRun;
  }

  int Runners(uint64_t team) const {
    constexpr uint64_t kGivenActions = 0xA2A0;
    int runners = 0;
    for (int nth = 0; nth < kTeamSize; ++nth)
      runners += uint32_t(he_.side * kTeamSize + nth) != Me() && At<int32_t>(team + kGivenActions + sizeof(int32_t) * nth) == kOneTwoRun;
    return runners;
  }
  int RunnersAllowed(uint64_t team) {
    const auto& n = n_.runner;
    constexpr uint64_t kAttackLevel = 0xB8A4;
    const int level = Level(team);
    int runs = 0;
    for (int i = 0; i < 3; ++i)
      if (level == n.runs_at_level[i]) runs = n.runs[i];
    if (At<int32_t>(team + kAttackLevel) >= n.attack_level || stage_ == kAttackInTheMiddle || stage_ == kAttackAtTheFront[0]) ++runs;
    return std::min(runs, n.most_runs);
  }

  bool IsSomeoneAhead(const Vec3& at) {
    const auto& n = n_.runner.ahead;
    constexpr uint32_t kNobodyLeftOut = 0xFFFFFFFF;
    const struct {
      Vec3 from;
      float direction, length, angle, width;
    } lane = {at, plans_.course, n.length, n.angle, n.width};
    Found found;
    Call(s_, pes_fn_14063CD90, AddressOf(found), teams_, he_.player, Others(), AddressOf(lane), 0, 0, 0, kNobodyLeftOut);
    return found.count != 0;
  }

  bool IsOnThePitch(uint32_t mate) {
    struct alignas(16) {
      uint8_t unknown_00[0x34];
      int32_t is_there;  // INF
      uint8_t unknown_38[0x28];
    } player;
    Call(s_, pes_fn_14063C560, AddressOf(player), teams_, mate);
    return player.is_there != 0;
  }
  bool IsBesideHimAtTheFront(uint32_t mate) {
    constexpr int kShort = 1;
    return !senses_.has_the_ball && IsAtTheFront() && he_.build_up == kShort && Call<float>(s_, pes_fn_1404C8EA0, analysis_, he_.player, mate) < n_.mate.at_the_front_squared;
  }
  // How far away he may be, before the least it counts as.
  static float Reach(const PassTo& pass) {
    const auto& n = n_.mate;
    const float turned = pass.from_his_facing, part = turned <= n.from ? 1.0f : turned >= n.to ? 0.0f : (turned - n.to) / -n.fall;
    return (pass.from_attack < n.forward ? n.farthest_forward : n.farthest) + part * n.adds;
  }

  int stage_;
};

// (what he knows)
void CanRunOn(PesState& s) { s.gpr[RAX] = OneTwo(s, At<Thought>(s.gpr[RCX])).CanRunOn(); }
// (what he knows, the mate)
void CanGiveItBack(PesState& s) {
  const uint32_t mate = uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = OneTwo(s, At<Thought>(s.gpr[RCX])).CanGiveItBack(mate);
}

}  // namespace

PES_REPLACE_ANSWERS(142128C10, CanRunOn, 1)
PES_REPLACE_ANSWERS(142124950, CanGiveItBack, 1)
