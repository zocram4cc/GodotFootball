// The looks of PES 14 to 17: .dds textures, and how a man is put together from the install's XML files.
#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "pes/dds.hpp"
#include "pes/uniform_old.hpp"

namespace {

// ---- synthetic DDS: the header as Microsoft documents it ----
struct Dds {
  std::vector<uint8_t> bytes = std::vector<uint8_t>(128);
  Dds(uint32_t width, uint32_t height, uint32_t mips) {
    std::memcpy(bytes.data(), "DDS ", 4);
    Put(4, 124), Put(8, 0x1007 | (mips > 1 ? 0x20000 : 0)), Put(12, height), Put(16, width), Put(28, mips), Put(76, 32);
  }
  void Put(size_t at, uint32_t v) { std::memcpy(&bytes[at], &v, 4); }
  void FourCc(const char* code) { Put(80, 0x4), std::memcpy(&bytes[84], code, 4); }
  void Masks(uint32_t flags, uint32_t bits, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
    Put(80, flags), Put(88, bits), Put(92, r), Put(96, g), Put(100, b), Put(104, a);
  }
  void Data(std::initializer_list<uint8_t> d) { bytes.insert(bytes.end(), d); }
  void Zeros(size_t n) { bytes.resize(bytes.size() + n); }
};

TEST(Dds, KeepsBlockFormatsAndTheirMipChain) {
  Dds dds(8, 8, 4);
  dds.FourCc("DXT5");
  dds.Zeros(64 + 16 + 16 + 16);  // 8x8, 4x4, 2x2, 1x1
  std::string error;
  const auto image = pes::ParseDds(dds.bytes, &error);
  ASSERT_TRUE(image.has_value()) << error;
  EXPECT_EQ(image->pixelFormat, pes::PF_DXT5);
  EXPECT_EQ(image->mipCount, 4);
  ASSERT_EQ(image->mips.size(), 4u);
  EXPECT_EQ(image->mips[0].size(), 64u);
  EXPECT_EQ(image->mips[3].size(), 16u);
}

TEST(Dds, PlainPixelsComeOutBlueFirstWhateverTheFileOrder) {
  // One red pixel, stored red-first in 32 bits and blue-first in 24 without alpha.
  Dds rgba(1, 1, 1);
  rgba.Masks(0x41, 32, 0x000000ff, 0x0000ff00, 0x00ff0000, 0xff000000);
  rgba.Data({200, 0, 0, 128});
  Dds bgr(1, 1, 1);
  bgr.Masks(0x40, 24, 0x00ff0000, 0x0000ff00, 0x000000ff, 0);
  bgr.Data({0, 0, 200});
  std::string error;
  const auto a = pes::ParseDds(rgba.bytes, &error), b = pes::ParseDds(bgr.bytes, &error);
  ASSERT_TRUE(a && b) << error;
  EXPECT_EQ(a->pixelFormat, pes::PF_RGBA8);
  EXPECT_EQ(a->mips[0], (std::vector<uint8_t>{0, 0, 200, 128}));
  EXPECT_EQ(b->mips[0], (std::vector<uint8_t>{0, 0, 200, 255}));
}

TEST(Dds, TakesRedOutOfTheAlphaOfAnRxgbPicture) {
  Dds dds(4, 4, 1);
  dds.FourCc("RXGB");
  // Red from 200 down to 60 in eight steps; green full and blue none, or the other way round. Pixel 0: first of both; 1: second of both; 2: the
  // third red, a third of the way from the first colour; the rest as pixel 0.
  dds.Data({200, 60, 0x88, 0, 0, 0, 0, 0, 0xE0, 0x07, 0x1F, 0x00, 0x24, 0, 0, 0});
  std::string error;
  const auto image = pes::ParseDds(dds.bytes, &error);
  ASSERT_TRUE(image.has_value()) << error;
  EXPECT_EQ(image->pixelFormat, pes::PF_RGBA8);
  ASSERT_EQ(image->mips[0].size(), 64u);
  const auto pixel = [&](size_t i) { return std::vector<int>(&image->mips[0][i * 4], &image->mips[0][i * 4] + 4); };
  EXPECT_EQ(pixel(0), (std::vector<int>{0, 255, 200, 255}));
  EXPECT_EQ(pixel(1), (std::vector<int>{255, 0, 60, 255}));
  EXPECT_EQ(pixel(2), (std::vector<int>{85, 170, 180, 255}));
  EXPECT_EQ(pixel(15), (std::vector<int>{0, 255, 200, 255}));
}

TEST(Dds, ReadsTheNewerHeaderForBc7) {
  Dds dds(4, 4, 1);
  dds.FourCc("DX10");
  dds.Zeros(20);
  dds.Put(128, 99);  // BC7 sRGB
  dds.Zeros(16);
  std::string error;
  const auto image = pes::ParseDds(dds.bytes, &error);
  ASSERT_TRUE(image.has_value()) << error;
  EXPECT_EQ(image->pixelFormat, pes::PF_BC7);
  EXPECT_EQ(image->mips[0].size(), 16u);
}

TEST(Dds, KeepsTheWholeLevelsOfACutChainAndRejectsACutPicture) {
  Dds dds(8, 8, 4);
  dds.FourCc("DXT1");
  dds.Zeros(32 + 8 + 3);  // the third level is cut
  std::string error;
  const auto image = pes::ParseDds(dds.bytes, &error);
  ASSERT_TRUE(image.has_value()) << error;
  EXPECT_EQ(image->mipCount, 2);
  dds.bytes.resize(128 + 31);
  EXPECT_FALSE(pes::ParseDds(dds.bytes, &error).has_value());
}

// ---- the XML files ----
const char* const CHARACTER = R"(<?xml version="1.0"?>
<config>
  <skeleton path="./body/body.skl"/>
  <model level="0" type="arm" path="./body/arm.model" material="./body/body.mtl"/>
  <model level="0" type="thigh_middle" path="./body/thigh_middle.model" material="./body/body.mtl"/>
  <model level="1" type="dmodel" path="./d/modD_collar.model" material="./d/modD.mtl"/>
  <skin id="0" path="./body/skin_bsm_1.dds"/>
  <skin id="7" path="./body/skin_bsm_7.dds"/>
</config>)";

