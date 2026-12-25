// The start, the stop and the questions about a sound, where PES hands them to its voices. The voices and the middleware (CRI ADX2) below them do not
// run here: nothing would ever sound, and PES would ask again and again for what it wants to hear.
#include "pes_match_sound.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <optional>

#include "pes/sound_bank.hpp"
#include "pes_match_memory.hpp"
#include "pes_state.hpp"

namespace {

// The open cue sheets: a list (std::list, the newest first when walked by the second word), each with CRI's object for the .acb.
constexpr uint64_t kSheets = 0x1437F1820, kSheetNext = 0x08, kSheetAcb = 0x18, kSheetMask = 0x28, kSheetNumber = 0x2E;
constexpr uint64_t kAcbTable = 0x18, kAcbName = 0x1F0;  // its bytes ("@UTF"), its name
constexpr uint16_t kEverySheet = 0xFFFF;

// An order to play (0x141480C60 and its neighbours fill it in).
constexpr uint64_t kOrderName = 0x00, kOrderLabels = 0x08, kOrderTag = 0x10, kOrderCue = 0x14, kOrderFade = 0x18, kOrderKind = 0x28, kOrderLabelCount = 0x2C,
                   kOrderMask = 0x2E, kOrderFlags = 0x30;
constexpr uint32_t kByNumber = 1;  // a flag: kOrderCue instead of the name

// A handle: the voice in bits 0 to 15, a running number above it, bit 48. Two other marks name more than one sound (0x141B7FDC0).
constexpr uint64_t kOneSound = 1ull << 48, kOneCue = 1ull << 49, kOneTag = 1ull << 50, kAllSounds = ~0ull;
constexpr uint64_t kRunningNumber = 0x1437F1844;
constexpr uint32_t kLastNumber = 0x7FFFFFFF;

constexpr uint32_t kNoSuchSound = 0x80000010, kNoFreeVoice = 0x80000030, kNoSuchCue = 0x80000110;
constexpr size_t kVoices = 256;
constexpr uint32_t kPlays = 0x100000;  // in a voice's flags, what 0x141480C10 asks for

// What 0x141B7FDC0 is asked to do with the sounds, by the function that would do it to PES's voice.
constexpr uint64_t kDoStop = 0x141B80FE0, kDoTellFlags = 0x141B80D10, kDoSetVolume = 0x141B81020, kDoSetControl = 0x141B80DC0;
constexpr int kTick_ms = 10;  // PES hands fades over in these
constexpr int kFramesPerS = 60, kMsPerS = 1000;

struct Sheet {
  pes::SoundBank bank;
  std::string name;
};
struct Mark {
  int64_t frame;
  uint32_t number;
  std::string text;
};
struct Voice {
  uint64_t handle = 0;  // 0: free
  uint32_t tag = 0, cue = 0;
  uint16_t sheet = 0;
  std::optional<int64_t> end;  // the frame; none: until it is stopped
  std::vector<Mark> marks;     // those to come
  SoundEvent start;
  std::optional<float> volume;
  std::map<std::string, float> controls;
};

std::map<uint64_t, Sheet> g_sheets;  // by CRI's object
Voice g_voices[kVoices];
std::deque<SoundEvent> g_events;
int64_t g_frame = 0;


void Tell(SoundEvent event) {
#ifdef PES_EMULATE
  constexpr const char* kKinds[] = {"start", "stop", "volume", "control"};
  std::fprintf(stderr, "SOUND %lld %s %llx %s %.3f %d", static_cast<long long>(g_frame), kKinds[event.kind], static_cast<unsigned long long>(event.handle),
               event.name.c_str(), double(event.volume), event.ms);
  for (const auto& [selector, label] : event.labels) std::fprintf(stderr, " %s=%s", selector.c_str(), label.c_str());
  std::fprintf(stderr, "\n");
#endif
  g_events.push_back(std::move(event));
}

uint32_t Playback(uint64_t handle) { return uint32_t(handle >> 16) & kLastNumber; }  // the number of CRI's playback: any that is one sound's
int64_t Frames(int64_t ms) { return (ms * kFramesPerS + kMsPerS - 1) / kMsPerS; }

const Sheet& Open(uint64_t acb) {
  const auto [found, is_new] = g_sheets.try_emplace(acb);
  Sheet& sheet = found->second;
  if (!is_new) return sheet;
  sheet.name = Text(At<uint64_t>(acb + kAcbName));
  const uint8_t* bytes = reinterpret_cast<const uint8_t*>(At<uint64_t>(acb + kAcbTable));
  const size_t size = 8 + (size_t(bytes[4]) << 24 | size_t(bytes[5]) << 16 | size_t(bytes[6]) << 8 | bytes[7]);
  std::string error;
  if (!sheet.bank.Open({bytes, bytes + size}, {}, &error)) std::fprintf(stderr, "pes_match: PES's cue sheet %s: %s\n", sheet.name.c_str(), error.c_str());
  return sheet;
}

template <class F>
void EachSheet(F&& f) {
  const uint64_t list = At<uint64_t>(kSheets);
  if (!list) return;
  for (uint64_t node = At<uint64_t>(list + kSheetNext); node != list; node = At<uint64_t>(node + kSheetNext))
    if (!f(node, At<uint64_t>(node + kSheetAcb))) return;
}

// A cue that is only a door to one of another sheet is as long as that one.
std::optional<int64_t> Length_ms(const Sheet& sheet, const std::string& cue) {
  const pes::SoundBank::Length length = sheet.bank.LengthOf(cue);
  if (length.link.empty()) return length.ms;
  std::optional<int64_t> out = 0;
  EachSheet([&](uint64_t, uint64_t acb) {
    const Sheet& other = Open(acb);
    if (!other.bank.Has(length.link)) return true;
    out = other.bank.LengthOf(length.link).ms;
    return false;
  });
  return out;
}

bool Means(uint64_t id, const Voice& voice) {
  if (!voice.handle) return false;
  if (id == kAllSounds) return true;
  if (id & kOneSound) return voice.handle == id;
  if (id & kOneCue) return voice.sheet == uint16_t(id >> 32) && voice.cue == uint32_t(id);
  return (id & kOneTag) && voice.tag == uint32_t(id);
}

}  // namespace

