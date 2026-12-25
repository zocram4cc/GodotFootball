#include "pes_match_light.hpp"

#include <xmmintrin.h>

#include <bit>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <vector>

#include "pes_dispatch.hpp"
#include "pes_state.hpp"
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
constexpr int RAX = 0, RCX = 1, RDX = 2, RSP = 4;
PesState* g_s;
FloatMode g_pes_mode;
uint64_t g_pitch, g_texture[2];

template <typename T>
T At(uint64_t at) { T v; std::memcpy(&v, reinterpret_cast<const void*>(at), sizeof v); return v; }
template <typename T>
void Put(uint64_t at, T v) { std::memcpy(reinterpret_cast<void*>(at), &v, sizeof v); }

uint64_t Block(uint64_t bytes) {
  const uint64_t at = pes_native_block(*g_s, bytes, 128);
  std::memset(reinterpret_cast<void*>(at), 0, bytes);
  return at;
}
uint64_t Call(uint64_t va, std::initializer_list<uint64_t> args, std::initializer_list<std::pair<int, float>> floats = {}) {
  PesState& s = *g_s;
  constexpr int kReg[] = {RCX, RDX, 8, 9};
  const uint64_t rsp = s.gpr[RSP], zero = 0;
  s.gpr[RSP] = rsp - 0x100;
  size_t n = 0;
  for (uint64_t a : args) { if (n < 4) s.gpr[kReg[n]] = a; else Put(s.gpr[RSP] + 0x28 + 8 * (n - 4), a); ++n; }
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
File Load(const std::string& path) {
  std::ifstream in(path, std::ios::binary);
  const std::vector<char> b((std::istreambuf_iterator<char>(in)), {});
  if (b.empty()) return {};
  File f{Block(b.size() + 128), b.size()};
  std::memcpy(reinterpret_cast<void*>(f.at), b.data(), b.size());
  return f;
}
void Dump(const std::string& path, uint64_t at, uint64_t size) { std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(at), std::streamsize(size)); }

void Lock(PesState& s) {  // 0x14167E480(texture, mip, slice, {pitch, bits}*)
  const uint64_t out = s.gpr[9];
  Put(out, g_pitch), Put(out + 8, g_texture[s.gpr[RCX] - 1]);
}
void Unlock(PesState&) {}
}  // namespace

PesFn LightService(uint64_t va) { return !g_s ? nullptr : va == 0x14167E480 ? Lock : va == 0x14167E6B0 ? Unlock : nullptr; }

StadiumDay DayOf(const pes::PesVfs& vfs, int stadium) {
  StadiumDay day;
  std::string error;
  const auto rig = pes::LoadLightRig(vfs, stadium, false, &error);
  const auto sky = pes::LoadAtsh(vfs, stadium, false, &error);
  if (!rig || !sky) return day;
  const pes::TimeSpanSettings& span = rig->SpanForDayNight(false, 0);
  const pes::LightSettings& s = span.settings;
  const int hour = s.overrideDateTime ? s.dateTimeHour : span.startHour, minute = s.overrideDateTime ? s.dateTimeMinute : span.startMinute;
  day.to_sun = pes::KeyLightToDirection(rig->atmosphere, hour, minute);
  day.sun = pes::SunColour(s, &*sky, false, hour, minute);
  day.sky = pes::AtshSkySh(*sky, false, hour, minute);
  const double scale = rig->atmosphere.daySkyAmbientScale * rig->atmosphere.skyLightLuminanceScale;
  for (auto& c : day.sky) c = {c.x * scale, c.y * scale, c.z * scale};
  return day;
}

