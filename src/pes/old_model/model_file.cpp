// Layout knowledge from 4cc-studio's pes_model crate (MIT or Apache-2.0) and the pes-model Blender add-on; no code was copied.
#include "pes/old_model/model_file.hpp"

#include <algorithm>
#include <cstring>

namespace pes::oldmodel {
namespace {

constexpr char MAGIC[8] = {'M', 'O', 'D', 'E', 'L', 0, 0, 0};
constexpr size_t HEADER_BYTES = 24;  // magic, u32 16, u16 0, u16 version, u32 9, u32 flags
constexpr size_t SECTION_COUNT = 11;
enum Section { BONE_DATA = 0, GEOMETRY = 1, MESHES = 4, BONE_NAMES = 5, MATERIAL_NAMES = 6 };

constexpr uint32_t ENTRY_BONE_GROUP = 1, ENTRY_MATRIX = 7;  // section 0 record types

enum Datum : uint32_t {
  POSITION = 2, NORMAL = 3, COLOR = 4, UV0 = 7, UV1 = 8, UV2 = 9, UV3 = 10,
  TANGENT = 15, BITANGENT = 16, BONE_WEIGHTS = 17, BONE_INDICES = 18,
};
enum Format : uint32_t { F32X2 = 4, F32X3 = 5, F32X4 = 6, U8X4 = 8, COLOR8 = 9 };
constexpr uint32_t INDEX_U16 = 1;

// A view of the file that remembers the first read past its end.
class Reader {
 public:
  explicit Reader(std::span<const uint8_t> data) : data_(data) {}
  bool ok = true;
  // Reading nothing is never past the end: the stock meshes without vertices name data beyond the file.
  bool Has(size_t at, size_t n) {
    if (n && (at > data_.size() || n > data_.size() - at)) ok = false;
    return ok;
  }
  template <typename T>
  T At(size_t at) {
    T v{};
    if (Has(at, sizeof v)) std::memcpy(&v, data_.data() + at, sizeof v);
    return v;
  }
  uint32_t U32(size_t at) { return At<uint32_t>(at); }
  std::string String(size_t at) {
    if (!Has(at, 1)) return {};
    const auto* begin = data_.data() + at;
    const auto* end = static_cast<const uint8_t*>(std::memchr(begin, 0, data_.size() - at));
    if (!end) {
      ok = false;
      return {};
    }
    return {reinterpret_cast<const char*>(begin), size_t(end - begin)};
  }

