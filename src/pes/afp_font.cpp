// PES's bitmap fonts (WFNT), and the colour tags in the texts they draw.
#include <algorithm>
#include <charconv>
#include <iterator>
#include <stdexcept>

#include "pes/afp.hpp"
#include "pes/afp_bytes.hpp"

namespace pes::afp {

constexpr size_t kGlyphRecord = 16;
constexpr uint32_t kFontMagic = 0x544E4657;  // "WFNT"

std::optional<Font> Font::Load(std::span<const uint8_t> file, std::string* error) try {
  Font font;
  font.data_ = Unpack(file);
  const Bytes f{font.data_};
  if (f.u32(0) != kFontMagic) throw std::runtime_error("no WFNT");
  const int bits = f.u8(8);
  if (bits != 4 && bits != 32) throw std::runtime_error("the font holds neither 4 nor 32 bits a pixel");
  font.coloured_ = bits == 32;
  const size_t count = f.u32(12), records = f.u32(20);
  for (size_t i = 0; i < count; ++i) font.records_[f.u32(records + kGlyphRecord * i)] = uint32_t(records + kGlyphRecord * i);
  return font;
} catch (const std::runtime_error& e) {
  if (error) *error = e.what();
  return std::nullopt;
}

const uint8_t* Font::RecordOf(uint32_t utf8) const {
  const auto at = records_.find(utf8);
  return at == records_.end() ? nullptr : data_.data() + at->second;
}

std::optional<Glyph> Font::Find(uint32_t utf8) const {
  const uint8_t* r = RecordOf(utf8);
  if (!r) return std::nullopt;
  Glyph g{r[6], r[7], int8_t(r[8]), r[9], r[10], {}, {}};
  const size_t from = Bytes{data_}.u32(size_t(r - data_.data()) + 12), row = coloured_ ? size_t(g.width) * 4 : size_t(g.width + 1) / 2;
  if (from + row * size_t(g.height) > data_.size()) return std::nullopt;
  if (coloured_) {
    g.rgba.assign(data_.begin() + ptrdiff_t(from), data_.begin() + ptrdiff_t(from + row * size_t(g.height)));
    return g;
  }
  g.coverage.resize(size_t(g.width) * size_t(g.height));
  for (int y = 0; y < g.height; ++y)
    for (int x = 0; x < g.width; ++x) {
      const uint8_t pair = data_[from + row * size_t(y) + size_t(x) / 2];
      g.coverage[size_t(y) * size_t(g.width) + size_t(x)] = uint8_t((x & 1 ? pair & 0xF : pair >> 4) * 0x11);  // the high half is the left pixel
    }
  return g;
}

std::vector<Run> Runs(const std::string& text) {
  constexpr char kTag[] = "\x11" "c";
  constexpr char kWidthTag[] = "\x11" "w";  // and two digits, before "Play Area" (0xA0036): PES shows no letters of it; what it does is not known
  constexpr char kButtonTag[] = "\x11" "j";  // and a letter: a button of the pad, as PES's replay bar names them
  // By letter from 'a', the glyph of ext_fnt.bin; none where no text of PES's has shown what it is. INF: which button is which, by the names of the
  // replay bar's fields (text_select, text_option, text_circle ...) and what the buttons do there.
  constexpr const char* kButtons[] = {"\uE009", "\uE008", "\uE002", "\uE000", "\uE001", "\uE003", "\uE006", "\uE004", "\uE007", "\uE005", "", "", "", "\uE00A"};
  constexpr size_t kTagStart = 2, kDigits = 8, kWidthDigits = 2, kButtonLetters = 1;
  constexpr float kFull = 255;
  std::vector<Run> runs(1);
  for (size_t i = 0; i < text.size();) {
    uint32_t rgba = 0;
    const char *from = text.data() + i + kTagStart, *to = from + kDigits;
    if (text.compare(i, kTagStart, kTag) == 0 && i + kTagStart + kDigits <= text.size() && std::from_chars(from, to, rgba, 16).ptr == to) {
      const auto part = [&](int shift) { return float(rgba >> shift & 0xFF) / kFull; };
      if (!runs.back().text.empty()) runs.emplace_back();
      runs.back().colour = Colour{part(24), part(16), part(8), part(0)};
      i += kTagStart + kDigits;
    } else if (text.compare(i, kTagStart, kButtonTag) == 0 && i + kTagStart < text.size() && size_t(text[i + kTagStart] - 'a') < std::size(kButtons)) {
      runs.back().text += kButtons[text[i + kTagStart] - 'a'];
      i += kTagStart + kButtonLetters;
    } else if (text.compare(i, kTagStart, kWidthTag) == 0) {
      i += kTagStart + kWidthDigits;
    } else {
      runs.back().text += text[i++];
    }
  }
  return runs;
}

std::string Plain(const std::string& text) {
  std::string plain;
  for (const Run& run : Runs(text)) plain += run.text;
  return plain;
}

double NameTagRoom(double natural) {
  constexpr double kNode = 216, kTexture = 256, kShown = 0.75;
  return std::min(natural, kNode * (natural < kTexture * kShown ? kShown : 2 * kShown));
}

std::vector<uint32_t> Font::Characters(const std::string& text) {
  std::vector<uint32_t> out;
  for (size_t i = 0; i < text.size();) {
    const uint8_t first = uint8_t(text[i]);
    const size_t bytes = first < 0x80 ? 1 : first < 0xE0 ? 2 : first < 0xF0 ? 3 : 4;
    uint32_t c = 0;
    for (size_t k = 0; k < bytes && i + k < text.size(); ++k) c = c << 8 | uint8_t(text[i + k]);
    out.push_back(c);
    i += bytes;
  }
  return out;
}

std::optional<int> Font::Advance(uint32_t utf8) const {
  const uint8_t* r = RecordOf(utf8);
  return r ? std::optional<int>(r[10]) : std::nullopt;
}

int Font::Width(const std::string& text) const {
  int width = 0;
  for (uint32_t c : Characters(Plain(text))) width += Advance(c).value_or(0);
  return width;
}

}  // namespace pes::afp
