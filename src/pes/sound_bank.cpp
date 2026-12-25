// The @UTF and AFS2 layouts are CRI's; the HCA decoding steps were learnt from clHCA (vgmstream).
#include "pes/sound_bank.hpp"

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <memory>
#include <numbers>

namespace pes {
namespace {

uint32_t Be(const uint8_t* p, int bytes) {
  uint32_t v = 0;
  for (int i = 0; i < bytes; ++i) v = v << 8 | p[i];
  return v;
}
uint32_t Le(const uint8_t* p, int bytes) {
  uint32_t v = 0;
  for (int i = bytes; i-- > 0;) v = v << 8 | p[i];
  return v;
}

constexpr int kUtfInt32 = 4, kUtfString = 0xA, kUtfData = 0xB;
constexpr uint8_t kUtfSizes[] = {1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8, 16};
constexpr uint8_t kUtfConstant = 0x20, kUtfPerRow = 0x40;  // a column's storage bits (0x10: it has a name)

// Cue and synth reference kinds, sequence types and the track commands this game's banks use.
constexpr uint32_t kRefWave = 1, kRefSynth = 2, kRefSequence = 3, kRefLink = 5, kRefRegion = 7;  // 7: a synth's item that plays a shared sequence
constexpr uint32_t kPlayAll = 0, kPlayInTurn = 1, kPlayRandomNoRepeat = 4, kPlaySelected = 7;
// The selector labels of an ordinary match (PES2021.acf SelectorTable: Match_Cheer, Weather).
constexpr const char* kSelected[] = {"Normal", "Fine"};
constexpr uint32_t kNoteOn = 2000, kWait = 2001, kNoteOnWithNo = 2003, kEnd = 0;  // 2003: the note and its number
// The commands that set where a wave goes: volume (hundredths), category ids, a bus send (bus, ten-thousandths).
constexpr uint32_t kCategory = 65, kVolume = 87, kBusSend = 111;
constexpr float kVolumeUnit = 0.01f, kSendUnit = 0.0001f;
constexpr uint32_t kAttack = 36, kRelease = 40;  // milliseconds, then the fade's shape
constexpr uint32_t kOverTime = 1, kVolumeGraph = 1;  // an AISAC's type, a graph's

constexpr int kSubframes = 8, kBands = 128, kBlockFrames = HcaWave::kBlockFrames;
static_assert(kBlockFrames == kSubframes * kBands);

// The first half of HCA's 128-point window; the second is -sqrt(1 - w[127 - i]^2).
constexpr float kWindow[64] = {
    0.00069053378f, 0.00197623484f, 0.00367386453f, 0.00572424009f, 0.00809670333f, 0.0107731819f, 0.0137425177f, 0.016997857f,
    0.0205352642f, 0.0243529025f, 0.0284505188f, 0.0328290947f, 0.0374906212f, 0.0424378961f, 0.0476744287f, 0.0532043017f,
    0.0590321124f, 0.0651628822f, 0.0716020092f, 0.0783552229f, 0.0854284912f, 0.0928280205f, 0.100560151f, 0.10863135f,
    0.117048122f, 0.125816986f, 0.13494435f, 0.144436508f, 0.154299513f, 0.164539129f, 0.175160721f, 0.186169162f,
    0.19756873f, 0.209362969f, 0.221554622f, 0.234145418f, 0.247135997f, 0.260525763f, 0.274312705f, 0.288493186f,
    0.303061932f, 0.318011731f, 0.333333343f, 0.349015296f, 0.365043819f, 0.381402701f, 0.398073107f, 0.415033519f,
    0.432259798f, 0.449725032f, 0.467399567f, 0.485251158f, 0.503244936f, 0.521343827f, 0.539508522f, 0.557697773f,
    0.575868905f, 0.593978047f, 0.611980557f, 0.629831433f, 0.647486031f, 0.664900243f, 0.682031155f, 0.698837578f};

// How scalefactor and noise level give a band's resolution.
constexpr uint8_t kResolutionOf[66] = {14, 14, 14, 14, 14, 14, 13, 13, 13, 13, 13, 13, 12, 12, 12, 12, 12, 12, 11, 11, 11, 11,
                                       11, 11, 10, 10, 10, 10, 10, 10, 10, 9,  9,  9,  9,  9,  9,  8,  8,  8,  8,  8,  8,  7,
                                       6,  6,  5,  4,  4,  4,  3,  3,  3,  2,  2,  2,  2,  1,  1,  1,  1,  1,  1,  1,  1,  1};
constexpr uint8_t kMaxBits[16] = {0, 2, 3, 3, 4, 4, 4, 4, 5, 6, 7, 8, 9, 10, 11, 12};

struct Bits {
  const uint8_t* data;
  size_t size, at = 0;  // in bits
  uint32_t Read(int n) {
    uint32_t v = 0;
    for (int i = 0; i < n; ++i, ++at) v = v << 1 | (at < size ? (data[at >> 3] >> (7 - (at & 7))) & 1u : 0u);
    return v;
  }
};

struct Channel {
  int type = 0;  // 0 alone, 1 the first of an intensity stereo pair, 2 the second
  int coded = 0;
  uint8_t scalefactor[kBands] = {}, resolution[kBands] = {}, intensity[kSubframes] = {};
  float gain[kBands] = {}, spectrum[kSubframes][kBands] = {}, previous[kBands] = {};
};

struct Hca {
  int channels = 0, rate = 0, blocks = 0, delay = 0, padding = 0, block_size = 0, min_resolution = 0, max_resolution = 0;
  int total_bands = 0, base_bands = 0, stereo_bands = 0, hfr_bands = 0, hfr_groups = 0;
};

// 2^((i - 63) * 53/128): a step of HCA's scalefactors.
float Step(int i) { return std::exp2(float(i - 63) * 53.0f / 128.0f); }

bool ScaleFactors(Channel& c, const Hca& h, Bits& bits) {
  const int delta_bits = int(bits.Read(3));
  if (delta_bits == 0) {
    std::memset(c.scalefactor, 0, sizeof c.scalefactor);
  } else {
    const int escape = (1 << delta_bits) - 1;
    int value = int(bits.Read(6));
    c.scalefactor[0] = uint8_t(value);
    for (int i = 1; i < c.coded; ++i) {
      if (delta_bits >= 6) {
        value = int(bits.Read(6));
      } else {
        const int delta = int(bits.Read(delta_bits));
        value = delta == escape ? int(bits.Read(6)) : value + delta - (escape >> 1);
        if (value < 0 || value > 63) return false;
      }
      c.scalefactor[i] = uint8_t(value);
    }
  }
  if (c.type == 2) {  // 15 alone: the block says nothing new
    if ((c.intensity[0] = uint8_t(bits.Read(4))) < 15)
      for (int i = 1; i < kSubframes; ++i) c.intensity[i] = uint8_t(bits.Read(4));
  } else {
    for (int i = 0; i < h.hfr_groups; ++i) c.scalefactor[kBands - h.hfr_groups + i] = uint8_t(bits.Read(6));
  }
  return true;
}

void Resolutions(Channel& c, const Hca& h, int noise) {
  for (int i = 0; i < c.coded; ++i) {
    int r = 0;
    if (const int sf = c.scalefactor[i]; sf > 0) {
      const int at = ((noise + i) >> 8) + 1 - ((5 * sf) >> 1);
      r = at < 0 ? 15 : at <= 65 ? kResolutionOf[at] : 0;
      r = std::clamp(r, h.min_resolution, h.max_resolution);
    }
    c.resolution[i] = uint8_t(r);
    const float range = r < 8 ? 2.0f / float(2 * r + 1) : 2.0f / float((1 << (r - 3)) - 1);
    c.gain[i] = std::sqrt(128.0f) * Step(c.scalefactor[i]) * range;
  }
}

void Dequantize(Channel& c, Bits& bits, float* spectrum) {
  for (int i = 0; i < c.coded; ++i) {
    const int r = c.resolution[i], width = kMaxBits[r];
    const int code = int(bits.Read(width));
    int q = 0;
    if (r > 7) {  // sign and magnitude; zero has no sign bit
      q = (code & 1) ? -(code >> 1) : code >> 1;
      if (q == 0) --bits.at;
    } else if (r > 0) {  // a prefix code over 0, 1, -1, 2, -2, ... r, -r: the first `shorter` of them take one bit less
      const int shorter = (1 << width) - 2 * r - 1;
      const int symbol = code < 2 * shorter ? code / 2 : shorter + (code - 2 * shorter);
      if (code < 2 * shorter) --bits.at;
      q = (symbol & 1) ? (symbol + 1) / 2 : -(symbol / 2);
    }
    spectrum[i] = c.gain[i] * float(q);
  }
  std::fill(spectrum + c.coded, spectrum + kBands, 0.0f);
}

// The bands above the coded ones mirror the ones below, scaled to their group's level.
void HighBands(Channel& c, const Hca& h, float* spectrum) {
  if (h.hfr_bands == 0 || c.type == 2) return;
  int high = h.base_bands + h.stereo_bands, low = high - 1;
  for (int group = 0; group < h.hfr_groups; ++group)
    for (int i = 0; i < h.hfr_bands && high < h.total_bands && low >= 0; ++i, ++high, --low) {
      const int at = std::max(0, c.scalefactor[kBands - h.hfr_groups + group] - c.scalefactor[low] + 63);
      spectrum[high] = (at > 0 ? Step(at) : 0.0f) * spectrum[low];
    }
  if (high > 0) spectrum[high - 1] = 0.0f;
}

// DCT-IV of the spectrum, windowed and overlapped with the subframe before.
void Synthesise(Channel& c, const float* spectrum, float* out) {
  static const std::array<float, kBands * kBands> cosines = [] {
    std::array<float, kBands * kBands> t{};
    for (int n = 0; n < kBands; ++n)
      for (int k = 0; k < kBands; ++k)
        t[size_t(n) * kBands + size_t(k)] = float(std::cos(std::numbers::pi / kBands * (n + 0.5) * (k + 0.5)) * std::sqrt(2.0 / kBands));
    return t;
  }();
  static const std::array<float, kBands> window = [] {
    std::array<float, kBands> w{};
    for (int i = 0; i < kBands / 2; ++i) w[size_t(i)] = kWindow[i], w[size_t(kBands - 1 - i)] = -std::sqrt(1.0f - kWindow[i] * kWindow[i]);
    return w;
  }();
  float dct[kBands] = {};
  for (int k = 0; k < kBands; ++k) {  // the table is symmetric: walked this way the compiler vectorises it
    const float* row = &cosines[size_t(k) * kBands];
    for (int n = 0; n < kBands; ++n) dct[n] += row[n] * spectrum[k];
  }
  constexpr int half = kBands / 2;
  for (int i = 0; i < half; ++i) {
    out[i] = window[size_t(i)] * dct[i + half] + c.previous[i];
    out[i + half] = window[size_t(i + half)] * dct[kBands - 1 - i] - c.previous[i + half];
    c.previous[i] = window[size_t(kBands - 1 - i)] * dct[half - 1 - i];
    c.previous[i + half] = window[size_t(half - 1 - i)] * dct[i];
  }
}

}  // namespace

struct HcaWave::State {
  Hca h;
  std::span<const uint8_t> blocks;
  std::vector<Channel> channels;
};
HcaWave::HcaWave() = default;
HcaWave::HcaWave(HcaWave&&) noexcept = default;
HcaWave& HcaWave::operator=(HcaWave&&) noexcept = default;
HcaWave::~HcaWave() = default;

bool HcaWave::Open(std::span<const uint8_t> d, std::string* error) {
  const auto fail = [&](const char* what) {
    if (error) *error = std::string("HCA: ") + what;
    return false;
  };
  if (d.size() < 8 || std::memcmp(d.data(), "HCA\0", 4) != 0) return fail("not an HCA wave");
  const size_t header = Be(&d[6], 2);
  if (header > d.size()) return fail("truncated header");
  Hca h;
  uint32_t loop_first = 0, loop_last = 0, loop_skip = 0, loop_trim = 0;
  bool loops = false;
  int tracks = 1, config = 0;
  for (size_t at = 8; at + 4 <= header;) {
    const uint8_t* p = &d[at];
    auto is = [&](const char* tag) { return std::memcmp(p, tag, 4) == 0; };
    if (is("fmt\0") && at + 16 <= header) {
      h.channels = p[4], h.rate = int(Be(p + 5, 3)), h.blocks = int(Be(p + 8, 4)), h.delay = int(Be(p + 12, 2)), h.padding = int(Be(p + 14, 2));
      at += 16;
    } else if (is("comp") && at + 16 <= header) {
      h.block_size = int(Be(p + 4, 2)), h.min_resolution = p[6], h.max_resolution = p[7];
      h.total_bands = p[10], h.base_bands = p[11], h.stereo_bands = p[12], h.hfr_bands = p[13];
      tracks = p[8], config = p[9];
      at += 16;
    } else if (is("loop") && at + 16 <= header) {
      loops = true, loop_first = Be(p + 4, 4), loop_last = Be(p + 8, 4), loop_skip = Be(p + 12, 2), loop_trim = Be(p + 14, 2);
      at += 16;
    } else if (is("ciph") && at + 6 <= header) {
      if (Be(p + 4, 2) != 0) return fail("the wave is encrypted");
      at += 6;
    } else if (is("rva\0")) {
      at += 8;
    } else {
      break;  // comm, pad: nothing the decoder needs follows
    }
  }
  // Four channels are two pairs, front and back.
  if (h.channels < 1 || h.channels == 3 || h.channels > kMaxChannels || (h.channels == 4 && (tracks != 1 || config != 0)) || h.block_size < 2 || h.total_bands > kBands || h.base_bands + h.stereo_bands > h.total_bands ||
      h.max_resolution > 15 || h.min_resolution < 1)
    return fail("a layout this decoder does not read");
  if (d.size() < header + size_t(h.blocks) * size_t(h.block_size)) return fail("truncated");
  if (h.hfr_bands) h.hfr_groups = (h.total_bands - h.base_bands - h.stereo_bands + h.hfr_bands - 1) / h.hfr_bands;
  if (h.hfr_groups > kBands - h.base_bands - h.stereo_bands) return fail("too many high frequency groups");

  state_ = std::make_unique<State>();
  state_->h = h;
  state_->blocks = d.subspan(header, size_t(h.blocks) * size_t(h.block_size));
  state_->channels.resize(size_t(h.channels));
  for (size_t i = 0; i < state_->channels.size(); ++i) {
    Channel& c = state_->channels[i];
    if (h.channels > 1 && h.stereo_bands > 0) c.type = i % 2 ? 2 : 1;
    c.coded = h.base_bands + (c.type == 2 ? 0 : h.stereo_bands);
  }
  channels = h.channels, rate = h.rate, blocks = h.blocks, delay = h.delay;
  frames = int64_t(h.blocks) * kBlockFrames - h.delay - h.padding;
  if (frames <= 0) return fail("no samples");
  loop_begin = loop_end = 0;
  if (loops) {
    loop_begin = std::clamp<int64_t>(int64_t(loop_first) * kBlockFrames + loop_skip - h.delay, 0, frames);
    loop_end = std::clamp<int64_t>(int64_t(loop_last + 1) * kBlockFrames - loop_trim - h.delay, 0, frames);
  }
  return true;
}

bool HcaWave::Block(int block, float* out) {
  Hca& h = state_->h;
  std::vector<Channel>& channels = state_->channels;
  Bits bits{&state_->blocks[size_t(block) * size_t(h.block_size)], size_t(h.block_size) * 8};
  if (bits.Read(16) != 0xFFFF) return false;  // lost sync
  const int level = int(bits.Read(9)), boundary = int(bits.Read(7));
  for (Channel& c : channels) {
    if (!ScaleFactors(c, h, bits)) return false;
    Resolutions(c, h, (level << 8) - boundary);
  }
  for (int s = 0; s < kSubframes; ++s)
    for (Channel& c : channels) Dequantize(c, bits, c.spectrum[s]);
  for (int s = 0; s < kSubframes; ++s) {
    for (Channel& c : channels) HighBands(c, h, c.spectrum[s]);
    for (size_t pair = 0; pair + 1 < channels.size(); pair += 2) {
      if (channels[pair].type != 1) continue;
      const float left = std::max(0.0f, float(14 - channels[pair + 1].intensity[s]) / 7.0f);
      for (int b = h.base_bands; b < h.total_bands; ++b) {
        channels[pair + 1].spectrum[s][b] = channels[pair].spectrum[s][b] * (2.0f - left);
        channels[pair].spectrum[s][b] *= left;
      }
    }
    for (size_t c = 0; c < channels.size(); ++c) {
      float wave[kBands];
      Synthesise(channels[c], channels[c].spectrum[s], wave);
      for (int i = 0; i < kBands; ++i) out[size_t(s * kBands + i) * channels.size() + c] = wave[i];
    }
  }
  return true;
}

// ---- the cue sheet ----

bool SoundBank::Table::Parse(std::span<const uint8_t> utf) {
  if (utf.size() < 32 || std::memcmp(utf.data(), "@UTF", 4) != 0) return false;
  bytes = utf;
  rows_at = Be(&utf[10], 2) + 8, strings_at = Be(&utf[12], 4) + 8, data_at = Be(&utf[16], 4) + 8;
  const uint32_t fields = Be(&utf[24], 2);
  row_size = Be(&utf[26], 2), rows = Be(&utf[28], 4);
  if (strings_at > utf.size() || data_at > utf.size() || uint64_t(rows_at) + uint64_t(rows) * row_size > utf.size()) return false;
  size_t at = 32;
  uint32_t in_row = 0;
  for (uint32_t i = 0; i < fields; ++i) {
    if (at + 5 > utf.size()) return false;
    Column c;
    c.type = utf[at] & 0x0F, c.storage = utf[at] & 0xF0;
    const uint32_t name = strings_at + Be(&utf[at + 1], 4);
    at += 5;
    if (c.type > 12 || name >= utf.size()) return false;
    c.name.assign(reinterpret_cast<const char*>(&utf[name]), strnlen(reinterpret_cast<const char*>(&utf[name]), utf.size() - name));
    c.at = 0;
    if (c.storage & kUtfConstant) c.at = uint32_t(at), at += kUtfSizes[c.type];
    else if (c.storage & kUtfPerRow) c.at = in_row, in_row += kUtfSizes[c.type];
    columns.push_back(std::move(c));
  }
  return at <= utf.size() && in_row <= row_size;
}

const uint8_t* SoundBank::Table::Value(uint32_t row, const char* column, uint8_t* type) const {
  if (row >= rows) return nullptr;
  for (const Column& c : columns)
    if (c.name == column) {
      *type = c.type;
      if (c.storage & kUtfConstant) return &bytes[c.at];
      if (c.storage & kUtfPerRow) return &bytes[rows_at + row * row_size + c.at];
      return nullptr;  // a zero column
    }
  return nullptr;
}

uint32_t SoundBank::Table::Int(uint32_t row, const char* column, uint32_t otherwise) const {
  uint8_t type = 0;
  const uint8_t* v = Value(row, column, &type);
  return v && type <= kUtfInt32 + 1 ? Be(v, kUtfSizes[type]) : otherwise;
}

std::string SoundBank::Table::Str(uint32_t row, const char* column) const {
  uint8_t type = 0;
  const uint8_t* v = Value(row, column, &type);
  if (!v || type != kUtfString) return {};
  const uint32_t at = strings_at + Be(v, 4);
  if (at >= bytes.size()) return {};
  const char* s = reinterpret_cast<const char*>(&bytes[at]);
  return std::string(s, strnlen(s, bytes.size() - at));
}

std::span<const uint8_t> SoundBank::Table::Data(uint32_t row, const char* column) const {
  uint8_t type = 0;
  const uint8_t* v = Value(row, column, &type);
  if (!v || type != kUtfData) return {};
  const uint64_t at = uint64_t(data_at) + Be(v, 4), size = Be(v + 4, 4);
  return at + size <= bytes.size() ? bytes.subspan(at, size) : std::span<const uint8_t>{};
}

bool SoundBank::ParseArchive(std::span<const uint8_t> a, Archive* out) {
  if (a.size() < 16 || std::memcmp(a.data(), "AFS2", 4) != 0) return false;
  const int offset_size = a[5], id_size = a[6];
  const uint64_t count = Le(&a[8], 4), align = Le(&a[12], 2);
  if (offset_size < 2 || offset_size > 4 || id_size < 2 || id_size > 4 || align == 0) return false;
  const uint64_t ids = 16, offsets = ids + count * uint64_t(id_size);
  if (offsets + (count + 1) * uint64_t(offset_size) > a.size()) return false;
  for (uint64_t i = 0; i < count; ++i) {
    const uint64_t begin = (Le(&a[offsets + i * offset_size], offset_size) + align - 1) / align * align;
    const uint64_t end = Le(&a[offsets + (i + 1) * offset_size], offset_size);
    if (begin > end || end > a.size()) return false;
    (*out)[Le(&a[ids + i * id_size], id_size)] = a.subspan(begin, end - begin);
  }
  return true;
}

bool SoundBank::Open(std::vector<uint8_t> acb, FileView awb, std::string* error) {
  auto fail = [&](const char* what) {
    if (error) *error = std::string("sound bank: ") + what;
    return false;
  };
  acb_ = std::move(acb), awb_ = std::move(awb);
  Table header, names, events;
  if (!header.Parse(acb_) || header.rows != 1) return fail("not an acb");
  if (!names.Parse(header.Data(0, "CueNameTable")) || !cue_.Parse(header.Data(0, "CueTable")))
    return fail("no cue or name table");
  // A bank need not have all of these. PES's SE_Cheers_CM_Special_* have cues and sequence commands, but no track and no waveform: they are silent.
  uint8_t type = 0;
  const uint8_t* waves = header.Value(0, "WaveformTable", &type);
  if (!wave_.Parse(header.Data(0, "WaveformTable")) && waves && Be(waves + 4, 4)) return fail("a bad waveform table");
  synth_.Parse(header.Data(0, "SynthTable"));
  sequence_.Parse(header.Data(0, "SequenceTable"));
  track_.Parse(header.Data(0, "TrackTable"));
  if (!event_.Parse(header.Data(0, "TrackEventTable"))) event_.Parse(header.Data(0, "CommandTable"));
  strings_.Parse(header.Data(0, "StringValueTable"));
  links_.Parse(header.Data(0, "OutsideLinkTable"));
  aisac_.Parse(header.Data(0, "AisacTable"));
  graph_.Parse(header.Data(0, "GraphTable"));
  synthCommands_.Parse(header.Data(0, "SynthCommandTable"));
  sequenceCommands_.Parse(header.Data(0, "SeqCommandTable"));
  trackCommands_.Parse(header.Data(0, "TrackCommandTable"));
  if (const auto memory = header.Data(0, "AwbFile"); !memory.empty() && !ParseArchive(memory, &memory_)) return fail("a bad embedded awb");
  if (!awb_.bytes.empty() && !ParseArchive(awb_.bytes, &stream_)) return fail("a bad awb");
  for (uint32_t i = 0; i < names.rows; ++i) cues_[names.Str(i, "CueName")] = names.Int(i, "CueIndex");
  return true;
}

void SoundBank::Apply(const Table& commands, uint32_t row, SoundRoute* route) {
  if (row >= commands.rows) return;
  const auto data = commands.Data(row, "Command");
  for (size_t i = 0; i + 3 <= data.size();) {
    const uint32_t code = Be(&data[i], 2), size = data[i + 2];
    if (code == kEnd || i + 3 + size > data.size()) return;
    const uint8_t* v = &data[i + 3];
    if (code == kVolume && size == 2) route->volume *= float(Be(v, 2)) * kVolumeUnit;
    if (code == kCategory)
      for (uint32_t c = 0; c + 4 <= size; c += 4)
        if (const uint32_t id = Be(v + c, 4); std::find(route->categories.begin(), route->categories.end(), id) == route->categories.end())
          route->categories.push_back(id);
    if (code == kAttack && size >= 2) route->attack_ms = int(Be(v, 2));
    if (code == kRelease && size >= 2) route->release_ms = int(Be(v, 2));
    if (code == kBusSend && size == 4) route->sends.emplace_back(int(Be(v, 2)), float(Be(v + 2, 2)) * kSendUnit);
    i += 3 + size;
  }
}

// INF: the shapes' formulas. The high byte names the kind (0 straight, 1 slow at first, 2 fast at first), the low one its strength in percent.
float SoundCurve::At(float x) const {
  if (points.empty()) return 1;
  size_t i = 0;
  while (i < points.size() && points[i].at <= x) ++i;
  if (i == 0) return points.front().volume;
  if (i == points.size()) return points.back().volume;
  const Point &a = points[i - 1], &b = points[i];
  const float t = (x - a.at) / (b.at - a.at), strength = float(a.shape & 0xFF) / 100.0f;
  const int kind = a.shape >> 8;
  const float bent = kind == 1 ? t * t : kind == 2 ? 1 - (1 - t) * (1 - t) : t;
  return a.volume + (b.volume - a.volume) * (t + (bent - t) * strength);
}

// The volume curves a row of the synth, sequence or track table names.
void SoundBank::Curves(const Table& of, uint32_t row, int start_ms, SoundRoute* route) const {
  constexpr float kDestinationUnit = 0.0001f;
  if (row >= of.rows) return;
  const auto names = of.Data(row, "LocalAisacs");
  for (size_t i = 0; i + 2 <= names.size(); i += 2) {
    const uint32_t aisac = Be(&names[i], 2);
    if (aisac >= aisac_.rows) continue;
    const auto graphs = aisac_.Data(aisac, "GraphIndexes");
    for (size_t g = 0; g + 2 <= graphs.size(); g += 2) {
      const uint32_t graph = Be(&graphs[g], 2);
      if (graph >= graph_.rows || graph_.Int(graph, "Type") != kVolumeGraph) continue;
      const auto at = graph_.Data(graph, "Controls"), to = graph_.Data(graph, "Destinations"), shape = graph_.Data(graph, "Curve");
      SoundCurve curve;
      for (size_t n = 0; 4 * n + 4 <= at.size() && 2 * n + 2 <= to.size() && 2 * n + 2 <= shape.size(); ++n)
        curve.points.push_back({std::bit_cast<float>(Be(&at[4 * n], 4)), float(Be(&to[2 * n], 2)) * kDestinationUnit, uint16_t(Be(&shape[2 * n], 2))});
      if (aisac_.Int(aisac, "Type") == kOverTime) {
        curve.start_ms = start_ms;
        route->envelopes.push_back(std::move(curve));
      } else {
        curve.control = aisac_.Int(aisac, "ControlId");
        route->controls.push_back(std::move(curve));
      }
    }
  }
}

void SoundBank::Walk(uint32_t kind, uint32_t index, uint32_t pick, int delay_ms, int depth, SoundRoute route, std::span<const std::string> labels,
                     std::vector<Wave>* out) const {
  if (depth > 8) return;
  if (kind == kRefWave) {
    if (index >= wave_.rows) return;
    const bool streams = wave_.Int(index, "Streaming") != 0;
    const Archive& archive = streams ? stream_ : memory_;
    const uint32_t id = wave_.Int(index, streams ? "StreamAwbId" : "MemoryAwbId", wave_.Int(index, "Id"));
    if (const auto found = archive.find(id); found != archive.end())
      out->push_back({delay_ms, id | (streams ? 1u << 16 : 0u), found->second, std::move(route), {}});
    return;
  }
  if (kind == kRefLink) {
    if (index < links_.rows)
      out->push_back({delay_ms, 0, {}, std::move(route), strings_.Str(links_.Int(index, "StringIndex"), "StringValue")});
    return;
  }
  // The children of a synth or a sequence, and how many of them one play takes.
  struct Child { uint32_t kind, index; int delay_ms; uint32_t track = ~0u; };
  std::vector<Child> children;
  uint32_t type = kPlayAll;
  if (kind == kRefSynth && index < synth_.rows) {
    type = synth_.Int(index, "Type");
    Apply(synthCommands_, synth_.Int(index, "CommandIndex", ~0u), &route);
    Curves(synth_, index, delay_ms, &route);
    const auto items = synth_.Data(index, "ReferenceItems");
    for (size_t i = 0; i + 4 <= items.size(); i += 4) children.push_back({Be(&items[i], 2), Be(&items[i + 2], 2), 0});
  } else if ((kind == kRefSequence || kind == kRefRegion) && index < sequence_.rows) {
    type = sequence_.Int(index, "Type");
    Apply(sequenceCommands_, sequence_.Int(index, "CommandIndex", ~0u), &route);
    Curves(sequence_, index, delay_ms, &route);
    const auto tracks = sequence_.Data(index, "TrackIndex");
    for (size_t t = 0; t < sequence_.Int(index, "NumTracks") && 2 * t + 2 <= tracks.size(); ++t) {
      const auto commands = event_.Data(track_.Int(Be(&tracks[2 * t], 2), "EventIndex", ~0u), "Command");
      int delay = 0;
      // A selector's track carries the label it plays for, as a string of the bank.
      const auto values = sequence_.Data(index, "TrackValues");
      if (type == kPlaySelected && 2 * t + 2 <= values.size()) {
        const std::string label = strings_.Str(Be(&values[2 * t], 2), "StringValue");
        const bool chosen = labels.empty() ? std::find(std::begin(kSelected), std::end(kSelected), label) != std::end(kSelected)
                                           : std::find(labels.begin(), labels.end(), label) != labels.end();
        if (!chosen) continue;
      }
      for (size_t i = 0; i + 3 <= commands.size();) {
        const uint32_t code = Be(&commands[i], 2), size = commands[i + 2];
        if (code == kEnd || i + 3 + size > commands.size()) break;
        if (code == kWait && size == 4) delay += int(Be(&commands[i + 3], 4));
        if ((code == kNoteOn && size == 4) || (code == kNoteOnWithNo && size == 6)) {
          children.push_back({Be(&commands[i + 3], 2), Be(&commands[i + 5], 2), delay, Be(&tracks[2 * t], 2)});
          break;  // ponytail: one note a track, which is all this game's effect banks write
        }
        i += 3 + size;
      }
    }
  }
  if (children.empty()) return;
  const auto play = [&](const Child& c, uint32_t next) {
    SoundRoute to = route;
    if (c.track != ~0u) {
      Apply(trackCommands_, track_.Int(c.track, "CommandIndex", ~0u), &to);
      Curves(track_, c.track, delay_ms, &to);
    }
    Walk(c.kind, c.index, next, delay_ms + c.delay_ms, depth + 1, std::move(to), labels, out);
  };
  if (type >= kPlayInTurn && type <= kPlayRandomNoRepeat) {
    play(children[pick % children.size()], pick / uint32_t(children.size()));
    return;
  }
  for (const Child& c : children) play(c, pick);
}

std::optional<uint32_t> SoundBank::IndexOf(const std::string& cue) const {
  const auto found = cues_.find(cue);
  return found == cues_.end() ? std::nullopt : std::optional(found->second);
}

SoundBank::Length SoundBank::LengthOf(const std::string& cue) const {
  constexpr uint32_t kEndless = 0xFFFFFFFF;
  const uint32_t ms = cue_.Int(cues_.at(cue), "Length");
  if (ms == kEndless) return {};
  if (ms == 0)  // the tool that writes the banks does not know the other bank's cue
    for (const Wave& wave : Cue(cue, 0))
      if (!wave.link.empty()) return {0, wave.link};
  return {ms, {}};
}

std::vector<SoundBank::Mark> SoundBank::Marks(const std::string& cue) const {
  constexpr uint32_t kMark = 0x04E3, kMarkWithText = 0x04E5;
  std::vector<Mark> out;
  const uint32_t row = cues_.at(cue), sequence = cue_.Int(row, "ReferenceIndex");
  if (cue_.Int(row, "ReferenceType") != kRefSequence || sequence >= sequence_.rows) return out;
  const auto tracks = sequence_.Data(sequence, "TrackIndex");
  for (size_t t = 0; t < sequence_.Int(sequence, "NumTracks") && 2 * t + 2 <= tracks.size(); ++t) {
    const auto commands = event_.Data(track_.Int(Be(&tracks[2 * t], 2), "EventIndex", ~0u), "Command");
    int ms = 0;
    for (size_t i = 0; i + 3 <= commands.size();) {
      const uint32_t code = Be(&commands[i], 2), size = commands[i + 2];
      if (code == kEnd || i + 3 + size > commands.size()) break;
      const uint8_t* p = &commands[i + 3];
      if (code == kWait && size == 4) ms += int(Be(p, 4));
      if (code == kMark && size == 4) out.push_back({ms, Be(p, 4), {}});
      if (code == kMarkWithText && size == 6) out.push_back({ms, Be(p, 4), strings_.Str(Be(p + 4, 2), "StringValue")});
      i += 3 + size;
    }
  }
  return out;
}

std::vector<SoundBank::Wave> SoundBank::Cue(const std::string& name, uint32_t pick, std::span<const std::string> labels) const {
  std::vector<Wave> out;
  if (const auto found = cues_.find(name); found != cues_.end())
    Walk(cue_.Int(found->second, "ReferenceType"), cue_.Int(found->second, "ReferenceIndex"), pick, 0, 0, {}, labels, &out);
  return out;
}

bool SoundMix::Open(std::vector<uint8_t> acf, std::string* error) {
  const auto fail = [&](const char* what) {
    if (error) *error = std::string("PES2021.acf: ") + what;
    return false;
  };
  SoundBank::Table header, categories, commands, buses, links, settings, controls;
  if (!header.Parse(acf) || header.rows != 1) return fail("not an acf");
  if (!categories.Parse(header.Data(0, "CategoryTable")) || !commands.Parse(header.Data(0, "CommandTable")) ||
      !buses.Parse(header.Data(0, "BusTable")) || !links.Parse(header.Data(0, "BusLinkTable")) ||
      !settings.Parse(header.Data(0, "DspSettingTable")) || settings.rows == 0)
    return fail("no category or bus tables");
  controls_.clear();
  if (controls.Parse(header.Data(0, "AisacControlNameTable")))
    for (uint32_t i = 0; i < controls.rows; ++i) controls_[controls.Str(i, "AisacControlName")] = controls.Int(i, "AisacControlId");
  categories_.clear();
  category_ids_.clear();
  for (uint32_t i = 0; i < categories.rows; ++i) {
    SoundRoute route;
    SoundBank::Apply(commands, categories.Int(i, "CommandIndex", ~0u), &route);
    categories_[categories.Int(i, "Id")] = {.volume = route.volume};
  }
  if (SoundBank::Table names; names.Parse(header.Data(0, "CategoryNameTable")))
    for (uint32_t i = 0; i < names.rows; ++i) category_ids_[names.Str(i, "Name")] = categories.Int(names.Int(i, "Index"), "Id");
  const uint32_t first = settings.Int(0, "StartIndex"), count = settings.Int(0, "NumBuses");
  std::vector<float> volume(count, 0.0f);
  for (uint32_t i = 0; i < count && first + i < buses.rows; ++i) {
    uint8_t type = 0;
    const uint8_t* v = buses.Value(first + i, "Volume", &type);
    const uint32_t bits = v ? Be(v, 4) : 0;
    std::memcpy(&volume[i], &bits, 4);
  }
  // A bus reaches the output itself (bus 0) or through its strongest link.
  buses_.assign(count, 0.0f);
  if (count == 0) return fail("no buses");
  buses_[0] = volume[0];
  for (uint32_t pass = 0; pass < count; ++pass)
    for (uint32_t i = 1; i < count; ++i) {
      const uint32_t from = buses.Int(first + i, "StartBusLinkIndex"), n = buses.Int(first + i, "NumBusLinks");
      for (uint32_t l = from; l < from + n && l < links.rows; ++l) {
        const uint32_t to = links.Int(l, "SendBusNo");
        uint8_t type = 0;
        const uint8_t* v = links.Value(l, "SendLevel", &type);
        const uint32_t bits = v ? Be(v, 4) : 0;
        float level = 0;
        std::memcpy(&level, &bits, 4);
        if (to < count) buses_[i] = std::max(buses_[i], volume[i] * level * buses_[to]);
      }
    }
  return true;
}

uint32_t SoundMix::ControlId(const std::string& name) const {
  const auto found = controls_.find(name);
  return found == controls_.end() ? 0 : found->second;
}

bool SoundMix::SetVolume(const std::string& category, float level) {
  const auto id = category_ids_.find(category);
  if (id == category_ids_.end()) return false;
  categories_[id->second].set = level;
  return true;
}

float SoundMix::Gain(const SoundRoute& route, const std::unordered_map<uint32_t, float>& controls) const {
  float gain = route.volume;
  for (const SoundCurve& curve : route.controls) {
    const auto set = controls.find(curve.control);
    gain *= curve.At(set == controls.end() ? 0.0f : set->second);
  }
  for (const uint32_t id : route.categories)
    if (const auto found = categories_.find(id); found != categories_.end()) gain *= found->second.volume * found->second.set;
  float path = 0;
  for (const auto& [bus, level] : route.sends)
    if (bus >= 0 && size_t(bus) < buses_.size()) path = std::max(path, level * buses_[bus]);
  if (route.sends.empty() && !buses_.empty()) path = buses_[0];
  return gain * path;
}

}  // namespace pes
