// PES's own start, run from a blank state (tools/pes21_import/make_state.py): what Windows' runtime and WinMain (0x140227990) do before the first frame.
// Development builds only.
#include "pes_match_boot.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <iterator>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "os/fixed_memory.hpp"
#include "os/program.hpp"
#include "pes_dispatch.hpp"
#include "pes_match_answers.hpp"
#include "pes_match_state.hpp"
#include "pes_match_teams.hpp"
#include "pes_match_sound.hpp"
#include "pes_match_popups.hpp"
#include "pes_match_nets.hpp"
#include "pes_match_drawing.hpp"
#include "pes_match_camera.hpp"
#include "pes_match_coach.hpp"
#include "pes_match_files.hpp"
#include "pes_match_no_graphics.hpp"
#include "pes_match_pads.hpp"
#include "pes_match_addresses.hpp"
#include "pes_match_flow.hpp"
#include "pes_match_heap.hpp"
#include "pes_match_frame.hpp"
#include "pes_match_process.hpp"
#include "pes_match_streams.hpp"
#include "pes_match_system.hpp"

void TellPesCallers();
bool LayerHolds(uint64_t va);
void (*LayerFunction(uint64_t va))(PesState&);  
// The layer's translations of the functions written anew below, where it has them.
[[gnu::weak]] void pes_fn_1414A1310(PesState&);
[[gnu::weak]] void pes_fn_1449E6DE0(PesState&);
[[gnu::weak]] void pes_fn_1414A17A0(PesState&);
[[gnu::weak]] void pes_fn_1449E9030(PesState&);
[[gnu::weak]] void pes_fn_1414B0440(PesState&);
[[gnu::weak]] void pes_fn_144A14570(PesState&);
[[gnu::weak]] void pes_fn_141480AA0(PesState&);
[[gnu::weak]] void pes_fn_14494E5D0(PesState&);
[[gnu::weak]] void pes_fn_1415A3800(PesState&);
[[gnu::weak]] void pes_fn_144B415A0(PesState&);
[[gnu::weak]] void pes_fn_141B04830(PesState&);
[[gnu::weak]] void pes_fn_15B226E10(PesState&);
[[gnu::weak]] void pes_fn_1403E8890(PesState&);
[[gnu::weak]] void pes_fn_143E93650(PesState&);
[[gnu::weak]] void pes_fn_1403FA490(PesState&);
[[gnu::weak]] void pes_fn_143EB2190(PesState&);
[[gnu::weak]] void pes_fn_1403EF410(PesState&);
[[gnu::weak]] void pes_fn_143E9DBA0(PesState&);
[[gnu::weak]] void pes_fn_141B57880(PesState&);
[[gnu::weak]] void pes_fn_15B23E080(PesState&);
[[gnu::weak]] void pes_fn_1415CEDB0(PesState&);
[[gnu::weak]] void pes_fn_1415CF190(PesState&);
[[gnu::weak]] void pes_fn_144B4D520(PesState&);
[[gnu::weak]] void pes_fn_140408D20(PesState&);
[[gnu::weak]] void pes_fn_1404058D0(PesState&);
[[gnu::weak]] void pes_fn_14040AEC0(PesState&);
[[gnu::weak]] void pes_fn_1403893B0(PesState&);
[[gnu::weak]] void pes_fn_143E00FF0(PesState&);
[[gnu::weak]] void pes_fn_14031A3A0(PesState&);
[[gnu::weak]] void pes_fn_143DD9A30(PesState&);
[[gnu::weak]] void pes_fn_14167C690(PesState&);
[[gnu::weak]] void pes_fn_14EB19710(PesState&);
[[gnu::weak]] void pes_fn_14166DAF0(PesState&);
[[gnu::weak]] void pes_fn_14EA85C90(PesState&);
[[gnu::weak]] void pes_fn_141655560(PesState&);
[[gnu::weak]] void pes_fn_14EA78580(PesState&);
[[gnu::weak]] void pes_fn_14162BC20(PesState&);
[[gnu::weak]] void pes_fn_14EA719A0(PesState&);
[[gnu::weak]] void pes_fn_141949160(PesState&);
[[gnu::weak]] void pes_fn_15B01DC10(PesState&);
[[gnu::weak]] void pes_fn_14036BF80(PesState&);
[[gnu::weak]] void pes_fn_143DF7C10(PesState&);
[[gnu::weak]] void pes_fn_1403E8800(PesState&);
[[gnu::weak]] void pes_fn_1403DC740(PesState&);
[[gnu::weak]] void pes_fn_143E91CD0(PesState&);
[[gnu::weak]] void pes_fn_1417A7BC0(PesState&);
[[gnu::weak]] void pes_fn_14EBD1840(PesState&);
[[gnu::weak]] void pes_fn_1415CFF40(PesState&);
[[gnu::weak]] void pes_fn_141711A80(PesState&);
[[gnu::weak]] void pes_fn_14EB53440(PesState&);
[[gnu::weak]] void pes_fn_141791CF0(PesState&);
[[gnu::weak]] void pes_fn_14EBCA900(PesState&);
[[gnu::weak]] void pes_fn_141686C00(PesState&);
[[gnu::weak]] void pes_fn_14EB1C140(PesState&);
[[gnu::weak]] void pes_fn_141683170(PesState&);
[[gnu::weak]] void pes_fn_14EB1B180(PesState&);
[[gnu::weak]] void pes_fn_14029EF20(PesState&);
[[gnu::weak]] void pes_fn_141719E40(PesState&);
[[gnu::weak]] void pes_fn_14EB955C0(PesState&);
[[gnu::weak]] void pes_fn_141712560(PesState&);
[[gnu::weak]] void pes_fn_14EB5AF40(PesState&);
[[gnu::weak]] void pes_fn_14171ABB0(PesState&);
[[gnu::weak]] void pes_fn_14EB96C00(PesState&);
[[gnu::weak]] void pes_fn_141755EF0(PesState&);
[[gnu::weak]] void pes_fn_14EBABED0(PesState&);
[[gnu::weak]] void pes_fn_14174E050(PesState&);
[[gnu::weak]] void pes_fn_14EBA6D60(PesState&);
[[gnu::weak]] void pes_fn_1417D41F0(PesState&);
[[gnu::weak]] void pes_fn_14EBDC420(PesState&);
[[gnu::weak]] void pes_fn_14175EA70(PesState&);
[[gnu::weak]] void pes_fn_14EBB2580(PesState&);
[[gnu::weak]] void pes_fn_1416FB300(PesState&);
[[gnu::weak]] void pes_fn_14EB43E50(PesState&);
[[gnu::weak]] void pes_fn_1403290A0(PesState&);
[[gnu::weak]] void pes_fn_143DE65C0(PesState&);
[[gnu::weak]] void pes_fn_1403241B0(PesState&);
[[gnu::weak]] void pes_fn_143DDC3D0(PesState&);
[[gnu::weak]] void pes_fn_14014B390(PesState&);
[[gnu::weak]] void pes_fn_143D38000(PesState&);
[[gnu::weak]] void pes_fn_140169C10(PesState&);
[[gnu::weak]] void pes_fn_1403DFE10(PesState&);
[[gnu::weak]] void pes_fn_141957C80(PesState&);
[[gnu::weak]] void pes_fn_1415CFE80(PesState&);
[[gnu::weak]] void pes_fn_1414A54A0(PesState&);
[[gnu::weak]] void pes_fn_1449F0FD0(PesState&);
[[gnu::weak]] void pes_fn_1414A1B10(PesState&);
[[gnu::weak]] void pes_fn_1449EDDE0(PesState&);
[[gnu::weak]] void pes_fn_1414AFC60(PesState&);
[[gnu::weak]] void pes_fn_1413F95A0(PesState&);
[[gnu::weak]] void pes_fn_144822980(PesState&);
[[gnu::weak]] void pes_fn_1419586C0(PesState&);
[[gnu::weak]] void pes_fn_1414815E0(PesState&);
[[gnu::weak]] void pes_fn_141B7D530(PesState&);
[[gnu::weak]] void pes_fn_1420C2E60(PesState&);
[[gnu::weak]] void pes_fn_1422F75B8(PesState&);
[[gnu::weak]] void pes_fn_1422F7A68(PesState&);
[[gnu::weak]] void pes_fn_141B7D7B0(PesState&);
[[gnu::weak]] void pes_fn_140E8CDA0(PesState&);
[[gnu::weak]] void pes_fn_14442B3D0(PesState&);
[[gnu::weak]] void pes_fn_140E8CEC0(PesState&);
[[gnu::weak]] void pes_fn_144451390(PesState&);
[[gnu::weak]] void pes_fn_1403CF8B0(PesState&);
[[gnu::weak]] void pes_fn_14040E090(PesState&);
[[gnu::weak]] void pes_fn_143ED8FB0(PesState&);
[[gnu::weak]] void pes_fn_14040EBF0(PesState&);
[[gnu::weak]] void pes_fn_143EDA5C0(PesState&);
[[gnu::weak]] void pes_fn_1414C52E0(PesState&);
[[gnu::weak]] void pes_fn_144A50980(PesState&);
[[gnu::weak]] void pes_fn_1414C5490(PesState&);
[[gnu::weak]] void pes_fn_144A51010(PesState&);
[[gnu::weak]] void pes_fn_141B761F0(PesState&);
[[gnu::weak]] void pes_fn_15B252A40(PesState&);
[[gnu::weak]] void pes_fn_140C513E0(PesState&);
[[gnu::weak]] void pes_fn_14432E1C0(PesState&);
[[gnu::weak]] void pes_fn_141850220(PesState&);
[[gnu::weak]] void pes_fn_15AFB7550(PesState&);
[[gnu::weak]] void pes_fn_141FA0A50(PesState&);
[[gnu::weak]] void pes_fn_141FA6730(PesState&);
[[gnu::weak]] void pes_fn_14149F8D0(PesState&);
[[gnu::weak]] void pes_fn_1449E1600(PesState&);
[[gnu::weak]] void pes_fn_141B379C0(PesState&);
[[gnu::weak]] void pes_fn_1414EA570(PesState&);
[[gnu::weak]] void pes_fn_144A9CA40(PesState&);
[[gnu::weak]] void pes_fn_14140C250(PesState&);
[[gnu::weak]] void pes_fn_144833920(PesState&);
[[gnu::weak]] void pes_fn_141EC5D80(PesState&);
[[gnu::weak]] void pes_fn_141852240(PesState&);
[[gnu::weak]] void pes_fn_1403D5050(PesState&);
[[gnu::weak]] void pes_fn_140B4D360(PesState&);
[[gnu::weak]] void pes_fn_140C021C0(PesState&);
[[gnu::weak]] void pes_fn_140C2BEE0(PesState&);
[[gnu::weak]] void pes_fn_140C85130(PesState&);
[[gnu::weak]] void pes_fn_140D6F930(PesState&);
[[gnu::weak]] void pes_fn_140D83B00(PesState&);
[[gnu::weak]] void pes_fn_140E9FDB0(PesState&);
[[gnu::weak]] void pes_fn_140EB0B50(PesState&);
[[gnu::weak]] void pes_fn_1414AD720(PesState&);
[[gnu::weak]] void pes_fn_1420A31E0(PesState&);
[[gnu::weak]] void pes_fn_141EC9A10(PesState&);
[[gnu::weak]] void pes_fn_142353590(PesState&);
[[gnu::weak]] void pes_fn_1423535F0(PesState&);
[[gnu::weak]] void pes_fn_141B37E50(PesState&);
[[gnu::weak]] void pes_fn_141B37DA0(PesState&);
[[gnu::weak]] void pes_fn_1414A8D60(PesState&);
[[gnu::weak]] void pes_fn_14149D400(PesState&);
[[gnu::weak]] void pes_fn_140A96360(PesState&);
[[gnu::weak]] void pes_fn_1442B0500(PesState&);
[[gnu::weak]] void pes_fn_14130D320(PesState&);
[[gnu::weak]] void pes_fn_144791C10(PesState&);
[[gnu::weak]] void pes_fn_141EAEFA0(PesState&);
[[gnu::weak]] void pes_fn_15B542CC0(PesState&);
[[gnu::weak]] void pes_fn_141EFB190(PesState&);
[[gnu::weak]] void pes_fn_15B575DD0(PesState&);
[[gnu::weak]] void pes_fn_141F0B630(PesState&);
[[gnu::weak]] void pes_fn_15B582E70(PesState&);
[[gnu::weak]] void pes_fn_141EED870(PesState&);
[[gnu::weak]] void pes_fn_15B56DBC0(PesState&);
[[gnu::weak]] void pes_fn_141EED800(PesState&);
[[gnu::weak]] void pes_fn_15B56CD70(PesState&);
[[gnu::weak]] void pes_fn_1414C1CA0(PesState&);
[[gnu::weak]] void pes_fn_144A360D0(PesState&);
[[gnu::weak]] void pes_fn_1414C1E00(PesState&);
[[gnu::weak]] void pes_fn_144A3B670(PesState&);
[[gnu::weak]] void pes_fn_1414C10A0(PesState&);
[[gnu::weak]] void pes_fn_144A29C50(PesState&);
[[gnu::weak]] void pes_fn_1415A3200(PesState&);
[[gnu::weak]] void pes_fn_141B38980(PesState&);
[[gnu::weak]] void pes_fn_141B389D0(PesState&);
[[gnu::weak]] void pes_fn_141B38A10(PesState&);
[[gnu::weak]] void pes_fn_1423D90E0(PesState&);
[[gnu::weak]] void pes_fn_14016C000(PesState&);
[[gnu::weak]] void pes_fn_14012BF70(PesState&);
[[gnu::weak]] void pes_fn_14013AEC0(PesState&);
[[gnu::weak]] void pes_fn_140153390(PesState&);
[[gnu::weak]] void pes_fn_143D423D0(PesState&);
[[gnu::weak]] void pes_fn_1401534D0(PesState&);
[[gnu::weak]] void pes_fn_143D44230(PesState&);
[[gnu::weak]] void pes_fn_140153660(PesState&);
[[gnu::weak]] void pes_fn_143D45040(PesState&);
[[gnu::weak]] void pes_fn_1401304D0(PesState&);
[[gnu::weak]] void pes_fn_143D2A6C0(PesState&);
[[gnu::weak]] void pes_fn_1401304E0(PesState&);
[[gnu::weak]] void pes_fn_143D2BF00(PesState&);
[[gnu::weak]] void pes_fn_1401304F0(PesState&);
[[gnu::weak]] void pes_fn_143D2CD10(PesState&);
[[gnu::weak]] void pes_fn_140191E40(PesState&);
[[gnu::weak]] void pes_fn_143D57500(PesState&);
[[gnu::weak]] void pes_fn_14016D380(PesState&);
[[gnu::weak]] void pes_fn_143D4FA50(PesState&);
[[gnu::weak]] void pes_fn_1401A71C0(PesState&);
[[gnu::weak]] void pes_fn_143DB4730(PesState&);
[[gnu::weak]] void pes_fn_140139170(PesState&);
[[gnu::weak]] void pes_fn_143D34860(PesState&);
[[gnu::weak]] void pes_fn_14013B3D0(PesState&);
[[gnu::weak]] void pes_fn_143D36980(PesState&);
[[gnu::weak]] void pes_fn_1400DBE20(PesState&);
[[gnu::weak]] void pes_fn_143D1BDB0(PesState&);
[[gnu::weak]] void pes_fn_1400E67A0(PesState&);
[[gnu::weak]] void pes_fn_143D1E3D0(PesState&);
[[gnu::weak]] void pes_fn_1400E9F90(PesState&);
[[gnu::weak]] void pes_fn_143D23970(PesState&);
#define EFFECT(maker, scrambled, methods, bytes) [[gnu::weak]] void pes_fn_##maker(PesState&), pes_fn_##scrambled(PesState&);
#include "pes_match_boot_effects.def"
#undef EFFECT

