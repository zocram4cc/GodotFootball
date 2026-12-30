// PES's menu and HUD movies: Konami's AFP containers (docs/ports/pes-port-MatchHud.md 3). A container ("TXP2", big-endian) holds texture
// sheets, the named regions cut from them, and one movie ("AP2") per screen: clips on timelines, as in Flash.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace pes::afp {

struct Matrix {  // x' = a x + c y + tx, y' = b x + d y + ty
  float a = 1, b = 0, c = 0, d = 1, tx = 0, ty = 0;
};
Matrix operator*(const Matrix& outer, const Matrix& inner);
struct Box {
  float left = 0, top = 0, right = 0, bottom = 0;
};

struct Colour {
  float r = 1, g = 1, b = 1, a = 1;
};
inline constexpr Colour kNoAdd = {0, 0, 0, 0};

struct Sheet {
  enum class Format { kRgba8, kDxt1, kDxt5 } format = Format::kRgba8;
  int width = 0, height = 0;
  std::vector<uint8_t> pixels;  // RGBA8, or little-endian blocks
};
struct Region {
  int sheet = 0;
  float left = 0, top = 0, right = 0, bottom = 0;  // pixels of the sheet
};

struct Placement {  // one PLACE_OBJECT, or a removal
  bool remove = false, update = false;
  int cuts_to = 0;  // a mask, not painted itself: what lies above it is seen only inside its rectangle, up to this depth. 0: no mask
  int depth = 0, object = 0;
  int source = -1;  // the id of a clip, an image or a shape
  std::string name;
  std::optional<Matrix> matrix;
  std::optional<Colour> multiply, add;
};
struct Clip {
  std::vector<std::vector<Placement>> frames;
  std::map<std::string, int> labels;
  // The clips' scripts hold nothing but stops: on frame 0, before each label, and on the last one. Without labels a clip loops.
  // INF: a clip whose first label begins with '_' does not stop on frame 0: PES never plays such a label (the line-up's _uniform_show), the men come in by it.
  bool StopsAt(int frame) const;
};
struct Movie {
  int width = 0, height = 0;
  Clip root;
  std::map<int, Clip> clips;
  std::map<int, std::string> images;  // the region's name
  struct Shape {
    float width = 0, height = 0;
    Colour fill{0, 0, 0, 0};
  };
  std::map<int, Shape> shapes;  // plain rectangles; a clear one marks the place of a text or a value
  const Clip* ClipWith(const std::string& child) const;  // the clip that holds a child of this name, for the ones the program attaches
};

struct Container {
  std::vector<Sheet> sheets;
  std::map<std::string, Region> regions;
  std::map<std::string, Movie> movies;
};
// file: as the install holds it (WESYS-packed or not).
std::optional<Container> LoadContainer(std::span<const uint8_t> file, std::string* error);

// One showing of a movie.
class Player {
 public:
  explicit Player(const Movie& movie);

  void Play(const std::string& label, const std::string& in = "");  // every clip that has the label (inside the clip `in`) runs from it
  void Finish();                        // straight to the end of what runs
  void Stand(const std::string& label);  // the movie itself stays at its label, where it has no stop of its own
  void Hold(const std::string& clip, const std::string& in, float part);  // the clips of that name right inside `in` stand at this part of their time: PES's gauges
  void Advance();                       // one frame (1/60 s)

  struct Drawn {
    const std::string* image = nullptr;  // a region's name, or null: a plain rectangle of width and height
    float width = 0, height = 0;
    Colour fill{0, 0, 0, 0};  // the rectangle's own colour; most are clear and only mark a place
    std::vector<const std::string*> path;  // the names of the clips it lies in, the outermost first
    Matrix matrix;
    Colour multiply, add;
    std::optional<Box> window;  // it lies under masks: seen only in here, in the movie's pixels
  };
  std::vector<Drawn> Draw() const;  // back to front

 private:
  struct Node;
  struct Child {
    Placement placed;
    std::unique_ptr<Node> node;
  };
  struct Node {
    const Clip* clip = nullptr;
    int frame = 0;
    bool playing = false;
    std::map<int, Child> children;  // by depth
  };
  std::unique_ptr<Node> Make(const Clip& clip) const;
  void Hold(Node& node, const std::string& name, const std::string& clip, const std::string& in, float part) const;
  void Go(Node& node, int frame) const;
  bool Advance(Node& node) const;
  void Play(Node& node, const std::string& label, const std::string& in) const;
  // The rectangle around what a mask shows; none when it holds a picture, whose size the movie does not know.
  // ponytail: a slanted mask cuts to the upright rectangle around it.
  std::optional<Box> Around(const Child& mask, const Matrix& matrix) const;
  void Draw(const Node& node, const Matrix& matrix, const Colour& multiply, const Colour& add, const std::optional<Box>& window,
            std::vector<const std::string*>& path, std::vector<Drawn>& out) const;

  const Movie& movie_;
  std::unique_ptr<Node> root_;
};

// A bitmap font (common/menu/font/*_fnt.bin, "WFNT"): 4 bits of coverage a pixel, or pictures of their own colours (ext_fnt.bin: the pad's buttons, arrows).
struct Glyph {
  int width = 0, height = 0, left = 0, top = 0, advance = 0;  // top: above the base line
  std::vector<uint8_t> coverage;                              // 0 to 255, width * height; empty when it has colours
  std::vector<uint8_t> rgba;
};
// A text may carry colours and buttons of the pad. The byte 0x11, 'c' and eight hexadecimal digits, RRGGBBAA, colour what follows. INF: read off the
// names of the install's players ("fc94afFF" before "Pink Fluffy Leader"). The byte 0x11, 'j' and a letter are a button, which Runs writes as its
// glyph in ext_fnt.bin (afp_font.cpp). PES's own reader of the tags is not decoded.
struct Run {
  std::string text;
  std::optional<Colour> colour;  // none: the text's own
};
std::vector<Run> Runs(const std::string& text);
std::string Plain(const std::string& text);  // without the tags
// The room PES gives a name over a man, `natural` wide on its stage: a name's node, 216 wide, shown at 0.75, or at 1.5 for a
// name of 256 pixels of its texture and more (0x1420DC6A0). A wider name is narrowed into it.
double NameTagRoom(double natural);

class Font {
 public:
  static std::optional<Font> Load(std::span<const uint8_t> file, std::string* error);
  std::optional<Glyph> Find(uint32_t utf8) const;  // the character's UTF-8 bytes, the last one lowest
  static std::vector<uint32_t> Characters(const std::string& text);
  std::optional<int> Advance(uint32_t utf8) const;
  int Width(const std::string& text) const;  // the sum of the advances, tags left out

 private:
  std::vector<uint8_t> data_;
  std::map<uint32_t, uint32_t> records_;
  bool coloured_ = false;
  const uint8_t* RecordOf(uint32_t utf8) const;
};

}  // namespace pes::afp
