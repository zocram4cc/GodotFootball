// PES pes3ddf_turf3d_2020: the blades of the 3D grass, VS 210 and PS 84 instructions of the install's DXBC, in order.
// PES does the material in the vertex shader; so does this. Tiles and the on/off rule: src/pes/turf.hpp.
// The runtime mask (t1) and PES's planar shadow (t5) are targets PES draws itself: the mask counts as empty, Godot's
// shadows replace the other. Every texture is read raw and the finished colour decoded, as in pes_pitch.gdshader.
shader_type spatial;
render_mode cull_disabled, world_vertex_coords;
#include "res://shaders/pes_common.gdshaderinc"

uniform sampler2D Base_Tex_SRGB : filter_linear, repeat_disable;                     // t0 pitch_alp
uniform sampler2D NormalMap_Tex_NRM : filter_linear_mipmap, repeat_enable;           // t6 turf_nrm
uniform sampler2D Base_Tex_2_SRGB : filter_linear_mipmap, repeat_enable;             // t4 turf_bsm
uniform sampler2D SlopeTable_Tex_LIN : filter_linear_mipmap, repeat_disable;         // t3 grass_slopetable
uniform sampler2D Grain_Tex_LIN : filter_linear, repeat_disable;                     // t2 pitch_grain
uniform sampler2D Grass_DiffuseMap_Tex_SRGB : filter_linear_mipmap, repeat_enable;   // t7 grassfin
uniform sampler2D paint : hint_default_transparent, filter_linear_mipmap, repeat_disable;  // the pitch_scratch decal's colour
uniform vec4 paint_uv;     // ground to its UV: u = x * .x + .y, v = z * .z + .w
uniform vec2 focus;       // cb4[2].yx, the disc's centre, x and z
uniform vec3 ball_from;   // cb4[3]
uniform vec3 ball_to;     // cb4[4]

const vec2 TURF_SPAN_M = vec2(139.82, 78.91);  // cb4[1]
const vec2 TILING = vec2(32.0, 24.0);
const float BLADE_M = 0.06;                    // how far a blade can sink
const vec3 DRIED = vec3(0.145098045, 0.321568638, 0.0352941193);
const vec3 BROWN = vec3(0.270588249, 0.301960796, 0.227450982);
const vec3 REPAIR = vec3(0.312435001, 0.40170899, 0.0);
const vec3 UP = vec3(0.0, 1.0, 0.0);
const vec4 V7_Z_POLY = vec4(-6.92820475e-02, 4.87729087e-02, -4.52929502e-03, 1.09006702e-04);
const vec4 V7_W_POLY = vec4(3.92868012e-01, 1.66708007e-02, 1.17833703e-03, -2.07818593e-04);
const vec3 ID3_TINT = vec3(0.9, 1.0, 0.8);     // as pes_pitch.gdshader
const float ID3_F0 = 0.04;

varying vec4 colour;      // o3: albedo, w = how plain the turf is
varying vec4 surface;     // o1.w translucency, o5.y roughness, o5.x specular scale, o2.w
varying float height;     // o2.y