namespace {

constexpr uint64_t kInitializers = 0x142530878, kInitializersEnd = 0x14253DE50;  // _initterm's table (0x14159F150)

// The table PES's init (0x1403FF7A0) goes through, and what it calls around each step.
constexpr uint64_t kSteps = 0x1434452D0, kStepBytes = 0x20, kStepCount = 15, kStepInit = 0x08, kStepName = 0x00;
constexpr uint64_t kBeforeSteps = 0x1404064D0, kStartTasks = 0x1404013D0, kAddTasks = 0x1403FFA90, kFrame = 0x1403FF860, kReadyStep = 0x1436F0070, kBaseStep = 0x1436F032C, kMakeTimer = 0x141AE0790, kStartTimer = 0x141AE0E30, kTimer = 0x1437CE958, kTimerBytes = 0x80;

// Windows' calls of the start. One not named here answers 0, "there is none", and is told once.
void Zero(PesState& s) { s.gpr[RAX] = 0; }
void ThisProcess(PesState& s) { s.gpr[RAX] = ~uint64_t{0}; }
void Time64(PesState& s) {
  s.gpr[RAX] = uint64_t(std::time(nullptr));
  if (s.gpr[RCX]) Store(s.gpr[RCX], s.gpr[RAX]);
}
uint64_t PutWide(uint64_t to, uint64_t room, std::u16string_view text) {
  if (text.size() >= room) return 0;
  std::memcpy(reinterpret_cast<void*>(to), text.data(), text.size() * sizeof(char16_t));
  Store(to + text.size() * sizeof(char16_t), char16_t{0});
  return text.size();
}
void ModuleFileName(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[R8]), u"\\PES\\PES2021.exe"); }
void TempPath(PesState& s) { s.gpr[RAX] = PutWide(s.gpr[RDX], uint32_t(s.gpr[RCX]), u"\\Temp\\"); }

// GetTimeZoneInformation: no difference to universal time and no summer time, on every PC.
void UniversalTime(PesState& s) {
  constexpr size_t kTimeZoneInformationBytes = 172;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kTimeZoneInformationBytes);
  s.gpr[RAX] = 0;  // TIME_ZONE_ID_UNKNOWN
}
// GetAdaptersAddresses: one network adapter with nothing in it, as PES walks the list without asking whether there is one.
void OneEmptyAdapter(PesState& s) {
  constexpr uint32_t kBytes = 0x200;
  constexpr uint64_t kSizeArgument = 0x28;  // the fifth, behind the return address and the four registers' room
  if (s.gpr[R9]) std::memset(reinterpret_cast<void*>(s.gpr[R9]), 0, kBytes);
  Store(At<uint64_t>(s.gpr[RSP] + kSizeArgument), kBytes);
  s.gpr[RAX] = 0;
}

// DirectInput8Create: an interface without any device; whatever else it is asked, it refuses. RegisterDeviceNotification: some handle.
constexpr uint64_t kRefusing = 0x6FFF'0000'1000;  // no code: the address by which PesStandIn knows Refuse
void Refuse(PesState& s) {
  constexpr uint32_t kFailed = 0x80004005;  // E_FAIL
  s.gpr[RAX] = kFailed;
}
// CoCreateInstance(class, outer, where, interface, the object): Windows' media decoders, which nobody needs here.
void NoSuchClass(PesState& s) {
  constexpr uint32_t kNotInstalled = 0x80040154;  // REGDB_E_CLASSNOTREG
  constexpr uint64_t kObject = 0x28;              // the fifth argument, [rsp + 0x28] at the entry
  Store(At<uint64_t>(s.gpr[RSP] + kObject), uint64_t{0});
  s.gpr[RAX] = kNotInstalled;
}
void NoInputDevices(PesState& s) {
  static uint64_t methods[32], object;
  std::fill(std::begin(methods), std::end(methods), kRefusing);
  object = reinterpret_cast<uint64_t>(methods);
  Store(s.gpr[R9], reinterpret_cast<uint64_t>(&object));
  s.gpr[RAX] = 0;
}
void SomeHandle(PesState& s) { s.gpr[RAX] = 1; }

// PES's texts made from a pattern and values, as Windows' C library makes them: `values` are words of 8 bytes.
std::string Printed(uint64_t pattern, uint64_t values) {
  std::string all;
  const auto next = [&] { return std::exchange(values, values + 8); };
  for (const char* at = reinterpret_cast<const char*>(pattern); *at; ++at) {
    if (*at != '%') { all += *at; continue; }
    if (at[1] == '%') { all += *at++; continue; }
    std::string how = "%";
    while (*++at && std::strchr("-+ #0123456789.*", *at)) *at == '*' ? how += std::to_string(At<int32_t>(next())) : how += *at;
    bool eight = false, wide = false;  // eight bytes, for Windows' `long` has four; a text of 16-bit letters
    while (*at && std::strchr("hlLqjztIw", *at)) {
      eight |= std::strchr("qjzt", *at) || (at[0] == 'l' && at[1] == 'l') || (at[0] == 'I' && at[1] != '3');
      wide |= *at == 'l' || *at == 'w';
      at += at[0] == 'I' && (at[1] == '6' || at[1] == '3') ? 3 : 1;
    }
    char text[512];  // of a number: Windows' longest
    if (*at == 's') {
      const auto from = At<uint64_t>(next());
      const size_t dot = how.find('.'), most = dot == std::string::npos ? std::string::npos : std::strtoul(how.c_str() + dot + 1, nullptr, 10);
      std::string value = from ? "" : "(null)";
      if (from && !wide) value.assign(reinterpret_cast<const char*>(from), strnlen(reinterpret_cast<const char*>(from), most));
      if (from && wide)
        for (auto letter = reinterpret_cast<const char16_t*>(from); *letter && value.size() < most; ++letter) value += char(*letter);
      const long width = std::strtol(how.c_str() + std::min(how.find_first_not_of("%+ #0"), how.size()), nullptr, 10);
      if (value.size() < size_t(std::labs(width))) value.insert(width < 0 ? value.size() : 0, size_t(std::labs(width)) - value.size(), ' ');
      all += value;
      continue;
    }
    if (*at == 'c') { all += At<char>(next()); continue; }
    if (*at == 'p') std::snprintf(text, sizeof text, "%016llX", static_cast<unsigned long long>(At<uint64_t>(next())));
    else if (std::strchr("eEfFgGaA", *at)) std::snprintf(text, sizeof text, (how + *at).c_str(), At<double>(next()));
    else if (*at == 'd' || *at == 'i') { const uint64_t v = next(); std::snprintf(text, sizeof text, (how + "lld").c_str(), eight ? At<long long>(v) : At<int32_t>(v)); }
    else if (*at && std::strchr("uxXo", *at)) { const uint64_t v = next(); std::snprintf(text, sizeof text, (how + "ll" + *at).c_str(), eight ? At<unsigned long long>(v) : At<uint32_t>(v)); }
    else Die("a text's pattern asks for something unknown", pattern);
    all += text;
  }
  return all;
}
// What fits goes into `to`; the answer where it does not is `too_long`.
uint64_t PutText(const std::string& text, uint64_t to, uint64_t bytes, uint64_t too_long) {
  if (to && bytes) {
    const uint64_t fit = std::min<uint64_t>(text.size(), bytes - 1);
    std::memcpy(reinterpret_cast<void*>(to), text.data(), fit);
    Store(to + fit, char{0});
  }
  return text.size() < bytes ? text.size() : too_long;
}
constexpr uint64_t kFifthArgument = 0x28, kNone = uint32_t(-1);  // [rsp + 0x28] at a function's entry, the others behind it
// __stdio_common_vsprintf(options, to, bytes, pattern, locale, values): with option 2 the answer is the length there would have been.
void VSprintf(PesState& s) {
  constexpr uint64_t kTellsLength = 2;
  const std::string text = Printed(s.gpr[R9], At<uint64_t>(s.gpr[RSP] + kFifthArgument + 8));
  s.gpr[RAX] = PutText(text, s.gpr[RDX], s.gpr[R8], s.gpr[RCX] & kTellsLength || !s.gpr[RDX] ? text.size() : kNone);
}
// __stdio_common_vsnprintf_s(options, to, bytes, at most, pattern, locale, values)
void VSnprintfS(PesState& s) {
  std::string text = Printed(At<uint64_t>(s.gpr[RSP] + kFifthArgument), At<uint64_t>(s.gpr[RSP] + kFifthArgument + 16));
  const bool cut = text.size() > s.gpr[R9];
  if (cut) text.resize(s.gpr[R9]);
  const uint64_t length = PutText(text, s.gpr[RDX], s.gpr[R8], kNone);
  s.gpr[RAX] = cut ? kNone : length;
}
// PES's own small functions round Windows' three, which the layer has with a smaller model of those that ends at `%zu` or `%.2f`. The arguments stand in the
// registers' places above the return address, then on the stack: number 1 is `to`. kBytes 0: the room is argument 2. kAtMost: the argument that says how
// many letters at most, 0 when the room does; kLess of it are for the end.
constexpr uint64_t kArgumentBytes = 8;
template <uint64_t kBytes, int kAtMost, uint64_t kLess, int kPattern, bool kValuesApart = false>
void PrintInto(PesState& s) {
  const uint64_t first = s.gpr[RSP] + kArgumentBytes;
  const auto argument = [&](int number) { return first + (number - 1) * kArgumentBytes; };
  Store(argument(1), s.gpr[RCX]), Store(argument(2), s.gpr[RDX]), Store(argument(3), s.gpr[R8]), Store(argument(4), s.gpr[R9]);
  const uint64_t values = argument(kPattern + 1);
  std::string text = Printed(At<uint64_t>(argument(kPattern)), kValuesApart ? At<uint64_t>(values) : values);
  const uint64_t room = kBytes ? kBytes : s.gpr[RDX], most = kAtMost ? At<uint64_t>(argument(kAtMost ? kAtMost : 1)) - kLess : room - 1;
  const bool cut = text.size() > most;
  if (cut) text.resize(most);
  const uint64_t length = PutText(text, s.gpr[RCX], room, kNone);
  s.gpr[RAX] = cut ? kNone : length;
}

// Starts the thread `rcx` as `rdx` describes it (its name first). PES's threads that do one piece of work and end do it here, at once. The others only get
// their handle: for those that wait for work, who hands it out does it, and the network has none.
void StartThread(PesState& s) {
  constexpr std::string_view kEnds[] = {"SetTmpdbThread", "ModeDataCreationThread", "PreMainCheckThread", "UpdatePostMatchThread", "UpdateDayBeginThread",
      "UpdateDayEndThread", "SaveSystemBaseFileUtility::Read", "SaveSystemBaseFileUtility::Write", "SaveSystemBaseFileUtility::GetFilePathList", "TextureConvert",
      "EditManagerDPThread", "EditManagerExportThread", "EditManagerImportThread", "EditDataImportThread", "LoadOtherCategoryData", "SetLivePlayerDataThread",
      "TransferBeforeTeamSelect", "LoadIdleThread"};
  constexpr uint64_t kAllocate = 0x1403FB410, kCounted = 0x141B37CC0, kHandleMethods = 0x142AC0820, kHandleBytes = 0x20;
  constexpr uint64_t kHandle = 0x10, kRun = 0x10, kResult = 0x10, kWindows = 0x18, kAnyHandle = 0x20, kLength = 0x10, kRoom = 0x18, kShort = 0x10;
  static const uint32_t kind = 1;
  const uint64_t thread = s.gpr[RCX], about = s.gpr[RDX];
  const std::string name(reinterpret_cast<const char*>(At<uint64_t>(about + kRoom) >= kShort ? At<uint64_t>(about) : about), At<uint64_t>(about + kLength));
  const bool ends = std::ranges::count(kEnds, std::string_view(name)) != 0;
  std::fprintf(stderr, "boot: thread %s%s\n", name.c_str(), ends ? "" : " is not made");
  s.gpr[R8] = 0;
  const uint64_t handle = CallBack(s, kAllocate, reinterpret_cast<uint64_t>(&kind), kHandleBytes);
  CallBack(s, kCounted, handle, 0);
  Store(handle, kHandleMethods), Store(handle + kResult, uint64_t{0}), Store(handle + kWindows, kAnyHandle);
  Store(thread + kHandle, handle);
  if (ends) Store(handle + kResult, CallBack(s, At<uint64_t>(At<uint64_t>(thread) + kRun), thread, 0));
  s.gpr[RAX] = 0;
}

// Two controllers are plugged in, one for each coach: without them PES stops a running match, asks for the sides again and takes the coaches off. Nobody
// touches them but in a replay (pes_match_pads.hpp).
constexpr uint32_t kControllers = 2, kNotConnected = 1167;  // ERROR_DEVICE_NOT_CONNECTED
void ControllerState(PesState& s) {  // XInputGetState(which, state)
  const bool there = uint32_t(s.gpr[RCX]) < kControllers;
  if (there) Store(s.gpr[RDX], PadShown(uint32_t(s.gpr[RCX])));
  s.gpr[RAX] = there ? 0 : kNotConnected;
}
void ControllerAbilities(PesState& s) {  // XInputGetCapabilities(which, flags, abilities): an Xbox 360 pad's
  constexpr uint8_t kPad360[0x14] = {1, 1, 0, 0, 0xFF, 0xF3, 0xFF, 0xFF, 0xC0, 0xFF, 0xC0, 0xFF, 0xC0, 0xFF, 0xC0, 0xFF, 0xFF, 0, 0xFF, 0};
  const bool there = uint32_t(s.gpr[RCX]) < kControllers;
  if (there) std::memcpy(reinterpret_cast<void*>(s.gpr[R8]), kPad360, sizeof kPad360);
  s.gpr[RAX] = there ? 0 : kNotConnected;
}
void ControllerShakes(PesState& s) { s.gpr[RAX] = uint32_t(s.gpr[RCX]) < kControllers ? 0 : kNotConnected; }  // XInputSetState

// The C library's plain functions on texts and numbers, for the parts of PES that run in the emulator (the layer has its own of most).
constexpr uint32_t kTooSmall = 34;  // ERANGE
template <class Letter>
void CopyTextS(PesState& s) {  // strcpy_s(to, room, from)
  const auto to = reinterpret_cast<Letter*>(s.gpr[RCX]);
  const std::basic_string_view<Letter> from = reinterpret_cast<const Letter*>(s.gpr[R8]);
  const bool fits = from.size() < s.gpr[RDX];
  if (fits) std::copy_n(from.data(), from.size() + 1, to);
  else if (s.gpr[RDX]) *to = 0;
  s.gpr[RAX] = fits ? 0 : kTooSmall;
}
void AddWideS(PesState& s) {  // wcsncat_s(to, room, from, at most)
  constexpr uint64_t kAsFits = ~uint64_t{0};
  const auto to = reinterpret_cast<char16_t*>(s.gpr[RCX]);
  const uint64_t has = std::u16string_view(to).size(), room = s.gpr[RDX];
  const auto from = std::u16string_view(reinterpret_cast<const char16_t*>(s.gpr[R8])).substr(0, s.gpr[R9]);
  const uint64_t adds = s.gpr[R9] == kAsFits ? std::min<uint64_t>(from.size(), room - has - 1) : from.size();
  if (has + adds >= room) return void((*to = 0, s.gpr[RAX] = kTooSmall));
  std::copy_n(from.data(), adds, to + has), to[has + adds] = 0;
  s.gpr[RAX] = 0;
}
template <class Letter, bool kNoCase, bool kAtMost>
void CompareTexts(PesState& s) {
  const auto a = reinterpret_cast<const Letter*>(s.gpr[RCX]), b = reinterpret_cast<const Letter*>(s.gpr[RDX]);
  const auto of = [](Letter c) { const auto n = std::make_unsigned_t<std::conditional_t<sizeof(Letter) == 1, char, short>>(c); return kNoCase && n >= 'A' && n <= 'Z' ? n + 32 : int(n); };
  const uint64_t most = kAtMost ? s.gpr[R8] : ~uint64_t{0};
  int differ = 0;
  for (uint64_t i = 0; i < most && !differ && (differ = of(a[i]) - of(b[i]), a[i]); ++i) {}
  s.gpr[RAX] = uint32_t(differ);
}
void Toupper(PesState& s) { s.gpr[RAX] = s.gpr[RCX] >= 'a' && s.gpr[RCX] <= 'z' ? s.gpr[RCX] - 32 : uint32_t(s.gpr[RCX]); }
template <auto kParse>
void ParseWhole(PesState& s) {  // (text, where it ends, base)
  char* end;
  const char* const text = reinterpret_cast<const char*>(s.gpr[RCX]);
  s.gpr[RAX] = uint64_t(kParse(text, &end, int(s.gpr[R8])));
  if (s.gpr[RDX]) Store(s.gpr[RDX], reinterpret_cast<uint64_t>(end));
}
void ParseFloat(PesState& s) {
  char* end;
  const float value = std::strtof(reinterpret_cast<const char*>(s.gpr[RCX]), &end);
  if (s.gpr[RDX]) Store(s.gpr[RDX], reinterpret_cast<uint64_t>(end));
  std::memset(s.xmm[0], 0, sizeof s.xmm[0]), std::memcpy(s.xmm[0], &value, sizeof value);
}
// rand and srand as Microsoft's library has them; a start draws the same numbers every time.
uint32_t g_random = 1;
void SeedRandom(PesState& s) { g_random = uint32_t(s.gpr[RCX]); }
void Random(PesState& s) {
  constexpr uint32_t kTimes = 214013, kPlus = 2531011, kMost = 0x7FFF;
  g_random = g_random * kTimes + kPlus;
  s.gpr[RAX] = g_random >> 16 & kMost;
}

