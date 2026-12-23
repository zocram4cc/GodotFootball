#pragma once

#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "gdext/pes_library.hpp"
#include "pes/afp.hpp"

namespace godot {

// PES's HUD movies on a canvas item, in the coordinates PES lays them out in (a stage of 1920 x 1080). A screen is named by its movie.
class PesHud : public RefCounted {
  GDCLASS(PesHud, RefCounted)

 public:
  Error open(const Ref<PesLibrary>& library, const String& font);  // the font every text of the HUD is set in
  // movie of container, placed where the layout file has `place`.
  Error add_screen(const String& container, const String& movie, const String& layout, const String& place);

  void play(const String& movie, const String& label, const String& in = "");  // in: only inside the clip of this name
  void finish(const String& movie);  // the end of what runs, at once
  void advance(int frames);          // 1/60 s each

  // What the program writes into a named clip. text: with align 0 left, 1 centre, 2 right and the text's scale.
  void set_text(const String& movie, const String& clip, const String& text, int align, double scale);
  void set_image(const String& movie, const String& clip, const String& image);  // "": hidden
  Error set_picture(const String& movie, const String& clip, const String& path);  // a PNG of the install, over the clip's rectangle
  void set_colour(const String& movie, const String& clip, const Color& colour);
  void set_gauge(const String& movie, const String& clip, double part, const Color& colour);  // fills the clip's rectangle from the left, on black
  // A text of its own at a place of the stage, over the screens, with a dark edge. "" takes it away.
  void set_tag(const String& name, const String& text, const Vector2& middle, double scale);
  // The radar: places from -1 to 1 along the pitch's length and width.
  void set_dots(const String& movie, const PackedVector2Array& places, const PackedColorArray& colours, const Vector2& ball);

  void draw(const RID& canvas_item, const Transform2D& stage) const;

 protected:
  static void _bind_methods();

 private:
  struct Loaded {
    pes::afp::Container data;
    std::vector<Ref<ImageTexture>> sheets;
  };
  struct Text { String text; int align; double scale; };
  struct Screen {
    const Loaded* from = nullptr;
    pes::afp::Matrix place;
    std::unique_ptr<pes::afp::Player> player;
    std::map<std::string, Text> texts;
    std::map<std::string, std::string> images;
    std::map<std::string, Color> colours;
    std::map<std::string, std::pair<double, Color>> gauges;
    std::map<std::string, Ref<ImageTexture>> pictures;
    pes::afp::Movie dot;
    std::unique_ptr<pes::afp::Player> dot_player;
    PackedVector2Array dots;
    PackedColorArray dot_colours;
    Vector2 ball;
  };
  const Loaded* Load(const String& path);
  Screen* Find(const String& movie);
  void DrawImage(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) const;
  void DrawText(const RID& item, const Transform2D& at, const Size2& box, const Text& text, const Color& colour) const;

  Ref<PesLibrary> library_;
  std::optional<pes::afp::Font> font_;
  struct Letter { Ref<ImageTexture> image; int left, top, advance; };
  mutable std::map<uint32_t, Letter> letters_;
  struct Tag { Text text; Vector2 middle; };
  std::map<std::string, Tag> tags_;
  std::map<std::string, std::unique_ptr<Loaded>> containers_;
  std::vector<std::pair<std::string, std::unique_ptr<Screen>>> screens_;  // drawn in this order
};

}  // namespace godot
