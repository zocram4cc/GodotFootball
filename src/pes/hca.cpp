// The HCA decoder; its steps were learnt from clHCA (vgmstream).
#include "pes/hca.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <numbers>
#include <vector>

#include "pes/big_endian.hpp"

namespace pes {
namespace {

constexpr int kSubframes = 8, kBands = 128, kBlockFrames = HcaWave::kBlockFrames;
static_assert(kBlockFrames == kSubframes * kBands);
constexpr uint32_t kSyncWord = 0xFFFF;                            // every block starts with it
constexpr int kAlone = 0, kFirstOfPair = 1, kSecondOfPair = 2;    // a channel's type in intensity stereo
constexpr int kSameIntensity = 15, kScaleFactorMost = 63;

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
  int type = kAlone;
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
        if (value < 0 || value > kScaleFactorMost) return false;
      }
      c.scalefactor[i] = uint8_t(value);
    }
  }
  if (c.type == kSecondOfPair) {  // 15 alone: the block says nothing new
    if ((c.intensity[0] = uint8_t(bits.Read(4))) < kSameIntensity)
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
  if (h.hfr_bands == 0 || c.type == kSecondOfPair) return;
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

// The pair's high bands are sent once; each side gets its share of them in this subframe.
void IntensityStereo(Channel& first, Channel& second, const Hca& h, int subframe) {
  const float left = std::max(0.0f, float(14 - second.intensity[subframe]) / 7.0f);
  for (int b = h.base_bands; b < h.total_bands; ++b) {
    second.spectrum[subframe][b] = first.spectrum[subframe][b] * (2.0f - left);
    first.spectrum[subframe][b] *= left;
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

namespace {

// What the header's chunks say of the wave.
struct Header {
  Hca hca;
  uint32_t loop_first = 0, loop_last = 0, loop_skip = 0, loop_trim = 0;
  bool loops = false;
  int tracks = 1, config = 0;
};

// The chunks behind the 8 bytes "HCA", version, size; what is wrong, or nullptr.
const char* ReadChunks(std::span<const uint8_t> d, size_t header, Header& out) {
  Hca& h = out.hca;
  for (size_t at = 8; at + 4 <= header;) {
    const uint8_t* p = &d[at];
    auto is = [&](const char* tag) { return std::memcmp(p, tag, 4) == 0; };
    if (is("fmt\0") && at + 16 <= header) {
      h.channels = p[4], h.rate = int(Be(p + 5, 3)), h.blocks = int(Be(p + 8, 4)), h.delay = int(Be(p + 12, 2)), h.padding = int(Be(p + 14, 2));
      at += 16;
    } else if (is("comp") && at + 16 <= header) {
      h.block_size = int(Be(p + 4, 2)), h.min_resolution = p[6], h.max_resolution = p[7];
      h.total_bands = p[10], h.base_bands = p[11], h.stereo_bands = p[12], h.hfr_bands = p[13];
      out.tracks = p[8], out.config = p[9];
      at += 16;
    } else if (is("loop") && at + 16 <= header) {
      out.loops = true, out.loop_first = Be(p + 4, 4), out.loop_last = Be(p + 8, 4), out.loop_skip = Be(p + 12, 2), out.loop_trim = Be(p + 14, 2);
      at += 16;
    } else if (is("ciph") && at + 6 <= header) {
      if (Be(p + 4, 2) != 0) return "the wave is encrypted";
      at += 6;
    } else if (is("rva\0")) {
      at += 8;
    } else {
      break;  // comm, pad: nothing the decoder needs follows
    }
  }
  return nullptr;
}

// Four channels are two pairs, front and back.
bool Decodable(const Header& header) {
  const Hca& h = header.hca;
  return !(h.channels < 1 || h.channels == 3 || h.channels > HcaWave::kMaxChannels || (h.channels == 4 && (header.tracks != 1 || header.config != 0)) ||
           h.block_size < 2 || h.total_bands > kBands || h.base_bands + h.stereo_bands > h.total_bands || h.max_resolution > 15 || h.min_resolution < 1);
}

std::vector<Channel> ChannelsOf(const Hca& h) {
  std::vector<Channel> channels(static_cast<size_t>(h.channels));
  for (size_t i = 0; i < channels.size(); ++i) {
    Channel& c = channels[i];
    if (h.channels > 1 && h.stereo_bands > 0) c.type = i % 2 ? kSecondOfPair : kFirstOfPair;
    c.coded = h.base_bands + (c.type == kSecondOfPair ? 0 : h.stereo_bands);
  }
  return channels;
}

}  // namespace

bool HcaWave::Open(std::span<const uint8_t> d, std::string* error) {
  const auto fail = [&](const char* what) {
    if (error) *error = std::string("HCA: ") + what;
    return false;
  };
  if (d.size() < 8 || std::memcmp(d.data(), "HCA\0", 4) != 0) return fail("not an HCA wave");
  const size_t header_bytes = Be(&d[6], 2);
  if (header_bytes > d.size()) return fail("truncated header");
  Header header;
  if (const char* wrong = ReadChunks(d, header_bytes, header)) return fail(wrong);
  Hca& h = header.hca;
  if (!Decodable(header)) return fail("a layout this decoder does not read");
  if (d.size() < header_bytes + size_t(h.blocks) * size_t(h.block_size)) return fail("truncated");
  if (h.hfr_bands) h.hfr_groups = (h.total_bands - h.base_bands - h.stereo_bands + h.hfr_bands - 1) / h.hfr_bands;
  if (h.hfr_groups > kBands - h.base_bands - h.stereo_bands) return fail("too many high frequency groups");

  state_ = std::make_unique<State>();
  state_->h = h;
  state_->blocks = d.subspan(header_bytes, size_t(h.blocks) * size_t(h.block_size));
  state_->channels = ChannelsOf(h);
  channels = h.channels, rate = h.rate, blocks = h.blocks, delay = h.delay;
  frames = int64_t(h.blocks) * kBlockFrames - h.delay - h.padding;
  if (frames <= 0) return fail("no samples");
  loop_begin = loop_end = 0;
  if (header.loops) {
    loop_begin = std::clamp<int64_t>(int64_t(header.loop_first) * kBlockFrames + header.loop_skip - h.delay, 0, frames);
    loop_end = std::clamp<int64_t>(int64_t(header.loop_last + 1) * kBlockFrames - header.loop_trim - h.delay, 0, frames);
  }
  return true;
}

bool HcaWave::Block(int block, float* out) {
  Hca& h = state_->h;
  std::vector<Channel>& channels = state_->channels;
  Bits bits{&state_->blocks[size_t(block) * size_t(h.block_size)], size_t(h.block_size) * 8};
  if (bits.Read(16) != kSyncWord) return false;  // lost sync
  const int level = int(bits.Read(9)), boundary = int(bits.Read(7));
  for (Channel& c : channels) {
    if (!ScaleFactors(c, h, bits)) return false;
    Resolutions(c, h, (level << 8) - boundary);
  }
  for (int s = 0; s < kSubframes; ++s)
    for (Channel& c : channels) Dequantize(c, bits, c.spectrum[s]);
  for (int s = 0; s < kSubframes; ++s) {
    for (Channel& c : channels) HighBands(c, h, c.spectrum[s]);
    for (size_t pair = 0; pair + 1 < channels.size(); pair += 2)
      if (channels[pair].type == kFirstOfPair) IntensityStereo(channels[pair], channels[pair + 1], h, s);
    for (size_t c = 0; c < channels.size(); ++c) {
      float wave[kBands];
      Synthesise(channels[c], channels[c].spectrum[s], wave);
      for (int i = 0; i < kBands; ++i) out[size_t(s * kBands + i) * channels.size() + c] = wave[i];
    }
  }
  return true;
}

}  // namespace pes
