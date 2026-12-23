// PES's hair, the thin part of its strands, blended over the solid one: pes_hair.gdshaderinc.
shader_type spatial;
render_mode cull_disabled, depth_draw_never, shadows_disabled;
#define HAIR_BLEND
#include "res://shaders/pes_hair.gdshaderinc"
