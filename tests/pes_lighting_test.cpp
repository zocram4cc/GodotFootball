#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "pes/fpk.hpp"
#include "pes/fox2.hpp"
#include "pes/lighting.hpp"
#include "pes/rpd.hpp"
#include "pes/sky_tables.hpp"
#include "pes/vfs.hpp"

namespace {

// The report's fitted sun anchors (docs/re/pes-re-lighting.md §3.3): the 4cc
// st071 rig (lat 45, lon 90, gmt 1, 2019-03-06, 17:30, north 90): the model
// (0.5672, 0.7051, −0.4256) vs the observed (0.56439, 0.70551, −0.42862).
pes::Atmosphere LiveAtmosphere() {
  return pes::Atmosphere{.northAngle = 90, .latitude = 45, .longitude = 90, .gmtTimeDifference = 1, .year = 2019, .month = 3,
      .day = 6};
}

// Read in a live match on such a rig. The sun is 45 degrees below the horizon there: this is PES's moon.
TEST(LightingSun, LightIsOppositeTheSunBelowTheHorizon) {
  const pes::Vec3 toLight = pes::KeyLightToDirection(LiveAtmosphere(), 17, 30);
  EXPECT_NEAR(toLight.x, 0.56439, 1e-4);
  EXPECT_NEAR(toLight.y, 0.70551, 1e-4);
  EXPECT_NEAR(toLight.z, -0.42862, 1e-4);
  EXPECT_LT(pes::SunToDirection(LiveAtmosphere(), 17, 30).y, 0);
}

TEST(LightingSun, NightSunFadesOut) {
  EXPECT_DOUBLE_EQ(pes::SunHorizonFade({0, -1, 0}), 1.0);  // to-sun overhead
  EXPECT_DOUBLE_EQ(pes::SunHorizonFade({0, 1, 0}), 0.0);   // to-sun nadir
  EXPECT_GT(pes::SunHorizonFade({-0.5672, -0.7051, 0.4256}), 0.99);  // the live point
}

TEST(LightingMerge, SpanReplacesOnlyOverriddenGroups) {
  pes::LightSettings base, span;
  base.sunLux = 150000;
  base.globalFogDensity = 0.03;
  span.overrideAtmosphere = true;
  span.sunLux = 70000;
  const pes::LightSettings m = pes::MergeLightSettings(base, span);
  EXPECT_DOUBLE_EQ(m.sunLux, 70000);
  EXPECT_DOUBLE_EQ(m.globalFogDensity, 0.03);  // no override flag: base kept
  EXPECT_FALSE(m.overrideGlobalFog);
}

// A minimal .atsh: header {1, 0x20, size}, type-name pad, hash-keyed params
// at 0x70 ({u64 hash, u32 0x1c, u32 value}: numDiv 40, numWeathers 2), 40
// times at 0xB0, then 2x40 entries of sh[9][3] (54 B) + light[3] (6 B).
// Entry [0][0]: sh = (1, 2, 4), light = (131008 sat, 1.0, 0.5).
std::vector<uint8_t> MakeAtsh() {
  std::vector<uint8_t> blob(0x150 + 2 * 40 * 60, 0);
  auto w32 = [&](size_t o, uint32_t v) { std::memcpy(blob.data() + o, &v, 4); };
  auto w16 = [&](size_t o, uint16_t v) { std::memcpy(blob.data() + o, &v, 2); };
  auto w64 = [&](size_t o, uint64_t v) { std::memcpy(blob.data() + o, &v, 8); };
  w32(0, 1);
  w32(4, 0x20);
  w32(8, uint32_t(blob.size()));
  w64(0x70, 0x0a4a00100000ull);  // low 48 bits of the numDiv hash
  w32(0x70 + 8, 0x1c);
  w32(0x70 + 12, 40);
  w64(0x80, 0x0a9b00000000ull);  // low 48 bits of the numWeathers hash
  w32(0x80 + 8, 0x1c);
  w32(0x80 + 12, 2);
  for (int k = 0; k < 40; ++k) w32(0xb0 + 4 * k, 2160 * k);
  w16(0x150 + 0, 0x3c00);  // sh[0][0] = 1.0
  w16(0x150 + 2, 0x4000);  // sh[0][0] = 2.0
  w16(0x150 + 4, 0x4400);  // sh[0][0] = 4.0
  w16(0x150 + 54, 0x7fff);  // light[0] red = 0x7FFF (exponent-31 saturation)
  w16(0x150 + 56, 0x3c00);  // light[0] green = 0x3C00 = 1.0
  w16(0x150 + 58, 0x3800);  // light[0] blue = 0x3800 = 0.5
  return blob;
}

TEST(LightingAtsh, NonIeeeHalfDecode) {
  std::string err;
  auto blob = MakeAtsh();
  auto t = pes::ParseAtsh(blob, &err);
  ASSERT_TRUE(t) << err;
  EXPECT_EQ(t->times[0], 0u);
  EXPECT_EQ(t->times[39], 84240u);
  EXPECT_FLOAT_EQ(t->sh[0][0][0].x, 1.0f);
  EXPECT_FLOAT_EQ(t->sh[0][0][0].y, 2.0f);
  EXPECT_FLOAT_EQ(t->sh[0][0][0].z, 4.0f);
  EXPECT_FLOAT_EQ(t->light[0][0].x, 131008.0f);  // exponent-31 saturation
  EXPECT_FLOAT_EQ(t->light[0][0].y, 1.0f);
  EXPECT_FLOAT_EQ(t->light[0][0].z, 0.5f);
  const pes::Vec3 sun = pes::AtshSunColor(*t, false, 0, 0);
  EXPECT_FLOAT_EQ(sun.x, 131008.0f);  // nearest-time entry
}

const pes::PesVfs* Vfs() {
  static pes::PesVfs vfs;
  static bool ready = [] {
    const char* root = std::getenv("PES21_ROOT");
    if (!root) return false;
    std::string err;
    return vfs.Mount(root, &err);
  }();
  return ready ? &vfs : nullptr;
}

// The install's own st002 rig: the mechanism (§2.3 slots, §2.4 merge, §4.2
// proxy enable lists) against the file's own content.
TEST(LightingRig, St002SpansAndGroups) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 2, false, &err);
  ASSERT_TRUE(rig) << err;
  ASSERT_EQ(rig->spans.size(), 9u);
  EXPECT_EQ(rig->SpanForTime(15, 0).name, "TimeSpan1500_day");
  EXPECT_EQ(rig->SpanForTime(15, 30).name, "TimeSpan1500_day");
  EXPECT_EQ(rig->SpanForTime(11, 0).name, "TimeSpan1200");  // before first: clamp
  const pes::TimeSpanSettings& day = rig->SpanForDayNight(false, 0);
  EXPECT_EQ(day.name, "TimeSpan1500_day");
  const pes::TimeSpanSettings& night = rig->SpanForDayNight(true, 1);
  EXPECT_EQ(night.name, "TimeSpan1900_night_w");
  EXPECT_EQ(night.settings.gameExposure.initial, -9);
  EXPECT_DOUBLE_EQ(day.settings.sunLux, 100000);  // span overrideAtmosphere
  // Proxy enable lists (report §4.2): the day spans name the ReflectionProbe
  // subtree; the late spans add the interior-light subtree.
  ASSERT_EQ(day.groups.size(), 1u);
  EXPECT_EQ(day.groups[0], "ReflectionProbe");
  EXPECT_GT(night.groups.size(), 1u);
  EXPECT_EQ(rig->SpanForTime(12, 0).groups, day.groups);
  // The merged global fog applies where spans leave the override off.
  EXPECT_TRUE(day.settings.globalFogEnabled);
}

