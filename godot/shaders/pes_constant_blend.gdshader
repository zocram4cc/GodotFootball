// fox3DFW_ConstantSRGB_NDR (no "_Solid"): unlit, alpha blended, as the
// blend flag of nearly all its meshes says (pes::FmdlMesh::BLENDED).
// It writes depth: a robe hides the turned-out hull around it but for the rim (docs/ports/pes-port-HandsAndHair.md).
shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_always, cull_disabled;
#define CONSTANT_BLEND
#include "res://shaders/pes_constant.gdshaderinc"
