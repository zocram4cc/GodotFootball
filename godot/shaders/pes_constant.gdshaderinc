// PES's unlit "_NDR" techniques: fox3DFW_Constant[SRGB]_NDR[_Solid] and pes3DFW_Constant_Color_NDR. They write the texture into the frame after the
// exposure (fox3dfw_constant multiplies by it, cb2[23].z; the _NDR shaders do not), so white stays white by day and by
// night. Godot's frame is exposed later, by PesPostEffect: the colour is divided by that exposure here.
#include "res://shaders/pes_common.gdshaderinc"

global uniform float pes_exposure;  // 2^EV, set by PesPostEffect; 1 without it
uniform sampler2D Base_Tex_SRGB : filter_linear_mipmap_anisotropic;
uniform sampler2D Base_Tex_LIN : filter_linear_mipmap_anisotropic;  // fox3DFW_Constant_NDR: used as it is, not decoded
uniform bool has_Base_Tex_LIN = false;
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)
uniform bool self_colored = false;  // pes3DFW_Constant_Color_NDR: times SelfColor, alpha too (pes3dfw_constant_color_ndr.ps)
uniform vec4 SelfColor = vec4(1.0);

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 base = has_Base_Tex_LIN ? texture(Base_Tex_LIN, UV) : texture(Base_Tex_SRGB, UV);
	if (pes_older_cut(base.a)) {
		discard;
	}
	vec4 tint = self_colored ? SelfColor : vec4(1.0);
	ALBEDO = (has_Base_Tex_LIN ? base.rgb : srgb_to_linear(base.rgb)) * tint.rgb / pes_exposure;
#ifdef CONSTANT_BLEND
	if (base.a <= 0.0) {
		discard;
	}
	ALPHA = base.a * tint.a;
#endif
}
