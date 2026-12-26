#include <gtest/gtest.h>

#include "pes/match_frame.hpp"

// The walk-in's Env record as PES holds it (stadium 54): its cameramen, coaches and bench are off, its banners on. PES's frame
// of that moment has only the cameramen's bags at the foot of the stands.
TEST(PesStaff, TheWalkInSwitchesOffEveryCameraman) {
  const uint8_t record[pes::kShownBytes] = {1, 0x0F, 1, 1, 0x0C, 0x0F, 0, 0x0F, 0, 0, 1, 1, 1};
  const uint32_t hidden = pes::SceneHidden(record);
  for (uint32_t side = 0; side < 4; ++side) {
    EXPECT_TRUE(hidden >> (pes::kShownCameramen + side) & 1);
    EXPECT_FALSE(hidden >> (pes::kShownOthers + side) & 1);
    EXPECT_FALSE(hidden >> (pes::kShownStands + side) & 1);
  }
  EXPECT_TRUE(hidden >> pes::kShownCoaches & 1);
  EXPECT_TRUE(hidden >> pes::kShownBench & 1);
  EXPECT_FALSE(hidden >> pes::kShownCheer & 1);
}

#include "pes/ask.hpp"
#include "pes/fpk.hpp"
#include "pes/gani.hpp"
#include "pes/staff.hpp"
#include "pes_install.hpp"

// Every stadium's two packs (docs/re/pes-re-pitch-people.md) hold together: the staff pack's men have a model, clips and a rig
// that are all in the pack, and the rig turns every bone of the clips' skeleton by a track the clips have. A 4cc install ships
// partial packs: a placed model its pack lacks is not drawn, as for the stadium's scene.
TEST(PesStaff, EveryStadiumsPacksHoldTogether) {
  REQUIRE_INSTALL_VFS("needs the install's staff packs");
  int animated = 0, still = 0;
  for (int id = 1; id < 100; ++id)
  for (const std::string& path : pes::StaffPacks(id)) {
    if (!vfs.Exists(path) || !vfs.Exists(path + "d")) continue;
    const auto pack = vfs.Read(path, &err), fpkd = vfs.Read(path + "d", &err);
    ASSERT_TRUE(pack && fpkd) << path << ": " << err;
    const auto staff = pes::ReadStaff(*fpkd, &err);
    ASSERT_TRUE(staff) << path << ": " << err;
    if (staff->men.empty()) continue;  // an empty override
    const auto fpk = pes::FpkArchive::Parse(*pack, &err);
    ASSERT_TRUE(fpk) << path << ": " << err;
    const auto member = [&](const std::string& name) -> std::span<const uint8_t> {
      for (const auto& e : fpk->entries)
        if (e.path == name) return std::span(*pack).subspan(e.offset, e.size);
      return {};
    };
    for (const pes::StaffMan& man : staff->men) {
      if (member(man.model).empty()) continue;
      if (man.anime < 0) {
        ++still;
        continue;
      }
      ++animated;
      const pes::StaffAnime& anime = staff->animes[size_t(man.anime)];
      ASSERT_FALSE(anime.clips.empty()) << path;
      const auto names = pes::ParseAsk(member(anime.animSkeleton), &err);
      ASSERT_TRUE(names) << path << ": " << anime.animSkeleton << ": " << err;
      const auto tracks = pes::ParseStaffRig(member(anime.rig), *names, &err);
      ASSERT_TRUE(tracks) << path << ": " << anime.rig << ": " << err;
      for (const std::string& name : anime.clips) {
        const auto clip = pes::ParseGani(member(name), &err);
        ASSERT_TRUE(clip) << path << ": " << name << ": " << err;
        for (const pes::StaffTrack& t : *tracks) {
          ASSERT_NE(t.turn, pes::StaffTurn::None) << path << ": " << anime.rig;
          EXPECT_LT(size_t(t.unit), clip->units.size()) << path << ": " << name;
        }
      }
    }
  }
  EXPECT_GT(animated, 0);
  EXPECT_GT(still, 0);
}
