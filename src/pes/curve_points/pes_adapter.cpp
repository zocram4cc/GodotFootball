// Between PES's match and rules.hpp: 0x140A750A0 (a path). Its curve is at +0x120, pieces of 36 bytes: first point, .., +0x18 length.
#include <cmath>
#include <cstdint>

#include "../defence_match.hpp"
#include "../pes_replace.hpp"
#include "rules.hpp"

#define PES_FUNCTIONS(X) X(140A94950) X(140A94540) X(140A92D40)
#define DECLARE(va) void pes_fn_##va(PesState& s);
PES_FUNCTIONS(DECLARE)
#undef DECLARE

namespace {

using namespace pes::defence;
using namespace pes::curve_points;
using pes::At;
using pes::Call;

enum { RCX = 1, RSP = 4 };

constexpr uint64_t kCurve = 0x120, kPieces = 0x2D4, kPieceBytes = 36, kPieceLength = 0x18;
constexpr uint64_t kUsed = 3, kCount = 4, kEnd = 8, kLength = 0x14, kPoints = 0x18, kStartsAtFirst = 0x108, kPointOfPiece = 0x109, kTotal = 0x3F0, kEnds = 0x3F4;
constexpr float kDegrees = 57.2957763671875f, kTurn_rad = 6.2831854820251465f;

float Way(PesState& s, const Vec3& from, const Vec3& to) {
  if (to.z == from.z && to.x == from.x) return 0.f;
  float radians = Call<float>(s, pes_fn_140A92D40, to.x - from.x, to.z - from.z);
  if (0.f > radians) radians += kTurn_rad;
  return radians * kDegrees;
}

void Cut(PesState& s, uint64_t path) {
  const Numbers& n = kNumbers;
  const uint64_t curve = path + kCurve;
  Call(s, pes_fn_140A94950, curve);
  const int ends = At<uint8_t>(path + kEnds);
  const auto piece = [&](int i) -> uint64_t { return i < At<uint8_t>(curve + kPieces) ? curve + kPieceBytes * i : 0; };

  // Where along the curve (0..1) each end lies.
  float t[n.most_points + 1] = {};
  const float total = At<float>(path + kTotal);
  if (ends > 0) t[ends - 1] = 1.f;  // with no ends PES writes under its array, into scratch it never reads
  float so_far = At<float>(piece(0) + kPieceLength) + 0.f;
  for (int i = 1; i < ends - 1; ++i) {
    t[i] = so_far / total;
    so_far += At<float>(piece(i) + kPieceLength);
  }

  uint8_t spare = uint8_t(n.most_points - 1 - ends);
  const int share = (n.most_points - ends) / (ends - 1);
  int budget = 0, points = 0;
  Vec3 last{}, next{};
  for (int i = 0; i < ends; ++i) {
    At<uint8_t>(path + kPointOfPiece + i) = uint8_t(points);
    const float from = t[i];
    Vec3 room;
    last = At<Vec3>(Call<uint64_t>(s, pes_fn_140A94540, curve, AddressOf(room), from));
    At<Vec3>(path + kPoints + 12 * points) = last;
    ++points;
    if (i >= int(At<uint8_t>(path + kEnds)) - 1 || spare == 0) continue;
    const float to = t[i + 1];
    const float length = At<float>(piece(i) + kPieceLength);
    budget += share;
    next = At<Vec3>(piece(i + 1));
    const float way = Way(s, last, next);
    const int parts = Parts(length);
    if (parts == 0) continue;
    const int steps = parts <= budget ? parts : budget;
    const float step = (to - from) / float(steps);
    for (int k = 0; k < steps - 1;) {
      ++k;
      Vec3 here;
      next = At<Vec3>(Call<uint64_t>(s, pes_fn_140A94540, curve, AddressOf(here), float(k) * step + from));
      if (!Bends(way, Way(s, last, next))) continue;
      At<Vec3>(path + kPoints + 12 * points) = next;
      ++points;
      last = next;
      if (--spare == 0) break;
    }
  }

  At<uint8_t>(path + kUsed) = 1;
  const int count = uint8_t(points);
  At<uint8_t>(path + kCount) = uint8_t(points);
  At<int32_t>(path + kLength) = 0;
  float length = 0.f;
  for (int k = 1; k < count; ++k) {
    const Vec3& a = At<Vec3>(path + kPoints + 12 * (k - 1));
    const Vec3& b = At<Vec3>(path + kPoints + 12 * k);
    const float dz = a.z - b.z, dx = a.x - b.x;
    length += std::sqrt(dz * dz + dx * dx);
    At<float>(path + kLength) = length;
  }
  At<uint8_t>(path + kStartsAtFirst) = At<uint8_t>(path + kPointOfPiece) < 1;
  At<Vec3>(path + kEnd) = At<Vec3>(path + kPoints + 12 * (count - 1));
  At<int32_t>(path + kEnd + 4) = 0;
}

void CutTheCurve(PesState& s) {
  constexpr uint64_t kBelow = 0x188;  // two registers and 0x178 bytes
  const uint64_t path = s.gpr[RCX];
  s.gpr[RSP] -= kBelow;
  Cut(s, path);
  s.gpr[RSP] += kBelow;
}

}  // namespace

PES_REPLACE(140A750A0, CutTheCurve, {s.gpr[RCX] + kUsed, kPointOfPiece + 20 - kUsed})