TEST(LightingRig, St002LightsAndProbes) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 2, false, &err);
  ASSERT_TRUE(rig) << err;
  EXPECT_EQ(rig->lights.size(), 147u);
  EXPECT_EQ(rig->probes.size(), 9u);
  EXPECT_EQ(rig->globalLights.size(), 10u);
  const pes::RigLight* pitch = nullptr;
  for (const auto& l : rig->lights)
    if (l.name == "SL_F_Pitch0002") pitch = &l;
  ASSERT_NE(pitch, nullptr);
  EXPECT_TRUE(pitch->spot);
  EXPECT_DOUBLE_EQ(pitch->lumen, 8000000);
  EXPECT_DOUBLE_EQ(pitch->outerRange, 180);
  EXPECT_DOUBLE_EQ(pitch->umbraAngle, 110);
  EXPECT_FALSE(pitch->castShadow);
  EXPECT_TRUE(pitch->hasSpecular);
  ASSERT_FALSE(pitch->groups.empty());
  EXPECT_EQ(pitch->groups.front(), "Light_Pich");
  const pes::RigProbe* rp = nullptr;
  for (const auto& p : rig->probes)
    if (p.name == "RP_F_Stnd0000") rp = &p;
  ASSERT_NE(rp, nullptr);
  EXPECT_GT(rp->box.x, 200);  // 250x55x70
  EXPECT_DOUBLE_EQ(rp->capture.x, rp->origin.x);
}