void CounterNow(PesState& s);
void CounterRate(PesState& s);
constexpr struct { std::string_view name; void (*model)(PesState&); } kModels[] = {
    {"xinput1_3.dll!#2", ControllerState}, {"xinput1_3.dll!#3", ControllerShakes}, {"xinput1_3.dll!#4", ControllerAbilities},
    {"ole32.dll!CoCreateInstance", NoSuchClass}, {"kernel32.dll!QueryPerformanceCounter", CounterNow}, {"kernel32.dll!QueryPerformanceFrequency", CounterRate},
    {"dinput8.dll!DirectInput8Create", NoInputDevices}, {"user32.dll!RegisterDeviceNotificationW", SomeHandle}, {"user32.dll!SetWindowsHookExW", SomeHandle},
    {"iphlpapi.dll!GetAdaptersAddresses", OneEmptyAdapter}, {"kernel32.dll!GetTimeZoneInformation", UniversalTime},
    {"dxgi.dll!CreateDXGIFactory1", CreateNoFactory}, {"d3d11.dll!D3D11CreateDevice", CreateNoDevice},
    {"kernel32.dll!GetCurrentProcess", ThisProcess}, {"api-ms-win-crt-time-l1-1-0.dll!_time64", Time64},
    {"kernel32.dll!GetModuleFileNameW", ModuleFileName}, {"kernel32.dll!GetTempPathW", TempPath},
    {"api-ms-win-crt-environment-l1-1-0.dll!getenv", Zero}, {"winmm.dll!timeBeginPeriod", Zero},
    {"api-ms-win-crt-string-l1-1-0.dll!strcpy_s", CopyTextS<char>}, {"api-ms-win-crt-string-l1-1-0.dll!wcsncat_s", AddWideS},
    {"api-ms-win-crt-string-l1-1-0.dll!strncmp", CompareTexts<char, false, true>}, {"api-ms-win-crt-string-l1-1-0.dll!wcsncmp", CompareTexts<char16_t, false, true>},
    {"api-ms-win-crt-string-l1-1-0.dll!wcscmp", CompareTexts<char16_t, false, false>}, {"api-ms-win-crt-string-l1-1-0.dll!_wcsicmp", CompareTexts<char16_t, true, false>},
    {"api-ms-win-crt-string-l1-1-0.dll!_wcsnicmp", CompareTexts<char16_t, true, true>}, {"api-ms-win-crt-string-l1-1-0.dll!toupper", Toupper},
    {"api-ms-win-crt-convert-l1-1-0.dll!_strtoui64", ParseWhole<std::strtoull>}, {"api-ms-win-crt-convert-l1-1-0.dll!_strtoi64", ParseWhole<std::strtoll>},
    {"api-ms-win-crt-convert-l1-1-0.dll!strtof", ParseFloat}, {"api-ms-win-crt-utility-l1-1-0.dll!rand", Random}, {"api-ms-win-crt-utility-l1-1-0.dll!srand", SeedRandom},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@I@Z", PutNumber<uint32_t>},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@G@Z", PutNumber<uint16_t>},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_K@Z", PutNumber<uint64_t>},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@M@Z", PutNumber<float>},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@N@Z", PutNumber<double>},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_N@Z", PutBool},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z", PutByStream},
    {"msvcp140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z", PutByIos},
    {"api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf", VSprintf}, {"api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf_s", VSprintf},
    {"api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsnprintf_s", VSnprintfS},
};
struct Import { std::string name; void (*model)(PesState&); };
std::map<uint64_t, Import> g_imports;  // by the address the program calls

// imports.txt of the state: a line for each of the program's imports, "SLOT ADDRESS NAME".
void ReadImports(const std::string& dir) {
  FILE* list = std::fopen((dir + "/imports.txt").c_str(), "r");
  if (!list) Die("the state has no imports.txt");
  unsigned long long slot, address;
  char name[512];
  while (std::fscanf(list, "%llx %llx %511s", &slot, &address, name) == 3) {
    Import import{name, WindowsFolders(name)};
    for (const auto& m : kModels)
      if (m.name == import.name) import.model = m.model;
    g_imports[address] = import;
  }
  std::fclose(list);
  g_imports[kRefusing] = {"an interface's method", Refuse};
}

void TellWords(const char* name, uint64_t from) {
  constexpr int kWords = 16;
  std::fprintf(stderr, "boot:   %s = %#llx:", name, static_cast<unsigned long long>(from));
  uint64_t words[kWords];
  if (!os::TryRead(from, words, sizeof words)) return void(std::fputs(" no memory\n", stderr));
  for (const uint64_t word : words) std::fprintf(stderr, " %llx", static_cast<unsigned long long>(word));
  std::fputc('\n', stderr);
}

// From here on: a piece that falls or does not end says how the start came there, and ends the process.
void TellWhatStops() {
  constexpr unsigned kLongest_s = 200;  // the menu films run in the emulator
  os::EndAfter(kLongest_s);
  os::OnTrouble([](const char* what, uint64_t at, bool time_ran_out) {
      if (time_ran_out) std::fprintf(stderr, "boot: does not end; the calls there:");
      else std::fprintf(stderr, "boot: fell, %s at %#llx; the calls there:", what, static_cast<unsigned long long>(at));
      TellPesCallers();
      TellWords("rcx", g_cpu.gpr[RCX]);
      if (const char* look = std::getenv("PES_BOOT_LOOK")) {  // NUMBER OF A REGISTER,OFFSET,WORDS: more of what a piece stands on
        unsigned number = 0;
        long long offset = 0;
        unsigned words = 0;
        if (std::sscanf(look, "%u,%lli,%u", &number, &offset, &words) == 3)
          for (unsigned i = 0; i < words; i += 4) {
            const uint64_t at = g_cpu.gpr[number] + offset + i * 8;
            std::fprintf(stderr, "boot:   look %#x: %llx %llx %llx %llx\n", i * 8, static_cast<unsigned long long>(At<uint64_t>(at)), static_cast<unsigned long long>(At<uint64_t>(at + 8)),
                         static_cast<unsigned long long>(At<uint64_t>(at + 16)), static_cast<unsigned long long>(At<uint64_t>(at + 24)));
          }
      }
      if (time_ran_out) TellWords("*(rcx+0x10)", At<uint64_t>(g_cpu.gpr[RCX] + 0x10));
      void* frames[24];
      for (int i = 2, n = os::Callers(frames, int(std::size(frames))); i < n; ++i)
        std::fprintf(stderr, "boot:   pes_match+%#tx\n", static_cast<const char*>(frames[i]) - os::ProgramStart());
      std::_Exit(3);
    });
}

void RunPiece(const char* kind, uint64_t number, const char* name, uint64_t va) {
  CallPes(va, {});
  std::fprintf(stderr, "boot: %s %llu %s %#llx ran\n", kind, static_cast<unsigned long long>(number), name, static_cast<unsigned long long>(va));
}
// The two of the program's initializers that cannot run here; OPEN what they make, nothing has missed it.
constexpr uint64_t kLeftOut[] = {0x14020EB10, 0x140227130};

// Small functions of the game whose code is scrambled, written anew from what their callers expect of them.

// The game's settings (made by 0x14149A350, kept at 0x143704E38): the part before the version's text. What the step `status` sets itself is left
// 0; the picture's size and what follows from it (+0x20 to +0x6F) INF come later, from `render`.
void SettingsDefaults(PesState& s) {
  constexpr uint64_t kBytes = 0xC0;
  const uint64_t settings = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(settings), 0, kBytes);
  constexpr float kBackground = 19.0f / 30;  // +0x00: two equal numbers in a finished one; INF a colour
  Store(settings + 0x00, kBackground), Store(settings + 0x04, kBackground);
  // Changed later by 0x1414A1820 and 0x1414A1840; every caller that names the first one says 60. The films of the menus step by its reciprocal.
  constexpr uint32_t kPictures_hz = 60, kSetBy1414A1840 = 2;  // the second as in a finished one
  Store(settings + 0x9C, kPictures_hz), Store(settings + 0xA4, kSetBy1414A1840);
  s.gpr[RAX] = settings;
}
void Nothing(PesState&) {}  // what it set shows nowhere in a finished settings object

// How many archives may be open at once, for the file library's set-up (0x14149AB60). The library keeps 2 * this + 13 + 134 in 0x143707630: 225.
void OpenArchives(PesState& s) {
  constexpr uint64_t kOpenArchives = 39;
  s.gpr[RAX] = kOpenArchives;
}

// The address of entry `ecx` of the list at 0x1437CEBF0 (its count in the first word, its entries behind the pointer at +8).
void ListEntry(PesState& s) {
  constexpr uint64_t kList = 0x1437CEBF0, kEntries = 0x08;
  s.gpr[RAX] = At<uint64_t>(At<uint64_t>(kList) + kEntries) + uint32_t(s.gpr[RCX]) * sizeof(uint64_t);
}

// The clock behind PES's times: Windows' ticks in a second, and a tick in seconds.
constexpr uint64_t kWindowsTicks = 10'000'000;
void ReadClockRate(PesState&) {
  constexpr uint64_t kTicksPerSecond = 0x1436EDE58, kSecondsPerTick = 0x1436EDE60;
  Store(kTicksPerSecond, kWindowsTicks);
  Store(kSecondsPerTick, 1.0 / kWindowsTicks);
}

// A millisecond passes with each question, so that what waits for a time comes to an end and every start is the same.
uint64_t g_now_ms = 600'000;  // the uptime the layer's own answers give
uint64_t Now_ms() { return ++g_now_ms; }
bool g_own_start = false;  // this process runs PES's own start, or goes on from one
// The time now, to `rcx`: milliseconds, and once the clock's rate is read, its ticks.
void TimeNow(PesState& s) {
  constexpr uint64_t kTicksPerSecond = 0x1436EDE58;
  const uint64_t now_ms = Now_ms(), rate = At<uint64_t>(kTicksPerSecond);
  Store(s.gpr[RCX], rate ? now_ms * (rate / 1000) : now_ms);
  s.gpr[RAX] = s.gpr[RCX];
}

// PES's semaphores (their handle at +0), counted as Windows does: made with a count, one taken without waiting, some given. The start runs on one
// thread, so a wait for one nobody has given is told and goes on.
std::map<uint64_t, uint32_t> g_semaphores;  // handle, count
void MakeSemaphore(PesState& s) {
  constexpr uint64_t kFirst = 0x10000, kStep = 4;  // as Windows counts handles
  const uint64_t handle = uint32_t(s.gpr[R8]) ? kFirst + g_semaphores.size() * kStep : 0;
  if (handle) g_semaphores[handle] = std::min(uint32_t(s.gpr[RDX]), uint32_t(s.gpr[R8]));
  Store(s.gpr[RCX], handle);
  s.gpr[RAX] = s.gpr[RCX];
}
constexpr uint32_t kNoHandle = 0x18000003;
void TryTake(PesState& s) {
  constexpr uint32_t kNothingThere = 0x18000002;
  const auto it = g_semaphores.find(At<uint64_t>(s.gpr[RCX]));
  if (it == g_semaphores.end()) return void(s.gpr[RAX] = kNoHandle);
  s.gpr[RAX] = it->second ? 0 : kNothingThere;
  if (it->second) --it->second;
}
void GiveSemaphore(PesState& s) {
  const auto it = g_semaphores.find(At<uint64_t>(s.gpr[RCX]));
  if (it == g_semaphores.end()) return void(s.gpr[RAX] = kNoHandle);
  it->second += uint32_t(s.gpr[RDX]);
  s.gpr[RAX] = 0;
}
void TakeSemaphore(PesState& s) {
  const uint64_t from = At<uint64_t>(s.gpr[RSP]);
  TryTake(s);
  static std::map<uint64_t, bool> told;
  if (s.gpr[RAX] && s.gpr[RAX] != kNoHandle && !std::exchange(told[from], true))
    std::fprintf(stderr, "boot: %#llx waits for a semaphore nobody has given to\n", static_cast<unsigned long long>(from));
  if (s.gpr[RAX] != kNoHandle) s.gpr[RAX] = 0;
}

// The next job of fox's group at `rcx` that is ready, 0 when none is: as 0x1403DFE10, but whichever worker a job is meant for (the mask in
// `edx`), for here one thread does the work of all.
void TakeReadyJob(PesState& s) {
  constexpr uint64_t kQueues = 0x1C8, kQueueBytes = 0x40, kQueueCount = 3, kEnd = 0x18, kReady = 0x30;  // a queue: its first node, its last, how many
  constexpr uint64_t kNodeJob = 0x00, kNodeBefore = 0x08, kNodeNext = 0x10;
  constexpr uint64_t kTaken = 0x64, kJobState = 0x1C;
  constexpr uint32_t kRunning = 4;
  const uint64_t group = s.gpr[RCX];
  s.gpr[RAX] = 0;
  for (uint64_t queue = group + kQueues; queue < group + kQueues + kQueueCount * kQueueBytes; queue += kQueueBytes) {
    const uint64_t node = At<uint64_t>(queue + kNodeNext);
    if (!At<uint32_t>(queue + kReady) || node == queue + kEnd) continue;
    const uint64_t before = At<uint64_t>(node + kNodeBefore), next = At<uint64_t>(node + kNodeNext), job = At<uint64_t>(node + kNodeJob);
    Store(before + kNodeNext, next);
    Store(next + kNodeBefore, before);
    Store(node + kNodeBefore, uint64_t{0});
    Store(node + kNodeNext, uint64_t{0});
    Store(queue + kReady, At<uint32_t>(queue + kReady) - 1);
    Store(group + kTaken, At<uint32_t>(group + kTaken) + 1);
    Store(job + kJobState, kRunning);
    s.gpr[RAX] = job;
    return;
  }
}

// Whether the card can draw (0: it can). Ours cannot, Godot draws: the main loop (0x1403FF898) then leaves a frame's drawing out.
void CannotDraw(PesState& s) { s.gpr[RAX] = 1; }

// Windows' counter, to `rcx`, and how many ticks it does in a second.
void CounterNow(PesState& s) {
  Store(s.gpr[RCX], Now_ms() * (kWindowsTicks / 1000));
  s.gpr[RAX] = 1;
}
void CounterRate(PesState& s) {
  Store(s.gpr[RCX], kWindowsTicks);
  s.gpr[RAX] = 1;
}

// AVS's lock at `rcx`, free, with a handle in it, for AVS gives up without one. CreateEventA itself goes on answering "none" to everybody: with an
// event PES hands its work to a second thread and waits for that; without, it does the work at once.
void MakeAvsLock(PesState& s) {
  constexpr uint64_t kOwner = 0x00, kEvent = 0x08, kDepth = 0x10, kWaiting = 0x14, kSomeHandle = 1;
  Store(s.gpr[RCX] + kOwner, uint64_t{0});
  Store(s.gpr[RCX] + kEvent, kSomeHandle);
  Store(s.gpr[RCX] + kDepth, uint32_t{0});
  Store(s.gpr[RCX] + kWaiting, uint32_t{0});
  s.gpr[RAX] = 0;
}

// Two watchers of AVS's heap at `rcx`, one for memory given out and one for memory given back, as a finished heap (0x14372DDD8) holds them. Each is
// on no list yet and so points to itself; 0x140131E53 and on hangs them in by their order if the settings ask for them.
template <uint64_t kGiven, uint64_t kReturned, uint16_t kOrder>
void MakeHeapWatchers(PesState& s) {
  constexpr uint64_t kNext = 0x00, kCall = 0x08, kSecond = 0x10, kPlace = 0x18, kWatcherBytes = 0x20;
  constexpr uint64_t kNothing = 0x14012B6A0;
  constexpr uint32_t kOn = 0x1'0000;  // the byte behind the order, which 0x140153302 asks for before it calls
  uint64_t watcher = s.gpr[RCX];
  for (const uint64_t call : {kGiven, kReturned}) {
    Store(watcher + kNext, watcher);
    Store(watcher + kCall, call);
    Store(watcher + kSecond, kNothing);
    Store(watcher + kPlace, uint64_t{kOn | kOrder});
    watcher += kWatcherBytes;
  }
}

