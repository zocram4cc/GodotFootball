#include "pes_match_light.hpp"

#include <xmmintrin.h>

#include <bit>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <optional>
#include <vector>

#include "pes_dispatch.hpp"
#include "pes_match_memory.hpp"
#include "pes_state.hpp"
#include "pes/fox2.hpp"
#include "pes/fpk.hpp"
#include "pes/lighting.hpp"

uint64_t pes_native_block(PesState&, uint64_t bytes, uint64_t align);

namespace {
// The floating-point settings: PES's code may leave exceptions on, which would stop ours.
struct FloatMode {
  unsigned sse = _mm_getcsr();
  uint16_t x87;
  FloatMode() { __asm__("fnstcw %0" : "=m"(x87)); }
  void Set() const {
    _mm_setcsr(sse);
    __asm__("fldcw %0" : : "m"(x87));
  }
};
PesState* g_s;
FloatMode g_pes_mode;
uint64_t g_pitch, g_texture[2];

uint64_t Block(uint64_t bytes) {
  const uint64_t at = pes_native_block(*g_s, bytes, 128);
  std::memset(reinterpret_cast<void*>(at), 0, bytes);
  return at;
}
uint64_t Call(uint64_t va, std::initializer_list<uint64_t> args, std::initializer_list<std::pair<int, float>> floats = {}) {
  PesState& s = *g_s;
  constexpr Register kReg[] = {RCX, RDX, R8, R9};
  const uint64_t rsp = s.gpr[RSP], zero = 0;
  s.gpr[RSP] = rsp - 0x100;
  size_t n = 0;
  for (uint64_t a : args) { if (n < 4) s.gpr[kReg[n]] = a; else Store(s.gpr[RSP] + 0x28 + 8 * (n - 4), a); ++n; }
  for (const auto& [i, f] : floats) { std::memset(s.xmm[i], 0, 16); std::memcpy(s.xmm[i], &f, 4); }
  std::memcpy(reinterpret_cast<void*>(s.gpr[RSP]), &zero, 8);
  const FloatMode ours, before = g_pes_mode;
  g_pes_mode.Set();
  pes_dispatch_lookup(va).fn(s);
  g_pes_mode = FloatMode();
  ours.Set();
  if ((g_pes_mode.sse & ~0x3Fu) != (before.sse & ~0x3Fu) || g_pes_mode.x87 != before.x87)
    std::fprintf(stderr, "LIGHT %#llx left MXCSR %#x (was %#x), x87 %#x (was %#x)\n", (unsigned long long)va, g_pes_mode.sse, before.sse, g_pes_mode.x87, before.x87);
  s.gpr[RSP] = rsp;
  return s.gpr[RAX];
}
struct File { uint64_t at = 0, size = 0; };

void Lock(PesState& s) {  // 0x14167E480(texture, mip, slice, {pitch, bits}*)
  const uint64_t out = s.gpr[R9];
  Store(out, g_pitch), Store(out + 8, g_texture[s.gpr[RCX] - 1]);
}
void Unlock(PesState&) {}

// The sun and the sky of a match, as pes_lighting.cpp sets them for the picture.
struct Day {
  pes::Vec3 to_sun, sun;
  std::array<pes::Vec3, 9> sky;
};
std::optional<Day> DayOf(const pes::PesVfs& vfs, const StadiumLightWish& wish, std::string* error) {
  const auto rig = pes::LoadLightRig(vfs, wish.stadium, wish.bad_weather, error);
  const auto sky = rig ? pes::LoadAtsh(vfs, wish.stadium, wish.bad_weather, error) : std::nullopt;
  if (!sky) return std::nullopt;
  const pes::TimeSpanSettings& span = rig->SpanForDayNight(wish.night, wish.season);
  const pes::LightSettings& s = span.settings;
  const int hour = s.overrideDateTime ? s.dateTimeHour : span.startHour, minute = s.overrideDateTime ? s.dateTimeMinute : span.startMinute;
  Day day{pes::KeyLightToDirection(rig->atmosphere, hour, minute), {}, pes::AtshSkySh(*sky, wish.bad_weather, hour, minute)};
  if (rig->atmosphere.HasSunLight() && s.sunLightMode != pes::LightSettings::SUN_DISABLE && pes::SunHorizonFade({-day.to_sun.x, -day.to_sun.y, -day.to_sun.z}) > 0)
    day.sun = pes::SunColour(s, &*sky, wish.bad_weather, hour, minute);
  for (auto& c : day.sky) c = c * float(rig->atmosphere.daySkyAmbientScale)  /* not skyLightLuminanceScale: PES gives that to its exposure meter only (0x141683A70) */;
  return day;
}

// How much of the light a second bounce keeps: the stadium's own setting.
float SecondBounce(const pes::PesVfs& vfs, const std::string& scene) {
  constexpr float kNone = 1.0f;
  std::string error;
  const auto pack = vfs.Read(scene + "d", &error);
  const auto files = pack ? pes::FpkArchive::Parse(*pack, &error) : std::nullopt;
  if (!files) return kNone;
  for (const auto& e : files->entries)
    if (e.path.ends_with(".fox2"))
      if (const auto fox = pes::ParseFox2(std::span<const uint8_t>(*pack).subspan(e.offset, e.size), &error))
        for (const auto& entity : fox->entities)
          if (const auto* scale = entity.className == "EnlightenSystemContainer" ? entity.Find("secondaryBounceScale") : nullptr; scale && !scale->values.empty())
            return float(scale->values[0].d);
  return kNone;
}
}  // namespace

