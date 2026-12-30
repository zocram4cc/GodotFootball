#pragma once

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture.hpp>
#include <string>
#include <vector>

#include "pes/fmdl.hpp"
#include "pes/vfs.hpp"

namespace godot {

enum class PesTextureKind { Flat, Cube, Array };

// Decodes a PES .ftex into one Godot Image per ftex image (GPU block formats
// kept compressed): 2D one, cube 6 faces, array one per slice.
std::vector<Ref<Image>> LoadPesImages(const pes::PesVfs& vfs, const std::string& path, std::string* error,
                                      PesTextureKind* kind);
// A 2D ftex as one Image; null with a reason for layered textures or failures.
Ref<Image> LoadPesImage(const pes::PesVfs& vfs, const std::string& path, std::string* error);
// The matching Godot texture: ImageTexture, Cubemap or Texture2DArray. As long as somebody holds it, everybody who asks for the path gets the same one:
// eleven men wear one kit. Nobody may change it.
Ref<Texture> LoadPesTexture(const pes::PesVfs& vfs, const std::string& path, std::string* error);
// The same for a 2D one, with what its alpha holds (0 to 255).
struct PesPicture {
  Ref<ImageTexture> gpu;  // null with a reason
  int minAlpha = 0, maxAlpha = 0;
};
PesPicture LoadPesPicture(const pes::PesVfs& vfs, const std::string& path, std::string* error);
// A 2D ftex unpacked to RGBA8, its first level alone.
Ref<Image> LoadPesPixels(const pes::PesVfs& vfs, const std::string& path, std::string* error);

// Gives a material drawn with pes_light.gdshaderinc its row of PES's preset table (MatParamIndex_0).
void SetMaterialPreset(const pes::PesVfs& vfs, ShaderMaterial* material, int index);
// The same from the fmdl's own parameters, and for the _4MT and _3MT techniques the rows their MatParamMap picks between.
void SetMaterialPresets(const pes::PesVfs& vfs, ShaderMaterial* material, const pes::FmdlMaterial& fm);


// Reads once which parameters a shader has. The renderer answers that to a thread only once a picture, so this is done on the main
// thread for every shader before a thread copies materials.
void KnowShader(const Ref<Shader>& shader);
// Material.duplicate(), without asking the renderer for a shader KnowShader has read.
Ref<ShaderMaterial> CopyMaterial(const Ref<ShaderMaterial>& of);

}  // namespace godot