std::deque<SoundEvent>& SoundEvents() { return g_events; }

std::vector<std::string> OpenSoundBanks() {
  std::vector<std::string> out;
  EachSheet([&](uint64_t, uint64_t acb) { return out.push_back(Text(At<uint64_t>(acb + kAcbName))), true; });
  return out;
}

void SetSoundFrame(int frame) {
  g_frame = frame;
  for (Voice& voice : g_voices)
    if (voice.end && *voice.end <= g_frame) voice = {};
  // A closed sheet's object may come back as another's.
  std::erase_if(g_sheets, [](const auto& sheet) {
    bool open = false;
    EachSheet([&](uint64_t, uint64_t acb) { return !(open = acb == sheet.first); });
    return !open;
  });
}

// CRI Atom calls 0x14148D3D0(0, {text +0x10, playback +0x18, number +0x20}) from its own thread; PES asks afterwards which handle the playback has.
void TellMarks(PesCall call) {
  constexpr uint64_t kTell = 0x14148D3D0;
  for (Voice& voice : g_voices) {
    std::erase_if(voice.marks, [&](const Mark& mark) {
      if (mark.frame > g_frame) return false;
      const struct { uint64_t before[2]; const char* text; uint64_t playback, number; } info = {{}, mark.text.c_str(), Playback(voice.handle), mark.number};
      call(kTell, {0, reinterpret_cast<uint64_t>(&info)});
      return true;
    });
  }
}

// (playback, where the handle goes)
void pes_fn_141B80230(PesState& s) {
  const auto voice = std::ranges::find_if(g_voices, [&](const Voice& v) { return v.handle && Playback(v.handle) == uint32_t(s.gpr[RCX]); });
  const bool plays = voice != std::end(g_voices);
  const uint64_t handle = plays ? voice->handle : 0;
  Store(s.gpr[RDX], handle);
  s.gpr[RAX] = plays ? 0 : kNoSuchSound;
}

// A line for each sound: V handle tag cue sheet end name, then its labels (L selector label), volume (F), controls (C name value) and the marks to
// come (M frame number text, "-" for none).
void WriteSounds(FILE* to) {
  for (const Voice& voice : g_voices) {
    if (!voice.handle) continue;
    std::fprintf(to, "V %llx %u %u %u %lld %s\n", static_cast<unsigned long long>(voice.handle), voice.tag, voice.cue, voice.sheet,
                 static_cast<long long>(voice.end.value_or(-1)), voice.start.name.c_str());
    for (const auto& [selector, label] : voice.start.labels) std::fprintf(to, "L %s %s\n", selector.c_str(), label.c_str());
    if (voice.volume) std::fprintf(to, "F %a\n", double(*voice.volume));
    for (const Mark& mark : voice.marks) std::fprintf(to, "M %lld %u %s\n", static_cast<long long>(mark.frame), mark.number, mark.text.empty() ? "-" : mark.text.c_str());
    for (const auto& [name, value] : voice.controls) std::fprintf(to, "C %s %a\n", name.c_str(), double(value));
  }
}

