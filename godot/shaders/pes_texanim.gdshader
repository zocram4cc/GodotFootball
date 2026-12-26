// PES fox3DDF_GGX_TexAnim_NC (fox3ddf_ggx_texanim VS): cloth whose motion is baked into two textures, one row a frame
// and one column a joint. The corner flag's cloth. The shader has no wind input: the motion is the file's.
// The pixels draw as Blin, as every GGX technique here does until its own is mapped (pes_model.cpp).
shader_type spatial;
#define PES_ID1  // fox3DDF_GGX_TexAnim: fox3ddf_ggx_texanim_nc.ps writes the metalness map to GB2.z and the roughness as it is
#include "res://shaders/pes_blin.gdshaderinc"

uniform sampler2D Position_Tex_LIN : filter_linear, repeat_enable;   // t0; its last column holds the joints at rest
uniform sampler2D Rotation_Tex_LIN : filter_nearest, repeat_enable;  // t1
uniform vec4 PositionBase;
uniform vec4 PositionScale;
uniform vec4 AnimeFPS;
uniform vec4 AnimeDuration;  // frames
uniform vec4 AnimeOffset;    // frames

// The texel is half the turn's vector: a quaternion's xyz over its sine.
mat3 joint_turn(int joint, int frame) {
	vec3 v = texelFetch(Rotation_Tex_LIN, ivec2(joint, frame), 0).xyz * TAU - PI;
	float a = length(v);
	vec3 q = a > 0.0 ? v * sin(a) / a : v;
	float w = cos(a);
	return mat3(vec3(1.0 - 2.0 * (q.y * q.y + q.z * q.z), 2.0 * (q.x * q.y + q.z * w), 2.0 * (q.x * q.z - q.y * w)),
	            vec3(2.0 * (q.x * q.y - q.z * w), 1.0 - 2.0 * (q.x * q.x + q.z * q.z), 2.0 * (q.y * q.z + q.x * w)),
	            vec3(2.0 * (q.x * q.z + q.y * w), 2.0 * (q.y * q.z - q.x * w), 1.0 - 2.0 * (q.x * q.x + q.y * q.y)));
}

void vertex() {
	int joint = int(UV2.x + 0.5);  // BLENDINDICES.x
	float t = mod(TIME * AnimeFPS.x + AnimeOffset.x, AnimeDuration.x);
	int f0 = int(t), f1 = int(mod(t + 1.0, AnimeDuration.x));
	mat3 m0 = joint_turn(joint, f0), m1 = joint_turn(joint, f1);
	mat3 turn = m0 + (m1 - m0) * fract(t);
	ivec2 size = textureSize(Position_Tex_LIN, 0);
	vec3 rest = texelFetch(Position_Tex_LIN, ivec2(size.x - 1 - joint / size.y, joint % size.y), 0).xyz;
	vec3 now = textureLod(Position_Tex_LIN, vec2((float(joint) + 0.5) / float(size.x), (t + 0.5) / float(size.y)), 0.0).xyz;
	VERTEX = turn * (VERTEX - (rest * PositionScale.xyz + PositionBase.xyz)) + now * PositionScale.xyz + PositionBase.xyz;
	NORMAL = normalize(turn * NORMAL);
	TANGENT = normalize(turn * TANGENT);
	BINORMAL = normalize(turn * BINORMAL);
}
