// fox3DDF_GGX on a two-sided cut-out that stands before the people who sit behind it (pes::FmdlMesh::BehindCrowd): in its place on the
// picture, half a metre further off in depth.
shader_type spatial;
render_mode cull_disabled;
#define PES_ID1
#define PES_TWO_SIDED
#define PES_BEHIND_CROWD
#include "res://shaders/pes_blin.gdshaderinc"
