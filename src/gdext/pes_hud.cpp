#include "gdext/pes_hud.hpp"

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
namespace {

using pes::afp::Player;
using pes::afp::Sheet;

constexpr double kFontUnit = 0.5;  // a text of scale 1 shows half a font pixel's size (measured on the live text nodes, pes-port-MatchHud.md 4)

Transform2D T(const pes::afp::Matrix& m) { return Transform2D(m.a, m.b, m.c, m.d, m.tx, m.ty); }
Color C(const pes::afp::Colour& c) { return Color(c.r, c.g, c.b, c.a); }

Ref<ImageTexture> TextureOf(const Sheet& sheet) {
  PackedByteArray bytes;
  bytes.resize(int64_t(sheet.pixels.size()));
  std::copy(sheet.pixels.begin(), sheet.pixels.end(), bytes.ptrw());
  const Image::Format format = sheet.format == Sheet::Format::kRgba8 ? Image::FORMAT_RGBA8
                               : sheet.format == Sheet::Format::kDxt5 ? Image::FORMAT_DXT5 : Image::FORMAT_DXT1;
  Ref<Image> image = Image::create_from_data(sheet.width, sheet.height, false, format, bytes);
  if (image.is_null()) return {};
  if (image->is_compressed()) image->decompress();
  image->generate_mipmaps();
  return ImageTexture::create_from_image(image);
}

}  // namespace

void PesHud::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "library", "font"), &PesHud::open);
  ClassDB::bind_method(D_METHOD("add_screen", "container", "movie", "layout", "place"), &PesHud::add_screen);
  ClassDB::bind_method(D_METHOD("play", "movie", "label", "in"), &PesHud::play, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("finish", "movie"), &PesHud::finish);
  ClassDB::bind_method(D_METHOD("advance", "frames"), &PesHud::advance);
  ClassDB::bind_method(D_METHOD("set_text", "movie", "clip", "text", "align", "scale"), &PesHud::set_text);
  ClassDB::bind_method(D_METHOD("set_image", "movie", "clip", "image"), &PesHud::set_image);
  ClassDB::bind_method(D_METHOD("set_picture", "movie", "clip", "path"), &PesHud::set_picture);
  ClassDB::bind_method(D_METHOD("set_colour", "movie", "clip", "colour"), &PesHud::set_colour);
  ClassDB::bind_method(D_METHOD("set_gauge", "movie", "clip", "part", "colour"), &PesHud::set_gauge);
  ClassDB::bind_method(D_METHOD("set_tag", "name", "text", "middle", "scale"), &PesHud::set_tag);
  ClassDB::bind_method(D_METHOD("set_dots", "movie", "places", "colours", "ball"), &PesHud::set_dots);
  ClassDB::bind_method(D_METHOD("draw", "canvas_item", "stage"), &PesHud::draw);
}

Error PesHud::open(const Ref<PesLibrary>& library, const String& font) {
  if (library.is_null()) return ERR_UNCONFIGURED;
  library_ = library;
  std::string why;
  const auto file = library->vfs().Read(FromGd(font), &why);
  if (file) font_ = pes::afp::Font::Load(*file, &why);
  if (font_) return OK;
  UtilityFunctions::push_error("PesHud: ", font, ": ", ToGd(why));
  return ERR_CANT_OPEN;
}

const PesHud::Loaded* PesHud::Load(const String& path) {
  const std::string key = FromGd(path);
  const auto known = containers_.find(key);
  if (known != containers_.end()) return known->second.get();
  std::string why;
  const auto file = library_->vfs().Read(key, &why);
  std::optional<pes::afp::Container> data;
  if (file) data = pes::afp::LoadContainer(*file, &why);
  if (!data) {
    UtilityFunctions::push_error("PesHud: ", path, ": ", ToGd(why));
    return nullptr;
  }
  auto loaded = std::make_unique<Loaded>();
  loaded->data = std::move(*data);
  for (Sheet& sheet : loaded->data.sheets) {
    loaded->sheets.push_back(TextureOf(sheet));
    sheet.pixels = {};
  }
  return (containers_[key] = std::move(loaded)).get();
}

Error PesHud::add_screen(const String& container, const String& movie, const String& layout, const String& place) {
  if (library_.is_null()) return ERR_UNCONFIGURED;
  const Loaded *from = Load(container), *places = Load(layout);
  if (!from || !places) return ERR_CANT_OPEN;
  const auto found = from->data.movies.find(FromGd(movie));
  if (found == from->data.movies.end()) return ERR_DOES_NOT_EXIST;
  auto screen = std::make_unique<Screen>();
  bool placed = false;
  for (const auto& [name, plan] : places->data.movies)
    for (const auto& p : plan.root.frames[0])
      if (p.name == FromGd(place) && p.matrix) screen->place = {1, 0, 0, 1, p.matrix->tx, p.matrix->ty}, placed = true;  // its scale is the screen's size
  if (!placed) return ERR_DOES_NOT_EXIST;
  screen->from = from;
  screen->player = std::make_unique<Player>(found->second);
  if (const pes::afp::Clip* dot = found->second.ClipWith("playerColor")) {
    screen->dot = found->second;
    screen->dot.root = *dot;
    screen->dot_player = std::make_unique<Player>(screen->dot);
  }
  screens_.emplace_back(FromGd(movie), std::move(screen));
  return OK;
}