// The address of a text in the record at `rcx`.
template <uint64_t kText>
void AddressOf(PesState& s) { s.gpr[RAX] = s.gpr[RCX] + kText; }

// The file system behind the one last asked for, 0 behind the last: 0x140191E70 beside it asks AVS's array for the first (command 9 of
// 0x140192F50), this is command 11, which goes on from there.
void NextFileSystem(PesState& s) {
  constexpr uint64_t kArrayOf = 0x140192C20, kWord = 0x1429D65F4, kNext = 0x140193900;
  const uint64_t array = CallBack(s, kArrayOf, uint32_t(s.gpr[RCX]), kWord);
  s.gpr[RAX] = array ? CallBack(s, kNext, array, 0) : 0;
}

// The word "posix" among a file system's options (their table is 0x1435125A0): the first of the two switches at `rcx`. "vf" is the second, 0x14016D3A0.
void PosixOption(PesState& s) { Store(s.gpr[RCX], uint8_t(uint8_t(s.gpr[R8]) != 0)); }

// Takes the longest-waiting thread off the list at `rcx`, 0 when nobody waits. 0x1401A70C0 puts them at the end, 0x1401A70F0 takes one out.
void FirstWaiting(PesState& s) {
  constexpr uint64_t kTakeOut = 0x1401A70F0;
  const uint64_t first = At<uint64_t>(s.gpr[RCX]);
  if (first) CallBack(s, kTakeOut, s.gpr[RCX], first);
  s.gpr[RAX] = first;
}

// Whether a log is AVS's own ("default"): only through that one may the whole log system be set up. A finished start holds what PES asked for so
// (0x141F9FC20 at 0x14372DE98), so the answer for it is yes.
void IsOwnLog(PesState& s) {
  constexpr uint64_t kOwnLog = 0x14372DDE8;
  s.gpr[RAX] = s.gpr[RCX] == kOwnLog;
}

// A part's own variables, empty.
template <uint64_t kVariables, size_t kBytes>
void StartEmpty(PesState&) { std::memset(reinterpret_cast<void*>(kVariables), 0, kBytes); }

// The commentary's language, `ecx`: as 0x1414A1B60 beside it does for the texts, with the two languages the commentary has an own number for, and the
// one PES would choose by itself (0x1414A19A0) when this one is not installed and `dl` does not insist.
void SetCommentaryLanguage(PesState& s) {
  constexpr uint64_t kLanguage = 0x1434FCE68, kInstalled = 0x143704F14, kBestInstalled = 0x1414A19A0;
  constexpr uint32_t kText7 = 7, kCommentary7 = 0x17, kText12 = 0x12, kCommentary12 = 0x16;
  uint32_t language = uint32_t(s.gpr[RCX]);
  if (language == kText7) language = kCommentary7;
  if (language == kText12) language = kCommentary12;
  if (!uint8_t(s.gpr[RDX]) && !(At<uint32_t>(kInstalled) >> (language & 31) & 1)) language = uint32_t(CallBack(s, kBestInstalled, 0, 0));
  Store(kLanguage, language);
}

// Hands work (a std::function at `rdx`) to the thread of a queue (0x1414AFA10): done at once, there is one thread.
void WorkAtOnce(PesState& s) {
  constexpr uint64_t kCallee = 0x38, kCall = 0x10;
  const uint64_t callee = At<uint64_t>(s.gpr[RDX] + kCallee);
  if (callee) CallBack(s, At<uint64_t>(At<uint64_t>(callee) + kCall), callee, 0);
}

// Whether the save data's handler at `rcx` still works: set by its constructor (0x1413F87EE), cleared by its work.
void StillWorks(PesState& s) {
  constexpr uint64_t kWorks = 0x10;
  s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + kWorks);
}

// "Yes", to a question about what only a drawing card has.
void Yes(PesState& s) { s.gpr[RAX] = 1; }

// Starts the sound: what 0x1414815E0 does, in its order, without the library behind it (CRI ADX2, its threads and Windows' output), for Godot plays
// the sounds PES orders (pes_match_sound.cpp). Of the library it needs what opens a cue sheet: PES looks up in the open ones what it may play.
void StartSound(PesState& s) {
  constexpr uint64_t kSheetGuard = 0x143AAB690, kGuardBytes = 0x30, kMeasureSheet = 0x141B7E780;  // the library's lock; how much room its record of a sheet takes
  Store(kSheetGuard, g_heap.Alloc(kGuardBytes, 0x10));
  uint32_t sheet_bytes = 0;
  CallBack(s, kMeasureSheet, 0, reinterpret_cast<uint64_t>(&sheet_bytes));
  if (!sheet_bytes) Die("the room for a cue sheet cannot be measured");
  constexpr uint64_t kMarks = 0x14148D590, kMarkCount = 8, kLoader = 0x14148CC10, kVolumeOf = 0x141484F90;
  constexpr uint64_t kParts[] = {0x14148A810, 0x14148B650, 0x141488020}, kMoreParts[] = {0x141489250, 0x1414847E0, 0x141481A40, 0x1414834F0};
  constexpr uint64_t kStarted = 0x143700A88;
  CallBack(s, kMarks, kMarkCount, 0);
  CallBack(s, kLoader, 0, 0);
  for (const uint64_t part : kParts) CallBack(s, part, 0, 0);
  for (const uint64_t group : {0, 1, 4}) CallBack(s, kVolumeOf, group, 0);
  for (const uint64_t part : kMoreParts) CallBack(s, part, 0, 0);
  // What its thread for the sheets (0x14148DC30) does before its first step; the steps are StepSounds'.
  constexpr uint64_t kReadySheets = 0x141484E90, kIsPreview = 0x141480B90;
  CallBack(s, kReadySheets, uint8_t(CallBack(s, kIsPreview, 0, 0)), 0);
  Store(kStarted, uint8_t{1});
  constexpr uint64_t kSystem = 0x1437F1340;  // of the part below, which refuses every order without this bit
  constexpr uint32_t kSystemRuns = 0x80000000;
  Store(kSystem, kSystemRuns);
  constexpr uint64_t kPlayingVoices = 0x1437F18E0;  // the first and last of its voices that play, then of the free ones, by number: it has none
  Store(kPlayingVoices, ~uint64_t{0});
  // The places it hears from (0x141B83680 without the library's side of them): what PES sets, and what counts since the last step.
  constexpr uint64_t kListenersSet = 0x1437F1918, kListeners = 0x1437F1930, kListenerCount = 0x14351AC08, kResize = 0x141B83C40;
  for (const uint64_t list : {kListenersSet, kListeners}) CallBack(s, kResize, list, At<uint8_t>(kListenerCount));
  s.gpr[RAX] = 0;
}

// Readies the table of the sheets that are open or on their way (64 entries at 0x143704010), scrambled; what ends it (0x141490C20) gives its entries back
// and takes this mark away. The entries are empty from the program's initializers on; the lock at 0x143703FD0 may be missing, and one thread needs none.
void ReadySheets(PesState& s) {
  constexpr uint64_t kReady = 0x143703FF0;
  Store(kReady, uint8_t{1});
  s.gpr[RAX] = 0;
}

// The room for the library's record of an open cue sheet (0x141B7E9A0), which PES takes out of a stretch of its own for the library, and gives back.
void RoomForSheet(PesState& s) { s.gpr[RAX] = g_heap.Alloc(uint32_t(s.gpr[RCX]), 0x10); }
void RoomOfSheetBack(PesState& s) { g_heap.Free(s.gpr[RCX]); }

// The address of a thing in the program, for functions that answer nothing else.
template <uint64_t kThing>
void This(PesState& s) { s.gpr[RAX] = kThing; }

// The user's options (0xE4 bytes at +0x130A4 of the game's user data), as in a finished start.
void DefaultOptions(PesState& s) {
  constexpr uint32_t kOptions[] = {
      0x5010A06, 0x3010005, 0x1701, 0xC00000, 0xB70000, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF,
      0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFE,
      0x1010000, 0xFFFD, 0x1010000, 0x12, 0x1010000, 0x1D, 0x1010000, 0x37, 0x1010000, 2, 0x1010000, 0x1002F,
      0x1010000, 0x10032, 0x1010000, 0x1002B, 0x1010000, 0x10040, 0x1010000, 0x302FFFF, 0x1010200, 0x16FFFD, 0x90023, 0x2B000A,
      0x80002, 0x180013, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 1, 0,
  };
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), kOptions, sizeof kOptions);
}
// The menus' music (+0x13188 there): two lists of the same 25 pieces, each piece on, and how many.
void DefaultMusic(PesState& s) {
  constexpr uint64_t kBytes = 0x12A0, kLists[] = {0x289, 0xA89}, kPieceBytes = 0x20, kCounts = 0x1289;
  constexpr uint8_t kPieces = 25;
  const uint64_t music = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(music), 0, kBytes);
  Store(music, uint32_t{1});
  for (const uint64_t list : kLists)
    for (int piece = 0; piece < kPieces; ++piece)
      std::snprintf(reinterpret_cast<char*>(music + list + piece * kPieceBytes), kPieceBytes, "BGM0_LIC_MENU_%02d", piece + 1);
  Store(music + kCounts, kPieces), Store(music + kCounts + 1, kPieces);
  constexpr uint32_t kBoth = 5;  // two numbers of a finished start
  Store(music + 0x1294, kBoth), Store(music + 0x1298, kBoth);
}

// Keeps its argument at `kVariable`.
template <uint64_t kVariable>
void Keep(PesState& s) { Store(kVariable, s.gpr[RCX]); }

// The splitting step of the C++ library's sort as PES has it (Microsoft's of 2015), over pointers to records: its order among equal records counts. The
// middle, all equal to one of them, comes out as [first, behind the last). 0x1414EA770 beside this one is the same by another number, and readable.
template <class Key>
std::pair<uint64_t*, uint64_t*> SplitForSort(uint64_t* first, uint64_t* last, Key key) {
  const auto less = [&](const uint64_t* a, const uint64_t* b) { return key(*a) < key(*b); };
  const auto median = [&](uint64_t* a, uint64_t* b, uint64_t* c) {
    if (less(b, a)) std::swap(*b, *a);
    if (!less(c, b)) return;
    std::swap(*c, *b);
    if (less(b, a)) std::swap(*b, *a);
  };
  uint64_t *const middle = first + (last - first) / 2, *const end = last - 1;
  constexpr ptrdiff_t kFew = 40;
  if (end - first > kFew) {
    const ptrdiff_t step = (end - first + 1) / 8;
    median(first, first + step, first + 2 * step), median(middle - step, middle, middle + step), median(end - 2 * step, end - step, end);
    median(first + step, middle, end - step);
  } else {
    median(first, middle, end);
  }
  uint64_t *low = middle, *high = middle + 1;
  while (first < low && !less(low - 1, low) && !less(low, low - 1)) --low;
  while (high < last && !less(high, low) && !less(low, high)) ++high;
  uint64_t *right = high, *left = low;
  for (;;) {
    for (; right < last; ++right) {
      if (less(low, right)) continue;
      if (less(right, low)) break;
      if (high++ != right) std::swap(high[-1], *right);
    }
    for (; first < left; --left) {
      if (less(left - 1, low)) continue;
      if (less(low, left - 1)) break;
      if (--low != left - 1) std::swap(*low, left[-1]);
    }
    if (left == first && right == last) return {low, high};
    if (left == first) {
      if (high != right) std::swap(*low, *high);
      ++high;
      std::swap(*low++, *right++);
    } else if (right == last) {
      if (--left != --low) std::swap(*left, *low);
      std::swap(*low, *--high);
    } else {
      std::swap(*right++, *--left);
    }
  }
}
// Records by the 16 bits at +4 (result, first, behind the last).
void SplitByNumber(PesState& s) {
  constexpr uint64_t kNumber = 4;
  const auto [low, high] = SplitForSort(reinterpret_cast<uint64_t*>(s.gpr[RDX]), reinterpret_cast<uint64_t*>(s.gpr[R8]), [](uint64_t record) { return At<uint16_t>(record + kNumber); });
  Store(s.gpr[RCX], reinterpret_cast<uint64_t>(low)), Store(s.gpr[RCX] + 8, reinterpret_cast<uint64_t>(high));
  s.gpr[RAX] = s.gpr[RCX];
}

// std::wstring's own: the text at `rdx` becomes that of the string at `rcx`.
void AssignWide(PesState& s) {
  constexpr uint64_t kAssign = 0x141412030;  // (string, text, letters)
  s.gpr[R8] = std::char_traits<char16_t>::length(reinterpret_cast<const char16_t*>(s.gpr[RDX]));
  s.gpr[RAX] = CallBack(s, kAssign, s.gpr[RCX], s.gpr[RDX]);
}

// The save manager's own thread (0x1413F7790): it waits for a signal, does each job in its list, and waits again. Who gives the signal, having let go of
// the list, does the round here: the thread's function runs until it would wait a second time, and is then told to end.
constexpr uint64_t kSaveManager = 0x143700810, kSaveSignal = 0x30, kSaveEnds = 0x68;
int g_save_waits = -1;  // how often it has waited in this round; -1: no round
void GiveSignal(PesState& s) {
  constexpr uint64_t kThread = 0x08, kRun = 0x1413F7790;
  constexpr uint32_t kNoEvent = 0x18000003;
  const uint64_t signal = s.gpr[RCX], manager = At<uint64_t>(kSaveManager);
  if (manager && signal == manager + kSaveSignal && g_save_waits < 0) {
    g_save_waits = 0;
    CallBack(s, kRun, manager + kThread, 0);
    g_save_waits = -1;
    Store(manager + kSaveEnds, uint32_t{0});
  }
  s.gpr[RAX] = At<uint64_t>(signal) ? 0 : kNoEvent;
}
void AwaitSignal(PesState& s) {
  const uint64_t manager = At<uint64_t>(kSaveManager);
  if (g_save_waits >= 0 && s.gpr[RCX] == manager + kSaveSignal && g_save_waits++ > 0) Store(manager + kSaveEnds, uint32_t{1});
  s.gpr[RAX] = 0;
}

// Whether the game has the file `rcx`: 0x1414A8D60 asks CRI's packs or fox's.
void FileExists(PesState& s) {
  const std::string_view path = reinterpret_cast<const char*>(s.gpr[RCX]);
  s.gpr[RAX] = g_files.Exists(path.data());
  // The menus' way is in these scripts; one is asked for when the menus go there.
  constexpr std::string_view kScripts = "/script/flow/";
  if (const size_t at = path.find(kScripts); at != path.npos) std::fprintf(stderr, "boot: frame %d: the menus go to %s\n", g_frame_number, path.data() + at + kScripts.size());
}

// Films (sys::MovieManager's step, 0x14149D400): CRI plays them for PES, and it is not here. Each one asked for has ended at once: its source is taken from
// the queue as at the end of a film, and the film stands idle again.
void FilmsEnd(PesState& s) {
  constexpr uint64_t kFilms = 0x08, kFilm = 0x10, kSources = 0x10, kGivenBack = 0x40, kTake = 0x14149D8A0, kRemove = 0x14149E100, kFree = 0x1403FB5B0;
  constexpr uint64_t kName = 0x08, kNameRoom = 0x20, kShort = 0x10;  // of a source
  static uint8_t source[0x80];
  static const uint32_t kind = 2;
  // As the step itself begins: until movie/fade/settings.json is read, which names the film of each wipe. A replay waits behind one for its file.
  constexpr uint64_t kRuns = 0x48, kSettings = 0x50, kReadSettings = 0x1414B3190, kSettingsRead = 0x1414B2CF0;
  const uint64_t manager = s.gpr[RCX], list = At<uint64_t>(manager + kFilms), taken = reinterpret_cast<uint64_t>(source);
  if (!At<uint8_t>(manager + kRuns)) return;
  if (const uint64_t settings = At<uint64_t>(manager + kSettings)) {
    CallBack(s, kReadSettings, settings, 0);
    if (!uint8_t(CallBack(s, kSettingsRead, settings, 0))) return;
  }
  for (uint64_t node = At<uint64_t>(list); node != list; node = At<uint64_t>(node)) {
    const uint64_t film = At<uint64_t>(node + kFilm);
    if (At<uint8_t>(film + kGivenBack)) return void(CallBack(s, kRemove, manager, film));
    while (At<uint64_t>(film + kSources)) {
      CallBack(s, kTake, film, taken);
      if (At<uint64_t>(taken + kNameRoom) >= kShort) CallBack(s, kFree, reinterpret_cast<uint64_t>(&kind), At<uint64_t>(taken + kName));
    }
  }
}

