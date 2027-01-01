// Who runs in for a cross (0x14061CCC0, the centering-get run, action 0x26). The run's own searches it asks on the way are still translated. See
// README.md.
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

#include "../defence_memory.hpp"
#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../runs/memory.hpp"
#include "../runs/runs.hpp"
#include "../team_shape.hpp"

#define PES_FUNCTIONS(X)                                                                                                                             \
  X(140CA1A50) X(140A63020) X(140A4CA60) X(140A3E190) X(141E532D0) X(14061C120) X(14061BC50) X(140642D00) X(140A714E0) X(140A48A10) X(1405A4830)   \
  X(140617CA0) X(140A42A30) X(14061CB00) X(140A714A0) X(140A50250) X(140644F10) X(140644210) X(14061B590) X(140A48A30) X(140A79640)   \
  X(140617A10) X(140643F50) X(140599D90) X(140A41B30) X(140A41B80) X(140A63950) X(140A53460) X(140A42210) X(140643A30) X(1405A8290) X(140596240)   \
  X(140A4C720) X(140694EE0) X(140A40110) X(140A40050) X(140645BA0) X(140644320) X(1406405C0) X(14061B830) X(140A42940)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::defence::kTeamForward;
using pes::defence::kTeamHasTheBall;
using pes::defence::NumberOf;
using pes::runs::Context;
using pes::runs::kBodyX;
using pes::runs::kRounding;
using pes::runs::kTeamStates;
using pes::runs::MeasureOf;
using pes::runs::Ranked;
using pes::runs::kRanksOfMen;
using pes::shape::AddressOf;
using pes::shape::kInPlay;
using pes::shape::kMatchFrame;
using pes::shape::kMatchOnPitch;
using pes::shape::kMatchPlay;
using pes::shape::kPlayers;
using pes::shape::kTeamSize;
using pes::shape::kWholeTeam;
using pes::shape::Main;
using pes::shape::Vec3;

enum { RCX = 1, RDX = 2, R8 = 8 };

constexpr int kCenteringGet = 0x26, kRunSwitch = 0x20;
constexpr uint64_t kState = 0x08;  // of the object the manager keeps for this kind: 3 once it has had its say
constexpr int32_t kSaid = 3;
constexpr uint64_t kMainMatch = 0x270, kMainPitch = 0x2AA8, kAnalysisOfMatchAi = 0x18, kEventsOfMatchAi = 0xE0, kAnalysisBall = 0x2482C,
                   kAnalysisTheirLine = 0x44, kAnalysisLineBytes = 0x14, kMatchTicksPlayed = 0x119C;
// The team: its pairs of run notes (64 bytes a man), his run's note, who may run, the instruction's level, the man it names (OPEN which), roles.
constexpr uint64_t kTeamRunNotes = 0x288, kTeamRunNoteBytes = 0x40, kTeamUnknownC48 = 0xC48, kTeamSpotX = 0x46EC, kTeamSpotZ = 0x4B54,
                   kTeamSpotBytes = 0xC, kTeamUnknown4B40 = 0x4B40, kTeamRoles = 0x4C00, kTeamUnknown87CC = 0x87CC, kTeamInstructionLevel = 0xB8A4,
                   kTeamMayRun = 0xB8B8, kTeamKeptMen = 0xC128;
constexpr uint8_t kNote6 = 6, kNote7 = 7;
constexpr int kDefensiveMidfielder = 3, kSideMidfielder = 5, kSecondStriker = 7, kWinger = 8;
constexpr int kInstruction1 = 1, kInstruction7 = 7, kInstruction8 = 8, kConcept1 = 1, kBusyLevel = 3, kMostListed = 4, kBestRanks = 3;
constexpr uint8_t kUnranked = 10;
// The latest ball event (0x140A3E190).
constexpr uint64_t kEventKind = 0x00, kEventFrame = 0x10, kEventUnknown1C = 0x1C, kEventUnknown40 = 0x40;
constexpr int kEvent3 = 3, kEvent16 = 0x10, kEventUnknown5 = 5, kEventFresh = 2;
// The pitch's lines.
constexpr uint64_t kPitchHalfWidth = 0x14, kPitchBoxLine = 0x18, kPitchSixLine = 0x1C, kPitchBoxEdge = 0x20;
constexpr float kSettled_s = 5.0f;
constexpr float kBetter = -6.0f, kNearBall2 = 324.0f, kNearBall = 10.0f, kWidthSlack_m = 2.0f, kFarSide = 20.0f;
constexpr float kInsideWide_m = 1.5f, kFirstLine_m = 5.0f, kOffBall_m = 12.0f, kAcross_m = 22.0f, kAtTheirLine_m = 15.0f, kBehind_m = -5.0f,
                kShortOfBox_m = 10.0f, kFarAside_m = 40.0f, kBehindPending_m = -10.0f, kBoxSlack_m = 2.0f;

