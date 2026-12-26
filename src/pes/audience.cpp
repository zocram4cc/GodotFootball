#include "pes/audience.hpp"

#include "pes/inflate.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <numbers>

namespace pes {
namespace {

// File layout (0x141ad0630): two u32, one u32 block offset per (side, tier); a block is u16 id,
// u16 count, count u32 offsets; a sub-block is 6 f32 bounds, u32 records, then the records.
constexpr size_t kSlotsOffset = 8, kBoundsBytes = 24, kRecordBytes = 96;
constexpr float kRowsPerUnit = 10.0f;      // 0x142588210
constexpr float kSeatWidth_m = 0.55f;      // xmm9 at 0x141a3b61e
constexpr float kSink_m = 0.1f;            // the crowd vertex shader draws a man 10 cm below his seat
constexpr float kStandingRows = 1.2f;      // 0x141a3b781
constexpr float kStandingJitter = 0.05f;   // 0x1429f9120, times rand % 10, towards the row behind
constexpr float kHomeFrom = 0.6f, kAwayUpTo = 0.4f;  // 0x141a3ad17, 0x141a3b7f1
constexpr float kShareScale = 250.0f;      // support value -> percent, 0x141a3b7d9
constexpr float kShareCurve = 4.0f, kShareTop = 0.8f;  // 0x1425656c0, 0x142572348 (0x141a3e430)
// The draws of a man (0x141a3e430), percentages out of 100.
constexpr uint32_t kSkinFirstPercent = 51;    // below it the side's skin group, here the first
constexpr uint32_t kShirtPercent = 50;        // of supporters: a team shirt, the others clothes in its colours
constexpr uint32_t kSecondPercent = 11;       // of either: the second shirt or colour
constexpr uint32_t kFlagAbove = 30;           // a draw above it sets his flag
constexpr int kSkinGroups = 4, kFaceColumns = 10;  // faces: 10 a skin group, the first two groups share one
constexpr int kWomenFaces = 30;               // cells 30..39
// Which bodies take which faces (by body, 0x142aa4430 and 0x142aa4440): every third of the twelve dry ones and the
// second rain body are women, the fifth of each six takes faces 4 or 9 of its skin group.
constexpr int kSeasonBodies = 6, kWomanRainBody = 13;
constexpr int kWomanEvery = 3, kTwoFaceBody = 4, kTwoFaces[2] = {4, 9};
// In rain the two rain bodies stand in for some of the men of the second and sixth: the others wear the first, third,
// fourth and fifth. Measured, the rain bodies' share of the men was 20.1, 22.0, 23.6 and 23.6 % in four captured rain
// matches. PES draws a body for each of its 100 pose models (0x141a40520, tables at 0x142aa4378 and 0x142aa43a8) and
// then shares the men out among the models; that sharing is not read, so the men are dressed by the measured share.
// shortcut: PES's winter bodies (the second six) are drawn evenly, rain or not; no captured match was in winter.
constexpr uint32_t kRainBodiesPercent = 22;
constexpr int kRainBodies[2] = {12, 13}, kBodiesInRain[4] = {0, 2, 3, 4};

struct Reader {
  std::span<const uint8_t> b;
  bool ok = true;
  template <typename T>
  T At(size_t off) {
    T v{};
    if (off + sizeof(T) > b.size())
      ok = false;
    else
      std::memcpy(&v, b.data() + off, sizeof(T));
    return v;
  }
};

// PES's generator (xorshift, AudienceImpl +0x1CC).
struct Rng {
  uint32_t x;
  uint32_t Next() {
    x ^= x << 13;
    x ^= x >> 7;
    x ^= x << 5;
    return x;
  }
};

Vec3 Lerp(const Vec3& a, const Vec3& b, float t) { return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t}; }
float Distance(const Vec3& a, const Vec3& b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

bool Woman(int body) { return body < 2 * kSeasonBodies ? body % kWomanEvery == kWomanEvery - 1 : body == kWomanRainBody; }

}  // namespace

std::optional<std::array<std::array<uint8_t, 3>, 2>> AudienceTeamColours(std::span<const uint8_t> uniColor, int team) {
  constexpr size_t kTeamBytes = 85, kEntries = 5, kEntryBytes = 8, kColourAt = 2;  // UniColor.bin's records
  for (size_t at = 0; at + kTeamBytes <= uniColor.size(); at += kTeamBytes) {
    Reader r{uniColor.subspan(at, kTeamBytes)};
    if (r.At<uint32_t>(0) != uint32_t(team)) continue;
    std::optional<std::array<uint8_t, 3>> kit[2];
    for (size_t i = 0; i < r.At<uint8_t>(4); ++i) {
      const size_t entry = kEntries + i * kEntryBytes;
      const uint8_t number = r.At<uint8_t>(entry);
      if (number < 2 && !kit[number]) kit[number] = r.At<std::array<uint8_t, 3>>(entry + kColourAt);
    }
    if (!kit[0] || !r.ok) return std::nullopt;
    return std::array<std::array<uint8_t, 3>, 2>{*kit[0], kit[1].value_or(*kit[0])};
  }
  return std::nullopt;
}

AudienceMan DrawAudienceMan(uint32_t& seed, int body, bool home, int supporters) {
  Rng rng{seed};
  const auto draw = [&](uint32_t n) { return rng.Next() % n; };
  AudienceMan man;
  const int skin = draw(100) < kSkinFirstPercent ? 0 : int(draw(kSkinGroups));
  int face;
  if (Woman(body)) {
    face = kWomenFaces + int(draw(kFaceColumns));
  } else {
    face = int(draw(kFaceColumns - 2));  // columns 0..3 and 5..8 ...
    if (face >= 4) ++face;
    if (body < 2 * kSeasonBodies && body % kSeasonBodies == kTwoFaceBody) face = kTwoFaces[draw(2)];  // ... or 4 and 9
    face += std::max(skin - 1, 0) * kFaceColumns;
  }
  man.face = uint8_t(face);
  if (draw(100) < uint32_t(supporters)) {
    if (draw(100) < kShirtPercent)
      man.shirt = draw(100) < kSecondPercent ? 2 : 1;
    else
      man.teamColour = uint8_t((draw(100) < kSecondPercent ? 2 : 1) + (home ? 0 : 2));
  }
  man.colour = uint8_t(rng.Next() & 0x7f);
  man.clothes = uint8_t(rng.Next() & 0x3f);
  man.half = !(rng.Next() & 1);
  man.third = uint8_t(draw(3));
  man.flagged = draw(100) > kFlagAbove;
  seed = rng.x;
  return man;
}

int DrawAudienceBody(uint32_t& seed, AudienceWeather weather) {
  Rng rng{seed};
  int body;
  if (weather.winter)
    body = kSeasonBodies + int(rng.Next() % kSeasonBodies);
  else if (!weather.rain)
    body = int(rng.Next() % kSeasonBodies);
  else if (rng.Next() % 100 < kRainBodiesPercent)
    body = kRainBodies[rng.Next() % 2];
  else
    body = kBodiesInRain[rng.Next() % 4];
  seed = rng.x;
  return body;
}

std::optional<std::vector<AudienceRow>> ParseAudienceArea(std::span<const uint8_t> blob, std::string* error) {
  Reader r{blob};
  std::vector<AudienceRow> rows;
  int block = 0;
  for (int slot = 0; slot < kAudienceSides * kAudienceTiers && r.ok; ++slot) {
    const uint32_t at = r.At<uint32_t>(kSlotsOffset + 4 * slot);
    const int subBlocks = r.At<uint16_t>(at + 2);
    for (int i = 0; i < subBlocks && r.ok; ++i, ++block) {
      const uint32_t sub = r.At<uint32_t>(at + 4 + 4 * i);
      const uint32_t count = r.At<uint32_t>(sub + kBoundsBytes);
      for (uint32_t k = 0; k < count && r.ok; ++k) {
        const size_t rec = sub + kBoundsBytes + 4 + k * kRecordBytes;
        AudienceRow row;
        row.side = slot / kAudienceTiers;
        row.block = block;
        row.tenRows = r.At<float>(rec + 4);
        row.share[0] = r.At<float>(rec + 8);
        row.share[1] = r.At<float>(rec + 12);
        for (int c = 0; c < 4; ++c) row.corner[c] = r.At<Vec3>(rec + 16 + 12 * c);
        rows.push_back(row);
      }
    }
  }
  if (!r.ok) {
    if (error) *error = "audiarea.bin ends inside its own tables";
    return std::nullopt;
  }
  return rows;
}

// Havok packfile, version 11 with 8-byte pointers: 0x40 bytes of header, its predicate bytes, then 0x40-byte
// section headers {name[20], data start, local, global, virtual fixups, exports, ...}. Pointers inside a
// section are found through its local fixups (from, to); an object's class through its virtual fixups.
std::optional<std::vector<HavokBone>> ParseHavokSkeleton(std::span<const uint8_t> blob, std::string* error) {
  const auto fail = [&](const char* why) {
    if (error) *error = why;
    return std::nullopt;
  };
  Reader r{blob};
  if (r.At<uint32_t>(0) != 0x57E0E057u || r.At<uint8_t>(0x10) != 8) return fail("not a 64-bit Havok packfile");
  const uint32_t sections = r.At<uint32_t>(0x14);
  const size_t headers = 0x40 + r.At<uint16_t>(0x3E);
  const auto text = [&](size_t at) {
    std::string out;
    while (at < blob.size() && blob[at]) out += char(blob[at++]);
    return out;
  };
  size_t names = 0, data = 0, local = 0, global = 0, virt = 0, virtEnd = 0;
  for (uint32_t i = 0; i < sections && r.ok; ++i) {
    const size_t at = headers + i * 0x40;
    const std::string name = text(at);
    const uint32_t start = r.At<uint32_t>(at + 0x14);
    if (name == "__classnames__") names = start;
    if (name == "__data__") {
      data = start;
      local = start + r.At<uint32_t>(at + 0x18);
      global = start + r.At<uint32_t>(at + 0x1C);
      virt = start + r.At<uint32_t>(at + 0x20);
      virtEnd = start + r.At<uint32_t>(at + 0x24);
    }
  }
  size_t object = 0;
  for (size_t at = virt; at + 12 <= virtEnd && r.ok && !object; at += 12) {
    const uint32_t from = r.At<uint32_t>(at);
    if (from != 0xFFFFFFFFu && text(names + r.At<uint32_t>(at + 8)) == "hkaSkeleton") object = data + from;
  }
  if (!object) return fail("no hkaSkeleton in the packfile");
  const auto pointer = [&](size_t field) -> size_t {
    for (size_t at = local; at + 8 <= global && r.ok; at += 8)
      if (data + r.At<uint32_t>(at) == field) return data + r.At<uint32_t>(at + 4);
    r.ok = false;
    return 0;
  };
  // hkaSkeleton: parentIndices at +0x18, bones +0x28, referencePose +0x38 (hkArray: pointer, i32 size).
  const uint32_t count = r.At<uint32_t>(object + 0x30);
  if (!r.ok || count == 0 || count > 256) return fail("hkaSkeleton without bones");
  const size_t parents = pointer(object + 0x18), bones = pointer(object + 0x28), pose = pointer(object + 0x38);
  std::vector<HavokBone> out(count);
  for (uint32_t i = 0; i < count && r.ok; ++i) {
    out[i].name = text(pointer(bones + 16 * i));
    out[i].parent = r.At<int16_t>(parents + 2 * i);
    out[i].rotation = r.At<Quat>(pose + 48 * i + 16);  // hkQsTransform: translation, rotation, scale
    if (out[i].parent >= int(i)) return fail("hkaSkeleton parents out of order");
  }
  if (!r.ok) return fail("the packfile ends inside its own tables");
  return out;
}

std::optional<std::map<std::string, std::string>> ParseAnimePack(std::span<const uint8_t> blob, std::string* error) {
  const auto data = UnwrapWesys(blob, "audience anime pack", error);
  if (!data) return std::nullopt;
  Reader r{*data};
  std::map<std::string, std::string> files;
  const uint32_t count = r.At<uint32_t>(0);
  for (uint32_t i = 0; i < count && r.ok; ++i) {
    const uint32_t at = r.At<uint32_t>(8 + 12 * i), size = r.At<uint32_t>(12 + 12 * i);
    size_t name = r.At<uint32_t>(16 + 12 * i);
    if (size_t(at) + size > data->size()) r.ok = false;
    if (!r.ok) break;
    std::string key;
    while (name < data->size() && (*data)[name]) key += char((*data)[name++]);
    files[key] = std::string(data->begin() + at, data->begin() + at + size);
  }
  if (!r.ok) {
    if (error) *error = "audience anime pack ends inside its own tables";
    return std::nullopt;
  }
  return files;
}

namespace {

// The value of attribute `name` in one XML tag.
std::string Attribute(std::string_view tag, std::string_view name) {
  const std::string key = " " + std::string(name) + "=\"";
  const size_t at = tag.find(key);
  if (at == std::string_view::npos) return {};
  const size_t from = at + key.size(), to = tag.find('"', from);
  return to == std::string_view::npos ? std::string() : std::string(tag.substr(from, to - from));
}
int Number(std::string_view tag, std::string_view name) { return std::atoi(Attribute(tag, name).c_str()); }

// Calls `each` with every tag of the XML, without its brackets.
template <typename F>
void Tags(const std::string& xml, F each) {
  for (size_t at = xml.find('<'); at != std::string::npos; at = xml.find('<', at + 1)) {
    const size_t end = xml.find('>', at);
    if (end == std::string::npos) return;
    each(std::string_view(xml).substr(at + 1, end - at - 1));
  }
}

}  // namespace

std::vector<AnimeOrder> ParseAnimeSet(const std::string& xml) {
  std::vector<AnimeOrder> orders;
  Tags(xml, [&](std::string_view tag) {
    if (!tag.starts_with("Order ")) return;
    const int model = Number(tag, "Model");
    if (model < 0 || model > 255) return;
    if (size_t(model) >= orders.size()) orders.resize(model + 1);
    orders[model] = {Attribute(tag, "Transition"), Number(tag, "BlendFrame")};
  });
  return orders;
}

std::map<std::string, std::array<std::string, 2>> ParseAnimeControl(const std::string& xml) {
  std::map<std::string, std::array<std::string, 2>> control;
  Tags(xml, [&](std::string_view tag) {
    if (tag.starts_with("Data ")) control[Attribute(tag, "Sound")] = {Attribute(tag, "Home"), Attribute(tag, "Away")};
  });
  return control;
}

std::vector<AnimeNode> ParseTransition(const std::string& xml) {
  std::vector<AnimeNode> nodes;
  std::vector<std::vector<int>> ends;  // by id
  std::map<int, int> byId;
  Tags(xml, [&](std::string_view tag) {
    if (tag.starts_with("Node ")) {
      byId[Number(tag, "Id")] = int(nodes.size());
      nodes.emplace_back();
      ends.emplace_back();
    } else if (nodes.empty()) {
      return;
    } else if (tag.starts_with("Connector ")) {
      ends.back().push_back(Number(tag, "End"));
    } else if (tag.starts_with("Anime ")) {
      AnimeNode& n = nodes.back();
      n.clip = Attribute(tag, "Name");
      n.blendFrames = Number(tag, "BlendFrame");
      n.loopMin = std::max(1, Number(tag, "LoopMin"));
      n.loopMax = std::max(n.loopMin, Number(tag, "LoopMax"));
    }
  });
  for (size_t i = 0; i < nodes.size(); ++i)
    for (const int id : ends[i])
      if (const auto it = byId.find(id); it != byId.end()) nodes[i].next.push_back(it->second);
  return nodes;
}

namespace {

// Takes one of the current node's ways on, at `at`; false when it leads nowhere with a clip.
bool Step(AnimePlayer& p, const std::vector<int>& clips, const std::vector<int>& lengths, double at) {
  const AnimeNode& here = (*p.graph)[p.node];
  if (here.next.empty()) return false;
  Rng rng{p.seed};
  const int node = here.next[rng.Next() % here.next.size()];
  const uint32_t roll = rng.Next();
  p.seed = rng.x;
  const AnimeNode& next = (*p.graph)[node];
  const int clip = clips[node];
  if (clip < 0 || lengths[clip] <= 0) return false;
  p.node = node;
  p.from = p.clip, p.fromStart = p.start;
  p.clip = clip, p.start = at, p.blend = next.blendFrames;
  p.end = at + double(lengths[clip]) * (next.loopMin + int(roll % uint32_t(next.loopMax - next.loopMin + 1)));
  return true;
}

}  // namespace

void AnimePlayer::Play(const std::vector<AnimeNode>& g, const std::vector<int>& clips, const std::vector<int>& lengths,
                       double now, double blendFrames) {
  if (g.empty()) return;
  graph = &g;
  node = 0;
  if (Step(*this, clips, lengths, now)) blend = blendFrames;
}

bool AnimePlayer::Advance(const std::vector<int>& clips, const std::vector<int>& lengths, double now) {
  while (graph && now >= end)
    if (!Step(*this, clips, lengths, end)) return false;
  return graph != nullptr;
}

std::vector<AudienceSeat> AudienceSeatsOf(std::span<const AudienceRow> rows, int layout, AudienceWeather weather) {
  // Facing per side as PES sets it (0x141ad09e6): towards the pitch.
  constexpr float pi = std::numbers::pi_v<float>;
  constexpr float kYaw[kAudienceSides] = {pi, 0.0f, pi / 2, -pi / 2};
  std::vector<AudienceSeat> seats;
  Rng rng{0x2545F491u};  // PES's seed is the clock's; any non-zero one gives the same kind of crowd
  for (const AudienceRow& row : rows) {
    // The integer part of the support value marks a standing quad (0x141a3b707..0x141a3b781).
    const float raw = std::trunc(row.share[layout & 1] * 1000.0f) / 1000.0f;
    const bool standing = raw >= 2.0f && raw < 4.0f;
    const float v = raw >= 4.0f ? raw - 4.0f : raw >= 2.0f ? raw - 2.0f : raw;
    const bool home = v >= kHomeFrom;
    const float percent = home ? std::trunc((v - kHomeFrom) * kShareScale) : v <= kAwayUpTo ? std::trunc((kAwayUpTo - v) * kShareScale) : 0.0f;
    const float share = std::clamp((std::exp(percent / 100.0f * kShareCurve) - 1.0f) / (std::exp(kShareCurve) - 1.0f), 0.0f, 1.0f);
    const auto supporters = uint32_t(share * kShareTop * 100.0f);

    int count = uint8_t(row.tenRows * kRowsPerUnit);
    if (standing) count = int(float(count) * kStandingRows);
    const Vec3 &A = row.corner[0], &B = row.corner[1], &C = row.corner[2], &D = row.corner[3];
    for (int i = 0; i < count; ++i) {
      const float t = float(i) / float(count), next = float(i + 1) / float(count);
      const Vec3 from = Lerp(D, C, t), to = Lerp(A, B, t);
      const Vec3 fromNext = Lerp(D, C, next), toNext = Lerp(A, B, next);
      const int n = int(Distance(from, to) / kSeatWidth_m);
      const float offset = standing && (i & 1) ? 1.0f : 0.5f;  // standing rows are staggered
      for (int s = 0; s < n; ++s) {
        AudienceSeat seat;
        seat.pos = Lerp(from, to, (offset + float(s)) / float(n));
        if (standing) seat.pos = Lerp(seat.pos, Lerp(fromNext, toNext, (offset + float(s)) / float(n)), float(rng.Next() % 10) * kStandingJitter);
        seat.pos.y -= kSink_m;
        seat.yaw = kYaw[row.side];
        seat.standing = standing;
        seat.block = row.block;

        seat.away = home ? 0 : 1;
        seat.body = uint8_t(DrawAudienceBody(rng.x, weather));
        seat.man = DrawAudienceMan(rng.x, seat.body, home, int(supporters));
        seats.push_back(seat);
      }
    }
  }
  return seats;
}

}  // namespace pes
