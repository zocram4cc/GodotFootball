#include "gdext/pes_menu.hpp"

#include <algorithm>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "gdext/pes_film.hpp"

namespace godot {

using pes::afp::Player;

namespace {

const std::string kMaskStart = "mask_start", kMaskEnd = "mask_end";
const char* const kParts = "common/menu/system/cmnPartsComposite.bin";
const std::string kMotion = "cmnFrameAnime";
constexpr int kFirstLine = 22, kLineHeight = 45;  // of a help text, on the stage; INF: measured on PES 2017's, no frame of 2021 shows one
const Vector2 kMiddle(960, 540);  // of the stage: where that movie's pages rest

Transform2D Moved(const std::map<std::string, Shift>& moved, const Player::Drawn& d) {
  Transform2D at = T(d.matrix);
  for (size_t i = 0; !moved.empty() && i < d.path.size(); ++i)
    if (const Shift* shift = Entry(moved, d.path, i)) {
      at.columns[2] += shift->by;
      at.columns[0] *= shift->stretch;
      break;
    }
  return at;
}

bool Lies(const std::vector<const std::string*>& path, const std::string& clip, const std::string& in) {
  auto from = path.begin();
  if (!in.empty()) from = std::find_if(path.begin(), path.end(), [&](const std::string* p) { return *p == in; });
  return std::any_of(from, path.end(), [&](const std::string* p) { return *p == clip; });
}

}  // namespace

PesMenu::~PesMenu() {
  if (RenderingServer* server = RenderingServer::get_singleton())
    for (const RID& item : items_) server->free_rid(item);
}

void PesMenu::_bind_methods() {
  ClassDB::bind_method(D_METHOD("add_film", "film", "container", "movie", "place"), &PesMenu::add_film, DEFVAL(Vector2()));
  ClassDB::bind_method(D_METHOD("add_film_in", "host", "clip", "in", "film", "container", "movie", "stretched"), &PesMenu::add_film_in);
  ClassDB::bind_method(D_METHOD("show_film", "film", "shown"), &PesMenu::show_film);
  ClassDB::bind_method(D_METHOD("turn_film", "film", "motion"), &PesMenu::turn_film);
  ClassDB::bind_method(D_METHOD("move_clip", "film", "clip", "by", "in", "stretch"), &PesMenu::move_clip, DEFVAL(""), DEFVAL(1.0));
  ClassDB::bind_method(D_METHOD("hold_clip", "film", "clip", "in", "part"), &PesMenu::hold_clip);
  ClassDB::bind_method(D_METHOD("set_texture", "film", "clip", "texture", "in"), &PesMenu::set_texture, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("set_marks", "film", "clip", "in", "image", "places"), &PesMenu::set_marks);
  ClassDB::bind_method(D_METHOD("paint_shapes", "film"), &PesMenu::paint_shapes);
  ClassDB::bind_method(D_METHOD("set_sheet", "film", "clip", "container", "in"), &PesMenu::set_sheet, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("stand_film", "film", "label"), &PesMenu::stand_film);
  ClassDB::bind_method(D_METHOD("space_lines", "film", "clip", "height"), &PesMenu::space_lines);
  ClassDB::bind_method(D_METHOD("roll_text", "film", "clip", "in"), &PesMenu::roll_text, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("text_width", "text", "font", "scale"), &PesMenu::text_width);
  ClassDB::bind_method(D_METHOD("box_of", "film", "clip", "in"), &PesMenu::box_of, DEFVAL(""));
  ClassDB::bind_method(D_METHOD("draw_menu", "canvas_item", "stage"), &PesMenu::draw_menu);
}

Error PesMenu::Make(const String& film, const String& container, const String& movie) {
  if (library_.is_null()) return ERR_UNCONFIGURED;
  if (Find(film)) return ERR_ALREADY_EXISTS;
  const Loaded* from = Load(container);
  if (!from) return ERR_CANT_OPEN;
  const auto found = from->data.movies.find(FromGd(movie));
  if (found == from->data.movies.end()) return ERR_DOES_NOT_EXIST;
  auto screen = std::make_unique<Screen>();
  screen->from = from;
  screen->player = std::make_unique<Player>(found->second);
  screens_.emplace_back(FromGd(film), std::move(screen));
  films_[FromGd(film)].size = Size2(found->second.width, found->second.height);
  return OK;
}

Error PesMenu::add_film(const String& film, const String& container, const String& movie, const Vector2& place) {
  const Error error = Make(film, container, movie);
  if (error != OK) return error;
  Find(film)->place = {1, 0, 0, 1, place.x, place.y};
  roots_.push_back(FromGd(film));
  return OK;
}

Error PesMenu::add_film_in(const String& host, const String& clip, const String& in, const String& film, const String& container, const String& movie, bool stretched) {
  const auto to = films_.find(FromGd(host));
  if (to == films_.end()) return ERR_DOES_NOT_EXIST;
  const Error error = Make(film, container, movie);
  if (error == OK) to->second.guests[KeyOf(in, clip)].push_back({FromGd(film), stretched});
  return error;
}

void PesMenu::show_film(const String& film, bool shown) {
  if (const auto found = films_.find(FromGd(film)); found != films_.end()) found->second.shown = shown;
}

void PesMenu::turn_film(const String& film, const String& motion) {
  const auto found = films_.find(FromGd(film));
  const Loaded* const from = library_.is_null() ? nullptr : Load(kParts);
  if (found == films_.end() || !from) return;
  const auto movie = from->data.movies.find(kMotion);
  if (movie == from->data.movies.end()) return;
  Film& f = found->second;
  f.motion = std::make_unique<Player>(movie->second);
  f.part = FromGd(motion);
  f.shown = true;
  Follow(f);
}

// The four motions of that movie run around for ever; one is over when its page has come to its place or has faded.
void PesMenu::Follow(Film& film) {
  for (const Player::Drawn& d : film.motion->Draw()) {
    if (d.path.empty() || *d.path.front() != film.part) continue;
    film.off = Vector2(d.matrix.tx, d.matrix.ty) - kMiddle;
    film.fade = d.multiply.a;
  }
}

void PesMenu::advance(int frames) {
  frames_ += frames;
  for (; frames > 0; --frames) {
    PesHud::advance(1);
    for (auto& [name, film] : films_) {
      if (!film.motion) continue;
      film.motion->Advance();
      Follow(film);
      const bool comes = film.part.ends_with("In");
      if (film.fade != (comes ? 1.f : 0.f)) continue;
      film.shown = comes;
      film.motion = nullptr;
      film.off = {};
      film.fade = 1;
    }
  }
}

void PesMenu::move_clip(const String& film, const String& clip, const Vector2& by, const String& in, double stretch) {
  if (const auto found = films_.find(FromGd(film)); found != films_.end()) found->second.moved[KeyOf(in, clip)] = {by, real_t(stretch)};
}

void PesMenu::hold_clip(const String& film, const String& clip, const String& in, double part) {
  if (Screen* const screen = Find(film)) screen->player->Hold(FromGd(clip), FromGd(in), float(part));
}

void PesMenu::paint_shapes(const String& film) {
  if (Screen* screen = Find(film)) screen->paints_shapes = true;
}

void PesMenu::set_marks(const String& film, const String& clip, const String& in, const String& image, const PackedVector2Array& places) {
  if (Screen* screen = Find(film)) screen->marks[KeyOf(in, clip)] = {FromGd(image), places};
}

void PesMenu::set_texture(const String& film, const String& clip, const Ref<Texture2D>& texture, const String& in) {
  Screen* const screen = Find(film);
  if (!screen) return;
  if (texture.is_valid()) screen->pictures[KeyOf(in, clip)] = texture;
  else screen->pictures.erase(KeyOf(in, clip));
}

Error PesMenu::set_sheet(const String& film, const String& clip, const String& container, const String& in) {
  Screen* const screen = Find(film);
  if (!screen) return ERR_DOES_NOT_EXIST;
  auto [own, first] = files_.try_emplace(FromGd(container));
  if (first) {
    const Loaded* from = Load(container);
    if (!from || from->data.regions.empty()) return ERR_CANT_OPEN;
    const auto& r = from->data.regions.begin()->second;
    if (const Ref<Image>& sheet = from->sheets[size_t(r.sheet)]; sheet.is_valid())
      own->second = ImageTexture::create_from_image(sheet->get_region(Rect2i(r.left, r.top, r.right - r.left, r.bottom - r.top)));
  }
  if (own->second.is_null()) return ERR_CANT_OPEN;
  screen->pictures[KeyOf(in, clip)] = own->second;
  return OK;
}

double PesMenu::text_width(const String& text, int font, double scale) const {
  const auto face = faces_.find(font);
  return face == faces_.end() ? 0 : TextWidth(face->second, FromGd(text)) * scale * kFontUnit;
}

void PesMenu::roll_text(const String& film, const String& clip, const String& in) {
  if (const auto found = films_.find(FromGd(film)); found != films_.end()) found->second.rolling[KeyOf(in, clip)] = {String(), 0};
}

void PesMenu::stand_film(const String& film, const String& label) {
  if (Screen* const screen = Find(film)) screen->player->Stand(FromGd(label));
}

void PesMenu::space_lines(const String& film, const String& clip, double height) {
  if (const auto found = films_.find(FromGd(film)); found != films_.end()) found->second.line_heights[FromGd(clip)] = height;
}

// PES's text node (0x140E48BF0, 0x140E49BB0) writes the text twice with five spaces between and moves it left until the second stands where the first
// began, once. A text only a little wider than its box is narrowed instead (0x140915D10).
void PesMenu::DrawRolling(Pen& pen, const Rect2& box, const Text& text, const Color& colour, Roll& roll) {
  constexpr double kFilm_hz = 60, kWaits_s = 1.65, kSpeed = 60;  // 0x140E48728, 0x140E4872F
  constexpr double kNarrowed = 45;                               // 0x142619690 * 0x142591140
  constexpr char kGap[] = "     ";
  if (roll.text != text.text) roll = {text.text, frames_};
  const double width = text_width(text.text, text.font, text.scale);
  if (width <= box.size.x + kNarrowed) {
    DrawText(pen.item, pen.stage * Transform2D(0, box.position), box.size, text, colour);
    return;
  }
  const double way = width + text_width(kGap, text.font, text.scale);
  const double gone = std::max(0.0, double(frames_ - roll.since) / kFilm_hz - kWaits_s) * kSpeed;
  Text whole = text;
  whole.align = 0;
  const Rect2 cut = pen.stage.xform(box);
  NextItem(pen, &cut);
  for (const double at : {gone < way ? -gone : 0.0, gone < way ? way - gone : way})
    if (at < box.size.x)
      DrawText(pen.item, pen.stage * Transform2D(0, box.position + Vector2(real_t(at), 0)), Size2(real_t(width), box.size.y), whole, colour);
  NextItem(pen, nullptr);
}

const PesHud::Screen* PesMenu::Showing(const std::string& film) const {
  const auto known = films_.find(film);
  if (known == films_.end() || !known->second.shown) return nullptr;
  for (const auto& [name, screen] : screens_)
    if (name == film) return screen.get();
  return nullptr;
}

void PesMenu::NextItem(Pen& pen, const Rect2* mask) {
  RenderingServer* server = RenderingServer::get_singleton();
  if (pen.used == items_.size()) items_.push_back(server->canvas_item_create());
  pen.item = items_[pen.used++];
  server->canvas_item_clear(pen.item);
  server->canvas_item_set_parent(pen.item, pen.parent);
  server->canvas_item_set_draw_index(pen.item, int32_t(pen.used));
  server->canvas_item_set_clip(pen.item, mask != nullptr);
  server->canvas_item_set_custom_rect(pen.item, mask != nullptr, mask ? *mask : Rect2());
}

// The picture's shape alone, to be drawn in any colour.
Ref<Texture2D> PesMenu::WhiteOf(const Ref<Image>& shape) {
  if (shape->is_compressed()) shape->decompress();
  shape->convert(Image::FORMAT_RGBA8);
  for (int y = 0; y < shape->get_height(); ++y)
    for (int x = 0; x < shape->get_width(); ++x) shape->set_pixel(x, y, Color(1, 1, 1, shape->get_pixel(x, y).a));
  return ImageTexture::create_from_image(shape);
}

void PesMenu::DrawShape(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) {
  const Loaded* holder;
  const pes::afp::Region* const region = FindRegion(from, image, &holder);
  if (!region) return;
  const auto& r = *region;
  const Rect2i cut(r.left, r.top, r.right - r.left, r.bottom - r.top);
  const auto [own, first] = shapes_.try_emplace(&r);
  if (const Ref<Image>& sheet = holder->sheets[size_t(r.sheet)]; first && sheet.is_valid() && cut.has_area()) {
    own->second = WhiteOf(sheet->get_region(cut));
  }
  if (own->second.is_null()) return;
  RenderingServer* server = RenderingServer::get_singleton();
  server->canvas_item_add_set_transform(item, at);
  server->canvas_item_add_texture_rect(item, Rect2(Point2(), cut.size), own->second->get_rid(), false, colour);
}

void PesMenu::DrawFilm(Pen& pen, const std::string& film, const Transform2D& at, const Color& colour) {
  const Screen* const screen = Showing(film);
  if (!screen) return;
  const Film& own = films_.at(film);
  const auto& guests = own.guests;
  RenderingServer* server = RenderingServer::get_singleton();
  const Transform2D base = at * T(screen->place).translated(own.off);
  const Color shade(colour.r, colour.g, colour.b, colour.a * own.fade);
  for (const Player::Drawn& d : screen->player->Draw()) {
    const Transform2D within = Moved(own.moved, d), here = base * within;
    const Rect2 box(Point2(), Size2(d.width, d.height));
    if (!d.image && !d.path.empty()) {
      const std::string& name = *d.path.back();
      if (name.starts_with(kMaskStart)) {
        const Rect2 mask = here.xform(box);
        NextItem(pen, &mask);
        continue;
      }
      if (name.starts_with(kMaskEnd)) {
        NextItem(pen, nullptr);
        continue;
      }
    }
    Color ink = shade * C(d.multiply);
    if (ink.a <= 0) continue;
    const Text* text = nullptr;
    const std::string* image = d.image;
    for (size_t i = 0; i < d.path.size(); ++i) {
      if (const Text* t = Entry(screen->texts, d.path, i)) text = t;
      if (const Text* t = DeepEntry(screen->deep_texts, d.path, i)) text = t;
      if (const std::string* other = Entry(screen->images, d.path, i)) image = other;
      if (const Color* c = Entry(screen->colours, d.path, i)) ink *= *c;
    }
    if (d.image) {
      // ponytail: an added colour counts only where nothing is multiplied; no menu film mixes the two.
      const bool shape = d.multiply.r == 0 && d.multiply.g == 0 && d.multiply.b == 0;
      if (shape) DrawShape(pen.item, here, *screen->from, *image, Color(d.add.r, d.add.g, d.add.b, ink.a));
      else if (!image->empty()) DrawImage(pen.item, here, *screen->from, *image, ink);
      continue;
    }
    if (screen->paints_shapes && d.fill.a > 0) {  // a shape with a colour of its own, as the greens of the play area
      server->canvas_item_add_set_transform(pen.item, here);
      server->canvas_item_add_rect(pen.item, box, Color(d.fill.r * d.multiply.r + d.add.r, d.fill.g * d.multiply.g + d.add.g, d.fill.b * d.multiply.b + d.add.b, d.fill.a * ink.a));
    }
    if (d.path.empty()) {  // a rectangle of the film's own: seen when it is coloured, as the bars beside the game plan's instructions
      if (d.multiply.r != 0 || d.multiply.g != 0 || d.multiply.b != 0) continue;
      server->canvas_item_add_set_transform(pen.item, here);
      server->canvas_item_add_rect(pen.item, box, Color(d.add.r, d.add.g, d.add.b, ink.a));
      continue;
    }
    if (const std::vector<Guest>* guests_here = Entry(guests, d.path, d.path.size() - 1)) {
      const Transform2D corner = base * Transform2D(0, within.get_origin());
      for (const Guest& guest : *guests_here) {
        const Size2 size = films_.at(guest.film).size;
        DrawFilm(pen, guest.film, guest.stretched ? here * Transform2D(d.width / size.x, 0, 0, d.height / size.y, 0, 0) : corner, ink);
      }
    }
    if (const Screen::Marks* marks = Entry(screen->marks, d.path, d.path.size() - 1)) {
      const Loaded* holder;
      if (const pes::afp::Region* region = FindRegion(*screen->from, marks->image, &holder)) {
        const Vector2 half(float(region->right - region->left) / 2, float(region->bottom - region->top) / 2);
        for (const Vector2& place : marks->places)  // the image at its own size, whatever the clip's rectangle is stretched by
          DrawImage(pen.item, Transform2D(0, base.get_scale(), 0, here.xform(box.position + place * box.size) - base.basis_xform(half)), *screen->from, marks->image, ink);
      }
    }
    if (const Ref<Texture2D>* picture = Entry(screen->pictures, d.path, d.path.size() - 1)) {
      Ref<Texture2D> shown = *picture;
      if (d.multiply.r == 0 && d.multiply.g == 0 && d.multiply.b == 0) {  // recoloured, as a chosen button's icon
        const auto [own, first] = whites_.try_emplace(shown->get_instance_id());
        if (const Ref<Image> image = first ? shown->get_image() : Ref<Image>(); image.is_valid()) own->second = WhiteOf(image);
        if (own->second.is_valid()) shown = own->second, ink = Color(d.add.r, d.add.g, d.add.b, ink.a);
      }
      server->canvas_item_add_set_transform(pen.item, here);
      server->canvas_item_add_texture_rect(pen.item, box, shown->get_rid(), false, ink);
    } else if (text) {  // the clip's rectangle is stretched to the text's box; the letters are not
      // A film may colour its texts; a text with a colour of its own keeps that.
      const Color white(1, 1, 1);
      const Color letters = text->colour == white ? Color(ink.r + d.add.r, ink.g + d.add.g, ink.b + d.add.b, ink.a) : Color(text->colour, ink.a * text->colour.a);
      const Rect2 on_stage = (pen.stage.affine_inverse() * here).xform(box);
      const PackedStringArray lines = text->text.split("\n");
      if (lines.size() == 1) {
        Roll* roll = nullptr;
        for (size_t i = 0; i < d.path.size() && !roll; ++i) roll = const_cast<Roll*>(Entry(films_.at(film).rolling, d.path, i));
        if (roll) DrawRolling(pen, on_stage, *text, letters, *roll);
        else DrawText(pen.item, pen.stage * Transform2D(0, on_stage.position), on_stage.size, *text, letters);
        continue;
      }
      const double* own_height = Entry(own.line_heights, d.path, d.path.size() - 1);
      const double line_height = own_height ? *own_height : kLineHeight;
      for (int64_t i = 0; i < lines.size(); ++i) {  // a help text: from the top of its box, broken by who set it
        Text line = *text;
        line.text = lines[i];
        const Vector2 corner = on_stage.position + Vector2(0, real_t(kFirstLine + line_height * double(i)));
        DrawText(pen.item, pen.stage * Transform2D(0, corner), Size2(std::max<real_t>(on_stage.size.x, real_t(text_width(line.text, line.font, line.scale))), real_t(line_height)), line,
                 letters);
      }
    }
  }
}

void PesMenu::draw_menu(const RID& canvas_item, const Transform2D& stage) {
  Pen pen{canvas_item, 0, {}, stage};
  NextItem(pen, nullptr);
  for (const std::string& film : roots_) DrawFilm(pen, film, stage, Color(1, 1, 1));
  for (size_t i = pen.used; i < items_.size(); ++i) RenderingServer::get_singleton()->canvas_item_clear(items_[i]);
}

bool PesMenu::FindBox(const std::string& film, const Transform2D& at, const std::string& of, const std::string& clip, const std::string& in, Rect2& box) const {
  const Screen* const screen = Showing(film);
  if (!screen) return false;
  const Film& own = films_.at(film);
  const auto& guests = own.guests;
  const Transform2D base = at * T(screen->place);
  bool found = false;
  for (const Player::Drawn& d : screen->player->Draw()) {
    const Transform2D within = Moved(own.moved, d);
    if (d.image || d.path.empty()) continue;
    if (film == of && Lies(d.path, clip, in)) {
      const Rect2 here = (base * within).xform(Rect2(Point2(), Size2(d.width, d.height)));
      box = found ? box.merge(here) : here;
      found = true;
    }
    if (const std::vector<Guest>* guests_here = Entry(guests, d.path, d.path.size() - 1))
      for (const Guest& guest : *guests_here)
        if (!guest.stretched && FindBox(guest.film, base * Transform2D(0, within.get_origin()), of, clip, in, box)) return true;
  }
  return found;
}

Rect2 PesMenu::box_of(const String& film, const String& clip, const String& in) const {
  Rect2 box;
  for (const std::string& root : roots_)
    if (FindBox(root, Transform2D(), FromGd(film), FromGd(clip), FromGd(in), box)) return box;
  return Rect2();
}

}  // namespace godot
