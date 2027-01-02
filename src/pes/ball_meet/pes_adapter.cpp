// Between PES's match and rules.hpp: 0x140677700, asked by 0x14092ED30: where, and in how many frames, the man can meet the ball.
#include <cmath>
#include <cstdint>

#include "../pes_replace.hpp"
#include "../team_shape.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140A3E190) X(140A6CF30) X(140678F10) X(140A4EB80) X(140A756F0) X(141E532D0) X(140A57710) X(140A57800) X(140676F40) X(140677580) X(140A8F7C0)     \
  X(140A3E900) X(140A62EA0) X(140A62850) X(140A4D350) X(140A6CF70) X(140A48A10) X(140A489F0) X(14124DAD0) X(140439E50) X(140A76240) X(140A57450)     \
  X(140679170) X(140676B50) X(1406785F0) X(140678990) X(1406792A0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::shape::AddressOf;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::Main;
using pes::shape::Vec3;
using namespace pes::ball_meet;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

// The object that says who is asked about (the third argument).
constexpr uint64_t kAboutMan = 0x0, kAboutBody = 0x8, kAboutTeamOfSide = 0x18, kAboutLimits = 0x38, kAboutUnknown40 = 0x40, kAboutUnknown48 = 0x48,
                   kAboutTeams = 0x50, kAboutBall = 0x58, kAboutPlayer = 0x60, kAboutKind = 0x68, kAboutLeast = 0x78;
constexpr uint64_t kTeamRemembered = 0x6A4, kTeamUnknown78 = 0x78, kTeamSwitch = 0x255, kTeamMarks = 0xA2A0;
constexpr uint64_t kBodyPlace = 0x55C, kAction = 0x5D0, kBallAim = 0x27AC, kBallHeight = 0x27B0, kMainBall = 0x40, kMainPitch = 0x2AA8,
                   kOnPitch = 0x1748;

class Meet {
 public:
  Meet(PesState& s, uint64_t ai, uint64_t about, uint64_t result, uint64_t w)
      : s_(s), ai_(ai), about_(about), result_(result), w_(w), player_(At<uint32_t>(about + kAboutPlayer)) {}

  void Find(Vec3& out);

 private:
  template <typename Result = void, typename... A>
  Result Ask(void (*f)(PesState&), A... a) {
    return CallFromPesFrame<Result>(s_, f, a...);
  }
  float Rate() { return Ask<float>(pes_fn_141E532D0); }  // logic frames a second
  uint32_t Tenth() { return uint32_t(int64_t(Rate() * kNumbers.sooner_s + 0.5f)); }
  uint64_t BallAt(uint64_t ball, uint32_t frame) { return Ask<uint64_t>(pes_fn_140A6CF70, ball, frame); }
  float Height(uint64_t body, int32_t& kind) { return Ask<float>(pes_fn_140A4EB80, body, AddressOf(kind)); }

  PesState& s_;
  const uint64_t ai_, about_, result_, w_;
  const uint32_t player_;
};

void Meet::Find(Vec3& out) {
  const int side = int32_t(player_) >= kTeamSize && int32_t(player_) < kPlayers ? 1 : 0;
  const int other = int32_t(player_) >= kTeamSize ? (int32_t(player_) >= kPlayers ? 1 : 0) : 1;
  const uint64_t limits = At<uint64_t>(about_ + kAboutLimits), body = At<uint64_t>(about_ + kAboutBody), man = At<uint64_t>(about_ + kAboutMan);
  const uint64_t unknown48 = At<uint64_t>(about_ + kAboutUnknown48), ball = At<uint64_t>(about_ + kAboutBall);
  const uint64_t unknown40 = At<uint64_t>(about_ + kAboutUnknown40), teams = At<uint64_t>(about_ + kAboutTeams);
  const uint64_t team = At<uint64_t>(about_ + kAboutTeamOfSide + 8 * side);

  const uint64_t state = Ask<uint64_t>(pes_fn_140A3E190, unknown48, 0u);
  Vec3 found = At<const Vec3>(Ask<uint64_t>(pes_fn_140A6CF30, ball, 0u));
  const uint32_t first_code = Ask<uint32_t>(pes_fn_140678F10, about_);
  uint32_t code = first_code;
  int32_t word = 0;  // handed to several of PES's, and kept in the result
  const float low_reach = Height(body, word) + kNumbers.reach_over_m;
  const uint32_t asked_kind = At<uint32_t>(about_ + kAboutKind);
  int32_t kind = asked_kind ? int32_t(asked_kind) : 4;
  const float run = Ask<float>(pes_fn_140A756F0, 1u, uint32_t(kind));
  const float step = 100.0f / (Rate() * run);  // m a frame
  float aim = At<float>(Ask<uint64_t>(pes_fn_140A57710, ball));
  float speed = 0.0f, d2 = 0.0f;
  Vec3 aimed = At<const Vec3>(body + (At<uint32_t>(about_ + kAboutKind) == 4 ? 5140 : 5152));
  int32_t k2 = At<int32_t>(unknown40 + 0x26010);
  const uint32_t k2_before = uint32_t(k2);
  Vec3 start_place = At<const Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball));
  uint8_t spare = 0, byte_of_result = 0;
  word = 0;
  const uint8_t straight = Ask<uint8_t>(pes_fn_140676F40, ai_, about_, AddressOf(k2), AddressOf(aim), AddressOf(start_place), AddressOf(speed),
                                        AddressOf(spare), AddressOf(byte_of_result), AddressOf(word));
  if (!straight && Ask<bool>(pes_fn_140677580, about_, result_)) {
    out = At<const Vec3>(result_ + 0x10);
    return;
  }

  const uint32_t number = player_ <= 21 ? player_ % kTeamSize : 0;
  int start = Start(At<int32_t>(team + kTeamRemembered + 4 * number));
  Vec3 hit{};
  uint32_t count = 0;
  Vec3 pos = At<const Vec3>(Ask<uint64_t>(pes_fn_140A57800, ball));
  Vec3 direction{};
  if (straight) Ask(pes_fn_140A8F7C0, AddressOf(direction), AddressOf(aim), 1.0f);

  // Is the ball played to him?
  int32_t named = 255;
  uint8_t to_him = 0;
  if (k2_before > 21) {
    const uint32_t what = At<uint32_t>(Ask<uint64_t>(pes_fn_140A3E190, unknown48, 0u));
    if (what - 1 <= 2 || what == 16) {
      uint64_t room = 0;
      const uint64_t q = Ask<uint64_t>(pes_fn_140A3E900, unknown48, AddressOf(room));
      named = Ask<int32_t>(pes_fn_140A62EA0, ai_, At<uint64_t>(q));
      if (named == int32_t(player_)) to_him = 1;
    }
  }

  uint8_t wanted = 0, not_named = 1;
  if (At<uint32_t>(team + kTeamUnknown78) == player_ || At<uint32_t>(team + kTeamMarks + 4 * number) == 58) {
    wanted = 1;
  } else if (Ask<uint32_t>(pes_fn_140A62850, ai_, uint32_t(named)) == player_) {
    not_named = 0;
    wanted = 1;
  } else if (to_him) {
    wanted = 1;
    aimed = At<const Vec3>(ball + kBallAim);
    const uint32_t frame = Ask<uint32_t>(pes_fn_140A4D350, ball, AddressOf(aimed));
    aimed = At<const Vec3>(BallAt(ball, frame));
  } else {
    const uint32_t action = At<uint32_t>(man + kAction);
    wanted = action - 0x33 <= 1 || action == 62;
  }

  const int least = At<int32_t>(about_ + kAboutLeast);
  int frame = start < least ? least : start;
  float bearing = 0.0f;
  uint8_t turned = 1;  // stays on while the ball still goes against the aim
  uint8_t race = 0;    // with the team's switch: the opponents are timed too
  if (At<uint8_t>(team + kTeamSwitch))
    race = At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A10, Main(), player_) + kAction) == 5 || to_him;

  int32_t theirs = 1000000;
  if (race) {
    int32_t quickest = 100000;
    bool stopped = false;
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t idx = uint32_t(other * kTeamSize + k);
      if (idx > 21 || !At<uint8_t>(teams + uint64_t(other) * kTeamSize + k + kOnPitch)) continue;
      theirs = At<int32_t>(Ask<uint64_t>(pes_fn_140A489F0, Main(), idx) + 0x1438);
      if (quickest > theirs) quickest = theirs;
      if (At<uint32_t>(Ask<uint64_t>(pes_fn_140A48A10, Main(), idx) + kAction) == 5) {
        stopped = true;
        break;
      }
    }
    if (!stopped) theirs = quickest;
  }

  const uint64_t ratings = Ask<uint64_t>(pes_fn_14124DAD0, Ask<uint64_t>(pes_fn_140A489F0, Main(), player_));
  float best_y = -1.0f, best_x = 0.0f, best_z = 0.0f;
  int met = -1, best_frame = -1;
  int32_t best_lead = -10000;
  uint8_t best_flag = 0, done = 0, reached = 0;
  float head = float(At<uint8_t>(ratings + 0x31)) * kNumbers.head_per_rating;
  head += kNumbers.head_least_m;
  int32_t high = kNumbers.high_kind;
  const float high_reach = Height(body, high);
  bool gone = false;

  for (; frame < kNumbers.search_to; ++frame) {
    if (straight) {
      const float vx = direction.x * speed, vy = direction.y * speed, vz = direction.z * speed;
      speed *= kNumbers.rolling_decay;
      const float t = float(frame);
      pos = {start_place.x + vx * t, start_place.y + vy * t, start_place.z + vz * t};
    } else {
      pos = At<const Vec3>(BallAt(ball, uint32_t(frame)));
    }
    if (At<uint32_t>(state + 0x1C) != 2 &&
        (std::fabs(pos.x) > At<float>(limits) || std::fabs(pos.z) > At<float>(limits + 4) + kNumbers.pitch_beyond_m)) {
      gone = true;
      break;
    }
    float room = 0;
    bearing = At<float>(Ask<uint64_t>(pes_fn_140439E50, AddressOf(room), man + kBodyPlace, AddressOf(pos)));
    if (pos.y > head) continue;
    const float dx = At<float>(man + kBodyPlace) - pos.x, dz = At<float>(man + kBodyPlace + 8) - pos.z;
    const float away2 = dz * dz + dx * dx;
    d2 = away2;
    if (!WithinRun(away2, frame, step)) continue;

    // The further tests, which a man right at the ball or a frame or two ahead is spared.
    bool ask = frame > 1;
    if (ask) {
      const Vec3 there = At<const Vec3>(Ask<uint64_t>(pes_fn_140A76240, man));
      const float tx = pos.x - there.x, tz = pos.z - there.z;
      ask = !(kNumbers.at_the_spot_m2 > tz * tz + tx * tx);
    }
    if (ask && frame > 0 && wanted) {
      const float down = -(kNumbers.falling / (Rate() * 3600.0f));
      Vec3 a{}, b{};
      const uint64_t before = Ask<uint64_t>(pes_fn_140A57450, ball, AddressOf(a), uint32_t(frame - 1));
      if (!(down <= At<float>(before + 4) || std::isunordered(down, At<float>(before + 4)))) {
        const uint64_t now = Ask<uint64_t>(pes_fn_140A57450, ball, AddressOf(b), uint32_t(frame));
        if (At<float>(now + 4) > 0.0f) ask = false;
      }
    }
    if (ask) {
      const int64_t action = At<int32_t>(man + kAction);
      bool skip = false;
      if ((uint64_t(action) <= 62 && ((kNumbers.actions >> action) & 1)) || wanted) {
        const float ax = pos.x - aimed.x, az = pos.z - aimed.z;
        skip = kNumbers.at_the_spot_m2 > az * az + ax * ax || kNumbers.at_the_spot_m2 > away2;
      }
      if (!skip && !Ask<bool>(pes_fn_140679170, turned, uint32_t(frame), uint32_t(start), count, wanted)) continue;
    }

    start = frame;
    if (turned) turned = ComesBack(aim, bearing);
    int32_t frame_slot = frame;
    if (!Ask<bool>(pes_fn_140676B50, ai_, about_, w_, AddressOf(pos), AddressOf(bearing), AddressOf(d2), AddressOf(kind), AddressOf(frame_slot),
                   AddressOf(count), uint8_t(wanted && not_named)))
      continue;

    found = pos;
    float height;
    if (race && frame < theirs && int32_t(count) <= int32_t(int64_t(Rate() + 0.5f))) {
      int32_t none = 0;
      height = Height(body, none);
    } else {
      d2 = bearing;
      frame_slot = frame;
      code |= Ask<uint32_t>(pes_fn_1406785F0, ai_, about_, AddressOf(found), AddressOf(d2), AddressOf(frame_slot));
      int32_t slot = int32_t(code);
      Vec3 v{};
      const uint64_t velocity = Ask<uint64_t>(pes_fn_140A57450, ball, AddressOf(v), uint32_t(frame));
      int32_t got = Ask<int32_t>(pes_fn_140678990, ai_, about_, AddressOf(slot), AddressOf(found), velocity);
      if (NearAGoal(pos.x, pos.z, At<float>(At<uint64_t>(Main() + kMainPitch))) && got < kNumbers.near_goal_kind) got = kNumbers.near_goal_kind;
      height = Height(body, got);
    }

    if (race) {
      const uint64_t what = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(ai_ + 0xE0), 0u);
      if (At<uint32_t>(what) == 3 && At<uint32_t>(what + 0x40) - 3 <= 1) {
        const float z = At<float>(At<uint64_t>(Main() + kMainBall) + kBallHeight);
        if (!(z <= height || std::isunordered(z, height)))
          height = z <= high_reach || std::isunordered(z, high_reach) ? (0.0f > z ? 0.0f : z) : high_reach;
      }
    }
    // PES's byte is set once and stays.
    if (low_reach >= pos.y || (height >= pos.y)) reached = 1;
    uint8_t beats = 0;
    if (race) beats = Ask<uint8_t>(pes_fn_1406792A0, ai_, uint32_t(side), player_, AddressOf(pos), uint32_t(frame));

    if (reached) {
      if (met < 0) hit = pos, met = frame;
      if (!(best_y < 0.0f)) {
        bool take = frame >= theirs;
        if (!take) {
          const int32_t lead = theirs - frame;
          take = (lead <= int32_t(Tenth()) && best_lead > lead) || (!beats && best_flag);
        }
        if (take) hit = {best_x, best_y, best_z}, met = best_frame;
      }
      done = 1;
    } else {
      code = first_code;
    }

    if (race) {
      int32_t slot = kNumbers.high_kind;
      const float over = Height(body, slot);
      if (!(over < pos.y || std::isunordered(over, pos.y)) && (beats || !best_flag)) {
        const int32_t lead = theirs - frame;
        if (0.0f > best_y || lead > int32_t(Tenth()) || lead >= best_lead) {
          best_x = pos.x, best_y = pos.y, best_z = pos.z;
          met = best_frame = frame;
          best_lead = lead;
          best_flag = beats;
        }
      }
    }
    if (done) break;
  }

  if (gone) {
    reached = 1;
    if (best_y < 0.0f) hit = pos, met = frame - 1;
    else hit = {best_x, best_y, best_z}, met = best_frame;
  }
  if (met > kNumbers.last_frame) met = kNumbers.last_frame;
  int last = frame;
  if (reached && met >= 0) {
    last = met;
    if (straight) found = hit;
    else found = At<const Vec3>(BallAt(ball, uint32_t(met)));
  } else if (!reached) {
    if (straight) {
      found = pos;
      last = kNumbers.last_frame;
    } else {
      last = met >= 0 ? met : kNumbers.last_frame;
      found = At<const Vec3>(BallAt(ball, uint32_t(last)));
    }
  }
  if (last > kNumbers.last_frame) last = kNumbers.last_frame;

  At<uint8_t>(result_ + 2) = byte_of_result;
  At<uint32_t>(result_ + 8) = code;
  At<uint8_t>(result_) = reached;
  At<Vec3>(result_ + 0x10) = found;
  At<int32_t>(result_ + 4) = word;
  At<int32_t>(result_ + 0xC) = last;
  At<uint8_t>(result_ + 1) = straight;
  out = found;
}

// (out, match AI, about, result, unknown) -> out
void Where(PesState& s) {
  constexpr uint64_t kBelow = 0x268;  // seven registers and 0x230 bytes
  const uint64_t out = s.gpr[RCX], ai = s.gpr[RDX], about = s.gpr[R8], result = s.gpr[R9];
  const uint64_t w = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kBelow;
  Meet(s, ai, about, result, w).Find(At<Vec3>(out));
  s.gpr[RSP] += kBelow;
  s.gpr[RAX] = out;
}

}  // namespace

PES_REPLACE_ANSWERS(140677700, Where, 8, {s.gpr[RCX], sizeof(Vec3)}, {s.gpr[R9], 0x1C})