PesHud::Screen* PesHud::Find(const String& movie) {
  const std::string name = FromGd(movie);
  for (auto& [key, screen] : screens_)
    if (key == name) return screen.get();
  return nullptr;
}

void PesHud::play(const String& movie, const String& label, const String& in) { if (Screen* s = Find(movie)) s->player->Play(FromGd(label), FromGd(in)); }
void PesHud::finish(const String& movie) { if (Screen* s = Find(movie)) s->player->Finish(); }
void PesHud::advance(int frames) {
  for (; frames > 0; --frames)
    for (auto& [name, screen] : screens_) screen->player->Advance();
}
void PesHud::set_text(const String& movie, const String& clip, const String& text, int align, double scale) {
  if (Screen* s = Find(movie)) s->texts[FromGd(clip)] = {text, align, scale};
}
void PesHud::set_image(const String& movie, const String& clip, const String& image) { if (Screen* s = Find(movie)) s->images[FromGd(clip)] = FromGd(image); }
Error PesHud::set_picture(const String& movie, const String& clip, const String& path) {
  Screen* s = Find(movie);
  if (!s) return ERR_DOES_NOT_EXIST;
  std::string why;
  const auto file = library_->vfs().Read(FromGd(path), &why);
  if (!file) return ERR_FILE_NOT_FOUND;
  PackedByteArray bytes;
  bytes.resize(int64_t(file->size()));
  std::copy(file->begin(), file->end(), bytes.ptrw());
  Ref<Image> image;
  image.instantiate();
  const Error err = image->load_png_from_buffer(bytes);
  if (err != OK) return err;
  image->generate_mipmaps();
  s->pictures[FromGd(clip)] = ImageTexture::create_from_image(image);
  return OK;
}
void PesHud::set_colour(const String& movie, const String& clip, const Color& colour) { if (Screen* s = Find(movie)) s->colours[FromGd(clip)] = colour; }
void PesHud::set_gauge(const String& movie, const String& clip, double part, const Color& colour) {
  if (Screen* s = Find(movie)) s->gauges[FromGd(clip)] = {CLAMP(part, 0.0, 1.0), colour};
}
void PesHud::set_tag(const String& name, const String& text, const Vector2& middle, double scale) {
  if (text.is_empty()) tags_.erase(FromGd(name));
  else tags_[FromGd(name)] = {{text, 1, scale}, middle};
}
void PesHud::set_dots(const String& movie, const PackedVector2Array& places, const PackedColorArray& colours, const Vector2& ball) {
  Screen* s = Find(movie);
  if (!s || places.size() != colours.size()) return;
  s->dots = places;
  s->dot_colours = colours;
  s->ball = ball;
}

void PesHud::DrawImage(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) const {
  std::string name = image;
  std::replace(name.begin(), name.end(), '_', '-');
  const auto region = from.data.regions.find(name);
  if (region == from.data.regions.end() || from.sheets[size_t(region->second.sheet)].is_null()) return;
  const auto& r = region->second;
  const Rect2 cut(r.left, r.top, r.right - r.left, r.bottom - r.top);
  RenderingServer* server = RenderingServer::get_singleton();
  server->canvas_item_add_set_transform(item, at);
  server->canvas_item_add_texture_rect_region(item, Rect2(Point2(), cut.size), from.sheets[size_t(r.sheet)]->get_rid(), cut, colour);
}

void PesHud::DrawText(const RID& item, const Transform2D& at, const Size2& box, const Text& text, const Color& colour) const {
  RenderingServer* server = RenderingServer::get_singleton();
  const std::string utf8 = FromGd(text.text);
  const double size = text.scale * kFontUnit, width = font_->Width(utf8) * size;
  if (width <= 0) return;
  const double squeeze = std::min(1.0, box.x / width);  // PES narrows a text that is wider than its box
  const auto digit = font_->Find('0');
  const double cap = digit ? digit->top * size : 0;
  double x = (box.x - width * squeeze) * text.align / 2.0;
  const double base = (box.y + cap) / 2;  // INF: PES's vertical place inside the box is not decoded
  for (uint32_t c : pes::afp::Font::Characters(utf8)) {
    auto letter = letters_.find(c);
    if (letter == letters_.end()) {
      const auto glyph = font_->Find(c);
      if (!glyph) continue;
      Letter made{{}, glyph->left, glyph->top, glyph->advance};
      if (glyph->width > 0 && glyph->height > 0) {
        Sheet sheet;
        sheet.width = glyph->width;
        sheet.height = glyph->height;
        for (uint8_t v : glyph->coverage) sheet.pixels.insert(sheet.pixels.end(), {255, 255, 255, v});
        made.image = TextureOf(sheet);
      }
      letter = letters_.emplace(c, made).first;
    }
    const Letter& l = letter->second;
    if (l.image.is_valid()) {
      server->canvas_item_add_set_transform(item, at);
      server->canvas_item_add_texture_rect(
          item, Rect2(real_t(x + l.left * size * squeeze), real_t(base - l.top * size), real_t(l.image->get_width() * size * squeeze), real_t(l.image->get_height() * size)),
          l.image->get_rid(), false, colour);
    }
    x += l.advance * size * squeeze;
  }
}

