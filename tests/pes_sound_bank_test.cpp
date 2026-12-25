#include <gtest/gtest.h>

#include <cstring>

#include "pes/sound_bank.hpp"
#include "utf_writer.hpp"

namespace {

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
  return Utf({{"CategoryTable", 0xB}, {"CommandTable", 0xB}, {"BusTable", 0xB}, {"BusLinkTable", 0xB}, {"DspSettingTable", 0xB}, {"CategoryNameTable", 0xB}},
             {{{.data = Utf({{"Id", 4}, {"CommandIndex", 2}}, {{{.number = 9}, {.number = 0}}})},
               {.data = Utf({{"Command", 0xB}}, {{{.data = Bytes{0x00, 87, 2, 0, 80}}}})},
               {.data = Utf({{"Volume", 8}, {"StartBusLinkIndex", 2}, {"NumBusLinks", 2}},
                            {{{.number = bits(0.5f)}, {.number = 0}, {.number = 0}}, {{.number = bits(1.0f)}, {.number = 0}, {.number = 1}}})},
               {.data = Utf({{"SendBusNo", 2}, {"SendLevel", 8}}, {{{.number = 0}, {.number = bits(1.0f)}}})},
               {.data = Utf({{"StartIndex", 2}, {"NumBuses", 2}}, {{{.number = 0}, {.number = 2}}})},
               {.data = Utf({{"Name", 0xA}, {"Index", 2}}, {{{.text = "Crowd"}, {.number = 0}}})}}});
}

TEST(PesSoundBank, ACueLeadsToItsWaveAfterItsDelay) {
  pes::SoundBank bank;
  std::string error;
  ASSERT_TRUE(bank.Open(Acb(), {}, &error)) << error;
  EXPECT_FALSE(bank.Has("KICK_2"));
  const auto waves = bank.Cue("KICK", 0);
  ASSERT_EQ(waves.size(), 1u);
  EXPECT_EQ(waves[0].delay_ms, 100);
  pes::HcaWave wave;
  ASSERT_TRUE(wave.Open(waves[0].hca, &error)) << error;
  EXPECT_EQ(wave.rate, 48000);
  EXPECT_EQ(wave.channels, 1);
  EXPECT_EQ(wave.frames, 1024 - 128);  // a block, less the encoder's delay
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
  EXPECT_FALSE(mix.SetVolume("Choir", 0));
  EXPECT_TRUE(mix.SetVolume("Crowd", 0.25f));
  EXPECT_NEAR(mix.Gain(waves[0].route), 0.5f * 0.8f * 0.25f * 0.5f, 1e-6f);
}

// A timetable like EC_GOAL_*: no wave, two marks after waits, the second with a text.
TEST(PesSoundBank, ATrackTellsItsMarksAfterItsWaits) {
  const Bytes command = {0x07, 0xD1, 4, 0, 0, 0x23, 0x28, 0x04, 0xE3, 4, 0, 0, 0, 41, 0x07, 0xD1, 4, 0, 0, 0, 100, 0x04, 0xE5, 6, 0, 0, 0, 8, 0, 0, 0x0F, 0xA0, 0, 0, 0, 0};
  const Bytes acb = Utf({{"CueNameTable", 0xB}, {"CueTable", 0xB}, {"SequenceTable", 0xB}, {"TrackTable", 0xB}, {"TrackEventTable", 0xB}, {"StringValueTable", 0xB}},
                        {{{.data = Utf({{"CueName", 0xA}, {"CueIndex", 2}}, {{{.text = "EC"}, {.number = 0}}})},
                          {.data = Utf({{"ReferenceType", 0}, {"ReferenceIndex", 2}}, {{{.number = 3}, {.number = 0}}})},
                          {.data = Utf({{"Type", 0}, {"NumTracks", 2}, {"TrackIndex", 0xB}}, {{{.number = 0}, {.number = 1}, {.data = Items({0})}}})},
                          {.data = Utf({{"EventIndex", 2}}, {{{.number = 0}}})},
                          {.data = Utf({{"Command", 0xB}}, {{{.data = command}}})},
                          {.data = Utf({{"StringValue", 0xA}}, {{{.text = "BGM1"}}})}}});
  pes::SoundBank bank;
  std::string error;
  ASSERT_TRUE(bank.Open(acb, {}, &error)) << error;
  const auto marks = bank.Marks("EC");
  ASSERT_EQ(marks.size(), 2u);
  EXPECT_EQ(marks[0].ms, 9000);
  EXPECT_EQ(marks[0].number, 41u);
  EXPECT_EQ(marks[1].ms, 9100);
  EXPECT_EQ(marks[1].number, 8u);
  EXPECT_EQ(marks[1].text, "BGM1");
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
