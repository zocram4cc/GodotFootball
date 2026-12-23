// PES fox3DDF_Blin (arms, hands, generic), per docs/re/pes-re-shaders.md 3.6:
// base albedo unmodified, alpha test on base.a, specular anti-aliasing on the
// roughness. Engine-set skin params are ignored by this shader in PES too.
shader_type spatial;
#include "res://shaders/pes_blin.gdshaderinc"