// The solver writes through the drawing side's textures; while it runs, these two hand it memory of ours. In the emulator's build they come by
// their address (LightService), in the release PES's functions call each other and the linker puts these in between.
extern "C" {
void __real__Z16pes_fn_14167E480R8PesState(PesState& s);
void __real__Z16pes_fn_14167E6B0R8PesState(PesState& s);
void __wrap__Z16pes_fn_14167E480R8PesState(PesState& s) { g_s ? Lock(s) : __real__Z16pes_fn_14167E480R8PesState(s); }
void __wrap__Z16pes_fn_14167E6B0R8PesState(PesState& s) { g_s ? Unlock(s) : __real__Z16pes_fn_14167E6B0R8PesState(s); }
}
PesFn LightService(uint64_t va) { return !g_s ? nullptr : va == 0x14167E480 ? Lock : va == 0x14167E6B0 ? Unlock : nullptr; }

namespace {

// PES's EnlightenSystem of the stands (+0x28 core, +0x30 workspace, +0x38 colours, +0x48 visibility), as its loader fills it.
constexpr uint64_t kCore = 0x28, kWorkspace = 0x30, kColours = 0x38, kVisibility = 0x48, kInput = 0x70, kTextures = 0xC0, kRtexHead = 0x30;
constexpr const char* kQuality = "_High";  // ponytail: PES's setting has a Medium too

// The stadium's pack, as PES's loader takes its files out of it.
struct Pack {
  const std::vector<uint8_t>& bytes;
  const pes::FpkArchive& files;
  // A copy in PES's memory of the first file with this ending; {} when there is none.
  File Load(const std::string& ending) const {
    for (const auto& e : files.entries)
      if (e.path.ends_with(ending)) {
        const File f{Block(e.size + 128), e.size};
        std::memcpy(reinterpret_cast<void*>(f.at), bytes.data() + e.offset, e.size);
        return f;
      }
    return {};
  }
};

struct Stands {
  uint64_t system, returned;  // the EnlightenSystem; where its functions put what they return
  uint32_t width, height;     // of the light's texture
};
struct Probes {
  uint64_t textures, grid;  // PES's manager's five textures; the grid's
};

void Put3(uint64_t at, const pes::Vec3& v, float w) { Store(at, float(v.x)), Store(at + 4, float(v.y)), Store(at + 8, float(v.z)), Store(at + 12, w); }

// The stands' precomputed light out of the pack into `stands`, and the textures the solver writes; what is wrong when it cannot be.
const char* LoadStands(const Pack& pack, float second_bounce, Stands& stands) {
  Call(0x1416F0750, {});
  const uint64_t stream = Block(0x40), ret = Block(0x40), sys = Block(0x100);
  stands.system = sys, stands.returned = ret;
  Call(0x142392980, {stream});
  const auto open = [&](const char* ending) {
    const File f = pack.Load(std::string(kQuality) + ending);
    return f.at && (Call(0x142393B80, {stream, f.at, f.size}) & 0xFF);
  };
  if (!open(".rc.sse")) return "this stadium brings no precomputed light";
  Store(sys + kCore, Call(0x14178D7D0, {stream, 0xFFFFFFFF}));
  if (open(".iw.sse")) Store(sys + kWorkspace, Call(0x14178D560, {stream, 0}));
  if (open(".caw")) Store(sys + kColours, Call(0x14178D390, {stream, 0}));
  if (open(".vis")) Store(sys + kVisibility, Call(0x14178D710, {stream}));
  const File colours = pack.Load(std::string(kQuality) + ".pat");
  if (!At<uint64_t>(sys + kCore) || !At<uint64_t>(sys + kWorkspace) || !At<uint64_t>(sys + kVisibility) || !colours.at) return "the stadium's light files are not readable";
  Call(0x14178DB40, {sys}, {{1, second_bounce}});
  Call(0x14178DBD0, {sys, ret});
  const uint64_t core = At<uint64_t>(sys + kCore);
  stands.width = At<uint32_t>(core + 0x10), stands.height = At<uint32_t>(core + 0x14);
  Call(0x14178DA90, {sys, colours.at + kRtexHead, stands.width, stands.height});
  Store<uint64_t>(sys + kTextures, 1), Store<uint64_t>(sys + kTextures + 8, 2);  // what Lock() above knows them by
  const uint64_t map_bytes = uint64_t(stands.width) * stands.height * 4;
  g_pitch = stands.width * 4, g_texture[0] = Block(map_bytes), g_texture[1] = Block(map_bytes);
  return nullptr;
}

// The solver's sets of probes in the pack (_PS_0, _PS_1, ...), as many as it brings.
std::vector<uint64_t> LoadProbeSets(const Pack& pack, uint64_t returned) {
  std::vector<uint64_t> sets;
  for (int i = 0;; ++i) {
    const File f = pack.Load("_PS_" + std::to_string(i) + ".ps.sse");
    if (!f.at) break;
    const uint64_t set = Block(0x50), args = Block(0x20);
    Store<uint32_t>(args, i + 1), Store(args + 0x10, f.at), Store(args + 0x18, f.size);
    Call(0x14178EF30, {set, returned, args});
    if (At<uint32_t>(returned) == 0) sets.push_back(set);
  }
  return sets;
}

struct Sky {
  uint64_t lights, visible;  // the sun as the solver takes it: a list of one
  uint64_t around;           // the sky as a cube
};
// The day's sun and sky in PES's memory.
Sky MakeSky(const Day& day) {
  constexpr uint32_t kFromFarAway = 2;
  const uint64_t light = Block(0x40), lights = Block(8), visible = Block(8);
  Store(light, kFromFarAway), Put3(light + 0x10, {-day.to_sun.x, -day.to_sun.y, -day.to_sun.z}, 1), Put3(light + 0x20, day.sun, 1);
  Store(lights, light);
  // The sky as PES gives it: its nine coefficients, turned into a cube of 2 x 2 texels a side.
  const uint64_t sky = Block(0x40), sky_rows = Block(day.sky.size() * 16), made = Block(8);
  for (size_t i = 0; i < day.sky.size(); ++i) Put3(sky_rows + 16 * i, day.sky[i], 0);
  Call(0x14178F3F0, {sky}), Call(0x14178FA70, {sky, made, 2, 0}), Call(0x14178F4F0, {sky, sky_rows, 1});
  return {lights, visible, At<uint64_t>(sky + 0x18)};
}

// The stands' light under this sky; `inputs` is what the probes take it from afterwards.
void SolveStands(const Stands& stands, const Sky& sky, uint64_t inputs) {
  Store(inputs, At<uint64_t>(stands.system + kInput));
  constexpr int kTurns = 3;  // after a change of its lights PES solves three times (0x1416F0B20), a bounce more each time
  for (int turn = 0; turn < kTurns; ++turn) {
    Call(0x14178E260, {stands.system, sky.lights, sky.visible, 1});
    Call(0x14178DF90, {stands.system, inputs, 1, sky.around, std::bit_cast<uint32_t>(1.0f)});
  }
}

// What is no stand takes its light from the probes, through PES's own five 3D textures (docs/re/pes-re-stadium-light.md).
constexpr uint64_t kGrid = 64, kLevels = 7, kAtlas = 96, kGridBytes = kGrid * kGrid * kGrid * kLevels * 4, kAtlasTexels = kAtlas * kAtlas * kAtlas;

// Solves the probes' light; returns the size of the finest level's cell, 0 when the stadium brings no probes.
float SolveProbes(const std::vector<uint64_t>& sets, uint64_t inputs, uint64_t around, Probes& probes) {
  constexpr uint64_t kProbeCore = 0x20, kProbeLight = 0x30, kPppiWorkspace = 0x58;
  const uint64_t manager = Block(0x120), textures = Block(0x40), scratch = Block(0x100), grid = Block(kGridBytes);
  probes = {textures, grid};
  for (uint64_t c = 0; c < 3; ++c) Store(textures + 8 * c, Block(kAtlasTexels * 8));  // RGBA half: the light, and which way it comes from
  Store<uint32_t>(textures + 0x18, kAtlas * 8), Store<uint32_t>(textures + 0x1C, kAtlas * kAtlas * 8);
  Store(textures + 0x20, Block(kAtlasTexels * 2)), Store<uint32_t>(textures + 0x28, kAtlas * 2), Store<uint32_t>(textures + 0x2C, kAtlas * kAtlas * 2);
  Store(textures + 0x30, grid), Store<uint32_t>(textures + 0x38, kGrid * 4), Store<uint32_t>(textures + 0x3C, kGrid * kGrid * 4);
  Call(0x14238FB90, {manager}), Call(0x142390090, {manager, scratch, textures});
  for (uint64_t set : sets) Call(0x14178F290, {set, inputs, 1, around}), Call(0x14238FD40, {manager, At<uint64_t>(set + kProbeCore), At<uint64_t>(set + kProbeLight)});
  // PES moves the grid along with the camera; round the pitch's middle its finest level reaches 64 m each way.
  const uint64_t middle = Block(16), changed = Block(0x40);
  Call(0x14238FEB0, {manager}), Call(0x142390480, {manager, middle});
  for (uint64_t set : sets) Call(0x1423904B0, {manager, At<uint64_t>(set + kProbeCore), 0, 1, changed});
  Call(0x142379D40, {At<uint64_t>(manager + kPppiWorkspace)});
  float cell_m = 0;
  std::memcpy(&cell_m, g_s->xmm[0], sizeof cell_m);
  if (sets.empty()) cell_m = 0;
  return cell_m;
}

// One file (StadiumLightFile), whole or not at all: another match may be waiting for the same.
bool WriteLightFile(const std::string& out_path, const Stands& stands, const Probes& probes, float cell_m) {
  const std::string unfinished = out_path + ".part";
  {
    std::ofstream out(unfinished, std::ios::binary);
    const auto write = [&](uint64_t at, uint64_t bytes) { out.write(reinterpret_cast<const char*>(at), std::streamsize(bytes)); };
    const StadiumLightFile file_head{kStadiumLightMark, stands.width, stands.height, cell_m};
    const uint64_t map_bytes = uint64_t(stands.width) * stands.height * 4;
    out.write(reinterpret_cast<const char*>(&file_head), sizeof file_head);
    write(g_texture[0], map_bytes), write(g_texture[1], map_bytes), write(probes.grid, kGridBytes);
    for (uint64_t c = 0; c < 3; ++c) write(At<uint64_t>(probes.textures + 8 * c), kAtlasTexels * 8);
    if (!out.flush()) return false;
  }
  std::error_code moved;
  std::filesystem::rename(unfinished, out_path, moved);
  return !moved;
}

// The whole solve, with the solver's memory and float settings in place; what is wrong when it fails.
const char* Solve(const Pack& pack, const pes::PesVfs& vfs, const std::string& scene, const Day& day, const std::string& out_path) {
  Stands stands{};
  if (const char* wrong = LoadStands(pack, SecondBounce(vfs, scene), stands)) return wrong;
  const Sky sky = MakeSky(day);
  const std::vector<uint64_t> sets = LoadProbeSets(pack, stands.returned);
  const uint64_t inputs = Block(8);
  SolveStands(stands, sky, inputs);
  Probes probes{};
  const float cell_m = SolveProbes(sets, inputs, sky.around, probes);
  return WriteLightFile(out_path, stands, probes, cell_m) ? nullptr : "the stadium's light cannot be written";
}

}  // namespace

bool SolveStadiumLight(PesState& state, const pes::PesVfs& vfs, const StadiumLightWish& wish, const std::string& out_path, std::string* error) {
  char scene[64];
  std::snprintf(scene, sizeof scene, "Asset/model/bg/st%03d/#Win/st%03d.fpk", wish.stadium, wish.stadium);
  const auto pack = vfs.Read(scene, error);
  const auto files = pack ? pes::FpkArchive::Parse(*pack, error) : std::nullopt;
  const auto day = files ? DayOf(vfs, wish, error) : std::nullopt;
  if (!day) return false;

  g_s = &state;
  const FloatMode entered;
  _mm_setcsr(0x1F80);  // the C++ start-up value: no exceptions
  g_pes_mode = FloatMode();
  const char* const wrong = Solve({*pack, *files}, vfs, scene, *day, out_path);
  entered.Set(), g_s = nullptr;
  if (wrong) *error = wrong;
  return !wrong;
}
