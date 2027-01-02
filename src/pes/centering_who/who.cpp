// A man runs for a post only if nobody better placed has it. His own spot first (the one 0x140619000 gave, or the other post when a mate is nearer),
// ranked among the four already picked; if another of them has it, the other post, ranked again.
#include "who.hpp"

#include <cmath>

#include "numbers.hpp"

namespace pes::centering_who {
namespace {

constexpr int kTeam = 11;
constexpr uint32_t kMen = 22;
constexpr int kListed = 4;
constexpr int32_t kSecondStriker = 7, kCentreForward = 9;

float Sign(float v) { return 0.0f > v ? -1.0f : 1.0f; }

float Square(const Vec3& at, float x, float z) {
  const float dx = at.x - x, dz = at.z - z;
  return dz * dz + dx * dx;
}

class Choice {
 public:
  Choice(Match& match, const Field& field, int32_t side, uint32_t player, const uint32_t* listed, Marks& marks)
      : m_(match), f_(field), side_(side), player_(player), listed_(listed), marks_(marks) {}

  int32_t Run() {
    int32_t way = m_.WayOf(player_);
    const float goal_x = Sign(f_.ball_x) * f_.half_length;
    float post_z = Sign(f_.ball_z) * f_.goal_half_width;
    if (way == kFarPost) post_z = post_z * -1.0f;

    const bool already = m_.RunningInFor(player_, way);
    const Vec3 from = m_.Position(player_);
    float reach = std::sqrt(Square(from, goal_x, post_z));
    if (already) reach = reach + kOwnRunCounts_m;
    reach = reach * reach;
    const Vec3 mine = m_.Position(player_);

    // A mate nearer to my spot sends me to a post of my own: the near one if he is the further from the ball, else the far one.
    for (int k = 0; k < kTeam; ++k) {
      const uint32_t mate = uint32_t(side_ * kTeam + k);
      Vec3 his;
      if (!Nearer(mate, goal_x, post_z, reach, his)) continue;
      const float mates = std::fabs(his.z - f_.ball_z), my = std::fabs(mine.z - f_.ball_z);
      const bool shoulder = !(std::fabs(his.z - mine.z) > kShoulderToShoulder_m);
      int32_t other;
      if (way == kNearPost) {
        if (mates > my && !shoulder) continue;
        other = kFarPost;
      } else {
        if (my > mates && !shoulder) continue;
        other = kNearPost;
      }
      way = other;
      if (Taken(way)) return kNowhere;
      break;
    }
    if (way == kNowhere) return kNowhere;

    FirstRanking(way, goal_x, post_z);
    if (KeepsIt(way, post_z)) return way;
    return OtherPost(way);
  }

 private:
  // Whether that mate may go, is heading for the spot's line and is no further from the spot than `reach` (squared).
  bool Nearer(uint32_t mate, float x, float z, float reach, Vec3& at) {
    if (mate == player_ || mate >= kMen || !m_.OnPitch(mate) || !m_.MaySetOff(mate)) return false;
    if (std::fabs(m_.PlaceAheadZ(mate) - z) > kSameLine_m) return false;
    at = m_.Position(mate);
    return !(Square(at, x, z) > reach);
  }

  // Whether the spot the first mate drove me to is held too.
  bool Taken(int32_t way) {
    const float x = Sign(f_.ball_x) * f_.half_length;
    float z = Sign(f_.ball_z) * f_.goal_half_width;
    if (way == kFarPost) z = z * -1.0f;
    const float reach = Square(m_.Position(player_), x, z);
    for (int k = 0; k < kTeam; ++k) {
      Vec3 at;
      if (Nearer(uint32_t(side_ * kTeam + k), x, z, reach, at)) return true;
    }
    return false;
  }

  void Clear() {
    for (Ranked& r : marks_.men) r = Ranked{255, 0.0f};
    marks_.count = {0, 0};
    marks_.ranks.fill(10);
  }
  void Add(uint32_t man, float value) {
    const uint32_t list = man >= uint32_t(kTeam);
    marks_.men[marks_.count[list] + list * kTeam] = Ranked{man, value};
    ++marks_.count[list];
  }
  bool ForwardOutOfTheBox(uint32_t man) {
    if (f_.ball_deep) return false;
    const int32_t role = m_.Role(man);
    return role == kSecondStriker || role == kCentreForward;
  }

  void FirstRanking(int32_t way, float goal_x, float post_z) {
    Clear();
    for (int i = 0; i < kListed; ++i) {
      const uint32_t man = listed_[i];
      if (man >= kMen || m_.WayOf(man) != way) continue;
      const Vec3 at = m_.Position(man);
      float value = std::sqrt(Square(at, goal_x, post_z));
      if (m_.RunningInFor(man, way) && m_.RecordSaysSo(man)) value = value + kAlreadyRunning;
      if (ForwardOutOfTheBox(man)) value = value + kForwardOutOfTheBox;
      if (way == kFarPost) {
        const bool far_post_man = m_.FarPostMan(man);
        if (far_post_man) value = value + kFarPostMan;
        const bool positive = f_.ball_z > 0.0f;
        for (int k = 0; k < kTeam; ++k) {
          const uint32_t o = uint32_t(m_.AboutTheBall(positive, side_, k));
          if (o >= kMen || !m_.OnPitch(o)) continue;
          if (o == man) break;
          const Vec3 his = m_.Position(o);
          if (far_post_man && kOnTopOfHim2 > Square(his, at.x, at.z)) continue;
          if (std::fabs(his.z) > f_.half_width + kPastTheTouchline_m) continue;
          if (std::fabs(his.z - at.z) > kSameGroup_m) continue;
          if (std::fabs(at.z - f_.ball_z) > std::fabs(his.z - f_.ball_z)) continue;
          value = value + kBehindAMate;
          break;
        }
        if (Sign(f_.ball_z) != Sign(at.z) && std::fabs(at.z) > kOffTheMiddle_m) value = value + kGoodSide;
      } else if (way == kNearPost) {
        if (Sign(f_.ball_z) == Sign(at.z) || !(kAboutTheMiddle_m <= std::fabs(at.z))) value = value + kGoodSide;
      }
      Add(man, value);
    }
    m_.Sort(marks_);
  }

