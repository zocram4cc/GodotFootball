// What PES's match waits for from PES's drawing, which does not run here (docs/ports/pes-port-MatchCamera.md).
#pragma once

// Answers the light packages a scene has asked for (its passage's or locker room's light_config.xml): the scene starts only when they are loaded.
void AnswerLightPackages();

struct PesState;
// --wrap of 0x14001DC20 (CMakeLists.txt): does nothing in place of drawing a layer of PES's menu movies.
void __wrap_draw_layer(PesState& s) __asm__("__wrap__Z16pes_fn_14001DC20R8PesState");
