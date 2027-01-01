#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <span>

#include "pes/fox2.hpp"
#include "pes/fpk.hpp"
#include "pes/vfs.hpp"

namespace {

namespace fs = std::filesystem;

class StadiumPacks : public testing::Test {
 protected:
  void SetUp() override {
    folder_ = fs::path(testing::TempDir()) / testing::UnitTest::GetInstance()->current_test_info()->name();
    fs::remove_all(folder_);
  }
  void TearDown() override { fs::remove_all(folder_); }
  void Put(const std::string& path, const std::string& text) {
    fs::create_directories((folder_ / path).parent_path());
    std::ofstream(folder_ / path, std::ios::binary) << text;
  }
  fs::path folder_;
};

std::string Text(std::span<const uint8_t> bytes) { return {bytes.begin(), bytes.end()}; }

TEST_F(StadiumPacks, AreFoundByTheirNoteOrTheirFiles) {
  Put("a/note.txt", "\xEF\xBB\xBFSlot: 43\r\nName: The Bar & Lounge\r\n");
  Put("a/#Win/st043.fpk", "x");
  Put("017 - twice/017 - twice/#Win/st017.fpk", "x");
  Put("b/note.txt", "slot: 56\nname: The Bar & Lounge\n");
  Put("b/#Win/anything.fpk", "x");
  Put("none/readme.txt", "no stadium");
  Put("no number/#Win/hall.fpk", "x");
  const auto packs = pes::FindStadiumPacks(folder_.string());
  ASSERT_EQ(packs.size(), 3u);
  EXPECT_EQ(packs[0].name, "017 - twice");
  EXPECT_EQ(packs[0].slot, 17);
  EXPECT_EQ(packs[1].name, "The Bar & Lounge");
  EXPECT_EQ(packs[1].slot, 43);
  EXPECT_EQ(packs[2].name, "The Bar & Lounge (2)");
  EXPECT_EQ(packs[2].slot, 56);
  EXPECT_TRUE(pes::FindStadiumPacks((folder_ / "is not there").string()).empty());
}

TEST_F(StadiumPacks, LieInFrontUntilTheNext) {
  Put("one/#Win/st043.fpk", "whole");
  Put("one/#Win/st043_fpk_extracted/st043.fmdl", "not wanted: there is a whole one");
  Put("one/sourceimages/#windx11/wall.dds", "picture");
  Put("one/thumb/st043.dds", "thumb");
  Put("two/#Win/light_st043_fpkd_extracted/a.fox2.xml", "<?xml?>");
  Put("two/#Win/light_st043_fpkd_extracted/b.bin", "");
  const auto packs = pes::FindStadiumPacks(folder_.string());
  ASSERT_EQ(packs.size(), 2u);
  pes::PesVfs vfs;
  std::string error;
  ASSERT_TRUE(vfs.LayStadium(&packs[0], &error)) << error;
  EXPECT_EQ(Text(*vfs.Read("asset/model/bg/ST043/#win/st043.fpk", &error)), "whole");
  EXPECT_EQ(Text(*vfs.Read("Asset/model/bg/st043/sourceimages/#windx11/wall.ftex", &error)), "picture");
  EXPECT_EQ(Text(*vfs.Read("common/render/thumbnail/stadium/st043.dds", &error)), "thumb");
  ASSERT_TRUE(vfs.LayStadium(&packs[1], &error)) << error;
  EXPECT_FALSE(vfs.Exists("Asset/model/bg/st043/#Win/st043.fpk"));
  const auto light = vfs.Read("Asset/model/bg/st043/#Win/light_st043.fpkd", &error);
  ASSERT_TRUE(light) << error;
  const auto pack = pes::FpkArchive::Parse(*light, &error);
  ASSERT_TRUE(pack) << error;
  ASSERT_EQ(pack->entries.size(), 2u);
  EXPECT_EQ(pack->entries[0].path, "a.fox2");
  EXPECT_EQ(Text(*pack->Fox2Member(*light, &error)), "<?xml?>");
  ASSERT_TRUE(vfs.LayStadium(nullptr, &error));
  EXPECT_TRUE(vfs.List("").empty());
}

TEST_F(StadiumPacks, WithASceneOfItsOwnIsRidOfWhatPesAddsToIts) {
  const std::string in_game = "game/livecpk/Asset/model/bg/st043/", day = "Asset/model/bg/st043/#Win/st043_df.fpkd", night = "Asset/model/bg/st043/#Win/st043_nf.fpkd";
  Put("game/sider.ini", "[sider]\nlivecpk.enabled = 1\ncpk.root = \".\\livecpk\"\n");
  fs::create_directories(folder_ / "game/Data");
  for (const char* file : {"#Win/st043.fpkd", "#Win/st043_df.fpkd", "#Win/st043_nf.fpkd", "pitch/#Win/pitch_st043.fpkd"}) Put(in_game + file, "PES");
  Put("packs/scene/#Win/st043.fpkd", "pack");
  Put("packs/scene/#Win/st043_nf.fpkd", "pack");
  Put("packs/walls/#Win/readme_st043.txt", "only pictures");
  Put("packs/walls/sourceimages/#windx11/wall.dds", "pack");
  const auto packs = pes::FindStadiumPacks((folder_ / "packs").string());
  ASSERT_EQ(packs.size(), 2u);
  pes::PesVfs vfs;
  std::string error;
  ASSERT_TRUE(vfs.Mount((folder_ / "game").string(), &error, {.sider = true})) << error;
  ASSERT_TRUE(vfs.Exists(day));
  ASSERT_TRUE(vfs.LayStadium(&packs[0], &error)) << error;
  EXPECT_FALSE(vfs.Exists(day));
  EXPECT_EQ(Text(*vfs.Read(night, &error)), "pack");
  EXPECT_TRUE(vfs.Exists("Asset/model/bg/st043/pitch/#Win/pitch_st043.fpkd"));
  ASSERT_TRUE(vfs.LayStadium(&packs[1], &error)) << error;
  EXPECT_EQ(Text(*vfs.Read(day, &error)), "PES");
  EXPECT_EQ(Text(*vfs.Read(night, &error)), "PES");
}

TEST(Fox2AsText, HoldsTheSameKindsOfValues) {
  const std::string xml = R"(<?xml version="1.0"?><fox><entities>
    <entity class="StadiumModel" addr="0x00000800"><staticProperties>
      <property name="name" type="String" container="StaticArray"><value>a &amp; b</value></property>
      <property name="children" type="EntityHandle" container="List" />
      <property name="transform" type="EntityPtr" container="StaticArray"><value>0x00000900</value></property>
      <property name="names" type="EntityPtr" container="StringMap"><value key="C1">0x1400</value><value key="F1">0x1800</value></property>
      <property name="at" type="Vector3" container="StaticArray"><value x="1" y="-2.5" z="3e1" w="0" /></property>
      <property name="isDynamic" type="bool" container="StaticArray"><value>true</value></property>
      <property name="level" type="int32" container="StaticArray"><value>-8</value></property>
      <property name="empty" type="String" container="StaticArray"><value /></property>
    </staticProperties></entity></entities></fox>)";
  std::string error;
  const auto file = pes::ParseFox2({reinterpret_cast<const uint8_t*>(xml.data()), xml.size()}, &error);
  ASSERT_TRUE(file) << error;
  ASSERT_EQ(file->entities.size(), 1u);
  const auto& e = file->entities[0];
  EXPECT_EQ(e.className, "StadiumModel");
  EXPECT_EQ(e.Find("name")->values[0].s, "a & b");
  EXPECT_TRUE(e.Find("children")->values.empty());
  EXPECT_EQ(e.Find("transform")->values[0].u, 0x900u);
  EXPECT_EQ(e.Find("names")->keys, (std::vector<std::string>{"C1", "F1"}));
  EXPECT_EQ(e.Find("names")->values[1].u, 0x1800u);
  EXPECT_FLOAT_EQ(e.Find("at")->values[0].v3.y, -2.5f);
  EXPECT_TRUE(e.Find("isDynamic")->values[0].b);
  EXPECT_EQ(e.Find("level")->values[0].i, -8);
  EXPECT_EQ(e.Find("empty")->values[0].s, "");
}

}  // namespace
