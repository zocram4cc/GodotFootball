#pragma once

#include <godot_cpp/classes/image.hpp>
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
  ~PesHud() override;
  static constexpr int kIcons = -1;  // our number for the font of coloured pictures, which the texts of every other font may hold
  static constexpr int kMatchBold = 21;  // PES's number for the font of its scoreboard and plates
  void open(const Ref<PesLibrary>& library);
  Error add_textures(const String& container);  // pictures that the movies of every screen may use
  bool has_image(const String& image) const;  // among the textures added
  Error preload(const String& container);       // read and cut before a screen of it shows: add_screen then takes no time
  Error add_font(int number, const String& path);
  // movie of container, placed where the layout file has `place`; with no layout file, as it was drawn.
  Error add_screen(const String& container, const String& movie, const String& layout, const String& place);

  void remove_screen(const String& movie);

  void play(const String& movie, const String& label, const String& in = "");  // in: only inside the clip of this name
  void finish(const String& movie);  // the end of what runs, at once
  virtual void advance(int frames);          // 1/60 s each

  // What the program writes into a named clip; in: only where it lies in the clip of this name. text: with align 0 left, 1 centre,
  // 2 right and the text's scale.
  void set_text(const String& movie, const String& clip, const String& text, int align, double scale, int font = kMatchBold, const String& in = "",
                const Color& colour = Color(1, 1, 1));
  void set_image(const String& movie, const String& clip, const String& image);  // "": hidden
  Error set_picture(const String& movie, const String& clip, const String& path, const String& in = "");  // a PNG of the install, over the clip's rectangle
  void clear_fields(const String& movie);  // its texts and pictures
  void set_colour(const String& movie, const String& clip, const Color& colour);
  void set_gauge(const String& movie, const String& clip, double part, const Color& colour);  // fills the clip's rectangle from the left, on black
  // A text of its own at a place of the stage, over the screens, with a dark edge. "" takes it away.
  void set_tag(const String& name, const String& text, const Vector2& middle, double scale);
  // The radar: places from -1 to 1 along the pitch's length and width.
  void set_dots(const String& movie, const PackedVector2Array& places, const PackedColorArray& colours, const Vector2& ball);

  void draw(const RID& canvas_item, const Transform2D& stage);

 protected:
  static void _bind_methods();

 protected:  // PesMenu draws with them
  struct Pen {  // what a mask leaves only a part of is cut by a canvas item of its own
    RID parent;
    size_t used = 0;
    RID item;
    Transform2D stage;
  };
  void NextItem(Pen& pen, const Rect2* mask);
  void ClearRest(const Pen& pen);  // the items an earlier picture used and this one does not
  struct Cut { Ref<Image> image; Ref<ImageTexture> texture; Size2 size; };  // the texture is made when the region is first drawn
  struct Loaded {
    pes::afp::Container data;
    std::vector<Ref<Image>> sheets;
    mutable std::map<const pes::afp::Region*, Cut> cuts;  // each region of the sheets
  };
  struct Text { String text; int align; double scale; int font; Color colour; };
  struct Screen {
    const Loaded* from = nullptr;
    pes::afp::Matrix place;
    std::unique_ptr<pes::afp::Player> player;
    std::map<std::string, Text> texts;
    std::map<std::string, Text> deep_texts;  // "outer/inner/clip": where the name of one clip around it does not say which
    std::map<std::string, std::string> images;
    std::map<std::string, Color> colours;
    std::map<std::string, std::pair<double, Color>> gauges;
    std::map<std::string, Ref<Texture2D>> pictures;
    struct Marks {
      std::string image;
      PackedVector2Array places;  // 0 to 1 of the clip's rectangle
    };
    std::map<std::string, Marks> marks;
    // A menu film's rectangles with a colour of their own are painted only where asked: PES's program hides some (the game plan's area panels, a
    // "fullHDChecker" in the settings' list), and which was compared with its pictures for the individual records alone.
    bool paints_shapes = false;
    pes::afp::Movie dot;
    std::unique_ptr<pes::afp::Player> dot_player;
    PackedVector2Array dots;
    PackedColorArray dot_colours;
    Vector2 ball;
  };
  const Loaded* Load(const String& path);
  static void CutRegions(Loaded& of);
  Screen* Find(const String& movie);
  // Where a film's picture lies: on its own container's sheets or on the shared ones.
  const pes::afp::Region* FindRegion(const Loaded& from, const std::string& image, const Loaded** holder) const;
  void DrawImage(const RID& item, const Transform2D& at, const Loaded& from, const std::string& image, const Color& colour) const;
  void DrawText(const RID& item, const Transform2D& at, const Size2& box, const Text& text, const Color& colour) const;

  Ref<PesLibrary> library_;
  struct Letter { Ref<ImageTexture> image; int left, top, advance; bool coloured; };
  struct Face {
    pes::afp::Font font;
    mutable std::map<uint32_t, Letter> letters;
  };
  std::map<int, Face> faces_;
  double TextWidth(const Face& face, const std::string& utf8) const;  // font pixels
  std::map<std::string, Ref<ImageTexture>> files_;  // the pictures read so far
  struct Tag { Text text; Vector2 middle; };
  std::map<std::string, Tag> tags_;
  std::map<std::string, std::unique_ptr<Loaded>> containers_;
  std::vector<const Loaded*> shared_;
  std::vector<std::pair<std::string, std::unique_ptr<Screen>>> screens_;  // drawn in this order
  std::vector<RID> items_;
};

}  // namespace godot
