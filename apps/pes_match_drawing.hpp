// What PES's match waits for from PES's drawing, which does not run here (docs/ports/pes-port-MatchCamera.md).
#pragma once

// Answers the light packages a scene has asked for (its passage's or locker room's light_config.xml): the scene starts only when they are loaded.
void AnswerLightPackages();
