#include "pes_match_popups.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "pes_state.hpp"

namespace {

constexpr uint64_t kMenuSlot = 0x1436F9B38, kMenuScreens = 0x58;      // match2D::Screen::Manager*
constexpr uint64_t kFirstScreen = 0x1108, kScreensEnd = 0x1228;       // its screens, one pointer each; the world's models follow
constexpr uint64_t kScoreboard = 0x1118, kPlateLeft = 0x11A8, kPlateRight = 0x11B0;  // pes::MatchHud has these
constexpr uint64_t kScreenState = 0x08, kScreenMovie = 0x10;          // match2D::Screen::Base: 0 made, 1 off, 2 coming, 3 on, 4 going
constexpr uint32_t kComing = 2, kGoing = 4;
// menusystem's nodes. NodeRoot and NodeDuplicate hold their named children in maps by kind (std::map<std::string, Node*>): of the nine at
// +0xA0, the eighth has the texts and pictures and the ninth the duplicates; the others hold other things.
constexpr uint64_t kRootType = 0x1427BAE88, kDuplicateType = 0x1427CBE98, kTextType = 0x1427B5260, kEmblemType = 0x1427CF6E8;
// More containers: a node's children lie in a vector of Node* (0x140E8DE20 looks a name up in it). The scoreboard, the match card and the line-up
// keep everything in one window; the line-up's men are choices on two pages. Texts, pictures and duplicates are in each one's own maps.
constexpr uint64_t kWindowType = 0x1427B6490, kPageType = 0x1427B8D60, kChoiceType = 0x1427CB508, kChildren = 0x170, kChildrenEnd = 0x178;
constexpr uint64_t kNodeName = 0x18, kFieldMap = 0x110, kDuplicateMap = 0x120;
constexpr uint64_t kLeft = 0x0, kParent = 0x8, kRight = 0x10, kIsNil = 0x19, kValue = 0x40;  // MSVC's tree
constexpr uint64_t kTextStyle = 0x98, kTextDrawn = 0xA8, kStyleScale = 0x04, kStyleFont = 0x10, kStyleAlign = 0x14, kDrawnText = 0x38,
                   kDrawnColour = 0xAC;
// NodeRectLoaderTex (0x1427C2AF8, a `banner`) is none of these: it has 0xC8 bytes and hands its picture's path to the renderer's movie (0x140E90650)
// without keeping it.
// The nodes that load any other picture (NodeRectPlayerImage, NodeRectEmblemCompe): the request they keep at +0x140 has the
// path at +0x28 (0x140E5D130, 0x140E5B510).
constexpr uint64_t kPlayerImageType = 0x1427BFFB8, kCompetitionType = 0x1427C2858, kLoadedPicture = 0x168;
constexpr char kPictures[] = "cpk_dat/common/render/", kCompetitionCrests[] = "symbol/emblemLc/";
constexpr uint64_t kEmblemPicture = 0xE8;  // std::string: the picture's file name, without its extension (both kinds of crest)

enum { RCX = 1, RDX = 2 };  // PesState::gpr, in the CPU's order

struct Played {
  std::string movie;  // the node's address is used again by the next screen
  std::vector<pes::PopupLabel> labels;
};
std::map<uint64_t, Played> g_played;  // by the root
int g_frame = 0;

template <class T>
T At(uint64_t va) {
  T v;
  std::memcpy(&v, reinterpret_cast<const void*>(va), sizeof v);
  return v;
}

std::string String(uint64_t at) {  // MSVC's std::string
  const uint64_t size = At<uint64_t>(at + 0x10), from = At<uint64_t>(at + 0x18) < 0x10 ? at : At<uint64_t>(at);
  return std::string(reinterpret_cast<const char*>(from), size);
}

template <size_t N>
void Put(char (&to)[N], const std::string& text) {  // cut between characters
  size_t size = std::min(text.size(), N - 1);
  while (size < text.size() && size > 0 && (uint8_t(text[size]) & 0xC0) == 0x80) --size;
  std::memcpy(to, text.data(), size);
  to[size] = 0;
}

void Record(uint64_t root, const std::string& in, const char* label) {
  if (!root || !label) return;
  Played& played = g_played[root];
  if (const std::string movie = String(root + kNodeName); played.movie != movie) played = {movie, {}};
  pes::PopupLabel now;
  now.frame = uint32_t(g_frame);
  Put(now.in, in);
  Put(now.label, label);
  std::erase_if(played.labels, [&](const pes::PopupLabel& l) { return !std::strcmp(l.label, now.label) && !std::strcmp(l.in, now.in); });
  if (played.labels.size() == size_t(pes::kPopupLabels)) played.labels.erase(played.labels.begin());
  played.labels.push_back(now);
}

std::vector<uint64_t> ContainersIn(uint64_t holder) {
  std::vector<uint64_t> found;
  for (uint64_t at = At<uint64_t>(holder + kChildren); at < At<uint64_t>(holder + kChildrenEnd); at += 8)
    if (const uint64_t node = At<uint64_t>(at))
      if (const uint64_t type = At<uint64_t>(node); type == kWindowType || type == kPageType || type == kChoiceType) found.push_back(node);
  return found;
}

// The clip a container's texts and labels lie in: a window's are the movie's own.
std::string ClipOf(uint64_t node) { return At<uint64_t>(node) == kWindowType ? "" : String(node + kNodeName); }

class Reader {
 public:
  explicit Reader(pes::MatchPopups& out) : out_(out) {}

