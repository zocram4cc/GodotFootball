#pragma once

#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>
#include <vector>

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <memory>

#include "gdext/pes_library.hpp"

namespace godot {

// One of PES's films with transparency (.usm, MPEG-1), picture by picture in a texture. A thread decodes some pictures ahead of the one shown: one takes
// 10 ms and more at full size.
class PesMovie : public RefCounted {
  GDCLASS(PesMovie, RefCounted)

 public:
  PesMovie();
  ~PesMovie() override;
  Error open(const Ref<PesLibrary>& library, const String& path);
  // Back to the start, whose pictures are then decoded in advance: call it when the film has been shown, not only before it is.
  void rewind();
  // Shows picture `index` (from 0), and waits for it if it must. False once the film is over.
  bool show(int index);
  Ref<ImageTexture> texture() const { return texture_; }

 protected:
  static void _bind_methods();

 private:
  struct Decoder;
  void Decode();
  std::unique_ptr<Decoder> decoder_;
  Ref<ImageTexture> texture_;
  int shown_ = -1;
  std::thread worker_;
  std::mutex lock_;  // of all below
  std::condition_variable changed_;
  std::deque<std::pair<int, Ref<Image>>> ahead_;
  bool restart_ = false, over_ = false, ends_ = false;
};

// The film a hoarding shows, over and over, on the material it is given (pes_board_film.gdshader). The pictures are decoded beside the game, three grey ones
// as the film holds them (brightness and two colours); one that comes late is left out, and so is one nobody sees.
class PesBoardFilm : public Node {
  GDCLASS(PesBoardFilm, Node)

 public:
  PesBoardFilm() = default;
  ~PesBoardFilm() override;
  Error open(const Ref<PesLibrary>& library, const String& path);
  void show_on(MeshInstance3D* mesh);
  void _process(double delta) override;

 protected:
  static void _bind_methods() {}

 private:
  static constexpr int kPlanes = 3;
  void Decode(std::vector<uint8_t> stream);
  bool Seen() const;
  Ref<ImageTexture> textures_[kPlanes];
  std::vector<std::pair<uint64_t, PackedVector3Array>> shown_on_;  // the meshes, each with its triangles' corners
  double seconds_ = 0;
  std::thread worker_;
  std::mutex lock_;  // of all below
  std::condition_variable asked_;
  int64_t wanted_ = 0, ready_ = -1;  // pictures counted from the start, on through every round
  double rate_ = 0;
  Ref<Image> planes_[kPlanes];
  bool fresh_ = false, ends_ = false;
};

}  // namespace godot
