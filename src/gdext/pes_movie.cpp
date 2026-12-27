#include "gdext/pes_movie.hpp"

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string_view>
#include <utility>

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
  void Rewind() {
    picture = Open(film.picture);
    alpha = film.alpha.empty() ? nullptr : Open(film.alpha);
  }
  // Null once the film is over.
  Ref<Image> Next() {
    plm_frame_t* const colours = plm_video_decode(picture.get());
    plm_frame_t* const opacity = alpha ? plm_video_decode(alpha.get()) : nullptr;
    if (!colours || (alpha && !opacity)) return {};
    const int w = int(colours->width), h = int(colours->height);
    PackedByteArray pixels;
    pixels.resize(int64_t(w) * h * kRgba);
    pixels.fill(0xFF);
    uint8_t* to = pixels.ptrw();
    plm_frame_to_rgba(colours, to, w * kRgba);
    if (opacity && int(opacity->width) == w && int(opacity->height) == h) {
      transparency.resize(size_t(pixels.size()));
      plm_frame_to_rgba(opacity, transparency.data(), w * kRgba);  // a grey picture: any channel is the opacity
      for (int64_t i = 0; i < pixels.size(); i += kRgba) to[i + 3] = transparency[size_t(i)];
    }
    return Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, pixels);
  }
};

PesMovie::PesMovie() = default;
PesMovie::~PesMovie() {
  {
    const std::lock_guard<std::mutex> hold(lock_);
    ends_ = true;
  }
  changed_.notify_all();
  if (worker_.joinable()) worker_.join();
}

void PesMovie::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "library", "path"), &PesMovie::open);
  ClassDB::bind_method(D_METHOD("rewind"), &PesMovie::rewind);
  ClassDB::bind_method(D_METHOD("show", "index"), &PesMovie::show);
  ClassDB::bind_method(D_METHOD("texture"), &PesMovie::texture);
}

Error PesMovie::open(const Ref<PesLibrary>& library, const String& path) {
  ERR_FAIL_COND_V(worker_.joinable(), ERR_ALREADY_IN_USE);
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
  restart_ = true;
  worker_ = std::thread(&PesMovie::Decode, this);
  return OK;
}

void PesMovie::Decode() {
  constexpr size_t kAhead = 4;  // 8 MB each at full size
  int next = 0;
  for (;;) {
    bool restarts;
    {
      std::unique_lock<std::mutex> hold(lock_);
      changed_.wait(hold, [&] { return ends_ || restart_ || (!over_ && ahead_.size() < kAhead); });
      if (ends_) return;
      restarts = std::exchange(restart_, false);
    }
    if (restarts) decoder_->Rewind(), next = 0;
    Ref<Image> picture = decoder_->Next();
    {
      const std::lock_guard<std::mutex> hold(lock_);
      if (restart_) continue;  // asked back to the start while this one was decoded
      if (picture.is_valid()) ahead_.push_back({next++, picture});
      else over_ = true;
    }
    changed_.notify_all();
  }
}

void PesMovie::rewind() {
  if (shown_ < 0) return;  // it stands at the start
  shown_ = -1;
  {
    const std::lock_guard<std::mutex> hold(lock_);
    ahead_.clear();
    restart_ = true, over_ = false;
  }
  changed_.notify_all();
}

bool PesMovie::show(int index) {
  if (!worker_.joinable()) return false;
  if (index <= shown_) return true;
  Ref<Image> image;
  for (;;) {
    std::unique_lock<std::mutex> hold(lock_);
    changed_.wait(hold, [&] { return !ahead_.empty() || (over_ && !restart_); });
    if (ahead_.empty()) return false;
    shown_ = ahead_.front().first;
    image = ahead_.front().second;
    ahead_.pop_front();
    hold.unlock();
    changed_.notify_all();
    if (shown_ == index) break;
  }
  if (texture_->get_width() == image->get_width() && texture_->get_height() == image->get_height()) texture_->update(image);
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

void PesBoardFilm::show_on(MeshInstance3D* mesh) {
  const Ref<ShaderMaterial> material = mesh->get_mesh()->surface_get_material(0);
  shown_on_.push_back({mesh->get_instance_id(), mesh->get_mesh()->get_faces()});
  static constexpr const char* kNames[kPlanes] = {"film_y", "film_u", "film_v"};
  for (int i = 0; i < kPlanes; ++i) material->set_shader_parameter(kNames[i], textures_[i]);
}

// Is a triangle of the film in the camera's view? By triangle, not by box: a film can be the sky, with the camera inside it.
bool PesBoardFilm::Seen() const {
  const Camera3D* camera = get_viewport()->get_camera_3d();
  if (!camera) return true;
  constexpr int kCorners = 3;
  const TypedArray<Plane> planes = camera->get_frustum();
  for (const auto& [id, corners] : shown_on_) {
    const auto* mesh = Object::cast_to<MeshInstance3D>(ObjectDB::get_instance(id));
    if (!mesh || !mesh->is_visible_in_tree()) continue;
    const Transform3D place = mesh->get_global_transform();
    for (int64_t i = 0; i + kCorners <= corners.size(); i += kCorners) {
      const Vector3 at[kCorners] = {place.xform(corners[i]), place.xform(corners[i + 1]), place.xform(corners[i + 2])};
      bool outside = false;
      for (int p = 0; p < planes.size() && !outside; ++p) {
        const Plane plane = planes[p];
        outside = std::ranges::all_of(at, [&](const Vector3& corner) { return plane.distance_to(corner) > 0; });
      }
      if (!outside) return true;
    }
  }
  return false;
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
    const plm_plane_t* const from[kPlanes] = {&picture->y, &picture->cb, &picture->cr};
    Ref<Image> planes[kPlanes];
    for (int i = 0; i < kPlanes; ++i) {
      PackedByteArray pixels;
      pixels.resize(int64_t(from[i]->width) * from[i]->height);
      std::memcpy(pixels.ptrw(), from[i]->data, size_t(pixels.size()));
      planes[i] = Image::create_from_data(int(from[i]->width), int(from[i]->height), false, Image::FORMAT_R8, pixels);
    }
    const std::lock_guard<std::mutex> hold(lock_);
    std::ranges::copy(planes, planes_);
    ready_ = wanted, fresh_ = true;
  }
}

void PesBoardFilm::_process(double delta) {
  seconds_ += delta;
  {
    const std::lock_guard<std::mutex> hold(lock_);
    if (fresh_ && Seen())
      for (int i = 0; i < kPlanes; ++i) {
        const Ref<Image>& image = planes_[i];
        if (textures_[i]->get_width() == image->get_width() && textures_[i]->get_height() == image->get_height()) textures_[i]->update(image);
        else textures_[i]->set_image(image);
      }
    fresh_ = false;
    wanted_ = int64_t(seconds_ * rate_);
  }
  asked_.notify_one();
}

}  // namespace godot
