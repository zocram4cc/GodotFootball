// The two goal nets' cloth for PES's own start: PES's drawing side makes it with the net's model (0x141A32A20), and that side does not run here.
// The same calls in the same order, on the install's own model and cloth file; the nets then lie in the state a match starts from.
#include <array>
#include <cstring>
#include <numeric>
#include <string>
#include <vector>

#include "pes/fmdl.hpp"
#include "pes/fpk.hpp"
#include "pes_match_boot.hpp"
#include "pes_match_files.hpp"
#include "pes_match_memory.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_process.hpp"
#include "pes_state.hpp"

namespace {

std::vector<std::array<float, 4>> g_corners, g_normals;  // of the net being made, a triangle's three after another

uint64_t Allocate(uint64_t bytes) {
  constexpr uint64_t kAllocate = 0x1403FB410, kAlignment = 0x10;
  uint32_t kind = 1;  // as the cloth's own calls have it
  return CallPes(kAllocate, {reinterpret_cast<uint64_t>(&kind), bytes, kAlignment});
}

std::vector<uint8_t> ReadWhole(const std::string& path) {
  const int64_t size = g_files.Size(path.c_str());
  if (size <= 0) Die(("the install lacks " + path).c_str());
  std::vector<uint8_t> bytes(static_cast<size_t>(size));
  if (g_files.Read(path.c_str(), 0, bytes.data(), bytes.size()) != size) Die(("cannot read " + path).c_str());
  return bytes;
}

// GoalnetHandle. Its constructor (0x141999F60) lies in the packer's code: beside its type, all the two nets of a running game hold is written by later calls.
uint64_t NewHandle() {
  constexpr uint64_t kBytes = 0x1A0, kType = 0x142A8CAE8;
  const uint64_t handle = Allocate(kBytes);
  std::memset(Bytes(handle), 0, kBytes);
  Store(handle, kType);
  return handle;
}

void MakeNet(const std::string& name) {
  constexpr uint64_t kReadCloth = 0x14199D380, kTakeTriangles = 0x14199E640, kTakeModel = 0x14199DE10, kFinish = 0x14199B300;
  constexpr uint64_t kMoves = 0x31, kSeconds = 0x38;
  constexpr float kFrame_s = 1.0f / 60;
  const std::vector<uint8_t> pack = ReadWhole("Asset/model/bg/common/goal/#Win/" + name + ".fpk");
  std::string error;
  const auto entries = pes::FpkArchive::Parse(pack, &error);
  if (!entries) Die(error.c_str());
  uint64_t cloth = 0, cloth_bytes = 0;
  std::optional<pes::Fmdl> model;
  for (const pes::FpkEntry& entry : entries->entries) {
    const std::span<const uint8_t> member(pack.data() + entry.offset, entry.size);
    if (entry.path.ends_with(".fmdl")) model = pes::ParseFmdl(member, &error);
    if (!entry.path.ends_with(".cloth")) continue;
    cloth = Allocate(cloth_bytes = member.size());  // PES keeps the file as long as the net
    std::memcpy(Bytes(cloth), member.data(), member.size());
  }
  if (!cloth || !model || model->meshes.empty()) Die((name + " has no model or no cloth").c_str());
  const pes::FmdlMesh& mesh = model->meshes.front();
  g_corners.clear(), g_normals.clear();
  for (const uint32_t vertex : mesh.indices) {
    g_corners.push_back({mesh.pos[vertex].x, mesh.pos[vertex].y, mesh.pos[vertex].z, 1});
    g_normals.push_back({mesh.nrm[vertex].x, mesh.nrm[vertex].y, mesh.nrm[vertex].z, 0});
  }
  std::vector<uint16_t> triangles(g_corners.size());
  std::iota(triangles.begin(), triangles.end(), uint16_t(0));
  // In place of the drawing side's mesh: the cloth asks it for nothing but NetCorner's answers and gives its reference back.
  uint32_t drawn[4] = {0, 0, 1 << 16, 0};
  uint64_t reference = reinterpret_cast<uint64_t>(drawn);

  const uint64_t handle = NewHandle();
  CallPes(kReadCloth, {handle, cloth, cloth_bytes});
  CallPes(kTakeTriangles, {handle, triangles.size(), reinterpret_cast<uint64_t>(triangles.data())});
  CallPes(kTakeModel, {handle, reinterpret_cast<uint64_t>(&reference)});
  CallPes(kFinish, {handle});
  Store(handle + kSeconds, kFrame_s);
  Store(handle + kMoves, uint8_t(1));
  KeepNet(handle);
}

// (mesh, out, triangle, use, set): the place of a triangle's corner in sets 0 to 2, its normal in 3 to 5.
void Corner(PesState& s) {
  constexpr uint64_t kFifth = 0x28;
  const uint32_t set = At<uint32_t>(s.gpr[RSP] + kFifth), corner = uint32_t(s.gpr[R8]) * 3 + set % 3;
  Store(s.gpr[RDX], (set < 3 ? g_corners : g_normals).at(corner));
  s.gpr[RAX] = s.gpr[RDX];
}

}  // namespace

PesFn NetCorner(uint64_t va) {
  constexpr uint64_t kVertex = 0x1423C8290;
  return va == kVertex && !g_corners.empty() ? Corner : nullptr;
}

void MakeNets() {
  for (const char* name : {"goalnet_l", "goalnet_r"}) MakeNet(name);
}
