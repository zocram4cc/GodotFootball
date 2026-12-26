#pragma once

#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <memory>

#include "gdext/pes_library.hpp"

namespace godot {

// One of PES's films with transparency (.usm, MPEG-1), decoded picture by picture into a texture.
class PesMovie : public RefCounted {
  GDCLASS(PesMovie, RefCounted)

 public:
  PesMovie();
  ~PesMovie() override;
  Error open(const Ref<PesLibrary>& library, const String& path);
  void rewind();
  // Decodes up to picture `index` (from 0). False once the film is over.
  bool show(int index);
  Ref<ImageTexture> texture() const { return texture_; }

 protected:
  static void _bind_methods();

 private:
  struct Decoder;
  std::unique_ptr<Decoder> decoder_;
  Ref<ImageTexture> texture_;
};

// The film a hoarding shows, over and over, on the material it is given (pes_board_film.gdshader). The pictures are decoded beside the game, three grey ones
// as the film holds them (brightness and two colours); one that comes late is left out.
class PesBoardFilm : public Node {
  GDCLASS(PesBoardFilm, Node)

 public:
  PesBoardFilm() = default;
  ~PesBoardFilm() override;
  Error open(const Ref<PesLibrary>& library, const String& path);
  void show_on(const Ref<ShaderMaterial>& material);
  void _process(double delta) override;

 protected:
  static void _bind_methods() {}

 private:
  static constexpr int kPlanes = 3;
  struct Plane { int width = 0, height = 0; std::vector<uint8_t> pixels; };
  void Decode(std::vector<uint8_t> stream);
  Ref<ImageTexture> textures_[kPlanes];
  double seconds_ = 0;
  std::thread worker_;
  std::mutex lock_;  // of all below
  std::condition_variable asked_;
  int64_t wanted_ = 0, ready_ = -1;  // pictures counted from the start, on through every round
  double rate_ = 0;
  Plane planes_[kPlanes];
  bool fresh_ = false, ends_ = false;
};

}  // namespace godot
