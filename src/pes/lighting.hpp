#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "pes/fox2.hpp"
#include "pes/stadium.hpp"  // Transform
#include "pes/types.hpp"
#include "pes/vfs.hpp"

namespace pes {

// The match light rig `light_stNNN_a{f,r}` (docs: docs/re/pes-re-lighting.md
// §0-8): the TimeOfDay spans with their settings, the sun inputs, the cloud
// dome, the floodlights, the reflection probes, the shadow and plugin
// settings. Carries only the groups the lighting uses; the colour-grading,
// model-intensity and alpha-reflection groups stay in the file for the post chain.

// How the eye settles on a picture's brightness; in powers of two but for the key.
struct ExposureSettings {
  double compensation = 0, min = -14, max = -7;
  double key = 0.18, maxLuminance = 32, initial = -14;
};

// One lighting group of a TimeOfDaySettings entity (report §2.4): a span's
// settings replace the global entity's group only where the group's
// override<Group> flag is true.
struct LightSettings {
  bool overrideDateTime = false;
  int dateTimeHour = 0, dateTimeMinute = 0;
  enum { SUN_ALL = 0, SUN_PRECOMPUTE_ONLY = 1, SUN_DISABLE = 2, SUN_CASCADE_SHADOW_ONLY = 3 };
  bool overrideSunLightMode = false;
  int sunLightMode = SUN_ALL;
  bool overrideAtmosphere = false;
  double sunLux = 150000, moonLux = 1, skyLightSunScale = 1, enlightenOutputScale = 1;
  bool overrideGameExposure = false, overrideDemoExposure = false;
  ExposureSettings gameExposure, demoExposure;  // in play; in scenes
  bool overrideGlobalFog = false;
  bool globalFogEnabled = true;
  Vec4 globalFogColor = {1, 1, 1, 1};
  double globalFogDensity = 0.03, globalFogHeightScale = 4;
  bool overrideAtmosphericFog = false;
  double fogStartDepth = 40, fogRangeDepthFar = 4000, fogRangeDepthNear = 1000;
  double fogAmpFar = 800, fogAmpNear = 1, fogWhiteness = 0;
  double objFogHeightAmpMax = 2, objFogHeightAmpMaxHeight = 200;
  Vec4 objFogRgbAmp = {1, 1, 1, 0.1};
  double objFogRgbAmpFuncScale = 1000;
  bool overrideAmbientObscurance = false;
  bool overrideModelIntensity = false;
  // What the boards shine with (pes3DFW_Constant_SRGB_Bill): the hoardings, the advertising ring, the stadium's screens.
  double modelIntensityBillNormal = 0, modelIntensityBillMovie = 0, modelIntensityAd = 0, modelIntensityTvBox = 0, modelIntensityTvLine = 0;
  double saoRadius = 0, saoBias = 0, saoIntensity = 0, saoContrast = 0;
};

// The merged TimeOfDaySettings for one span: the global entity's groups with
// the span's groups replacing them where its override flags are true (§2.4).
LightSettings MergeLightSettings(const LightSettings& base, const LightSettings& span);

// The sun's astronomical inputs (report §3.1): TppAtmosphere minus the
// per-span set (sunLux etc. live in LightSettings).
struct Atmosphere {
  Vec3 rayleighScattering = {0.0058, 0.0135, 0.0331};
  Vec3 rayleighScatteringOfCloudySky = {0.0058, 0.0135, 0.0331};
  Vec3 mieScattering = {0.004, 0.004, 0.004};
  Vec3 mieScatteringOfCloudySky = {0.05, 0.05, 0.03};
  double rayleighHeightScale = 4, mieHeightScale = 1200, mieAbsorptionRate = 0.1;
  double mieAnisotropy = 0.8, mieAnisotropyOfCloudySky = 0.2;
  int multiScatteringOrder = 3, numBands = 3;
  Vec3 groundColor = {0.5, 0.5, 0.5};
  Vec3 moonColor = {0.996, 0.988, 0.843};
  Vec3 sunColorExtinctionOfClearSky = {0, 0, 0};
  Vec3 sunColorOfCloudySky = {0, 0, 0};
  double northAngle = 90, latitude = 0, longitude = 0, gmtTimeDifference = 0;
  int year = 2019, month = 3, day = 6;
  double starLight = 0, skyLightLuminanceScale = 1, daySkyAmbientScale = 1, cloudiness = 0,
         influenceOfFog = 0;
  double skyColorSunScale = 1;  // TppAtmosphere S: the sun colour's π·S peak (1 if the file omits it)
  // localFlags (0x141941C40): the sun is a light of its own only with "has a sun" and "enabled" both set; the bad weather's rigs leave it out.
  static constexpr uint32_t LOCAL_SUN = 0x2 | 0x8, LOCAL_SUN_SHADOW = 0x10;
  uint32_t localFlags = LOCAL_SUN | LOCAL_SUN_SHADOW;
  bool HasSunLight() const { return (localFlags & LOCAL_SUN) == LOCAL_SUN; }
  std::string atshPath;  // .atshFilePath, e.g. the light's own AtmosphereSHCoefficients
  double shadowRange = 120, shadowRangeExtra = 80, hiResShadowRange = 35;
  double shadowProjectionRange = 30, shadowFadeRange = 0, selfShadowBias = -15;
};

// One TimeSpan of TimeOfDay.timeSpans with its span-local enable list §4.2:
// the names the TimeOfDayObjectProxy children of this span list in
// `targetObjects` (a locator name marks the whole subtree, e.g. Light_Pitch_F).
struct TimeSpanSettings {
  std::string name;  // "TimeSpan1500_day"
  int startHour = 0, startMinute = 0;
  LightSettings settings;          // merged over the global entity (§2.4)
  std::vector<std::string> groups;  // locator names enabled in this span
};

// A SpotLight or PointLight of the rig (report §4.2). `groups` is the chain of
// ancestor locator names from the `parent` links, root-first.
struct RigLight {
  std::string name;
  bool spot = true;
  Vec3 reachPoint = {0, -5, 0};
  double innerRange = 0, outerRange = 0;
  Vec4 color = {1, 1, 1, 1};
  double temperature = 6500, colorDeflection = 0, lumen = 0, lightSize = 0;
  double umbraAngle = 0, penumbraAngle = 0, attenuationExponent = 1.2;
  double shadowUmbraAngle = 0, shadowPenumbraAngle = 0, shadowAttenuationExponent = 1.2;
  double dimmer = 0, shadowBias = 0, viewBias = 0, powerScale = 1;
  bool enable = true, castShadow = false, showObject = true, showRange = true;
  bool isBounced = false, useAutoDimmer = false, hasSpecular = true;
  Transform transform;  // resolved down the parent chain to world space
  std::vector<std::string> groups;
};

// A ReflectionProbe (report Part B §6): box from the probe's own transform
// scale, origin offset from the capture position.
struct RigProbe {
  std::string name;
  bool enable = true, parallax = true;
  int priority = 0;
  double intensity = 1;
  Vec3 box = {0, 0, 0};  // the probe's own transform scale (metres)
  Vec3 origin = {0, 0, 0};
  Vec3 capture = {0, 0, 0};
  double innerScale[3][2] = {};  // [x,y,z][neg,pos]
  int captureResolution = 2;
  std::vector<std::string> groups;  // ancestor locator names, like RigLight
};

// The cloud dome state (report Part B §7): a sky_dome.fmdl scaled
// 8000x2000x8000 with these material params.
struct SkyDome {
  bool enable = false;
  double textureRepeats = 1, cloudCover = 0.3, diffusion = 0, density = 0.6;
  double dirLightGain = 2, inCloudScatterGain = 0.4, cloudWindInfluence = 0;
  int priority = 0;
};

// Forward+ shadow recipe from GrShadowSettings + TppAtmosphere (§4.2, §7.3).
struct ShadowSettings {
  std::string method;  // "PrecomputedVSM" etc.
  double shadowOpacity = 1, shadowBlurRadius = 2.5, maskedShadowBlurRadius = 3;
  double depthBias = 1e-5;
  int temporalSampleCount = 4;
};

// PesPluginSettings (report Part C §2, §4.1): one per rig. The tonemap speed is the
// adaptation rate of the eye (the post chain's law).
struct PluginSettings {
  double tonemapSpeed = 30;
};

// A parsed light rig as the lighting surface needs it.
struct LightRig {
  int timeAdvanceMode = 0;
  int previewSlot = 0;
  LightSettings global;
  bool outdoors = false;  // the file has an atmosphere: a sun, a moon, a sky
  Atmosphere atmosphere;
  std::vector<TimeSpanSettings> spans;  // in TimeOfDay.timeSpans order
  std::vector<RigLight> lights;
  std::vector<RigProbe> probes;
  std::vector<std::string> globalLights;  // GlobalLightArray.spotLights names
  SkyDome sky;
  ShadowSettings shadows;
  PluginSettings plugin;
  std::string stadium;  // "st002", from the rig's own paths

