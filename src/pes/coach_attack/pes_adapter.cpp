// Between PES's match and attack.hpp: the computer coach's attacking change (0x1405242A0).
#include <bit>
#include <cstdint>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "attack.hpp"

#define PES_FUNCTIONS(X) X(140A489D0) X(140A48A30) X(140521000) X(140A3E8A0) X(1408C7290) X(1408C9DF0) X(140A3E940) X(1408C8F50) X(140A55CF0) X(140520DE0) X(140A3AF60) X(140A3AE30) X(140A3B520) X(140A3B500) X(140520350) X(140A3F390) X(141B59E20) X(1408C51B0) X(1410A3660) X(140A489F0) X(140A556A0) X(140A3B1E0) X(1408C9CF0) X(1408CA920) X(1408CAFA0) X(1408C7580) X(140A58550) X(14051F5F0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::carrier;
using pes::At;
using pes::CallFromPesFrame;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
constexpr uint64_t kFrame = 0x128;  // PES's stack below its caller's: what it calls runs there
constexpr uint64_t kPadOwner = 0x80, kCardOwner = 0x88;
constexpr uint64_t kBenchSide = 0x08, kBenchMade = 0x10, kBenchForemost = 0x14, kBenchUsed = 0x20, kBenchTeams = 0x368, kTeamsEvents = 0xE0;
constexpr uint64_t kMainPads = 0x180, kMatchPeriod = 0x1168, kMatchFlags = 0x1748, kSquadPlaces = 0x2EEC, kTeamRecords = 0x8E08;
constexpr uint64_t kSideStats = 0x59650, kCardPosition = 0x3F, kCardFlags = 0x48, kCardAptitudes = 0x08, kEventMinute = 0x0C;

class Bench {
 public:
  Bench(PesState& s, uint64_t bench, uint64_t stack) : s_(s), bench_(bench), stack_(stack), side_(At<int32_t>(bench + kBenchSide)) {
    const uint64_t teams = At<uint64_t>(bench + kBenchTeams);
    match_ = At<uint64_t>(Main() + kMainMatch);
    pads_ = At<uint64_t>(Main() + kMainPads);
    events_ = At<uint64_t>(teams + kTeamsEvents);
    squad_ = Ask<uint64_t>(pes_fn_140A489D0, Main(), side_);
    team_ = Ask<uint64_t>(pes_fn_140A48A30, Main(), side_);
  }

  bool MayAct() { return Ask<bool>(pes_fn_140521000, bench_); }  // OPEN what it tests
  int PeriodNow() const { return At<int32_t>(match_ + kMatchPeriod); }
  int Mine() const { return side_; }
  int Theirs() const { return uint32_t(side_) <= 1 ? side_ == 0 : 0; }
  void ReadTheMatch() {
    stats_ = Ask<uint64_t>(pes_fn_140A3E8A0, events_);
    tactics_ = Ask<uint64_t>(pes_fn_1408C7290, stats_, side_);
  }
  int Goals(int side) { return Ask<uint8_t>(pes_fn_1408C9DF0, stats_ + uint64_t(int64_t(side)) * kSideStats, 5); }
  uint32_t Stat6(int side) {
    const uint64_t of = side == side_ ? tactics_ : Ask<uint64_t>(pes_fn_1408C7290, stats_, side);
    return Ask<uint32_t>(pes_fn_1408C8F50, of, 6, 5);
  }
  int Minute() {
    const uint64_t event = Ask<uint64_t>(pes_fn_140A3E940, events_, 6);
    return At<int32_t>(event) != 55 ? At<uint8_t>(event + kEventMinute) : 0;
  }
  int ChangesMade() const { return At<int32_t>(bench_ + kBenchMade); }
  bool IsAPlayersMatchThatForbids() { return Ask<bool>(pes_fn_140A55CF0, pads_, side_) && Ask<int>(pes_fn_140520DE0, bench_) != 3; }
  int Places() const { return At<int32_t>(squad_ + kSquadPlaces); }

