// The match light rig as Godot nodes (docs: docs/re/pes-re-lighting.md §0-8).
// Every number comes from the rig file: the sun direction from the §3.3 fit,
// the sky coefficients from TppAtmosphere, the floodlights (§4.2) and probes
// Exposure and the grading pair are the post chain's (godot/post); the
// tonemapper stays LINEAR here.

#include "gdext/pes_lighting.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <numbers>
#include <thread>
#include <vector>

#include <godot_cpp/classes/compositor.hpp>
#include <godot_cpp/classes/cubemap.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/directional_light3d.hpp>
#include <godot_cpp/classes/engine.hpp>
#include <godot_cpp/classes/environment.hpp>
#include <godot_cpp/classes/omni_light3d.hpp>
#include <godot_cpp/classes/reflection_probe.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/sky.hpp>
#include <godot_cpp/classes/spot_light3d.hpp>
#include <godot_cpp/classes/world_environment.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include "gdext/pes_texture.hpp"
#include "pes/old_stadium.hpp"
#include "pes/lighting.hpp"
#include "pes/sky_tables.hpp"
#include "pes/rpd.hpp"

namespace godot {
namespace {

constexpr const char* SKY_SHADER = "res://shaders/pes_sky.gdshader";

// A fox-space (x,y,z,w) quat as a Godot quaternion; fox space is Godot space.
Quaternion ToGd(const pes::Quat& q) { return Quaternion(float(q.x), float(q.y), float(q.z), float(q.w)); }
Vector3 ToGd(const pes::Vec3& v) { return Vector3(v.x, v.y, v.z); }
// Fox→Godot basis: translation * rotation * scale (pes_model.cpp).
Transform3D Placement(const pes::Transform& t) {
  Basis b(ToGd(t.rotation));
  b.scale(Vector3(t.scale.x, t.scale.y, t.scale.z));
  return Transform3D(b, ToGd(t.translation));
}
// Spot axis: the rig's spots shine along local −Y (report §4.2); Godot's SpotLight3D shines along −Z, so its −Z is first laid on −Y and the
// rig's turn follows. (The menus' lamps then point at the man's chest, and the floodlights at the pitch.)
Basis SpotBasis(const Quaternion& q) { return Basis(q) * Basis(Vector3(1, 0, 0), -1.57079632679f); }

// A span switches the groups of lights and probes it names. What no span of the rig names is never switched: it stays on (the pitch's own spots in most rigs).
bool GroupOn(const std::vector<std::string>& chain, const pes::TimeSpanSettings& span, const pes::LightRig& rig) {
  const auto names = [](const pes::TimeSpanSettings& s, const std::string& group) { return std::find(s.groups.begin(), s.groups.end(), group) != s.groups.end(); };
  return std::all_of(chain.begin(), chain.end(), [&](const std::string& group) {
    return names(span, group) || std::none_of(rig.spans.begin(), rig.spans.end(), [&](const auto& s) { return names(s, group); });
  });
}

void ClearChildren(Node3D* n) {
  for (int i = n->get_child_count() - 1; i >= 0; --i) {
    Node* c = n->get_child(i);
    n->remove_child(c);
    c->queue_free();
  }
}

// The post chain's constants (docs/re/pes-re-lighting.md Part C §1, OBS FUN_1416c7930):
// the adaptation step uses 0.98^(60·dt) with dt = 1/60 (the live tod+0x120).
constexpr double kAdaptDecayBase = 0.98;
constexpr double kAdaptRatePerSecond = 60.0;
constexpr double kAdaptDtSeconds = 1.0 / 60.0;

// The post chain's GPU parameters, in the layout godot/post/pes_post.glsl reads: the exposure
// law, the adaptation rate and what bare sky counts. The grading pair takes none.
constexpr int kPostParamFloats = 7;  // godot/post/pes_post_effect.gd PARAM_FLOATS
PackedFloat32Array PostParams(const pes::ExposureSettings& s, const pes::PluginSettings& plugin, double sky) {
  PackedFloat32Array p;
  p.resize(kPostParamFloats);
  p[0] = float(s.key);
  p[1] = float(s.compensation);
  p[2] = float(s.min);
  p[3] = float(s.max);
  p[4] = float(plugin.tonemapSpeed);
  // The adaptation step gain 1 − 0.98^(60·dt), dt = 1/60 per rendered frame.
  p[5] = float(1.0 - std::pow(kAdaptDecayBase, kAdaptRatePerSecond * kAdaptDtSeconds));
  p[6] = float(sky);
  return p;
}

// The table Sky_Draw looks the sky up in: both weathers' sets mixed by the cloudiness (PES mixes
// the two look-ups, which is the same), the unused one not built.
Ref<ImageTexture> SkyTableTexture(const pes::Atmosphere& a) {
  auto colour = [](const pes::Vec3& v) { return pes::SkyColour{float(v.x), float(v.y), float(v.z)}; };
  const float cloudiness = float(a.cloudiness);
  const unsigned threads = std::max(1u, std::thread::hardware_concurrency());
  std::vector<float> table;
  if (cloudiness < 1) {
    table = pes::BuildSkyTable({colour(a.rayleighScattering), float(a.rayleighHeightScale), colour(a.mieScattering),
                                float(a.mieHeightScale / 1000.0), float(a.mieAnisotropy), float(a.mieAbsorptionRate)},
                               a.multiScatteringOrder, threads);
  }
  if (cloudiness > 0) {
    const std::vector<float> cloudy = pes::BuildSkyTable(
        {colour(a.rayleighScatteringOfCloudySky), pes::CLOUDY_HEIGHT_RAYLEIGH, colour(a.mieScatteringOfCloudySky),
         pes::CLOUDY_HEIGHT_MIE, float(a.mieAnisotropyOfCloudySky), float(a.mieAbsorptionRate)},
        a.multiScatteringOrder, threads);
    if (table.empty()) table = cloudy;
    for (size_t i = 0; i < table.size(); i++) table[i] += (cloudy[i] - table[i]) * cloudiness;
  }
  PackedByteArray data;
  data.resize(int64_t(table.size() * sizeof(float)));
  std::memcpy(data.ptrw(), table.data(), table.size() * sizeof(float));
  return ImageTexture::create_from_image(
      Image::create_from_data(pes::SKY_WIDTH, pes::SKY_HEIGHT, false, Image::FORMAT_RGBAF, data));
}

}  // namespace

void PesLighting::_bind_methods() {
  ClassDB::bind_method(D_METHOD("setup", "library", "stadium_id", "weather", "time_zone",
                                "season", "hour", "minute"),
                       &PesLighting::setup);
  ClassDB::bind_method(D_METHOD("prepare", "library", "stadium_id", "weather"), &PesLighting::prepare);
}

Ref<ImageTexture> PesLighting::SkyTable(int stadium_id, bool rain, const pes::Atmosphere& atmosphere) {
  if (sky_table_.is_null() || sky_table_of_ != std::pair(stadium_id, rain)) {
    sky_table_ = SkyTableTexture(atmosphere);
    sky_table_of_ = {stadium_id, rain};
  }
  return sky_table_;
}

void PesLighting::prepare(const Ref<PesLibrary>& library, int stadium_id, int weather) {
  if (library.is_null()) return;
  std::string err;  // setup() says what is wrong
  if (const auto rig = pes::LoadLightRig(library->vfs(), stadium_id, weather != 0, &err)) SkyTable(stadium_id, weather != 0, rig->atmosphere);
}

double Luminance(const pes::Vec3& c) { return 0.2126 * c.x + 0.7152 * c.y + 0.0722 * c.z; }

// What a floodlight gives the grass in the middle of the pitch.
double OnTheSpot(const pes::RigLight& lamp) {
  const Vector3 from = ToGd(lamp.transform.translation), way = -from.normalized();
  const Vector3 looks = -Transform3D(SpotBasis(ToGd(lamp.transform.rotation)), from).basis.get_column(2).normalized();
  const pes::LampCone cone = pes::FitCone(lamp);
  const double d2 = from.length_squared(), edge = std::cos(Math::deg_to_rad(cone.halfAngle)), along = looks.dot(way);
  if (d2 <= 0 || along <= edge) return 0;
  const double falls = 1 / d2 - d2 / std::pow(lamp.outerRange, 4), share = 1 - std::pow((1 - along) / (1 - edge), cone.exponent);
  return std::max(falls, 0.0) * share * std::max(-way.y, real_t(0)) * Luminance(pes::LampLight(lamp));
}

// An old stadium's light pictures are in units of their own. They are brought into this game's by the grass: the middle of the pitch is as bright by
// the old stadium's light as by this game's (`here`). Returns how many times brighter this game's is.
double SetOldLight(const pes::PesVfs& vfs, int number, int weather, bool night, const pes::OldStadiumLight& light, double here) {
  constexpr float kFloodlights = 1.947f;  // field_night_g3's
  constexpr float kPi = std::numbers::pi_v<float>;
  const float down = std::max(0.0f, -light.sun_travel.y) / kPi;
  const Vector3 sun = Vector3(light.sun_colour.x, light.sun_colour.y, light.sun_colour.z) * down;
  const std::string folder = pes::OldStadiumFolder(number) + "texture/" + pes::ConditionSuffix(night, weather) + "/";
  std::string err;
  const bool floodlit = sun == Vector3() || (weather != pes::kWeatherFine && vfs.Exists(folder + "st_shade.dds"));
  double there = floodlit ? kFloodlights : Luminance({sun.x, sun.y, sun.z});
  const auto middle = [&](const char* name) {
    const Ref<Image> image = vfs.Exists(folder + name) ? LoadPesPixels(vfs, folder + name, &err) : Ref<Image>();
    return image.is_valid() ? image->get_pixel(image->get_width() / 2, image->get_height() / 2) : Color(0, 0, 0, 1);
  };
  const Color ambient = middle("st_ambient.dds");
  if (floodlit) there *= std::pow(middle("st_shade.dds").a, 2);
  there += Luminance({ambient.r * ambient.r, ambient.g * ambient.g, ambient.b * ambient.b});
  RenderingServer* server = RenderingServer::get_singleton();
  server->global_shader_parameter_set("pes_old_sun", sun);
  const double times = there > 0 && here > 0 ? here / there : 1.0;
  server->global_shader_parameter_set("pes_old_light", times);
  return times;
}

// The probes' own baked cubemaps of this time span, for the surfaces that mirror sharply (pes_mirror.gdshaderinc): PES's
// foremost probe first, the one over all (priority as the rest, a box of 1 m) last. Kept alive by `kept`.
void SetMirrors(const pes::PesVfs& vfs, int stadium_id, bool rain, const pes::LightRig& rig, const std::string& span,
                Array* kept) {
  RenderingServer* server = RenderingServer::get_singleton();
  server->global_shader_parameter_set("pes_mirrors", 0.0);
  kept->clear();
  std::string path = pes::LightRigPath(stadium_id, rain), err;
  path.pop_back();  // .fpkd -> .fpk
  const auto pack = vfs.Read(path, &err);
  if (!pack) return;
  const pes::ProbeCubes cubes = pes::ParseProbeCubes(*pack, &err);
  if (cubes.cubes.empty()) return;

  std::vector<const pes::RigProbe*> probes;
  for (const pes::RigProbe& p : rig.probes)
    if (p.enable && cubes.Find(p.name, span)) probes.push_back(&p);
  constexpr size_t kMirrors = 6;
  std::stable_sort(probes.begin(), probes.end(), [](const pes::RigProbe* a, const pes::RigProbe* b) {
    const auto rank = [](const pes::RigProbe* p) { return std::make_pair(p->box.x * p->box.y * p->box.z > 1.0f, p->priority); };
    return rank(a) > rank(b);
  });
  if (probes.empty()) return;
  if (probes.size() > kMirrors) probes.erase(probes.begin() + kMirrors - 1, probes.end() - 1);

  PackedByteArray places;
  places.resize(int64_t(probes.size()) * 3 * 16);
  for (size_t i = 0; i < probes.size(); ++i) {
    const pes::RigProbe& p = *probes[i];
    const float row[12] = {p.origin.x, p.origin.y, p.origin.z, 0, p.box.x, p.box.y, p.box.z, float(p.intensity),
                           p.capture.x, p.capture.y, p.capture.z, 0};
    std::memcpy(places.ptrw() + i * sizeof row, row, sizeof row);

    const pes::ProbeCube& cube = *cubes.Find(p.name, span);
    Array faces;
    for (int f = 0; f < 6; ++f) {
      const auto mips = cubes.Face(cube, f);
      PackedByteArray data;
      data.resize(int64_t(mips.size()) + 2 * 16);  // the file stops at 4x4; Godot wants 2x2 and 1x1 too, a block each
      std::memcpy(data.ptrw(), mips.data(), mips.size());
      for (int k = 0; k < 2; ++k) std::memcpy(data.ptrw() + mips.size() + 16 * k, mips.data() + mips.size() - 16, 16);
      faces.push_back(Image::create_from_data(cube.size, cube.size, true, Image::FORMAT_BPTC_RGBFU, data));
    }
    Ref<Cubemap> map;
    map.instantiate();
    map->create_from_images(faces);
    kept->push_back(map);
    server->global_shader_parameter_set(String("pes_mirror_") + String::num_int64(int64_t(i)), map);
  }
  const Ref<ImageTexture> table = ImageTexture::create_from_image(
      Image::create_from_data(3, int(probes.size()), false, Image::FORMAT_RGBAF, places));
  kept->push_back(table);
  server->global_shader_parameter_set("pes_mirror_places", table);
  server->global_shader_parameter_set("pes_mirrors", double(probes.size()));
}

bool PesLighting::setup(const Ref<PesLibrary>& library, int stadium_id, int weather,
                        int time_zone, int season, int hour, int minute) {
  if (library.is_null()) {
    UtilityFunctions::push_error("PesLighting: no library");
    return false;
  }
  const bool rain = weather != 0;  // rain and snow both load the rain rig (§2.2)
  std::string err;
  auto rig = pes::LoadLightRig(library->vfs(), stadium_id, rain, &err);
  if (!rig) {
    UtilityFunctions::push_error("PesLighting: ", err.c_str());
    return false;
  }
  const pes::TimeSpanSettings& span =
      hour < 0 ? rig->SpanForDayNight(time_zone != 0, season) : rig->SpanForTime(hour, minute);
  const pes::LightSettings& s = span.settings;
  const int useHour = s.overrideDateTime ? s.dateTimeHour : span.startHour;
  const int useMinute = s.overrideDateTime ? s.dateTimeMinute : span.startMinute;

  // The sun, off when the span disables it. Its basis −Z is the light direction.
  const pes::Vec3 toSun = pes::KeyLightToDirection(rig->atmosphere, useHour, useMinute);
  const int old = library->vfs().OldStadium();
  const pes::OldStadiumLight old_light = old ? pes::LoadOldStadiumLight(library->vfs(), old, weather, time_zone != 0) : pes::OldStadiumLight();
  const bool old_sun = old_light.sun_colour.x + old_light.sun_colour.y + old_light.sun_colour.z > 0;
  // An old stadium's light pictures were made with its own sun: the shadows fall as they do there.
  const pes::Vec3 lightDir = old_sun ? old_light.sun_travel : pes::Vec3{-toSun.x, -toSun.y, -toSun.z};
  const double fade = pes::SunHorizonFade(lightDir);
  const bool sunOn = rig->outdoors && rig->atmosphere.HasSunLight() && s.sunLightMode != pes::LightSettings::SUN_DISABLE && fade > 0;
  const std::optional<pes::AtshTable> atsh = pes::LoadAtsh(library->vfs(), stadium_id, rain, &err);
  const pes::Vec3 sunColour =
      pes::SunColour(s, atsh ? &*atsh : nullptr, rain, useHour, useMinute);
  ClearChildren(this);

  DirectionalLight3D* sun = memnew(DirectionalLight3D);
  sun->set_name("Sun");
  sun->set_transform(Transform3D(Basis().looking_at(Vector3(lightDir.x, lightDir.y, lightDir.z)),
                                 Vector3()));
  // pes_light.gdshaderinc has no 1/π, as PES's shaders, so the light carries PES's colour as it is: its largest channel in
  // the lux, the ratios in the colour. Godot decodes a light colour from sRGB (measured), so the ratios are encoded.
  const float peak = std::max({sunColour.x, sunColour.y, sunColour.z, 1e-6f});
  sun->set("light_intensity_lux", peak);
  sun->set_color(Color(sunColour.x / peak, sunColour.y / peak, sunColour.z / peak).linear_to_srgb());
  // No angular size: PES's shadow filter does not widen with distance (SSLighting_Sun_PrecomputeShadow: 8 taps within two
  // texels, or the precomputed map), and the sun row's disk, cb3[1].w, is 0 in capture seq28042.
  sun->set_shadow(rig->atmosphere.localFlags & pes::Atmosphere::LOCAL_SUN_SHADOW);
  sun->set("directional_shadow_mode", DirectionalLight3D::SHADOW_PARALLEL_4_SPLITS);
  // PES's moving shadows end at shadowRange, but a map of the whole stadium's own shadow, made once, darkens every place beyond as well
  // (SSLighting_Sun_PrecomputeShadow, t4). Here the last split does that map's work.
  constexpr float kWholeStadium_m = 400, kNearest = 0.35f;  // the longest look across a stadium; the first split's share of the fine range
  sun->set("directional_shadow_max_distance", kWholeStadium_m);
  sun->set("directional_shadow_split_1", kNearest * float(rig->atmosphere.hiResShadowRange) / kWholeStadium_m);
  sun->set("directional_shadow_split_2", float(rig->atmosphere.hiResShadowRange) / kWholeStadium_m);
  sun->set("directional_shadow_split_3", float(rig->atmosphere.shadowRange) / kWholeStadium_m);
  sun->set("directional_shadow_fade_start", 1.0f);
  sun->set_param(Light3D::PARAM_SHADOW_BLUR, float(rig->shadows.shadowBlurRadius));
  sun->set_param(Light3D::PARAM_SHADOW_OPACITY, float(rig->shadows.shadowOpacity));
  sun->set_visible(sunOn);
  add_child(sun);
  // PES's composition of the grass knows the sun's direction and whether the match has one (pes_grass_sheen.gdshaderinc).
  RenderingServer::get_singleton()->global_shader_parameter_set(
      "pes_sun_travel", Vector4(float(lightDir.x), float(lightDir.y), float(lightDir.z), sunOn ? 1.0f : 0.0f));

  // The moon takes over when the sun is out (Part B §10): straight down,
  // moonLux × moonColor. Negligible next to the floodlights; kept for the sky.
  DirectionalLight3D* moon = memnew(DirectionalLight3D);
  moon->set_name("Moon");
  moon->set_rotation(Vector3(-1.57079632679f, 0, 0));  // straight down
  moon->set("light_intensity_lux", float(s.moonLux));
  moon->set_color(Color(rig->atmosphere.moonColor.x, rig->atmosphere.moonColor.y,
                        rig->atmosphere.moonColor.z));
  moon->set_visible(rig->outdoors && !sunOn);
  add_child(moon);

  // Floodlights (§4.2): temperature, ranges, cone and falloff from the file; visibility from the span's proxy groups. PES's light at a distance d
  // (SSLighting_Spot, SSLighting_Point): 1/d^2 - d^2/R^4, no exponent; Godot's is (1 - (d/r)^4)^2 d^-n, so n = 2 and r^4 = 2 R^4: within 0.06 of
  // PES's to 0.7 R, where the old r = R was a quarter too dark.
  constexpr float kFalloff = 2.0f, kRange = 1.1892071f;
  for (const pes::RigLight& l : rig->lights) {
    if (!l.enable) continue;
    Light3D* node = nullptr;
    if (l.spot) {
      SpotLight3D* spot = memnew(SpotLight3D);
      const pes::LampCone cone = pes::FitCone(l);
      spot->set("spot_range", float(l.outerRange) * kRange);
      spot->set("spot_angle", float(cone.halfAngle));
      spot->set("spot_attenuation", kFalloff);
      spot->set("spot_angle_attenuation", float(cone.exponent));
      spot->set_transform(Transform3D(SpotBasis(ToGd(l.transform.rotation)),
                                      ToGd(l.transform.translation)));
      node = spot;
    } else {
      OmniLight3D* omni = memnew(OmniLight3D);
      omni->set("omni_range", float(l.outerRange) * kRange);
      omni->set("omni_attenuation", kFalloff);
      node = omni;
    }
    node->set_name(String(l.name.c_str()));
    // Godot divides a spot's lumens by pi and a point's by 4 pi, and decodes the colour from sRGB.
    const pes::Vec3 light = pes::LampLight(l);
    const float brightest = std::max({float(light.x), float(light.y), float(light.z), 1e-6f});
    node->set("light_intensity_lumens", brightest * float((l.spot ? 1.0 : 4.0) * std::numbers::pi));
    node->set_color(Color(light.x / brightest, light.y / brightest, light.z / brightest).linear_to_srgb());
    node->set_param(Light3D::PARAM_SPECULAR, l.hasSpecular ? 1.0f : 0.0f);
    node->set_param(Light3D::PARAM_SIZE, float(l.lightSize));
    node->set_shadow(l.castShadow);
    node->set_visible(GroupOn(l.groups, span, *rig));
    if (!l.spot) node->set_transform(Transform3D(Basis(), ToGd(l.transform.translation)));
    add_child(node);
  }

  // Reflection probes (Part B §6): box from the file, capture offset from the
  // capture position, symmetric blend from the tightest inner scale, ONCE —
  // the baked .rpd cannot load into a Godot probe (report §6).
  for (const pes::RigProbe& p : rig->probes) {
    if (!p.enable) continue;
    ReflectionProbe* probe = memnew(ReflectionProbe);
    probe->set_ambient_mode(ReflectionProbe::AMBIENT_DISABLED);  // it gives reflections; PES's diffuse sky light is SH_SphereMap alone (pes_light.gdshaderinc)
    probe->set_name(String(p.name.c_str()));
    probe->set_position(ToGd(p.origin));
    probe->set_size(ToGd(p.box));
    probe->set_origin_offset(Vector3(p.capture.x - p.origin.x, p.capture.y - p.origin.y,
                                     p.capture.z - p.origin.z));
    float inner = 1.0f;
    for (int a = 0; a < 3; ++a)
      for (int e = 0; e < 2; ++e) inner = std::min(inner, float(p.innerScale[a][e]));
    const float tight = std::min({p.box.x, p.box.y, p.box.z});
    probe->set_blend_distance((1.0f - inner) * tight / 2.0f);
    probe->set_intensity(float(p.intensity));
    probe->set_enable_box_projection(true);
    probe->set_as_interior(false);
    probe->set_update_mode(ReflectionProbe::UPDATE_ONCE);
    probe->set_visible(GroupOn(p.groups, span, *rig));
    add_child(probe);
  }

  double old_times = 1;
  if (old) {
    double here = sunOn ? Luminance(sunColour) * std::max(0.0f, -lightDir.y) : 0.0;
    if (atsh) {
      const auto sky = pes::SkyIrradiance(pes::AtshSkySh(*atsh, rain, useHour, useMinute), rig->atmosphere.daySkyAmbientScale);
      const auto up = [&](const auto& m) { return float(m[2][2] + m[2][3] + m[3][2] + m[3][3]); };  // straight up: (0, 0, 1, 1)
      here += Luminance({up(sky[0]), up(sky[1]), up(sky[2])});
    }
    for (const pes::RigLight& l : rig->lights)
      if (l.enable && l.spot && GroupOn(l.groups, span, *rig)) here += OnTheSpot(l);
    old_times = SetOldLight(library->vfs(), old, weather, time_zone != 0, old_light, here);
  }
  SetMirrors(library->vfs(), stadium_id, rain, *rig, span.name, &mirrors_);
  // With PES's baked cubes, a scene's metal mirrors those (pes_scene_objects.gd puts it on this layer). Without, Godot's.
  if (!mirrors_.is_empty()) {
    constexpr uint32_t kAllLayers = 0xFFFFF, kBakedMirrorLayer = 1u << 18;
    const TypedArray<Node> probes = find_children("*", "ReflectionProbe", false, false);
    for (int64_t i = 0; i < probes.size(); ++i)
      Object::cast_to<ReflectionProbe>(probes[i])->set_reflection_mask(kAllLayers & ~kBakedMirrorLayer);
  }

  // Sky + environment on the sibling WorldEnvironment named by the scene; the
  // shader carries the decoded TppAtmosphere coefficients and the sun state.
  Node* parent = get_parent();
  WorldEnvironment* wenv = parent ? Object::cast_to<WorldEnvironment>(parent->get_node_or_null("WorldEnvironment")) : nullptr;
  if (wenv) {
    Ref<Environment> env = wenv->get_environment();
    if (env.is_valid()) {
      Ref<Shader> skyShader = ResourceLoader::get_singleton()->load(SKY_SHADER);
      Ref<ShaderMaterial> skyMat;
      skyMat.instantiate();
      skyMat->set_shader(skyShader);
      const pes::Atmosphere& a = rig->atmosphere;
      skyMat->set_shader_parameter("beta_rayleigh", Vector3(a.rayleighScattering.x, a.rayleighScattering.y, a.rayleighScattering.z));
      skyMat->set_shader_parameter("height_rayleigh", float(a.rayleighHeightScale));
      skyMat->set_shader_parameter("beta_mie", Vector3(a.mieScattering.x, a.mieScattering.y, a.mieScattering.z));
      skyMat->set_shader_parameter("height_mie", float(a.mieHeightScale / 1000.0));
      skyMat->set_shader_parameter("mie_g", float(a.mieAnisotropy));
      skyMat->set_shader_parameter("mie_absorption", float(a.mieAbsorptionRate));
      skyMat->set_shader_parameter("cloudiness", float(a.cloudiness));
      skyMat->set_shader_parameter("beta_rayleigh_cloudy",
                                   Vector3(a.rayleighScatteringOfCloudySky.x, a.rayleighScatteringOfCloudySky.y, a.rayleighScatteringOfCloudySky.z));
      skyMat->set_shader_parameter("beta_mie_cloudy", Vector3(a.mieScatteringOfCloudySky.x, a.mieScatteringOfCloudySky.y, a.mieScatteringOfCloudySky.z));
      skyMat->set_shader_parameter("height_rayleigh_cloudy", pes::CLOUDY_HEIGHT_RAYLEIGH);
      skyMat->set_shader_parameter("height_mie_cloudy", pes::CLOUDY_HEIGHT_MIE);
      skyMat->set_shader_parameter("sky_table", SkyTable(stadium_id, rain, a));
      // The sky's sun and moon/airglow intensities are lux·π·skyColorSunScale (sun-radiance §1.6: the live
      // moon slot reads 0.6283 = moonLux·π·0.2); the span's skyLightSunScale is not in them.
      const pes::SkyIntensities radiance = pes::SkyRadianceScales(s, a, pes::SunToDirection(a, useHour, useMinute));
      skyMat->set_shader_parameter("sun_direction", Vector3(radiance.to_light.x, radiance.to_light.y, radiance.to_light.z));
      skyMat->set_shader_parameter("sun_intensity", float(radiance.sun));
      skyMat->set_shader_parameter("star_intensity", float(radiance.star));
      // Fox's sky-light SH9 (docs/re/pes-re-lighting.md Part B §5): the span's .atsh row, rendered on the
      // sky's AT_CUBEMAP pass (pes_sky.gdshader), so Godot's sky ambient is its convolution.
      skyMat->set_shader_parameter("ambient_scale", float(a.skyLightLuminanceScale));
      const char* const NAMES[] = {"pes_ambient_r", "pes_ambient_g", "pes_ambient_b"};
      if (!atsh) {
        const Projection none(Vector4(), Vector4(), Vector4(), Vector4());
        for (const char* name : NAMES) RenderingServer::get_singleton()->global_shader_parameter_set(name, none);
      } else {
        const auto row = pes::AtshSkySh(*atsh, rain, useHour, useMinute);
        const auto m = pes::SkyIrradiance(row, a.daySkyAmbientScale);
        for (int c = 0; c < 3; ++c) {
          Projection p;
          for (int i = 0; i < 4; ++i) p.columns[i] = Vector4(m[c][i][0], m[c][i][1], m[c][i][2], m[c][i][3]);
          RenderingServer::get_singleton()->global_shader_parameter_set(NAMES[c], p);
        }
        for (int k = 0; k < 9; ++k) {
          const pes::Vec3& c = row[k];
          skyMat->set_shader_parameter(godot::String("ambient_sh9_") + godot::String::num_int64(k),
                                       Vector3(c.x, c.y, c.z));
        }
      }
      skyMat->set_shader_parameter("ground_color",
                                    Vector3(a.groundColor.x, a.groundColor.y, a.groundColor.z));
      Ref<Sky> sky;
      sky.instantiate();
      sky->set_material(skyMat);
      env->set_sky(sky);
      env->set_background(Environment::BG_SKY);
      // The sky shader already emits radiance in cd/m² (inscatter·phase·sunLux·π·
      // skyColorSunScale, report Part B §10); Godot's physical-units sky gain
      // (background_intensity, default 30000 nits) must stay the identity.
      env->set_bg_intensity(1.0f);
      env->set_ambient_source(Environment::AMBIENT_SOURCE_SKY);
      // The sky feeds the diffuse ambient only: PES's SH sky light is diffuse (Part B §5), and its reflections come
      // from the probes built above (Part B §6), not from the sky. So the environment's reflection source is off.
      env->set_reflection_source(Environment::REFLECTION_SOURCE_DISABLED);
      // Only for materials without PES's light (pes_light.gdshaderinc has its own from cb7): Godot convolves the
      // rows once more, so their directional part is weaker than PES's here.
      env->set_ambient_light_energy(float(a.daySkyAmbientScale));
      // Global height fog (Fog_DrawVolume): density/1000, height scale/1000, in a colour of its own that is next to nothing beside a lit stadium: over
      // 70 m it takes 1.4 % of the light. Godot's aerial perspective would put as much of the sky's light in its place, and that shows.
      env->set_fog_enabled(s.globalFogEnabled);
      env->set_fog_mode(Environment::FOG_MODE_EXPONENTIAL);
      env->set_fog_light_color(
          Color(float(s.globalFogColor.x), float(s.globalFogColor.y), float(s.globalFogColor.z)));
      env->set_fog_density(float(s.globalFogDensity / 1000.0));
      env->set_fog_height_density(float(s.globalFogHeightScale / 1000.0));
      env->set_fog_aerial_perspective(0.0f);
      env->set_fog_sky_affect(0.0f);
      // Tonemap stays LINEAR: the post chain (PesPostEffect) grades the frame, so
      // Godot's own tonemapper is an identity here.
      env->set_tonemapper(Environment::TONE_MAPPER_LINEAR);
      env->set_glow_enabled(false);
    }
  }
  // Exposure and the grading pair belong to the post chain: the PesPostEffect
  // on the camera's compositor takes the rig's values (godot/post/pes_post_effect.gd).
  RenderingServer::get_singleton()->global_shader_parameter_set("pes_board_intensity", Vector4(s.modelIntensityBillNormal, s.modelIntensityAd, s.modelIntensityTvBox, s.modelIntensityTvLine));
  RenderingServer::get_singleton()->global_shader_parameter_set("pes_film_intensity", s.modelIntensityBillMovie);
  Camera3D* camera = parent ? Object::cast_to<Camera3D>(parent->get_node_or_null("Camera3D")) : nullptr;
  if (camera && camera->get_compositor().is_valid()) {
    Dictionary post;
    const double sky = atsh ? pes::SkyMeterLuminance(pes::AtshSkySh(*atsh, rain, useHour, useMinute), rig->atmosphere) : 0.0;
    // An old stadium's picture never leaves the exposures its file gives; they are for its light, which was brought into this game's.
    const auto within = [&](pes::ExposureSettings e) {
      if (!old || old_light.least_exposure <= 0 || old_light.most_exposure < old_light.least_exposure) return e;
      e.min = std::log2(old_light.least_exposure / old_times) - e.compensation, e.max = std::log2(old_light.most_exposure / old_times) - e.compensation;
      e.initial = std::clamp(e.initial, e.min, e.max);
      return e;
    };
    const pes::ExposureSettings in_play = within(s.gameExposure);
    post["params"] = PostParams(in_play, rig->plugin, sky);
    post["scene_params"] = PostParams(within(s.demoExposure), rig->plugin, sky);
    post["initial_ev"] = in_play.initial;
    Array effects = camera->get_compositor()->get("compositor_effects");
    for (int i = 0; i < effects.size(); ++i) {
      Object* effect = effects[i];
      if (effect && effect->has_method("configure")) effect->call("configure", post);
    }
  }
  return true;
}

}  // namespace godot
