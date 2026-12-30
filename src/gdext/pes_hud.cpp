#include "gdext/pes_hud.hpp"
#include "gdext/pes_film.hpp"

#include <algorithm>
#include <atomic>
#include <optional>
#include <cmath>
#include <thread>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/core/class_db.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

namespace godot {
namespace {

using pes::afp::Player;
using pes::afp::Sheet;

constexpr int kLetterMargin = 1;  // clear font pixels around a letter: a filtered edge fades out over one

Ref<Image> ImageOf(const Sheet& sheet) {
  PackedByteArray bytes;
  bytes.resize(int64_t(sheet.pixels.size()));
  std::copy(sheet.pixels.begin(), sheet.pixels.end(), bytes.ptrw());
  const Image::Format format = sheet.format == Sheet::Format::kRgba8 ? Image::FORMAT_RGBA8
                               : sheet.format == Sheet::Format::kDxt5 ? Image::FORMAT_DXT5 : Image::FORMAT_DXT1;
  Ref<Image> image = Image::create_from_data(sheet.width, sheet.height, false, format, bytes);
  if (image.is_null()) return {};
  if (image->is_compressed()) image->decompress();
  return image;
}

}  // namespace

// Cut out, not drawn from the sheet: a filtered edge would take in the neighbour on the sheet. All of them as the container is read, side
// by side: fix_alpha_edges takes some 70 ns a pixel, and a screen that cut its own when it first showed stopped the picture for 0.1 s.
void PesHud::CutRegions(Loaded& of) {
  std::vector<std::pair<const pes::afp::Region*, Rect2i>> wanted;
  for (const auto& [name, r] : of.data.regions) {
    const Rect2i cut(r.left, r.top, r.right - r.left, r.bottom - r.top);
    if (of.sheets[size_t(r.sheet)].is_valid() && cut.has_area()) wanted.emplace_back(&r, cut);
  }
  std::vector<Ref<Image>> images(wanted.size());
  std::atomic<size_t> next{0};
  const auto work = [&] {
    for (size_t i; (i = next++) < wanted.size();) {
      images[i] = of.sheets[size_t(wanted[i].first->sheet)]->get_region(wanted[i].second);
      images[i]->fix_alpha_edges();
    }
  };
  {
    std::vector<std::jthread> others(std::min<size_t>(wanted.size(), std::thread::hardware_concurrency()));
    for (std::jthread& other : others) other = std::jthread(work);
  }  // they end here
  for (size_t i = 0; i < wanted.size(); ++i) of.cuts.emplace(wanted[i].first, Cut{images[i], {}, wanted[i].second.size});
}

Error PesHud::preload(const String& container) { return !library_.is_null() && Load(container) ? OK : ERR_CANT_OPEN; }

void PesHud::_bind_methods() {
  ClassDB::bind_method(D_METHOD("open", "library"), &PesHud::open);
  ClassDB::bind_method(D_METHOD("add_textures", "container"), &PesHud::add_textures);
  ClassDB::bind_method(D_METHOD("has_image", "image"), &PesHud::has_image);
  ClassDB::bind_method(D_METHOD("preload", "container"), &PesHud::preload);
  ClassDB::bind_method(D_METHOD("add_font", "number", "path"), &PesHud::add_font);
  ClassDB::bind_method(D_METHOD("remove_screen", "movie"), &PesHud::remove_screen);
  ClassDB::bind_method(D_METHOD("clear_fields", "movie"), &PesHud::clear_fields);
  ClassDB::bind_method(D_METHOD("add_screen", "container", "movie", "layout", "place"), &PesHud::add_screen);
  ClassDB::bind_method(D_METHOD("play", "movie", "label", "in"), &PesHud::play, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("finish", "movie"), &PesHud::finish);
  ClassDB::bind_method(D_METHOD("advance", "frames"), &PesHud::advance);
  ClassDB::bind_method(D_METHOD("set_text", "movie", "clip", "text", "align", "scale", "font", "in", "colour"), &PesHud::set_text, DEFVAL(int(kMatchBold)), DEFVAL(""), DEFVAL(Color(1, 1, 1)));
  ClassDB::bind_method(D_METHOD("set_image", "movie", "clip", "image"), &PesHud::set_image);
  ClassDB::bind_method(D_METHOD("set_picture", "movie", "clip", "path", "in"), &PesHud::set_picture, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("set_colour", "movie", "clip", "colour"), &PesHud::set_colour);
  ClassDB::bind_method(D_METHOD("set_gauge", "movie", "clip", "part", "colour"), &PesHud::set_gauge);
  ClassDB::bind_method(D_METHOD("set_tag", "name", "text", "middle", "scale"), &PesHud::set_tag);
  ClassDB::bind_method(D_METHOD("set_dots", "movie", "places", "colours", "ball"), &PesHud::set_dots);
  ClassDB::bind_method(D_METHOD("draw", "canvas_item", "stage"), &PesHud::draw);
}

void PesHud::open(const Ref<PesLibrary>& library) { library_ = library; }

Error PesHud::add_font(int number, const String& path) {
  if (library_.is_null()) return ERR_UNCONFIGURED;
  std::string why;
  const auto file = library_->vfs().Read(FromGd(path), &why);
  std::optional<pes::afp::Font> font;
  if (file) font = pes::afp::Font::Load(*file, &why);
  if (!font) {
    UtilityFunctions::push_error("PesHud: ", path, ": ", ToGd(why));
    return ERR_CANT_OPEN;
  }
  faces_.insert_or_assign(number, Face{std::move(*font), {}});
  return OK;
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
    loaded->sheets.push_back(ImageOf(sheet));
    sheet.pixels = {};
  }
  CutRegions(*loaded);
  return (containers_[key] = std::move(loaded)).get();
}