void ReadSounds(FILE* from) {
  Voice* voice = nullptr;
  char kind, name[128], label[128];
  while (std::fscanf(from, " %c", &kind) == 1) {
    unsigned long long handle;
    long long end;
    Voice read;
    double value;
    if (kind == 'V' && std::fscanf(from, "%llx %u %u %hu %lld %127s", &handle, &read.tag, &read.cue, &read.sheet, &end, name) == 6) {
      read.handle = handle;
      if (end >= 0) read.end = end;
      read.start = {SoundEvent::kStart, handle, 1, 0, name, {}};
      voice = &g_voices[handle % kVoices];
      *voice = read;
    } else if (kind == 'L' && voice && std::fscanf(from, "%127s %127s", name, label) == 2) {
      voice->start.labels.emplace_back(name, label);
    } else if (kind == 'F' && voice && std::fscanf(from, "%la", &value) == 1) {
      voice->volume = float(value);
    } else if (kind == 'C' && voice && std::fscanf(from, "%127s %la", name, &value) == 2) {
      voice->controls[name] = float(value);
    } else if (kind == 'M' && voice && std::fscanf(from, "%lld %u %127s", &end, &read.tag, name) == 3) {
      voice->marks.push_back({end, read.tag, std::strcmp(name, "-") ? name : ""});
    } else {
      std::fprintf(stderr, "pes_match: the state's sounds.txt has a line that is none\n");
      return;
    }
  }
  for (const Voice& v : g_voices) {
    if (!v.handle) continue;
    Tell(v.start);
    if (v.volume) Tell({SoundEvent::kVolume, v.handle, *v.volume, 0, {}, {}});
    for (const auto& [control, level] : v.controls) Tell({SoundEvent::kControl, v.handle, level, 0, control, {}});
  }
}

namespace {

// PES counts the sounds it starts; the number is part of the handle.
uint32_t NextNumber() {
  uint32_t number = At<uint32_t>(kRunningNumber) + 1;
  if (number >= kLastNumber) number = 1;
  Store(kRunningNumber, number);
  return number;
}

// Starts cue number `index` of this sheet in the free voice; returns its handle.
uint64_t Start(Voice& free, uint64_t order, uint64_t sheet_node, const Sheet& sheet, const std::string& cue, uint32_t index) {
  const uint64_t handle = kOneSound | uint64_t(NextNumber()) << 16 | uint64_t(&free - g_voices);
  free = {handle, At<uint32_t>(order + kOrderTag), index, At<uint16_t>(sheet_node + kSheetNumber), {}, {}, {}, {}, {}};
  for (const pes::SoundBank::Mark& mark : sheet.bank.Marks(cue)) free.marks.push_back({g_frame + Frames(mark.ms), mark.number, mark.text});
  if (const auto length = Length_ms(sheet, cue)) free.end = g_frame + std::max<int64_t>(Frames(*length), 1);
  SoundEvent event{SoundEvent::kStart, handle, 1, At<int32_t>(order + kOrderFade), cue, {}};
  const uint64_t labels = At<uint64_t>(order + kOrderLabels);
  for (uint64_t i = 0; labels && i < At<uint8_t>(order + kOrderLabelCount); ++i)
    event.labels.emplace_back(Text(At<uint64_t>(labels + 16 * i)), Text(At<uint64_t>(labels + 16 * i + 8)));
  free.start = event;
  Tell(std::move(event));
  return handle;
}

// Starts the cue from the first open sheet the order's mask allows that has it; 0 when none does.
uint64_t StartByName(Voice& free, uint64_t order, const std::string& cue) {
  const uint16_t mask = At<uint16_t>(order + kOrderMask);
  uint64_t handle = 0;
  EachSheet([&](uint64_t node, uint64_t acb) {
    const uint16_t sheet_mask = At<uint16_t>(node + kSheetMask);
    if (mask != kEverySheet && sheet_mask != kEverySheet && !(mask & sheet_mask)) return true;
    const Sheet& sheet = Open(acb);
    const std::optional<uint32_t> index = sheet.bank.IndexOf(cue);
    if (!index) return true;
    handle = Start(free, order, node, sheet, cue, *index);
    return false;
  });
  return handle;
}

void Stop(Voice& voice, uint64_t argument) {
  const int32_t ticks = At<int32_t>(argument + 0x08);
  const int64_t end = g_frame + std::max<int64_t>(Frames(int64_t(std::max(ticks, 0)) * kTick_ms), 1);
  if (voice.end && *voice.end <= end) return;  // over by then: a fade does not get longer
  voice.end = end;
  Tell({SoundEvent::kStop, voice.handle, 0, ticks < 0 ? -1 : ticks * kTick_ms, {}, {}});
}

void SetVolume(Voice& voice, uint64_t argument) {
  voice.volume = At<float>(argument);
  Tell({SoundEvent::kVolume, voice.handle, *voice.volume, At<int32_t>(argument + 0x04) * kTick_ms, {}, {}});
}

// An AISAC control, by name or by number.
void SetControl(Voice& voice, uint64_t argument) {
  const uint64_t name = At<uint64_t>(argument);
  const std::string control = name ? Text(name) : "#" + std::to_string(At<uint16_t>(argument + 0x08));
  const float value = At<float>(argument + 0x0C);
  const auto [set, is_new] = voice.controls.try_emplace(control, value);
  if (is_new || std::exchange(set->second, value) != value)  // PES sets the crowd's in every frame
    Tell({SoundEvent::kControl, voice.handle, value, At<int32_t>(argument + 0x10), control, {}});
}

}  // namespace

