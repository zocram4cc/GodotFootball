// The data block of PES 2021's SYSTEM save is the head of the record PES keeps of everything the player set, as it stands in memory
// (registered by the database object, *(0x1414B6A60() + 0x50)): 0x50 bytes of the save's own, then the record's first 0x35960 bytes.
// Every place below is a place in that record; docs/re/pes-re-system-save.md has the code of PES that reads each one.
#include "pes/saves/pes_system.hpp"

#include <cstring>

#include "pes/editsave.hpp"

namespace pes::saves {
namespace {

constexpr size_t kOwnHeader = 0x50, kRecordBytes = 0x35960;
constexpr uint32_t kRecordVersion = 10100;  // the word at +0x0C of the block's header; every save of PES 2021 seen has it

// The camera: 14 bytes for each way of playing, an exhibition match's the seventh (0x1404D5790). Byte 0 is the menu's kind, then
// zoom, height and angle three times: for Custom and the other cameras of its kind, for Dynamic Wide Custom, for Stadium (Custom)
// (0x1404D5CF0, 0x1404D5D60, 0x1404D5F40).
constexpr size_t kCamera = 0x13040 + 6 * 14;
constexpr size_t kCustomSteps = 2, kDynamicWideSteps = 5, kStadiumSteps = 8;
// The menu's kinds in the order of its list (0x1425B2B18), which system.conf's words follow; without Player (10), which we lack.
constexpr uint8_t kKindsInOrder[] = {12, 13, 7, 5, 6, 0, 1, 2, 3, 11, 8, 9, 4};
constexpr uint8_t kStadiumKind = 12, kStadiumCustomKind = 13, kDynamicWideKind = 5, kDynamicWideCustomKind = 6;

// The match screen's settings (the page 0x140B1EDA0 writes them, 0x140B1EAE0): radar 0 on, 1 see-through, 2 off; the others 0 on, 1 off.
constexpr size_t kRadar = 0x1300C, kPlates = 0x13010, kNames = 0x13012, kScore = 0x13014;
constexpr uint8_t kRadarOff = 2, kOff = 1;
// The seven volumes, 0 to 15, in the order of PES's OptVol_ categories (0x1434FAAE0), loaded by 0x142184B10.
constexpr size_t kVolumes = 0x1301A;
constexpr std::string_view kVolumeKeys[] = {"menu-sounds", "music", "commentary", "crowd", "announcer", "stadium-music", "pitch-sounds"};
// The exhibition match's settings, which 0x140AA7E20 hands to the match's own setters.
constexpr size_t kMatch = 0x130A4;
constexpr std::string_view kMatchKeys[] = {"level", "minutes", "injuries", "home-condition", "away-condition",
                                           "extra-time", "shoot-out", "substitutions", "extra-substitutions"};
// The stadiums last chosen with their settings, ten of {u16 number, night, weather, ?, season, grass, pitch}, and the balls, ten u16;
// 0x140AA7E20 takes the first of each that the match allows. From 0xFFFD on a number is none of a stadium or ball.
constexpr size_t kStadiums = 0x13100, kStadiumStride = 8, kStadiumCount = 10, kBalls = 0x13158;
constexpr uint16_t kEmptyStadium = 0xFFFF, kFirstNoNumber = 0xFFFD;

uint16_t Word(const uint8_t* at) { return uint16_t(at[0] | at[1] << 8); }
uint32_t Dword(const uint8_t* at) { return uint32_t(Word(at)) | uint32_t(Word(at + 2)) << 16; }

// The record inside the block; nothing when this is not a PES 2021 SYSTEM save of the layout read below.
std::optional<std::vector<uint8_t>> Record(std::span<const uint8_t> save, std::string* why) {
  std::string ignored;  // the container's own words name the EDIT save
  std::optional<EditContainer> container = DecryptEditContainer(save, &ignored);
  if (!container) {
    *why = "it is not a PES 2021 SYSTEM save, or it is cut off";
    return std::nullopt;
  }
  if (container->version != 21) {
    *why = "it is of PES " + std::to_string(2000 + container->version) + ", and only PES 2021's is read";
    return std::nullopt;
  }
  std::vector<uint8_t>& block = container->blocks[2];
  if (block.size() != kOwnHeader + kRecordBytes || Dword(&block[4]) != kOwnHeader || Dword(&block[8]) != kRecordBytes ||
      Dword(&block[12]) != kRecordVersion) {
    *why = "its settings are laid out in a way this game does not know";
    return std::nullopt;
  }
  block.erase(block.begin(), block.begin() + kOwnHeader);
  return std::move(block);
}

}  // namespace

std::optional<SystemFile> NewFromPesSystem(std::span<const uint8_t> save, std::string_view from, std::string* why) {
  const std::optional<std::vector<uint8_t>> record = Record(save, why);
  if (!record) return std::nullopt;
  const uint8_t* r = record->data();
  SystemFile file = SystemFile::New("The game started this file with your PES 2021 settings, from " + std::string(from));
  // A value the setting does not take, as PES's "random", leaves the setting as a new file has it.
  const auto put = [&](std::string_view key, unsigned value) { file.Set(key, std::to_string(value)); };

  const uint8_t* camera = r + kCamera;
  const uint8_t kind = camera[0];
  for (size_t i = 0; i < std::size(kKindsInOrder); ++i)
    if (kKindsInOrder[i] == kind) put("camera", unsigned(i));
  // A camera with fixed values has none of its own: Dynamic Wide and Stadium take their custom camera's, the rest Custom's.
  const size_t steps = kind == kDynamicWideKind || kind == kDynamicWideCustomKind ? kDynamicWideSteps
                       : kind == kStadiumKind || kind == kStadiumCustomKind       ? kStadiumSteps
                                                                                  : kCustomSteps;
  put("camera-zoom", camera[steps]);
  put("camera-height", camera[steps + 1]);
  put("camera-angle", camera[steps + 2]);

  put("radar", r[kRadar] != kRadarOff);
  put("plates", r[kPlates] != kOff);
  put("names", r[kNames] != kOff);
  put("score", r[kScore] != kOff);
  for (size_t i = 0; i < std::size(kVolumeKeys); ++i) put(kVolumeKeys[i], r[kVolumes + i]);

  for (size_t i = 0; i < std::size(kMatchKeys); ++i) {
    const uint8_t value = r[kMatch + i];
    const std::string_view key = kMatchKeys[i];
    const bool flag = key == "injuries" || key == "extra-time" || key == "shoot-out";  // PES: on when 1 (0x140AA7F7E)
    put(key, flag ? value == 1 : value);
  }

  for (size_t i = 0; i < kStadiumCount; ++i) {
    const uint8_t* stadium = r + kStadiums + i * kStadiumStride;
    if (Word(stadium) == kEmptyStadium) continue;
    if (Word(stadium) < kFirstNoNumber) put("stadium", Word(stadium));
    put("night", stadium[2]);
    put("weather", stadium[3]);
    put("season", stadium[5]);
    put("grass", stadium[6]);
    put("pitch", stadium[7]);
    break;
  }
  if (Word(r + kBalls) < kFirstNoNumber) put("ball", Word(r + kBalls));
  return file;
}

}  // namespace pes::saves
