// The camera of a running match as PES's menu sets it ("Camera Type" and its three steps).
#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "pes/match_frame.hpp"

// What match::registry::CameraSettings holds of it and what the camera is made by.
struct MatchCameraChoice {
  uint8_t kind = 0, zoom = 0, height = 0, angle = 0;  // kind: the settings' own number, not the menu's; steps of 0 to 10
  uint8_t mode = 0;                                   // which of PES's cameras: 0x14087AB70 makes a new one when it changes
  bool operator==(const MatchCameraChoice&) const = default;
};

// menu_kind: 0 to 13, as PES's list of names has them (0x140EA0820). The steps count for the three kinds the player sets himself.
std::optional<MatchCameraChoice> CameraOfMenu(int menu_kind, int zoom, int height, int angle);

// The order "camera KIND ZOOM HEIGHT ANGLE"; false: it is none. It counts for the match that runs and for those after it.
bool TakeCameraOrder(const std::string& text);
// Between two frames.
void SetCamera();

// The parts of the stadium PES asked for with its last camera.
const pes::MatchStands& Stands();
bool SceneExposure();  // which of the rig's two exposures PES asks its renderer for
const pes::MatchScreens& Screens();  // what PES has told the stadium's screens