  void Read(int screen, uint64_t holder, const std::string& in) {
    for (const uint64_t map : {kFieldMap, kDuplicateMap})
      if (const uint64_t head = At<uint64_t>(holder + map)) Walk(screen, At<uint64_t>(head + kParent), in);
    if (At<uint64_t>(holder) == kDuplicateType) return;
    for (const uint64_t node : ContainersIn(holder)) Read(screen, node, ClipOf(node));
  }

 private:
  void Walk(int screen, uint64_t at, const std::string& in) {
    if (At<uint8_t>(at + kIsNil)) return;
    Walk(screen, At<uint64_t>(at + kLeft), in);
    if (const uint64_t node = At<uint64_t>(at + kValue)) Add(screen, node, in);
    Walk(screen, At<uint64_t>(at + kRight), in);
  }
  void Add(int screen, uint64_t node, const std::string& in) {
    const uint64_t type = At<uint64_t>(node);
    if (type == kDuplicateType) return Read(screen, node, String(node + kNodeName));
    pes::PopupField field;
    std::string text;
    if (type == kTextType) {
      const uint64_t style = At<uint64_t>(node + kTextStyle), drawn = At<uint64_t>(node + kTextDrawn);
      const char* shown = style && drawn ? At<const char*>(drawn + kDrawnText) : nullptr;
      if (!shown) return;
      text = shown;
      field.kind = pes::PopupField::kText;
      field.scale = At<float>(style + kStyleScale);
      field.font = uint8_t(At<uint32_t>(style + kStyleFont));
      std::memcpy(field.colour, reinterpret_cast<const void*>(drawn + kDrawnColour), sizeof field.colour);
      field.align = uint8_t(At<uint32_t>(style + kStyleAlign));
    } else if (type == kEmblemType) {
      text = String(node + kEmblemPicture);
      field.kind = pes::PopupField::kPicture;
    } else if (type == kPlayerImageType || type == kCompetitionType) {
      text = String(node + (type == kCompetitionType ? kEmblemPicture : kLoadedPicture));
      if (text.starts_with(kPictures)) text.erase(0, sizeof kPictures - 1);
      if (type == kCompetitionType && !text.empty()) text = kCompetitionCrests + text + ".png";
      field.kind = pes::PopupField::kFile;
    }
    if (text.empty() || text == " ") return;  // PES blanks a text with a space
    if (out_.fields == pes::kPopupFields) {
      static bool told = false;
      if (!told) std::fprintf(stderr, "pes_match: frame %d: the popups have more texts than a MatchFrame holds\n", g_frame);
      told = true;
      return;
    }
    field.screen = uint8_t(screen);
    Put(field.in, in);
    Put(field.name, String(node + kNodeName));
    Put(field.text, text);
    out_.field[out_.fields++] = field;
  }

  pes::MatchPopups& out_;
};

}  // namespace

void SetPopupFrame(int frame) { g_frame = frame; }

