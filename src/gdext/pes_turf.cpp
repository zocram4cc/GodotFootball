#include "gdext/pes_turf.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/multi_mesh.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/plane.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <map>
#include <random>
#include <set>

#include "gdext/pes_texture.hpp"
#include "pes/fmdl.hpp"
#include "pes/turf.hpp"

namespace godot {
namespace {

constexpr const char* TILE_MODEL = "Asset/model/bg/common/turf3d/#Win/turf3dtexlodu4.fmdl";
constexpr const char* FIN_TEXTURE = "Asset/model/bg/common/turf3d/sourceimages/#windx11/grassfin_bsm_alp.ftex";
constexpr const char* TURF_SHADER = "res://shaders/pes_turf3d.gdshader";
constexpr const char* PITCH_SHADER = "res://shaders/pes_pitch.gdshader";
constexpr const char* DECAL_SHADER = "res://shaders/pes_pitch_paint.gdshader";
constexpr const char* PAINT_MATERIAL = "pitch_scratch";  // the decal with a pitch's painted marks
constexpr float PAINT_UV_TOLERANCE = 1e-3f;
constexpr const char* PITCH_ROLES[] = {"Base_Tex_SRGB", "NormalMap_Tex_NRM", "Base_Tex_2_SRGB", "SlopeTable_Tex_LIN",
                                       "Grain_Tex_LIN"};
constexpr int INSTANCE_FLOATS = 12;            // a 3x4 transform
constexpr float TILE_REACH_M = 0.45f;          // the fin tile's corner (0.319, 0.288) from its centre
constexpr int GRID_X = 281, GRID_Z = 159;      // 0x141A34860: slots of the turn table over the turf
constexpr int GRID_MID_X = 140, GRID_MID_Z = 79;

struct Surface {
  Ref<Mesh> mesh;
  int index = 0;
  Ref<ShaderMaterial> material;
};

// The first surface drawn with this shader (and this material name, when given).
Surface FindSurface(Node* node, const String& shader, const String& name = String()) {
  if (auto* mi = Object::cast_to<MeshInstance3D>(node); mi && mi->get_mesh().is_valid()) {
    for (int s = 0; s < mi->get_mesh()->get_surface_count(); ++s) {
      Ref<ShaderMaterial> m = mi->get_mesh()->surface_get_material(s);
      if (m.is_valid() && m->get_shader().is_valid() && m->get_shader()->get_path() == shader &&
          (name.is_empty() || m->get_name() == name))
        return {mi->get_mesh(), s, m};
    }
  }
  for (int i = 0; i < node->get_child_count(); ++i)
    if (Surface s = FindSurface(node->get_child(i), shader, name); s.material.is_valid()) return s;
  return {};
}

// A flat decal's texture coordinate as a function of the ground: u = x * r.x + r.y, v = z * r.z + r.w. Nothing when
// the mesh is not laid out that way.
std::optional<Vector4> GroundToUv(const Surface& decal) {
  const Array arrays = decal.mesh->surface_get_arrays(decal.index);
  const PackedVector3Array pos = arrays[Mesh::ARRAY_VERTEX];
  const PackedVector2Array uv = arrays[Mesh::ARRAY_TEX_UV];
  if (pos.is_empty() || uv.size() != pos.size()) return std::nullopt;
  int x0 = 0, x1 = 0, z0 = 0, z1 = 0;
  for (int i = 0; i < pos.size(); ++i) {
    if (pos[i].x < pos[x0].x) x0 = i;
    if (pos[i].x > pos[x1].x) x1 = i;
    if (pos[i].z < pos[z0].z) z0 = i;
    if (pos[i].z > pos[z1].z) z1 = i;
  }
  if (pos[x0].x == pos[x1].x || pos[z0].z == pos[z1].z) return std::nullopt;
  const float su = (uv[x1].x - uv[x0].x) / (pos[x1].x - pos[x0].x), sv = (uv[z1].y - uv[z0].y) / (pos[z1].z - pos[z0].z);
  const Vector4 r(su, uv[x0].x - pos[x0].x * su, sv, uv[z0].y - pos[z0].z * sv);
  for (int i = 0; i < pos.size(); ++i)
    if (std::fabs(pos[i].x * r.x + r.y - uv[i].x) > PAINT_UV_TOLERANCE ||
        std::fabs(pos[i].z * r.z + r.w - uv[i].y) > PAINT_UV_TOLERANCE)
      return std::nullopt;
  return r;
}

float SnapToTile(float v) { return std::floor(2.0f * v + pes::TURF_TILE_M) * pes::TURF_TILE_M; }  // 0x141A3725A

pes::Vec3 ToPes(const Vector3& v) { return {float(v.x), float(v.y), float(v.z)}; }

}  // namespace

Error PesTurf::build(const Ref<PesLibrary>& library, Node* stadium) {
  if (library.is_null() || stadium == nullptr) return ERR_INVALID_PARAMETER;
  const Ref<ShaderMaterial> pitch = FindSurface(stadium, PITCH_SHADER).material;
  if (pitch.is_null()) return ERR_DOES_NOT_EXIST;
  std::string err;
  const auto blob = library->vfs().Read(TILE_MODEL, &err);
  const auto tile = blob ? pes::ParseFmdl(*blob, &err) : std::nullopt;
  const Ref<Texture> fin = LoadPesTexture(library->vfs(), FIN_TEXTURE, &err);
  if (!tile || fin.is_null()) {
    UtilityFunctions::push_error("PES grass unreadable: ", String(err.c_str()));
    return ERR_FILE_CANT_READ;
  }

  // The turf material is bound to all three meshes of the tile (0x141A37430 walks them).
  PackedVector3Array pos;
  PackedVector2Array uv;
  PackedInt32Array idx;
  // The shader draws both sides of a blade, and the model has each blade once for either side: one is enough. Corners alike become one.
  std::map<std::array<float, 5>, int> corner_of;
  std::set<std::array<int, 3>> blades;
  for (const auto& m : tile->meshes) {
    const auto corner = [&](uint32_t i) {
      const pes::Vec3& p = m.pos[i];
      const pes::Vec2& t = m.uv0[i];
      const auto [at, is_new] = corner_of.try_emplace({p.x, p.y, p.z, t.x, t.y}, int(pos.size()));
      if (is_new) pos.push_back(Vector3(p.x, p.y, p.z)), uv.push_back(Vector2(t.x, t.y));
      return at->second;
    };
    for (size_t i = 0; i + 2 < m.indices.size(); i += 3) {
      const std::array<int, 3> at = {corner(m.indices[i]), corner(m.indices[i + 1]), corner(m.indices[i + 2])};
      std::array<int, 3> blade = at;
      std::ranges::sort(blade);
      if (blades.insert(blade).second) for (const int c : at) idx.push_back(c);
    }
  }
  Array arrays;
  arrays.resize(Mesh::ARRAY_MAX);
  arrays[Mesh::ARRAY_VERTEX] = pos;
  arrays[Mesh::ARRAY_TEX_UV] = uv;
  arrays[Mesh::ARRAY_INDEX] = idx;
  Ref<ArrayMesh> mesh;
  mesh.instantiate();
  mesh->add_surface_from_arrays(Mesh::PRIMITIVE_TRIANGLES, arrays);

  Ref<ShaderMaterial> mat;
  mat.instantiate();
  mat->set_shader(ResourceLoader::get_singleton()->load(TURF_SHADER));
  for (const char* role : PITCH_ROLES) mat->set_shader_parameter(role, pitch->get_shader_parameter(role));
  mat->set_shader_parameter("Grass_DiffuseMap_Tex_SRGB", fin);
  if (const Surface paint = FindSurface(stadium, DECAL_SHADER, PAINT_MATERIAL); paint.material.is_valid()) {
    if (const auto toUv = GroundToUv(paint)) {
      mat->set_shader_parameter("paint", paint.material->get_shader_parameter("Base_Tex_SRGB"));
      mat->set_shader_parameter("paint_surface", paint.material->get_shader_parameter("SpecularMap_Tex_LIN"));
      mat->set_shader_parameter("paint_uv", *toUv);
    } else {
      UtilityFunctions::push_warning("PES pitch paint is not laid flat over the ground: the grass stays unpainted");
    }
  }
  mesh->surface_set_material(0, mat);

  Ref<MultiMesh> mm;
  mm.instantiate();
  mm->set_transform_format(MultiMesh::TRANSFORM_3D);
  mm->set_mesh(mesh);
  mm->set_instance_count(pes::TURF_TILES * pes::TURF_TILES);
  mm->set_visible_instance_count(0);
  set_multimesh(mm);
  set_cast_shadows_setting(SHADOW_CASTING_SETTING_OFF);
  set_custom_aabb(AABB(Vector3(-pes::TURF_LENGTH_M, -1, -pes::TURF_WIDTH_M) * 0.5f,
                       Vector3(pes::TURF_LENGTH_M, 2, pes::TURF_WIDTH_M)));
  buffer_.resize(pes::TURF_TILES * pes::TURF_TILES * INSTANCE_FLOATS);
  // PES fills the turns from its running random generator (0x141A34909), so no particular pattern is its own.
  std::minstd_rand rng;
  turns_.resize(GRID_X * GRID_Z);
  for (auto& t : turns_) t = uint8_t(rng() >> 8 & 3);
  return OK;
}

void PesTurf::update(Camera3D* camera, const Vector3& ball) {
  Ref<MultiMesh> mm = get_multimesh();
  if (mm.is_null() || camera == nullptr) return;
  const Transform3D view = camera->get_global_transform();
  const float tanHalf = std::tan(Math::deg_to_rad(float(camera->get_fov())) * 0.5f);
  const auto focus = pes::TurfFocus(ToPes(view.origin), ToPes(-view.basis.get_column(2)), ToPes(view.basis.get_column(1)), tanHalf);
  const Vector3 step = (ball - lastBall_).limit_length(pes::TURF_BALL_STEP_M);
  Ref<ShaderMaterial> mat = mm->get_mesh()->surface_get_material(0);
  mat->set_shader_parameter("ball_from", lastBall_);
  mat->set_shader_parameter("ball_to", lastBall_ + step);
  lastBall_ = ball;
  set_visible(focus.has_value());
  if (!focus) return;
  mat->set_shader_parameter("focus", Vector2(focus->x, focus->z));

  // [DEVIATION] PES drops the tiles in front of a nearly unseen disc (0x141A376AC); the camera's planes do that here.
  const TypedArray<Plane> planes = camera->get_frustum();
  Plane sides[6];
  const int sideCount = std::min<int>(6, planes.size());
  for (int i = 0; i < sideCount; ++i) sides[i] = planes[i];
  const float cx = SnapToTile(focus->x), cz = SnapToTile(focus->z);
  float* out = buffer_.ptrw();
  int n = 0;
  for (int j = 0; j < pes::TURF_TILES; ++j) {
    for (int i = 0; i < pes::TURF_TILES; ++i) {
      const float dx = (i - pes::TURF_TILES / 2) * pes::TURF_TILE_M, dz = (j - pes::TURF_TILES / 2) * pes::TURF_TILE_M;
      if (dx * dx + dz * dz >= pes::TURF_RADIUS_SQ_M2) continue;
      const float x = cx + dx, z = cz + dz;
      if (std::fabs(x) >= (pes::TURF_LENGTH_M + pes::TURF_TILE_M) * 0.5f ||  // 0x141A37705
          std::fabs(z) >= (pes::TURF_WIDTH_M + pes::TURF_TILE_M) * 0.5f)
        continue;
      const Vector3 at(x, 0, z);
      if (std::any_of(sides, sides + sideCount, [&](const Plane& p) { return p.distance_to(at) > TILE_REACH_M; })) continue;
      const int slot = std::clamp(int(std::lround(z / pes::TURF_TILE_M)) + GRID_MID_Z, 0, GRID_Z - 1) * GRID_X +
                       std::clamp(int(std::lround(x / pes::TURF_TILE_M)) + GRID_MID_X, 0, GRID_X - 1);
      constexpr float COS[4] = {1, 0, -1, 0}, SIN[4] = {0, 1, 0, -1};
      const float c = COS[turns_[slot]], s = SIN[turns_[slot]];
      const float row[INSTANCE_FLOATS] = {c, 0, s, x, 0, 1, 0, 0, -s, 0, c, z};
      std::copy(row, row + INSTANCE_FLOATS, out + n++ * INSTANCE_FLOATS);
    }
  }
  mm->set_buffer(buffer_);
  mm->set_visible_instance_count(n);
}

void PesTurf::_bind_methods() {
  ClassDB::bind_method(D_METHOD("build", "library", "stadium"), &PesTurf::build);
  ClassDB::bind_method(D_METHOD("update", "camera", "ball"), &PesTurf::update);
}

}  // namespace godot
