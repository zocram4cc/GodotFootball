#include "play_log.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

#include "pes_call.hpp"
#include "role.hpp"

namespace pes::play_log {
namespace {

constexpr int kSides = 2, kTeamSize = 11, kPlayers = kSides * kTeamSize, kSquad = 40, kKinds = 26;

// PES's match, by references of 0x28 bytes each.
constexpr uint64_t kMain = 0x1436F3DC8, kReference = 0x28, kMainBall = 0x40, kMainMatch = 0x270, kMainTeams = 0x1928, kMainSquads = 0x1978, kMainMotions = 0x1DD8;
constexpr uint64_t kPeriod = 0x1168, kPlay = 0x116C, kTickNow = 0x1198, kRestart = 0x1554, kOnPitch = 0x1748;
constexpr uint64_t kForward = 0x254, kHasTheBall = 0x255, kRoles = 0x4C00;
constexpr uint64_t kSquadPlaces = 0x04, kSquadMen = 0xA8, kManStride = 0x128, kManId = 0x34, kManShirt = 0xB6;
constexpr uint64_t kPosition = 0x55C, kBallNow = 0x88, kTeamsEvents = 0xE0;
constexpr int kInPlay = 1;

struct Vec3 {
  float x, y, z;
};
uint64_t Main() { return At<uint64_t>(kMain); }
uint64_t Referred(uint64_t first, int n) { return At<uint64_t>(Main() + first + kReference * uint64_t(n)); }

// PES's list of the ball's events: the newest eight, in a ring.
struct Events {
  static constexpr int kKept = 8;
  static constexpr uint64_t kStride = 800, kCount = 0x1900, kNewest = 0x1904, kKind = 0x14, kSide = 0x18, kSlot = 0x1C, kTick = 0x24, kSub = 0x30;
  uint64_t at;
  int Known() const { return int(std::min(At<uint32_t>(at + kCount), uint32_t(kKept))); }
  uint64_t Back(int k) const { return at + kStride * uint64_t((int(At<uint32_t>(at + kNewest)) - k + kKept) % kKept); }
};
struct Named {
  int32_t kind = -1, side = -1, slot = -1;
  uint32_t tick = 0;
  bool operator==(const Named&) const = default;
};
Named Name(uint64_t event) {
  return {At<int32_t>(event + Events::kKind), At<int32_t>(event + Events::kSide), At<int32_t>(event + Events::kSlot), At<uint32_t>(event + Events::kTick)};
}

// Sums of a man over the match, by whether his side has the ball: up is metres from halfway the way his side attacks, across from the middle.
struct Man {
  int32_t role = -1;
  uint32_t ticks[2] = {};
  double up[2] = {}, across[2] = {}, metres[2] = {}, sprinted = 0;
  uint32_t thinks[kKinds] = {};  // how often he chose each kind; the last is nothing, he keeps the ball
};
// Where a side's lines stand without the ball, by fifths of the pitch the ball is in, its own end first.
struct Lines {
  static constexpr int kZones = 5;
  uint32_t ticks[kZones] = {};
  double back[kZones] = {}, middle[kZones] = {}, front[kZones] = {};
};

class Log {
 public:
  Log() {
    const char* const name = std::getenv("PES_PLAY_LOG");
    if (!name) return;
    name_ = name;
    kicks_ = std::fopen((name_ + ".kicks").c_str(), "w");
  }
  bool IsOn() const { return kicks_ != nullptr; }

  void Chose(int player, const Chosen& chosen) {
    if (player < 0 || player >= kPlayers || chosen.kind < 0 || chosen.kind >= kKinds) return;
    if (Man* const man = Of(player)) ++man->thinks[chosen.kind];
    if (chosen.kind != kKinds - 1) last_[player] = chosen;
  }

  void Tick(uint64_t teams) {
    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint32_t tick = At<uint32_t>(match + kTickNow);
    if (tick == tick_) return;
    const uint32_t since = tick - tick_;
    tick_ = tick;
    const int play = At<int32_t>(match + kPlay), period = At<int32_t>(match + kPeriod);
    const Vec3 ball = At<Vec3>(At<uint64_t>(Main() + kMainBall) + kBallNow);
    Kicks(At<uint64_t>(teams + kTeamsEvents), ball, play, At<int32_t>(match + kRestart), period);
    if (play == kInPlay) Stand(match, ball, since == 1);
    else has_places_ = false;
    constexpr uint32_t kWriteEvery = 3600;
    if (period != period_ || tick - written_ >= kWriteEvery) period_ = period, written_ = tick, WriteMen();
  }

 private:
  static int Slot(int player) {
    const int slot = At<int32_t>(Referred(kMainSquads, player / kTeamSize) + kSquadPlaces + 4 * uint64_t(player % kTeamSize));
    return slot >= 0 && slot < kSquad ? slot : -1;
  }
  Man* Of(int player) {
    const int slot = Slot(player);
    return slot < 0 ? nullptr : &men_[player / kTeamSize][slot];
  }
  static uint64_t Record(int side, int slot) { return Referred(kMainSquads, side) + kSquadMen + kManStride * uint64_t(slot); }
  static float Forward(int side) { return At<int8_t>(Referred(kMainTeams, side) + kForward); }

