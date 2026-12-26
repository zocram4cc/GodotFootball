// PES's unlit fox3DFW_ConstantSRGB and fox3DFW_Constant: the picture times SelfColor and SelfColorIntensity, before the exposure (unlike the _NDR
// techniques in pes_constant.gdshaderinc, which are written after it), times its alpha. PES's fog over them is not ported.
#include "res://shaders/pes_common.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : hint_default_white, filter_linear_mipmap_anisotropic;
uniform sampler2D Mask_Tex_LIN : hint_default_white, filter_linear_mipmap_anisotropic;  // fox3DFW_Constant: used as it is, not decoded
uniform bool has_Mask_Tex_LIN = false;
uniform vec4 SelfColor = vec4(1.0);
uniform vec4 SelfColorIntensity = vec4(1.0);  // x
uniform bool two_sided = false;  // the mesh's flag (pes::FmdlMesh::TWO_SIDED)
uniform vec4 UV0_Speed_U = vec4(0.0);  // the _UVScroll techniques: pictures a second
uniform vec4 UV0_Speed_V = vec4(0.0);
uniform vec4 Offset = vec4(0.0);
// pes3DFW_ConstantSRGB_UvMatrix (pes3dfw_constant_srgb_uvmat.vs): u and v are each a row (x, y, w) of (u, v, 1).
uniform vec4 UvMatrix_0 = vec4(1.0, 0.0, 0.0, 0.0);
uniform vec4 UvMatrix_1 = vec4(0.0, 1.0, 0.0, 0.0);

void vertex() {
	UV = vec2(dot(UvMatrix_0.xyw, vec3(UV, 1.0)), dot(UvMatrix_1.xyw, vec3(UV, 1.0)));
	UV += (Offset.x + TIME) * vec2(UV0_Speed_U.x, UV0_Speed_V.x);
}

void fragment() {
	if (!two_sided && !FRONT_FACING) {
		discard;
	}
	vec4 picture = has_Mask_Tex_LIN ? texture(Mask_Tex_LIN, UV) : texture(Base_Tex_SRGB, UV);
	ALBEDO = (has_Mask_Tex_LIN ? picture.rgb : srgb_to_linear(picture.rgb)) * SelfColor.rgb * SelfColorIntensity.x;
	ALPHA = picture.a * SelfColor.a;
}