// Stock: every setting lists something. `hidden` leaves out what the 4cc pack leaves out.
std::string Uniform(bool hidden) {
  const auto entry = [](const char* type, const char* model) {
    return std::string("<model level=\"0\" type=\"") + type + "\"\n\t path=\"./nocloth/" + model + ".model\" material=\"./common/uniform.mtl\"/>\n";
  };
  std::string x = "<config>\n" + entry("pants_nocloth", "pants") + entry("collar", "collar") + entry("sleeve_sub", "sleeve");
  x += "<shirt id=\"0\">\n" + (hidden ? std::string() : entry("shirt", "shirt_in")) + "</shirt>\n";
  x += "<shirt id=\"1\">\n" + entry("shirt", "shirt_out") + "</shirt>\n";
  x += "<glove_sleeve>\n" + (hidden ? std::string() : entry("sleeve_sub", "sleeve_glove")) + "</glove_sleeve>\n";
  x += "<socks id=\"0\">\n" + entry("uniform", "socks_middle") + "</socks>\n";
  x += "<socks id=\"2\">\n" + (hidden ? std::string() : entry("uniform", "socks_short")) + "</socks>\n";
  return x + "<!-- <model level=\"0\" type=\"shirt\" path=\"./nocloth/commented.model\"/> -->\n</config>";
}

std::vector<std::string> Names(const std::vector<pes::OldPart>& parts) {
  std::vector<std::string> out;
  for (const auto& p : parts) out.push_back(p.model.substr(p.model.rfind('/') + 1));
  std::sort(out.begin(), out.end());
  return out;
}

pes::KitConfig Kit() {
  pes::KitConfig kit;
  kit.shortSleeves = {0, 2}, kit.longSleeves = {1, 3};
  kit.shortsModel = 16, kit.collar = 105, kit.winterCollar = 7;
  return kit;
}

TEST(OldUniform, TheLookAndTheKitChooseTheStockParts) {
  const auto character = pes::ParseOldConfig(CHARACTER, ""), uniform = pes::ParseOldConfig(Uniform(false), "uniform/");
  pes::PlayerLook look;  // short sleeves, middle socks, shirt out
  EXPECT_EQ(Names(pes::OldStockParts(character, uniform, Kit(), look)),
            (std::vector<std::string>{"arm.model", "arm_cap.model", "collar_105.model", "pants_016.model", "shirt_out.model",
                                      "sleeve_short_002.model", "socks_middle.model", "thigh_middle.model"}));
  // Long sleeves: the long code, the winter collar and no bare arm.
  look.longSleeves = true, look.shirtTailOut = false;
  EXPECT_EQ(Names(pes::OldStockParts(character, uniform, Kit(), look)),
            (std::vector<std::string>{"collar_007.model", "pants_016.model", "shirt_in.model", "sleeve_long_003.model", "socks_middle.model",
                                      "thigh_middle.model"}));
  for (const auto& part : pes::OldStockParts(character, uniform, Kit(), look))
    EXPECT_TRUE(part.model.starts_with("model/character/") && part.material.starts_with("model/character/")) << part.model;
}