Error PesHud::add_textures(const String& container) {
  const Loaded* loaded = library_.is_null() ? nullptr : Load(container);
  if (!loaded) return ERR_CANT_OPEN;
  shared_.push_back(loaded);
  return OK;
}

Error PesHud::add_screen(const String& container, const String& movie, const String& layout, const String& place) {
  if (library_.is_null()) return ERR_UNCONFIGURED;
  const Loaded *from = Load(container), *places = layout.is_empty() ? nullptr : Load(layout);
  if (!from || (!places && !layout.is_empty())) return ERR_CANT_OPEN;
  const auto found = from->data.movies.find(FromGd(movie));
  if (found == from->data.movies.end()) return ERR_DOES_NOT_EXIST;
  auto screen = std::make_unique<Screen>();
  bool placed = !places;  // without a layout the movie stands as it was drawn: PES's replay bar is a whole screen of its own
  if (places)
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

void PesHud::remove_screen(const String& movie) {
  std::erase_if(screens_, [name = FromGd(movie)](const auto& s) { return s.first == name; });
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
void PesHud::set_text(const String& movie, const String& clip, const String& text, int align, double scale, int font, const String& in, const Color& colour) {
  if (Screen* s = Find(movie)) (in.contains("/") ? s->deep_texts : s->texts)[KeyOf(in, clip)] = {text, align, scale, font, colour};
}
void PesHud::clear_fields(const String& movie) {
  if (Screen* s = Find(movie)) s->texts.clear(), s->deep_texts.clear(), s->pictures.clear();
}
void PesHud::set_image(const String& movie, const String& clip, const String& image) { if (Screen* s = Find(movie)) s->images[FromGd(clip)] = FromGd(image); }
Error PesHud::set_picture(const String& movie, const String& clip, const String& path, const String& in) {
  Screen* s = Find(movie);
  if (!s) return ERR_DOES_NOT_EXIST;
  if (const auto known = files_.find(FromGd(path)); known != files_.end()) {
    if (known->second.is_null()) return ERR_FILE_NOT_FOUND;
    s->pictures[KeyOf(in, clip)] = known->second;
    return OK;
  }
  files_[FromGd(path)] = {};  // asked for once, also when the install lacks it
  std::string why;
  const auto file = library_->vfs().Read(FromGd(path), &why);
  if (!file) return ERR_FILE_NOT_FOUND;
  PackedByteArray bytes;
  bytes.resize(int64_t(file->size()));
  std::copy(file->begin(), file->end(), bytes.ptrw());
  Ref<Image> image;
  image.instantiate();
  const Error err = path.ends_with(".dds") ? image->load_dds_from_buffer(bytes) : image->load_png_from_buffer(bytes);
  if (err != OK) return err;
  const Ref<ImageTexture> texture = ImageTexture::create_from_image(image);
  files_[FromGd(path)] = texture;
  s->pictures[KeyOf(in, clip)] = texture;
  return OK;
}
void PesHud::set_colour(const String& movie, const String& clip, const Color& colour) { if (Screen* s = Find(movie)) s->colours[FromGd(clip)] = colour; }
void PesHud::set_gauge(const String& movie, const String& clip, double part, const Color& colour) {
  if (Screen* s = Find(movie)) s->gauges[FromGd(clip)] = {CLAMP(part, 0.0, 1.0), colour};
}
void PesHud::set_tag(const String& name, const String& text, const Vector2& middle, double scale) {
  if (text.is_empty()) tags_.erase(FromGd(name));
  // PES draws a name over a man white whatever colour its tags give it on the plate.
  else tags_[FromGd(name)] = {{ToGd(pes::afp::Plain(FromGd(text))), 1, scale, kMatchBold, Color(1, 1, 1)}, middle};
}
void PesHud::set_dots(const String& movie, const PackedVector2Array& places, const PackedColorArray& colours, const Vector2& ball) {
  Screen* s = Find(movie);
  if (!s || places.size() != colours.size()) return;
  s->dots = places;
  s->dot_colours = colours;
  s->ball = ball;
}

bool PesHud::has_image(const String& image) const {
  const Loaded* holder;
  return !shared_.empty() && FindRegion(*shared_.front(), FromGd(image), &holder);
}

const pes::afp::Region* PesHud::FindRegion(const Loaded& from, const std::string& image, const Loaded** holder) const {
  std::string name = image;
  std::replace(name.begin(), name.end(), '_', '-');
  *holder = &from;
  auto region = from.data.regions.find(name);
  for (size_t i = 0; region == (*holder)->data.regions.end(); ++i) {
    if (i == shared_.size()) return nullptr;
    *holder = shared_[i];
    region = (*holder)->data.regions.find(name);
  }
  return &region->second;
}

void PesHud::DrawImage(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) const {
  const Loaded* holder;
  const pes::afp::Region* const region = FindRegion(from, image, &holder);
  if (!region) return;
  const auto& r = *region;
  const auto at_cut = holder->cuts.find(&r);
  if (at_cut == holder->cuts.end()) return;  // no sheet, or no area
  Cut& own = at_cut->second;
  if (own.texture.is_null()) own.texture = ImageTexture::create_from_image(own.image), own.image.unref();
  RenderingServer* server = RenderingServer::get_singleton();
  server->canvas_item_add_set_transform(item, at);
  server->canvas_item_add_texture_rect(item, Rect2(Point2(), own.size), own.texture->get_rid(), false, colour);
}

double PesHud::TextWidth(const Face& face, const std::string& utf8) const {
  const auto icons = faces_.find(kIcons);
  double width = 0;
  for (uint32_t c : pes::afp::Font::Characters(pes::afp::Plain(utf8)))
    width += face.font.Advance(c).value_or(icons == faces_.end() ? 0 : icons->second.font.Advance(c).value_or(0));
  return width;
}

void PesHud::DrawText(const RID& item, const Transform2D& at, const Size2& box, const Text& text, const Color& colour) const {
  const auto face = faces_.find(text.font);
  if (face == faces_.end()) return;
  const pes::afp::Font& font = face->second.font;
  std::map<uint32_t, Letter>& letters = face->second.letters;
  const auto icons = faces_.find(kIcons);
  RenderingServer* server = RenderingServer::get_singleton();
  const std::string utf8 = FromGd(text.text);
  const double size = text.scale * kFontUnit, width = TextWidth(face->second, utf8) * size;
  if (width <= 0) return;
  const double squeeze = std::min(1.0, box.x / width);  // PES narrows a text that is wider than its box
  const auto digit = font.Find('0');
  const double cap = digit ? digit->top * size : 0;
  double x = (box.x - width * squeeze) * text.align / 2.0;
  double base = (box.y + cap) / 2;  // INF: PES's vertical place inside the box is not decoded
  // PES sets each glyph's left edge and the base line on whole pixels (read off its pictures): a font of twice the size then
  // falls two by two into the pixels, where a letter between them comes out blurred with a pale line beside it.
  const bool upright = at.columns[0].y == 0 && at.columns[1].x == 0 && at.columns[0].x != 0 && at.columns[1].y != 0;
  const auto whole = [upright](double local, double scale, double origin) { return upright ? (std::round(origin + scale * local) - origin) / scale : local; };
  base = whole(base, at.columns[1].y, at.columns[2].y);
  for (const pes::afp::Run& run : pes::afp::Runs(utf8)) {
    const Color ink = run.colour ? Color(run.colour->r, run.colour->g, run.colour->b, run.colour->a * colour.a) : colour;
    for (uint32_t c : pes::afp::Font::Characters(run.text)) {
      auto letter = letters.find(c);
      if (letter == letters.end()) {
        auto glyph = font.Find(c);
        if (!glyph && icons != faces_.end()) glyph = icons->second.font.Find(c);
        if (!glyph) continue;
        const bool coloured = !glyph->rgba.empty();
        Letter made{{}, glyph->left - (coloured ? 0 : kLetterMargin), glyph->top + (coloured ? 0 : kLetterMargin), glyph->advance, coloured};
        if (coloured) {
          PackedByteArray pixels;
          pixels.resize(int64_t(glyph->rgba.size()));
          std::copy(glyph->rgba.begin(), glyph->rgba.end(), pixels.ptrw());
          made.image = ImageTexture::create_from_image(Image::create_from_data(glyph->width, glyph->height, false, Image::FORMAT_RGBA8, pixels));
        } else if (glyph->width > 0 && glyph->height > 0) {
          const int width = glyph->width + 2 * kLetterMargin, height = glyph->height + 2 * kLetterMargin;
          PackedByteArray pixels;
          pixels.resize(int64_t(width) * height * 2);
          uint8_t* to = pixels.ptrw();
          for (int i = 0; i < width * height; ++i) to[2 * i] = 255, to[2 * i + 1] = 0;
          for (int y = 0; y < glyph->height; ++y)
            for (int x = 0; x < glyph->width; ++x)
              to[2 * ((y + kLetterMargin) * width + x + kLetterMargin) + 1] = glyph->coverage[size_t(y) * glyph->width + x];
          made.image = ImageTexture::create_from_image(Image::create_from_data(width, height, false, Image::FORMAT_LA8, pixels));
        }
        letter = letters.emplace(c, made).first;
      }
      const Letter& l = letter->second;
      if (l.image.is_valid()) {
        server->canvas_item_add_set_transform(item, at);
        const int margin = l.coloured ? 0 : kLetterMargin;  // `left` counts the image's clear rim in
        const double left = x + (l.left + margin) * size * squeeze;  // a narrowed text keeps its own places: rounding thins its strokes
        const double edge = (squeeze < 1 ? left : whole(left, at.columns[0].x, at.columns[2].x)) - margin * size * squeeze;
        server->canvas_item_add_texture_rect(
            item, Rect2(real_t(edge), real_t(base - l.top * size), real_t(l.image->get_width() * size * squeeze), real_t(l.image->get_height() * size)),
            l.image->get_rid(), false, l.coloured ? Color(1, 1, 1, ink.a) : ink);
      }
      x += l.advance * size * squeeze;
    }
  }
}

PesHud::~PesHud() {
  if (RenderingServer* server = RenderingServer::get_singleton())
    for (const RID& item : items_) server->free_rid(item);
}

void PesHud::NextItem(Pen& pen, const Rect2* mask) {
  RenderingServer* server = RenderingServer::get_singleton();
  if (pen.used == items_.size()) items_.push_back(server->canvas_item_create());
  pen.item = items_[pen.used++];
  server->canvas_item_clear(pen.item);
  server->canvas_item_set_parent(pen.item, pen.parent);
  server->canvas_item_set_draw_index(pen.item, int32_t(pen.used));
  server->canvas_item_set_clip(pen.item, mask != nullptr);
  server->canvas_item_set_custom_rect(pen.item, mask != nullptr, mask ? *mask : Rect2());
}

void PesHud::ClearRest(const Pen& pen) {
  for (size_t i = pen.used; i < items_.size(); ++i) RenderingServer::get_singleton()->canvas_item_clear(items_[i]);
}

void PesHud::draw(const RID& canvas_item, const Transform2D& stage) {
  Pen pen{canvas_item, 0, {}, stage};
  NextItem(pen, nullptr);
  std::optional<Rect2> window;
  for (const auto& [name, screen] : screens_) {
    const Transform2D base = stage * T(screen->place);
    Vector2 half, centre;
    bool dots_drawn = screen->dots.is_empty() || !screen->dot_player;
    for (const Player::Drawn& d : screen->player->Draw()) {
      if (d.multiply.a <= 0) continue;  // ponytail: the added colour is not drawn (a canvas item has none); only flashes use it
      std::optional<Rect2> lies_in;
      if (d.window) lies_in = base.xform(Rect2(d.window->left, d.window->top, d.window->right - d.window->left, d.window->bottom - d.window->top));
      if (lies_in && !lies_in->has_area()) continue;
      if (lies_in != window) NextItem(pen, lies_in ? &*lies_in : nullptr), window = lies_in;
      const RID item = pen.item;
      Transform2D at = base * T(d.matrix);
      Color colour = C(d.multiply);
      const Text* text = nullptr;
      const std::string* image = d.image;
      bool ball = false;
      for (size_t i = 0; i < d.path.size(); ++i) {
        const std::string* clip = d.path[i];
        if (const Text* t = Entry(screen->texts, d.path, i)) text = t;
        if (const auto to = screen->images.find(*clip); to != screen->images.end()) image = &to->second;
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
        if (const Ref<Texture2D>* picture = d.path.empty() ? nullptr : Entry(screen->pictures, d.path, d.path.size() - 1)) {
          RenderingServer::get_singleton()->canvas_item_add_set_transform(item, at);
          RenderingServer::get_singleton()->canvas_item_add_texture_rect(item, Rect2(Point2(), size), (*picture)->get_rid(), false, colour);
          continue;
        }
        if (!d.path.empty() && *d.path.back() == "field_xywh") {  // the pitch on the radar
          half = Vector2(d.matrix.a * d.width, d.matrix.d * d.height) / 2;
          centre = Vector2(d.matrix.tx, d.matrix.ty) + half;
          if (half.x <= 0) dots_drawn = true;
        } else if (text) {  // the clip's rectangle is stretched to the text's box; the letters are not
          Transform2D plain = base * T({1, 0, 0, 1, d.matrix.tx, d.matrix.ty});
          DrawText(item, plain, Size2(size.x * d.matrix.a, size.y * d.matrix.d), *text, colour * text->colour);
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
  if (window) NextItem(pen, nullptr);
  const auto tag_face = faces_.find(kMatchBold);
  for (const auto& [name, tag] : tags_) {
    if (tag_face == faces_.end()) break;
    const Size2 box(real_t(pes::afp::NameTagRoom(tag_face->second.font.Width(FromGd(tag.text.text)) * tag.text.scale * kFontUnit)), 0);
    const Vector2 corner = tag.middle - box / 2;
    for (const Vector2& edge : {Vector2(-1, 0), Vector2(1, 0), Vector2(0, -1), Vector2(0, 1)})
      DrawText(pen.item, stage * Transform2D(0, corner + edge), box, tag.text, Color(0, 0, 0, 0.5));
    DrawText(pen.item, stage * Transform2D(0, corner), box, tag.text, Color(1, 1, 1));
  }
  ClearRest(pen);
}

}  // namespace godot