 private:
  std::span<const uint8_t> data_;
};

// Every table of a .model: u32 offset of the first record, u32 count, u32 record size; a header may sit before the records.
struct Records {
  size_t at = 0, first = 0;
  uint32_t count = 0, size = 0;
  size_t Record(uint32_t i) const { return first + size_t(i) * size; }
};

Records ReadRecords(Reader& r, size_t at, uint32_t minSize) {
  Records out{at, at + r.U32(at), r.U32(at + 4), r.U32(at + 8)};
  // The whole run of records must lie in the file, which also bounds every count by the file's size.
  if (out.count && (out.size < minSize || !r.Has(out.first, size_t(out.count) * out.size))) r.ok = false;
  if (!r.ok) out.count = 0;
  return out;
}

// The index of the record of `table` that starts at file offset `at`, or -1.
int RecordAt(const Records& table, size_t at) {
  if (at < table.first || !table.size) return -1;
  const size_t i = (at - table.first) / table.size;
  return i < table.count && table.Record(uint32_t(i)) == at ? int(i) : -1;
}

std::vector<std::string> ReadNames(Reader& r, size_t section) {
  const Records table = ReadRecords(r, section, 4);
  std::vector<std::string> names;
  for (uint32_t i = 0; i < table.count && r.ok; ++i) names.push_back(r.String(section + r.U32(table.Record(i))));
  return names;
}

template <typename T>
bool ReadStream(Reader& r, size_t at, uint32_t count, std::vector<T>& out) {
  if (!r.Has(at, size_t(count) * sizeof(T))) return false;
  out.resize(count);
  for (uint32_t i = 0; i < count; ++i) out[i] = r.At<T>(at + size_t(i) * sizeof(T));
  return true;
}

bool ReadWeights(Reader& r, size_t at, uint32_t count, uint32_t format, std::vector<Vec4>& out) {
  if (format < F32X2 || format > F32X4) return false;
  const size_t width = format - F32X2 + 2;
  if (!r.Has(at, size_t(count) * width * 4)) return false;
  out.resize(count);
  for (uint32_t i = 0; i < count; ++i) {
    float w[4] = {};
    for (size_t k = 0; k < width; ++k) w[k] = r.At<float>(at + (size_t(i) * width + k) * 4);
    out[i] = {w[0], w[1], w[2], w[3]};
  }
  return true;
}

bool ReadJoints(Reader& r, size_t at, uint32_t count, std::vector<std::array<uint16_t, 4>>& out) {
  if (!r.Has(at, size_t(count) * 4)) return false;
  out.resize(count);
  for (uint32_t i = 0; i < count; ++i)
    for (size_t k = 0; k < 4; ++k) out[i][k] = r.At<uint8_t>(at + size_t(i) * 4 + k);
  return true;
}

// The vertex fields of one geometry record into `mesh`.
bool ReadVertices(Reader& r, size_t section, size_t fields, Mesh& mesh, std::string* error) {
  const Records table = ReadRecords(r, fields, 20);
  uint32_t vertices = 0;
  for (uint32_t i = 0; i < table.count && r.ok; ++i) {
    const size_t field = table.Record(i);
    const size_t data = section + r.U32(field);
    const uint32_t type = r.U32(field + 4), format = r.U32(field + 8), count = r.U32(field + 12);
    if (i && count != vertices) {
      *error = "vertex fields of one mesh differ in their vertex count";
      return false;
    }
    vertices = count;
    bool read = false;
    switch (type) {
      case POSITION: read = format == F32X3 && ReadStream(r, data, count, mesh.pos); break;
      case NORMAL: read = format == F32X3 && ReadStream(r, data, count, mesh.nrm); break;
      case TANGENT: read = format == F32X3 && ReadStream(r, data, count, mesh.tangent); break;
      case BITANGENT: read = format == F32X3 && ReadStream(r, data, count, mesh.bitangent); break;
      case UV0: read = format == F32X2 && ReadStream(r, data, count, mesh.uv0); break;
      case UV1: read = format == F32X2 && ReadStream(r, data, count, mesh.uv1); break;
      case UV2: read = format == F32X2 && ReadStream(r, data, count, mesh.uv2); break;
      case UV3: read = format == F32X2; break;  // the engine's model has three sets
      case COLOR: read = format == COLOR8; break;  // the engine's model has no vertex colour
      case BONE_WEIGHTS: read = ReadWeights(r, data, count, format, mesh.weights); break;
      case BONE_INDICES: read = format == U8X4 && ReadJoints(r, data, count, mesh.joints); break;
      default: break;
    }
    if (!read) {
      *error = r.ok ? "unknown vertex field " + std::to_string(type) + " of format " + std::to_string(format) : "vertex data past the end of the file";
      return false;
    }
  }
  if (!r.ok) {
    *error = "vertex data past the end of the file";
    return false;
  }
  if (mesh.pos.empty() && vertices) {
    *error = "a mesh has no positions";
    return false;
  }
  if (!mesh.joints.empty() && mesh.weights.empty()) mesh.weights.assign(mesh.joints.size(), {1, 0, 0, 0});
  return true;
}

// The face stream of one geometry record: the first level of detail, when the file has several.
bool ReadFaces(Reader& r, size_t section, size_t descriptor, Mesh& mesh, std::string* error) {
  const Records table = ReadRecords(r, descriptor, 24);
  if (table.count != 1) {
    *error = "a geometry has no face descriptor";
    return false;
  }
  const size_t at = table.Record(0);
  const size_t indices = section + r.U32(at);
  const uint32_t format = r.U32(at + 8), count = r.U32(at + 12), levels = r.U32(at + 16);
  if (format != INDEX_U16) {
    *error = "face indices are not 16-bit";
    return false;
  }
  uint32_t first = 0, end = count;
  if (levels) {
    const size_t ranges = section + r.U32(at + 20);
    first = r.U32(ranges);
    end = r.U32(ranges + 4);
  }
  if (!r.ok || first > end || end > count || (end - first) % 3 || !r.Has(indices, size_t(count) * 2)) {
    *error = "face indices past the end of the file";
    return false;
  }
  mesh.indices.resize(end - first);
  for (uint32_t i = first; i < end; ++i) {
    const uint16_t v = r.At<uint16_t>(indices + size_t(i) * 2);
    if (v >= mesh.pos.size()) {
      *error = "a face names vertex " + std::to_string(v) + " of " + std::to_string(mesh.pos.size());
      return false;
    }
    mesh.indices[i - first] = v;
  }
  return true;
}

}  // namespace

std::optional<ModelFile> ReadModelFile(std::span<const uint8_t> data, std::string* error) {
  Reader r(data);
  if (data.size() < HEADER_BYTES || std::memcmp(data.data(), MAGIC, sizeof MAGIC) != 0) {
    *error = "not a .model";
    return std::nullopt;
  }
  const Records sections = ReadRecords(r, HEADER_BYTES, 4);
  if (sections.count != SECTION_COUNT) {
    *error = "not a .model with eleven sections";
    return std::nullopt;
  }
  size_t section[SECTION_COUNT];
  for (uint32_t i = 0; i < SECTION_COUNT; ++i) section[i] = HEADER_BYTES + r.U32(sections.Record(i));

  ModelFile model;
  // Section 0: entry 0 holds one inverse bind matrix per bone, every further entry one bone group.
  const size_t boneData = section[BONE_DATA];
  const Records entries = ReadRecords(r, boneData, 4);
  std::vector<std::string> names = ReadNames(r, section[BONE_NAMES]);
  std::vector<std::pair<size_t, std::vector<int>>> groups;  // entry offset -> bones
  for (uint32_t i = 0; i < entries.count && r.ok; ++i) {
    const size_t entry = boneData + r.U32(entries.Record(i));
    const Records records = ReadRecords(r, entry, 12);
    for (uint32_t k = 0; k < records.count && r.ok; ++k) {
      const size_t record = records.Record(k);
      const size_t at = entry + r.U32(record);
      const uint32_t type = r.U32(record + 4), count = r.U32(record + 8);
      if (type == ENTRY_MATRIX) {
        if (model.bones.size() >= names.size()) {
          *error = "more bone matrices than bone names";
          return std::nullopt;
        }
        model.bones.push_back({std::move(names[model.bones.size()]), r.At<Matrix34>(at)});
      } else if (type == ENTRY_BONE_GROUP && r.Has(at, size_t(count) * 2)) {
        std::vector<int> group(count);
        for (uint32_t b = 0; b < count; ++b) group[b] = r.At<uint16_t>(at + size_t(b) * 2);
        groups.emplace_back(entry, std::move(group));
      }
    }
  }
  if (r.ok && model.bones.size() != names.size()) {
    *error = "bone names without a matrix";
    return std::nullopt;
  }
  for (const auto& [entry, group] : groups)
    for (const int bone : group)
      if (size_t(bone) >= model.bones.size()) {
        *error = "a bone group names a bone the file does not have";
        return std::nullopt;
      }

  const size_t materialNames = section[MATERIAL_NAMES];
  const Records materials = ReadRecords(r, materialNames, 4);
  model.materials = ReadNames(r, materialNames);

  const size_t geometry = section[GEOMETRY];
  const Records geometries = ReadRecords(r, geometry, 16);
  const size_t meshSection = section[MESHES];
  const Records meshes = ReadRecords(r, meshSection, 20);
  // A mesh record names the others by signed offsets from the mesh section's start.
  const auto target = [&](size_t field) { return meshSection + size_t(int64_t(r.At<int32_t>(field))); };
  for (uint32_t i = 0; i < meshes.count && r.ok; ++i) {
    const size_t record = meshes.Record(i);
    const int g = RecordAt(geometries, target(record));
    const int m = RecordAt(materials, target(record + 12));
    if (g < 0 || m < 0 || size_t(m) >= model.materials.size()) {
      *error = "a mesh names a geometry or material the file does not have";
      return std::nullopt;
    }
    Mesh mesh;
    mesh.material = m;
    const size_t groupArray = r.U32(record + 4);
    if (groupArray) {
      const Records list = ReadRecords(r, meshSection + groupArray, 4);
      if (list.count) {
        const size_t entry = target(list.Record(0));
        const auto it = std::find_if(groups.begin(), groups.end(), [&](const auto& p) { return p.first == entry; });
        if (it == groups.end()) {
          *error = "a mesh names a bone group the file does not have";
          return std::nullopt;
        }
        mesh.boneGroup = it->second;
      }
    }
    // Geometry record: u32 1, vertex set, face descriptor, 0[, extras]; offsets from the geometry section's start.
    const size_t shape = geometries.Record(uint32_t(g));
    const Records vertexSet = ReadRecords(r, geometry + r.U32(shape + 4), 4);
    if (vertexSet.count != 1) {
      *error = "a geometry has no vertex set";
      return std::nullopt;
    }
    if (!ReadVertices(r, geometry, geometry + r.U32(vertexSet.Record(0)), mesh, error)) return std::nullopt;
    if (!ReadFaces(r, geometry, geometry + r.U32(shape + 8), mesh, error)) return std::nullopt;
    model.meshes.push_back(std::move(mesh));
  }
  if (!r.ok) {
    *error = ".model data past the end of the file";
    return std::nullopt;
  }
  return model;
}

}  // namespace pes::oldmodel