// The .atsh beside the st002 af rig: noon direct light ≈ sunLux ×
// transmittance (report Part B §9), moon at night = moonColor.
TEST(LightingRig, St002AtshSunAndMoon) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto atsh = pes::LoadAtsh(*Vfs(), 2, false, &err);
  ASSERT_TRUE(atsh) << err;
  const pes::Vec3 noon = pes::AtshSunColor(*atsh, false, 12, 0);
  EXPECT_GT(noon.x, 80000);  // daytime sun, red saturated at 131008
  EXPECT_LT(noon.x, 200000);
  const pes::Vec3 midnight = pes::AtshSunColor(*atsh, false, 0, 0);
  EXPECT_NEAR(midnight.x, 0.996, 0.01);  // moonColor
}

// The st002 rig's plugin group (docs/re/pes-re-lighting.md Part C §2): the adaptation speed is
// per rig.
TEST(LightingRig, St002PluginSettings) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 2, false, &err);
  ASSERT_TRUE(rig) << err;
  // The rig's one PesPluginSettings: this install's af file reads this value
  // (the report's survey row for st002 differs; the file is authoritative).
  EXPECT_NEAR(rig->plugin.tonemapSpeed, 10, 1e-6);
}

// PES's sun in capture seq28042 (0x2282A40): stadium 33's fine rig at 17:30 on 6 March 2019, span 15:00.
TEST(LightingSun, Stadium33SunIsPesRow) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 33, false, &err);
  auto atsh = pes::LoadAtsh(*Vfs(), 33, false, &err);
  ASSERT_TRUE(rig && atsh) << err;
  const pes::TimeSpanSettings& span = rig->SpanForTime(15, 0);
  if (std::abs(rig->atmosphere.latitude - 40.322) > 1e-3 || span.settings.dateTimeHour != 17)
    GTEST_SKIP() << "another rig is installed for stadium 33";
  const pes::Vec3 d = pes::SunToDirection(rig->atmosphere, 17, 30);
  EXPECT_NEAR(d.x, 0.390438, 2e-6);
  EXPECT_NEAR(d.y, 0.305817, 2e-6);
  EXPECT_NEAR(d.z, 0.868351, 2e-6);
  const pes::Vec3 c = pes::SunColour(span.settings, &*atsh, false, 17, 30);
  EXPECT_NEAR(c.x, 3402.266, 0.1);
  EXPECT_NEAR(c.y, 2489.565, 0.1);
  EXPECT_NEAR(c.z, 1233.634, 0.1);
}

// PES blends the two sky rows around the time; the last row of the day runs on into the first.
TEST(LightingSky, SkyRowIsBlendedBetweenItsTwoTimes) {
  pes::AtshTable t;
  for (int k = 0; k < 40; ++k) {
    t.times[k] = uint32_t(k * 2160);
    t.sh[0][k][0] = {float(k), 0, 0};
  }
  EXPECT_NEAR(pes::AtshSkySh(t, false, 17, 30)[0].x, 29 + 1.0 / 6, 1e-4);
  EXPECT_NEAR(pes::AtshSkySh(t, false, 23, 42)[0].x, 39.0 / 2, 1e-3);
}