// play(label, run) of a root, a duplicate, a window, a page and a choice.
void __real_play(PesState& s) __asm__("__real__Z16pes_fn_140E5A870R8PesState");
void __wrap_play(PesState& s) __asm__("__wrap__Z16pes_fn_140E5A870R8PesState");
void __real_play_in(PesState& s) __asm__("__real__Z16pes_fn_140E8FAF0R8PesState");
void __wrap_play_in(PesState& s) __asm__("__wrap__Z16pes_fn_140E8FAF0R8PesState");
void __real_play_window(PesState& s) __asm__("__real__Z16pes_fn_140E508C0R8PesState");
void __wrap_play_window(PesState& s) __asm__("__wrap__Z16pes_fn_140E508C0R8PesState");
void __real_play_page(PesState& s) __asm__("__real__Z16pes_fn_140E534E0R8PesState");
void __wrap_play_page(PesState& s) __asm__("__wrap__Z16pes_fn_140E534E0R8PesState");
void __real_play_choice(PesState& s) __asm__("__real__Z16pes_fn_140E8E920R8PesState");
void __wrap_play_choice(PesState& s) __asm__("__wrap__Z16pes_fn_140E8E920R8PesState");
void __wrap_play(PesState& s) {
  Record(s.gpr[RCX], "", reinterpret_cast<const char*>(s.gpr[RDX]));
  __real_play(s);
}

namespace {
// The root a duplicate lies in: the one a screen shows whose tree holds it.
bool Holds(uint64_t holder, uint64_t wanted);
bool HoldsBelow(uint64_t at, uint64_t wanted) {
  if (At<uint8_t>(at + kIsNil)) return false;
  const uint64_t node = At<uint64_t>(at + kValue);
  return node == wanted || (node && Holds(node, wanted)) || HoldsBelow(At<uint64_t>(at + kLeft), wanted) ||
         HoldsBelow(At<uint64_t>(at + kRight), wanted);
}
bool Holds(uint64_t holder, uint64_t wanted) {
  const uint64_t head = At<uint64_t>(holder + kDuplicateMap);
  if (head && HoldsBelow(At<uint64_t>(head + kParent), wanted)) return true;
  if (At<uint64_t>(holder) == kDuplicateType) return false;
  for (const uint64_t node : ContainersIn(holder))
    if (node == wanted || Holds(node, wanted)) return true;
  return false;
}

struct Shown { uint32_t state; uint64_t root; };
std::vector<Shown> Popups() {
  std::vector<Shown> found;
  const uint64_t menu = At<uint64_t>(kMenuSlot), screens = menu ? At<uint64_t>(menu + kMenuScreens) : 0;
  if (!screens) return found;
  for (uint64_t slot = kFirstScreen; slot < kScreensEnd; slot += 8) {
    if (slot == kScoreboard || slot == kPlateLeft || slot == kPlateRight) continue;
    const uint64_t screen = At<uint64_t>(screens + slot), root = screen ? At<uint64_t>(screen + kScreenMovie) : 0;
    if (root && At<uint64_t>(root) == kRootType) found.push_back({At<uint32_t>(screen + kScreenState), root});
  }
  return found;
}
}  // namespace

void RecordIn(PesState& s) {
  const uint64_t node = s.gpr[RCX];
  for (const Shown& popup : Popups())
    if (Holds(popup.root, node)) Record(popup.root, ClipOf(node), reinterpret_cast<const char*>(s.gpr[RDX]));
}
void __wrap_play_in(PesState& s) { RecordIn(s), __real_play_in(s); }
void __wrap_play_window(PesState& s) { RecordIn(s), __real_play_window(s); }
void __wrap_play_page(PesState& s) { RecordIn(s), __real_play_page(s); }
void __wrap_play_choice(PesState& s) { RecordIn(s), __real_play_choice(s); }

void ReadPopups(pes::MatchPopups& out) {
  out = {};
  const std::vector<Shown> popups = Popups();
  std::erase_if(g_played, [&](const auto& p) { return std::none_of(popups.begin(), popups.end(), [&](const Shown& s) { return s.root == p.first; }); });
  Reader reader(out);
  for (const Shown& popup : popups) {
    if (popup.state < kComing || popup.state > kGoing || out.screens == pes::kPopupScreens) continue;
    pes::PopupScreen& screen = out.screen[out.screens];
    Put(screen.movie, String(popup.root + kNodeName));
    if (const auto played = g_played.find(popup.root); played != g_played.end())
      for (const pes::PopupLabel& label : played->second.labels) screen.label[screen.labels++] = label;
    reader.Read(out.screens, popup.root, "");
    ++out.screens;
  }
}
