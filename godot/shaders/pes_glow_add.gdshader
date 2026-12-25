// The meshes whose alpha flags ask for blend mode 1 (pes::FmdlMesh::BlendMode): the glow of lamps, signs and windows is added.
shader_type spatial;
render_mode unshaded, blend_add, depth_draw_never, cull_disabled, shadows_disabled;
#include "res://shaders/pes_glow.gdshaderinc"
