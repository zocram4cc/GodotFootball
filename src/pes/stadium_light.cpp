#include "pes/stadium_light.hpp"

#include <cstdio>
#include <cstring>

#include "pes/fpk.hpp"

namespace pes {
namespace {
constexpr size_t kPuvHead = 8, kPieceHead = 24;         // ".puv": marker, pieces; a piece: 16 bytes id, points, 2046
constexpr size_t kRtexWidth = 32, kRtexHead = 48;       // ".rnt": "FORM" size "RTEX" ... "BODY" size, width, height, 8 bytes, pixels
constexpr const char* kQuality = "_High";               // ponytail: PES's setting has a Medium too

template <class T>
T At(std::span<const uint8_t> d, size_t at) {
  T v;
  std::memcpy(&v, d.data() + at, sizeof v);
  return v;
}
}  // namespace

std::optional<std::map<std::string, std::vector<Vec2>>> ParseLightPlaces(std::span<const uint8_t> puv, std::string* error) {
  std::map<std::string, std::vector<Vec2>> out;
  const auto cut = [&] { *error = "light places: the file ends early"; return std::nullopt; };
  if (puv.size() < kPuvHead) return cut();
  size_t at = kPuvHead;
  for (uint32_t left = At<uint32_t>(puv, 4); left > 0; --left) {
    if (puv.size() - at < kPieceHead) return cut();
    char id[33];
    std::snprintf(id, sizeof id, "%016llx%016llx", static_cast<unsigned long long>(At<uint64_t>(puv, at)),
                  static_cast<unsigned long long>(At<uint64_t>(puv, at + 8)));
    const size_t points = At<uint32_t>(puv, at + 16);
    at += kPieceHead;
    if ((puv.size() - at) / (2 * sizeof(float)) < points) return cut();
    std::vector<Vec2>& places = out[id];
    places.reserve(points);
    for (size_t i = 0; i < points; ++i, at += 2 * sizeof(float)) places.push_back({At<float>(puv, at), At<float>(puv, at + sizeof(float))});
  }
  return out;
}

std::optional<StadiumLight> LoadStadiumLight(const PesVfs& vfs, int stadium_id) {
  char path[64];
  std::snprintf(path, sizeof path, "Asset/model/bg/st%03d/#Win/st%03d.fpk", stadium_id, stadium_id);
  std::string error;
  const auto pack = vfs.Read(path, &error);
  const auto fpk = pack ? FpkArchive::Parse(*pack, &error) : std::nullopt;
  if (!fpk) return std::nullopt;
  const auto file = [&](const char* ending) -> std::span<const uint8_t> {
    const std::string name = std::string(kQuality) + ending;
    for (const auto& e : fpk->entries)
      if (e.path.ends_with(name)) return std::span<const uint8_t>(*pack).subspan(e.offset, e.size);
    return {};
  };
  const auto places = file(".puv"), normals = file(".rnt");
  if (places.empty() || normals.size() < kRtexHead) return std::nullopt;
  auto parsed = ParseLightPlaces(places, &error);
  if (!parsed) return std::nullopt;
  StadiumLight out{std::move(*parsed), At<int>(normals, kRtexWidth), At<int>(normals, kRtexWidth + 4), {}};
  const size_t bytes = size_t(out.width) * size_t(out.height) * 4;
  if (normals.size() - kRtexHead < bytes) return std::nullopt;
  out.normals.assign(normals.begin() + kRtexHead, normals.begin() + kRtexHead + ptrdiff_t(bytes));
  return out;
}

}  // namespace pes
