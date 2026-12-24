#include "pes_match_nets.hpp"

#include <bit>
#include <cmath>
#include <cstring>
#include <vector>

#include "pes_dispatch.hpp"
#include "pes_state.hpp"

// The match posts the ball to the net it is near (0x1404560E0) and clears a net (0x1420B2BD9); the drawing side's receiver
// (0x1419C4260) hands both to the net's node, slots +0x68 and +0x78. Here they wait until PES's frame is over.
void __real_ball(PesState& s) __asm__("__real__Z16pes_fn_141EAE180R8PesState");
void __wrap_ball(PesState& s) __asm__("__wrap__Z16pes_fn_141EAE180R8PesState");
void __real_clear(PesState& s) __asm__("__real__Z16pes_fn_141EAE080R8PesState");
void __wrap_clear(PesState& s) __asm__("__wrap__Z16pes_fn_141EAE080R8PesState");

namespace {

constexpr int RCX = 1, RDX = 2, RSP = 4;  // the numbers x86 gives them
constexpr uint64_t kNodeType = 0x142AA2880, kNodeState = 0x80, kNodeHandle = 0x190;  // SceneGoalnetNodeImpl, its GoalnetHandle*
constexpr uint32_t kReady = 7;
constexpr uint64_t kAddSphere = 0x14199DB50, kClear = 0x14199DC90, kStep = 0x14199EA20;  // of the handle: 0x141A323E0, 0x141A32410, 0x141A33970
constexpr uint64_t kSeconds = 0x38, kPoints = 0x88, kPointCorners = 0x10, kPointPlace = 0x50;  // GoalnetHandle; GoalnetClothPoint: a vector of uint32_t

struct Sphere { uint32_t kind; float place[3], radius; uint8_t follows; };  // follows: moves from the place it had last
struct Net { uint64_t handle = 0; std::vector<Sphere> spheres; bool clear = false; uint16_t follows[pes::kNetCorners] = {}; };
Net g_nets[pes::kMatchNets];
int g_known = 0;

template <typename T>
T At(uint64_t at) {
  T value;
  std::memcpy(&value, reinterpret_cast<const void*>(at), sizeof value);
  return value;
}

uint64_t Point(const Net& net, int i) { return At<uint64_t>(At<uint64_t>(net.handle + kPoints) + 8 * uint64_t(i)); }

void Call(PesState& s, uint64_t va, uint64_t handle, const Sphere* sphere = nullptr) {
  constexpr uint64_t kRoom = 0x80, kFifth = 0x28;  // below what the state's own frame holds; where the fifth argument lies
  const uint64_t rsp = s.gpr[RSP], no_return = 0;
  s.gpr[RSP] = rsp - kRoom;
  s.gpr[RCX] = handle;
  if (sphere) {
    s.gpr[RDX] = sphere->kind;
    std::memcpy(s.xmm[2], &sphere->place[0], sizeof(float));
    std::memcpy(s.xmm[3], &sphere->place[1], sizeof(float));
    const uint64_t rest[] = {std::bit_cast<uint32_t>(sphere->place[2]), std::bit_cast<uint32_t>(sphere->radius), sphere->follows};
    std::memcpy(reinterpret_cast<void*>(s.gpr[RSP] + kFifth), rest, sizeof rest);
  }
  std::memcpy(reinterpret_cast<void*>(s.gpr[RSP]), &no_return, sizeof no_return);
  pes_dispatch_lookup(va).fn(s);
  s.gpr[RSP] = rsp;
}

}  // namespace

void __wrap_ball(PesState& s) {
  constexpr uint64_t kFifth = 0x28;
  if (const uint32_t goal = uint32_t(s.gpr[RCX]); goal < pes::kMatchNets) {
    Sphere sphere;
    sphere.kind = uint32_t(s.gpr[RDX]);
    std::memcpy(sphere.place, reinterpret_cast<const void*>(s.gpr[8]), sizeof sphere.place);
    std::memcpy(&sphere.radius, s.xmm[3], sizeof sphere.radius);
    sphere.follows = At<uint8_t>(s.gpr[RSP] + kFifth);
    g_nets[goal].spheres.push_back(sphere);
  }
  __real_ball(s);
}
void __wrap_clear(PesState& s) {
  if (const uint32_t goal = uint32_t(s.gpr[RCX]); goal < pes::kMatchNets) g_nets[goal].spheres.clear(), g_nets[goal].clear = true;
  __real_clear(s);
}

void AddNet(uint64_t node) {
  if (g_known == pes::kMatchNets || At<uint64_t>(node) != kNodeType || At<uint32_t>(node + kNodeState) != kReady) return;
  Net& net = g_nets[g_known++];
  net.handle = At<uint64_t>(node + kNodeHandle);
  for (int i = 0; i < pes::kNetPoints; ++i) {
    const uint64_t corners = Point(net, i) + kPointCorners;
    for (uint64_t at = At<uint64_t>(corners); at < At<uint64_t>(corners + 8); at += sizeof(uint32_t))
      if (const uint32_t corner = At<uint32_t>(at); corner < pes::kNetCorners) net.follows[corner] = uint16_t(i);
  }
}

void StepNets(PesState& s, float seconds) {
  for (Net& net : g_nets) {
    if (net.handle) {
      if (net.clear) Call(s, kClear, net.handle);
      for (const Sphere& sphere : net.spheres) Call(s, kAddSphere, net.handle, &sphere);
      std::memcpy(reinterpret_cast<void*>(net.handle + kSeconds), &seconds, sizeof seconds);
      Call(s, kStep, net.handle);
    }
    net.spheres.clear();
    net.clear = false;
  }
}

void ReadNets(pes::MatchNets& nets) {
  for (int n = 0; n < pes::kMatchNets; ++n) {
    if (!g_nets[n].handle) return;
    for (int i = 0; i < pes::kNetPoints; ++i)
      std::memcpy(nets.points[n][i], reinterpret_cast<const void*>(Point(g_nets[n], i) + kPointPlace), sizeof nets.points[n][i]);
    std::memcpy(nets.follows[n], g_nets[n].follows, sizeof nets.follows[n]);
  }
  nets.known = 1;
}

namespace {
float Single(const PesState& s, int of) { float x; return std::memcpy(&x, s.xmm[of], sizeof x), x; }
void Return(PesState& s, float x) { std::memset(s.xmm[0], 0, sizeof s.xmm[0]), std::memcpy(s.xmm[0], &x, sizeof x); }
void SquareRoot(PesState& s) { Return(s, std::sqrt(Single(s, 0))); }
void Power(PesState& s) { Return(s, std::pow(Single(s, 0), Single(s, 1))); }
}  // namespace

PesFn NetMath(uint64_t va) {
  constexpr uint64_t kSquareRoot = 0x1415A1780, kPower = 0x1415A17CE;  // PES's thunks for the C library's sqrtf and powf
  return va == kSquareRoot ? SquareRoot : va == kPower ? Power : nullptr;
}