  // Whether the ranking leaves him the spot: he is first and the second is no match, or second and near enough to the first.
  bool KeepsIt(int32_t way, float post_z) {
    const int base = side_ < 2 ? side_ * kTeam : 0;
    const Ranked first = marks_.men[base], second = marks_.men[side_ < 2 ? base + 1 : 0];
    if (first.player == player_) {
      if (second.player >= kMen) return true;
      const float gap = std::fabs(second.value - first.value);
      if (gap > kCloseCall) return true;
      const Vec3 me = m_.Position(player_), him = m_.Position(second.player);
      if (std::fabs(post_z - him.z) > std::fabs(post_z - me.z)) return true;
      if (!(kNotEvenClose >= gap) || way != kNearPost) return false;  // a gap that is no number: not close, as PES
      // The near post is still his if he is wide of it on the far side, or nearer the ball than the second.
      if (!(kWideOfTheGoal_m > std::fabs(me.z)) && Sign(me.z) == Sign(f_.ball_z)) return false;
      return std::fabs(him.z - f_.ball_z) > std::fabs(me.z - f_.ball_z);
    }
    if (second.player != player_) return false;
    if (first.player >= kMen) return true;
    const float gap = std::fabs(second.value - first.value);
    const Vec3 me = m_.Position(player_), him = m_.Position(first.player);
    if (kNotEvenClose >= gap && way == kNearPost &&
        (kWideOfTheGoal_m > std::fabs(him.z) || Sign(him.z) != Sign(f_.ball_z)) &&
        std::fabs(me.z - f_.ball_z) > std::fabs(him.z - f_.ball_z))
      return false;
    if (!(kCloseCall >= gap)) return false;
    return std::fabs(post_z - him.z) >= std::fabs(post_z - me.z);
  }

  int32_t OtherPost(int32_t way) {
    const float limit = f_.half_width + kPastTheTouchline_m;
    if (std::fabs(m_.Position(player_).z) > limit) return kNowhere;
    const int32_t other = way == kNearPost ? kFarPost : kNearPost;
    const float goal_x = Sign(f_.ball_x) * f_.half_length;
    // Measured to the corner (goal line, touchline), not to the post: PES's own.
    float corner_z = Sign(f_.ball_z) * f_.half_width;
    if (way == kNearPost) corner_z = corner_z * -1.0f;

    Clear();
    for (int i = 0; i < kListed; ++i) {
      const uint32_t man = listed_[i];
      if (man >= kMen || m_.WayOf(man) != other) continue;
      const Vec3 at = m_.Position(man);
      float value = std::sqrt(Square(at, goal_x, corner_z));
      if (m_.RunningInFor(man, other)) value = value + kAlreadyRunningOther;
      if (ForwardOutOfTheBox(man)) value = value + kForwardOutOfTheBox;
      if (other == kFarPost) {
        const bool far_post_man = m_.FarPostMan(man);
        if (far_post_man) value = value + kFarPostManOther;
        const bool positive = f_.ball_z > 0.0f;
        for (int k = 0; k < kTeam; ++k) {
          const uint32_t o = uint32_t(m_.AboutTheBall(positive, side_, k));
          if (o >= kMen || !m_.OnPitch(o)) continue;
          if (o == man) break;
          const Vec3 his = m_.Position(o);
          if (far_post_man && kOnTopOfHim2 > Square(his, at.x, at.z)) continue;
          if (std::fabs(his.z) > limit) continue;
          if (std::fabs(his.z - at.z) > kSameGroup_m) continue;
          if (!(std::fabs(at.z) <= std::fabs(his.z)) && Sign(at.z) != Sign(f_.ball_z)) continue;
          value = value + kBehindAMate;
          break;
        }
        // The ball's x, where the first ranking takes its z: PES's own.
        if (Sign(f_.ball_x) != Sign(at.z) && std::fabs(at.z) > kOffTheMiddle_m) value = value + kGoodSideOther;
      } else {
        if (Sign(f_.ball_x) == Sign(at.z) || !(kAboutTheMiddle_m <= std::fabs(at.z))) value = value + kGoodSideOther;
      }
      Add(man, value);
    }
    m_.Sort(marks_);
    return marks_.men[side_ < 2 ? side_ * kTeam : 0].player == player_ ? other : kNowhere;
  }

  Match& m_;
  const Field& f_;
  const int32_t side_;
  const uint32_t player_;
  const uint32_t* listed_;
  Marks& marks_;
};

}  // namespace

int32_t WhichSpot(Match& match, const Field& field, int32_t side, uint32_t player, const uint32_t* listed, Marks& marks) {
  return Choice(match, field, side, player, listed, marks).Run();
}

}  // namespace pes::centering_who