vec3 srgb_to_linear(vec3 c) {
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

void vertex() {
	vec3 p = VERTEX;
	vec3 cam = (INV_VIEW_MATRIX * vec4(0.0, 0.0, 0.0, 1.0)).xyz;
	// The ball pushes the blades away from its path: 0.0125440005 m2 is its radius, 0.112 m, squared.
	vec3 path = ball_from - ball_to, a = p - ball_from, b = p - ball_to;
	float push = max(dot(path, path) * 0.3 + 0.0125440005 - 0.5 * (dot(a, a) + dot(b, b)), 0.0) * (p.y + 10.0) * 16.0;
	vec2 bend = (p.xz - 0.5 * (ball_from + ball_to).xz) * push;
	// The blades sink into the ground towards the disc's edge, off the pitch and where the turf is worn.
	vec2 r = (p.xz - focus) / 12.0;
	float d2 = dot(r, r);
	vec2 muv = p.xz / TURF_SPAN_M + 0.5;
	vec4 pitch = textureLod(Base_Tex_SRGB, muv, 0.0);
	float worn = pitch.y;
	float bare = max(1.0 - pitch.z, worn);
	float sink = max(BLADE_M * d2, BLADE_M * bare);
	vec3 pos = p + vec3(bend.x, -sink, bend.y);
	pos.y = clamp(min(0.99 * BLADE_M, pos.y) + BLADE_M, 0.0, 1.0) - BLADE_M;

	vec4 grain = textureLod(Grain_Tex_LIN, muv, 0.0);
	vec3 flat_to = vec3(pos.x, 0.0, pos.z) - cam;
	float dy = flat_to.y / length(flat_to);
	float w = -(VIEW_MATRIX * vec4(pos, 1.0)).z;
	float lod = -1.7 * dy - log2(max(-dy * abs(PROJECTION_MATRIX[1][1]) * 12.0, 1e-6) / max(w, 6.25e-02));
	vec4 turf = textureLod(Base_Tex_2_SRGB, muv * TILING, lod);
	vec4 turfN = textureLod(NormalMap_Tex_NRM, muv * TILING, lod);
	vec3 base = turf.rgb;
	float lin = pow(turf.a, 0.454545468);
	vec3 srm = min(lin * vec3(1.0, 0.239, 0.196078) + vec3(0.0, 0.761, 0.196), vec3(1.0));
	float plain0 = 1.5 * pitch.w * (1.0 - worn);

	// Colour: dried, then brown where worn; plain again from above and towards the edge; then repair and wither.
	float dried = clamp(1.0 - max((0.04 - worn) * 25.0, (worn - 0.04) * 10.0), 0.0, 1.0);
	vec3 col = mix(base, DRIED, dried);
	col = mix(col, BROWN, clamp((worn - 0.21) * 2.70270276, 0.0, 1.0));
	float above = 2.0 * clamp((cam.y - p.y) * 0.8 - 0.5, 0.0, 1.0) * bare;
	float plain = clamp(min(2.0 * d2, 1.0) + above, 0.0, 1.0);
	col = mix(col, base, plain);
	col = mix(col, REPAIR, grain.a);
	col = mix(col, clamp(base * vec3(0.78, 0.78, 0.961) + vec3(0.098, 0.071, 0.039), 0.0, 1.0), worn);

	// The mowing: the grain normal against the view looks up the slope table, as on the ground.
	vec3 ng = normalize(grain.xzy * 2.0 - 1.0);
	vec3 t1 = normalize(ng.y * ng - UP);
	vec3 V = normalize(cam - p);
	vec3 slope = textureLod(SlopeTable_Tex_LIN, 0.5 + 0.5 * vec2(dot(V, ng), dot(V, t1)), lod).rgb;
	float vlog = log2(max(pitch.x * lin, 1e-30));
	vec2 e = exp2(vlog * vec2(0.1, 1.5));
	float match = 1.0 - 0.85 * (1.0 - (V.y * (e.y - e.x) + e.x));
	vec3 c = 1.0 - (1.0 - base) * (1.0 - slope.g * match);
	vec3 lit = c * col;
	colour = vec4(clamp(clamp(2.0 * plain0, 0.0, 1.0) * (0.2 * plain + 0.6 - lit) + lit, 0.0, 1.0), plain);
	// APPROX: PES's blades show the paint of the decal they stand on (celebration frame, stadium 29); how it does so is
	// not decoded. The decal's own blend, on the encoded colour as in GB0.
	vec4 mark = textureLod(paint, vec2(p.x, p.z) * paint_uv.xz + paint_uv.yw, 0.0);
	colour.rgb = mix(colour.rgb, mark.rgb, mark.a);

	// The normal is the turf's, not the blade's.
	vec2 nxy = vec2(turfN.r * turfN.a, turfN.g) * 2.0 - 1.0;
	NORMAL = normalize(vec3(nxy.x, sqrt(max(1.0 - dot(nxy, nxy), 0.0) + 1e-4), nxy.y));

	float h = max(lod, 0.0);
	vec4 hp = vec4(1.0, h, h * h, h * h * h);
	surface = vec4(srm.z,
	               srm.y + clamp(dot(V7_W_POLY, hp) + 0.5, 0.0, 1.0) - 0.5,
	               slope.r * match * (srm.x + clamp(dot(V7_Z_POLY, hp) + 0.5, 0.0, 1.0) - 0.5),
	               plain0);
	height = pos.y;
	VERTEX = pos;
}

void fragment() {
	// Godot turns the normal of a back face round; PES's PS does not, and the normal is the turf's, not the blade's.
	NORMAL = FRONT_FACING ? NORMAL : -NORMAL;
	vec4 fin = texture(Grass_DiffuseMap_Tex_SRGB, UV);
	if (height < 0.0 || fin.a < 0.3) {
		discard;
	}
	// The blade's foot is darker, less so towards the edge and when the blade is small on screen.
	float foot = mix(2.0 * fin.g, 1.0, colour.w);
	vec2 dx = dFdxCoarse(UV * 128.0), dy = dFdyCoarse(UV * 128.0);
	float near = clamp(1.2 - 0.2 * log2(max(dot(dx, dx), dot(dy, dy))), 0.0, 1.0) * clamp(1.0 - 0.6 * surface.w, 0.0, 1.0);
	ALBEDO = srgb_to_linear(clamp(colour.rgb * (foot < 1.0 ? mix(1.0, foot, near) : foot), 0.0, 1.0));
	ROUGHNESS = mix(fin.b * surface.y, surface.y, colour.w);
	float spec = mix(fin.r + surface.z, surface.z, colour.w);
	SPECULAR = pes_specular(spec);
	METALLIC = 0.0;
	BACKLIGHT = vec3(surface.x, spec, 0.0);  // for light(), as pes_pitch.gdshader
}

// ponytail: shading model 3 copied from pes_pitch.gdshader; share an include once that file may change.
void light() {
	float NdotL = dot(NORMAL, LIGHT);
	float sNdotL = clamp(NdotL, 0.0, 1.0);
	float NdotV = clamp(dot(NORMAL, VIEW), 0.0, 1.0);
	vec3 H = normalize(LIGHT + VIEW);
	float NdotH = clamp(dot(NORMAL, H), 0.0, 1.0);
	float T = BACKLIGHT.r;
	DIFFUSE_LIGHT = max(clamp(NdotL + T * (1.0 - NdotL * NdotL), 0.0, 1.0), T) * LIGHT_COLOR * ATTENUATION;
	float r = max(ROUGHNESS, 0.02);
	float a = r * r;
	float a2 = a * a;
	float D = a2 / pow(NdotH * NdotH * (a2 - 1.0) + 1.0, 2.0);
	float k = a * 0.5;
	float vis = 1.0 / ((sNdotL * (1.0 - k) + k) * (NdotV * (1.0 - k) + k));
	float F = ID3_F0 + (1.0 - ID3_F0) * pow(1.0 - clamp(dot(H, LIGHT), 0.0, 1.0), 5.0);
	SPECULAR_LIGHT = min(LIGHT_COLOR * F * D * vis * sNdotL * 0.25 * BACKLIGHT.g * ID3_TINT * ATTENUATION, vec3(1e4));
}