// (order, where the handle goes or 0): 0, or why it does not play.
void pes_fn_141B811A0(PesState& s) {
  const uint64_t order = s.gpr[RCX], out = s.gpr[RDX], name = At<uint64_t>(order + kOrderName);
  uint64_t handle = 0;
  uint32_t answer = kNoSuchCue;
  Voice* const free = std::find_if(std::begin(g_voices), std::end(g_voices), [](const Voice& v) { return !v.handle; });
  if (free == std::end(g_voices)) {
    answer = kNoFreeVoice;
  } else if (At<uint32_t>(order + kOrderKind) || (At<uint32_t>(order + kOrderFlags) & kByNumber) || !name) {
    // PES can also play a wave of its own or a cue by its number: no run has asked for one.
    std::fprintf(stderr, "pes_match: a sound that is no cue by name is not played: kind %u, flags %x, cue %d\n", At<uint32_t>(order + kOrderKind),
                 At<uint32_t>(order + kOrderFlags), At<int32_t>(order + kOrderCue));
  } else if ((handle = StartByName(*free, order, Text(name)))) {
    answer = 0;
  }
#ifdef PES_EMULATE
  if (answer)
    std::fprintf(stderr, "SOUND %lld refused %s: %x, sheets %x\n", static_cast<long long>(g_frame), name ? Text(name) : "", answer, At<uint16_t>(order + kOrderMask));
#endif
  if (out) Store(out, handle);
  s.gpr[RAX] = answer;
}

// (what to do, handle or group, its argument): done to each sound that is meant.
void pes_fn_141B7FDC0(PesState& s) {
  const uint64_t what = s.gpr[RCX], id = s.gpr[RDX], argument = s.gpr[R8];
  uint32_t answer = kNoSuchSound;
  for (Voice& voice : g_voices) {
    if (!Means(id, voice)) continue;
    answer = 0;
    if (what == kDoStop) Stop(voice, argument);
    else if (what == kDoTellFlags) Store(argument, kPlays);
    else if (what == kDoSetVolume) SetVolume(voice, argument);
    else if (what == kDoSetControl) SetControl(voice, argument);
  }
  s.gpr[RAX] = answer;
}

// Before a cue sheet is given back (0x1422EE878) CRI Atom works on until none of its own players holds the sheet or its waves, and asks in these three
// places. Its players play nothing here.
void pes_fn_1422EE9E4(PesState& s) { s.gpr[RAX] = 1; }  // is the sheet free? "yes"
void pes_fn_1422FE8B0(PesState& s) { s.gpr[RAX] = 0; }  // does a player hold these waves? "no"
void pes_fn_1422F90DC(PesState& s) {}                   // waits until the archive of the waves is free
