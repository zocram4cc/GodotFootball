// 0x140582E10: walks the ball's course frame by frame and asks PES, at each, whether the man can meet it there in one of three ways,
// whose records lie at +0x1308, +0x131C and +0x1324 of what is filled in (which way is which: OPEN).
#include <bit>
#include <cmath>
#include <cstring>

#include "../carrier_memory.hpp"
#include "../pes_replace.hpp"
#include "search.hpp"

#define PES_FUNCTIONS(X)                                                                                                                \
  X(140A48A10) X(140A57800) X(140A92D40) X(140A3E190) X(141E532D0) X(141E532E0) X(140582CB0) X(140A75BE0) X(140A57720) X(140A57710)     \
  X(140A6C6D0) X(140481B00) X(14043A0A0) X(14043A020) X(140A48A30) X(140584EA0) X(140587920) X(140A489F0) X(14124DAD0) X(140A6D400)     \
  X(1405082A0) X(140508600) X(140A6CF70) X(1406B3C50) X(140581B70) X(140583EB0) X(1405912D0) X(140581D40) X(140584480) X(140587100)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::carrier::AddressOf;
using pes::carrier::Main;
using pes::carrier::Vec3;
using namespace pes::meet_ball;

constexpr uint64_t kBody = 0x55C, kFacing = 0x554, kBodyState = 0x5D0, kBall = 0x40, kField = 0x2AA8, kMatch = 0x270, kFrame = 0x1198;
constexpr uint64_t kCtxAnalysis = 0x18, kCtxCourse = 0xE0, kFirstOfTeam = 0x24840, kTeamBytes = 88, kRankOf = 0xB2;
constexpr uint64_t kEntryBelow = 0x3A8;  // seven registers and 0x370 bytes

// The locals PES's functions are handed the address of.
struct Locals {
  alignas(16) uint8_t first[0x70];   // two records the three askers fill
  alignas(16) uint8_t second[0x200];
  float facing_copy[4];
  float speed[4];
  int32_t at_frame, tries, count_down, zero;
  uint8_t first_way, done, third_way, may_second, may_third, may_first, hurry, hurry_soon, turned;
};

float Bearing(PesState& s, const Vec3& from, const Vec3& to) {
  if (to.z == from.z && to.x == from.x) return 0.0f;
  float radians = CallFromPesFrame<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
  if (0.0f > radians) radians += 6.2831855f;
  return radians * 57.295776f;
}