void SolveLight(PesState& state, const std::string& dir, const StadiumDay& day) {
  g_s = &state;
  const FloatMode entered;
  std::fprintf(stderr, "LIGHT entered with MXCSR %#x, x87 %#x\n", entered.sse, entered.x87);
  _mm_setcsr(0x1F80);  // the C++ start-up value: no exceptions
  g_pes_mode = FloatMode();
  const auto began = std::chrono::steady_clock::now();
  const auto say = [&](const char* what, uint64_t v = 0) {
    std::fprintf(stderr, "LIGHT %.2f s %s %#llx\n", std::chrono::duration<double>(std::chrono::steady_clock::now() - began).count(), what, (unsigned long long)v);
  };
  const std::string base = dir + "/st029_High";
  const uint64_t stream = Block(0x40), ret = Block(0x40), sys = Block(0x100);
  Call(0x142392980, {stream});
  const auto open = [&](const char* suffix) { const File f = Load(base + suffix); return f.at && (Call(0x142393B80, {stream, f.at, f.size}) & 0xFF); };
  if (open(".rc.sse")) Put(sys + 0x28, Call(0x14178D7D0, {stream, 0xFFFFFFFF}));
  if (open(".iw.sse")) Put(sys + 0x30, Call(0x14178D560, {stream, 0}));
  if (open(".caw")) Put(sys + 0x38, Call(0x14178D390, {stream, 0}));
  if (open(".vis")) Put(sys + 0x48, Call(0x14178D710, {stream}));
  for (int o : {0x28, 0x30, 0x38, 0x48}) say("core, workspace, colours, visibility", At<uint64_t>(sys + o));
  Call(0x14178DB40, {sys}, {{1, 0.9f}});  // the pack's secondaryBounceScale
  Call(0x14178DBD0, {sys, ret});
  say("buffers", At<uint32_t>(ret));
  const uint32_t w = At<uint32_t>(At<uint64_t>(sys + 0x28) + 0x10), h = At<uint32_t>(At<uint64_t>(sys + 0x28) + 0x14);
  std::fprintf(stderr, "LIGHT map %u x %u\n", w, h);
  const File pat = Load(base + ".pat");
  Call(0x14178DA90, {sys, pat.at + 0x30, w, h});
  Put<uint64_t>(sys + 0xC0, 1), Put<uint64_t>(sys + 0xC8, 2);
  g_pitch = w * 4, g_texture[0] = Block(w * h * 4), g_texture[1] = Block(w * h * 4);
  const uint64_t light = Block(0x40), lights = Block(8), visible = Block(8);
  Put<uint32_t>(light, 2);
  const auto put3 = [](uint64_t at, const pes::Vec3& v, float w) { Put(at, float(v.x)), Put(at + 4, float(v.y)), Put(at + 8, float(v.z)), Put(at + 12, w); };
  put3(light + 0x10, {-day.to_sun.x, -day.to_sun.y, -day.to_sun.z}, 1), put3(light + 0x20, day.sun, 1);
  // The sky as PES gives it: its nine coefficients, turned into a cube of 2 x 2 texels a side.
  const uint64_t sky = Block(0x40), sky_rows = Block(9 * 16), made = Block(8);
  for (size_t i = 0; i < day.sky.size(); ++i) put3(sky_rows + 16 * i, day.sky[i], 0);
  Call(0x14178F3F0, {sky}), Call(0x14178FA70, {sky, made, 2, 0}), Call(0x14178F4F0, {sky, sky_rows, 1});
  const uint64_t env = At<uint64_t>(sky + 0x18);
  Put(lights, light);
  std::vector<uint64_t> sets;
  for (int i = 0;; ++i) {
    const File f = Load(dir + "/EnlightenProbeSet0000_PS_" + std::to_string(i) + ".ps.sse");
    if (!f.at) break;
    const uint64_t set = Block(0x50), args = Block(0x20);
    Put<uint32_t>(args, i + 1), Put(args + 0x10, f.at), Put(args + 0x18, f.size);
    Call(0x14178EF30, {set, ret, args});
    if (At<uint32_t>(ret) == 0) sets.push_back(set);
  }
  say("probe sets", sets.size());
  const uint64_t inputs = Block(8);
  Put(inputs, At<uint64_t>(sys + 0x70));
  for (int turn = 0; turn < 3; ++turn) {
    Call(0x14178E260, {sys, lights, visible, 1});
    say("lit");
    Call(0x14178DF90, {sys, inputs, 1, env, std::bit_cast<uint32_t>(1.0f)});
    say("solved");
  }
  for (uint64_t set : sets) Call(0x14178F290, {set, inputs, 1, env});
  say("probes");
  Dump(dir + "/out_irr.bin", g_texture[0], w * h * 4), Dump(dir + "/out_dir.bin", g_texture[1], w * h * 4);
  // What is no stand takes its light from the probes, through PES's own five 3D textures (docs/re/pes-re-stadium-light.md).
  constexpr uint64_t kGrid = 64, kLevels = 7, kAtlas = 96, kGridBytes = kGrid * kGrid * kGrid * kLevels * 4, kAtlasTexels = kAtlas * kAtlas * kAtlas;
  const uint64_t manager = Block(0x120), textures = Block(0x40), scratch = Block(0x100), grid = Block(kGridBytes);
  for (uint64_t c = 0; c < 3; ++c) Put(textures + 8 * c, Block(kAtlasTexels * 8));  // RGBA half: the light, and which way it comes from
  Put<uint32_t>(textures + 0x18, kAtlas * 8), Put<uint32_t>(textures + 0x1C, kAtlas * kAtlas * 8);
  Put(textures + 0x20, Block(kAtlasTexels * 2)), Put<uint32_t>(textures + 0x28, kAtlas * 2), Put<uint32_t>(textures + 0x2C, kAtlas * kAtlas * 2);
  Put(textures + 0x30, grid), Put<uint32_t>(textures + 0x38, kGrid * 4), Put<uint32_t>(textures + 0x3C, kGrid * kGrid * 4);
  Call(0x14238FB90, {manager}), Call(0x142390090, {manager, scratch, textures});
  for (uint64_t set : sets) Call(0x14238FD40, {manager, At<uint64_t>(set + 0x20), At<uint64_t>(set + 0x30)});
  say("probe sets in the textures");
  const uint64_t middle = Block(16), changed = Block(0x40), origin = Block(16);  // PES follows the camera; the pitch's middle serves the whole stadium
  Call(0x14238FEB0, {manager}), Call(0x142390480, {manager, middle});
  for (uint64_t set : sets) Call(0x1423904B0, {manager, At<uint64_t>(set + 0x20), 0, 1, changed});
  Call(0x142379CB0, {origin, At<uint64_t>(manager + 0x58)}), Call(0x142379D40, {At<uint64_t>(manager + 0x58)});
  float voxel;
  std::memcpy(&voxel, g_s->xmm[0], sizeof voxel);
  std::fprintf(stderr, "LIGHT voxel %g m, grid from %d %d %d\n", double(voxel), At<int>(origin), At<int>(origin + 4), At<int>(origin + 8));
  Dump(dir + "/probe_grid.bin", grid, kGridBytes);
  const char* const names[] = {"r", "g", "b"};
  for (uint64_t c = 0; c < 3; ++c) Dump(dir + "/probe_" + names[c] + ".bin", At<uint64_t>(textures + 8 * c), kAtlasTexels * 8);
  Dump(dir + "/probe_open.bin", At<uint64_t>(textures + 0x20), kAtlasTexels * 2);
  g_s = nullptr;
}
