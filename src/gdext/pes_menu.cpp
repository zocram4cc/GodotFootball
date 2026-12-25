#include "gdext/pes_menu.hpp"

#include <algorithm>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/core/class_db.hpp>

#include "gdext/pes_film.hpp"

namespace godot {

using pes::afp::Player;

namespace {

const std::string kMaskStart = "mask_start", kMaskEnd = "mask_end";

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
  if (error == OK) to->second.guests[KeyOf(in, clip)] = {FromGd(film), stretched};
  return error;
}

void PesMenu::show_film(const String& film, bool shown) {
  if (const auto found = films_.find(FromGd(film)); found != films_.end()) found->second.shown = shown;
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

void PesMenu::DrawShape(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) {
  std::string name = image;
  std::replace(name.begin(), name.end(), '_', '-');
  const auto found = from.data.regions.find(name);
  if (found == from.data.regions.end()) return;
  const auto& r = found->second;
  const Rect2i cut(r.left, r.top, r.right - r.left, r.bottom - r.top);
  const auto [own, first] = shapes_.try_emplace(&r);
  if (const Ref<Image>& sheet = from.sheets[size_t(r.sheet)]; first && sheet.is_valid() && cut.has_area()) {
    const Ref<Image> shape = sheet->get_region(cut);
    shape->convert(Image::FORMAT_RGBA8);
    for (int y = 0; y < cut.size.y; ++y)
      for (int x = 0; x < cut.size.x; ++x) shape->set_pixel(x, y, Color(1, 1, 1, shape->get_pixel(x, y).a));
    own->second = ImageTexture::create_from_image(shape);
  }
  if (own->second.is_null()) return;
  RenderingServer* server = RenderingServer::get_singleton();
  server->canvas_item_add_set_transform(item, at);
  server->canvas_item_add_texture_rect(item, Rect2(Point2(), cut.size), own->second->get_rid(), false, colour);
}

void PesMenu::DrawFilm(Pen& pen, const std::string& film, const Transform2D& at, const Color& colour) {
  const Screen* const screen = Showing(film);
  if (!screen) return;
  const auto& guests = films_.at(film).guests;
  RenderingServer* server = RenderingServer::get_singleton();
  const Transform2D base = at * T(screen->place);
  for (const Player::Drawn& d : screen->player->Draw()) {
    const Transform2D here = base * T(d.matrix);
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
    Color ink = colour * C(d.multiply);
    if (ink.a <= 0) continue;
    const Text* text = nullptr;
    const std::string* image = d.image;
    for (size_t i = 0; i < d.path.size(); ++i) {
      if (const Text* t = Entry(screen->texts, d.path, i)) text = t;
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
    if (d.path.empty()) continue;
    if (const Guest* guest = Entry(guests, d.path, d.path.size() - 1)) {
      const Transform2D corner = base * Transform2D(0, Vector2(d.matrix.tx, d.matrix.ty));
      const Size2 size = films_.at(guest->film).size;
      DrawFilm(pen, guest->film, guest->stretched ? here * Transform2D(d.width / size.x, 0, 0, d.height / size.y, 0, 0) : corner, ink);
    }
    if (const Ref<ImageTexture>* picture = Entry(screen->pictures, d.path, d.path.size() - 1)) {
      server->canvas_item_add_set_transform(pen.item, here);
      server->canvas_item_add_texture_rect(pen.item, box, (*picture)->get_rid(), false, ink);
    } else if (text) {  // the clip's rectangle is stretched to the text's box; the letters are not
      const Rect2 on_stage = (pen.stage.affine_inverse() * here).xform(box);
      DrawText(pen.item, pen.stage * Transform2D(0, on_stage.position), on_stage.size, *text, ink * text->colour);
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
  const auto& guests = films_.at(film).guests;
  const Transform2D base = at * T(screen->place);
  bool found = false;
  for (const Player::Drawn& d : screen->player->Draw()) {
    if (d.image || d.path.empty()) continue;
    if (film == of && Lies(d.path, clip, in)) {
      const Rect2 here = (base * T(d.matrix)).xform(Rect2(Point2(), Size2(d.width, d.height)));
      box = found ? box.merge(here) : here;
      found = true;
    }
    const Guest* guest = Entry(guests, d.path, d.path.size() - 1);
    if (guest && !guest->stretched && FindBox(guest->film, base * Transform2D(0, Vector2(d.matrix.tx, d.matrix.ty)), of, clip, in, box)) return true;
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