// Makes the pages of the first start known (language, controls, brightness), as 0x140A95F30 beside this one does with its own table.
void FirstStartPages(PesState& s) {
  constexpr uint64_t kPages = 0x1434AA940, kPageBytes = 40, kCount = 6, kMakeKnown = 0x140E9FC90;
  for (uint64_t page = 0; page < kCount; ++page) CallBack(s, kMakeKnown, kPages + page * kPageBytes, 0);
}

// The picture's brightness for a level 0 to 100, between the steps of PES's table: 0x141EAF050 beside it reads the second number of each step this way,
// and this one, INF, the first. Only the renderer uses it, and Godot draws.
void BrightnessOfLevel(PesState& s) {
  struct Step { uint32_t level; float first, second; };
  const auto* const steps = reinterpret_cast<const Step*>(uint64_t{0x142B67090});
  constexpr int kSteps = 5;
  const auto level = uint8_t(s.gpr[RCX]);
  float value = steps[kSteps - 1].first;
  for (int i = 1; i < kSteps; ++i)
    if (level >= steps[i - 1].level && level <= steps[i].level) {
      value = steps[i - 1].first + (steps[i].first - steps[i - 1].first) * float(level - steps[i - 1].level) / float(steps[i].level - steps[i - 1].level);
      break;
    }
  std::memset(s.xmm[0], 0, sizeof s.xmm[0]), std::memcpy(s.xmm[0], &value, sizeof value);
}

// edit::LoadData is taken away (its +8): what a cancelled one still holds is let go of, as edit::DataImport's own does with its thread (0x141F15300) and
// as the steps 8 and 9 of 0x141EFAF60 do with an edit manager made for the loading. Yes, it may go.
void EditLoadingGoes(PesState& s) {
  constexpr uint64_t kOwnManager = 0x70, kThread = 0x88, kJoin = 0x141B37860, kUses = 0x08, kImports = 0x140E4B2F0, kManager = 0x141EF2250, kDrop = 0x141EEDAA0;
  const uint64_t loading = s.gpr[RCX];
  if (const uint64_t thread = At<uint64_t>(loading + kThread)) {
    CallBack(s, kJoin, thread, 0);
    Store(thread + kUses, At<uint32_t>(thread + kUses) - 1);
    if (At<int32_t>(thread + kUses) == 0) CallBack(s, At<uint64_t>(At<uint64_t>(thread)), thread, 0);
    Store(loading + kThread, uint64_t{0});
    CallBack(s, kImports, 0, 0);
  }
  if (At<uint8_t>(loading + kOwnManager)) {
    Store(loading + kOwnManager, uint8_t{0});
    if (const uint64_t manager = CallBack(s, kManager, 0, 0)) CallBack(s, kDrop, manager, 0);
  }
  s.gpr[RAX] = 1;
}

// edit::LoadOtherCategoryData is taken away (its +8): its thread is told to stop, waited for and let go of, as 0x141F0B680 does before it makes another.
void OtherLoadingGoes(PesState& s) {
  constexpr uint64_t kThread = 0x70, kStop = 0x140E7DE40, kJoin = 0x141B37860, kUses = 0x08;
  const uint64_t loading = s.gpr[RCX];
  if (const uint64_t thread = At<uint64_t>(loading + kThread)) {
    CallBack(s, kStop, thread, 0), CallBack(s, kJoin, thread, 0);
    Store(thread + kUses, At<uint32_t>(thread + kUses) - 1);
    if (At<int32_t>(thread + kUses) == 0) CallBack(s, At<uint64_t>(At<uint64_t>(thread)), thread, 0);
    Store(loading + kThread, uint64_t{0});
  }
  s.gpr[RAX] = 1;
}

// Deletes the object the edit manager holds at `kPlace`, when it does: the counterpart of 0x141EEBC90 (ExportTeamData) and 0x141EEBC30 (ExportCompeData).
template <uint64_t kPlace>
void DeleteHeld(PesState& s) {
  constexpr uint64_t kScopeBegins = 0x1403FB730, kScopeEnds = 0x1403FB710, kDeleteItself = 1;
  static const uint32_t kind = 0x23;  // of the memory, as everywhere in the edit manager
  static uint64_t scope[2];
  const uint64_t manager = s.gpr[RCX], held = At<uint64_t>(manager + kPlace);
  if (!held) return;
  CallBack(s, kScopeBegins, reinterpret_cast<uint64_t>(scope), reinterpret_cast<uint64_t>(&kind));
  CallBack(s, At<uint64_t>(At<uint64_t>(held)), held, kDeleteItself);
  CallBack(s, kScopeEnds, reinterpret_cast<uint64_t>(scope), 0);
  Store(manager + kPlace, uint64_t{0});
}

// Of the settings a match is loaded from: the setters of its injuries and of its neutral ground, both given a bool's address. An exhibition match holds 1
// in both, as in the captured ones; the getters beside them are readable (0x1414C1980, 0x1414C1990).
template <uint64_t kPlace>
void SetSettingFrom(PesState& s) { Store(s.gpr[RCX] + kPlace, At<uint8_t>(s.gpr[RDX])); }

// The last word of the settings' match environment (+0x70 +0x98): its readers hand it to the choice of kits (0x141523FF0), which puts it back in that place
// of the environment it writes. 0 in every captured match.
void EnvironmentEnd(PesState& s) {
  constexpr uint64_t kEnvironmentEnd = 0x70 + 0x98;
  s.gpr[RAX] = At<uint64_t>(s.gpr[RCX] + kEnvironmentEnd);
}

// criFsBinder_GetStatus(package, where to put the answer): a match's loader waits for its sound packages, which lie in memory by then, to be opened by
// CRI's library (0x1414A7A30). That library is not here, for Godot plays the sounds and opens the packages itself: every package counts as open.
void SoundPackageIsOpen(PesState& s) {
  constexpr uint32_t kComplete = 2;
  Store(s.gpr[RDX], kComplete);
  s.gpr[RAX] = 0;
}

// AVS's last words before it stops the program for good: the part's name and the message, unfilled, with its first two values.
void AvsGivesUp(PesState& s) {
  std::fprintf(stderr, "boot: AVS gives up: %s: %s (%#llx, %#llx) at %#llx\n", reinterpret_cast<const char*>(s.gpr[RCX]), reinterpret_cast<const char*>(s.gpr[RDX]),
               static_cast<unsigned long long>(s.gpr[R8]), static_cast<unsigned long long>(s.gpr[R9]), static_cast<unsigned long long>(At<uint64_t>(s.gpr[RSP])));
  std::_Exit(2);
}

// AVS's two clocks, Windows' counter and the processor's: AVS measures the second by the first, and gets the same answer on every PC.
void TicksNow(PesState& s) { s.gpr[RAX] = Now_ms() * (kWindowsTicks / 1000); }

// std::vector's own: room for `rdx` entries in the empty vector at `rcx` (first, behind the last, end of the room). Answers whether any.
template <uint64_t kEntryBytes, uint64_t kAllocate, uint64_t kTag>
void RoomFor(PesState& s) {
  constexpr uint64_t kAlign = 0x10;
  const uint64_t vector = s.gpr[RCX], bytes = s.gpr[RDX] * kEntryBytes;
  if (bytes == 0) return void(s.gpr[RAX] = 0);
  s.gpr[R8] = kTag;
  const uint64_t room = CallBack(s, kAllocate, bytes, kAlign);
  Store(vector, room), Store(vector + 8, room), Store(vector + 16, room + bytes);
  s.gpr[RAX] = 1;
}
constexpr uint64_t kAllocateTagged = 0x1403CF740;

// The place before the first entry of the linked list at rcx + 8, for a walk over it: the list, and its first link.
void ListBegin(PesState& s) {
  constexpr uint64_t kList = 0x08, kFirst = 0x28;
  const uint64_t list = s.gpr[RCX] + kList;
  Store(s.gpr[RDX], list), Store(s.gpr[RDX] + 8, At<uint64_t>(list + kFirst));
  s.gpr[RAX] = s.gpr[RDX];
}

// What makes the pads' library (cobra::hid::ModMeHid, 0x20 bytes, by the step `hid`): keeps its arguments, which 0x141B57FC0 hands on.
void MakePads(PesState& s) {
  constexpr uint64_t kMethods = 0x142AC6FA8, kBytes = 0x20;
  constexpr uint64_t kWindow = 0x08, kProgram = 0x10, kSwitches = 0x18;
  constexpr uint64_t kFifth = 0x28, kSixth = 0x30;  // arguments, behind the return address and the four registers' room
  const uint64_t made = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(made), 0, kBytes);
  Store(made, kMethods);
  Store(made + kWindow, At<uint64_t>(s.gpr[RSP] + kFifth));
  Store(made + kProgram, At<uint64_t>(s.gpr[RSP] + kSixth));
  Store(made + kSwitches, uint8_t(s.gpr[RDX])), Store(made + kSwitches + 1, uint8_t(s.gpr[R8])), Store(made + kSwitches + 2, uint8_t(s.gpr[R9]));
  s.gpr[RAX] = made;
}

// Keeps the seven functions the caller lists at `rcx` (0x140290347), where a finished start has them.
void KeepCallbacks(PesState& s) {
  constexpr uint64_t kCallbacks = 0x1436DCE50, kBytes = 7 * sizeof(uint64_t);
  std::memcpy(reinterpret_cast<void*>(kCallbacks), reinterpret_cast<const void*>(s.gpr[RCX]), kBytes);
}

// The number the object of 0x14032B650 (kept at 0x1436DB950) has at +4 in a finished start; what it counts is OPEN.
void ObjectsNumber(PesState& s) {
  constexpr uint64_t kNumber = 9;
  s.gpr[RAX] = kNumber;
}

// Makes the loader of `.ftex` files and leaves a counted pointer to it at `rcx`, as 0x14167C620 does for `.fmdl`.
void MakeTextureLoader(PesState& s) {
  constexpr uint64_t kAllocate = 0x1403CF740, kPointTo = 0x1403CF7E0, kMethods = 0x1429FA6C8, kBytes = 0x10, kAlign = 0x08, kTag = 0x10001;
  const uint64_t pointer = s.gpr[RCX];
  s.gpr[R8] = kTag;
  const uint64_t loader = CallBack(s, kAllocate, kBytes, kAlign);
  Store(loader, kMethods), Store(loader + 8, uint32_t{0});
  Store(pointer, uint64_t{0});
  CallBack(s, kPointTo, pointer, loader);
  s.gpr[RAX] = pointer;
}

// The empty ordered list 0x1416557C0 fills: room for 16 pointers, how many there are, the number given in `edx`, and by each one's own number
// the place it stands at (-1: not in the list).
void MakeOrderedList(PesState& s) {
  constexpr uint64_t kMost = 16, kCount = kMost * sizeof(uint64_t), kGiven = kCount + 4, kPlaces = kCount + 8;
  const uint64_t list = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(list), 0, kGiven);
  Store(list + kGiven, uint32_t(s.gpr[RDX]));
  std::memset(reinterpret_cast<void*>(list + kPlaces), 0xFF, kMost * sizeof(int32_t));
  s.gpr[RAX] = list;
}

// An empty table, as 0x14161AEE9 lays out the one beside it: nothing in it, no first and last entry, no room.
void MakeEmptyTable(PesState& s) {
  constexpr uint64_t kFirstAndLast = 0x08, kFree = 0x10, kRoom = 0x18, kBytes = 0x30;
  const uint64_t table = s.gpr[RCX];
  Store(table, uint64_t{0});
  Store(table + kFirstAndLast, ~uint64_t{0}), Store(table + kFree, ~uint32_t{0});
  std::memset(reinterpret_cast<void*>(table + kRoom), 0, kBytes - kRoom);
  s.gpr[RAX] = table;
}

// The object at 0x1437C8090 (0x34 bytes), as a finished start has it: two numbers of 4 and a switch that is on. What they are for is OPEN.
void MakeTwoFours(PesState& s) {
  constexpr uint64_t kFirst = 0x14, kSecond = 0x2C, kSwitch = 0x30, kBytes = 0x34;
  const uint64_t made = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(made), 0, kBytes);
  Store(made + kFirst, uint32_t{4}), Store(made + kSecond, uint32_t{4}), Store(made + kSwitch, uint8_t{1});
  s.gpr[RAX] = made;
}

// The description 0x14036C650 makes a buffer from: its name, bytes of an entry, entries, use, owner. The callers fill it in; here it is empty.
void MakeBufferDescription(PesState& s) {
  constexpr uint64_t kCopyName = 0x1403D2180, kEntryBytes = 0x08, kBytes = 0x20;  // copying from no name gives PES's empty one
  const uint64_t description = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(description), 0, kBytes);
  CallBack(s, kCopyName, description, description + kEntryBytes);
  s.gpr[RAX] = description;
}

// The core a thread shall run on, in its description (0x1403DC390 makes it: -1, any).
void SetCore(PesState& s) {
  constexpr uint64_t kCore = 0x18;
  Store(s.gpr[RCX] + kCore, uint32_t(s.gpr[RDX]));
}

// Two empty lists to be filled and emptied in turn, larger than those of 0x1417A7B40: a lock, both lists, the one in use, the rest empty.
void MakeListPair(PesState& s) {
  constexpr uint64_t kLists = 0x10, kInUse = 0x70, kBytes = 0xE8;
  const uint64_t pair = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(pair), 0, kBytes);
  Store(pair + kInUse, pair + kLists);
  s.gpr[RAX] = pair;
}

// Sends a message to PES's window. There is none; the one message with something to do is "work off the graphics jobs" (0x141712F28), which
// waits for its end: done here at once, a job's first method and then the word that it is finished.
void WindowsWork(PesState& s) {
  constexpr uint32_t kWorkOffJobs = 0x8201;
  constexpr uint64_t kJobs = 0x143747EA0, kTakeJob = 0x1417141E0, kTellFinished = 0x14184D3F0, kFinished = 0x10;
  if (uint32_t(s.gpr[RDX]) == kWorkOffJobs)
    if (const uint64_t job = CallBack(s, kTakeJob, At<uint64_t>(kJobs), 0)) {
      CallBack(s, At<uint64_t>(At<uint64_t>(job)), job, 0);
      if (const uint64_t finished = At<uint64_t>(job + kFinished)) {
        static uint64_t answer;
        s.gpr[R8] = 1;
        CallBack(s, kTellFinished, finished, reinterpret_cast<uint64_t>(&answer));
      }
    }
  s.gpr[RAX] = 1;
}

// Makes the chain of pictures a window shows and leaves the library's wrapper of it (0x141FEBD80) at +0x38 of the window's object.
void MakePictureChain(PesState& s) {
  constexpr uint64_t kChain = 0x38, kWidth = 0x74, kHeight = 0x78, kWindowed = 0x80, kWrap = 0x141FEBD80;
  constexpr uint32_t kColours = 0x1D, kExchange = 3;  // of a finished one: R8G8B8A8_UNORM_SRGB, FLIP_SEQUENTIAL
  const uint64_t window = s.gpr[RCX];
  uint32_t description[18] = {At<uint32_t>(window + kWidth), At<uint32_t>(window + kHeight), 0, 0, kColours, 0, 0, /*samples*/ 1, 0,
                              /*drawn to*/ 0x20, /*pictures*/ 2};
  description[14] = At<uint8_t>(window + kWindowed), description[15] = kExchange;
  Store(window + kChain, CallBack(s, kWrap, MakeNoSwapChain(description), reinterpret_cast<uint64_t>(description)));
}

// Whether an object got the memory it asked for (its result goes to `rdx`): here it always does.
void GotItsMemory(PesState& s) {
  Store(s.gpr[RDX], uint32_t{0});
  s.gpr[RAX] = s.gpr[RDX];
}

// Makes a canvas the current one, beside the main one 0x1416853D0 has just set.
void SetCurrentCanvas(PesState& s) {
  constexpr uint64_t kGraphics = 0x14373EA98, kCurrentCanvas = 0x28;
  Store(At<uint64_t>(kGraphics) + kCurrentCanvas, s.gpr[RCX]);
}

