#include "gdext/pes_movie.hpp"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cstdlib>
#include <cstring>
#include <string_view>

#include "pes/usm.hpp"

#define PL_MPEG_IMPLEMENTATION
#include "pl_mpeg/pl_mpeg.h"

namespace godot {
namespace {
constexpr int kRgba = 4;
struct Close {
  void operator()(plm_video_t* v) const { plm_video_destroy(v); }
};
using Video = std::unique_ptr<plm_video_t, Close>;
// PES's films come from TMPGEnc, which marks its MPEG-1 with an intra DC of 11 bits in the user data; FFmpeg reads the mark the same way.
constexpr std::string_view kFineDcMark("\0TMPGEXS\0", 9);
constexpr int kFineDcBits = 3;

Video Open(const std::vector<uint8_t>& stream) {
  uint8_t* copy = static_cast<uint8_t*>(std::malloc(stream.size()));  // the decoder moves what it has not read yet, and frees it
  std::memcpy(copy, stream.data(), stream.size());
  Video video(plm_video_create_with_buffer(plm_buffer_create_with_memory(copy, stream.size(), true), true));
  const std::string_view text(reinterpret_cast<const char*>(stream.data()), stream.size());
  if (text.find(kFineDcMark) != text.npos) video->dc_extra_bits = kFineDcBits;
  return video;
}
}  // namespace

struct PesMovie::Decoder {
  pes::UsmVideo film;
  Video picture, alpha;
  std::vector<uint8_t> transparency;
  int next = 0;
  void Rewind() {
    picture = Open(film.picture);
    alpha = film.alpha.empty() ? nullptr : Open(film.alpha);
    next = 0;
  }
};

PesMovie::PesMovie() = default;
PesMovie::~PesMovie() = default;

void PesMovie::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "library", "path"), &PesMovie::open);
  ClassDB::bind_method(D_METHOD("rewind"), &PesMovie::rewind);
  ClassDB::bind_method(D_METHOD("show", "index"), &PesMovie::show);
  ClassDB::bind_method(D_METHOD("texture"), &PesMovie::texture);
}

Error PesMovie::open(const Ref<PesLibrary>& library, const String& path) {
  std::string error;
  const auto bytes = library->vfs().Read(FromGd(path), &error);
  auto film = bytes ? pes::ParseUsm(*bytes, &error) : std::nullopt;
  if (!film) {
    UtilityFunctions::push_error("PesMovie: ", path, ": ", error.c_str());
    return ERR_FILE_CANT_READ;
  }
  decoder_ = std::make_unique<Decoder>();
  decoder_->film = std::move(*film);
  texture_.instantiate();
  rewind();
  return OK;
}

void PesMovie::rewind() {
  if (decoder_) decoder_->Rewind();
}

bool PesMovie::show(int index) {
  if (!decoder_) return false;
  Decoder& d = *decoder_;
  if (index < d.next) return true;
  plm_frame_t *picture = nullptr, *alpha = nullptr;
  for (; d.next <= index; ++d.next) {
    picture = plm_video_decode(d.picture.get());
    alpha = d.alpha ? plm_video_decode(d.alpha.get()) : nullptr;
    if (!picture || (d.alpha && !alpha)) return false;
  }
  const int w = int(picture->width), h = int(picture->height);
  PackedByteArray pixels;
  pixels.resize(int64_t(w) * h * kRgba);
  pixels.fill(0xFF);
  uint8_t* to = pixels.ptrw();
  plm_frame_to_rgba(picture, to, w * kRgba);
  if (alpha && int(alpha->width) == w && int(alpha->height) == h) {
    d.transparency.resize(size_t(pixels.size()));
    plm_frame_to_rgba(alpha, d.transparency.data(), w * kRgba);  // a grey picture: any channel is the opacity
    for (int64_t i = 0; i < pixels.size(); i += kRgba) to[i + 3] = d.transparency[size_t(i)];
  }
  const Ref<Image> image = Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, pixels);
  if (texture_->get_width() == w && texture_->get_height() == h) texture_->update(image);
  else texture_->set_image(image);
  return true;
}

}  // namespace godot
