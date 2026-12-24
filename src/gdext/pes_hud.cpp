#include <algorithm>
#include "gdext/pes_hud.hpp"
#include <algorithm>

#include <algorithm>
#include <godot_cpp/classes/image.hpp>
#include <algorithm>
#include <godot_cpp/classes/rendering_server.hpp>
#include <algorithm>
#include <godot_cpp/core/class_db.hpp>
#include <algorithm>
#include <godot_cpp/variant/utility_functions.hpp>
#include <algorithm>

#include <algorithm>
namespace godot {
#include <algorithm>
namespace {
#include <algorithm>

#include <algorithm>
using pes::afp::Player;
#include <algorithm>
using pes::afp::Sheet;
#include <algorithm>

#include <algorithm>
constexpr double kFontUnit = 0.5;  // a text of scale 1 shows half a font pixel's size (measured on the live text nodes, pes-port-MatchHud.md 4)
#include <algorithm>

#include <algorithm>
Transform2D T(const pes::afp::Matrix& m) { return Transform2D(m.a, m.b, m.c, m.d, m.tx, m.ty); }
#include <algorithm>
Color C(const pes::afp::Colour& c) { return Color(c.r, c.g, c.b, c.a); }
#include <algorithm>

#include <algorithm>
Ref<ImageTexture> TextureOf(const Sheet& sheet) {
#include <algorithm>
  PackedByteArray bytes;
#include <algorithm>
  bytes.resize(int64_t(sheet.pixels.size()));
#include <algorithm>
  std::copy(sheet.pixels.begin(), sheet.pixels.end(), bytes.ptrw());
#include <algorithm>
  const Image::Format format = sheet.format == Sheet::Format::kRgba8 ? Image::FORMAT_RGBA8
#include <algorithm>
                               : sheet.format == Sheet::Format::kDxt5 ? Image::FORMAT_DXT5 : Image::FORMAT_DXT1;
#include <algorithm>
  Ref<Image> image = Image::create_from_data(sheet.width, sheet.height, false, format, bytes);
#include <algorithm>
  if (image.is_null()) return {};
#include <algorithm>
  if (image->is_compressed()) image->decompress();
#include <algorithm>
  image->generate_mipmaps();
#include <algorithm>
  return ImageTexture::create_from_image(image);
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
// The entry for the clip path[at]: under its own name, or as "outer/name" with a clip it lies in.
#include <algorithm>
template <class V>
#include <algorithm>
const V* Entry(const std::map<std::string, V>& entries, const std::vector<const std::string*>& path, size_t at) {
#include <algorithm>
  if (entries.empty()) return nullptr;
#include <algorithm>
  if (const auto found = entries.find(*path[at]); found != entries.end()) return &found->second;
#include <algorithm>
  for (size_t outer = 0; outer < at; ++outer)
#include <algorithm>
    if (const auto found = entries.find(*path[outer] + "/" + *path[at]); found != entries.end()) return &found->second;
#include <algorithm>
  return nullptr;
#include <algorithm>
}
#include <algorithm>
std::string KeyOf(const String& in, const String& clip) { return in.is_empty() ? FromGd(clip) : FromGd(in) + "/" + FromGd(clip); }
#include <algorithm>

#include <algorithm>
}  // namespace
#include <algorithm>

#include <algorithm>
void PesHud::_bind_methods() {
#include <algorithm>
  ClassDB::bind_method(D_METHOD("open", "library"), &PesHud::open);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("add_textures", "container"), &PesHud::add_textures);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("add_font", "number", "path"), &PesHud::add_font);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("remove_screen", "movie"), &PesHud::remove_screen);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("clear_fields", "movie"), &PesHud::clear_fields);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("add_screen", "container", "movie", "layout", "place"), &PesHud::add_screen);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("play", "movie", "label", "in"), &PesHud::play, DEFVAL(""));