// What 0x140A79640 sorts: the men of both sides with their marks.
struct Marks {
  std::array<Ranked, kPlayers> men;
  uint8_t count[2];
  uint8_t ranks[kPlayers];
};
static_assert(offsetof(Marks, count) == 0xB0 && offsetof(Marks, ranks) == kRanksOfMen);

class Choose {
  using Role = int32_t;

 public:
  Choose(PesState& s, uint64_t self, uint64_t orders, uint64_t ctx_at) : s_(s), self_(self), orders_(orders), ctx_at_(ctx_at), c_(At<Context>(ctx_at)) {}

  void Run() {
    if (!CallFromPesFrame<bool>(s_, pes_fn_140CA1A50, kRunSwitch)) return Said();
    analysis_ = At<uint64_t>(c_.match_ai + kAnalysisOfMatchAi);
    pitch_ = At<uint64_t>(Main() + kMainPitch);
    if (At<uint8_t>(c_.team + kTeamHasTheBall) == 0 || At<int32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchPlay) != kInPlay) return Said();
    const uint32_t not_him = CallFromPesFrame<uint32_t>(s_, pes_fn_140A63020, c_.match_ai, c_.side);
    if (not_him >= kPlayers || !CallFromPesFrame<bool>(s_, pes_fn_140A4CA60, c_.match_ai, c_.side)) return Said();
    const uint64_t event = Event();
    if (At<int32_t>(event + kEventUnknown1C) == kEventUnknown5 && At<int32_t>(event + kEventKind) == kEvent3) {
      const uint32_t played = At<uint32_t>(At<uint64_t>(Main() + kMainMatch) + kMatchTicksPlayed);
      if (played < uint32_t(int64_t(CallFromPesFrame<float>(s_, pes_fn_141E532D0) * kSettled_s + kRounding))) return Said();
    }
    match_ = At<uint64_t>(Main() + kMainMatch);
    const uint32_t clock = At<uint32_t>(match_ + kMatchFrame);
    const uint32_t kind = At<uint32_t>(event + kEventKind);
    if ((kind - 1 <= 2 || kind == kEvent16) && int(std::fabs(float(int32_t(clock - At<uint32_t>(event + kEventFrame))))) < kEventFresh) return Said();

