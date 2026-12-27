// The sun and the sky of a light rig: PES's own astronomy, the moon that takes the sun's place, what the .atsh table gives for a
// time of day (docs/ports/pes-port-Lighting.md).
#include "pes/lighting.hpp"

#include <algorithm>
#include <cmath>

namespace pes {
namespace {

constexpr double kPi = 3.14159265358979323846;

}  // namespace

Vec3 SunToDirection(const Atmosphere& atmo, int hour, int minute) {
  // 0x1419539F0 (days from J2000), 0x141953890 (the frames), 0x141953580 (the sun): the solar position of Jensen's
  // "A Physically-Based Night Sky Model", with PES's own signs and turning order in the precession.
  const int y = atmo.month < 3 ? atmo.year - 1 : atmo.year, m = atmo.month < 3 ? atmo.month + 12 : atmo.month;
  constexpr double DAYS_TO_CENTURY = 1.0 / 36525, DELTA_T_DAYS = 0.000752314814;  // 65 s
  constexpr double RAD = kPi / 180;
  const double days = 1720996.5 - std::floor(y / 100.0) + std::floor(y / 400.0) + std::floor(365.25 * y) +
                      std::floor(30.6001 * (m + 1)) + atmo.day - 2451545 +
                      (hour + minute / 60.0 - atmo.gmtTimeDifference) / 24;
  const double ut = days * DAYS_TO_CENTURY, t = (days + DELTA_T_DAYS) * DAYS_TO_CENTURY;
  const double anomaly = 6.24 + 628.302 * t;
  const double lon = 4.895048 + 628.331951 * t + (0.033417 - 0.000084 * t) * std::sin(anomaly) +
                     0.000351 * std::sin(2 * anomaly);
  struct Double3 { double x, y, z; } v{std::cos(lon), std::sin(lon), 0};
  const auto turn = [](double& a, double& b, double angle) {
    const double c = std::cos(angle), s = std::sin(angle), a0 = a;
    a = c * a0 - s * b;
    b = s * a0 + c * b;
  };
  turn(v.y, v.z, 0.1118 * t);           // the precession, 0x142A3FF10 and 0x142A3FEB8
  turn(v.z, v.x, -0.00972 * t);
  turn(v.x, v.y, 0.01118 * t);
  turn(v.y, v.z, 0.409093 - 0.000227 * t);  // to the equator
  turn(v.x, v.y, -(4.894961 + 230121.675315 * ut + atmo.longitude * RAD));  // sidereal time
  const double sinLat = std::sin(atmo.latitude * RAD), cosLat = std::cos(atmo.latitude * RAD);
  const double up = sinLat * v.z + cosLat * v.x, north = cosLat * v.z - sinLat * v.x, east = v.y;
  // At north angle 90 (all this was checked at), x is south and z is west.
  const double c = std::cos((atmo.northAngle - 90) * RAD), s = std::sin((atmo.northAngle - 90) * RAD);
  return {float(-north * c - east * s), float(up), float(north * s - east * c)};
}

Vec3 KeyLightToDirection(const Atmosphere& atmo, int hour, int minute) {
  const Vec3 d = SunToDirection(atmo, hour, minute);
  return d.y > 0 ? d : Vec3{-d.x, -d.y, -d.z};
}

double SunHorizonFade(const Vec3& lightDir) {
  // Report Part B §10: the up vector in the engine is (0,−1,0) and the stored dir points from the light, so e = −lightDir.y.
  constexpr double kFadesBelow = -0.137444, kFadesOver = 0.00518455;  // of the sun's height (its sine)
  const double e = -lightDir.y;
  if (e >= kFadesBelow) return 1.0;
  double f = 1.0 - (kFadesBelow - e) / kFadesOver;
  return f < 0.0 ? 0.0 : f;
}

namespace {
// The two entries around a time and the weight of the second; the last one runs on into the first.
struct AtshBlend {
  int from = 0, to = 0;
  float w = 0;
  Vec3 Mix(const Vec3& a, const Vec3& b) const { return {a.x + (b.x - a.x) * w, a.y + (b.y - a.y) * w, a.z + (b.z - a.z) * w}; }
};
AtshBlend BlendAt(const AtshTable& t, int hour, int minute) {
  constexpr int ENTRIES = 40;
  constexpr float DAY_S = 86400;
  const uint32_t s = uint32_t(hour * 3600 + minute * 60);
  AtshBlend b;
  while (b.from + 1 < ENTRIES && t.times[b.from + 1] <= s) ++b.from;
  b.to = (b.from + 1) % ENTRIES;
  const float start = float(t.times[b.from]), span = (b.to ? float(t.times[b.to]) : DAY_S) - start;
  b.w = span > 0 ? (float(s) - start) / span : 0;
  return b;
}
}  // namespace

Vec3 AtshSunColor(const AtshTable& atsh, bool cloudy, int hour, int minute) {
  // The two weather slots are identical in the shipped files; the cloudy slot
  // is read when the rain rig (cloudiness 0.7) is active.
  const auto& light = atsh.light[cloudy ? 1 : 0];
  const AtshBlend b = BlendAt(atsh, hour, minute);
  return b.Mix(light[b.from], light[b.to]);
}

Vec3 SunColour(const LightSettings& settings, const AtshTable* atsh, bool cloudy, int hour, int minute) {
  const float lux = float(settings.sunLux);
  const Vec3 c = atsh ? AtshSunColor(*atsh, cloudy, hour, minute) : Vec3{lux, lux, lux};
  const float scale = float(settings.skyLightSunScale / kPi);
  return {c.x * scale, c.y * scale, c.z * scale};
}

SkyIntensities SkyRadianceScales(const LightSettings& s, const Atmosphere& atmo, const Vec3& to_sun) {
  constexpr double MOON_FADE_FROM = -0.142629, MOON_FADE_OVER = 0.0103569;  // of the sun's height
  const Vec3 from_sun = {-to_sun.x, -to_sun.y, -to_sun.z};
  const double scale = kPi * atmo.skyColorSunScale, star = atmo.starLight * scale;
  if (const double sun = s.sunLux * SunHorizonFade(from_sun); sun > 0) return {sun * scale, star, to_sun};
  return {s.moonLux * std::clamp((MOON_FADE_FROM - to_sun.y) / MOON_FADE_OVER, 0.0, 1.0) * scale, star, from_sun};
}

std::array<Vec3, 9> AtshSkySh(const AtshTable& atsh, bool cloudy, int hour, int minute) {
  const auto& rows = atsh.sh[cloudy ? 1 : 0];
  const AtshBlend b = BlendAt(atsh, hour, minute);
  std::array<Vec3, 9> out;
  for (int i = 0; i < 9; ++i) out[i] = b.Mix(rows[b.from][i], rows[b.to][i]);
  return out;
}

double SkyMeterLuminance(const std::array<Vec3, 9>& sh, const Atmosphere& atmosphere) {
  constexpr double kEvenPart = 0.282094806;                                  // 1 / (2 sqrt(pi)): 0x1429FB7E0
  constexpr double kRed = 0.2126729, kGreen = 0.7151522, kBlue = 0.0721750;  // 0x1429FB7D0
  const Vec3& even = sh[0];
  return kEvenPart * (kRed * even.x + kGreen * even.y + kBlue * even.z) * atmosphere.daySkyAmbientScale * atmosphere.skyLightLuminanceScale;
}

std::array<SkyMatrix, 3> SkyIrradiance(const std::array<Vec3, 9>& sh, double scale) {
  // The SH basis constants at 0x142A26568-0x142A26580.
  constexpr float Y00 = 0.282094806f, Y20 = 0.315391570f, Y1 = 0.488602519f, Y22 = 0.546274245f, Y2X = 1.09254849f;
  std::array<SkyMatrix, 3> out;
  for (int c = 0; c < 3; ++c) {
    float l[9];
    for (int i = 0; i < 9; ++i) l[i] = float(scale) * (c == 0 ? sh[i].x : c == 1 ? sh[i].y : sh[i].z);
    const float xy = Y2X * l[4] / 2, yz = Y2X * l[5] / 2, xz = Y2X * l[7] / 2, xx = Y22 * l[8];
    const float x = Y1 * l[3] / 2, y = Y1 * l[1] / 2, z = Y1 * l[2] / 2;
    out[c] = {{{xx, xy, xz, x}, {xy, -xx, yz, y}, {xz, yz, 3 * Y20 * l[6], z}, {x, y, z, Y00 * l[0] - Y20 * l[6]}}};
  }
  return out;
}

}  // namespace pes
