// The cue sheet: @UTF tables, their AFS2 archives and the walk from a cue to its waves. The @UTF and AFS2 layouts are CRI's.
#include "pes/sound_bank.hpp"

#include <algorithm>
#include <bit>
#include <cstring>

#include "pes/big_endian.hpp"

namespace pes {
namespace {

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
constexpr int kDeepest = 8;                           // synths and sequences inside one another

// The commands of a row of a command table: each a code, a size and that many bytes. f(code, size, bytes) says whether to go on.
template <class F>
void EachCommand(std::span<const uint8_t> data, F&& f) {
  for (size_t i = 0; i + 3 <= data.size();) {
    const uint32_t code = Be(&data[i], 2), size = data[i + 2];
    if (code == kEnd || i + 3 + size > data.size() || !f(code, size, data.data() + i + 3)) return;
    i += 3 + size;
  }
}

}  // namespace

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
  EachCommand(commands.Data(row, "Command"), [&](uint32_t code, uint32_t size, const uint8_t* v) {
    if (code == kVolume && size == 2) route->volume *= float(Be(v, 2)) * kVolumeUnit;
    if (code == kCategory)
      for (uint32_t c = 0; c + 4 <= size; c += 4)
        if (const uint32_t id = Be(v + c, 4); std::find(route->categories.begin(), route->categories.end(), id) == route->categories.end())
          route->categories.push_back(id);
    if (code == kAttack && size >= 2) route->attack_ms = int(Be(v, 2));
    if (code == kRelease && size >= 2) route->release_ms = int(Be(v, 2));
    if (code == kBusSend && size == 4) route->sends.emplace_back(int(Be(v, 2)), float(Be(v + 2, 2)) * kSendUnit);
    return true;
  });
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

void SoundBank::AddWave(uint32_t index, int delay_ms, SoundRoute route, std::vector<Wave>* out) const {
  if (index >= wave_.rows) return;
  const bool streams = wave_.Int(index, "Streaming") != 0;
  const Archive& archive = streams ? stream_ : memory_;
  const uint32_t id = wave_.Int(index, streams ? "StreamAwbId" : "MemoryAwbId", wave_.Int(index, "Id"));
  if (const auto found = archive.find(id); found != archive.end())
    out->push_back({delay_ms, id | (streams ? 1u << 16 : 0u), found->second, std::move(route), {}});
}

uint32_t SoundBank::SynthChildren(uint32_t index, int delay_ms, SoundRoute* route, std::vector<Child>* out) const {
  Apply(synthCommands_, synth_.Int(index, "CommandIndex", ~0u), route);
  Curves(synth_, index, delay_ms, route);
  const auto items = synth_.Data(index, "ReferenceItems");
  for (size_t i = 0; i + 4 <= items.size(); i += 4) out->push_back({Be(&items[i], 2), Be(&items[i + 2], 2), 0});
  return synth_.Int(index, "Type");
}

size_t SoundBank::TrackCount(uint32_t sequence) const {
  return std::min<size_t>(sequence_.Int(sequence, "NumTracks"), sequence_.Data(sequence, "TrackIndex").size() / 2);
}

// The track's number in the track table, and its commands.
std::span<const uint8_t> SoundBank::TrackCommands(uint32_t sequence, size_t track) const {
  const uint32_t number = Be(&sequence_.Data(sequence, "TrackIndex")[2 * track], 2);
  return event_.Data(track_.Int(number, "EventIndex", ~0u), "Command");
}

// A selector's track carries the label it plays for, as a string of the bank.
bool SoundBank::Chosen(uint32_t sequence, size_t track, std::span<const std::string> labels) const {
  const auto values = sequence_.Data(sequence, "TrackValues");
  if (2 * track + 2 > values.size()) return true;
  const std::string label = strings_.Str(Be(&values[2 * track], 2), "StringValue");
  return labels.empty() ? std::find(std::begin(kSelected), std::end(kSelected), label) != std::end(kSelected)
                        : std::find(labels.begin(), labels.end(), label) != labels.end();
}

uint32_t SoundBank::SequenceChildren(uint32_t index, int delay_ms, SoundRoute* route, std::span<const std::string> labels, std::vector<Child>* out) const {
  const uint32_t type = sequence_.Int(index, "Type");
  Apply(sequenceCommands_, sequence_.Int(index, "CommandIndex", ~0u), route);
  Curves(sequence_, index, delay_ms, route);
  const auto tracks = sequence_.Data(index, "TrackIndex");
  for (size_t t = 0; t < TrackCount(index); ++t) {
    if (type == kPlaySelected && !Chosen(index, t, labels)) continue;
    int delay = 0;
    EachCommand(TrackCommands(index, t), [&](uint32_t code, uint32_t size, const uint8_t* p) {
      if (code == kWait && size == 4) delay += int(Be(p, 4));
      if ((code == kNoteOn && size == 4) || (code == kNoteOnWithNo && size == 6)) {
        out->push_back({Be(p, 2), Be(p + 2, 2), delay, Be(&tracks[2 * t], 2)});
        return false;  // ponytail: one note a track, which is all this game's effect banks write
      }
      return true;
    });
  }
  return type;
}

void SoundBank::Walk(uint32_t kind, uint32_t index, uint32_t pick, int delay_ms, int depth, SoundRoute route, std::span<const std::string> labels,
                     std::vector<Wave>* out) const {
  if (depth > kDeepest) return;
  if (kind == kRefWave) return AddWave(index, delay_ms, std::move(route), out);
  if (kind == kRefLink) {
    if (index < links_.rows)
      out->push_back({delay_ms, 0, {}, std::move(route), strings_.Str(links_.Int(index, "StringIndex"), "StringValue")});
    return;
  }
  std::vector<Child> children;
  uint32_t type = kPlayAll;
  if (kind == kRefSynth && index < synth_.rows)
    type = SynthChildren(index, delay_ms, &route, &children);
  else if ((kind == kRefSequence || kind == kRefRegion) && index < sequence_.rows)
    type = SequenceChildren(index, delay_ms, &route, labels, &children);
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
  for (size_t t = 0; t < TrackCount(sequence); ++t) {
    int ms = 0;
    EachCommand(TrackCommands(sequence, t), [&](uint32_t code, uint32_t size, const uint8_t* p) {
      if (code == kWait && size == 4) ms += int(Be(p, 4));
      if (code == kMark && size == 4) out.push_back({ms, Be(p, 4), {}});
      if (code == kMarkWithText && size == 6) out.push_back({ms, Be(p, 4), strings_.Str(Be(p + 4, 2), "StringValue")});
      return true;
    });
  }
  return out;
}

std::vector<SoundBank::Wave> SoundBank::Cue(const std::string& name, uint32_t pick, std::span<const std::string> labels) const {
  std::vector<Wave> out;
  if (const auto found = cues_.find(name); found != cues_.end())
    Walk(cue_.Int(found->second, "ReferenceType"), cue_.Int(found->second, "ReferenceIndex"), pick, 0, 0, {}, labels, &out);
  return out;
}

}  // namespace pes