// What the meter counts for bare sky, in PES's memory at night (18:00, a rig that takes 0.4 of the sky): 450.8, from this row.
TEST(LightingSky, MeterCountsTheEvenPartOfTheSky) {
  std::array<pes::Vec3, 9> sh{};
  sh[0] = {3634, 4060, 4436};
  sh[2] = {1000, 1000, 1000};
  pes::Atmosphere atmosphere;
  atmosphere.daySkyAmbientScale = 0.4;
  EXPECT_NEAR(pes::SkyMeterLuminance(sh, atmosphere), 450.8, 0.5);
  atmosphere.skyLightLuminanceScale = 0.5;
  EXPECT_NEAR(pes::SkyMeterLuminance(sh, atmosphere), 225.4, 0.25);
}

// The quadratic form gives the SH basis back: a sky lit from above is brighter for a normal that points up.
TEST(LightingSky, SkyIrradianceEvaluatesTheRowForANormal) {
  std::array<pes::Vec3, 9> sh{};
  sh[0] = {1, 2, 4};
  sh[2] = {1, 0, 0};
  const auto m = pes::SkyIrradiance(sh, 0.5);
  const auto at = [&](int c, float x, float y, float z) {
    const float v[4] = {-x, -z, y, 1};
    float e = 0;
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) e += v[i] * m[c][i][j] * v[j];
    return e;
  };
  EXPECT_NEAR(at(0, 0, 1, 0), 0.5 * (0.282094806 + 0.488602519), 1e-6);
  EXPECT_NEAR(at(0, 0, -1, 0), 0.5 * (0.282094806 - 0.488602519), 1e-6);
  EXPECT_NEAR(at(2, 1, 0, 0), 0.5 * 4 * 0.282094806, 1e-6);
}

// The rig must carry the file's own TppAtmosphere.skyColorSunScale: compared with the property
// read here straight from the fox2, not through the rig parser.
TEST(LightingRig, SkyColorSunScaleIsTheTppAtmosphereProperty) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 21, false, &err);
  ASSERT_TRUE(rig) << err;
  auto blob = Vfs()->Read(pes::LightRigPath(21, false), &err);
  ASSERT_TRUE(blob) << err;
  auto fpkd = pes::FpkArchive::Parse(*blob, &err);
  ASSERT_TRUE(fpkd) << err;
  std::optional<pes::Fox2File> fox2;
  for (const auto& e : fpkd->entries)
    if (e.path.size() > 5 && e.path.compare(e.path.size() - 5, 5, ".fox2") == 0) {
      fox2 = pes::ParseFox2(std::span<const uint8_t>(blob->data() + e.offset, e.size), &err);
      break;
    }
  ASSERT_TRUE(fox2) << err;
  const pes::Fox2Entity* atmo = nullptr;
  for (const auto& e : fox2->entities)
    if (e.className == "TppAtmosphere") atmo = &e;
  ASSERT_NE(atmo, nullptr);
  const pes::Fox2Property* p = atmo->Find("skyColorSunScale");
  ASSERT_TRUE(p && !p->values.empty());
  EXPECT_DOUBLE_EQ(rig->atmosphere.skyColorSunScale, p->values[0].d);
}
// The sky shader's sun and moon/airglow intensities are lux·π·skyColorSunScale (sun-radiance §1.2,
// §1.6; pes-re-lighting Part B §10). The live day frame's moon slot reads 0.6283 = moonLux·π·0.2, so
// the span's skyLightSunScale is not part of them.
TEST(LightingSky, SkyScalesAreLuxPiSkyColorScale) {
  pes::LightSettings s{.sunLux = 150000, .moonLux = 1, .skyLightSunScale = 0.1};  // must not be used
  pes::Atmosphere atmo;
  atmo.skyColorSunScale = 0.2, atmo.starLight = 1;
  const pes::SkyIntensities k = pes::SkyRadianceScales(s, atmo, {0, 1, 0});
  EXPECT_NEAR(k.sun, 150000 * M_PI * 0.2, 1e-6 * k.sun);
  EXPECT_NEAR(k.star, M_PI * 0.2, 1e-9);
  const pes::SkyIntensities night = pes::SkyRadianceScales(s, atmo, {0, -1, 0});
  EXPECT_NEAR(night.sun, 0.62832, 1e-5);  // live, sun down: the moon's 1 lux
  EXPECT_DOUBLE_EQ(night.to_light.y, 1);
}