void PesHud::draw(const RID& item, const Transform2D& stage) const {
  for (const auto& [name, screen] : screens_) {
    const Transform2D base = stage * T(screen->place);
    Vector2 half, centre;
    bool dots_drawn = screen->dots.is_empty() || !screen->dot_player;
    for (const Player::Drawn& d : screen->player->Draw()) {
      if (d.multiply.a <= 0) continue;  // ponytail: the added colour is not drawn (a canvas item has none); only flashes use it
      Transform2D at = base * T(d.matrix);
      Color colour = C(d.multiply);
      const Text* text = nullptr;
      const std::string* image = d.image;
      bool ball = false;
      for (const std::string* clip : d.path) {
        if (const auto t = screen->texts.find(*clip); t != screen->texts.end()) text = &t->second;
        if (const auto i = screen->images.find(*clip); i != screen->images.end()) image = &i->second;
        if (const auto c = screen->colours.find(*clip); c != screen->colours.end()) colour *= c->second;
        ball = ball || *clip == "raderBall";
      }
      if (!d.image) {
        const Vector2 size(d.width, d.height);
        if (const auto gauge = d.path.empty() ? screen->gauges.end() : screen->gauges.find(*d.path.back()); gauge != screen->gauges.end()) {
          RenderingServer* server = RenderingServer::get_singleton();
          const auto& [part, fill] = gauge->second;
          server->canvas_item_add_set_transform(item, at);
          server->canvas_item_add_rect(item, Rect2(Point2(), size), Color(0, 0, 0, colour.a));
          server->canvas_item_add_rect(item, Rect2(Point2(), Size2(real_t(size.x * part), size.y)), fill * colour);
          continue;
        }
        const auto picture = d.path.empty() ? screen->pictures.end() : screen->pictures.find(*d.path.back());
        if (picture != screen->pictures.end()) {
          RenderingServer::get_singleton()->canvas_item_add_set_transform(item, at);
          RenderingServer::get_singleton()->canvas_item_add_texture_rect(item, Rect2(Point2(), size), picture->second->get_rid(), false, colour);
          continue;
        }
        if (!d.path.empty() && *d.path.back() == "field_xywh") {  // the pitch on the radar
          half = Vector2(d.matrix.a * d.width, d.matrix.d * d.height) / 2;
          centre = Vector2(d.matrix.tx, d.matrix.ty) + half;
          if (half.x <= 0) dots_drawn = true;
        } else if (text) {  // the clip's rectangle is stretched to the text's box; the letters are not
          Transform2D plain = base * T({1, 0, 0, 1, d.matrix.tx, d.matrix.ty});
          DrawText(item, plain, Size2(size.x * d.matrix.a, size.y * d.matrix.d), *text, colour);
        }
        continue;
      }
      if (ball) {
        if (!dots_drawn) {  // PES attaches the men below the ball
          for (int64_t i = 0; i < screen->dots.size(); ++i)
            for (const Player::Drawn& p : screen->dot_player->Draw()) {
              if (!p.image) continue;
              const bool tinted = !p.path.empty() && *p.path.back() == "playerColor";
              Color by = C(p.multiply) * (tinted ? screen->dot_colours[i] : Color(1, 1, 1));
              by.a *= colour.a;
              DrawImage(item, base * Transform2D(0, centre + screen->dots[i] * half) * T(p.matrix), *screen->from, *p.image, by);
            }
          dots_drawn = true;
        }
        at = base * Transform2D(0, screen->ball * half) * T(d.matrix);
      }
      if (!image->empty()) DrawImage(item, at, *screen->from, *image, colour);
    }
  }
  for (const auto& [name, tag] : tags_) {
    const Size2 box(real_t(font_->Width(FromGd(tag.text.text)) * tag.text.scale * kFontUnit), 0);
    const Vector2 corner = tag.middle - box / 2;
    for (const Vector2& edge : {Vector2(-1, 0), Vector2(1, 0), Vector2(0, -1), Vector2(0, 1)})
      DrawText(item, stage * Transform2D(0, corner + edge), box, tag.text, Color(0, 0, 0, 0.5));
    DrawText(item, stage * Transform2D(0, corner), box, tag.text, Color(1, 1, 1));
  }
  RenderingServer::get_singleton()->canvas_item_add_set_transform(item, Transform2D());
}

}  // namespace godot
