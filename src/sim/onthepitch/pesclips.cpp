#include "onthepitch/pesclips.hpp"

#include <algorithm>
#include <cmath>
#include <set>
#include <string_view>

#include "pes/animetable.hpp"
#include "pes/clips.hpp"
#include "pes/locomotion.hpp"
#include "pes/strcode.hpp"
#include "rig/clip_pose.hpp"
#include "rig/rig_names.hpp"
#include "utils/animation.hpp"

namespace pes {
namespace {

// The engine's animation frame.
constexpr double kGfFrame_s = 0.01;
// A clip needs at least two frames for the engine's start/end bookkeeping.
constexpr int kMinFrames = 2;

struct FamilyPrefix {
  PesClipFamily family;
  std::string_view prefix;
};
constexpr FamilyPrefix kFamilies[] = {
    {PesClipFamily::kDodge, "dodge_"},      // ball dodges
    {PesClipFamily::kDodge, "avoidjump_"},  // human jump dodges
    {PesClipFamily::kDodge, "avoidslide_"}, // human slide dodges
    {PesClipFamily::kDodge, "goalnet_"},    // goal-net dodges
    {PesClipFamily::kDodge, "rapidstop_"},  // human stop/decelerate dodges
    {PesClipFamily::kDodge, "rapid_3_2_dodge_"},
    // The standing-tackle family: every prefix the Tackle action's sub-kind
    // group tables' rows resolve to (docs/re/pes-re-contact-port.md stage C).
    // tacklefoot_ is the tackle proper; tacklehold_* hold the carrier,
    // tacklepulled_* is pulled over, tackleshoulder_* shoulders past him, and
    // block090_/js_idle_*_passcut are the two rows the tables also reach.
    {PesClipFamily::kTackle, "tacklefoot_"},
    {PesClipFamily::kTackle, "tacklehold_"},
    {PesClipFamily::kTackle, "tacklepulled_"},
    {PesClipFamily::kTackle, "tackleshoulder_"},
    {PesClipFamily::kTackle, "block090_"},
    {PesClipFamily::kTackle, "js_idle_0_0_000_y00_tacklefoot_passcut"},
    // The locomotion family: the MOVESTEP handoff plays these as PES picks them (A-MOV). Each prefix
    // is listed once: a clip matching two prefixes would load twice.
    {PesClipFamily::kLocomotion, "step_"},
    {PesClipFamily::kLocomotion, "goto_run_"},
    {PesClipFamily::kLocomotion, "run_"},
    {PesClipFamily::kLocomotion, "walk_"},
    {PesClipFamily::kLocomotion, "side_"},
    {PesClipFamily::kLocomotion, "back_"},
    {PesClipFamily::kLocomotion, "backslant_"},
    {PesClipFamily::kLocomotion, "near_"},
    {PesClipFamily::kLocomotion, "mid_"},
    {PesClipFamily::kLocomotion, "jockey"},
    {PesClipFamily::kLocomotion, "stand_"},
    {PesClipFamily::kLocomotion, "idle_"},
    {PesClipFamily::kLocomotion, "gkmove"},
    {PesClipFamily::kLocomotion, "dm_oop_"},
    // The dribble family. ponytail: the motions the Dribble action's sub-state handlers can issue are named here by prefix, from the ones a
    // seed-7 pes-loop match issued (dribble_, dribblerun_, dribbleslide*, feint*, idle_0_3_run_, parallel_, run_; PesStall.EveryDribbleIssueIsPlayedOnTheBody
    // names any that are missing). PES's set is the motion ids the handlers read out of their tables (FUN_1407B05F0 and the 16 sub-state handlers it
    // dispatches, each picking a motion through FUN_1406B0xxx queries over the motion database); upgrade path: decode those tables, derive the
    // family from them, delete this list. idle_, parallel_ and run_ are also locomotion clips under another family: the family is the body's owner.
    {PesClipFamily::kDribble, "dribble"},
    {PesClipFamily::kDribble, "feint"},
    {PesClipFamily::kDribble, "idle_0_2_run_"},  // motions 2220 / 2221: the stand/turn series' first entries once the dribbler's order is a run
    {PesClipFamily::kDribble, "idle_0_3_run_"},
    {PesClipFamily::kDribble, "parallel_"},
    {PesClipFamily::kDribble, "run_"},
    // (The trap family is not listed here: it is every motion an Animetable cell names, loaded below.)
};

// Fox (Y up, +Z forward) -> engine (Z up, faces -Y), verbatim on both the
// vectors and the rotation axes.
Vec3 MapVec(const Vec3& v) { return {v.x, -v.z, v.y}; }
Quat MapQuat(const Quat& q) {
  const float n = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
  const float s = n > 0.0f ? 1.0f / n : 1.0f;
  return {q.x * s, -q.z * s, q.y * s, q.w * s};
}

// A key is stored to six decimals, as the .anim files hold them.
constexpr double kKeyDecimals = 1e6;
float KeyValue(float v) { return static_cast<float>(std::nearbyint(double(v) * kKeyDecimals) / kKeyDecimals); }

}  // namespace

std::optional<PesClipSet> LoadPesClips(const PeImage& exe, const PesVfs& vfs, std::string* error) {
  auto names = MotionNames(exe, vfs, error);
  if (!names) return std::nullopt;
  PesClipSet set;
  BodyClips archives(vfs);
  for (size_t m = 0; m < names->size(); ++m) {
    const std::string& name = (*names)[m];
    for (const auto& f : kFamilies) {
      if (!name.starts_with(f.prefix)) continue;
      auto blob = archives.Find(StrCode32(name), error);
      if (!blob) return std::nullopt;
      auto gani = ParseGani(*blob, error);
      if (!gani) return std::nullopt;
      set.clips.push_back({name, int(m), f.family, std::move(*gani)});
    }
  }
  // The dribble family also holds the motions of PES's parametric blend table that a field player plays: the Dribble action's stand/idle
  // handlers issue the series SetMotion (FUN_1406F14E0) over a blend group of that table (walk_1_1 .. run_5_5, the relaxed/near/guard variants,
  // the side-run and throw-in-turn groups), so the clips it plays are the group's members. The table itself separates the goalkeeper's groups only by
  // its members' motion names (`gk*`: gkmove/gkcatch height blends; docs/re/pes-re-animselect.md 2.6), so a group is the goalkeeper's when any of its
  // members is a `gk*` motion. INF: no dribbler issues a goalkeeper group (the keeper's own mover is KP_PRESS, not the Dribble action).
  const auto blend = LoadBlendTable(vfs, error);
  if (!blend) return std::nullopt;
  const auto nameOf = [&](int motion) -> const std::string* {
    return motion >= 0 && static_cast<size_t>(motion) < names->size() ? &(*names)[static_cast<size_t>(motion)] : nullptr;
  };
  std::set<int> keeperGroups;
  for (const BlendMember& member : *blend) {
    const std::string* name = nameOf(member.motionNo);
    if (name != nullptr && name->starts_with("gk")) keeperGroups.insert(member.group);
  }
  std::set<int> dribbleMotions;
  for (const PesClip& c : set.clips)
    if (c.family == PesClipFamily::kDribble) dribbleMotions.insert(c.motionNo);
  for (const BlendMember& member : *blend) {
    if (keeperGroups.count(member.group) != 0) continue;
    if (!dribbleMotions.insert(member.motionNo).second) continue;
    const std::string* name = nameOf(member.motionNo);
    if (name == nullptr) {
      *error = "pes clips: the blend table names motion " + std::to_string(member.motionNo) + " past the motion table";
      return std::nullopt;
    }
    auto blob = archives.Find(StrCode32(*name), error);
    if (!blob) return std::nullopt;
    auto gani = ParseGani(*blob, error);
    if (!gani) return std::nullopt;
    set.clips.push_back({*name, member.motionNo, PesClipFamily::kDribble, std::move(*gani)});
  }
  // The trap family: the Trap action's kind-0 chain commits a motion number into the action object (u16 +8, pes-port-TrapCutover.md)
  // that it picked from an Animetable cell (row x column), so every motion any cell names is a clip the trap can play.
  const auto table = LoadAnimetable(exe, vfs, error);
  if (!table) return std::nullopt;
  std::set<int> trapMotions;
  for (int row = 0; row < table->Layout().rows; ++row)
    for (int col = 0; col < table->Layout().cols; ++col) {
      const int motion = table->Cell(row, col).motionNo;
      if (motion >= 0) trapMotions.insert(motion);
    }
  for (const int m : trapMotions) {
    if (static_cast<size_t>(m) >= names->size()) {
      *error = "pes clips: an Animetable cell names motion " + std::to_string(m) + " past the motion table";
      return std::nullopt;
    }
    const std::string& name = (*names)[m];
    auto blob = archives.Find(StrCode32(name), error);
    if (!blob) return std::nullopt;
    auto gani = ParseGani(*blob, error);
    if (!gani) return std::nullopt;
    set.clips.push_back({name, m, PesClipFamily::kTrap, std::move(*gani)});
  }
  if (set.clips.empty()) {
    *error = "pes clips: the install's motion table names no clip of any imported family";
    return std::nullopt;
  }
  return set;
}

void LoadPesClip(blunted::Animation& animation, const PesClip& clip, const pesrig::Rig& rig) {
  const pesrig::ClipSampler sampler(clip.gani, rig);
  const int frames = std::max(kMinFrames, int(std::lround(sampler.LengthSeconds() / kGfFrame_s)));
  const int joints = std::min<int>(pesrig::BODY_NODE_COUNT, int(rig.bones.size()));
  const Vec3 bodyBind = MapVec(rig.bones[0].animGlobalPos);

  std::vector<pesrig::ClipPose> poses;
  poses.reserve(frames + 1);
  for (int f = 0; f <= frames; ++f)
    poses.push_back(sampler.Sample(std::min(f * kGfFrame_s / pesrig::PES_FRAME_S, double(clip.gani.frameCount))));

  // The player line is the root's travel from its first frame; every joint after it is a local rotation.
  float originX = 0.0f, originY = 0.0f;
  for (int f = 0; f <= frames; ++f) {
    const Vec3 p = MapVec(poses[f].bodyPosition);
    const Vec3 root{p.x - bodyBind.x, p.y - bodyBind.y, p.z - bodyBind.z};
    if (f == 0) originX = root.x, originY = root.y;
    animation.SetKeyFrame("player", f, blunted::Quaternion(blunted::QUATERNION_IDENTITY),
                          blunted::Vector3(KeyValue(root.x - originX), KeyValue(root.y - originY), KeyValue(root.z)));
  }
  for (int j = 0; j < joints; ++j)
    for (int f = 0; f <= frames; ++f) {
      const Quat q = MapQuat(j == 0 ? poses[f].bodyRotation : poses[f].local[j]);
      animation.SetKeyFrame(rig.bones[j].gfName, f, blunted::Quaternion(KeyValue(q.x), KeyValue(q.y), KeyValue(q.z), KeyValue(q.w)));
    }
  // The rest of a clip's file: its variables, which the loader also derives the clip's type and facing from.
  animation.LoadText(clip.name, "<specialvar1>\n\t" + std::to_string(int(clip.family)) + "\n</specialvar1>\n<specialvar2>\n\t" +
                                    std::to_string(clip.motionNo) + "\n</specialvar2>\n<type>\n\tspecial\n</type>\n<tpose_rig>\n\t1\n</tpose_rig>\n");
}

int PesTouchAnimFrame(int hitFrame) {
  return static_cast<int>(std::lround(hitFrame * pesrig::PES_FRAME_S / kGfFrame_s));
}

}  // namespace pes