  void Kicks(uint64_t events, const Vec3& ball, int play, int restart, int period) {
    const Events list{events};
    int fresh = 0;
    while (fresh < list.Known() && Name(list.Back(fresh)) != newest_) ++fresh;
    if (fresh == 0) return;
    for (int k = fresh - 1; k >= 0; --k) {
      const Named event = Name(list.Back(k));
      const bool known = (event.side == 0 || event.side == 1) && event.slot >= 0 && event.slot < kSquad;
      Chosen chosen;
      for (int player = event.side * kTeamSize; known && player < (event.side + 1) * kTeamSize; ++player)
        if (Slot(player) == event.slot) chosen = last_[player];
      const float way = known ? Forward(event.side) : 1;
      std::fprintf(kicks_, "%u %d %d %d %u %.1f %.1f %d %d %d %d %d %d %d %d %d %d\n", event.tick, event.kind, At<int32_t>(list.Back(k) + Events::kSub), event.side,
                   known ? At<uint32_t>(Record(event.side, event.slot) + kManId) : 0, ball.x * way, ball.z * way, play, restart, period, chosen.kind,
                   chosen.kind < 0 ? -1 : int(event.tick) - chosen.tick, chosen.room, chosen.near, chosen.open, chosen.stage, chosen.plan);
    }
    newest_ = Name(list.Back(0));
    std::fflush(kicks_);
  }

  // Where everybody stands this tick, and how far he came since the last one.
  void Stand(uint64_t match, const Vec3& ball, bool follows) {
    constexpr float kTicksPerSecond = 60, kSprint_kmh = 24, kKmhPerMps = 3.6f, kHalfLength_m = 52.5f;
    for (int side = 0; side < kSides; ++side) {
      const uint64_t team = Referred(kMainTeams, side);
      const float way = Forward(side);
      const int with = At<uint8_t>(team + kHasTheBall) != 0;
      double sum[3] = {};
      int count[3] = {};
      for (int k = 0; k < kTeamSize; ++k) {
        const int player = side * kTeamSize + k;
        Man* const man = Of(player);
        if (!man || At<uint8_t>(match + kOnPitch + player) == 0) continue;
        const Vec3 at = At<Vec3>(Referred(kMainMotions, player) + kPosition);
        const Role role = At<Role>(team + kRoles + 4 * uint64_t(k));
        man->role = int32_t(role);
        ++man->ticks[with], man->up[with] += at.x * way, man->across[with] += at.z * way;
        if (follows && has_places_) {
          const float metres = std::hypot(at.x - places_[player].x, at.z - places_[player].z);
          man->metres[with] += metres;
          if (metres * kTicksPerSecond * kKmhPerMps > kSprint_kmh) man->sprinted += metres;
        }
        places_[player] = at;
        if (role == Role::kGoalkeeper) continue;
        const int line = role <= Role::kFullBack ? 0 : role <= Role::kAttackingMidfielder ? 1 : 2;
        sum[line] += at.x * way, ++count[line];
      }
      if (with || !count[0] || !count[1]) continue;
      const int zone = std::clamp(int((ball.x * way + kHalfLength_m) / (2 * kHalfLength_m) * Lines::kZones), 0, Lines::kZones - 1);
      Lines& lines = lines_[side];
      ++lines.ticks[zone], lines.back[zone] += sum[0] / count[0], lines.middle[zone] += sum[1] / count[1];
      if (count[2]) lines.front[zone] += sum[2] / count[2];
    }
    has_places_ = true;
  }

  void WriteMen() {
    std::FILE* const to = std::fopen((name_ + ".men").c_str(), "w");
    if (!to) return;
    for (int side = 0; side < kSides; ++side) {
      for (int slot = 0; slot < kSquad; ++slot) {
        const Man& man = men_[side][slot];
        if (man.role < 0) continue;
        std::fprintf(to, "man %d %u %u %d %u %u", side, At<uint32_t>(Record(side, slot) + kManId), At<uint16_t>(Record(side, slot) + kManShirt), man.role, man.ticks[1], man.ticks[0]);
        for (const int with : {1, 0}) {
          const double n = std::max(man.ticks[with], 1u);
          std::fprintf(to, " %.1f %.1f %.0f", man.up[with] / n, man.across[with] / n, man.metres[with]);
        }
        std::fprintf(to, " %.0f", man.sprinted);
        for (const uint32_t n : man.thinks) std::fprintf(to, " %u", n);
        std::fputc('\n', to);
      }
      for (int zone = 0; zone < Lines::kZones; ++zone) {
        const Lines& lines = lines_[side];
        const double n = std::max(lines.ticks[zone], 1u);
        std::fprintf(to, "lines %d %d %u %.1f %.1f %.1f\n", side, zone, lines.ticks[zone], lines.back[zone] / n, lines.middle[zone] / n, lines.front[zone] / n);
      }
    }
    std::fclose(to);
  }

  std::string name_;
  std::FILE* kicks_ = nullptr;
  Chosen last_[kPlayers];
  Man men_[kSides][kSquad];
  Lines lines_[kSides];
  Named newest_;
  Vec3 places_[kPlayers] = {};
  bool has_places_ = false;
  uint32_t tick_ = 0, written_ = 0;
  int period_ = -1;
};

Log g_log;

}  // namespace

bool IsOn() { return g_log.IsOn(); }
void Chose(int player, const Chosen& chosen) { g_log.Chose(player, chosen); }
void Tick(uint64_t teams) { g_log.Tick(teams); }

}  // namespace pes::play_log
