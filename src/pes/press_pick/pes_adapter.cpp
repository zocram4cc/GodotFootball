// Between PES's match and angle.hpp: 0x140633940.
#include <cmath>
#include <cstring>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "angle.hpp"
#include "numbers.hpp"

#define PES_FUNCTIONS(X)                                                                                                             \
  X(140A4DB20) X(140A55D40) X(140A40BC0) X(140A74EC0) X(140A40BD0) X(140A60340) X(14043B8B0) X(140A51D50) X(14043A020) X(140A4C6E0) \
  X(140633350) X(140A42B90) X(140A42940) X(1404C8EA0)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::press_pick;
using pes::At;
using pes::CallFromPesFrame;

constexpr uint64_t kFrame = 0x188;  // PES's own stack below the return address: eight pushes and 0x148
constexpr uint64_t kPlace = 0x55C, kClipKind = 1, kGiftsFlags = 0x40;
constexpr uint64_t kTeamStay = 0x87D0, kTeamWay = 0x254, kTeamRole = 0x4C00, kTeamLevel = 0xB8A4, kTeamCoachRole = 0xB748, kTeamActions = 0xA2A0;
constexpr uint64_t kTeamChasing = 0xA53C, kTeamChasingSince = 0xA544, kTeamSpot = 0x4B4C, kTeamPressKind = 0xB88C, kTeamMarks54 = 0x558, kTeamMarks61 = 0x620;
constexpr uint64_t kAnalysisNeighbours = 0x22E4C, kAnalysisDeepLine = 0x40, kMatchPlays = 0x1748, kMatchSideState = 0x14C8;
constexpr uint64_t kPadsMen = 0x20, kPadsManBytes = 116, kPadsManSteers = 0xD;

struct Thought {  // what the caller hands on
  uint64_t teams;
  uint64_t unknown;
  uint32_t side;
};

class Pick {
 public:
  Pick(PesState& s, uint64_t team, const Thought& t, uint32_t third, uint32_t man, uint32_t preferred, int mode, bool keeps_stay)
      : s_(s), team_(team), t_(t), third_(third), man_(man), preferred_(preferred), mode_(mode), keeps_stay_(keeps_stay) {}

  uint32_t Who() {
    match_ = At<uint64_t>(Main() + kMainMatch);
    analysis_ = At<uint64_t>(t_.teams + kTeamsAnalysis);
    const uint32_t nth_of_third = third_ < kPlayers ? third_ % 11 : 0;
    const int32_t stay = At<int32_t>(team_ + kTeamStay + int64_t(int32_t(nth_of_third)) * 8);
    wanted_stay_ = keeps_stay_ && stay == 2 ? 2 : stay == 1 ? 2 : stay == 0 ? 1 : 3;
    his_ = Motion(man_);
    way_ = At<uint8_t>(team_ + kTeamWay);
    alignas(16) uint8_t scratch[0x10] = {};
    Ask(pes_fn_140A4DB20, AddressOf(scratch[0]), way_);
    instructed_ = uint8_t(Ask<uint64_t>(pes_fn_140A63950, t_.teams, t_.side, 14, man_));
    ordered_ = Ask<bool>(pes_fn_140A63950, t_.teams, t_.side, 13, uint32_t(255));
    if (At<int32_t>(team_ + kTeamLevel) >= kPes.high_level && !Ask<bool>(pes_fn_140A55D40, At<uint64_t>(Main() + kMainPads), t_.side, 2)) instructed_ = 1;

    if (ordered_ && IsBehindOurDeepLine()) return 255;

    const uint64_t pads = At<uint64_t>(Main() + kMainPads);
    const uint64_t list = analysis_ + kAnalysisNeighbours + (int32_t(man_) < 22 ? int64_t(int32_t(man_)) * kNearestBytes : 0);
    for (uint32_t nth = 0; nth < 11; ++nth) {
      const int32_t side = int32_t(t_.side);
      const int32_t him = At<int32_t>(side < 2 ? list + (int64_t(side) * 11 + nth) * 8 : list);
      if (uint32_t(him) >= kPlayers) continue;
      if (At<uint8_t>(match_ + him + kMatchPlays) == 0 || uint32_t(him) == third_) continue;
      if (ordered_ && IsLeftByHisPad(pads, him)) continue;
      if (Takes(uint32_t(him))) return uint32_t(him);
    }
    return 255;
  }

 private:
  template <typename Result = void, typename... Arguments>
  Result Ask(void (*function)(PesState&), Arguments... arguments) {
    return CallFromPesFrame<Result>(s_, function, arguments...);
  }
  uint64_t Motion(uint32_t player) { return Ask<uint64_t>(pes_fn_140A48A10, Main(), player); }
  uint64_t Think(uint32_t player) { return Ask<uint64_t>(pes_fn_140A489F0, Main(), player); }
  float Fps() { return Ask<float>(pes_fn_141E532D0); }
  uint32_t OtherSide() const { return t_.side <= 1 ? uint32_t(t_.side == 0) : 0; }

