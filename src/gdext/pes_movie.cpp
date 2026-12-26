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

PesBoardFilm::~PesBoardFilm() {
  {
    const std::lock_guard<std::mutex> hold(lock_);
    ends_ = true;
  }
  asked_.notify_one();
  if (worker_.joinable()) worker_.join();
}

Error PesBoardFilm::open(const Ref<PesLibrary>& library, const String& path) {
  std::string error;
  const auto bytes = library->vfs().Read(FromGd(path), &error);
  auto film = bytes ? pes::ParseUsm(*bytes, &error) : std::nullopt;
  if (!film || film->picture.empty()) {
    UtilityFunctions::push_error("PesBoardFilm: ", path, ": ", error.c_str());
    return ERR_FILE_CANT_READ;
  }
  for (auto& texture : textures_) texture.instantiate();
  worker_ = std::thread(&PesBoardFilm::Decode, this, std::move(film->picture));
  return OK;
}

void PesBoardFilm::show_on(const Ref<ShaderMaterial>& material) {
  static constexpr const char* kNames[kPlanes] = {"film_y", "film_u", "film_v"};
  for (int i = 0; i < kPlanes; ++i) material->set_shader_parameter(kNames[i], textures_[i]);
}

void PesBoardFilm::Decode(std::vector<uint8_t> stream) {
  Video video = Open(stream);
  int64_t next = 0;
  bool any = false;
  for (;;) {
    int64_t wanted;
    {
      std::unique_lock<std::mutex> hold(lock_);
      rate_ = plm_video_get_framerate(video.get());
      asked_.wait(hold, [&] { return ends_ || (!fresh_ && wanted_ > ready_); });
      if (ends_) return;
      wanted = wanted_;
    }
    plm_frame_t* picture = nullptr;
    while (next <= wanted) {
      picture = plm_video_decode(video.get());
      if (!picture) {
        if (!any) return;  // no picture at all
        video = Open(stream);
        continue;
      }
      any = true, ++next;
    }
    const std::lock_guard<std::mutex> hold(lock_);
    const plm_plane_t* const from[kPlanes] = {&picture->y, &picture->cb, &picture->cr};
    for (int i = 0; i < kPlanes; ++i) {
      planes_[i].width = int(from[i]->width), planes_[i].height = int(from[i]->height);
      planes_[i].pixels.assign(from[i]->data, from[i]->data + size_t(from[i]->width) * from[i]->height);
    }
    ready_ = wanted, fresh_ = true;
  }
}

void PesBoardFilm::_process(double delta) {
  seconds_ += delta;
  {
    const std::lock_guard<std::mutex> hold(lock_);
    if (fresh_)
      for (int i = 0; i < kPlanes; ++i) {
        const Plane& plane = planes_[i];
        PackedByteArray pixels;
        pixels.resize(int64_t(plane.pixels.size()));
        std::memcpy(pixels.ptrw(), plane.pixels.data(), plane.pixels.size());
        const Ref<Image> image = Image::create_from_data(plane.width, plane.height, false, Image::FORMAT_R8, pixels);
        if (textures_[i]->get_width() == plane.width && textures_[i]->get_height() == plane.height) textures_[i]->update(image);
        else textures_[i]->set_image(image);
      }
    fresh_ = false;
    wanted_ = int64_t(seconds_ * rate_);
  }
  asked_.notify_one();
}

}  // namespace godot
