// fox3DFW_ConstantSRGB_NDR and its "_Solid": unlit, alpha blended, as the blend flag of nearly all their meshes says
// (pes::FmdlMesh::BLENDED; 1,007 of 1,008 "_Solid" ones). "_Solid" drops a pixel at alpha 0 and nowhere else.
// It writes depth: a robe hides the turned-out hull around it but for the rim (docs/ports/pes-port-HandsAndHair.md).
shader_type spatial;
render_mode unshaded, blend_mix, depth_draw_always, cull_disabled;
#define CONSTANT_BLEND
#include "res://shaders/pes_constant.gdshaderinc"