  // The slot mapper (report §2.3): suffix of each span in order, day/night
  // with season 0 = summer, 1 = winter. Unknown suffixes and out-of-range
  // results clamp to the last span.
  const TimeSpanSettings& SpanForDayNight(bool night, int season) const;
  // Explicit-time lookup: the last span with start <= time; index clamped.
  const TimeSpanSettings& SpanForTime(int hour, int minute) const;
};

// Parses the fox2 payload of a light rig (.fpkd member ending ".fox2").
std::optional<LightRig> ParseLightRig(const Fox2File& file, std::string* error);

// In a stadium's place: PES's light for the men beside its match menu and on its strips page, by its numbers 3 and 0 (0x141ED3130, 0x142710090).
inline constexpr int kMenuRig = -1;
inline constexpr int kStripsRig = -2;
// The rig's VFS path for stadium/weather: "f" = fine (report §2.2).
std::string LightRigPath(int stadiumId, bool rain);
// Reads and parses the rig. Null (error set) when missing or unreadable.
std::optional<LightRig> LoadLightRig(const PesVfs& vfs, int stadiumId, bool rain,
                                     std::string* error);

// The sun in Fox space (Y up), unit: PES's own astronomy (docs/ports/pes-port-Lighting.md),
// from the atmosphere's date with the span's hour:minute (or the merged
// settings' dateTime when overrideDateTime). `lightDir = -toSun`.
Vec3 SunToDirection(const Atmosphere& atmo, int hour, int minute);
// Towards the light that PES puts on the pitch: the sun, or when that is below the horizon PES's moon, which is the
// opposite point of the sky (0x1419543E0 negates the sun, 0x1419558C0 chooses).
Vec3 KeyLightToDirection(const Atmosphere& atmo, int hour, int minute);
// Sun below-horizon fade × 1 (report Part B §10): I_sun = sunLux * fadeSun.
double SunHorizonFade(const Vec3& lightDir);

// What a lamp sends along its axis (0x14168DA20): colour * temperature against 6500 K at the same luminance * lumens / pi / the solid angle it fills, a point's 4 pi
// (0x14168DC70), a spot's its cone weighted by its falloff: PES's own numbers for 227 lamps of stadiums 29 and 54.
Vec3 LampLight(const RigLight& lamp);
// PES's cone, ((cos a - cos of the umbra's half) / (cos of the penumbra's half - the same))^attenuationExponent, as the renderer's:
// 1 - ((1 - cos a) / (1 - cos halfAngle))^exponent. Equal where PES's is 3/4 and 1/4.
struct LampCone {
  double halfAngle, exponent;  // degrees
};
LampCone FitCone(const RigLight& lamp);

// AtmosphereSHCoefficients (.atsh, report Part B §9): 0x50 type name, 0x70 two
// {u64 hash, u32 type 0x1c, u32 value} params (40 times, 2 weathers), 0xB0 u32
// time[40], 0x150 entry[2][40] of sh[9][3] radiance SH (cd/m2·√4π) and
// light[3] direct illuminance (lux), with the file's non-IEEE half decode
// (exponent 31 normal, 0x7FFF=131008).
struct AtshTable {
  uint32_t times[40] = {};       // seconds of day, step 2160
  Vec3 sh[2][40][9];             // [weather][time][coefficient]
  Vec3 light[2][40];             // [weather][time]
};
std::optional<AtshTable> ParseAtsh(std::span<const uint8_t> blob, std::string* error);
// The direct light (lux) for the rig weather slot, between the two entries around the time.
Vec3 AtshSunColor(const AtshTable& atsh, bool cloudy, int hour, int minute);
// The sun on the pitch, PES's cb3[1]: the .atsh light times the span's skyLightSunScale, over π. Without an .atsh, white at
// sunLux. (sunLux·π·skyColorSunScale is the sky's sun, not this one.)
Vec3 SunColour(const LightSettings& settings, const AtshTable* atsh, bool cloudy, int hour, int minute);
// What lights the sky (sun-radiance §1.2, §1.6; pes-re-lighting Part B §10): the sun at sunLux until it is well below the horizon, then the
// moon at moonLux from the opposite point, both times pi and TppAtmosphere.skyColorSunScale; the night's glow by starLight. The span's
// skyLightSunScale is not part of them.
struct SkyIntensities {
  double sun = 0;  // of whichever of the two shines
  double star = 0;
  Vec3 to_light;
};
SkyIntensities SkyRadianceScales(const LightSettings& s, const Atmosphere& atmo, const Vec3& to_sun);
// The SH9 row for the rig weather slot, between the two entries around the time. PES's live matrices (capture seq28042,
// 17:30) are 5/6 of the 17:24 entry and 1/6 of the 18:00 one.
std::array<Vec3, 9> AtshSkySh(const AtshTable& atsh, bool cloudy, int hour, int minute);
// PES's cb7: the sky's irradiance for the normal n is v^T M v with v = (-n.x, -n.z, n.y, 1), one symmetric matrix a
// channel. The .atsh rows are irradiance already: no cosine convolution. `scale` is daySkyAmbientScale * skyLightLuminanceScale.
using SkyMatrix = std::array<std::array<float, 4>, 4>;
std::array<SkyMatrix, 3> SkyIrradiance(const std::array<Vec3, 9>& sh, double scale);
// What PES's exposure meter counts for a point with nothing but sky, before the exposure (0x141683A70), whatever the picture shows there: the
// luminance of the row's even part. The meter's shader puts it where the depth is empty.
double SkyMeterLuminance(const std::array<Vec3, 9>& sh, const Atmosphere& atmosphere);
// Reads `memberSuffix` (e.g. an .atsh) from an .fpk already in memory.
std::optional<std::vector<uint8_t>> FpkMember(std::span<const uint8_t> fpkBlob,
                                              std::string_view memberSuffix, std::string* error);
// The .atsh beside the rig's .fpkd (same folder, .fpk): null when the install
// does not ship one.
std::optional<AtshTable> LoadAtsh(const PesVfs& vfs, int stadiumId, bool rain, std::string* error);

}  // namespace pes
