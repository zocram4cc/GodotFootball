#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "pes/types.hpp"

namespace pes {

struct FmdlBone {
  std::string name;
  int parent = -1;
  Vec3 localPos, worldPos;  // render (skin) bind, Fox space
};

struct FmdlTexture {
  std::string directory, filename;  // as stored
};

struct FmdlMaterial {
  std::string name, technique, shader;
  std::vector<std::pair<std::string, int>> textures;  // role -> texture index
  std::vector<std::pair<std::string, Vec4>> params;
};

struct FmdlMesh {
  int materialIndex = -1;
  // The first two bytes of the mesh's record. Their meaning is read off 38,000 meshes of the install
  // (docs/ports/pes-port-Lighting.md); bits without a name here are not used.
  static constexpr uint8_t BLENDED = 0x10, TWO_SIDED = 0x20, ALPHA_TESTED = 0x80;  // alphaFlags
  static constexpr uint8_t BLEND_MODE = 0x0F;  // of a blended mesh: 0 over what lies behind; 1 added to it (INF: only glows, lamps and signs use it)
  // shadowFlags. OWN_PASS: PluginDeferredGeometry{Opaque,Masked,Decal} and PluginAlphaModel leave the mesh out (mask 0x600 of the two bytes), so PES
  // draws it elsewhere, OPEN where. On stadium 29's strips of seats, the one it is seen on, the crowd shows before the seats it sits behind.
  static constexpr uint8_t CASTS_NO_SHADOW = 0x01, OWN_PASS = 0x02;
  // With ALPHA_TESTED: against one fixed alpha instead of a pattern of 8 x 8 pixels (0x141736D50: bits 7 and 14 of the flags; the stadiums' railings).
  static constexpr uint8_t FIXED_TEST = 0x40;
  uint8_t alphaFlags = 0, shadowFlags = 0;  // the render state PES makes of the alpha flags: 0x141736D50
  static constexpr bool Adds(uint8_t flags) { return (flags & BLENDED) && (flags & BLEND_MODE) == 1; }
  bool Adds() const { return Adds(alphaFlags); }
  bool TestsAlpha() const { return alphaFlags & ALPHA_TESTED; }
  bool TestsFixedAlpha() const { return TestsAlpha() && (shadowFlags & FIXED_TEST); }
  bool CastsShadow() const { return !(shadowFlags & CASTS_NO_SHADOW); }
  bool BehindCrowd() const { return (shadowFlags & OWN_PASS) && (alphaFlags & ALPHA_TESTED); }
  std::vector<int> boneGroup;  // local joint index -> fmdl bone index
  std::vector<Vec3> pos, nrm;
  std::vector<Vec4> tan;
  std::vector<Vec2> uv0, uv1;  // uv1: uniform wrinkle/weave space
  std::vector<Vec2> uv2;       // the third set: the puddle decal's mask
  std::vector<std::array<uint16_t, 4>> joints;  // indices into boneGroup
  std::vector<Vec4> weights;
  std::vector<uint32_t> indices;  // LOD 0 only
};

struct Fmdl {
  std::vector<FmdlBone> bones;
  std::vector<FmdlTexture> textures;
  std::vector<FmdlMaterial> materials;
  std::vector<FmdlMesh> meshes;
};

// Fox model, version 2.03 ("FMDL"). Layout knowledge from FMDL-Studio-v2 (MIT).
std::optional<Fmdl> ParseFmdl(std::span<const uint8_t> blob, std::string* error);

}  // namespace pes