#include <algorithm>
  ClassDB::bind_method(D_METHOD("finish", "movie"), &PesHud::finish);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("advance", "frames"), &PesHud::advance);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_text", "movie", "clip", "text", "align", "scale", "font", "in", "colour"), &PesHud::set_text, DEFVAL(int(kMatchBold)), DEFVAL(""), DEFVAL(Color(1, 1, 1)));
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_image", "movie", "clip", "image"), &PesHud::set_image);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_picture", "movie", "clip", "path", "in"), &PesHud::set_picture, DEFVAL(""));
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_colour", "movie", "clip", "colour"), &PesHud::set_colour);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_gauge", "movie", "clip", "part", "colour"), &PesHud::set_gauge);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_tag", "name", "text", "middle", "scale"), &PesHud::set_tag);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("set_dots", "movie", "places", "colours", "ball"), &PesHud::set_dots);
#include <algorithm>
  ClassDB::bind_method(D_METHOD("draw", "canvas_item", "stage"), &PesHud::draw);
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::open(const Ref<PesLibrary>& library) { library_ = library; }
#include <algorithm>

#include <algorithm>
Error PesHud::add_font(int number, const String& path) {
#include <algorithm>
  if (library_.is_null()) return ERR_UNCONFIGURED;
#include <algorithm>
  std::string why;
#include <algorithm>
  const auto file = library_->vfs().Read(FromGd(path), &why);
#include <algorithm>
  std::optional<pes::afp::Font> font;
#include <algorithm>
  if (file) font = pes::afp::Font::Load(*file, &why);
#include <algorithm>
  if (!font) {
#include <algorithm>
    UtilityFunctions::push_error("PesHud: ", path, ": ", ToGd(why));
#include <algorithm>
    return ERR_CANT_OPEN;
#include <algorithm>
  }
#include <algorithm>
  faces_.insert_or_assign(number, Face{std::move(*font), {}});
#include <algorithm>
  return OK;
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
const PesHud::Loaded* PesHud::Load(const String& path) {
#include <algorithm>
  const std::string key = FromGd(path);
#include <algorithm>
  const auto known = containers_.find(key);
#include <algorithm>
  if (known != containers_.end()) return known->second.get();
#include <algorithm>
  std::string why;
#include <algorithm>
  const auto file = library_->vfs().Read(key, &why);
#include <algorithm>
  std::optional<pes::afp::Container> data;
#include <algorithm>
  if (file) data = pes::afp::LoadContainer(*file, &why);
#include <algorithm>
  if (!data) {
#include <algorithm>
    UtilityFunctions::push_error("PesHud: ", path, ": ", ToGd(why));
#include <algorithm>
    return nullptr;
#include <algorithm>
  }
#include <algorithm>
  auto loaded = std::make_unique<Loaded>();
#include <algorithm>
  loaded->data = std::move(*data);
#include <algorithm>
  for (Sheet& sheet : loaded->data.sheets) {
#include <algorithm>
    loaded->sheets.push_back(TextureOf(sheet));
#include <algorithm>
    sheet.pixels = {};
#include <algorithm>
  }
#include <algorithm>
  return (containers_[key] = std::move(loaded)).get();
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
Error PesHud::add_textures(const String& container) {
#include <algorithm>
  const Loaded* loaded = library_.is_null() ? nullptr : Load(container);
#include <algorithm>
  if (!loaded) return ERR_CANT_OPEN;
#include <algorithm>
  shared_.push_back(loaded);
#include <algorithm>
  return OK;
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
Error PesHud::add_screen(const String& container, const String& movie, const String& layout, const String& place) {
#include <algorithm>
  if (library_.is_null()) return ERR_UNCONFIGURED;
#include <algorithm>
  const Loaded *from = Load(container), *places = Load(layout);
#include <algorithm>
  if (!from || !places) return ERR_CANT_OPEN;
#include <algorithm>
  const auto found = from->data.movies.find(FromGd(movie));
#include <algorithm>
  if (found == from->data.movies.end()) return ERR_DOES_NOT_EXIST;
#include <algorithm>
  auto screen = std::make_unique<Screen>();
#include <algorithm>
  bool placed = false;
#include <algorithm>
  for (const auto& [name, plan] : places->data.movies)
#include <algorithm>
    for (const auto& p : plan.root.frames[0])
#include <algorithm>
      if (p.name == FromGd(place) && p.matrix) screen->place = {1, 0, 0, 1, p.matrix->tx, p.matrix->ty}, placed = true;  // its scale is the screen's size
#include <algorithm>
  if (!placed) return ERR_DOES_NOT_EXIST;
#include <algorithm>
  screen->from = from;
#include <algorithm>
  screen->player = std::make_unique<Player>(found->second);
#include <algorithm>
  if (const pes::afp::Clip* dot = found->second.ClipWith("playerColor")) {
#include <algorithm>
    screen->dot = found->second;
#include <algorithm>
    screen->dot.root = *dot;
#include <algorithm>
    screen->dot_player = std::make_unique<Player>(screen->dot);
#include <algorithm>
  }
#include <algorithm>
  screens_.emplace_back(FromGd(movie), std::move(screen));
#include <algorithm>
  return OK;
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::remove_screen(const String& movie) {
#include <algorithm>
  std::erase_if(screens_, [name = FromGd(movie)](const auto& s) { return s.first == name; });
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
PesHud::Screen* PesHud::Find(const String& movie) {
#include <algorithm>
  const std::string name = FromGd(movie);
#include <algorithm>
  for (auto& [key, screen] : screens_)
#include <algorithm>
    if (key == name) return screen.get();
#include <algorithm>
  return nullptr;
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::play(const String& movie, const String& label, const String& in) { if (Screen* s = Find(movie)) s->player->Play(FromGd(label), FromGd(in)); }
#include <algorithm>
void PesHud::finish(const String& movie) { if (Screen* s = Find(movie)) s->player->Finish(); }
#include <algorithm>
void PesHud::advance(int frames) {
#include <algorithm>
  for (; frames > 0; --frames)
#include <algorithm>
    for (auto& [name, screen] : screens_) screen->player->Advance();
#include <algorithm>
}
#include <algorithm>
void PesHud::set_text(const String& movie, const String& clip, const String& text, int align, double scale, int font, const String& in, const Color& colour) {
#include <algorithm>
  if (Screen* s = Find(movie)) s->texts[KeyOf(in, clip)] = {text, align, scale, font, colour};
#include <algorithm>
}
#include <algorithm>
void PesHud::clear_fields(const String& movie) {
#include <algorithm>
  if (Screen* s = Find(movie)) s->texts.clear(), s->pictures.clear();
#include <algorithm>
}
#include <algorithm>
void PesHud::set_image(const String& movie, const String& clip, const String& image) { if (Screen* s = Find(movie)) s->images[FromGd(clip)] = FromGd(image); }
#include <algorithm>
Error PesHud::set_picture(const String& movie, const String& clip, const String& path, const String& in) {
#include <algorithm>
  Screen* s = Find(movie);
#include <algorithm>
  if (!s) return ERR_DOES_NOT_EXIST;
#include <algorithm>
  if (const auto known = files_.find(FromGd(path)); known != files_.end()) {
#include <algorithm>
    if (known->second.is_null()) return ERR_FILE_NOT_FOUND;
#include <algorithm>
    s->pictures[KeyOf(in, clip)] = known->second;
#include <algorithm>
    return OK;
#include <algorithm>
  }
#include <algorithm>
  files_[FromGd(path)] = {};  // asked for once, also when the install lacks it
#include <algorithm>
  std::string why;
#include <algorithm>
  const auto file = library_->vfs().Read(FromGd(path), &why);
#include <algorithm>
  if (!file) return ERR_FILE_NOT_FOUND;
#include <algorithm>
  PackedByteArray bytes;
#include <algorithm>
  bytes.resize(int64_t(file->size()));
#include <algorithm>
  std::copy(file->begin(), file->end(), bytes.ptrw());
#include <algorithm>
  Ref<Image> image;
#include <algorithm>
  image.instantiate();
#include <algorithm>
  const Error err = path.ends_with(".dds") ? image->load_dds_from_buffer(bytes) : image->load_png_from_buffer(bytes);
#include <algorithm>
  if (err != OK) return err;
#include <algorithm>
  if (!image->is_compressed() && !image->has_mipmaps()) image->generate_mipmaps();
#include <algorithm>
  const Ref<ImageTexture> texture = ImageTexture::create_from_image(image);
#include <algorithm>
  files_[FromGd(path)] = texture;
#include <algorithm>
  s->pictures[KeyOf(in, clip)] = texture;
#include <algorithm>
  return OK;
#include <algorithm>
}
#include <algorithm>
void PesHud::set_colour(const String& movie, const String& clip, const Color& colour) { if (Screen* s = Find(movie)) s->colours[FromGd(clip)] = colour; }
#include <algorithm>
void PesHud::set_gauge(const String& movie, const String& clip, double part, const Color& colour) {
#include <algorithm>
  if (Screen* s = Find(movie)) s->gauges[FromGd(clip)] = {CLAMP(part, 0.0, 1.0), colour};
#include <algorithm>
}
#include <algorithm>
void PesHud::set_tag(const String& name, const String& text, const Vector2& middle, double scale) {
#include <algorithm>
  if (text.is_empty()) tags_.erase(FromGd(name));
#include <algorithm>
  else tags_[FromGd(name)] = {{text, 1, scale, kMatchBold, Color(1, 1, 1)}, middle};
#include <algorithm>
}
#include <algorithm>
void PesHud::set_dots(const String& movie, const PackedVector2Array& places, const PackedColorArray& colours, const Vector2& ball) {
#include <algorithm>
  Screen* s = Find(movie);
#include <algorithm>
  if (!s || places.size() != colours.size()) return;
#include <algorithm>
  s->dots = places;
#include <algorithm>
  s->dot_colours = colours;
#include <algorithm>
  s->ball = ball;
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::DrawImage(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) const {
#include <algorithm>
  std::string name = image;
#include <algorithm>
  std::replace(name.begin(), name.end(), '_', '-');
#include <algorithm>
  const Loaded* holder = &from;
#include <algorithm>
  auto region = from.data.regions.find(name);
#include <algorithm>
  for (size_t i = 0; region == holder->data.regions.end(); ++i) {
#include <algorithm>
    if (i == shared_.size()) return;
#include <algorithm>
    holder = shared_[i];
#include <algorithm>
    region = holder->data.regions.find(name);
#include <algorithm>
  }
#include <algorithm>
  if (holder->sheets[size_t(region->second.sheet)].is_null()) return;
#include <algorithm>
  const auto& r = region->second;
#include <algorithm>
  const Rect2 cut(r.left, r.top, r.right - r.left, r.bottom - r.top);
#include <algorithm>
  RenderingServer* server = RenderingServer::get_singleton();
#include <algorithm>
  server->canvas_item_add_set_transform(item, at);
#include <algorithm>
  server->canvas_item_add_texture_rect_region(item, Rect2(Point2(), cut.size), holder->sheets[size_t(r.sheet)]->get_rid(), cut, colour);
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::DrawText(const RID& item, const Transform2D& at, const Size2& box, const Text& text, const Color& colour) const {
#include <algorithm>
  const auto face = faces_.find(text.font);
#include <algorithm>
  if (face == faces_.end()) return;
#include <algorithm>
  const pes::afp::Font& font = face->second.font;
#include <algorithm>
  std::map<uint32_t, Letter>& letters = face->second.letters;
#include <algorithm>
  RenderingServer* server = RenderingServer::get_singleton();
#include <algorithm>
  const std::string utf8 = FromGd(text.text);
#include <algorithm>
  const double size = text.scale * kFontUnit, width = font.Width(utf8) * size;
#include <algorithm>
  if (width <= 0) return;
#include <algorithm>
  const double squeeze = std::min(1.0, box.x / width);  // PES narrows a text that is wider than its box
#include <algorithm>
  const auto digit = font.Find('0');
#include <algorithm>
  const double cap = digit ? digit->top * size : 0;
#include <algorithm>
  double x = (box.x - width * squeeze) * text.align / 2.0;
#include <algorithm>
  const double base = (box.y + cap) / 2;  // INF: PES's vertical place inside the box is not decoded
#include <algorithm>
  for (const pes::afp::Run& run : pes::afp::Runs(utf8)) {
#include <algorithm>
    const Color ink = run.colour ? Color(run.colour->r, run.colour->g, run.colour->b, run.colour->a * colour.a) : colour;
#include <algorithm>
    for (uint32_t c : pes::afp::Font::Characters(run.text)) {
#include <algorithm>
      auto letter = letters.find(c);
#include <algorithm>
      if (letter == letters.end()) {
#include <algorithm>
        const auto glyph = font.Find(c);
#include <algorithm>
        if (!glyph) continue;
#include <algorithm>
        Letter made{{}, glyph->left, glyph->top, glyph->advance};
#include <algorithm>
        if (glyph->width > 0 && glyph->height > 0) {
#include <algorithm>
          Sheet sheet;
#include <algorithm>
          sheet.width = glyph->width;
#include <algorithm>
          sheet.height = glyph->height;
#include <algorithm>
          for (uint8_t v : glyph->coverage) sheet.pixels.insert(sheet.pixels.end(), {255, 255, 255, v});
#include <algorithm>
          made.image = TextureOf(sheet);
#include <algorithm>
        }
#include <algorithm>
        letter = letters.emplace(c, made).first;
#include <algorithm>
      }
#include <algorithm>
      const Letter& l = letter->second;
#include <algorithm>
      if (l.image.is_valid()) {
#include <algorithm>
        server->canvas_item_add_set_transform(item, at);
#include <algorithm>
        server->canvas_item_add_texture_rect(
#include <algorithm>
            item, Rect2(real_t(x + l.left * size * squeeze), real_t(base - l.top * size), real_t(l.image->get_width() * size * squeeze), real_t(l.image->get_height() * size)),
#include <algorithm>
            l.image->get_rid(), false, ink);
#include <algorithm>
      }
#include <algorithm>
      x += l.advance * size * squeeze;
#include <algorithm>
    }
#include <algorithm>
  }
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
void PesHud::draw(const RID& item, const Transform2D& stage) const {
#include <algorithm>
  for (const auto& [name, screen] : screens_) {
#include <algorithm>
    const Transform2D base = stage * T(screen->place);
#include <algorithm>
    Vector2 half, centre;
#include <algorithm>
    bool dots_drawn = screen->dots.is_empty() || !screen->dot_player;
#include <algorithm>
    for (const Player::Drawn& d : screen->player->Draw()) {
#include <algorithm>
      if (d.multiply.a <= 0) continue;  // ponytail: the added colour is not drawn (a canvas item has none); only flashes use it
#include <algorithm>
      Transform2D at = base * T(d.matrix);
#include <algorithm>
      Color colour = C(d.multiply);
#include <algorithm>
      const Text* text = nullptr;
#include <algorithm>
      const std::string* image = d.image;
#include <algorithm>
      bool ball = false;
#include <algorithm>
      for (size_t i = 0; i < d.path.size(); ++i) {
#include <algorithm>
        const std::string* clip = d.path[i];
#include <algorithm>
        if (const Text* t = Entry(screen->texts, d.path, i)) text = t;
#include <algorithm>
        if (const auto to = screen->images.find(*clip); to != screen->images.end()) image = &to->second;
#include <algorithm>
        if (const auto c = screen->colours.find(*clip); c != screen->colours.end()) colour *= c->second;
#include <algorithm>
        ball = ball || *clip == "raderBall";
#include <algorithm>
      }
#include <algorithm>
      if (!d.image) {
#include <algorithm>
        const Vector2 size(d.width, d.height);
#include <algorithm>
        if (const auto gauge = d.path.empty() ? screen->gauges.end() : screen->gauges.find(*d.path.back()); gauge != screen->gauges.end()) {
#include <algorithm>
          RenderingServer* server = RenderingServer::get_singleton();
#include <algorithm>
          const auto& [part, fill] = gauge->second;
#include <algorithm>
          server->canvas_item_add_set_transform(item, at);
#include <algorithm>
          server->canvas_item_add_rect(item, Rect2(Point2(), size), Color(0, 0, 0, colour.a));
#include <algorithm>
          server->canvas_item_add_rect(item, Rect2(Point2(), Size2(real_t(size.x * part), size.y)), fill * colour);
#include <algorithm>
          continue;
#include <algorithm>
        }
#include <algorithm>
        if (const Ref<ImageTexture>* picture = d.path.empty() ? nullptr : Entry(screen->pictures, d.path, d.path.size() - 1)) {
#include <algorithm>
          RenderingServer::get_singleton()->canvas_item_add_set_transform(item, at);
#include <algorithm>
          RenderingServer::get_singleton()->canvas_item_add_texture_rect(item, Rect2(Point2(), size), (*picture)->get_rid(), false, colour);
#include <algorithm>
          continue;
#include <algorithm>
        }
#include <algorithm>
        if (!d.path.empty() && *d.path.back() == "field_xywh") {  // the pitch on the radar
#include <algorithm>
          half = Vector2(d.matrix.a * d.width, d.matrix.d * d.height) / 2;
#include <algorithm>
          centre = Vector2(d.matrix.tx, d.matrix.ty) + half;
#include <algorithm>
          if (half.x <= 0) dots_drawn = true;
#include <algorithm>
        } else if (text) {  // the clip's rectangle is stretched to the text's box; the letters are not
#include <algorithm>
          Transform2D plain = base * T({1, 0, 0, 1, d.matrix.tx, d.matrix.ty});
#include <algorithm>
          DrawText(item, plain, Size2(size.x * d.matrix.a, size.y * d.matrix.d), *text, colour * text->colour);
#include <algorithm>
        }
#include <algorithm>
        continue;
#include <algorithm>
      }
#include <algorithm>
      if (ball) {
#include <algorithm>
        if (!dots_drawn) {  // PES attaches the men below the ball
#include <algorithm>
          for (int64_t i = 0; i < screen->dots.size(); ++i)
#include <algorithm>
            for (const Player::Drawn& p : screen->dot_player->Draw()) {
#include <algorithm>
              if (!p.image) continue;
#include <algorithm>
              const bool tinted = !p.path.empty() && *p.path.back() == "playerColor";
#include <algorithm>
              Color by = C(p.multiply) * (tinted ? screen->dot_colours[i] : Color(1, 1, 1));
#include <algorithm>
              by.a *= colour.a;
#include <algorithm>
              DrawImage(item, base * Transform2D(0, centre + screen->dots[i] * half) * T(p.matrix), *screen->from, *p.image, by);
#include <algorithm>
            }
#include <algorithm>
          dots_drawn = true;
#include <algorithm>
        }
#include <algorithm>
        at = base * Transform2D(0, screen->ball * half) * T(d.matrix);
#include <algorithm>
      }
#include <algorithm>
      if (!image->empty()) DrawImage(item, at, *screen->from, *image, colour);
#include <algorithm>
    }
#include <algorithm>
  }
#include <algorithm>
  const auto tag_face = faces_.find(kMatchBold);
#include <algorithm>
  for (const auto& [name, tag] : tags_) {
#include <algorithm>
    if (tag_face == faces_.end()) break;
#include <algorithm>
    const Size2 box(real_t(tag_face->second.font.Width(FromGd(tag.text.text)) * tag.text.scale * kFontUnit), 0);
#include <algorithm>
    const Vector2 corner = tag.middle - box / 2;
#include <algorithm>
    for (const Vector2& edge : {Vector2(-1, 0), Vector2(1, 0), Vector2(0, -1), Vector2(0, 1)})
#include <algorithm>
      DrawText(item, stage * Transform2D(0, corner + edge), box, tag.text, Color(0, 0, 0, 0.5));
#include <algorithm>
    DrawText(item, stage * Transform2D(0, corner), box, tag.text, Color(1, 1, 1));
#include <algorithm>
  }
#include <algorithm>
  RenderingServer::get_singleton()->canvas_item_add_set_transform(item, Transform2D());
#include <algorithm>
}
#include <algorithm>

#include <algorithm>
}  // namespace godot
