#include <gtest/gtest.h>

#include <cstring>

#include "pes/sound_bank.hpp"

namespace {

using Bytes = std::vector<uint8_t>;

void Be(Bytes* b, uint32_t v, int n) {
  for (int i = n; i-- > 0;) b->push_back(uint8_t(v >> (8 * i)));
}

struct Column { std::string name; uint8_t type; };  // 2 u16, 0 u8, 0xA string, 0xB data
struct Cell {
  uint32_t number = 0;
  std::string text;
  Bytes data;
};

// An @UTF table whose every column is stored per row.
Bytes Utf(const std::vector<Column>& columns, const std::vector<std::vector<Cell>>& rows) {
  const uint32_t sizes[] = {1, 1, 2, 2, 4, 4, 8, 8, 4, 8, 4, 8};
  std::string strings;
  auto text = [&](const std::string& s) {
    const uint32_t at = uint32_t(strings.size());
    strings += s + '\0';
    return at;
  };
  Bytes schema, body, data;
  uint32_t row_size = 0;
  for (const Column& c : columns) {
    schema.push_back(uint8_t(0x50 | c.type));
    Be(&schema, text(c.name), 4);
    row_size += sizes[c.type];
  }
  for (const auto& row : rows)
    for (size_t i = 0; i < columns.size(); ++i) {
      if (columns[i].type == 0xB) {
        Be(&body, uint32_t(data.size()), 4);
        Be(&body, uint32_t(row[i].data.size()), 4);
        data.insert(data.end(), row[i].data.begin(), row[i].data.end());
      } else {
        Be(&body, columns[i].type == 0xA ? text(row[i].text) : row[i].number, int(sizes[columns[i].type]));
      }
    }
  // Offsets count from byte 8.
  const uint32_t rows_at = 24 + uint32_t(schema.size()), strings_at = rows_at + uint32_t(body.size()),
                 data_at = strings_at + uint32_t(strings.size());
  Bytes out = {'@', 'U', 'T', 'F'};
  Be(&out, data_at + uint32_t(data.size()), 4);
  Be(&out, 1, 2), Be(&out, rows_at, 2), Be(&out, strings_at, 4), Be(&out, data_at, 4), Be(&out, 0, 4);
  Be(&out, uint32_t(columns.size()), 2), Be(&out, row_size, 2), Be(&out, uint32_t(rows.size()), 4);
  out.insert(out.end(), schema.begin(), schema.end());
  out.insert(out.end(), body.begin(), body.end());
  out.insert(out.end(), strings.begin(), strings.end());
  out.insert(out.end(), data.begin(), data.end());
  return out;
}

// A mono HCA 2.0 wave of one silent block, with an encoder delay of 128.
Bytes SilentHca() {
  Bytes h = {'H', 'C', 'A', 0};
  Be(&h, 0x0200, 2), Be(&h, 8 + 16 + 16, 2);
  h.insert(h.end(), {'f', 'm', 't', 0, 1});
  Be(&h, 48000, 3), Be(&h, 1, 4), Be(&h, 128, 2), Be(&h, 0, 2);
  h.insert(h.end(), {'c', 'o', 'm', 'p'});
  Be(&h, 16, 2);
  h.insert(h.end(), {1, 15, 1, 0, 128, 128, 0, 0, 0, 0});
  Bytes block = {0xFF, 0xFF};
  block.resize(16, 0);  // no noise level, no scalefactors
  h.insert(h.end(), block.begin(), block.end());
  return h;
}

Bytes Afs2(const Bytes& wave) {
  Bytes a = {'A', 'F', 'S', '2', 2, 4, 2, 0, 1, 0, 0, 0, 1, 0, 0, 0, 7, 0};  // one file, id 7
  const uint32_t begin = uint32_t(a.size()) + 8, end = begin + uint32_t(wave.size());
  for (uint32_t offset : {begin, end})
    for (int i = 0; i < 4; ++i) a.push_back(uint8_t(offset >> (8 * i)));
  a.insert(a.end(), wave.begin(), wave.end());
  return a;
}

Bytes Items(std::initializer_list<uint16_t> values) {
  Bytes b;
  for (uint16_t v : values) Be(&b, v, 2);
  return b;
}

// Cue "KICK" -> sequence -> one track that waits 100 ms and plays a synth of one wave in the embedded archive.
Bytes Acb() {
  // the sequence's: volume 50 of 100, category 9, sent to bus 1 whole
  const Bytes route = {0x00, 87, 2, 0, 50, 0x00, 65, 4, 0, 0, 0, 9, 0x00, 111, 4, 0, 1, 0x27, 0x10, 0, 0, 0};
  const Bytes command = {0x07, 0xD1, 4, 0, 0, 0, 100, 0x07, 0xD0, 4, 0, 2, 0, 0, 0, 0, 0};
  return Utf({{"CueNameTable", 0xB}, {"CueTable", 0xB}, {"SequenceTable", 0xB}, {"TrackTable", 0xB}, {"TrackEventTable", 0xB},
              {"SynthTable", 0xB}, {"WaveformTable", 0xB}, {"AwbFile", 0xB}, {"SeqCommandTable", 0xB}},
             {{{.data = Utf({{"CueName", 0xA}, {"CueIndex", 2}}, {{{.text = "KICK"}, {.number = 0}}})},
               {.data = Utf({{"ReferenceType", 0}, {"ReferenceIndex", 2}}, {{{.number = 3}, {.number = 0}}})},
               {.data = Utf({{"Type", 0}, {"NumTracks", 2}, {"TrackIndex", 0xB}, {"CommandIndex", 2}},
                            {{{.number = 0}, {.number = 1}, {.data = Items({0})}, {.number = 0}}})},
               {.data = Utf({{"EventIndex", 2}}, {{{.number = 0}}})},
               {.data = Utf({{"Command", 0xB}}, {{{.data = command}}})},
               {.data = Utf({{"Type", 0}, {"ReferenceItems", 0xB}}, {{{.number = 0}, {.data = Items({1, 0})}}})},
               {.data = Utf({{"MemoryAwbId", 2}, {"Streaming", 0}}, {{{.number = 7}, {.number = 0}}})},
               {.data = Afs2(SilentHca())},
               {.data = Utf({{"Command", 0xB}}, {{{.data = route}}})}}});
}

// Category 9 at 80 of 100; bus 0 (master) at 0.5, bus 1 at 1 and linked into it.
Bytes Acf() {
  const auto bits = [](float v) { uint32_t u; std::memcpy(&u, &v, 4); return u; };
  return Utf({{"CategoryTable", 0xB}, {"CommandTable", 0xB}, {"BusTable", 0xB}, {"BusLinkTable", 0xB}, {"DspSettingTable", 0xB}},
             {{{.data = Utf({{"Id", 4}, {"CommandIndex", 2}}, {{{.number = 9}, {.number = 0}}})},
               {.data = Utf({{"Command", 0xB}}, {{{.data = Bytes{0x00, 87, 2, 0, 80}}}})},
               {.data = Utf({{"Volume", 8}, {"StartBusLinkIndex", 2}, {"NumBusLinks", 2}},
                            {{{.number = bits(0.5f)}, {.number = 0}, {.number = 0}}, {{.number = bits(1.0f)}, {.number = 0}, {.number = 1}}})},
               {.data = Utf({{"SendBusNo", 2}, {"SendLevel", 8}}, {{{.number = 0}, {.number = bits(1.0f)}}})},
               {.data = Utf({{"StartIndex", 2}, {"NumBuses", 2}}, {{{.number = 0}, {.number = 2}}})}}});
}

TEST(PesSoundBank, ACueLeadsToItsWaveAfterItsDelay) {
  pes::SoundBank bank;
  std::string error;
  ASSERT_TRUE(bank.Open(Acb(), {}, &error)) << error;
  EXPECT_FALSE(bank.Has("KICK_2"));
  const auto waves = bank.Cue("KICK", 0);
  ASSERT_EQ(waves.size(), 1u);
  EXPECT_EQ(waves[0].delay_ms, 100);
  const auto pcm = pes::DecodeHca(waves[0].hca, &error);
  ASSERT_TRUE(pcm) << error;
  EXPECT_EQ(pcm->rate, 48000);
  EXPECT_EQ(pcm->channels, 1);
  EXPECT_EQ(pcm->samples.size(), 1024u - 128u);  // a block, less the encoder's delay
}

TEST(PesSoundBank, TheMixerTakesTheCuesVolumeItsCategoryAndItsBus) {
  pes::SoundBank bank;
  pes::SoundMix mix;
  std::string error;
  ASSERT_TRUE(bank.Open(Acb(), {}, &error)) << error;
  ASSERT_TRUE(mix.Open(Acf(), &error)) << error;
  const auto waves = bank.Cue("KICK", 0);
  ASSERT_EQ(waves.size(), 1u);
  EXPECT_NEAR(mix.Gain(waves[0].route), 0.5f * 0.8f * 0.5f, 1e-6f);
}

TEST(PesSoundBank, ATruncatedBankIsRefused) {
  Bytes acb = Acb();
  acb.resize(acb.size() / 2);
  pes::SoundBank bank;
  std::string error;
  EXPECT_FALSE(bank.Open(std::move(acb), {}, &error));
  EXPECT_FALSE(error.empty());
}

}  // namespace
