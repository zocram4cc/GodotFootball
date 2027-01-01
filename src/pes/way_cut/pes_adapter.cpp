// PES's 0x1405276C0: (who asks: the match's AI, the registry, his side; one man; another; the blocker) -> yes or no. The points stay where PES
// keeps them on its stack, as its geometry takes them.
#include <cstdint>

#include "../pes_call.hpp"
#include "../pes_replace.hpp"
#include "../vectors.hpp"
#include "cut.hpp"

#define PES_FUNCTIONS(X)                                                                                                                  \
  X(140A48A30) X(140A48A10) X(141E532D0) X(141E532E0) X(140A6C6D0) X(141E5D4C0) X(140A62140) X(140439E50) X(1415A1780) X(140A8F7C0)    \
  X(140A900E0) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE
#undef PES_FUNCTIONS

namespace {

using pes::At;
using pes::CallFromPesFrame;
using pes::Vec3;
using namespace pes::way_cut;

enum { RAX = 0, RCX = 1, RDX = 2, RSP = 4, R8 = 8, R9 = 9 };

constexpr uint64_t kMatchMain = 0x1436F3DC8, kMainRules = 0x270, kOnPitch = 0x1748;
constexpr uint64_t kAskMatchAi = 0x00, kAskRegistry = 0x08, kAskSide = 0x10;
constexpr uint64_t kDirection = 0x254, kTeamC48 = 0xC48, kRolesFromC48 = 0x3FB8, kTeamsPartner = 0x558;  // +0x558: a man by slot (OPEN)
constexpr uint64_t kBodyPlace = 0x55C, kBodyStepX = 0x574, kBodyStepZ = 0x57C;
constexpr int kRowOfTable = 0xBC;
constexpr uint64_t kRowSwing = 0x18;
// Places in the function's frame.
constexpr uint64_t kToB = 0x30, kFromA = 0x70, kAgain = 0x60, kAgainTo = 0x20, kSoon = 0x40, kScratch = 0x50, kQ = 0x50, kP = 0x80,
                   kNow = 0x90, kBack = 0xA0, kFront = 0xB0, kVelocityBlocker = 0xC0, kVelocityA = 0xD0, kAngle = 0x178;

bool Cuts(PesState& s, uint64_t asker, uint32_t a, uint32_t b, uint32_t blocker) {
  if (blocker > 21) return false;
  const uint64_t match_ai = At<uint64_t>(asker + kAskMatchAi);
  uint64_t main = At<uint64_t>(kMatchMain);
  const uint64_t rules = At<uint64_t>(main + kMainRules);
  const auto block = [&](int side) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A30, At<uint64_t>(kMatchMain), side); };
  const auto body_of = [&](uint32_t man) { return CallFromPesFrame<uint64_t>(s, pes_fn_140A48A10, At<uint64_t>(kMatchMain), man); };
  const uint8_t direction = At<uint8_t>(block(At<int32_t>(asker + kAskSide)) + kDirection);
  const int slot = int(blocker % 11);
  const uint32_t side = At<uint32_t>(asker + kAskSide);
  const uint64_t others = block(side <= 1 && side == 0 ? 1 : 0) + kTeamC48;
  if (At<int32_t>(others + kRolesFromC48 + 4 * slot) == 0) return false;  // not their keeper
  if (At<uint8_t>(rules + kOnPitch + blocker) == 0) return false;

  const auto sp = [&](uint64_t at) { return s.gpr[RSP] + at; };
  const auto point = [&](uint64_t at) -> Vec3& { return At<Vec3>(sp(at)); };
  const auto velocity = [&](uint64_t body, uint64_t out) {
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    CallFromPesFrame(s, pes_fn_140A6C6D0, body, sp(out), kAhead / fps);
  };
  const uint64_t body_a = body_of(a);
  velocity(body_a, kVelocityA);
  const uint64_t body_b = body_of(b), body_c = body_of(blocker);
  velocity(body_c, kVelocityBlocker);
  const int side_a = int32_t(a) >= 11 && int32_t(a) < 22 ? 1 : 0;
  const uint64_t row = CallFromPesFrame<uint64_t>(s, pes_fn_141E5D4C0, At<uint64_t>(asker + kAskRegistry), kRowOfTable);
  const uint8_t ability = CallFromPesFrame<uint8_t>(s, pes_fn_140A62140, match_ai, a, blocker);  // OPEN which ability of the two
  const float earned = Share(float(ability)) * At<float>(row + kRowSwing);

  const auto flat = [&](uint64_t body) {
    const Vec3 at = At<Vec3>(body + kBodyPlace);
    return Vec3{at.x, 0.0f, at.z};
  };
  const float onward = float(int8_t(direction));
  point(kToB) = flat(body_b);
  point(kFromA) = flat(body_a);
  const Vec3 c = flat(body_c);
  point(kFront) = Vec3{Reach(kFrontOfHim, earned) * onward + c.x, 0.0f, c.z};
  point(kBack) = Vec3{c.x - Reach(kBehindHim, earned) * onward, 0.0f, c.z};
  point(kNow) = c;
  // Where a man is a second on.
  const auto second_on = [&](uint64_t body, uint64_t velocity_at) {
    const float fps_z = float(uint32_t(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0)));
    const float z = fps_z * At<float>(sp(velocity_at) + 8) + At<float>(body + kBodyPlace + 8);
    const float fps_x = float(uint32_t(CallFromPesFrame<uint32_t>(s, pes_fn_141E532E0)));
    const float x = fps_x * At<float>(sp(velocity_at)) + At<float>(body + kBodyPlace);
    return Vec3{x, 0.0f, z};
  };
  point(kSoon) = second_on(body_c, kVelocityBlocker);
  point(kAgain) = flat(body_a);
  point(kAgainTo) = second_on(body_a, kVelocityA);

  if (ability < kNoSwingFrom) {
    // Each far end is moved: from the near end, along the bearing between them, by their distance less what the pair earns.
    const auto swing = [&](uint64_t near, uint64_t far, uint64_t out) {
      const uint64_t bearing = CallFromPesFrame<uint64_t>(s, pes_fn_140439E50, sp(out), sp(near), sp(far));
      if (out != kAngle && sp(kAngle) != bearing) At<float>(sp(kAngle)) = At<float>(bearing);
      const Vec3 from = point(near), to = point(far);
      const float dz = from.z - to.z, dx = from.x - to.x;
      const float length = CallFromPesFrame<float>(s, pes_fn_1415A1780, dz * dz + dx * dx) - earned;
      point(far) = from;
      CallFromPesFrame(s, pes_fn_140A8F7C0, sp(far), sp(kAngle), AtLeastShortest(length));
    };
    swing(kFromA, kToB, kAngle);
    swing(kNow, kSoon, kScratch);
    swing(kAgain, kAgainTo, kScratch);
  }
  const auto cross = [&](uint64_t p1, uint64_t p2, uint64_t p3, uint64_t p4) {
    return CallFromPesFrame<bool>(s, pes_fn_140A900E0, sp(p1), sp(p2), sp(p3), sp(p4));
  };
  if (cross(kFromA, kToB, kFront, kBack)) return true;
  if (cross(kAgain, kAgainTo, kFront, kBack)) return true;
  if (cross(kNow, kSoon, kAgain, kAgainTo)) return true;

  const uint64_t team = block(side_a);
  const uint32_t partner = At<uint32_t>(team + kTeamsPartner + 4 * slot);
  if (partner > 21) return false;
  // The line from the partner to the blocker, as they stand: PES asks their places zero seconds on.
  const auto placed = [&](uint32_t man) {
    const float fps = CallFromPesFrame<float>(s, pes_fn_141E532D0);
    const float frames = float(uint32_t(int64_t(fps * 0.0f + 0.5f)));
    const uint64_t body = body_of(man);
    const float z = frames * At<float>(body + kBodyStepZ) + At<float>(body + kBodyPlace + 8);
    const float x = frames * At<float>(body + kBodyStepX) + At<float>(body + kBodyPlace);
    return Vec3{x, 0.0f, z};
  };
  const Vec3 p = placed(partner), q = placed(blocker);
  if (p.z != q.z || p.x != q.x) static_cast<void>(CallFromPesFrame<float>(s, pes_fn_140A92D40, p.x - q.x, p.z - q.z));
  point(kQ) = q;
  point(kP) = p;
  return cross(kFromA, kToB, kQ, kP);
}

void WayCut(PesState& s) {
  const uint64_t asker = s.gpr[RCX];
  const uint32_t a = uint32_t(s.gpr[RDX]), b = uint32_t(s.gpr[R8]), blocker = uint32_t(s.gpr[R9]);
  s.gpr[RSP] -= 0x158;
  const bool yes = Cuts(s, asker, a, b, blocker);
  s.gpr[RSP] += 0x158;
  s.gpr[RAX] = yes;
}

}  // namespace

PES_REPLACE_ANSWERS(1405276C0, WayCut, 1)