  bool IsBehindOurDeepLine() {
    const float ours = float(-int32_t(int8_t(way_)));
    const uint64_t analysis = At<uint64_t>(t_.teams + kTeamsAnalysis);
    const float line = At<float>(analysis + OtherSide() * 0x14 + kAnalysisDeepLine);
    return ours * line > ours * At<float>(his_ + kPlace);
  }

  bool IsLeftByHisPad(uint64_t pads, int32_t him) {
    for (uint32_t nth = 0; nth < 24; ++nth) {
      if (At<int32_t>(pads + nth * kPadsManBytes + kPadsMen) == him) return At<uint8_t>(pads + nth * kPadsManBytes + kPadsManSteers) == 0;
    }
    return false;
  }

  bool ChaseIsOld(uint32_t since) { return uint32_t(uint64_t(Fps() * kPes.chase_seconds + 0.5f)) < since; }

  bool Takes(uint32_t him) {
    const uint32_t nth = him % 11;
    const int8_t clip = At<int8_t>(Ask<uint64_t>(pes_fn_140A48910, Main(), him) + kClipKind);
    if (clip == 17 || clip == 20 || clip == 80 || clip == 87 || clip == 82) return false;  // OPEN which motions
    if (At<int32_t>(team_ + kTeamRole + nth * 4) == 0) return false;                      // the keeper
    if (Ask<bool>(pes_fn_140A63950, t_.teams, t_.side, 15, him)) return false;
    if (At<int32_t>(team_ + kTeamCoachRole + nth * 4) == 36) return false;
    const bool preferred = him == preferred_;
    const float more_room = preferred ? kPes.ahead_of_spot_preferred : 0.0f;
    const bool chasing_plan = Ask<int32_t>(pes_fn_140A40BC0, team_) == 3;

    const uint64_t match = At<uint64_t>(Main() + kMainMatch);
    const uint32_t since_restart = Ask<uint32_t>(pes_fn_140A74EC0, At<uint64_t>(t_.teams + kTeamsBallEvents), match);
    if (since_restart < uint32_t(Ask<int32_t>(pes_fn_141E532E0)) * uint32_t(kPes.late_play_seconds)) {
      if (At<int32_t>(At<uint64_t>(Main() + kMainMatch) + OtherSide() * 4 + kMatchSideState) == 1) ordered_ = true;
    }
    alignas(16) uint8_t plan_out[0x10] = {};
    const int32_t plan = Ask<int32_t>(pes_fn_140A60340, Ask<uint64_t>(pes_fn_140A40BD0, team_, AddressOf(plan_out[0])));
    const uint64_t gifts = Ask<uint64_t>(pes_fn_14124DAD0, Think(him));
    if (mode_ == 4) {
      const int32_t stay = At<int32_t>(team_ + kTeamStay + nth * 8);
      if (plan != 6 && !ordered_ && !chasing_plan && stay == 2) {
        if (!((At<uint32_t>(gifts + kGiftsFlags) >> 23) & 1) && !(At<int32_t>(team_ + kTeamLevel) > stay)) return false;
      } else if (stay == 0) {
        return false;
      }
    }

    const float distance = Ask<float>(pes_fn_14043B8B0, analysis_, man_, him);
    const bool chasing = At<uint8_t>(team_ + kTeamChasing) != 0;
    const uint32_t chasing_since = At<uint32_t>(team_ + kTeamChasingSince);
    float reach = chasing || ordered_ ? kPes.reach_ordered : instructed_ ? kPes.reach_instructed : chasing_plan ? kPes.reach_chasing : kPes.reach;
    if (preferred) reach += kPes.reach_more_for_the_preferred;

    uint64_t mine = Motion(him) + kPlace;
    bool runs_at_him = false;
    if (!Ask<bool>(pes_fn_140A51D50, t_.teams, OtherSide()) && Ask<float>(pes_fn_140477130, his_) > kPes.runs_at_him_kmh && plan == 6) {
      const float course = Ask<float>(pes_fn_140458740, his_, 0.6944444f / Fps());
      float to_him = 0;
      Ask(pes_fn_140439E50, AddressOf(to_him), his_ + kPlace, mine);
      runs_at_him = kPes.running_at_degrees > Ask<float>(pes_fn_14043A020, course, AddressOf(to_him));
      if (runs_at_him && kPes.running_short_reach > reach) reach += kPes.running_short_reach;
    }
    if (distance > reach) return false;

    if (!ordered_ && !(chasing && ChaseIsOld(chasing_since))) {
      if (!Ask<bool>(pes_fn_140A4C6E0, his_ + kPlace, mine, way_, 0.0f)) return false;
    }
    if (At<int32_t>(team_ + kTeamLevel) >= kPes.high_level) {
      reach = kPes.reach_high > reach ? kPes.reach_high : reach;
    } else if (mode_ != 4) {
      reach = plan == 6 || chasing_plan ? kPes.reach_high : kPes.reach_low;
    }
    if (distance > reach && !runs_at_him && !ordered_ && !(chasing && ChaseIsOld(chasing_since))) {
      Ask<float>(pes_fn_140439EF0, mine, his_ + kPlace);
      return false;
    }
    if (Ask<bool>(pes_fn_140633350, AddressOf(t_), team_, him, mode_)) return false;

    const int32_t action = At<int32_t>(team_ + kTeamActions + nth * 4);
    if (mode_ == 7) {
      const int32_t stay = At<int32_t>(team_ + kTeamStay + nth * 8);
      if (stay != wanted_stay_ && !ordered_) return false;
      if (stay == 0 || action == 60) return false;
      if ((preferred ? kPes.line_degrees_preferred : kPes.line_degrees) > Apart3(him, mine)) return false;
    } else if (mode_ == 4) {
      const float apart = Apart3(him, mine);
      if (!preferred && kPes.side_degrees > apart) return false;
      const float way = float(int8_t(way_));
      const float up = way * At<float>(mine) - kPes.ahead_of_spot;
      if (up > way * At<float>(team_ + kTeamSpot + nth * 12) + more_room) return false;
    } else if (mode_ == 1) {
      OrderHisMark(him, nth, action);
    }
    Ask(pes_fn_140A42940, team_, nth, 52);
    At<uint16_t>(team_ + kTeamPressKind + nth * 2) = uint16_t(mode_);
    return true;
  }

