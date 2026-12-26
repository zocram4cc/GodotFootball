// The glow of pes_glow_blend.gdshader on a man's own parts. It writes depth, as fox3DFW_ConstantSRGB_NDR does there (pes_constant_blend.gdshader):
// some packs make a whole figure of it, and its limbs hide each other. INF: PES's depth state for this technique itself is not read.
shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_always, cull_disabled, shadows_disabled;
#include "res://shaders/pes_glow.gdshaderinc"
