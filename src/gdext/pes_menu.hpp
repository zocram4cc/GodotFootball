#pragma once

#include "gdext/pes_hud.hpp"

namespace godot {

struct Shift { Vector2 by; real_t stretch; };  // of a clip from its place

// PES's menu films on a canvas item. Unlike the HUD's, most of them are layouts: empty rectangles by name, which PES fills with other films (a list
// in the page, a plate behind a row), texts and pictures. A film goes by a name of its own here, since one is shown many times. Texts, pictures,
// labels: PesHud's functions, with that name.
class PesMenu : public PesHud {
  GDCLASS(PesMenu, PesHud)

 public:
  ~PesMenu();
  // The movie of container as `film`, its corner at `place` of the stage; drawn in this order.
  Error add_film(const String& film, const String& container, const String& movie, const Vector2& place = Vector2());
  // The movie as `film`, in the rectangle `clip` (inside the clip `in`) of the film `host`. stretched: to that rectangle, as PES's plates are;
  // else at its corner in its own size.
  Error add_film_in(const String& host, const String& clip, const String& in, const String& film, const String& container, const String& movie, bool stretched);
  // A text that rolls through its clip when it is much wider, cut at its edges. Told again, or with another text, it begins anew.
  void roll_text(const String& film, const String& clip, const String& in = "");
  void space_lines(const String& film, const String& clip, double height);  // of a text of several lines; else as in a help box
  void show_film(const String& film, bool shown);  // with the films in it
  // A page comes ("frameIn", "returnIn") or goes ("frameOut", "returnOut") as PES moves its pages: by cmnFrameAnime. Gone, it is not shown.
  void turn_film(const String& film, const String& motion);
  // A clip from where the movie has it, stretched along x: how PES widens a selector and fills a gauge.
  void move_clip(const String& film, const String& clip, const Vector2& by, const String& in = "", double stretch = 1);
  void hold_clip(const String& film, const String& clip, const String& in, double part);  // right inside `in`: at this part of its time, as PES's stars
  void stand_film(const String& film, const String& label);  // stays at this label of the movie's own
  void advance(int frames) override;
  void set_marks(const String& film, const String& clip, const String& in, const String& image, const PackedVector2Array& places);  // an image of the textures at each place
  void paint_shapes(const String& film);
  void set_texture(const String& film, const String& clip, const Ref<Texture2D>& texture, const String& in = "");  // in the clip's rectangle; null: none
  Error set_sheet(const String& film, const String& clip, const String& container, const String& in = "");  // the one picture of a container without a movie
  double text_width(const String& text, int font, double scale) const;  // on the stage
  // Where a clip's rectangle stands now, on the stage; empty when it does not. For the mouse.
  Rect2 box_of(const String& film, const String& clip, const String& in = "") const;
  void draw_menu(const RID& canvas_item, const Transform2D& stage);

 protected:
  static void _bind_methods();

 private:
  struct Guest { std::string film; bool stretched; };
  struct Roll { String text; int64_t since; };  // in `frames_`
  struct Film {
    std::map<std::string, std::vector<Guest>> guests;  // by the clip whose rectangle they stand in, the first undermost
    bool shown = true;
    Size2 size;  // the movie's
    std::map<std::string, Shift> moved;  // clips
    std::map<std::string, Roll> rolling;  // texts, by their clips
    std::map<std::string, double> line_heights;
    std::unique_ptr<pes::afp::Player> motion;
    std::string part;  // the clip of cmnFrameAnime that moves it
    Vector2 off;       // where that has it now, from its place
    float fade = 1;
  };
  void Follow(Film& film);
  struct Pen {  // PES cuts what lies between a mask's start and its end to the mask's rectangle: a canvas item of its own does that
    RID parent;
    size_t used = 0;
    RID item;
    Transform2D stage;
  };
  Error Make(const String& film, const String& container, const String& movie);
  const Screen* Showing(const std::string& film) const;
  void NextItem(Pen& pen, const Rect2* mask);
  void DrawFilm(Pen& pen, const std::string& film, const Transform2D& at, const Color& colour);
  bool FindBox(const std::string& film, const Transform2D& at, const std::string& of, const std::string& clip, const std::string& in, Rect2& box) const;

  // The shape of a film's own picture in one colour: how PES recolours, by a multiplied colour of nothing and an added one.
  void DrawShape(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour);

  void DrawRolling(Pen& pen, const Rect2& box, const Text& text, const Color& colour, Roll& roll);
  int64_t frames_ = 0;

  std::map<const pes::afp::Region*, Ref<ImageTexture>> shapes_;
  static Ref<Texture2D> WhiteOf(const Ref<Image>& shape);
  std::map<uint64_t, Ref<Texture2D>> whites_;  // of set pictures, by their number
  std::map<std::string, Film> films_;
  std::vector<std::string> roots_;
  std::vector<RID> items_;
};

}  // namespace godot
