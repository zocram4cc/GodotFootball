#include "pes_match_camera.hpp"

#include <cstdio>

#include "pes_match_addresses.hpp"
#include "pes_match_memory.hpp"

namespace {

constexpr int kKinds = 14, kMostSteps = 10;
struct Kind { uint8_t settings, zoom, height, angle; };
// By the menu's kinds: the settings' kind (0x141FC07F0) and the steps of those that have fixed ones (0x1404D5CF0, 0x1404D5D60, 0x1404D5F40).
constexpr uint8_t kOwn = 0xFF;  // the player's step
constexpr Kind kOfMenu[kKinds] = {{6, 9, 7, 0},          {7, 5, 7, 0},          {0, 1, 7, 0},           {2, 2, 2, 0},          {9, kOwn, kOwn, kOwn},
                                  {10, 2, 2, 0},         {11, kOwn, kOwn, kOwn}, {5, kOwn, kOwn, kOwn}, {8, kOwn, kOwn, kOwn}, {3, kOwn, kOwn, kOwn},
                                  {4, kOwn, kOwn, kOwn}, {1, kOwn, kOwn, kOwn},  {12, 2, 3, 6},         {13, kOwn, kOwn, kOwn}};
constexpr uint8_t kModes[kKinds] = {1, 2, 1, 7, 8, 3, 1, 1, 4, 1, 5, 5, 6, 6};  // by the settings' kind: 0x140A74C60

// The camera's manager and its references to two records: the settings, and the one its camera is made by.
constexpr uint64_t kSettingsReference = 0x2D0, kCameraReference = 0x28, kRecordOfCopy = 0x10, kLive = 4;
constexpr uint64_t kSettingsVtable = 0x14259CAE0, kCameraRecordVtable = 0x142596AA0;
constexpr uint64_t kSettingsKind = 0, kSettingsZoom = 2, kSettingsHeight = 3, kSettingsAngle = 4;
constexpr uint64_t kCameraMode = 0x44, kCameraZoom = 0x48, kCameraHeight = 0x4C, kCameraAngle = 0x50;  // the last three from 0 to 1

std::optional<MatchCameraChoice> g_wanted;

uint64_t LiveRecord(uint64_t reference, uint64_t vtable) {
  const uint64_t copy = At<uint64_t>(reference + kReferenceRecord);
  return copy && At<uint64_t>(copy) == vtable ? At<uint64_t>(copy + kRecordOfCopy) + kLive : 0;
}

}  // namespace

std::optional<MatchCameraChoice> CameraOfMenu(int menu_kind, int zoom, int height, int angle) {
  const auto step = [](int value) { return value >= 0 && value <= kMostSteps; };
  if (menu_kind < 0 || menu_kind >= kKinds || !step(zoom) || !step(height) || !step(angle)) return std::nullopt;
  const Kind& k = kOfMenu[menu_kind];
  const auto of = [](uint8_t fixed, int own) { return fixed == kOwn ? uint8_t(own) : fixed; };
  return MatchCameraChoice{k.settings, of(k.zoom, zoom), of(k.height, height), of(k.angle, angle), kModes[k.settings]};
}

bool TakeCameraOrder(const std::string& text) {
  int kind, zoom, height, angle, end = 0;
  if (std::sscanf(text.c_str(), "camera %d %d %d %d%n", &kind, &zoom, &height, &angle, &end) != 4 || size_t(end) != text.size()) return false;
  const auto choice = CameraOfMenu(kind, zoom, height, angle);
  if (choice) g_wanted = choice;
  return choice.has_value();
}

// As 0x140447B50 does when a match is loaded, and 0x141FB8AF0 when the menu is left.
void SetCamera() {
  if (!g_wanted) return;
  const uint64_t match = At<uint64_t>(kMatchSlot), listener = match ? At<uint64_t>(match + kMatchCameraListener) : 0;
  const uint64_t manager = listener ? At<uint64_t>(listener + kListenerWorld) : 0;
  if (!manager) return;
  const uint64_t settings = LiveRecord(manager + kSettingsReference, kSettingsVtable), camera = LiveRecord(manager + kCameraReference, kCameraRecordVtable);
  if (!settings || !camera) return;
  const MatchCameraChoice& c = *g_wanted;
  Store(settings + kSettingsKind, c.kind), Store(settings + kSettingsZoom, c.zoom), Store(settings + kSettingsHeight, c.height);
  Store(settings + kSettingsAngle, c.angle);
  const float most = kMostSteps;
  Store(camera + kCameraMode, c.mode), Store(camera + kCameraZoom, 1 - c.zoom / most), Store(camera + kCameraHeight, c.height / most);
  Store(camera + kCameraAngle, c.angle / most);
}
