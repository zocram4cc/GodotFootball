// fox3DFW_ConstantSRGB_NDR (no "_Solid"): unlit, alpha blended, as the
// blend flag of nearly all its meshes says (pes::FmdlMesh::BLENDED).
shader_type spatial;
render_mode unshaded, blend_mix, cull_disabled;
#define CONSTANT_BLEND
#include "res://shaders/pes_constant.gdshaderinc"
