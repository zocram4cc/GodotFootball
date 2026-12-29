#include "gdext/pes_texture.hpp"

#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/classes/cubemap.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <optional>
#include <map>
#include <mutex>
#include <utility>

#include "pes/dds.hpp"
#include "pes/ftex.hpp"
#include "pes/inflate.hpp"

namespace godot {
namespace {

using enum pes::FtexFormat;

constexpr int CUBE_FACE_COUNT = 6;
constexpr int BLOCK_DIM = 4;
constexpr int BC_SMALL_BLOCK_BYTES = 8;   // DXT1, BC4
constexpr int BC_LARGE_BLOCK_BYTES = 16;  // DXT3/5, BC5, BC6H, BC7

struct FormatInfo {
  Image::Format format;
  int blockBytes;  // 0 = uncompressed
  int pixelBytes;
};

bool Lookup(int pf, FormatInfo* out) {
  switch (pf) {
    case PF_RGBA8: *out = {Image::FORMAT_RGBA8, 0, 4}; return true;
    case PF_R8: *out = {Image::FORMAT_R8, 0, 1}; return true;
    case PF_DXT1: *out = {Image::FORMAT_DXT1, BC_SMALL_BLOCK_BYTES, 0}; return true;
    case PF_DXT3: *out = {Image::FORMAT_DXT3, BC_LARGE_BLOCK_BYTES, 0}; return true;
    case PF_DXT5: *out = {Image::FORMAT_DXT5, BC_LARGE_BLOCK_BYTES, 0}; return true;
    case PF_BC4: *out = {Image::FORMAT_RGTC_R, BC_SMALL_BLOCK_BYTES, 0}; return true;
    case PF_BC5: *out = {Image::FORMAT_RGTC_RG, BC_LARGE_BLOCK_BYTES, 0}; return true;
    case PF_BC6H: *out = {Image::FORMAT_BPTC_RGBFU, BC_LARGE_BLOCK_BYTES, 0}; return true;
    case PF_BC7: *out = {Image::FORMAT_BPTC_RGBA, BC_LARGE_BLOCK_BYTES, 0}; return true;
    case PF_RGBA16F: *out = {Image::FORMAT_RGBAH, 0, 8}; return true;
    case PF_RGBA32F: *out = {Image::FORMAT_RGBAF, 0, 16}; return true;
    case PF_R10G10B10A2: case PF_R11G11B10F: *out = {Image::FORMAT_RGBAF, 0, 16}; return true;  // CPU-converted
    default: return false;
  }
}

size_t MipBytes(const FormatInfo& f, int w, int h) {
  if (f.blockBytes) return size_t((w + BLOCK_DIM - 1) / BLOCK_DIM) * ((h + BLOCK_DIM - 1) / BLOCK_DIM) * f.blockBytes;
  return size_t(w) * h * f.pixelBytes;
}

// Unsigned 11/10-bit floats (no sign; 5-bit exponent, bias 15) -> float.
float SmallFloat(uint32_t bits, int mantissaBits) {
  const uint32_t exp = bits >> mantissaBits, mant = bits & ((1u << mantissaBits) - 1);
  constexpr int EXP_BIAS = 15;
  constexpr uint32_t EXP_MAX = 31;
  if (exp == 0) return std::ldexp(float(mant), 1 - EXP_BIAS - mantissaBits);
  if (exp == EXP_MAX) return mant ? NAN : INFINITY;
  return std::ldexp(float(mant | (1u << mantissaBits)), int(exp) - EXP_BIAS - mantissaBits);
}

// R10G10B10A2_UNORM and R11G11B10_FLOAT have no Godot format: expand to RGBA32F.
std::vector<uint8_t> ExpandPacked(int pf, const std::vector<uint8_t>& src) {
  constexpr float UNORM10_MAX = 1023.0f, UNORM2_MAX = 3.0f;
  std::vector<uint8_t> out(src.size() / 4 * 16);
  for (size_t i = 0; i + 4 <= src.size(); i += 4) {
    uint32_t v;
    std::memcpy(&v, &src[i], 4);
    float px[4];
    if (pf == PF_R10G10B10A2) {
      px[0] = (v & 0x3FF) / UNORM10_MAX;
      px[1] = ((v >> 10) & 0x3FF) / UNORM10_MAX;
      px[2] = ((v >> 20) & 0x3FF) / UNORM10_MAX;
      px[3] = (v >> 30) / UNORM2_MAX;
    } else {
      px[0] = SmallFloat(v & 0x7FF, 6);
      px[1] = SmallFloat((v >> 11) & 0x7FF, 6);
      px[2] = SmallFloat(v >> 22, 5);
      px[3] = 1.0f;
    }
    std::memcpy(&out[i * 4], px, sizeof px);
  }
  return out;
}

}  // namespace

// One Godot image per ftex image (2D: one; cube: 6 faces; array: one per slice).
std::vector<Ref<Image>> LoadPesImages(const pes::PesVfs& vfs, const std::string& path, std::string* error,
                                      PesTextureKind* kind) {
  auto bytes = vfs.Read(path, error);
  if (!bytes) return {};
  if (path.ends_with(".png")) {  // PES's own crests
    PackedByteArray data;
    data.resize(int64_t(bytes->size()));
    std::memcpy(data.ptrw(), bytes->data(), bytes->size());
    Ref<Image> png;
    png.instantiate();
    if (png->load_png_from_buffer(data) != OK) { *error = "not a PNG: " + path; return {}; }
    png->generate_mipmaps();
    if (kind) *kind = PesTextureKind::Flat;
    return {png};
  }
  // The older versions' files and mods are WESYS-packed or plain .dds.
  if (pes::IsWesys(*bytes) && !(bytes = pes::UnwrapWesys(*bytes, path.c_str(), error))) return {};
  auto ftex = pes::IsDds(*bytes) ? pes::ParseDds(*bytes, error) : pes::ParseFtex(*bytes, error);
  if (!ftex) return {};
  FormatInfo f;
  if (!Lookup(ftex->pixelFormat, &f)) { *error = "unhandled ftex pixel format " + std::to_string(ftex->pixelFormat); return {}; }
  if (kind) *kind = ftex->cube ? PesTextureKind::Cube : ftex->layers > 1 ? PesTextureKind::Array : PesTextureKind::Flat;
  const int images = ftex->cube ? CUBE_FACE_COUNT : ftex->layers;

  // Godot wants a full chain down to 1x1 or none at all; layered textures share
  // one chain length across layers.
  const int fullChain = int(std::floor(std::log2(std::max(ftex->width, ftex->height)))) + 1;
  // PES often stores the chain down to ~4 texels only (shirts_normal: 10 of 12
  // levels). Missing tail levels are completed below; without mipmaps the
  // normal arrays alias into moire.
  int mips = ftex->mipCount > 1 ? fullChain : 1;
  std::vector<std::vector<uint8_t>> data(images);
  for (int i = 0; i < images; ++i) {
    std::vector<uint8_t> lastLevel;  // the previous level, decoded
    for (int m = 0, w = ftex->width, h = ftex->height; m < mips; ++m, w = std::max(1, w / 2), h = std::max(1, h / 2)) {
      if (m >= ftex->mipCount) {
        // Below the stored chain: repeat the start of the last level as decoded.
        // For block formats these levels are one block each, sampled only at a
        // few pixels' size. ponytail: not a true box filter.
        const size_t n = MipBytes(f, w, h);
        for (size_t k = 0; k < n; ++k) data[i].push_back(lastLevel[k % lastLevel.size()]);
        continue;
      }
      std::vector<uint8_t> mip = ftex->mips[size_t(i) * ftex->mipCount + m];
      if (ftex->pixelFormat == PF_R10G10B10A2 || ftex->pixelFormat == PF_R11G11B10F) mip = ExpandPacked(ftex->pixelFormat, mip);
      if (mip.size() != MipBytes(f, w, h)) {
        if (m == 0) { *error = "ftex mip 0 size mismatch: " + path; return {}; }
        mips = 1;  // inconsistent chain: keep mip 0 only, for every layer
        for (auto& d : data) d.resize(std::min(d.size(), MipBytes(f, ftex->width, ftex->height)));
        break;
      }
      if (ftex->pixelFormat == PF_RGBA8)
        for (size_t k = 0; k + 3 < mip.size(); k += 4) std::swap(mip[k], mip[k + 2]);  // stored BGRA
      data[i].insert(data[i].end(), mip.begin(), mip.end());
      lastLevel = std::move(mip);
    }
  }
  std::vector<Ref<Image>> out;
  for (auto& d : data) {
    d.resize(mips > 1 ? d.size() : MipBytes(f, ftex->width, ftex->height));
    PackedByteArray pba;
    pba.resize(int64_t(d.size()));
    std::memcpy(pba.ptrw(), d.data(), d.size());
    Ref<Image> img = Image::create_from_data(ftex->width, ftex->height, mips > 1, f.format, pba);
    if (img.is_null() || img->is_empty()) { *error = "Godot rejected image data: " + path; return {}; }
    out.push_back(img);
  }
  return out;
}

Ref<Image> LoadPesImage(const pes::PesVfs& vfs, const std::string& path, std::string* error) {
  PesTextureKind kind;
  auto images = LoadPesImages(vfs, path, error, &kind);
  if (images.empty()) return {};
  if (kind != PesTextureKind::Flat) { *error = "layered texture, not a 2D image: " + path; return {}; }
  return images[0];
}

namespace {

struct Held {
  ObjectID texture;
  int minAlpha = 0, maxAlpha = 0;
};
std::map<std::pair<const pes::PesVfs*, std::string>, Held> g_textures, g_pictures;

template <class T>
Ref<T> StillHeld(const Held& held) {
  return Ref<T>(Object::cast_to<T>(ObjectDB::get_instance(held.texture)));
}

Ref<Image> Pixels(const Ref<Image>& image) {
  Ref<Image> rgba = Image::create_from_data(image->get_width(), image->get_height(), image->has_mipmaps(), image->get_format(), image->get_data());
  rgba->clear_mipmaps();
  rgba->decompress();
  rgba->convert(Image::FORMAT_RGBA8);
  return rgba;
}

Ref<Texture> MakeTexture(const pes::PesVfs& vfs, const std::string& path, std::string* error);

}  // namespace

static std::mutex g_holding;  // the tables of held textures: scene objects are built in a thread of their own

Ref<Texture> LoadPesTexture(const pes::PesVfs& vfs, const std::string& path, std::string* error) {
  std::unique_lock<std::mutex> lock(g_holding);
  Held& held = g_textures[{&vfs, path}];
  Ref<Texture> texture = StillHeld<Texture>(held);
  if (texture.is_valid()) return texture;
  lock.unlock();  // two threads may read one file twice; neither waits for the other's
  texture = MakeTexture(vfs, path, error);
  lock.lock();
  if (texture.is_valid()) held.texture = ObjectID(texture->get_instance_id());
  return texture;
}

Ref<Image> LoadPesPixels(const pes::PesVfs& vfs, const std::string& path, std::string* error) {
  const Ref<Image> image = LoadPesImage(vfs, path, error);
  return image.is_null() || image->is_empty() ? Ref<Image>() : Pixels(image);
}

PesPicture LoadPesPicture(const pes::PesVfs& vfs, const std::string& path, std::string* error) {
  constexpr int kAlpha = 3, kChannels = 4;
  const std::lock_guard<std::mutex> lock(g_holding);
  Held& held = g_pictures[{&vfs, path}];
  if (const Ref<ImageTexture> texture = StillHeld<ImageTexture>(held); texture.is_valid()) return {texture, held.minAlpha, held.maxAlpha};
  const bool known = held.texture.is_valid();  // the file does not change: its alpha is looked at once
  const Ref<Image> image = LoadPesImage(vfs, path, error);
  if (image.is_null() || image->is_empty()) return {};
  PesPicture picture;
  picture.gpu = ImageTexture::create_from_image(image);
  picture.gpu->set_name(String::utf8(path.c_str()));
  if (!known) {
    const PackedByteArray pixels = Pixels(image)->get_data();
    held.minAlpha = 255, held.maxAlpha = 0;
    const uint8_t* const p = pixels.ptr();
    const int64_t bytes = pixels.size();  // a call into Godot: not once a pixel
    for (int64_t i = kAlpha; i < bytes; i += kChannels) held.minAlpha = std::min<int>(held.minAlpha, p[i]), held.maxAlpha = std::max<int>(held.maxAlpha, p[i]);
  }
  held.texture = ObjectID(picture.gpu->get_instance_id());
  picture.minAlpha = held.minAlpha, picture.maxAlpha = held.maxAlpha;
  return picture;
}

namespace {

Ref<Texture> MakeTexture(const pes::PesVfs& vfs, const std::string& path, std::string* error) {
  PesTextureKind kind;
  auto images = LoadPesImages(vfs, path, error, &kind);
  if (images.empty()) return {};
  if (kind == PesTextureKind::Flat) {
    Ref<ImageTexture> t = ImageTexture::create_from_image(images[0]);
    return t;
  }
  TypedArray<Image> layers;
  for (auto& img : images) layers.push_back(img);
  if (kind == PesTextureKind::Cube) {
    Ref<Cubemap> cube;
    cube.instantiate();
    if (cube->create_from_images(layers) != OK) { *error = "Godot rejected cube faces: " + path; return {}; }
    return cube;
  }
  Ref<Texture2DArray> array;
  array.instantiate();
  if (array->create_from_images(layers) != OK) { *error = "Godot rejected array slices: " + path; return {}; }
  return array;
}

}  // namespace

namespace {

// 256 presets of two float4 (docs/re/pes-re-shaders.md 2.2): A.x is F0, B the specular tint and the wrap weight.
struct Preset {
  float f0;
  Vector4 tint;
};

std::optional<Preset> ReadPreset(const pes::PesVfs& vfs, int index) {
  constexpr const char* TABLE = "Fox/Asset/#Win/material_params.fmtt";
  constexpr size_t PRESETS = 256, PRESET_FLOATS = 8;
  std::string err;
  const auto blob = vfs.Read(TABLE, &err);
  if (!blob || blob->size() < PRESETS * PRESET_FLOATS * sizeof(float) || index < 0 || index >= int(PRESETS)) {
    UtilityFunctions::push_warning("PES material preset ", index, " unreadable: ", String(err.c_str()));
    return std::nullopt;
  }
  float p[PRESET_FLOATS];
  std::memcpy(p, blob->data() + index * sizeof p, sizeof p);
  return Preset{p[0], Vector4(p[4], p[5], p[6], p[7])};
}

}  // namespace

void SetMaterialPreset(const pes::PesVfs& vfs, ShaderMaterial* material, int index) {
  if (const auto preset = ReadPreset(vfs, index)) {
    material->set_shader_parameter("preset_f0", preset->f0);
    material->set_shader_parameter("preset_tint", preset->tint);
  }
}

void SetMaterialPresets(const pes::PesVfs& vfs, ShaderMaterial* material, const pes::FmdlMaterial& fm) {
  constexpr int SLOTS = 4;  // pes_light.gdshaderinc's preset_f0s
  int index[SLOTS] = {-1, -1, -1, -1};
  for (const auto& [name, v] : fm.params)
    for (int slot = 0; slot < SLOTS; ++slot)
      if (name == "MatParamIndex_" + std::to_string(slot)) index[slot] = int(v.x);
  if (index[0] < 0) return;
  SetMaterialPreset(vfs, material, index[0]);
  if (index[1] < 0) return;
  PackedFloat32Array f0s;
  PackedVector4Array tints;
  Preset last{};
  for (int slot = 0; slot < SLOTS; ++slot) {
    // _3MT names three: its map's upper half is the third (fox3ddf_blin_3mt.ps).
    if (index[slot] >= 0)
      if (const auto preset = ReadPreset(vfs, index[slot])) last = *preset;
    f0s.push_back(last.f0);
    tints.push_back(last.tint);
  }
  material->set_shader_parameter("preset_f0s", f0s);
  material->set_shader_parameter("preset_tints", tints);
}

namespace {

std::mutex g_shaders;  // never held while the renderer is asked: the main thread may want it, which is who answers
std::map<uint64_t, std::vector<std::string>> g_uniforms;  // of each shader, by its instance

std::vector<std::string> Uniforms(const Ref<Shader>& shader) {
  {
    const std::lock_guard<std::mutex> lock(g_shaders);
    if (const auto known = g_uniforms.find(shader->get_instance_id()); known != g_uniforms.end()) return known->second;
  }
  std::vector<std::string> names;
  const Array uniforms = shader->get_shader_uniform_list();
  for (int i = 0; i < uniforms.size(); ++i) names.push_back(String(Dictionary(uniforms[i])["name"]).utf8().get_data());
  const std::lock_guard<std::mutex> lock(g_shaders);
  return g_uniforms[shader->get_instance_id()] = names;
}

}  // namespace

void KnowShader(const Ref<Shader>& shader) {
  if (shader.is_valid()) Uniforms(shader);
}

Ref<ShaderMaterial> CopyMaterial(const Ref<ShaderMaterial>& of) {
  Ref<ShaderMaterial> copy;
  copy.instantiate();
  copy->set_name(of->get_name());
  copy->set_render_priority(of->get_render_priority());
  copy->set_next_pass(of->get_next_pass());
  copy->set_shader(of->get_shader());
  if (of->get_shader().is_null()) return copy;
  for (const std::string& name : Uniforms(of->get_shader())) {
    const StringName parameter(name.c_str());
    if (const Variant value = of->get_shader_parameter(parameter); value.get_type() != Variant::NIL) copy->set_shader_parameter(parameter, value);
  }
  return copy;
}

}  // namespace godot
