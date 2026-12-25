// fox3DDF_Blin's techniques that read the second texture space (layers, _NrmUV, _SubTrm, _UVScroll), on a mesh flagged two-sided.
shader_type spatial;
render_mode cull_disabled;
#define PES_TWO_SIDED
#define PES_LAYERED
#include "res://shaders/pes_blin.gdshaderinc"
