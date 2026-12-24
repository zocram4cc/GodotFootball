#include "pes/sound_rules.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <map>

#include "pes/inflate.hpp"

namespace pes {
namespace {

// PES's names for the numbers in its records and conditions, each list in the image's order (its address).
constexpr const char* kTouchKinds[] = {"NONE",     "SHORT_PASS", "THROUGH_PASS", "LONG_PASS", "CLEAR",    "SHOOT",  // 0x1434F80E0
                                       "DRIBBLE",  "TRAP",       "CATCH",        "PUNCHING",  "BLOCK",    "SLIDING",
                                       "TACKLE",   "BOUND",      "OBJECT",       "FIT",       "THROW",    "SETPLAY",
                                       "NOTOUCH",  "PASS"};
constexpr const char* kObjects[] = {"NONE",    "POST",       "CROSSBAR",    "CFLAG",      "POLE", "BOARD", "SIDENET",  // 0x1434A5C20
                                    "UPPERNET", "BACKNET",   "SIDENET_IN",  "UPPERNET_IN", "BACKNET_IN", "STAD", "CONE", "PANEL",
                                    "PANEL_STAND"};
constexpr const char* kFootParts[] = {"INSIDE_BALL", "INFRONT_BALL", "OUTSIDE_BALL", "INSTEP_BALL",  // 0x1434A5CA0
                                      "HEEL_BALL",   "SOLE_BALL",    "TOE_BALL"};
constexpr const char* kBodyParts[] = {"HIP",     "THIGH_L", "LEG_L", "FOOT_L", "THIGH_R", "LEG_R",  // 0x14344A990
                                      "FOOT_R",  "BELLY",   "CHEST", "NECK",   "HEAD"};
constexpr const char* kRestarts[] = {"RESTART_KIND_NONE", "KICK_OFF", "THROW_IN", "GOAL_KICK", "CORNER_KICK", "FREE_KICK",  // 0x1434A6490
                                     "PENALTY_KICK"};
constexpr const char* kFouls[] = {"KIND_NONE", "OFFSIDE", "PLAYER_CONTACT", "DIVE", "HAND"};  // 0x14351AF40
constexpr const char* kJudgements[] = {"NONE", "NORMAL", "CAUTION", "YELLOW", "RED"};            // 0x14351AF68
constexpr int kObjectTouch = 14, kBodyHead = 10, kBodyFootL = 3, kBodyFootR = 6, kHalfTime = 1;
// MI+0x1574, what stopped play, as 0x141458510 tests it for MATCH_STATUS_START.
constexpr int kStatusHalfEnd = 1, kStatusGoal = 3, kStatusOut = 4, kStatusFoul = 5;
constexpr int kSecondHalf = 3;

template <size_t N>
int IndexOf(const char* const (&list)[N], const std::string& name) {
  for (size_t i = 0; i < N; ++i)
    if (name == list[i]) return int(i);
  return -1;
}

struct Args {
  const std::vector<std::string>& a;
  // The value after "Numeric", or the name after an enum's type.
  std::string After(const char* key) const {
    for (size_t i = 0; i + 1 < a.size(); ++i)
      if (a[i] == key) return a[i + 1];
    return {};
  }
  bool Has(const char* word) const {
    for (const std::string& s : a)
      if (s == word) return true;
    return false;
  }
  // UNDER: at most, OVER: at least, else equal; PES compares whole km/h.
  bool Compare(float value) const {
    const int limit = std::atoi(After("Numeric").c_str());
    if (Has("UNDER")) return value <= float(limit);
    if (Has("OVER")) return float(limit) <= value;
    return int(value) == limit;
  }
};

bool Holds(const std::string& name, const Args& args, const MatchSound& s, const SoundTouch* t) {
  if (name == "ConditionNone" || name == "Target") return true;
  if (name == "CheckMatchEvent") return args.Has("RESTART_READY") && s.restart_ready;
  if (name == "CheckSetplayKind") return s.restart == IndexOf(kRestarts, args.After("RestartKind"));
  if (name == "CheckMatchStatusStart") {
    const std::string kind = args.After("MatchStatusKindSd");
    if (!s.status_changed) return false;
    if (kind == "END_HALF") return s.status == kStatusHalfEnd;
    if (kind == "GOAL") return s.status == kStatusGoal;
    if (kind == "LINEOUT") return s.status == kStatusOut;
    return kind == "FOUL" && s.status == kStatusFoul;
  }
  if (name == "CheckMatchPhase") return args.Has("END") && s.period > kHalfTime && s.period >= kSecondHalf;
  if (name == "CheckFoulKind") return s.foul_kind == IndexOf(kFouls, args.After("FoulKind"));
  if (name == "CheckFoulJudgementKind") return s.foul_judge == IndexOf(kJudgements, args.After("FoulJudgeKind"));
  if (name == "CheckBallBoundSpeed") return s.bounce_kmh > 0 && args.Compare(s.bounce_kmh);
  if (!t) return false;
  if (name == "CheckBallSpeed") return args.Compare(float(int(t->speed_kmh)));
  if (name == "CheckBallSpeedPrevBallTouch") return args.Compare(t->prev_kmh);
  if (name == "CheckBallTouchKindHistory") {
    if (std::atoi(args.After("Numeric").c_str()) != 0) return false;  // ponytail: only this touch is carried; no tree asks further back
    const std::string kind = args.After("BallTouchKind");
    if (kind == "PASS") return (t->kind >= 1 && t->kind <= 3) || t->kind == 16;
    return t->kind == IndexOf(kTouchKinds, kind);
  }
  if (name == "CheckBallTouchRestartKind") return t->restart != 0 && t->restart == IndexOf(kRestarts, args.After("RestartKind"));
  if (name == "CheckBallTouchFoot") return t->part == kBodyFootL || t->part == kBodyFootR;
  if (name == "CheckBallTouchPart") return args.Has("HEAD") ? t->part == kBodyHead : t->part == IndexOf(kBodyParts, args.After("Skeleton"));
  if (name == "CheckFootHitPart") return t->foot == IndexOf(kFootParts, args.After("TouchPart"));
  if (name == "CheckPosition") return args.Has("GK") && t->keeper;
  if (name == "CheckBallCollisionPart") return t->kind == kObjectTouch && t->object == IndexOf(kObjects, args.After("ObjectTouchKind"));
  return false;  // CheckProcessingSide USER (nobody plays a watched match), tutorial modes, contact details
}

}  // namespace

bool SoundRules::Load(std::span<const uint8_t> config, std::string* error) {
  auto unwrapped = UnwrapWesys(config, "se_config.bin", error);
  if (!unwrapped) return false;
  const std::vector<uint8_t>& u = *unwrapped;
  auto fail = [&] {
    *error = "se_config.bin: not a condition tree file";
    return false;
  };
  auto u32 = [&](size_t at) {
    uint32_t v = 0;
    if (at + 4 <= u.size()) std::memcpy(&v, &u[at], 4);
    return v;
  };
  // A length-prefixed string at `at`, which moves past it; empty past the end.
  auto str = [&](size_t& at) {
    const uint32_t n = u32(at);
    if (at + 4 + uint64_t(n) > u.size()) {
      at = u.size();
      return std::string();
    }
    std::string s(reinterpret_cast<const char*>(u.data()) + at + 4, n);
    at += 4 + n;
    return s;
  };
  const uint32_t sections = u32(0);
  if (sections < 4 || 4 + 12 * uint64_t(sections) > u.size()) return fail();
  auto offset = [&](uint32_t i) { return size_t(u32(4 + 12 * i + 4)); };
  auto size = [&](uint32_t i) { return size_t(u32(4 + 12 * i + 8)); };
  const size_t pool = offset(sections - 1);
  nodes_.clear(), trees_.clear();
  // Pairs of sections, a tree's shape and then its conditions; the last two hold offsets and the leaves' cue names.
  for (uint32_t s = 0; s + 3 < sections; s += 2) {
    size_t at = offset(s);
    Tree tree;
    tree.name = str(at);
    const uint32_t count = u32(at);
    at += 4;
    struct Shape { std::string type, id; std::vector<std::string> children; };
    std::vector<Shape> shapes;
    std::map<std::string, uint32_t> index;
    for (uint32_t n = 0; n < count && at < u.size(); ++n) {
      Shape shape;
      shape.type = str(at), shape.id = str(at);
      const uint32_t children = u32(at);
      at += 4;
      for (uint32_t c = 0; c < children && at < u.size(); ++c) {
        at += 4;
        shape.children.push_back(str(at));
      }
      index[shape.id] = uint32_t(nodes_.size() + shapes.size());
      shapes.push_back(std::move(shape));
    }
    if (shapes.size() != count || shapes.empty()) continue;  // SE_PV, the player voices, is laid out otherwise
    const size_t begin = offset(s + 1), end = begin + size(s + 1);
    if (end > u.size() || end < begin) return fail();
    tree.root = uint32_t(nodes_.size());
    size_t from = begin;
    std::vector<std::pair<size_t, size_t>> records(shapes.size());  // each node's data, but the root's
    for (size_t n = 1; n < shapes.size(); ++n) {
      std::string key;
      for (const std::string* part : {&shapes[n].type, &shapes[n].id}) {
        const uint32_t length = uint32_t(part->size());
        key.append(reinterpret_cast<const char*>(&length), 4).append(*part);
      }
      const std::string_view data(reinterpret_cast<const char*>(u.data()), end);
      const size_t found = data.find(key, from);
      if (found == std::string_view::npos) return fail();
      records[n] = {found + key.size(), end};
      if (n > 1) records[n - 1].second = found;
      from = found + key.size();
    }
    for (size_t n = 0; n < shapes.size(); ++n) {
      Node node;
      for (const std::string& child : shapes[n].children)
        if (const auto found = index.find(child); found != index.end()) node.children.push_back(found->second);
      const auto [first, last] = records[n];
      if (n > 0) {
        if (shapes[n].type == "D") {
          const size_t name = pool + u32(first);
          if (name >= u.size()) return fail();
          node.cue.assign(reinterpret_cast<const char*>(&u[name]), strnlen(reinterpret_cast<const char*>(&u[name]), u.size() - name));
        }
        for (size_t p = first; p + 4 <= last;) {
          const uint32_t length = u32(p);
          bool text = length >= 1 && length <= 64 && p + 4 + length <= last;
          for (uint32_t i = 0; text && i < length; ++i) text = u[p + 4 + i] >= 32 && u[p + 4 + i] < 127;
          if (!text) {
            ++p;
            continue;
          }
          const std::string word(reinterpret_cast<const char*>(&u[p + 4]), length);
          if (node.cue.empty()) {
            if (word.starts_with("Check") || word == "Target" || word == "ConditionNone") {
              // A count before a condition's name opens a new alternative.
              if (node.groups.empty() || u32(p - 4) != 0) node.groups.emplace_back();
              node.groups.back().push_back({word, {}});
            } else if (word == "PRI") {
              break;
            } else if (!node.groups.empty()) {
              node.groups.back().back().args.push_back(word);
            }
          } else if (word.ends_with("_POS")) {
            node.target = word;
          }
          p += 4 + length;
        }
      }
      nodes_.push_back(std::move(node));
    }
    trees_.push_back(std::move(tree));
  }
  return trees_.empty() ? fail() : true;
}

bool SoundRules::Walk(uint32_t index, const MatchSound& frame, const SoundTouch* touch, std::vector<SoundCue>* out) const {
  const Node& node = nodes_[index];
  bool holds = node.groups.empty();
  for (size_t g = 0; g < node.groups.size() && !holds; ++g) {
    holds = true;
    for (const Condition& c : node.groups[g]) holds = holds && Holds(c.name, {c.args}, frame, touch);
  }
  if (!holds) return false;
  if (!node.cue.empty()) {
    out->push_back({node.cue, node.target});
    return true;
  }
  for (uint32_t child : node.children)
    if (child > index && Walk(child, frame, touch, out)) return true;
  return false;
}

void SoundRules::Ask(const char* name, const MatchSound& frame, const SoundTouch* touch, std::vector<SoundCue>* out) const {
  for (const Tree& tree : trees_)
    if (tree.name == name) Walk(tree.root, frame, touch, out);
}

std::string SoundRules::Target(const std::string& cue) const {
  const auto node = std::find_if(nodes_.begin(), nodes_.end(), [&](const Node& n) { return n.cue == cue; });
  return node == nodes_.end() ? std::string() : node->target;
}

std::vector<SoundCue> SoundRules::Frame(const MatchSound& frame) const {
  std::vector<SoundCue> out;
  for (uint32_t i = 0; i < frame.touches && i < uint32_t(kSoundTouches); ++i) {
    const SoundTouch& t = frame.touch[i];
    Ask(t.kind == kObjectTouch ? "SE_02" : "SE_01", frame, &t, &out);  // the body's touches, the frame's and net's
  }
  if (frame.bounce_kmh > 0) Ask("SE_03", frame, nullptr, &out);
  // SE_05's leaves; its conditions ask which of PES's own targets (MYSET_01..04) is set, which the records say:
  // SLIDING, FALL_DOWN_OR_STAGGER, PLAYER_CONTACT.
  if (frame.slid) out.push_back({"SE_PL_TACKLE_SLIDING_01", "SE_SLIDING_POS"});
  if (frame.fell) out.push_back({"SE_PL_BODYFALL_01", "SE_FALL_LANDING_POS"});
  if (frame.jostled) out.push_back({"SE_PL_JOSTLE_01", "SE_JOSTLE_POS"});
  if (frame.restart_ready || frame.status_changed) Ask("SE_04", frame, nullptr, &out);
  return out;
}

}  // namespace pes
