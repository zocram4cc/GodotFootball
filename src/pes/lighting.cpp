// The match light rig as PES's fox2 files have it: TimeOfDay spans and settings, the atmosphere, the cloud dome, floodlights,
// reflection probes, shadow settings (docs/re/pes-re-lighting.md §0-8). EntityLink targets (fox2 type 22) resolve through
// ByAddress; dangling authoring refs stay empty. The sun and the sky it describes: sun_sky.cpp; the .atsh tables: atsh.cpp.

#include "pes/lighting.hpp"

#include "pes/fpk.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

namespace pes {
namespace {

// fox2 property types (the file's type byte).
constexpr int kInt8 = 1, kInt32 = 3, kUint64 = 5, kFloat = 6, kDouble = 7, kFloatArray = 8, kDoubleArray = 9;
constexpr int kVector3 = 14, kVector4 = 15, kColour = 19;

// A numeric property in any of the file's numeric slots (int64/uint64/double).
double Number(const Fox2Entity& e, std::string_view name, double otherwise) {
  const Fox2Property* p = e.Find(name);
  if (!p || p->values.empty()) return otherwise;
  const Fox2Value& v = p->values[0];
  if (p->type == kFloatArray || p->type == kDoubleArray || p->type == kFloat || p->type == kDouble) return v.d;
  return p->type == kUint64 || p->type == kInt8 || p->type == kInt32 ? double(v.u) : double(v.i);
}
bool Flag(const Fox2Entity& e, std::string_view name) {
  const Fox2Property* p = e.Find(name);
  return p && !p->values.empty() && (p->values[0].b || p->values[0].i != 0);
}
int Integer(const Fox2Entity& e, std::string_view name, int otherwise) { return int(Number(e, name, otherwise)); }
Vec3 Vector3(const Fox2Entity& e, std::string_view name, Vec3 otherwise) {
  const Fox2Property* p = e.Find(name);
  if (!p || p->values.empty()) return otherwise;
  const Fox2Value& v = p->values[0];
  if (p->type == kVector3) return v.v3;
  if (p->type == kVector4 || p->type == kColour) return {v.v4.x, v.v4.y, v.v4.z};
  return otherwise;
}
Vec4 Vector4(const Fox2Entity& e, std::string_view name, Vec4 otherwise) {
  const Fox2Property* p = e.Find(name);
  if (!p || p->values.empty()) return otherwise;
  if (p->type == kVector4 || p->type == kColour || p->type == kVector3) return p->values[0].v4;
  return otherwise;
}
std::string String(const Fox2Entity& e, std::string_view name) {
  const Fox2Property* p = e.Find(name);
  return (p && !p->values.empty()) ? p->values[0].s : std::string();
}
// A link property's target address (EntityPtr/Handle u64, or EntityLink's 4th slot): 0 when absent or null.
uint64_t Link(const Fox2Entity& e, std::string_view name) {
  const Fox2Property* p = e.Find(name);
  return p && !p->values.empty() ? p->values[0].u : 0;
}
const Fox2Entity* Target(const Fox2File& file, const Fox2Entity& e, std::string_view name) { return file.ByAddress(Link(e, name)); }

LightSettings ReadSettings(const Fox2Entity& e) {
  LightSettings s;
  s.overrideDateTime = Flag(e, "overrideDateTime");
  s.dateTimeHour = Integer(e, "dateTimeHour", 0);
  s.dateTimeMinute = Integer(e, "dateTimeMinute", 0);
  s.overrideSunLightMode = Flag(e, "overrideSunLightMode");
  s.sunLightMode = Integer(e, "sunLightMode", 0);
  s.overrideAtmosphere = Flag(e, "overrideAtmosphere");
  s.sunLux = Number(e, "sunLux", 150000);
  s.moonLux = Number(e, "moonLux", 1);
  s.skyLightSunScale = Number(e, "skyLightSunScale", 1);
  s.enlightenOutputScale = Number(e, "enlightenOutputScale", 1);
  s.overrideGameExposure = Flag(e, "overrideGameExposure");
  s.overrideDemoExposure = Flag(e, "overrideDemoExposure");
  const auto exposure = [&e](const std::string& of) -> ExposureSettings {
    return {Number(e, of + "ExposureCompensation", 0), Number(e, of + "MinExposure", -14), Number(e, of + "MaxExposure", -7),
            Number(e, of + "KeyValue", 0.18), Number(e, of + "MaxLuminanceValue", 32), Number(e, of + "InitialExposureValue", -14)};
  };
  s.gameExposure = exposure("game");
  s.demoExposure = exposure("demo");
  s.overrideGlobalFog = Flag(e, "overrideGlobalFog");
  s.globalFogEnabled = Flag(e, "globalFogEnabled");
  s.globalFogColor = Vector4(e, "globalFogColor", {1, 1, 1, 1});
  s.globalFogDensity = Number(e, "globalFogDensity", 0.03);
  s.globalFogHeightScale = Number(e, "globalFogHeightScale", 4);
  s.overrideAtmosphericFog = Flag(e, "overrideAtmosphericFog");
  s.fogStartDepth = Number(e, "startDepth", 40);
  s.fogRangeDepthFar = Number(e, "rangeDepthFar", 4000);
  s.fogRangeDepthNear = Number(e, "rangeDepthNear", 1000);
  s.fogAmpFar = Number(e, "fogAmpFar", 800);
  s.fogAmpNear = Number(e, "fogAmpNear", 1);
  s.fogWhiteness = Number(e, "whiteness", 0);
  s.objFogHeightAmpMax = Number(e, "objFogHeightAmpMax", 2);
  s.objFogHeightAmpMaxHeight = Number(e, "objFogHeightAmpMaxHeight", 200);
  s.objFogRgbAmp = Vector4(e, "objFogRgbAmp", {1, 1, 1, 0.1});
  s.objFogRgbAmpFuncScale = Number(e, "objFogRgbAmpFuncScale", 1000);
  s.overrideAmbientObscurance = Flag(e, "overrideAmbientObscurance");
  s.saoRadius = Number(e, "saoRadius", 0);
  s.saoBias = Number(e, "saoBias", 0);
  s.saoIntensity = Number(e, "saoIntensity", 0);
  s.saoContrast = Number(e, "saoContrast", 0);
  s.overrideModelIntensity = Flag(e, "overrideModelIntensity");
  s.modelIntensityBillNormal = Number(e, "modelIntensityBillNormal", 0);
  s.modelIntensityBillMovie = Number(e, "modelIntensityBillMovie", 0);
  s.modelIntensityAd = Number(e, "modelIntensityAd", 0);
  s.modelIntensityTvBox = Number(e, "modelIntensityTvBox", 0);
  s.modelIntensityTvLine = Number(e, "modelIntensityTvLine", 0);
  return s;
}

Transform ReadTransform(const Fox2File& file, const Fox2Entity& owner) {
  Transform t;
  if (const Fox2Entity* te = Target(file, owner, "transform")) {
    t.scale = Vector3(*te, "transform_scale", {1, 1, 1});
    const Fox2Property* q = te->Find("transform_rotation_quat");
    if (q && !q->values.empty()) t.rotation = {q->values[0].q.x, q->values[0].q.y,
                                               q->values[0].q.z, q->values[0].q.w};
    t.translation = Vector3(*te, "transform_translation", {0, 0, 0});
  }
  return t;
}

// Fox-space composition: translation * rotation * scale of the parent chain,
// innermost (the light's own) last — the rig's child transforms are local to
// the parent (report §4.2).
Transform Compose(const Transform& outer, const Transform& inner) {
  Transform t;
  t.scale = {outer.scale.x * inner.scale.x, outer.scale.y * inner.scale.y,
             outer.scale.z * inner.scale.z};
  const Quat& a = outer.rotation;
  const Quat& b = inner.rotation;
  t.rotation = {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
                a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
                a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
                a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
  // outer.rotation * (outer.scale * inner.translation) + outer.translation.
  Vec3 s = {outer.scale.x * inner.translation.x, outer.scale.y * inner.translation.y,
            outer.scale.z * inner.translation.z};
  const Quat& q = outer.rotation;
  Vec3 u = {q.y * s.z - q.z * s.y, q.z * s.x - q.x * s.z, q.x * s.y - q.y * s.x};
  Vec3 w = {q.y * u.z - q.z * u.y, q.z * u.x - q.x * u.z, q.x * u.y - q.y * u.x};
  t.translation = {s.x + 2 * (q.w * u.x + w.x) + outer.translation.x,
                   s.y + 2 * (q.w * u.y + w.y) + outer.translation.y,
                   s.z + 2 * (q.w * u.z + w.z) + outer.translation.z};
  return t;
}

// The locator-name chain from the entity up to the root, root-first, with the
// composed world transform.
void ResolvePlacement(const Fox2File& file, const Fox2Entity& e, std::vector<std::string>* chain,
                      Transform* world) {
  const Fox2Entity* cur = &e;
  Transform t = ReadTransform(file, *cur);
  *world = t;
  std::vector<const Fox2Entity*> line;
  for (;;) {
    line.push_back(cur);
    const Fox2Entity* parent = Target(file, *cur, "parent");
    if (!parent || parent == cur) break;
    cur = parent;
    t = ReadTransform(file, *cur);
    *world = Compose(t, *world);
  }
  for (auto it = line.rbegin(); it != line.rend(); ++it) {
    const Fox2Property* n = (*it)->Find("name");
    std::string name = (n && !n->values.empty()) ? n->values[0].s : std::string();
    if ((*it) != &e && !name.empty()) chain->push_back(name);
  }
}

// The entities of which a rig has one; nullptr where the file has none.
struct RigEntities {
  const Fox2Entity *timeOfDay = nullptr, *atmosphere = nullptr, *sky = nullptr, *shadows = nullptr, *lightArray = nullptr;
};
RigEntities FindRigEntities(const Fox2File& file) {
  RigEntities found;
  for (const Fox2Entity& e : file.entities) {
    if (e.className == "TimeOfDay") found.timeOfDay = &e;
    if (e.className == "TppAtmosphere") found.atmosphere = &e;
    if (e.className == "TppSky") found.sky = &e;
    if (e.className == "GrShadowSettings") found.shadows = &e;
    if (e.className == "GlobalLightArray") found.lightArray = &e;
  }
  return found;
}

// The names of the light groups a span turns on (§4.2): its proxies are its children, known by their `parent` link.
std::vector<std::string> GroupsOfSpan(const Fox2File& file, const Fox2Entity& span) {
  std::vector<std::string> groups;
  for (const Fox2Entity& e : file.entities) {
    if (e.className != "TimeOfDayObjectProxy") continue;
    if (Link(e, "parent") != span.address) continue;
    const Fox2Property* targets = e.Find("targetObjects");
    if (!targets) continue;
    for (const Fox2Value& t : targets->values) {
      if (const Fox2Entity* target = file.ByAddress(t.u)) {
        std::string name = String(*target, "name");
        if (!name.empty()) groups.push_back(name);
      }
    }
  }
  return groups;
}

void ReadSpans(const Fox2File& file, const Fox2Entity& timeOfDay, LightRig& rig) {
  const Fox2Property* spans = timeOfDay.Find("timeSpans");
  if (!spans || spans->values.empty()) {
    rig.spans.push_back({.name = "whole_day", .settings = rig.global});  // the menus' rig has no hours
    return;
  }
  for (const Fox2Value& v : spans->values) {
    const Fox2Entity* span = file.ByAddress(v.u);
    if (!span) continue;  // a dangling authoring ref: not a span we can use
    TimeSpanSettings s;
    s.name = String(*span, "name");
    s.startHour = Integer(*span, "startHour", 0);
    s.startMinute = Integer(*span, "startMinute", 0);
    const Fox2Entity* settings = Target(file, *span, "settings");
    s.settings = settings ? MergeLightSettings(rig.global, ReadSettings(*settings)) : rig.global;
    s.groups = GroupsOfSpan(file, *span);
    rig.spans.push_back(std::move(s));
  }
}

void ReadPluginSettings(const Fox2File& file, PluginSettings& plugin) {
  for (const Fox2Entity& e : file.entities) {
    if (e.className != "PesPluginSettings") continue;
    plugin.tonemapSpeed = Number(e, "tonemapSpeed", plugin.tonemapSpeed);
    break;  // one per rig
  }
}

// The stadium's "stNNN" as the rig's own .atsh path has it.
std::string StadiumInPath(const std::string& path) {
  constexpr size_t kLength = 5;
  const std::string::size_type at = path.find("st");
  return at != std::string::npos && at + kLength <= path.size() ? path.substr(at, kLength) : std::string();
}

void ReadAtmosphere(const Fox2Entity& e, Atmosphere& a) {
  a.rayleighScattering = Vector3(e, "rayleighScatteringCoefficient", a.rayleighScattering);
  a.rayleighScatteringOfCloudySky =
      Vector3(e, "rayleighScatteringCoefficientOfCloudySky", a.rayleighScattering);
  a.mieScattering = Vector3(e, "mieScatteringCoefficient", a.mieScattering);
  a.mieScatteringOfCloudySky =
      Vector3(e, "mieScatteringCoefficientOfCloudySky", a.mieScatteringOfCloudySky);
  a.rayleighHeightScale = Number(e, "rayleighHeightScale", a.rayleighHeightScale);
  a.mieHeightScale = Number(e, "mieHeightScale", a.mieHeightScale);
  a.mieAbsorptionRate = Number(e, "mieAbsorptionRate", a.mieAbsorptionRate);
  a.mieAnisotropy = Number(e, "mieAnisotropy", a.mieAnisotropy);
  a.mieAnisotropyOfCloudySky = Number(e, "mieAnisotropyOfCloudySky", a.mieAnisotropyOfCloudySky);
  a.multiScatteringOrder = Integer(e, "multiScatteringOrder", a.multiScatteringOrder);
  a.numBands = Integer(e, "numBands", a.numBands);
  a.groundColor = Vector3(e, "groundColor", a.groundColor);
  a.moonColor = Vector3(e, "moonColor", a.moonColor);
  a.sunColorExtinctionOfClearSky = Vector3(e, "sunColorExtinctionOfClearSky", {0, 0, 0});
  a.sunColorOfCloudySky = Vector3(e, "sunColorOfCloudySky", {0, 0, 0});
  a.northAngle = Number(e, "northAngle", a.northAngle);
  a.latitude = Number(e, "latitude", a.latitude);
  a.longitude = Number(e, "longitude", a.longitude);
  a.gmtTimeDifference = Number(e, "gmtTimeDifference", a.gmtTimeDifference);
  a.year = Integer(e, "year", a.year);
  a.month = Integer(e, "month", a.month);
  a.day = Integer(e, "day", a.day);
  a.starLight = Number(e, "starLight", a.starLight);
  a.skyColorSunScale = Number(e, "skyColorSunScale", a.skyColorSunScale);
  a.localFlags = uint32_t(Number(e, "localFlags", a.localFlags));
  a.skyLightLuminanceScale = Number(e, "skyLightLuminanceScale", a.skyLightLuminanceScale);
  a.daySkyAmbientScale = Number(e, "daySkyAmbientScale", a.daySkyAmbientScale);
  a.cloudiness = Number(e, "cloudiness", a.cloudiness);
  a.influenceOfFog = Number(e, "influenceOfFog", a.influenceOfFog);
  a.atshPath = String(e, "atshFilePath");
  a.shadowRange = Number(e, "shadowRange", a.shadowRange);
  a.shadowRangeExtra = Number(e, "shadowRangeExtra", a.shadowRangeExtra);
  a.hiResShadowRange = Number(e, "hiResShadowRange", a.hiResShadowRange);
  a.shadowProjectionRange = Number(e, "shadowProjectionRange", a.shadowProjectionRange);
  a.shadowFadeRange = Number(e, "shadowFadeRange", a.shadowFadeRange);
  a.selfShadowBias = Number(e, "selfShadowBias", a.selfShadowBias);
}

void ReadSkyDome(const Fox2Entity& e, SkyDome& d) {
  d.enable = Flag(e, "enable");
  d.textureRepeats = Number(e, "textureRepeats", d.textureRepeats);
  d.cloudCover = Number(e, "cloudCover", d.cloudCover);
  d.diffusion = Number(e, "diffusion", d.diffusion);
  d.density = Number(e, "density", d.density);
  d.dirLightGain = Number(e, "dirLightGain", d.dirLightGain);
  d.inCloudScatterGain = Number(e, "inCloudScatterGain", d.inCloudScatterGain);
  d.cloudWindInfluence = Number(e, "cloudWindInfluence", d.cloudWindInfluence);
  d.priority = Integer(e, "priority", d.priority);
}

void ReadShadowSettings(const Fox2Entity& e, ShadowSettings& s) {
  s.method = String(e, "method");
  s.shadowOpacity = Number(e, "shadowOpacity", s.shadowOpacity);
  s.shadowBlurRadius = Number(e, "shadowBlurRadius", s.shadowBlurRadius);
  s.maskedShadowBlurRadius = Number(e, "maskedShadowBlurRadius", s.maskedShadowBlurRadius);
  s.depthBias = Number(e, "depthBias", s.depthBias);
  s.temporalSampleCount = Integer(e, "temporalSampleCount", s.temporalSampleCount);
}

RigLight ReadLight(const Fox2File& file, const Fox2Entity& e) {
  RigLight l;
  l.name = String(e, "name");
  l.spot = e.className == "SpotLight";
  l.reachPoint = Vector3(e, "reachPoint", l.reachPoint);
  l.innerRange = Number(e, "innerRange", l.innerRange);
  l.outerRange = Number(e, "outerRange", l.outerRange);
  l.color = Vector4(e, "color", l.color);
  l.temperature = Number(e, "temperature", l.temperature);
  l.colorDeflection = Number(e, "colorDeflection", l.colorDeflection);
  l.lumen = Number(e, "lumen", l.lumen);
  l.lightSize = Number(e, "lightSize", l.lightSize);
  l.umbraAngle = Number(e, "umbraAngle", l.umbraAngle);
  l.penumbraAngle = Number(e, "penumbraAngle", l.penumbraAngle);
  l.attenuationExponent = Number(e, "attenuationExponent", l.attenuationExponent);
  l.shadowUmbraAngle = Number(e, "shadowUmbraAngle", l.shadowUmbraAngle);
  l.shadowPenumbraAngle = Number(e, "shadowPenumbraAngle", l.shadowPenumbraAngle);
  l.shadowAttenuationExponent = Number(e, "shadowAttenuationExponent", l.shadowAttenuationExponent);
  l.dimmer = Number(e, "dimmer", l.dimmer);
  l.shadowBias = Number(e, "shadowBias", l.shadowBias);
  l.viewBias = Number(e, "viewBias", l.viewBias);
  l.powerScale = Number(e, "powerScale", l.powerScale);
  l.enable = Flag(e, "enable");
  l.castShadow = Flag(e, "castShadow");
  l.showObject = Flag(e, "showObject");
  l.showRange = Flag(e, "showRange");
  l.isBounced = Flag(e, "isBounced");
  l.useAutoDimmer = Flag(e, "useAutoDimmer");
  l.hasSpecular = Flag(e, "hasSpecular");
  ResolvePlacement(file, e, &l.groups, &l.transform);
  return l;
}

RigProbe ReadProbe(const Fox2File& file, const Fox2Entity& e) {
  RigProbe p;
  p.name = String(e, "name");
  p.enable = Flag(e, "enable");
  p.parallax = Flag(e, "enableParallaxCorrection");
  p.priority = Integer(e, "priority", p.priority);
  p.intensity = Number(e, "intensity", p.intensity);
  p.innerScale[0][0] = Number(e, "innerScaleXNegative", 0.8);
  p.innerScale[0][1] = Number(e, "innerScaleXPositive", 0.8);
  p.innerScale[1][0] = Number(e, "innerScaleYNegative", 0.8);
  p.innerScale[1][1] = Number(e, "innerScaleYPositive", 0.8);
  p.innerScale[2][0] = Number(e, "innerScaleZNegative", 0.8);
  p.innerScale[2][1] = Number(e, "innerScaleZPositive", 0.8);
  p.captureResolution = Integer(e, "captureResolution", p.captureResolution);
  std::vector<std::string> chain;
  Transform world;
  ResolvePlacement(file, e, &chain, &world);
  p.groups = chain;
  p.origin = world.translation;
  p.box = world.scale;  // the probe's transform scale, composed up the chain
  p.capture = p.origin;
  if (const Fox2Entity* cap = Target(file, e, "capturePosition")) {
    // capturePosition points at a locator: its own transform holds the offset.
    if (const Fox2Entity* ct = Target(file, *cap, "transform"))
      p.capture = Vector3(*ct, "transform_translation", p.capture);
    else
      p.capture = Vector3(*cap, "transform_translation", p.capture);
  }
  return p;
}

void ReadLightsAndProbes(const Fox2File& file, LightRig& rig) {
  for (const Fox2Entity& e : file.entities)
    if (e.className == "SpotLight" || e.className == "PointLight") rig.lights.push_back(ReadLight(file, e));
  for (const Fox2Entity& e : file.entities)
    if (e.className == "ReflectionProbe") rig.probes.push_back(ReadProbe(file, e));
}

// The names of the lights GlobalLightArray.spotLights lists.
std::vector<std::string> ReadGlobalLights(const Fox2File& file, const Fox2Entity& lightArray) {
  std::vector<std::string> names;
  if (const Fox2Property* lights = lightArray.Find("spotLights"))
    for (const Fox2Value& v : lights->values)
      if (const Fox2Entity* light = file.ByAddress(v.u)) names.push_back(String(*light, "name"));
  return names;
}

}  // namespace

LightSettings MergeLightSettings(const LightSettings& base, const LightSettings& span) {
  LightSettings m = base;
  if (span.overrideDateTime) {
    m.overrideDateTime = true;
    m.dateTimeHour = span.dateTimeHour;
    m.dateTimeMinute = span.dateTimeMinute;
  }
  if (span.overrideSunLightMode) {
    m.overrideSunLightMode = true;
    m.sunLightMode = span.sunLightMode;
  }
  if (span.overrideAtmosphere) {
    m.overrideAtmosphere = true;
    m.sunLux = span.sunLux;
    m.moonLux = span.moonLux;
    m.skyLightSunScale = span.skyLightSunScale;
    m.enlightenOutputScale = span.enlightenOutputScale;
  }
  if (span.overrideGameExposure) {
    m.overrideGameExposure = true;
    m.gameExposure = span.gameExposure;
  }
  if (span.overrideDemoExposure) {
    m.overrideDemoExposure = true;
    m.demoExposure = span.demoExposure;
  }
  if (span.overrideGlobalFog) {
    m.overrideGlobalFog = true;
    m.globalFogEnabled = span.globalFogEnabled;
    m.globalFogColor = span.globalFogColor;
    m.globalFogDensity = span.globalFogDensity;
    m.globalFogHeightScale = span.globalFogHeightScale;
  }
  if (span.overrideAtmosphericFog) {
    m.overrideAtmosphericFog = true;
    m.fogStartDepth = span.fogStartDepth;
    m.fogRangeDepthFar = span.fogRangeDepthFar;
    m.fogRangeDepthNear = span.fogRangeDepthNear;
    m.fogAmpFar = span.fogAmpFar;
    m.fogAmpNear = span.fogAmpNear;
    m.fogWhiteness = span.fogWhiteness;
    m.objFogHeightAmpMax = span.objFogHeightAmpMax;
    m.objFogHeightAmpMaxHeight = span.objFogHeightAmpMaxHeight;
    m.objFogRgbAmp = span.objFogRgbAmp;
    m.objFogRgbAmpFuncScale = span.objFogRgbAmpFuncScale;
  }
  if (span.overrideModelIntensity) {
    m.overrideModelIntensity = true;
    m.modelIntensityBillNormal = span.modelIntensityBillNormal;
    m.modelIntensityBillMovie = span.modelIntensityBillMovie;
    m.modelIntensityAd = span.modelIntensityAd;
    m.modelIntensityTvBox = span.modelIntensityTvBox;
    m.modelIntensityTvLine = span.modelIntensityTvLine;
  }
  if (span.overrideAmbientObscurance) {
    m.overrideAmbientObscurance = true;
    m.saoRadius = span.saoRadius;
    m.saoBias = span.saoBias;
    m.saoIntensity = span.saoIntensity;
    m.saoContrast = span.saoContrast;
  }
  return m;
}

std::optional<LightRig> ParseLightRig(const Fox2File& file, std::string* error) {
  const RigEntities entities = FindRigEntities(file);
  if (!entities.timeOfDay) {
    if (error) *error = "no TimeOfDay";
    return std::nullopt;
  }
  const Fox2Entity& timeOfDay = *entities.timeOfDay;
  LightRig rig;
  rig.timeAdvanceMode = Integer(timeOfDay, "timeAdvanceMode", 0);
  rig.previewSlot = Integer(timeOfDay, "previewSlot", 0);
  if (const Fox2Entity* global = Target(file, timeOfDay, "globalSettings"))
    rig.global = ReadSettings(*global);
  ReadSpans(file, timeOfDay, rig);
  ReadPluginSettings(file, rig.plugin);
  rig.outdoors = entities.atmosphere != nullptr;
  if (entities.atmosphere) {
    ReadAtmosphere(*entities.atmosphere, rig.atmosphere);
    rig.stadium = StadiumInPath(rig.atmosphere.atshPath);
  }
  if (entities.sky) ReadSkyDome(*entities.sky, rig.sky);
  if (entities.shadows) ReadShadowSettings(*entities.shadows, rig.shadows);
  ReadLightsAndProbes(file, rig);
  if (entities.lightArray) rig.globalLights = ReadGlobalLights(file, *entities.lightArray);
  return rig;
}

std::string LightRigPath(int stadiumId, bool rain) {
  if (stadiumId == kMenuRig) return "Asset/model/light/#Win/MatchMenu.fpkd";
  if (stadiumId == kStripsRig) return "Asset/model/light/#Win/Default.fpkd";
  char buf[96];
  std::snprintf(buf, sizeof buf, "Asset/model/bg/st%03d/light/#Win/light_st%03d_a%c.fpkd",
                stadiumId, stadiumId, rain ? 'r' : 'f');
  return buf;
}

std::optional<LightRig> LoadLightRig(const PesVfs& vfs, int stadiumId, bool rain,
                                     std::string* error) {
  const std::string path = LightRigPath(stadiumId, rain);
  auto blob = vfs.Read(path, error);
  if (!blob) return std::nullopt;
  auto fpkd = FpkArchive::Parse(*blob, error);
  if (!fpkd) return std::nullopt;
  auto payload = fpkd->Fox2Member(*blob, error);
  if (!payload) {
    if (error) *error = path + ": " + *error;
    return std::nullopt;
  }
  auto fox2 = ParseFox2(*payload, error);
  if (!fox2) {
    if (error) *error = path + ": " + *error;
    return std::nullopt;
  }
  auto rig = ParseLightRig(*fox2, error);
  if (!rig && error) *error = path + ": " + *error;
  return rig;
}

namespace {
// A black body's colour at luminance 1, linear sRGB: its chromaticity after Kim et al. (2002), as PES has it (0x14168D870, 0x14168DDB0).
Vec3 BlackBody(double kelvin) {
  const double t = 1000.0 / kelvin, t2 = t * t, t3 = t2 * t;
  const double x = kelvin <= 4000 ? -0.2661239 * t3 - 0.2343580 * t2 + 0.8776956 * t + 0.179910 : -3.0258469 * t3 + 2.1070379 * t2 + 0.2226347 * t + 0.240390;
  const double y = kelvin <= 2222   ? ((-1.1063814 * x - 1.34811020) * x + 2.18555832) * x - 0.20219683
                   : kelvin <= 4000 ? ((-0.9549476 * x - 1.37418593) * x + 2.09137015) * x - 0.16748867
                                    : ((3.0817580 * x - 5.87338670) * x + 3.75112997) * x - 0.37001483;
  const double X = x / y, Z = (1.0 - x - y) / y;
  return {3.2404542 * X - 1.5371385 - 0.4985314 * Z, -0.9692660 * X + 1.8760108 + 0.0415560 * Z, 0.0556434 * X - 0.2040259 + 1.0572252 * Z};
}
}  // namespace

Vec3 LampLight(const RigLight& lamp) {
  constexpr double WHITE_KELVIN = 6500;
  const Vec3 body = BlackBody(lamp.temperature), white = BlackBody(WHITE_KELVIN);
  constexpr double HALF_DEGREE = std::numbers::pi / 360.0;
  const double rim = std::cos(lamp.umbraAngle * HALF_DEGREE), full = std::cos(lamp.penumbraAngle * HALF_DEGREE);
  const double solid_angle = lamp.spot ? 2.0 * std::numbers::pi * (1.0 - full + (full - rim) / (1.0 + lamp.attenuationExponent)) : 4.0 * std::numbers::pi;
  const double scale = white.y * lamp.lumen * lamp.powerScale / (std::numbers::pi * solid_angle);
  return {lamp.color.x * body.x / white.x * scale, lamp.color.y * body.y / white.y * scale, lamp.color.z * body.z / white.z * scale};
}

LampCone FitCone(const RigLight& lamp) {
  constexpr double HALF_DEGREE = std::numbers::pi / 360.0;
  const double rim = 1.0 - std::cos(lamp.umbraAngle * HALF_DEGREE);  // of 1 - cos a, as all below
  const double falling = (std::cos(lamp.penumbraAngle * HALF_DEGREE) - 1.0 + rim) / rim, power = 1.0 / std::max(lamp.attenuationExponent, 0.1);
  const double at34 = 1.0 - falling * std::pow(0.75, power), at14 = 1.0 - falling * std::pow(0.25, power);
  const double exponent = std::log(3.0) / std::log(at14 / at34);
  const double end = std::min(rim * at14 / std::pow(0.75, 1.0 / exponent), 1.0);
  return {std::acos(1.0 - end) / HALF_DEGREE / 2.0, exponent};
}

namespace {
const TimeSpanSettings kEmptySpan;
}  // namespace
const TimeSpanSettings& LightRig::SpanForDayNight(bool night, int season) const {
  // The slot mapper (report §2.3): each span name's suffix sets the slots it
  // fills; later spans overwrite earlier ones.
  int daySummer = -1, dayWinter = -1, nightSummer = -1, nightWinter = -1;
  for (size_t i = 0; i < spans.size(); ++i) {
    const std::string& n = spans[i].name;
    if (n.ends_with("_day_s"))
      daySummer = int(i);
    else if (n.ends_with("_day_w"))
      dayWinter = int(i);
    else if (n.ends_with("_night_s"))
      nightSummer = int(i);
    else if (n.ends_with("_night_w"))
      nightWinter = int(i);
    else if (n.ends_with("_day")) {
      daySummer = dayWinter = int(i);
    } else if (n.ends_with("_night")) {
      nightSummer = nightWinter = int(i);
    }
  }
  int idx = 0;
  if (!night)
    idx = season == 1 ? dayWinter : daySummer;
  else
    idx = season == 1 ? nightWinter : nightSummer;
  if (idx < 0) idx = 0;
  if (spans.empty()) return kEmptySpan;
  if (size_t(idx) >= spans.size()) idx = int(spans.size()) - 1;
  return spans[size_t(idx)];
}

const TimeSpanSettings& LightRig::SpanForTime(int hour, int minute) const {
  if (spans.empty()) return kEmptySpan;
  size_t idx = 0;
  const int t = hour * 60 + minute;
  for (size_t i = 0; i < spans.size(); ++i)
    if (spans[i].startHour * 60 + spans[i].startMinute <= t) idx = i;
  return spans[idx];
}

std::optional<std::vector<uint8_t>> FpkMember(std::span<const uint8_t> fpkBlob,
                                              std::string_view memberSuffix, std::string* error) {
  auto fpk = FpkArchive::Parse(fpkBlob, error);
  if (!fpk) return std::nullopt;
  for (const auto& e : fpk->entries)
    if (e.path.size() >= memberSuffix.size() &&
        e.path.compare(e.path.size() - memberSuffix.size(), memberSuffix.size(), memberSuffix) ==
            0 &&
        uint64_t(e.offset) + e.size <= fpkBlob.size())
      return std::vector<uint8_t>(fpkBlob.data() + e.offset, fpkBlob.data() + e.offset + e.size);
  if (error) *error = "no fpk member ends with " + std::string(memberSuffix);
  return std::nullopt;
}

}  // namespace pes
