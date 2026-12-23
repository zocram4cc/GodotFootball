#pragma once

#include <godot_cpp/classes/image_texture.hpp>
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

}  // namespace godot