    CallFromPesFrame(s_, pes_fn_14061C120, self_, ctx_at_, orders_);
    CallFromPesFrame(s_, pes_fn_14061BC50, self_, ctx_at_, orders_);
    wanted_ = CallFromPesFrame<uint8_t>(s_, pes_fn_140642D00, c_.match_ai, c_.side);
    CountThoseIn();
    if (At<int32_t>(self_ + kState) == kSaid) TellThoseIn();
    if (count_ >= wanted_) {
      if (count_ <= 2) CallFromPesFrame(s_, pes_fn_14061CB00, self_, ctx_at_, orders_);
      return;
    }
    const uint64_t latest = Event();
    if (At<int32_t>(latest + kEventKind) == kEvent3 && At<uint32_t>(latest + kEventUnknown40) - 3 <= 1) return Said();
    SendMen(not_him);
  }

 private:
  void Said() { At<int64_t>(self_ + kState) = kSaid; }  // PES writes eight bytes
  uint64_t Event() { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A3E190, At<uint64_t>(c_.match_ai + kEventsOfMatchAi), 0); }
  uint64_t Body(uint32_t player) { return CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A10, Main(), player); }
  float Pitch(uint64_t line) const { return At<float>(pitch_ + line); }
  float BallX() const { return At<float>(analysis_ + kAnalysisBall); }
  float BallZ() const { return At<float>(analysis_ + kAnalysisBall + 8); }
  float F() const { return float(int8_t(forward_)); }
  bool Past(float a, float b, float slack) { return CallFromPesFrame<bool>(s_, pes_fn_140A4C720, a, b, forward_, slack); }
  bool Ordered(int what, uint32_t whom = kWholeTeam) { return CallFromPesFrame<bool>(s_, pes_fn_140A63950, c_.match_ai, c_.side, what, whom); }
  static bool SameSide(float a, float b) { return (0.0f > a) == (0.0f > b); }
  uint32_t ManStates(uint32_t man) const { return At<int32_t>(orders_ + kTeamStates + 4 * man); }
  uint8_t Note(uint64_t team, uint32_t man) const { return At<uint8_t>(team + kTeamRunNotes + kTeamRunNoteBytes * man); }
  Role RoleIn(uint64_t team, uint32_t man) const { return At<int32_t>(team + kTeamRoles + 4 * man); }

  // Those already running in, and those the run's other numbers count as in, up to the four the list holds.
  void CountThoseIn() {
    listed_.fill(kWholeTeam);
    forward_ = At<uint8_t>(c_.team + kTeamForward);
    const float width = Pitch(kPitchHalfWidth);
    for (int k = 0; k < kTeamSize; ++k) {
      const uint32_t player = uint32_t(c_.side * kTeamSize + k);
      if (ManStates(k) == kCenteringGet && listed_count_ <= kMostListed - 1) {
        ++count_;
        listed_[listed_count_++] = player;
        continue;
      }
      const uint64_t measures = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714E0, analysis_, forward_);
      const uint8_t rank = player < kPlayers ? At<uint8_t>(measures + player + kRanksOfMen) : 0;
      const uint64_t body = Body(player);
      if (rank < kBestRanks && width > std::fabs(At<float>(body + kBodyX + 8)) && CallFromPesFrame<bool>(s_, pes_fn_1405A4830, c_.match_ai, player, 0, 1))
        ++count_;
    }
  }

  // Each man listed is told again how to run: by his note (6 or 7) or by what 0x140617CA0 says.
  void TellThoseIn() {
    for (int i = 0; i < kMostListed; ++i) {
      uint32_t player = listed_[i];
      if (player >= kPlayers) continue;
      uint8_t how = Note(orders_, NumberOf(player));
      if (how != kNote6 && how != kNote7) {
        how = CallFromPesFrame<uint8_t>(s_, pes_fn_140617CA0, ctx_at_, player, AddressOf(listed_));
        player = listed_[i];
      }
      CallFromPesFrame(s_, pes_fn_140A42A30, orders_, NumberOf(player), how);
    }
  }

  // The men of the side in the analysis' order, each marked by how near the nearest opponent is and what counts for him; best first.
  void Mark(Marks& marks) {
    const uint64_t measures = CallFromPesFrame<uint64_t>(s_, pes_fn_140A714A0, analysis_, forward_);
    for (auto& man : marks.men) man = {kWholeTeam, 0.0f};
    marks.count[0] = marks.count[1] = 0;
    for (uint8_t& rank : marks.ranks) rank = kUnranked;
    CallFromPesFrame(s_, pes_fn_140A50250, c_.match_ai, c_.side, 2);
    const bool graded = CallFromPesFrame<int>(s_, pes_fn_140A50250, c_.match_ai, c_.side, 2) > 0;
    for (int i = 0; i < kTeamSize; ++i) {
      const uint32_t player = At<Ranked>(measures + sizeof(Ranked) * (c_.side * kTeamSize + i)).player;
      if (player >= kPlayers) continue;
      float mark = std::sqrt(MeasureOf(measures, player));
      if (CallFromPesFrame<bool>(s_, pes_fn_140644F10, c_.match_ai, player)) mark += kBetter;
      if (CallFromPesFrame<bool>(s_, pes_fn_140644210, c_.match_ai, player)) mark += kBetter;
      if (graded && CallFromPesFrame<bool>(s_, pes_fn_14061B590, ctx_at_, player)) mark += kBetter;
      const uint32_t man = player % kTeamSize;
      const Role role = RoleIn(CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side), man);
      const uint64_t he = Body(player) + kBodyX;
      const float hx = At<float>(he), hz = At<float>(he + 8);
      if (role < kSecondStriker) {
        const float x = hx - BallX(), z = hz - BallZ();
        if (kNearBall2 > z * z + x * x) mark += kNearBall;
      }
      if (SameSide(BallZ(), hz) && std::fabs(hz) > Pitch(kPitchHalfWidth) + kWidthSlack_m && F() * hx > Pitch(kPitchBoxEdge)) mark += kFarSide;
      const int team = player >= kTeamSize;
      marks.men[marks.count[team] + team * kTeamSize] = {player, mark};
      ++marks.count[team];
    }
    CallFromPesFrame(s_, pes_fn_140A79640, AddressOf(marks), 0);
  }

  void SendMen(uint32_t not_him) {
    const float box_edge = Pitch(kPitchBoxEdge);
    Marks marks;
    Mark(marks);
    const float six = Pitch(kPitchSixLine), box = Pitch(kPitchBoxLine);
    // The ball beside the box.
    const bool wide_ball = F() * BallX() > box_edge && std::fabs(BallZ()) > Pitch(kPitchHalfWidth) - kInsideWide_m && six > std::fabs(BallZ());
    std::array<uint32_t, kMostListed> sent;
    sent.fill(kWholeTeam);
    const uint32_t other_man = uint32_t(CallFromPesFrame<int>(s_, pes_fn_140617A10, ctx_at_));
    const float their_line = At<float>(analysis_ + kAnalysisTheirLine + kAnalysisLineBytes * (c_.side == 0));
    const bool loose = CallFromPesFrame<bool>(s_, pes_fn_140643F50, c_.match_ai, c_.side);
    const float first_line = CallFromPesFrame<float>(s_, pes_fn_140599D90, c_.match_ai, c_.side);
    uint32_t pending = kWholeTeam;
    uint8_t near = 0;
    for (int i = 0; i < kTeamSize && count_ < wanted_; ++i) {
      const uint32_t player = marks.men[c_.side * kTeamSize + i].player;
      if (player >= kPlayers || At<uint8_t>(match_ + kMatchOnPitch + player) == 0 || player == not_him) continue;
      const uint32_t man = player % kTeamSize;
      const bool kept = CallFromPesFrame<bool>(s_, pes_fn_140A41B30, orders_, kConcept1, man) && !CallFromPesFrame<bool>(s_, pes_fn_140A41B80, orders_, kConcept1, player);
      if (!kept && !MayBeSent(player, man)) continue;
      if (CallFromPesFrame<bool>(s_, pes_fn_140A53460, c_.match_ai, player)) continue;
      if (CallFromPesFrame<bool>(s_, pes_fn_140A42210, orders_ + kTeamUnknownC48, player)) continue;
      if (Ordered(kInstruction8, player)) continue;
      const bool free = CallFromPesFrame<bool>(s_, pes_fn_140643A30, c_.match_ai, c_.side, player);
      if (!free && !CallFromPesFrame<bool>(s_, pes_fn_1405A8290, c_.match_ai, player, 0)) continue;
      if (At<uint16_t>(orders_ + kTeamKeptMen) >> man & 1) continue;
      if (!CallFromPesFrame<bool>(s_, pes_fn_140596240, c_.match_ai, orders_, player)) continue;
      const uint64_t he = Body(player) + kBodyX;
      if (Past(first_line, At<float>(he), kFirstLine_m)) continue;
      if (!(loose && near <= 1) && !wide_ball) {
        if (!(other_man < kPlayers && other_man != player && !(std::fabs(At<float>(he + 8)) > six + kBoxSlack_m)) &&
            kOffBall_m > std::fabs(At<float>(he + 8) - BallZ()))
          continue;
      }
      if (std::fabs(At<float>(he + 8)) > std::fabs(BallZ()) && SameSide(BallZ(), At<float>(he + 8))) continue;
      ++near;
      const Role role = RoleIn(c_.team, man);
      if (role <= kDefensiveMidfielder && At<uint32_t>(c_.team + kTeamUnknown4B40) != player && box - kOffBall_m > F() * BallX()) continue;
      const bool to_the_box = Ordered(kInstruction7);
      if (!to_the_box && !kept && !(near <= wanted_ && role > kDefensiveMidfielder && free) && !InTheRightPlace(he, role, near, box, their_line)) continue;
      const int32_t state = int32_t(man < uint32_t(kTeamSize) ? ManStates(man) : 0);
      if (!kept) {
        const int priority = CallFromPesFrame<int>(s_, pes_fn_140A40110, state, player, orders_);
        if (CallFromPesFrame<int>(s_, pes_fn_140A40050, kCenteringGet) > priority) continue;
      }
      if (ManStates(man) == kCenteringGet) continue;
      if (CallFromPesFrame<bool>(s_, pes_fn_140645BA0, c_.match_ai, player)) continue;
      if (CallFromPesFrame<bool>(s_, pes_fn_140644320, c_.match_ai, player)) continue;
      if (Ordered(kInstruction1) && (box - kOffBall_m > F() * BallX() || !free) && Crowded(he, player, man, role, six)) continue;

      // Two may be sent; a third waits to see that a better one does not follow him.
      uint32_t add = player;
      if (pending < kPlayers) {
        const uint64_t other = Body(pending);
        if (!Past(At<float>(other + kBodyX), At<float>(he), kBehindPending_m)) {
          add = pending;
          pending = kWholeTeam;
        } else if (count_ < 2 && CallFromPesFrame<bool>(s_, pes_fn_14061B830, ctx_at_, player, AddressOf(sent))) {
          if (i < kTeamSize - 1 && marks.men[c_.side * kTeamSize + i + 1].player < kPlayers) continue;
          add = pending;
          pending = kWholeTeam;
        }
      } else if (count_ < 2 && CallFromPesFrame<bool>(s_, pes_fn_14061B830, ctx_at_, player, AddressOf(sent))) {
        pending = player;
        continue;
      }
      sent[count_] = add;
      if (listed_count_ < kMostListed) listed_[listed_count_++] = add;
      ++count_;
    }
    if (count_ < wanted_ && pending < kPlayers) {
      sent[count_] = pending;
      if (listed_count_ < kMostListed) listed_[listed_count_++] = pending;
    }
    for (int i = 0; i < wanted_; ++i) {
      const uint32_t player = sent[i];
      if (player >= kPlayers) continue;
      const uint8_t how = CallFromPesFrame<uint8_t>(s_, pes_fn_140617CA0, ctx_at_, player, AddressOf(listed_));
      const uint32_t man = player % kTeamSize;
      CallFromPesFrame(s_, pes_fn_140A42940, orders_, man, kCenteringGet);
      CallFromPesFrame(s_, pes_fn_140A42A30, orders_, man, how);
      Said();
    }
  }

  // The side lets him run: the coach's bit for him, or the box is to be filled and he is an attacker.
  bool MayBeSent(uint32_t player, uint32_t man) {
    if (Ordered(kInstruction7) && At<int32_t>(c_.team + kTeamInstructionLevel) >= kBusyLevel && RoleIn(c_.team, man) > kDefensiveMidfielder)
      return true;
    return At<int32_t>(c_.team + kTeamMayRun) >> man & 1;
  }

  // Nobody of the side is told to fill the box and he is not one of the first: where he is must make sense.
  bool InTheRightPlace(uint64_t he, Role role, uint8_t near, float box, float their_line) {
    const float hz = At<float>(he + 8);
    if (near <= 5 && !SameSide(BallZ(), hz) && !(kAcross_m > std::fabs(BallZ() - hz)) && role > kDefensiveMidfielder) return BeyondTheBall(he, box);
    if (std::fabs(At<float>(he) - their_line) > kAtTheirLine_m && !Past(F() * box, At<float>(he), kBehind_m)) return false;
    return BeyondTheBall(he, box);
  }
  bool BeyondTheBall(uint64_t he, float box) {
    if (!Past(BallX(), At<float>(he), kBehind_m)) return true;
    if (box - kShortOfBox_m > F() * BallX()) return false;
    return CallFromPesFrame<bool>(s_, pes_fn_140694EE0, c_.match_ai, c_.side, 0);
  }

  // With instruction 1 given: not out on the far side from a spot of his, and no winger, side midfielder or second striker where 0x1406405C0 says no.
  bool Crowded(uint64_t he, uint32_t player, uint32_t man, Role role, float six) {
    const uint64_t team = CallFromPesFrame<uint64_t>(s_, pes_fn_140A48A30, Main(), c_.side);
    if (!SameSide(At<float>(he + 8), BallZ())) {
      const float spot = At<float>(team + kTeamSpotZ + kTeamSpotBytes * man);
      if (std::fabs(spot) > six && std::fabs(BallZ() - spot) > kFarAside_m) return true;
    }
    if (!CallFromPesFrame<bool>(s_, pes_fn_1406405C0, c_.match_ai, c_.team + kTeamUnknownC48, player, 0)) return false;
    if (role == kWinger || role == kSideMidfielder) return true;
    return role == kSecondStriker && std::fabs(At<float>(c_.team + kTeamSpotX + kTeamSpotBytes * man)) > six &&
           At<uint8_t>(c_.team + kTeamUnknown87CC) > 2;
  }

  PesState& s_;
  const uint64_t self_, orders_, ctx_at_;
  const Context& c_;
  uint64_t analysis_ = 0, pitch_ = 0, match_ = 0;
  uint8_t wanted_ = 0, count_ = 0, listed_count_ = 0, forward_ = 0;
  std::array<uint32_t, kMostListed> listed_{};
};

// (the kind's object, the team's orders, what the manager handed out): sets men off by itself, answers nothing
void CenteringGetChoose(PesState& s) {
  const uint64_t self = s.gpr[RCX], orders = s.gpr[RDX], third = s.gpr[R8];
  const pes::StackRoom room(s, 0x248);  // PES: five pushes and 0x220
  Choose(s, self, orders, third).Run();
}

}  // namespace

PES_REPLACE(14061CCC0, CenteringGetChoose, {s.gpr[RCX] + kState, 8}, {s.gpr[RDX], pes::runs::kTeamBytes})