// Stadium 21's rig puts the sun deep below the horizon at 15:00 (its longitude is 90 degrees east, its clock Europe's), so the moon lights
// the sky; the running game had 0.62832 there.
TEST(LightingRig, St021SkyIsLitByTheMoon) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  auto rig = pes::LoadLightRig(*Vfs(), 21, false, &err);
  ASSERT_TRUE(rig) << err;
  const pes::SkyIntensities k = pes::SkyRadianceScales(rig->SpanForTime(15, 0).settings, rig->atmosphere, pes::SunToDirection(rig->atmosphere, 15, 0));
  EXPECT_NEAR(k.sun, 0.62832, 1e-5);
  EXPECT_NEAR(k.star, 0.62832, 1e-5);
}

// 0x141941C40: bits 1 and 3 of localFlags together make the sun a light; the rain's rig of stadium 29 has bit 3 clear.
TEST(LightingRig, NoSunLightInTheRain) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  const auto fine = pes::LoadLightRig(*Vfs(), 29, false, &err), rain = pes::LoadLightRig(*Vfs(), 29, true, &err);
  ASSERT_TRUE(fine && rain) << err;
  EXPECT_TRUE(fine->atmosphere.HasSunLight());
  EXPECT_FALSE(rain->atmosphere.HasSunLight());
}

// 0x14168DA20: a lamp's temperature turns its colour, not its luminance.
TEST(Lamp, TemperatureKeepsTheLuminance) {
  const auto luminance = [](const pes::Vec3& c) { return 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z; };
  pes::RigLight lamp;
  lamp.lumen = 1000;
  lamp.umbraAngle = 110, lamp.penumbraAngle = 0, lamp.attenuationExponent = 1.2;  // a floodlight: fills 1.2179 sr
  const pes::Vec3 white = pes::LampLight(lamp);
  EXPECT_NEAR(white.x, white.y, 1e-9);
  EXPECT_NEAR(white.z, white.y, 1e-9);
  EXPECT_NEAR(luminance(white), 1000 / 3.14159265 / 1.2179, 6);
  lamp.temperature = 10000;
  const pes::Vec3 cold = pes::LampLight(lamp);
  EXPECT_GT(cold.z, 1.2 * cold.x);
  EXPECT_NEAR(luminance(cold), luminance(white), 15);
}

// PES's own numbers, out of its memory at stadium 54 and 29.
TEST(Lamp, LightIsSpreadOverTheCone) {
  pes::RigLight lamp;
  lamp.temperature = 6500, lamp.lumen = 8e6, lamp.powerScale = 0.8;
  lamp.umbraAngle = 110, lamp.penumbraAngle = 0, lamp.attenuationExponent = 1.2;
  EXPECT_NEAR(pes::LampLight(lamp).y, 1645600, 50);
  lamp.penumbraAngle = 1;
  EXPECT_NEAR(pes::LampLight(lamp).y, 1645400, 50);
}

// The corner of a cone that is flat within its penumbra is rounded off; the floodlights have none.
TEST(Lamp, FittedConeIsPes) {
  for (const auto [umbra, penumbra, exponent] : {std::array{110.0, 0.0, 1.2}, {90.0, 0.0, 1.2}, {60.0, 20.0, 3.0}, {80.0, 15.0, 3.0}, {23.0, 20.0, 3.0}, {179.5, 0.0, 1.5}}) {
    pes::RigLight lamp;
    lamp.umbraAngle = umbra, lamp.penumbraAngle = penumbra, lamp.attenuationExponent = exponent;
    const pes::LampCone cone = pes::FitCone(lamp);
    const auto cosine = [](double degrees) { return std::cos(degrees * 3.14159265358979 / 180); };
    for (double a = 0; a <= umbra / 2; a += umbra / 200) {
      const double pes = std::pow(std::clamp((cosine(a) - cosine(umbra / 2)) / (cosine(penumbra / 2) - cosine(umbra / 2)), 0.0, 1.0), exponent);
      const double ours = std::max(0.0, 1 - std::pow((1 - cosine(a)) / (1 - cosine(cone.halfAngle)), cone.exponent));
      EXPECT_NEAR(ours, pes, penumbra > 0 ? 0.17 : 0.07) << umbra << " at " << a;
    }
  }
}

