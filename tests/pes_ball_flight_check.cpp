// The ball's flight written by hand against PES's functions on random balls, grounds and constants (pes_replace.hpp's check). It needs the
// layer and PES2021.exe or a dump of it, no match: `pes_ball_flight_check IMAGE [CASES]`. Exit 0: every case left the same bits.
#include <sys/mman.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "os/file.hpp"
#include "pes/ball_flight/flight.hpp"
#include "pes/exe.hpp"
#include "pes/pes_replace.hpp"

PES_LINKS_THE_LAYER

void pes_fn_140876360(PesState& s);
void pes_fn_140876020(PesState& s);
void pes_fn_140876200(PesState& s);

namespace {

using namespace pes::ball_flight;

constexpr uint64_t kImageBase = 0x140000000, kStepsPerSecond = 0x14351AE54, kMatchMain = 0x1436F3DC8, kConstantRegistry = 0x1437F4808;
constexpr float kStep_s = 1.0f / 54.0f;
constexpr int kStepsPerTrack = 20;  // cases of one step for each case of a whole track

std::mt19937 g_random(1);
bool Chance(double p) { return std::bernoulli_distribution(p)(g_random); }
float Between(float low, float high) { return std::uniform_real_distribution<float>(low, high)(g_random); }
float Around(float most) { return Chance(0.15) ? 0.0f : Between(-most, most) * (Chance(0.3) ? 0.05f : 1.0f); }

// Any constants a file could hold, but for those that divide by 0.
void Randomise(BallConstants& tune) {
  for (float* f = &tune.airRegistNormal; f != &tune.stopSpeed + 1; ++f) *f = Between(0.01f, 30.0f);
  for (PerSurface* rates : {&tune.boundRate, &tune.boundToRotationAddRateXZ, &tune.boundToRotationAddRateY, &tune.boundToRotationBaseXZ,
                            &tune.boundToRotationBaseY, &tune.frictionRollRateMax, &tune.frictionRollRateMin, &tune.frictionRollRateStop,
                            &tune.natualBoundA, &tune.rollToSpeedSpeedYRateBase})
    for (float& f : *rates) f = Between(0.1f, 1.0f);
  for (float* f : {&tune.airRegistNormal, &tune.grounderBoundYAdd, &tune.grounderFrictionRate, &tune.nonSpinRate, &tune.rollToSpeedSpeedYMax,
                   &tune.rollToSpeedSpeedYMin, &tune.rollToBoundAdd, &tune.stopSpeed})
    *f = Between(0.1f, 1.0f);
  tune.magnusRate = Between(0.01f, 0.1f);  // more, and some balls spiral off to infinity, where PES's 0s become NaNs and ours do not
  tune.dragSpeedMax = Between(20.0f, 120.0f), tune.dragSpeedMin = Between(5.0f, 100.0f);
  tune.nonSpinMax = Between(20.0f, 120.0f), tune.nonSpinMin = Between(5.0f, 60.0f);
  tune.spinLossOnImpact_pct = Chance(0.5) ? 0 : int(Between(1, 50));
  for (int32_t& n : tune.gounnderprob) n = int(Between(1, 4));
}

void Randomise(BallState& ball) {
  const auto direction = [](float most) { return Vec3{Around(most), Around(most), Around(most)}; };
  ball.position = {Between(-70, 70), Chance(0.4) ? kBallRadius_m : Between(0.0f, Chance(0.5) ? 0.5f : 20.0f), Between(-50, 50)};
  ball.velocity = Chance(0.05) ? Vec3{} : direction(45.0f);
  ball.spin = Chance(0.1) ? Vec3{} : direction(0.3f);
  for (Vec3& w : ball.wobble) w = direction(0.1f);
  ball.wobble_time = Between(-1.0f, 6.0f);
  ball.wobbles = Chance(0.4);
  ball.surface = g_random() % (kSurfaces + 2);
  ball.orientation = {Around(1), Around(1), Around(1), Around(1)};
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) return std::fprintf(stderr, "usage: pes_ball_flight_check IMAGE [CASES]\n"), 2;
  const int cases = argc > 2 ? std::atoi(argv[2]) : 200000;
  std::string error;
  std::FILE* const image = pes::OpenInMemory(argv[1], &error);
  if (!image) return std::fprintf(stderr, "%s\n", error.c_str()), 2;
  if (mmap(reinterpret_cast<void*>(kImageBase), size_t(os::FileSize(image)), PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_FIXED_NOREPLACE, fileno(image), 0) ==
      MAP_FAILED)
    return std::perror("the image's place in memory"), 2;

  // What the ball's code follows out of the image: the match's setting and the constants' registry.
  const auto poke = [](uint64_t at, uint64_t value) { std::memcpy(reinterpret_cast<void*>(at), &value, sizeof value); };
  const auto address = [](const void* p) { return reinterpret_cast<uint64_t>(p); };
  std::vector<uint64_t> main_object(0x100), setting(8), registry(4), entries(8), entry(2);
  std::vector<uint8_t> constants(8 + sizeof(BallConstants));
  poke(kMatchMain, address(main_object.data()));
  main_object[0x2C0 / 8] = address(setting.data());
  poke(kConstantRegistry, address(registry.data()));
  registry[0] = address(entries.data());
  registry[1] = entries.size();
  entries[4] = address(entry.data());
  entry[1] = address(constants.data());
  BallConstants& tune = *reinterpret_cast<BallConstants*>(constants.data() + 8);
  const float steps_per_second = 54.0f;
  std::memcpy(reinterpret_cast<void*>(kStepsPerSecond), &steps_per_second, sizeof steps_per_second);

  std::vector<uint64_t> stack(1 << 18);  // 2 MB
  static PesState s;
  s.mem.flat = reinterpret_cast<uint8_t*>(1);  // every address is itself
  s.mem.flat_base = 1;
  s.mem.flat_size = ~0ULL >> 1;
  BallState ball{};
  std::vector<uint8_t> track(sizeof(BallTrack));
  for (int k = 0; k < cases; ++k) {
    Randomise(tune);
    Randomise(ball);
    reinterpret_cast<uint8_t*>(setting.data())[0x1A] = Chance(0.3) ? 10 : 9;
    for (uint64_t& r : s.gpr) r = (uint64_t(g_random()) << 32) | g_random();
    for (auto& x : s.xmm) x[0] = g_random(), x[1] = g_random();
    uint64_t* const top = stack.data() + stack.size() - 64;
    s.gpr[4] = address(top);
    s.gpr[2] = Chance(0.3), s.gpr[8] = Chance(0.8), s.gpr[9] = address(&ball);
    s.set_x_f32(0, Chance(0.15) ? -kStep_s : kStep_s);
    top[5] = address(&tune), top[6] = Chance(0.2);
    pes_fn_140876360(s);
    if (k % kStepsPerTrack == 0) {
      for (uint8_t& b : track) b = uint8_t(g_random());
      if (Chance(0.5)) reinterpret_cast<BallTrack*>(track.data())->closed = 0;
      if (Chance(0.7)) reinterpret_cast<BallTrack*>(track.data())->bounce[0].y = -1.0f;
      s.gpr[1] = address(&ball), s.gpr[2] = address(track.data());
      Randomise(ball);
      (Chance(0.5) ? pes_fn_140876020 : pes_fn_140876200)(s);
    }
  }
  return pes::ReplacedDiffer() == 0 ? 0 : 1;
}