// A number of a camera, 0x3E for the main one: at +0x67C in a finished start. What it counts is OPEN.
void SetCamerasNumber(PesState& s) {
  constexpr uint64_t kNumber = 0x67C;
  Store(s.gpr[RCX] + kNumber, uint32_t(s.gpr[RDX]));
}

// Reads a whole script file (its path at `rcx`) into the buffer at `rdx` and answers its size, 0 when there is none.
void ReadScript(PesState& s) {
  constexpr uint64_t kMakeRoom = 0x1403D3A00, kBytesOf = 0x1403D3910;
  const uint64_t buffer = s.gpr[RDX];
  const char* const path = GameFiles::InPacks(reinterpret_cast<const char*>(s.gpr[RCX]));
  const int64_t size = g_files.Size(path);
  std::fprintf(stderr, "boot: script %s: %lld bytes\n", path, static_cast<long long>(size));
  if (size <= 0) return void(s.gpr[RAX] = 0);
  CallBack(s, kMakeRoom, buffer, uint64_t(size));
  g_files.Read(path, 0, reinterpret_cast<uint8_t*>(CallBack(s, kBytesOf, buffer, 0)), uint64_t(size));
  s.gpr[RAX] = uint64_t(size);
}

// The common part of an object, of which the caller and its class fill in the rest: empty.
template <uint64_t kBytes>
void MakeEmpty(PesState& s) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kBytes);
  s.gpr[RAX] = s.gpr[RCX];
}

// Makes the one object of a class that its variable names, of nothing but its methods and zeroes, from cobra's memory.
template <uint64_t kVariable, uint64_t kMethods, uint64_t kBytes>
void MakeOnlyOne(PesState& s) {
  constexpr uint64_t kAllocate = 0x1403FB410, kAlign = 0x10;
  static const uint32_t kind = 1;
  if (At<uint64_t>(kVariable)) return;
  s.gpr[R8] = kAlign;
  const uint64_t object = CallBack(s, kAllocate, reinterpret_cast<uint64_t>(&kind), kBytes);
  std::memset(reinterpret_cast<void*>(object), 0, kBytes);
  Store(object, kMethods);
  Store(kVariable, object);
  s.gpr[RAX] = object;
}

// The common part of the shadow renderers, as 0x141755FA0 sets it up in place: one split of three ones, four pictures.
void MakeShadowRenderer(PesState& s) {
  constexpr uint64_t kMethods = 0x141755FC8 + 0x12CAFC8, kBytes = 0x30;
  const uint64_t renderer = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(renderer), 0, kBytes);
  Store(renderer, kMethods);
  Store(renderer + 0x08, 1.0f), Store(renderer + 0x10, 1.0f), Store(renderer + 0x18, 1.0f), Store(renderer + 0x2C, uint32_t{4});
  s.gpr[RAX] = renderer;
}

// The C++ library's sort of pairs (a number, what belongs to it) between `rcx` and `rdx`, by the number (0x1417D4070 compares).
void SortByNumber(PesState& s) {
  struct Pair { uint32_t number, value; };
  std::sort(reinterpret_cast<Pair*>(s.gpr[RCX]), reinterpret_cast<Pair*>(s.gpr[RDX]), [](Pair a, Pair b) { return a.number < b.number; });
}

// fox::Application::SetMainGame(result, game): where 0x140328F6E, which takes a game away, looks for it.
void SetMainGame(PesState& s) {
  constexpr uint64_t kMainGame = 0x120;
  Store(s.gpr[RCX] + kMainGame, At<uint64_t>(s.gpr[R8]));
  Store(s.gpr[RDX], uint32_t{0});
  s.gpr[RAX] = s.gpr[RDX];
}

// fox's table of objects by name (as 0x140327610 searches it): the first entry of each slot, the entries, the objects. 0 when the name is not there.
uint64_t FindByName(uint64_t table, uint64_t name) {
  constexpr uint64_t kRoom = 0x04, kSlots = 0x18, kEntries = 0x20, kObjects = 0x28;
  constexpr uint64_t kEntryBytes = 24, kNext = 0x10, kHash = 0x10;  // of the name's own data
  constexpr uint32_t kEnd = ~uint32_t{0};
  const uint32_t room = At<uint32_t>(table + kRoom);
  if (!room) return 0;
  const uint64_t hash = At<uint64_t>(At<uint64_t>(name) + kHash), entries = At<uint64_t>(table + kEntries);
  uint32_t at = At<uint32_t>(At<uint64_t>(table + kSlots) + hash % (uint64_t{room} * 2) * sizeof(uint32_t));
  while (at != kEnd && At<uint64_t>(At<uint64_t>(entries + at * kEntryBytes) + kHash) != hash) at = At<uint32_t>(entries + at * kEntryBytes + kNext);
  return at == kEnd ? 0 : At<uint64_t>(At<uint64_t>(table + kObjects) + at * sizeof(uint64_t));
}

// A game's bucket of a name: a counted pointer to it at `rdx`, to nothing when there is none.
void FindBucket(PesState& s) {
  constexpr uint64_t kBuckets = 0x28, kPointTo = 0x1402647D0;
  const uint64_t pointer = s.gpr[RDX], bucket = FindByName(s.gpr[RCX] + kBuckets, s.gpr[R8]);
  Store(pointer, uint64_t{0});
  CallBack(s, kPointTo, pointer, bucket);
  s.gpr[RAX] = pointer;
}

// How many bits of a name packed at six bits a letter are used, and one: 0x140149E60 writes it, 0x14014AF20 reads it itself for the same sum
// that 0x14014B140 does with this answer.
void PackedNameLength(PesState& s) {
  constexpr uint64_t kLength = 0x18;
  s.gpr[RAX] = At<uint8_t>(s.gpr[RCX] + kLength);
}

// The common part of the object at 0x143768AC0; 0x1417A3680 fills in all but the start. Two ones there in a finished start, and then the
// picture's size, which whoever changes it writes. Its methods are its class's, put in by the caller.
void MakeSharedStates(PesState& s) {
  constexpr uint64_t kOnes = 0x08, kBytes = 0xBC;
  const uint64_t made = s.gpr[RCX];
  std::memset(reinterpret_cast<void*>(made), 0, kBytes);
  Store(made + kOnes, uint32_t{1}), Store(made + kOnes + 4, uint32_t{1});
  s.gpr[RAX] = made;
}

// The picture the graphics device (DgDx11) draws the scene into: +0x210, as the object 0x14170BF60 makes of it shows in a finished start. That the
// flag which 0x141712510 asks turns to the second of the pair here too is INF.
void ScenePicture(PesState& s) {
  constexpr uint64_t kFlags = 0x1F0, kFirst = 0x210, kSecond = 0x218;
  constexpr uint32_t kSecondInUse = 0x40;
  const uint64_t device = s.gpr[RCX];
  s.gpr[RAX] = At<uint64_t>(device + (At<uint32_t>(device + kFlags) & kSecondInUse ? kSecond : kFirst));
}

// Makes a graphics effect: an object of its class, empty otherwise. As the readable maker 0x14170C6D0 does.
template <uint64_t kMethods, uint64_t kBytes>
void MakeEffect(PesState& s) {
  constexpr uint64_t kAllocate = 0x1403CF740, kAlign = 0x08, kTag = 0x10001;
  s.gpr[R8] = kTag;
  const uint64_t effect = CallBack(s, kAllocate, kBytes, kAlign);
  std::memset(reinterpret_cast<void*>(effect), 0, kBytes);
  Store(effect, kMethods);
  s.gpr[RAX] = effect;
}