// Every probe of stadium 54's rain rig has a baked cubemap for each of the rig's time spans: the names are what key them.
TEST(ProbeCubes, EveryProbeHasACubeForEverySpan) {
  if (!Vfs()) GTEST_SKIP() << "PES21_ROOT not set";
  std::string err;
  const auto rig = pes::LoadLightRig(*Vfs(), 54, true, &err);
  ASSERT_TRUE(rig) << err;
  std::string path = pes::LightRigPath(54, true);
  path.pop_back();
  const auto pack = Vfs()->Read(path, &err);
  ASSERT_TRUE(pack) << err;
  const pes::ProbeCubes cubes = pes::ParseProbeCubes(*pack, &err);
  ASSERT_FALSE(cubes.cubes.empty()) << err;
  for (const auto& span : rig->spans)
    for (const auto& probe : rig->probes) {
      const pes::ProbeCube* cube = cubes.Find(probe.name, span.name);
      ASSERT_NE(cube, nullptr) << probe.name << " " << span.name;
      EXPECT_EQ(cubes.Face(*cube, 5).data() + cubes.Face(*cube, 5).size(), cubes.file.data() + cube->offset + 6 * cubes.Face(*cube, 0).size());
    }
}

// ---- PES's sky table against a brute-force Monte Carlo of the same atmosphere --------------