  // Degrees, seen from the man, between the third man and the mate.
  float Apart3(uint32_t him, uint64_t& mine) {
    const uint64_t third = Motion(third_);
    Vec3 third_at = At<Vec3>(third + kPlace);
    mine = Motion(him) + kPlace;
    float to_third = 0, to_mate = 0;
    Ask(pes_fn_140439E50, AddressOf(to_third), his_ + kPlace, AddressOf(third_at));
    Ask(pes_fn_140439E50, AddressOf(to_mate), his_ + kPlace, mine);
    return Apart(to_mate, to_third);
  }

  // Mode 1: with one of two actions, or a man of theirs who just passed near him, he is given a man.
  void OrderHisMark(uint32_t him, uint32_t nth, int32_t action) {
    uint32_t mark = 255;
    if (action == 54) mark = At<uint32_t>(team_ + kTeamMarks54 + nth * 4);
    else if (action == 61) mark = At<uint32_t>(team_ + kTeamMarks61 + nth * 4);
    if (mark >= kPlayers) {
      const uint64_t event = Ask<uint64_t>(pes_fn_140A3E190, At<uint64_t>(t_.teams + kTeamsBallEvents), 0);
      const uint32_t by = Ask<uint32_t>(pes_fn_140A62EA0, t_.teams, At<uint64_t>(event + 4));
      if (by < kPlayers && uint32_t(by >= 11) != t_.side) {
        const int32_t kind = At<int32_t>(event);
        if ((uint32_t(kind - 1) <= 2 || kind == 16) && kPes.pass_near > Ask<float>(pes_fn_1404C8EA0, analysis_, him, by)) mark = by;
      }
    }
    if (mark < kPlayers) Ask(pes_fn_140A42B90, team_, nth, mark);
  }

  PesState& s_;
  const uint64_t team_;
  const Thought& t_;
  const uint32_t third_, man_, preferred_;
  const int mode_;
  const bool keeps_stay_;
  uint64_t match_ = 0, analysis_ = 0, his_ = 0;
  int32_t wanted_stay_ = 0;
  uint8_t way_ = 0, instructed_ = 0;
  bool ordered_ = false;
};

// (our team, the thought, a third man, the man, a preferred mate, which kind, whether his staying back counts)
void PickASecond(PesState& s) {
  const uint64_t stack = s.gpr[4], team = s.gpr[1], thought = s.gpr[2];
  const uint32_t third = uint32_t(s.gpr[8]), man = uint32_t(s.gpr[9]);
  const uint32_t preferred = At<uint32_t>(stack + 0x28);
  const int mode = At<int32_t>(stack + 0x30);
  const bool keeps = At<uint8_t>(stack + 0x38) != 0;
  s.gpr[4] = stack - kFrame;
  const uint32_t who = Pick(s, team, At<Thought>(thought), third, man, preferred, mode, keeps).Who();
  s.gpr[4] = stack;
  s.gpr[0] = who;
}

}  // namespace

PES_REPLACE_ORDERS_ANSWERS(140633940, PickASecond, 4)