// By the function's address and by the scrambled place it jumps to.
const struct { uint64_t va; void (*theirs)(PesState&); void (*ours)(PesState&); } kWrittenAnew[] = {  // theirs: null where the layer has none
    {0x1414A1310, pes_fn_1414A1310, SettingsDefaults},
    {0x1449E6DE0, pes_fn_1449E6DE0, SettingsDefaults},
    {0x1414A17A0, pes_fn_1414A17A0, Nothing},
    {0x1449E9030, pes_fn_1449E9030, Nothing},
    {0x1414B0440, pes_fn_1414B0440, Nothing},
    {0x144A14570, pes_fn_144A14570, Nothing},
    {0x141480AA0, pes_fn_141480AA0, OpenArchives},
    {0x14494E5D0, pes_fn_14494E5D0, OpenArchives},
    {0x1415A3800, pes_fn_1415A3800, Nothing},  // sets a variable of the library to 0, which it is
    {0x144B415A0, pes_fn_144B415A0, Nothing},
    {0x141B04830, pes_fn_141B04830, ListEntry},
    {0x15B226E10, pes_fn_15B226E10, ListEntry},
    {0x1403E8890, pes_fn_1403E8890, ReadClockRate},
    {0x143E93650, pes_fn_143E93650, ReadClockRate},
    {0x1403E8800, pes_fn_1403E8800, TimeNow},
    {0x1403FA490, pes_fn_1403FA490, RoomFor<24, kAllocateTagged, 0xB0001>},
    {0x143EB2190, pes_fn_143EB2190, RoomFor<24, kAllocateTagged, 0xB0001>},
    {0x1403EF410, pes_fn_1403EF410, ListBegin},
    {0x143E9DBA0, pes_fn_143E9DBA0, ListBegin},
    {0x141B57880, pes_fn_141B57880, MakePads},
    {0x15B23E080, pes_fn_15B23E080, MakePads},
    {0x1403893B0, pes_fn_1403893B0, KeepCallbacks},
    {0x143E00FF0, pes_fn_143E00FF0, KeepCallbacks},
    {0x14031A3A0, pes_fn_14031A3A0, ObjectsNumber},
    {0x143DD9A30, pes_fn_143DD9A30, ObjectsNumber},
    {0x14167C690, pes_fn_14167C690, MakeTextureLoader},
    {0x14EB19710, pes_fn_14EB19710, MakeTextureLoader},
    {0x14166DAF0, pes_fn_14166DAF0, Nothing},  // makes the tables behind 0x14373B3B0; no readable code asks for them (OPEN), freeing none is allowed
    {0x14EA85C90, pes_fn_14EA85C90, Nothing},
    {0x141655560, pes_fn_141655560, MakeOrderedList},
    {0x14EA78580, pes_fn_14EA78580, MakeOrderedList},
    {0x14162BC20, pes_fn_14162BC20, MakeEmptyTable},
    {0x14EA719A0, pes_fn_14EA719A0, MakeEmptyTable},
    {0x141949160, pes_fn_141949160, MakeTwoFours},
    {0x15B01DC10, pes_fn_15B01DC10, MakeTwoFours},
    {0x14036BF80, pes_fn_14036BF80, MakeBufferDescription},
    {0x143DF7C10, pes_fn_143DF7C10, MakeBufferDescription},
    {0x1403DC740, pes_fn_1403DC740, SetCore},
    {0x143E91CD0, pes_fn_143E91CD0, SetCore},
    {0x1417A7BC0, pes_fn_1417A7BC0, MakeListPair},
    {0x14EBD1840, pes_fn_14EBD1840, MakeListPair},
    {0x1415CFF40, pes_fn_1415CFF40, WindowsWork},
    {0x141711A80, pes_fn_141711A80, MakePictureChain},
    {0x14EB53440, pes_fn_14EB53440, MakePictureChain},
    {0x141791CF0, pes_fn_141791CF0, GotItsMemory},  // the texture storage (TextureStorageManagerDx11)
    {0x14EBCA900, pes_fn_14EBCA900, GotItsMemory},
    {0x141686C00, pes_fn_141686C00, SetCurrentCanvas},
    {0x14EB1C140, pes_fn_14EB1C140, SetCurrentCanvas},
    {0x141683170, pes_fn_141683170, SetCamerasNumber},
    {0x14EB1B180, pes_fn_14EB1B180, SetCamerasNumber},
    {0x14029EF20, pes_fn_14029EF20, ReadScript},
#define EFFECT(maker, scrambled, methods, bytes) \
  {0x##maker, pes_fn_##maker, MakeEffect<methods, bytes>}, {0x##scrambled, pes_fn_##scrambled, MakeEffect<methods, bytes>},
#include "pes_match_boot_effects.def"
#undef EFFECT
    {0x141719E40, pes_fn_141719E40, MakeSharedStates},
    {0x14EB955C0, pes_fn_14EB955C0, MakeSharedStates},
    {0x141712560, pes_fn_141712560, ScenePicture},
    {0x14EB5AF40, pes_fn_14EB5AF40, ScenePicture},
    {0x14171ABB0, pes_fn_14171ABB0, MakeEmpty<0x30>},  // the object at 0x143748078
    {0x14EB96C00, pes_fn_14EB96C00, MakeEmpty<0x30>},
    {0x141755EF0, pes_fn_141755EF0, MakeShadowRenderer},
    {0x14EBABED0, pes_fn_14EBABED0, MakeShadowRenderer},
    {0x14174E050, pes_fn_14174E050, MakeEmpty<0x10>},  // the pictures the filters after drawing share (PostFilterWorkBuffer)
    {0x14EBA6D60, pes_fn_14EBA6D60, MakeEmpty<0x10>},
    {0x1417D41F0, pes_fn_1417D41F0, SortByNumber},
    {0x14EBDC420, pes_fn_14EBDC420, SortByNumber},
    {0x14175EA70, pes_fn_14175EA70, MakeEmpty<0x50>},  // the tone filter (TonemapFilterDx11); the numbers it draws with, if any stand here, are OPEN
    {0x14EBB2580, pes_fn_14EBB2580, MakeEmpty<0x50>},
    {0x1416FB300, pes_fn_1416FB300, Nothing},  // loads a font of Fox's own writing on the picture (the script's FontSystemLoad)
    {0x14EB43E50, pes_fn_14EB43E50, Nothing},
    {0x1403290A0, pes_fn_1403290A0, SetMainGame},
    {0x143DE65C0, pes_fn_143DE65C0, SetMainGame},
    {0x1403241B0, pes_fn_1403241B0, FindBucket},
    {0x143DDC3D0, pes_fn_143DDC3D0, FindBucket},
    {0x14014B390, pes_fn_14014B390, PackedNameLength},
    {0x143D38000, pes_fn_143D38000, PackedNameLength},
    {0x140169C10, pes_fn_140169C10, TicksNow},
    {0x1403DFE10, pes_fn_1403DFE10, TakeReadyJob},
    {0x141957C80, pes_fn_141957C80, CannotDraw},
    {0x1415CFE80, pes_fn_1415CFE80, Zero},  // was the window told to close? There is none
    {0x1414A54A0, pes_fn_1414A54A0, MakeOnlyOne<0x143705070, 0x14296BB38, 0x10>},  // the achievements' manager: its methods do nothing
    {0x1449F0FD0, pes_fn_1449F0FD0, MakeOnlyOne<0x143705070, 0x14296BB38, 0x10>},
    {0x1414A1B10, pes_fn_1414A1B10, SetCommentaryLanguage},
    {0x1449EDDE0, pes_fn_1449EDDE0, SetCommentaryLanguage},
    {0x1414AFC60, pes_fn_1414AFC60, WorkAtOnce},
    {0x1413F95A0, pes_fn_1413F95A0, StillWorks},
    {0x144822980, pes_fn_144822980, StillWorks},
    {0x1419586C0, pes_fn_1419586C0, Yes},  // whether the shaders and effects are loaded; nothing here draws with them
    {0x1414815E0, pes_fn_1414815E0, StartSound},
    {0x141490B60, nullptr, ReadySheets},
    {0x1420C2E60, pes_fn_1420C2E60, Yes},      // whether the bar of a replay is the menus' window in front; without it the replay takes no buttons
    {0x1422F75B8, pes_fn_1422F75B8, Yes},      // the library's: opens the streamed waves beside a sheet. Godot reads them, and the sheet closes without them
    {0x1422F7A68, pes_fn_1422F7A68, Nothing},  // the library's: ends what its players still play from a sheet that closes. It has none
    {0x141B7D530, pes_fn_141B7D530, RoomForSheet},
    {0x141B7D7B0, pes_fn_141B7D7B0, RoomOfSheetBack},
    {0x140E8CDA0, pes_fn_140E8CDA0, This<0x1427BB380>},  // the name of a kind of menu part (NodeRectLRSwitchDef), "uirLRSwitch"
    {0x14442B3D0, pes_fn_14442B3D0, This<0x1427BB380>},
    {0x140E8CEC0, pes_fn_140E8CEC0, This<0x1427CAE30>},  // the same (NodeRectPlateHeadlineListDef), "uirPlateHeadlineList"
    {0x144451390, pes_fn_144451390, This<0x1427CAE30>},
    {0x1403CF8B0, pes_fn_1403CF8B0, PrintInto<0, 0, 0, 3>},  // sprintf_s
    {0x14040E090, pes_fn_14040E090, Zero},  // a word about this machine, for the network's report
    {0x143ED8FB0, pes_fn_143ED8FB0, Zero},
    {0x14040EBF0, pes_fn_14040EBF0, Zero},
    {0x143EDA5C0, pes_fn_143EDA5C0, Zero},
    {0x1414C52E0, pes_fn_1414C52E0, DefaultOptions},
    {0x144A50980, pes_fn_144A50980, DefaultOptions},
    {0x1414C5490, pes_fn_1414C5490, DefaultMusic},
    {0x144A51010, pes_fn_144A51010, DefaultMusic},
    {0x141B761F0, pes_fn_141B761F0, RoomFor<0x158, kAllocateTagged, 0xB0001>},
    {0x15B252A40, pes_fn_15B252A40, RoomFor<0x158, kAllocateTagged, 0xB0001>},
    {0x140C513E0, pes_fn_140C513E0, Nothing},  // a destructor
    {0x14432E1C0, pes_fn_14432E1C0, Nothing},
    {0x141850220, pes_fn_141850220, Nothing},  // a switch of the network's voice chat
    {0x15AFB7550, pes_fn_15AFB7550, Nothing},
    {0x141FA0A50, pes_fn_141FA0A50, Keep<0x1437F89B0>},  // whom the menus' flow tells that the network has gone
    {0x141FA6730, pes_fn_141FA6730, Keep<0x1437F89B0>},
    {0x14149F8D0, pes_fn_14149F8D0, MakeEmpty<0x0C>},  // which of five data packs are here
    {0x1449E1600, pes_fn_1449E1600, MakeEmpty<0x0C>},
    {0x141B379C0, pes_fn_141B379C0, StartThread},
    {0x1414EA570, pes_fn_1414EA570, SplitByNumber},
    {0x144A9CA40, pes_fn_144A9CA40, SplitByNumber},
    {0x14140C250, pes_fn_14140C250, AssignWide},
    {0x144833920, pes_fn_144833920, AssignWide},
    {0x141EC5D80, pes_fn_141EC5D80, PrintInto<0, 3, 1, 4>},
    {0x141852240, pes_fn_141852240, PrintInto<0, 3, 0, 4>},
    {0x1403D5050, pes_fn_1403D5050, PrintInto<0, 0, 0, 3, true>},
    {0x140B4D360, pes_fn_140B4D360, PrintInto<0x20, 2, 1, 3>},
    {0x140C021C0, pes_fn_140C021C0, PrintInto<0x10, 2, 1, 3>},
    {0x140C2BEE0, pes_fn_140C2BEE0, PrintInto<0x08, 2, 1, 3>},
    {0x140C85130, pes_fn_140C85130, PrintInto<0x05, 2, 1, 3>},
    {0x140D6F930, pes_fn_140D6F930, PrintInto<0x30, 2, 1, 3>},
    {0x140D83B00, pes_fn_140D83B00, PrintInto<0x40, 2, 1, 3>},
    {0x140E9FDB0, pes_fn_140E9FDB0, PrintInto<0x0C, 2, 1, 3>},
    {0x140EB0B50, pes_fn_140EB0B50, PrintInto<0x100, 2, 1, 3>},
    {0x1414AD720, pes_fn_1414AD720, PrintInto<0x0B, 2, 1, 3>},
    {0x1420A31E0, pes_fn_1420A31E0, PrintInto<0x20, 2, 0, 3>},
    {0x141EC9A10, pes_fn_141EC9A10, PrintInto<0x80, 0, 0, 2>},
    {0x142353590, pes_fn_142353590, PrintInto<0x06, 0, 0, 2>},
    {0x1423535F0, pes_fn_1423535F0, PrintInto<0x400, 0, 0, 2>},
    {0x141B37E50, pes_fn_141B37E50, GiveSignal},
    {0x141B37DA0, pes_fn_141B37DA0, AwaitSignal},
    {0x1414A8D60, pes_fn_1414A8D60, FileExists},
    {0x14149D400, pes_fn_14149D400, FilmsEnd},
    {0x140A96360, pes_fn_140A96360, FirstStartPages},
    {0x1442B0500, pes_fn_1442B0500, FirstStartPages},
    {0x14130D320, pes_fn_14130D320, Nothing},  // the start of the step that loads SYSTEM. OPEN: INF it begins the look at the disk (its steps 0 to 2, which nothing readable begins); the constructor sets 3, the loading
    {0x144791C10, pes_fn_144791C10, Nothing},
    {0x141EAEFA0, pes_fn_141EAEFA0, BrightnessOfLevel},
    {0x15B542CC0, pes_fn_15B542CC0, BrightnessOfLevel},
    {0x141EFB190, pes_fn_141EFB190, EditLoadingGoes},
    {0x15B575DD0, pes_fn_15B575DD0, EditLoadingGoes},
    {0x141F0B630, pes_fn_141F0B630, OtherLoadingGoes},
    {0x15B582E70, pes_fn_15B582E70, OtherLoadingGoes},
    {0x141EED870, pes_fn_141EED870, DeleteHeld<0x208>},
    {0x15B56DBC0, pes_fn_15B56DBC0, DeleteHeld<0x208>},
    {0x141EED800, pes_fn_141EED800, DeleteHeld<0x230>},
    {0x15B56CD70, pes_fn_15B56CD70, DeleteHeld<0x230>},
    {0x1414C1CA0, pes_fn_1414C1CA0, SetSettingFrom<0x1D>},
    {0x144A360D0, pes_fn_144A360D0, SetSettingFrom<0x1D>},
    {0x1414C1E00, pes_fn_1414C1E00, SetSettingFrom<0x14>},
    {0x144A3B670, pes_fn_144A3B670, SetSettingFrom<0x14>},
    {0x1414C10A0, pes_fn_1414C10A0, EnvironmentEnd},
    {0x144A29C50, pes_fn_144A29C50, EnvironmentEnd},
    {0x1415A3200, pes_fn_1415A3200, SoundPackageIsOpen},
    {0x141B38980, pes_fn_141B38980, MakeSemaphore},
    {0x141B389D0, pes_fn_141B389D0, TryTake},
    {0x141B38A10, pes_fn_141B38A10, GiveSemaphore},
    {0x1423D90E0, pes_fn_1423D90E0, TakeSemaphore},
    {0x14016C000, pes_fn_14016C000, TicksNow},
    {0x14012BF70, pes_fn_14012BF70, AvsGivesUp},
    {0x14013AEC0, pes_fn_14013AEC0, MakeAvsLock},
    {0x1400DBE20, pes_fn_1400DBE20, StartEmpty<0x14372D8B8, 0x18>},  // the menu films' loader; its lists grow by themselves. 0x1400DB2F7 ends it so too
    {0x143D1BDB0, pes_fn_143D1BDB0, StartEmpty<0x14372D8B8, 0x18>},
    {0x1400E67A0, pes_fn_1400E67A0, StartEmpty<0x14372D8E0, 0x20>},  // their sounds; 0x1400E6937 ends them so too
    {0x143D1E3D0, pes_fn_143D1E3D0, StartEmpty<0x14372D8E0, 0x20>},
    {0x1400E9F90, pes_fn_1400E9F90, Nothing},  // OPEN: sound as well; no variable of its own found, nor a trace in a finished start
    {0x143D23970, pes_fn_143D23970, Nothing},
    {0x14013B3D0, pes_fn_14013B3D0, IsOwnLog},
    {0x143D36980, pes_fn_143D36980, IsOwnLog},
    {0x140139170, pes_fn_140139170, Nothing},  // writes what AVS said so far into its new log
    {0x143D34860, pes_fn_143D34860, Nothing},
    {0x1401A71C0, pes_fn_1401A71C0, FirstWaiting},
    {0x143DB4730, pes_fn_143DB4730, FirstWaiting},
    {0x14016D380, pes_fn_14016D380, PosixOption},
    {0x143D4FA50, pes_fn_143D4FA50, PosixOption},
    {0x140191E40, pes_fn_140191E40, NextFileSystem},
    {0x143D57500, pes_fn_143D57500, NextFileSystem},
    {0x1401304D0, pes_fn_1401304D0, AddressOf<0x10>},  // of AVS's own record (0x1429D0D8C): its revision, "r7883"
    {0x143D2A6C0, pes_fn_143D2A6C0, AddressOf<0x10>},
    {0x1401304E0, pes_fn_1401304E0, AddressOf<0x16>},  // when it was built
    {0x143D2BF00, pes_fn_143D2BF00, AddressOf<0x16>},
    {0x1401304F0, pes_fn_1401304F0, AddressOf<0x2C>},  // for what, "WIN7"
    {0x143D2CD10, pes_fn_143D2CD10, AddressOf<0x2C>},
    {0x140153390, pes_fn_140153390, MakeHeapWatchers<0x1401532F0, 0x140153340, 35000>},  // empty the memory
    {0x143D423D0, pes_fn_143D423D0, MakeHeapWatchers<0x1401532F0, 0x140153340, 35000>},
    {0x1401534D0, pes_fn_1401534D0, MakeHeapWatchers<0x1401533E0, 0x140153470, 10000>},  // write it down
    {0x143D44230, pes_fn_143D44230, MakeHeapWatchers<0x1401533E0, 0x140153470, 10000>},
    {0x140153660, pes_fn_140153660, MakeHeapWatchers<0x140153520, 0x1401535F0, 60000>},  // look for lost memory
    {0x143D45040, pes_fn_143D45040, MakeHeapWatchers<0x140153520, 0x1401535F0, 60000>},
    {0x1415CEDB0, pes_fn_1415CEDB0, Nothing},  // the same connection: a switch, given 0
    {0x1415CF190, pes_fn_1415CF190, Nothing},  // the address of a debugger's connection, 127.0.0.1
    {0x144B4D520, pes_fn_144B4D520, Nothing},
    {0x140408D20, pes_fn_140408D20, Nothing},  // puts the picture's settings into words, for the settings window
    {0x1404058D0, pes_fn_1404058D0, Nothing},  // the step `platform`: makes the window
    {0x14040AEC0, pes_fn_14040AEC0, Nothing},  // asks Windows for the screen's modes; `status` takes an empty list
};

}  // namespace

// Functions of PES's own that only lie among the packer's code. PES_PLAIN: their instructions' addresses, from tools/dev/packed_places.py.
bool IsPlainCode(uint64_t va) {
  static const std::set<uint64_t> plain = [] {
    std::set<uint64_t> read;
    if (FILE* list = std::getenv("PES_PLAIN") ? std::fopen(std::getenv("PES_PLAIN"), "r") : nullptr) {
      for (unsigned long long at; std::fscanf(list, "%llx", &at) == 1;) read.insert(at);
      std::fclose(list);
    }
    return read;
  }();
  return plain.contains(va);
}

// Where a function's code is scrambled: it begins with a jump into the packer's part, to a place that is not PES's own plain code.
static uint64_t ScrambledAt(uint64_t va) {
  constexpr uint64_t kPackedLow = 0x143A00000;
  constexpr uint8_t kJump = 0xE9;
  if (At<uint8_t>(va) != kJump) return 0;
  const uint64_t to = va + 5 + int64_t(At<int32_t>(va + 1));
  return to >= kPackedLow && to < kPesCodeHigh && !IsPlainCode(to) ? to : 0;
}
constexpr uint64_t kFunctionsBegin = 0x10;  // every so many bytes

// The network stays out: PES sees a machine without one, and goes the way it has for that. Each network function whose code is scrambled does nothing
// and says no: not connected, not logged in, no notice, no newer squads. Who waits for one to END is listed by name, else PES would wait for ever.
static void NetworkSaysNo(PesState& s) { s.gpr[RAX] = 0; }
static void NetworkMakes(PesState& s) { s.gpr[RAX] = s.gpr[RCX]; }  // a constructor: what it made
static const std::map<uint64_t, void (*)(PesState&)>& Network() {
  static const auto network = [] {
    std::map<uint64_t, void (*)(PesState&)> all;
    constexpr struct { uint64_t low, high; } kCode[] = {{0x140CA0000, 0x140CE0000}, {0x140FD0000, 0x141230000}};  // onlinemode and onlinelogin; onlinesystem
    constexpr uint64_t kMakers[] = {0x1411CE940, 0x1411D0610, 0x1411DCBD0, 0x140FF39E0, 0x140FEF250, 0x141007280, 0x14100B720, 0x14100BBB0, 0x14100BF10, 0x141021380,
        0x1410457E0, 0x141048B00, 0x14104E2A0, 0x1410638D0, 0x141091EE0, 0x1410928E0, 0x141092A20, 0x141092AB0, 0x141092E20};
    for (const auto& code : kCode)
      for (uint64_t va = code.low; va < code.high; va += kFunctionsBegin)
        if (const uint64_t to = ScrambledAt(va)) all[va] = all[to] = std::ranges::count(kMakers, va) ? NetworkMakes : NetworkSaysNo;
    return all;
  }();
  return network;
}

// PES_BOOT_SKIP: a file of functions nobody has written yet, one address a line, which answer 0, to see what comes behind them. No start of PES's.
static const std::vector<uint64_t>& Skipped() {
  static const auto skipped = [] {
    std::vector<uint64_t> all;
    const char* path = std::getenv("PES_BOOT_SKIP");
    if (FILE* list = path && *path ? std::fopen(path, "r") : nullptr) {
      for (unsigned long long va; std::fscanf(list, "%llx%*[^\n]", &va) == 1;) {
        all.push_back(va);
        if (const uint64_t to = ScrambledAt(va)) all.push_back(to);
      }
      std::fclose(list);
    }
    return all;
  }();
  return skipped;
}

void (*PesStandIn(uint64_t va))(PesState&) {
  for (const auto& written : kWrittenAnew)
    if (written.va == va) return written.ours;
  if (const auto method = NoGraphicsMethod(va)) return method;
  if (const auto network = Network().find(va); network != Network().end()) return network->second;
  if (std::ranges::count(Skipped(), va)) return Zero;
  const auto import = g_imports.find(va);
  if (import == g_imports.end() || RuntimeModel(va)) return nullptr;
  if (import->second.model) return import->second.model;
  std::fprintf(stderr, "boot: %s answers 0\n", import->second.name.c_str());
  return import->second.model = Zero;
}

// The layer's functions call each other directly, so ours have to stand at the entry of theirs. (In a layer made for the start they are PES_REPLACE.)
static void PutIn(void (*theirs)(PesState&), void (*ours)(PesState&), uint64_t va) {
  constexpr uint8_t kJump = 0xE9;  // and 32 bits, from behind them
  const auto from = reinterpret_cast<uint64_t>(theirs);
  const int32_t way = int32_t(reinterpret_cast<uint64_t>(ours) - (from + 5));
  if (!pes_layer_kept_apart(va)) Die("a function written over may be inlined into its callers: build the layer knowing of it (build_layer.py)", va);
  if (!os::OpenCode(from, 1 + sizeof way)) Die("a function of the layer stays closed", va);
  Store(from, kJump);
  Store(from + 1, way);
}
void PutInOurs() {
  for (const auto& written : kWrittenAnew)
    if (written.theirs) PutIn(written.theirs, written.ours, written.va);  // PesStandIn answers for the others
  for (const auto& [va, ours] : Network())
    if (const auto theirs = LayerFunction(va)) PutIn(theirs, ours, va);
  for (const uint64_t va : Skipped())
    if (const auto theirs = LayerFunction(va)) PutIn(theirs, Zero, va);
}