constexpr double PI_D = 3.14159265358979, RG = 6360, RT = 6420, CAMERA_R = 6360.01;
struct D3 {
  double x, y, z;
};
D3 Add(D3 a, D3 b, double k = 1) { return {a.x + b.x * k, a.y + b.y * k, a.z + b.z * k}; }
double Dot(D3 a, D3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// The clear set of st002 / st054 (Part B §10), planet centre at the origin, z through the camera.
struct BruteSky {
  double betaR[3] = {0.0058, 0.0135, 0.0331}, betaM = 0.004, hR = 4, hM = 1.2, g = 0.8;
  D3 sun;
  std::mt19937 random{1};
  double Uniform() { return std::uniform_real_distribution<double>(0, 1)(random); }

  double RayEnd(D3 p, D3 v, bool* ground) const {
    const double b = Dot(p, v), c = Dot(p, p);
    const double g2 = b * b - c + RG * RG;
    *ground = g2 >= 0 && -b - std::sqrt(g2) > 0;
    return *ground ? -b - std::sqrt(g2) : -b + std::sqrt(std::max(b * b - c + RT * RT, 0.0));
  }
  std::array<double, 3> Through(D3 p, D3 v, double d) const {
    const int steps = 12;
    // steps crowd toward p, where the air is thickest
    double depthR = 0, depthM = 0, last = 0;
    for (int i = 1; i <= steps; i++) {
      const double t = d * (double(i) / steps) * (double(i) / steps);
      const D3 q = Add(p, v, (t + last) / 2);
      const double altitude = std::max(std::sqrt(Dot(q, q)) - RG, 0.0);
      depthR += std::exp(-altitude / hR) * (t - last);
      depthM += std::exp(-altitude / hM) * (t - last);
      last = t;
    }
    std::array<double, 3> out;
    for (int c = 0; c < 3; c++) out[c] = std::exp(-(betaR[c] * depthR + betaM / 0.9 * depthM));
    return out;
  }
  std::array<double, 3> Sunlight(D3 p) const {
    bool ground = false;
    const double d = RayEnd(p, sun, &ground);
    return ground ? std::array<double, 3>{} : Through(p, sun, d);
  }
  D3 Sphere() {
    const double z = 2 * Uniform() - 1, a = 2 * PI_D * Uniform(), s = std::sqrt(1 - z * z);
    return {s * std::cos(a), s * std::sin(a), z};
  }
  // Radiance seen from p along v of light scattered `order` times (a ground bounce is one).
  std::array<double, 3> Radiance(int order, D3 p, D3 v) {
    bool ground = false;
    const double end = RayEnd(p, v, &ground);
    // distance drawn with density 1 / ((t + 5) ln(1 + end / 5)): more points near the eye
    const double span = std::log1p(end / 5);
    const double t = 5 * std::expm1(Uniform() * span);
    const double weight = (t + 5) * span;
    const D3 q = Add(p, v, t);
    const double altitude = std::max(std::sqrt(Dot(q, q)) - RG, 0.0);
    const std::array<double, 3> view = Through(p, v, t);
    const D3 from = order == 1 ? sun : Sphere();
    const std::array<double, 3> incoming = order == 1 ? Sunlight(q) : Incoming(order - 1, q, from);
    const double nu = Dot(v, from);
    const double phaseR = 3 / (16 * PI_D) * (1 + nu * nu);
    const double phaseM = 3 / (8 * PI_D) * (1 - g * g) * (1 + nu * nu) / ((2 + g * g) * std::pow(1 + g * g - 2 * g * nu, 1.5));
    const double sphere = order == 1 ? 1 : 4 * PI_D;
    std::array<double, 3> out;
    for (int c = 0; c < 3; c++) {
      const double scatter = betaR[c] * std::exp(-altitude / hR) * phaseR + betaM * std::exp(-altitude / hM) * phaseM;
      out[c] = view[c] * scatter * incoming[c] * sphere * weight;
    }
    return out;
  }
  // Light of the given order arriving at q from direction w, the ground's reflection included.
  std::array<double, 3> Incoming(int order, D3 q, D3 w) {
    std::array<double, 3> out = Radiance(order, q, w);
    bool ground = false;
    const double end = RayEnd(q, w, &ground);
    if (!ground) return out;
    const D3 hit = Add(q, w, end);
    const double r = std::sqrt(Dot(hit, hit));
    const D3 up = {hit.x / r, hit.y / r, hit.z / r};
    const D3 lifted = Add(hit, up, 1e-4);
    std::array<double, 3> irradiance{};
    if (order == 1) {
      irradiance = Sunlight(lifted);
      for (double& e : irradiance) e *= std::max(Dot(up, sun), 0.0);
    } else {
      D3 s = Sphere();
      if (Dot(s, up) < 0) s = {-s.x, -s.y, -s.z};
      irradiance = Radiance(order - 1, lifted, s);
      for (double& e : irradiance) e *= Dot(s, up) * 2 * PI_D;
    }
    const std::array<double, 3> back = Through(q, w, end);
    for (int c = 0; c < 3; c++) out[c] += back[c] * irradiance[c] * 0.1 / PI_D;
    return out;
  }
};

pes::SkyAtmosphere ClearSky() {
  return {{0.0058f, 0.0135f, 0.0331f}, 4, {0.004f, 0.004f, 0.004f}, 1.2f, 0.8f, 0.1f};
}

TEST(SkyTable, OrdersTwoAndThreeMatchABruteForceEstimate) {
  // With rays integrated finely, the tables must give what the physics gives; PES's own coarse
  // 12 intervals are pinned below.
  pes::SkyAtmosphere fine = ClearSky();
  fine.rayIntervals = 96;
  const std::vector<float> single = pes::BuildSkyTable(fine, 0, 4);
  const std::vector<float> all = pes::BuildSkyTable(fine, 2, 4);
  // view cosine, sun cosine, view-sun cosine
  for (const auto& [mu, muS, nu] : {std::array<float, 3>{1.0f, 0.5f, 0.5f}, {0.3f, 0.5f, 0.0f}, {0.6f, 0.15f, -0.5f}}) {
    BruteSky brute;
    brute.sun = {std::sqrt(1 - double(muS) * muS), 0, muS};
    const double x = (nu - double(mu) * muS) / brute.sun.x;
    const D3 view = {x, std::sqrt(std::max(1 - x * x - double(mu) * mu, 0.0)), mu};
    std::array<double, 3> once{}, more{};
    const int samples = 300000;
    for (int i = 0; i < samples; i++) {
      const auto one = brute.Radiance(1, {0, 0, CAMERA_R}, view);
      const auto two = brute.Radiance(2, {0, 0, CAMERA_R}, view);
      const auto three = brute.Radiance(3, {0, 0, CAMERA_R}, view);
      for (int c = 0; c < 3; c++) once[c] += one[c] / samples, more[c] += (two[c] + three[c]) / samples;
    }
    const pes::SkySample s = pes::SampleSkyTable(single, mu, muS, nu, 0.01f);
    const pes::SkySample a = pes::SampleSkyTable(all, mu, muS, nu, 0.01f);
    const double phaseR = 3 / (16 * PI_D) * (1 + nu * nu);
    const double phaseM = 3 / (8 * PI_D) * (1 - 0.64) * (1 + nu * nu) / (2.64 * std::pow(1.64 - 1.6 * nu, 1.5));
    const float singles[] = {s.rayleigh.r, s.rayleigh.g, s.rayleigh.b}, totals[] = {a.rayleigh.r, a.rayleigh.g, a.rayleigh.b};
    for (int c = 0; c < 3; c++) {
      const double mie = s.mie * 0.0058 / brute.betaR[c];  // the red Mie share, as Bruneton recovers it
      const double mieSingle = mie * singles[c] / s.rayleigh.r;
      const double tableOnce = singles[c] * phaseR + mieSingle * phaseM;
      const double tableMore = (totals[c] - singles[c]) * phaseR;
      SCOPED_TRACE(testing::Message() << "mu " << mu << " muS " << muS << " nu " << nu << " channel " << c << ": once "
                                      << tableOnce << " / " << once[c] << ", more " << tableMore << " / " << more[c]);
      EXPECT_NEAR(tableOnce, once[c], 0.10 * once[c]);
      EXPECT_NEAR(tableMore, more[c], 0.30 * more[c]);  // PES's 8 x 16 directions are coarse: worst seen 25 % (low sun)
    }
  }
}

// Sunlight on level ground plus the sky's light on it cannot exceed what arrives from space, and the
// higher orders add to it. Also pins the zenith for a sun 60 degrees from it.
TEST(SkyTable, SkyAndSunTogetherDoNotExceedTheSun) {
  const std::vector<float> single = pes::BuildSkyTable(ClearSky(), 0, 4);
  const std::vector<float> all = pes::BuildSkyTable(ClearSky(), 3, 4);
  const float muS = 0.5f;
  auto skyIrradianceBlue = [&](const std::vector<float>& table) {
    double sum = 0;
    const int rings = 32, turns = 64;
    for (int i = 0; i < rings; i++) {
      const double theta = (i + 0.5) / rings * PI_D / 2;
      for (int j = 0; j < turns; j++) {
        const float mu = float(std::cos(theta));
        const float nu = float(std::sin(theta) * std::cos((j + 0.5) / turns * 2 * PI_D) * std::sqrt(1 - muS * muS) + mu * muS);
        const pes::SkySample s = pes::SampleSkyTable(table, mu, muS, nu, 0.01f);
        const double phaseR = 3 / (16 * PI_D) * (1 + nu * nu);
        const double phaseM = 3 / (8 * PI_D) * 0.36 * (1 + nu * nu) / (2.64 * std::pow(1.64 - 1.6 * nu, 1.5));
        const double mie = s.mie * s.rayleigh.b / s.rayleigh.r * 0.0058 / 0.0331;
        sum += (s.rayleigh.b * phaseR + mie * phaseM) * mu * std::sin(theta) * (PI_D / 2 / rings) * (2 * PI_D / turns);
      }
    }
    return sum;
  };
  BruteSky brute;
  brute.sun = {std::sqrt(0.75), 0, 0.5};
  const double direct = brute.Sunlight({0, 0, CAMERA_R})[2] * muS;
  EXPECT_GT(skyIrradianceBlue(all), 1.15 * skyIrradianceBlue(single));
  EXPECT_LT(direct + skyIrradianceBlue(all), muS);  // PES's 12 intervals still keep it

  const pes::SkySample zenith = pes::SampleSkyTable(all, 1.0f, muS, muS, 0.01f);
  EXPECT_NEAR(zenith.rayleigh.r, 0.0307f, 0.0003f);
  EXPECT_NEAR(zenith.rayleigh.g, 0.0708f, 0.0007f);
  EXPECT_NEAR(zenith.rayleigh.b, 0.1698f, 0.0017f);
  EXPECT_NEAR(zenith.mie, 0.00990f, 0.0001f);
}

}  // namespace