void Search(PesState& s, uint64_t asked, uint64_t flag, uint64_t who, uint64_t taker, uint64_t out, uint64_t slot) {
  const Numbers& n = kPes;
  const uint64_t context = At<uint64_t>(who + 0x38);
  const auto byte = [&](uint64_t at) -> uint8_t& { return At<uint8_t>(out + at); };
  const auto word = [&](uint64_t at) -> int32_t& { return At<int32_t>(out + at); };
  const auto clear = [&](uint64_t at, size_t size) { std::memset(reinterpret_cast<void*>(out + at), 0, size); };
  const uint64_t settings = At<uint64_t>(Main() + kMatch);
  clear(0x1304, 15);  // 0x1304 .. 0x1312
  clear(0x1314, 6);
  clear(0x131C, 7);
  clear(0x1324, 6);
  clear(0x132C, 13);
  clear(0x133A, 10);
  clear(0x1344, 1);
  clear(0x1348, 12);
  clear(0x1354, 3);
  clear(0x1358, 9);
  clear(0x1364, 14);
  clear(0x1374, 9);
  clear(0x1380, 9);
  word(0x1304) = At<int32_t>(settings + kFrame);
  word(0x1308) = -1;
  word(0x131C) = -1;
  word(0x1324) = -1;
  byte(0x1329) = 0;

  Locals l{};
  l.count_down = -1;
  l.tries = -1;
  const auto man = [&] { return At<int32_t>(who + 4); };
  const uint64_t body = CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, Main(), man());
  const uint32_t team = man() >= 11 && man() < 22 ? 1 : 0;
  const Vec3& mine = At<Vec3>(body + kBody);
  const float facing = At<float>(body + kFacing);
  l.facing_copy[0] = facing;
  const uint64_t ball = At<uint64_t>(Main() + kBall);
  const float to_ball = Bearing(s, mine, At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57800, ball)));
  const uint64_t course = At<uint64_t>(context + kCtxCourse);
  const uint64_t analysis = At<uint64_t>(context + kCtxAnalysis);
  const uint64_t theirs = analysis + kFirstOfTeam + kTeamBytes * (team ^ 1);  // [+4]: frames the other side's first man needs
  const auto state = [&](uint64_t of) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A3E190, of, 0); };
  const auto rate = [&] { return CallFromPesFrame<float>(s, pes_fn_141E532D0); };
  const auto second = [&] { return CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0); };
  const auto may_start = [&] { return uint32_t(CallFromPesFrame<uint8_t>(s, pes_fn_1405082A0)); };
  const auto ball_at = [&](uint64_t of, uint32_t frame) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A6CF70, of, frame); };

  if (At<uint8_t>(flag) != 0 && At<uint32_t>(state(course) + 4) != team) {
    float wanted = rate() * n.opponents_later_seconds;
    wanted += float(At<int32_t>(asked));
    if (At<float>(theirs + 4) > wanted && At<int32_t>(body + kBodyState) != 62) {
      l.done = 1;
      l.third_way = 1;
    }
  }
  if (CallFromPesFrame<bool>(s, pes_fn_140582CB0, out + 0x1308, AddressOf(l.first_way), body + kBody, who, taker)) byte(0x1311) = 1;
  uint8_t taken = l.first_way;  // whether the first way is settled

  if (taken == 0) {
    const int32_t running = CallFromPesFrame<int32_t>(s, pes_fn_140A75BE0, body);
    const Vec3 velocity = At<Vec3>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57720, ball));
    const float heading = At<float>(CallFromPesFrame<uint64_t>(s, pes_fn_140A57710, ball));
    const float per_frame = 0.6944444179534912f / rate();
    CallFromPesFrame<uint64_t>(s, pes_fn_140A6C6D0, body, AddressOf(l.speed), per_frame);
    const float off_course = CallFromPesFrame<float>(s, pes_fn_140481B00, body + kFacing, heading);
    const float kmh =
        std::sqrt(velocity.y * velocity.y + velocity.x * velocity.x + velocity.z * velocity.z) * 3.5999999046325684f;
    bool look = n.slow_ball_kmh > kmh || off_course > n.off_course_deg;
    if (look && uint32_t(running) <= 1) {
      const float x = l.speed[0], y = l.speed[1], z = l.speed[2];
      float km = rate() * 60.0f;
      km *= 60.0f;
      km /= 1000.0f;
      km *= std::sqrt(y * y + x * x + z * z);
      look = km > 5.0f;
    }
    if (look) {
      if (rate() * n.soon_seconds > At<float>(theirs + 4)) {
        l.hurry_soon = 1;
        l.hurry = 1;
      } else {
        const float turn = std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, facing, to_ball));
        if (HasToHurry(n, At<uint8_t>(taker + 0x19AC) != 0, turn, off_course)) l.hurry = 1;
      }
    }
  }

  const uint64_t field = At<uint64_t>(Main() + kField);
  CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, Main(), team);
  l.zero = 0;
  if (CallFromPesFrame<bool>(s, pes_fn_140584EA0, out + 0x131C, AddressOf(l.done), AddressOf(l.zero), who)) byte(0x1321) = 1;
  if (CallFromPesFrame<bool>(s, pes_fn_140587920, AddressOf(l.third_way), who, body + kBody)) byte(0x1328) = 1;
  if (taken == 1 && l.done == 1 && l.third_way == 1) return;

  const uint64_t plan = CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man());
  const uint64_t skill = CallFromPesFrame<uint64_t>(s, pes_fn_14124DAD0, plan);
  const float share = float(At<uint8_t>(skill + 0x31)) / 180.0f;
  float highest = 100.0f, lowest = -100.0f;
  if (word(0x1394) > 0) {
    if (byte(0x1391) != 0) highest = CallFromPesFrame<float>(s, pes_fn_140A6D400, 4, share);
    if (byte(0x1392) != 0) lowest = CallFromPesFrame<float>(s, pes_fn_140A6D400, 2, share);
  }
  bool late = false;  // asked for less than half a second ago: the first way is not looked for again
  if (At<uint8_t>(flag) == 0) {
    const uint32_t half = second() >> 1;
    late = At<int32_t>(asked) < int32_t(half);
  }
  if (!late) {
    if (may_start() != 0) {
      int32_t frame = 0;
      do {
        if (byte(0x1329) == 1 || CallFromPesFrame<bool>(s, pes_fn_140508600, context, man(), frame)) {
          if (At<int32_t>(state(course) + 0x1C) != 6) {
            taken = l.first_way = l.done = 1;
            byte(0x1329) = 1;
            word(0x132C) = frame;
            const uint64_t there = ball_at(ball, uint32_t(frame));
            if (2.0f > At<float>(there + 4)) return;
            if (l.third_way != 0) return;
          }
        }
        ++frame;
      } while (frame < int32_t(may_start()));
    }
  }

  l.may_first = l.may_second = l.may_third = 1;
  float urgency = 0.0f;
  if (uint32_t(man()) <= 21) {
    const int32_t m = man();
    const int32_t base = m < 0 ? 0 : m < 11 ? 0 : 11;
    const uint64_t lists = analysis + kFirstOfTeam;
    urgency = At<float>(lists + 8 * uint64_t(At<uint8_t>(lists + m + kRankOf) + base) + 4);
  }
  uint8_t again_first = 0, again_second = 0;
  uint8_t& third_found = At<uint8_t>(slot);  // PES keeps it in its fifth argument's place
  third_found = 0;
  CallFromPesFrame<uint64_t>(s, pes_fn_1406B3C50, AddressOf(l.first));
  CallFromPesFrame<uint64_t>(s, pes_fn_140581B70, AddressOf(l.second));
  int32_t frames = At<int32_t>(asked);
  if (frames == 0) {
    const uint32_t quarter = second() >> 2;
    frames = int32_t(may_start() + quarter);
  } else if (At<int32_t>(state(course) + 0x1C) != 6) {
    frames = int32_t(uint32_t(frames) + (second() >> 1));
    if (frames >= 250) frames = 249;
  }
  const float a_second = float(second());
  l.second[0x78] = a_second > At<float>(theirs + 4);
  uint32_t frame = may_start();
  if (frame >= uint32_t(frames)) return;

  const auto a_field = [&](int at) { return At<int32_t>(AddressOf(l.first) + at); };
  const auto settled = [&] { return a_field(4) == 1 && a_field(0) == 0; };
  do {
    if (l.count_down > 0) l.tries = --l.count_down;

    const uint64_t course_point = ball_at(ball, frame);
    const Vec3& point = At<Vec3>(course_point);
    const float deep = std::fabs(point.x);
    if (deep > At<float>(field)) break;
    if (At<float>(field + 0x18) > deep || std::fabs(point.z) > At<float>(field + 0x1C) || point.y > highest || lowest > point.y)
      continue;
    if (point.z != mine.z || point.x != mine.x) CallFromPesFrame<float>(s, pes_fn_140A92D40, point.x - mine.x, point.z - mine.z);

    uint8_t not_taken = 0, second_open = 0, high = 0;
    if (taken == 0) {
      CallFromPesFrame<uint64_t>(s, pes_fn_140A489F0, Main(), man());
      const uint64_t there = ball_at(At<uint64_t>(Main() + kBall), frame);
      const float bearing = Bearing(s, mine, At<Vec3>(there));
      if (std::fabs(CallFromPesFrame<float>(s, pes_fn_14043A0A0, facing, bearing)) > n.behind_him_deg) {
        if (word(0x1308) > -1) taken = 1;
        l.first_way = taken;
      }
      not_taken = 1;
    }
    l.turned = 0;
    if (l.done == 0) {
      l.at_frame = int32_t(frame);
      second_open = CallFromPesFrame<bool>(s, pes_fn_140583EB0, AddressOf(l.done), out + 0x131C, AddressOf(l.turned),
                                           AddressOf(l.at_frame), who, body + kBody, share, AddressOf(l.facing_copy));
    }
    if (l.third_way == 0) {
      const uint64_t there = ball_at(At<uint64_t>(Main() + kBall), frame);
      high = !(CallFromPesFrame<float>(s, pes_fn_140A6D400, 2, share) > At<float>(there + 4));
    }

    uint8_t first_taken = taken;
    if (!late && (byte(0x1329) == 1 || CallFromPesFrame<bool>(s, pes_fn_140508600, context, man(), frame)) &&
        At<int32_t>(state(At<uint64_t>(context + kCtxCourse)) + 0x1C) != 6) {
      if (byte(0x1329) == 0) word(0x132C) = int32_t(frame);
      first_taken = taken = l.first_way = 1;
      byte(0x1329) = 1;
      if (l.may_first == 0 && word(0x1308) >= 0) {
        byte(0x1311) = 1;
        byte(0x1329) = 0;
      }
      l.done = 1;
      if (l.may_second == 0) {
        if (word(0x131C) >= 0) {
          byte(0x1321) = 1;
          byte(0x1329) = 0;
        }
      } else if (frame < (second() * 5) >> 3) {
        if (frame - uint32_t(word(0x132C)) < second() / 10 &&
            point.y > CallFromPesFrame<float>(s, pes_fn_140A6D400, 2, share)) {
          byte(0x1322) = 1;
          l.done = 0;
        }
      }
      const uint8_t still_done = l.done;
      l.third_way = 1;
      if (l.may_third == 0 && word(0x1324) >= 0) {
        byte(0x1328) = 1;
        byte(0x1329) = 0;
      }
      if (still_done != 0) break;
    }

    const uint64_t at_ball = ball_at(ball, frame);
    const float bearing = Bearing(s, mine, At<Vec3>(at_ball));
    const int32_t zone = Zone(n, CallFromPesFrame<float>(s, pes_fn_14043A020, bearing, body + kFacing));
    const auto can = [&](int32_t way, uint8_t early, uint8_t other) {
      return CallFromPesFrame<bool>(s, pes_fn_1405912D0, who, urgency, man(), at_ball, frame, way, early, zone, other);
    };

    if (first_taken == 0 && not_taken != 0) {
      uint8_t kinds = 0;
      if (l.hurry != 1 || can(56, 1, 0)) kinds = 2;
      if (can(56, 0, 0)) ++kinds;
      if (can(56, 0, 1)) kinds = uint8_t(kinds + 4);
      const uint8_t asked_kinds = again_first == 0 ? kinds : 0;
      again_first = 0;
      if (asked_kinds != 3) {
        l.at_frame = int32_t(frame);
        std::memcpy(l.speed, &mine, sizeof(Vec3));
        const bool yes = CallFromPesFrame<bool>(
            s, pes_fn_140581D40, AddressOf(l.first_way), out + 0x1310, out + 0x1312, AddressOf(l.first), AddressOf(l.second),
            out + 0x1308, out + 0x130C, AddressOf(l.may_first), out + 0x1314, AddressOf(l.at_frame), 0, who, AddressOf(l.hurry),
            l.hurry_soon, AddressOf(l.speed), AddressOf(l.facing_copy), asked_kinds);
        taken = l.first_way;
        if (yes) {
          if (taken != 0) byte(0x1311) = 1;
          if (settled()) again_first = 1;
        } else if (taken != 0) {
          byte(0x1311) = 0;
        }
      }
    }

    if (l.done == 0 && second_open != 0) {
      const uint8_t turned_now = l.turned;
      uint8_t kinds = 0;
      if (turned_now != 1 || can(60, 0, 0)) kinds = 1;
      if (can(58, 0, 0)) kinds = uint8_t(kinds + 2);
      const uint8_t asked_kinds = again_second == 0 ? kinds : 0;
      again_second = 0;
      if (asked_kinds != 3) {
        l.at_frame = int32_t(frame);
        const bool yes = CallFromPesFrame<bool>(
            s, pes_fn_140584480, AddressOf(l.done), out + 0x1320, AddressOf(l.first), AddressOf(l.second), out + 0x131C,
            AddressOf(l.may_second), turned_now, out + 0x1329, AddressOf(l.at_frame), 0, who, body + kBody, AddressOf(l.facing_copy),
            asked_kinds);
        if (yes) {
          if (l.done != 0) byte(0x1321) = 1;
          if (settled()) again_second = 1;
        } else if (l.done != 0) {
          byte(0x1321) = 0;
        }
      }
    }

    if (l.third_way == 0 && high != 0) {
      const bool low_one = can(57, 0, 0);
      const uint8_t found_before = third_found;
      third_found = 0;
      // Not while counting down, nor twice running for a plain yes.
      if (l.count_down > 0 || (found_before == 0 && low_one)) continue;
      l.at_frame = int32_t(frame);
      const bool yes = CallFromPesFrame<bool>(s, pes_fn_140587100, AddressOf(l.third_way), AddressOf(l.first), AddressOf(l.second),
                                              out + 0x1324, AddressOf(l.may_third), AddressOf(l.at_frame), 0, who, body + kBody,
                                              AddressOf(l.facing_copy), AddressOf(l.tries));
      if (l.third_way != 0) byte(0x1328) = yes;
      if (yes && settled()) third_found = 1;
      l.count_down = l.tries;
    }
  } while (++frame < uint32_t(frames));

  if (l.may_first == 0) byte(0x1311) = 1;
  if (l.may_second == 0) byte(0x1321) = 1;
  if (l.may_third == 0) byte(0x1328) = 1;
}

// (asked frames, flag, who, taker, out)
void MeetTheBall(PesState& s) {
  enum Register { RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };
  const uint64_t asked = s.gpr[RCX], flag = s.gpr[RDX], who = s.gpr[R8], taker = s.gpr[R9];
  const uint64_t out = s.rd(s.gpr[RSP] + 0x28, 8);
  s.gpr[RSP] -= kEntryBelow;
  Search(s, asked, flag, who, taker, out, s.gpr[RSP] + kEntryBelow + 0x28);
  s.gpr[RSP] += kEntryBelow;
}

}  // namespace

PES_REPLACE(140582E10, MeetTheBall, {s.rd(s.gpr[4] + 0x28, 8) + 0x1304, 0x90}, {s.gpr[4] + 0x28, 1})