// One frame of the game's own thread (0x141B3F840), once the game has started it: the kernel's frame, as the match program calls it, within a list of
// drawing orders begun once, for nobody draws from it.
static std::string g_peek;
static void RunGameFrame() {
  constexpr uint64_t kGame = 0x1436F0250, kThread = 0x50, kStarted = 0x58;
  constexpr uint64_t kKernel = 0x18, kFrameArguments = 0x20, kElapsed_us = 0x28, kRate = 0x30, kStep_us = 0x38, kWantedRate = 0x70;  // of the thread
  constexpr uint64_t kBeginList = 0x10, kFrameOfKernel = 0x28, kGraphOfKernel = 0x18, kGraphWorkers = 0x78;
  const uint64_t game = At<uint64_t>(kGame);
  if (!game || !At<uint8_t>(game + kStarted)) return;
  const uint64_t thread = At<uint64_t>(game + kThread), kernel = At<uint64_t>(thread + kKernel);
  static bool begun = false;
  if (!std::exchange(begun, true)) {
    const uint32_t rate = At<uint32_t>(thread + kWantedRate);
    Store(thread + kRate, rate);
    Store(thread + kStep_us, 1e6 / rate);
    const uint64_t list = At<uint64_t>(thread + kFrameArguments);
    CallPes(At<uint64_t>(At<uint64_t>(list) + kBeginList), {list});
  }
  Store(At<uint64_t>(kernel + kGraphOfKernel) + kGraphWorkers, uint32_t{0});
  CallPes(At<uint64_t>(At<uint64_t>(kernel) + kFrameOfKernel), {kernel, thread + kFrameArguments, uint64_t(At<double>(thread + kElapsed_us))});
  Store(thread + kElapsed_us, At<double>(thread + kElapsed_us) + At<double>(thread + kStep_us));
}

// Who sits at the menus: finds the page in front among PES's tasks and presses what leads to an exhibition match, through the page's own methods.
static uint64_t FirstTask(uint64_t root) {
  constexpr uint64_t kTaskManager = 0x143704E88, kRoots = 0x28;
  return At<uint64_t>(At<uint64_t>(kTaskManager) + kRoots + 8 * root);
}
static std::string_view TaskName(uint64_t task) {  // a std::string of PES's
  constexpr uint64_t kName = 0x08, kLength = 0x10, kRoom = 0x18, kShort = 0x10;
  const uint64_t name = task + kName;
  return {reinterpret_cast<const char*>(At<uint64_t>(name + kRoom) < kShort ? name : At<uint64_t>(name)), At<uint64_t>(name + kLength)};
}
template <class Visit>
static void EachTask(uint64_t first, int depth, const Visit& visit) {  // it and those beside it, which stand in a ring, each with those under it
  constexpr uint64_t kFirstChild = 0x40, kNext = 0x48;
  uint64_t task = first;
  while (task) {
    visit(task, depth), EachTask(At<uint64_t>(task + kFirstChild), depth + 1, visit);
    if ((task = At<uint64_t>(task + kNext)) == first) break;
  }
}
constexpr uint64_t kTaskRoots = 3;
static uint64_t OpenPage(std::string_view name) {  // the page of that name once it takes orders, else 0
  constexpr uint64_t kPageState = 0x78, kStateOfPage = 0x54, kPageClass = 0x141FA0F90, kReady = 10;  // as 0x141FA1640 asks
  uint64_t found = 0;
  for (uint64_t root = 0; root < kTaskRoots; ++root)
    EachTask(FirstTask(root), 0, [&](uint64_t task, int) {
      if (!found && TaskName(task) == name && At<uint64_t>(At<uint64_t>(task)) == kPageClass) found = task;
    });
  return found && At<uint32_t>(At<uint64_t>(found + kPageState) + kStateOfPage) == kReady ? found : 0;
}
static void TellTasks() {
  constexpr uint64_t root = 1;  // the menus' own; a match's tasks under the others keep no names
    EachTask(FirstTask(root), 0, [&](uint64_t task, int depth) {
      const auto name = TaskName(task);
      std::fprintf(stderr, "task %llu %*s%#llx %.*s class %#llx\n", static_cast<unsigned long long>(root), 2 * depth, "", static_cast<unsigned long long>(task), int(name.size()), name.data(),
          static_cast<unsigned long long>(At<uint64_t>(task)));
    });
}
constexpr uint64_t kMessageKind = 0x1425B76A0;  // the class of the messages between the menus' tasks
struct Message {
  uint64_t kind = kMessageKind;
  uint32_t what;
  uint8_t handled = 1;
  uint64_t from = 0;
};
constexpr uint32_t kGoOn = 0x1081001;  // "the pages before this one are done", as the guide bar's button says it
static void Tell(uint64_t page, uint32_t what) {
  constexpr uint64_t kHear = 0x110;
  static Message message;
  message = {.what = what};
  CallPes(At<uint64_t>(At<uint64_t>(page) + kHear), {page, reinterpret_cast<uint64_t>(&message)});
}
// The top menu, with "Exhibition" chosen: its handler of the OK button stores the mode and leaves by the exit of that name.
static void ChooseExhibition(uint64_t page) {
  constexpr uint64_t kDepth = 0x98, kChosen = 0x9C, kOkPressed = 0x188;
  constexpr uint32_t kExhibitionItem = 1;  // of the list at 0x1436F57A8
  Store(page + kDepth, uint32_t{0}), Store(page + kChosen, kExhibitionItem);
  CallPes(At<uint64_t>(At<uint64_t>(page) + kOkPressed), {page});
}
// The side selection as the owner plays it: the first pad on the home side, the second on the away side, Coach Mode ticked for both. (Two pads left in
// the middle would be the computer against itself, without coaches.)
static void ChooseSides(uint64_t page) {
  constexpr uint64_t kPads = 0x90, kConnected = 0x90, kSide = 0xA4, kSidesAllowed = 0xA8, kCoach = 0xB8;  // the boxes in the page; the rest in a box
  constexpr uint64_t kMoveTo = 0x140C68830, kCoachPressed = 0x1A0;
  constexpr uint32_t kSideOfPad[] = {0, 2};  // home, away; 1 is the middle
  const auto tell = [&](const char* when) {
    for (uint64_t pad = 0; pad < std::size(kSideOfPad); ++pad) {
      const uint64_t box = At<uint64_t>(page + kPads + 8 * pad);
      std::fprintf(stderr, "boot: pad %llu %s: connected %u side %u allowed %#x coach %u\n", static_cast<unsigned long long>(pad + 1), when, At<uint8_t>(box + kConnected), At<uint32_t>(box + kSide),
          At<uint32_t>(box + kSidesAllowed), At<uint8_t>(box + kCoach));
    }
  };
  tell("as the page opens");
  for (uint64_t pad = 0; pad < std::size(kSideOfPad); ++pad) {
    const uint64_t box = At<uint64_t>(page + kPads + 8 * pad);
    CallPes(kMoveTo, {box, kSideOfPad[pad], At<uint8_t>(box + kSidesAllowed)});
    if (!At<uint8_t>(box + kCoach)) CallPes(At<uint64_t>(At<uint64_t>(box) + kCoachPressed), {box});
  }
  tell("as it is left");
  Tell(page, kGoOn);
}
// The team selection: each half's team, PES_BOOT_TEAMS=HOME,AWAY by their numbers, else those it opens with; then both are decided, and the page stores
// them and goes on by itself.
static void ChooseTeams(uint64_t page) {
  constexpr uint64_t kHalves = 0xA0, kShowTeam = 0x140C9F2B0, kTeamOf = 0x140C94FF0, kDecide = 0x140C962A0;
  constexpr int kTeamShift = 14;  // a team's number in the teams' keys, above the league's
  const char* const wish = std::getenv("PES_BOOT_TEAMS");
  unsigned wanted[2] = {};
  const bool asked = wish && std::sscanf(wish, "%u,%u", &wanted[0], &wanted[1]) == 2;
  static uint32_t team;
  for (uint64_t half = 0; half < 2; ++half) {
    if (asked) CallPes(kShowTeam, {page, half, uint64_t{wanted[half]} << kTeamShift, 0});
    CallPes(kTeamOf, {At<uint64_t>(page + kHalves + 8 * half), reinterpret_cast<uint64_t>(&team)});
    std::fprintf(stderr, "boot: %s plays with team %u\n", half ? "away" : "home", team >> kTeamShift);
  }
  for (uint64_t half = 0; half < 2; ++half) CallPes(kDecide, {At<uint64_t>(page + kHalves + 8 * half), 1});
}
// The menu before the match, whose first item, where it opens, is the kick-off.
static void KickOff(uint64_t page) {
  constexpr uint64_t kOkPressed = 0x188;
  CallPes(At<uint64_t>(At<uint64_t>(page) + kOkPressed), {page});
}
// PES_BOOT_SAVE=DIR: PES at the menu before a match, mode, sides and coaches chosen by its own menus and no match loaded, as a state the match program starts from, in place of one
// taken out of the running game. The processor is noted as at the call of the frame's graph, whose caller's two arguments it finds in rbx and rdi.
static void SaveBeforeTheMatch(const char* to) {
  constexpr uint64_t kGame = 0x1436F0250, kThread = 0x50, kKernel = 0x18, kFrameArguments = 0x20, kGraphOfKernel = 0x18, kTimeOfKernel = 0x20;
  const uint64_t thread = At<uint64_t>(At<uint64_t>(kGame) + kThread), kernel = At<uint64_t>(thread + kKernel);
  g_capture.entry = kGraphRun;
  g_capture.gpr[RCX] = At<uint64_t>(kernel + kGraphOfKernel);
  g_capture.gpr[RDX] = kernel + kTimeOfKernel;
  g_capture.gpr[RBX] = kernel;
  g_capture.gpr[RDI] = thread + kFrameArguments;
  MakeNets();
  SaveState(to, false);
  std::_Exit(0);
}
static void UseMenus() {
  static const char* const save = std::getenv("PES_BOOT_SAVE");
  if (save && OpenPage("Exhibition/ExhibiMatchMenu")) return CanSaveState() ? SaveBeforeTheMatch(save) : void();
  static struct { const char* page; void (*use)(uint64_t); bool done; } ways[] = {
      {"TopMenu/TopMenuNew", ChooseExhibition}, {"Exhibition/ExhibiSideSetting", ChooseSides}, {"Exhibition/ExhibiTeamSel", ChooseTeams}, {"Exhibition/ExhibiMatchMenu", KickOff}};
  for (auto& way : ways)
    if (const uint64_t page = way.done ? 0 : OpenPage(way.page)) {
      std::fprintf(stderr, "boot: frame %d: %s is open and used\n", g_frame_number, way.page);
      way.use(page), way.done = true;
    }
}

// One round of the thread "cobra::hid::updator" (0x141B5C880), which looks for pads and reads them every 10 ms: here once a frame.
static void LookForPads() {
  constexpr uint64_t kDevices = 0x1437F0AF8, kRound = 0x141B5DB50;
  if (const uint64_t devices = At<uint64_t>(kDevices)) CallPes(kRound, {devices});
}

// The menus' way is in PES's scripts (common/script/flow). The title pages stay out: they ask Steam and play films, and there is neither here. The step
// before them goes on to the one behind them, which loads the user's SYSTEM.
static void ChangeWay() { g_files.Change("common/script/flow/PreStartup.json", "Intro/MenuPreTitle", "Intro/ProcSystemDataLoad"); }

// Whenever it changes: on which side the match has its first two pads (registry::CursorInfo), and whether each is a coach. Between two frames the game's
// reference to them is empty, and what its Copy, one word before it, holds is asked.
static void TellCoaches() {
  constexpr uint64_t kPadCopy = 0x178, kCopyData = 0x10, kPadHead = 4, kPadStride = 0x74, kPadIsCoach = 0x06;
  static uint32_t told = ~uint32_t{0};
  const uint64_t game = At<uint64_t>(kGameSlot), copy = game ? At<uint64_t>(game + kPadCopy) : 0, data = copy ? At<uint64_t>(copy + kCopyData) : 0, pads = data + kPadHead;
  if (!data) return;
  const uint32_t now = At<uint8_t>(pads) | At<uint8_t>(pads + kPadIsCoach) << 8 | At<uint8_t>(pads + kPadStride) << 16 | uint32_t{At<uint8_t>(pads + kPadStride + kPadIsCoach)} << 24;
  if (std::exchange(told, now) != now)
    std::fprintf(stderr, "boot: frame %d: in the match pad 1 is on side %u, coach %u; pad 2 on side %u, coach %u\n", g_frame_number, now & 0xFF, now >> 8 & 0xFF, now >> 16 & 0xFF, now >> 24);
}

// PES's sound library (CRI) walks two lists of its own when it lets a sound's parts go, as at a match's end. Its one-time setup 0x1422F0C40
// points a table at them; this program answers the sound itself and that setup never runs, so the walk read the table's zeros: nothing with
// PesState's lookup, a fault in a layer with plain loads. Both lists stay empty.
static void ListSoundLibrary() {
  constexpr uint64_t kTable = 0x143AAB720, kLists[] = {0x143AAB6A0, 0x143AAB6B8};
  for (size_t i = 0; i < std::size(kLists); ++i) Store(kTable + 8 * i, kLists[i]);
}

void GoOnFromOwnStart(const std::string& dir, uint64_t clock_ms) {
  g_own_start = true;
  g_now_ms = clock_ms;
  ReadImports(dir);
  PutInOurs();
  ListSoundLibrary();
}
uint64_t OwnClock_ms() { return g_own_start ? g_now_ms : 0; }

void BootPes(const std::string& dir) {
  ChangeWay();
  GoOnFromOwnStart(dir, g_now_ms);
  LetMenusRun();
  SetSoundListenerRuns(true);
  TellWhatStops();
  int ran = 0;
  for (uint64_t at = kInitializers; at < kInitializersEnd; at += 8)
    if (const uint64_t va = At<uint64_t>(at)) {
      if (std::ranges::count(kLeftOut, va)) continue;
      CallPes(va, {}), ++ran;
    }
  std::fprintf(stderr, "boot: %d initializers ran\n", ran);
  RunPiece("before the steps", 0, "", kBeforeSteps);
  for (uint64_t i = 0; i < kStepCount; ++i) {
    const uint64_t step = kSteps + i * kStepBytes;
    if (const uint64_t va = At<uint64_t>(step + kStepInit)) RunPiece("step", i, reinterpret_cast<const char*>(At<uint64_t>(step + kStepName)), va);
  }
  RunPiece("behind the steps", 0, "", kStartTasks);
  RunPiece("behind the steps", 1, "", kAddTasks);
  const char* frames = std::getenv("PES_BOOT_FRAMES");
  for (uint64_t frame = 0; frame < (frames ? std::strtoull(frames, nullptr, 10) : 0); ++frame) {
    TellWhatStops();
    ++g_frame_number;  // PES's clock (0x141B34A30)
    LookForPads();
    ReadFiles();
    const bool in_match = At<uint64_t>(kMatchOwner) && !NoMatchStands();  // or on the way into one: then what the match program does around each of its frames is due here too
    if (in_match) SetPopupFrame(g_frame_number), SetSoundFrame(g_frame_number), SetCamera(), AnswerLightPackages();
    static bool walked_in = !std::getenv("PES_BOOT_SKIP_WALK_IN");
    if (in_match && !walked_in) walked_in = SkipScene(true);  // as the program does when it is asked to skip it
    ReadCoach(g_frame_number);
    WithFades([] { CallPes(kFrame, {}), RunGameFrame(); });
    if (in_match) StepNets(g_cpu, kDrawStep_s), StepSounds(), PressContinue();
    UseMenus();
    TraceOwner();
    TellCoaches();
    if (in_match && std::getenv("PES_BOOT_SEND")) SendFrame(g_frame_number, 0);  // to Godot, or whoever reads the standard output
    static uint64_t before = ~uint64_t{0};
    if (const uint64_t now = uint64_t{At<uint32_t>(kReadyStep)} << 32 | At<uint32_t>(kBaseStep); std::exchange(before, now) != now)
      std::fprintf(stderr, "boot: frame %llu: part %u readies itself, base at %u\n", static_cast<unsigned long long>(frame), At<uint32_t>(kReadyStep), At<uint32_t>(kBaseStep));
  }
  os::EndAfter(0);
  if (std::getenv("PES_BOOT_TASKS")) TellTasks();
  if (const char* asked = std::getenv("PES_BOOT_PEEK"))  // words of memory after the last frame: ADDRESS[+OFFSET...], an offset behind the word there; hexadecimal, by commas
    for (std::istringstream list(asked); std::getline(list, g_peek, ',');) {
      std::istringstream steps(g_peek);
      steps >> std::hex;
      uint64_t at = 0, offset = 0;
      steps >> at;
      while (steps.ignore(1) && steps >> offset) at = at < 0x1000 ? 0 : At<uint64_t>(at) + offset;
      TellWords(g_peek.c_str(), at);
    }
  if (const char* path = std::getenv("PES_BOOT_VARIABLES")) {  // the program's own variables as this start leaves them, to compare with a finished one
    constexpr uint64_t kVariables = 0x14339B000, kVariableBytes = 0x72A000;
    std::ofstream(path, std::ios::binary).write(reinterpret_cast<const char*>(kVariables), kVariableBytes);
  }
}