TEST(OldUniform, WhatTheFilesDoNotListIsNotDrawn) {
  const auto character = pes::ParseOldConfig(CHARACTER, ""), uniform = pes::ParseOldConfig(Uniform(true), "uniform/");
  pes::PlayerLook look;
  look.longSleeves = true, look.shirtTailOut = false, look.socks = 2, look.gloveId = 11;
  // Tucked, short socks, gloves over long sleeves: only the parts the kit numbers are left (the 4cc pack's 105 and 16 are empty).
  EXPECT_EQ(Names(pes::OldStockParts(character, uniform, Kit(), look)),
            (std::vector<std::string>{"collar_007.model", "pants_016.model"}));
}

TEST(OldFace, AnEntryTakesTheStockPartOfItsTypeAndPartsAreAdded) {
  const std::vector<pes::OldPart> stock = {{"neck", "a/neck.model", ""}, {"head", "a/head.model", ""}, {"eye", "a/eye.model", ""},
                                           {"handL", "a/hand_l.model", ""}, {"shirt", "a/shirt.model", ""}};
  const auto face = pes::ParseOldConfig(R"(<config>
    <model level="0" type="face_neck" path="./oral_face_*.model" material="./materials.mtl" />
    <model level="0" type="parts" path="model/character/uniform/common/711/oral_kits_u0711p0_*.model" material="./materials.mtl" />
    <model level="0" type="handL" path="./oral_handl_*.model" material="./materials.mtl" />
    <dif>
    RkFDRQUAAAA=
    </dif>
  </config>)", "face/real/71101/");
  EXPECT_EQ(Names(pes::OldWithFace(stock, face.parts)),
            (std::vector<std::string>{"eye.model", "oral_face_*.model", "oral_handl_*.model", "oral_kits_u0711p0_*.model", "shirt.model"}));
  EXPECT_EQ(face.parts[0].model, "model/character/face/real/71101/oral_face_*.model");
  EXPECT_EQ(face.faceDiff, (std::vector<uint8_t>{'F', 'A', 'C', 'E', 5, 0, 0, 0}));
}

// ---- the user's older install ----
TEST(OldInstall, DressesAManAndChangesHisKitPartsWithTheKit) {
  const char* root = std::getenv("PES17_ROOT");
  if (!root) GTEST_SKIP() << "PES17_ROOT not set";
  std::string error;
  const auto install = pes::OldInstall::Open(root, &error);
  ASSERT_TRUE(install.has_value()) << error;
  EXPECT_EQ(install->version(), 17);
  // A team of the 4cc packs, when this install has it.
  const auto first = install->Kit(711, 0, false, &error), second = install->Kit(711, 1, false, &error);
  if (!first || !second) GTEST_SKIP() << "no kits of team 711: " << error;
  pes::PlayerLook look;
  look.skin = 1;
  const auto man = install->Dress(*first, look, 71101);
  if (man.madeFace) GTEST_SKIP() << "no face folder for player 71101";
  int found = 0, worn = 0;
  for (const auto& part : man.parts) {
    const std::string at = install->Find(part.model, first->kitFile), other = install->Find(part.model, second->kitFile);
    if (!at.empty()) {
      ++found;
      EXPECT_FALSE(install->Find(part.material, first->kitFile).empty()) << part.material;
    }
    if (part.model.find("p0_") != std::string::npos && !at.empty()) {
      ++worn;
      EXPECT_NE(at, other) << part.model;
    }
  }
  EXPECT_GT(found, 3);
  EXPECT_GT(worn, 0);
  EXPECT_FALSE(man.faceDiff.empty());
  EXPECT_FALSE(install->Find(man.body.colour).empty()) << man.body.colour;
  EXPECT_FALSE(install->Find(man.body.specular).empty()) << man.body.specular;
}

}  // namespace