  // The man of the bench the other questions are about until the next.
  bool CanComeOn(int place) {
    incoming_ = Card(place);
    const uint32_t man = Ask<uint32_t>(pes_fn_140A3AE30, squad_, place);
    return Ask<bool>(pes_fn_140A3B520, incoming_) && Ask<bool>(pes_fn_140A3B500, incoming_) && Ask<bool>(pes_fn_140520350, squad_, place, pads_) &&
           !Ask<bool>(pes_fn_140A3F390, bench_ + kBenchUsed, man);
  }
  bool IsFlagged(int) {
    flagged_ = At<uint32_t>(Ask<uint64_t>(pes_fn_141B59E20, incoming_) + kCardFlags) >> 26 & 1;
    return flagged_;
  }
  int Position(int place) {
    const uint64_t card = place >= kTeamSize ? incoming_ : leaving_;
    return At<uint8_t>(Ask<uint64_t>(pes_fn_141B59E20, card) + kCardPosition);
  }
  uint32_t RoleOfPlace(int on) { return Ask<uint32_t>(pes_fn_1408C51B0, team_ + kTeamRecords, on, 1, 3); }
  bool CanBeTakenOff(int on) {
    const int man = side_ * kTeamSize + on;
    if (uint32_t(man) > uint32_t(kPlayers - 1) || !At<uint8_t>(match_ + kMatchFlags + man)) return false;
    leaving_ = Card(on);
    if (!Ask<bool>(pes_fn_140A3B520, leaving_) || Ask<bool>(pes_fn_1410A3660, leaving_) || !Ask<bool>(pes_fn_140520350, squad_, on, pads_)) return false;
    const uint32_t id = Ask<uint32_t>(pes_fn_140A3AE30, squad_, on);
    if (Ask<bool>(pes_fn_140A3F390, bench_ + kBenchUsed, id)) return false;
    record_ = Ask<uint64_t>(pes_fn_140A489F0, Main(), uint32_t(man));
    const uint64_t pads_own = Ask<uint64_t>(pes_fn_140A556A0, pads_, stack_ + kPadOwner);
    const uint64_t his = Ask<uint64_t>(pes_fn_140A3B1E0, leaving_, stack_ + kCardOwner);
    const int32_t owner = At<int32_t>(pads_own + 4);
    if (owner == 0 ? At<int32_t>(his + 4) == 0 : At<uint16_t>(pads_own) == At<uint16_t>(his) && At<int32_t>(his + 4) == owner) return false;
    return Ask<int64_t>(pes_fn_1408CA920, Ask<uint64_t>(pes_fn_1408C9CF0, tactics_, id), 0, 5) == 0;
  }
  int Aptitude(int, uint32_t role) { return Ask<uint8_t>(pes_fn_1408CAFA0, Ask<uint64_t>(pes_fn_141B59E20, incoming_) + kCardAptitudes, role); }
  int Rating(int, uint32_t role) { return Ask<uint16_t>(pes_fn_1408C7580, Ask<uint64_t>(pes_fn_141B59E20, incoming_), role); }
  int RatingOfPlace(int, uint32_t role) { return Ask<uint16_t>(pes_fn_1408C7580, Ask<uint64_t>(pes_fn_141B59E20, leaving_), role); }
  int Stamina() { return Ask<uint8_t>(pes_fn_140A58550, record_); }
  int Foremost() const { return At<uint8_t>(bench_ + kBenchForemost); }
  void WantChange(int in, int off, int reason) { Ask<uint64_t>(pes_fn_14051F5F0, bench_, in, off, reason); }

 private:
  uint64_t Card(int place) { return Ask<uint64_t>(pes_fn_140A3AF60, squad_, place); }
  template <typename Result, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }

  PesState& s_;
  const uint64_t bench_, stack_;
  const int32_t side_;
  uint64_t match_ = 0, pads_ = 0, events_ = 0, squad_ = 0, team_ = 0, stats_ = 0, tactics_ = 0, incoming_ = 0, leaving_ = 0, record_ = 0;
  bool flagged_ = false;
};

// (the bench)
void Change(PesState& s) {
  const uint64_t entry = s.gpr[RSP], bench = s.gpr[RCX];
  s.gpr[RSP] = entry - kFrame;
  Bench it(s, bench, entry - kFrame);
  pes::coach_attack::TryToAttack(it);
  s.gpr[RSP] = entry;
}

}  // namespace

PES_REPLACE_ORDERS(1405242A0, Change, {s.gpr[RCX], 0x368})
