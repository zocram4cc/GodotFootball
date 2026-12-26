// fox3DDF_Blin_4MT on a mesh flagged two-sided (pes::FmdlMesh::TWO_SIDED).
shader_type spatial;
render_mode cull_disabled;
#define PES_4MT
#define PES_TWO_SIDED
#include "res://shaders/pes_blin.gdshaderinc"
