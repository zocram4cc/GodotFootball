// One man's body flattened onto the ground away from one lamp: PlanarShadowNightOpaque of PesShaders_dx11.fsop. The four lamps share a picture, a quarter each.
shader_type spatial;
render_mode unshaded, cull_disabled, shadows_disabled, fog_disabled;

const uint SHADOW_LAYER = 1u << 19u;  // PesLampShadows.LAYER; only its camera sees nothing but this
const float OUTWARD_M = 0.02;
const vec3 WEAKER = vec3(1.2, 0.5, 0.25);  // the shadow's strength over the way from the body to the ground: 1 / (x + y d + z d2)
const float FADES_PER_M = 0.2;
const vec2 FACTOR_SPAN_M = vec2(160.0, 80.0);  // the ground light_factor covers
const float DEPTH_M = 10.0;  // more than any shadow's way that is seen (1 / FADES_PER_M)

global uniform vec4 pes_lamp_shadow_area;
uniform int lamp = 0;
uniform vec3 lamp_place = vec3(-60.0, 60.0, -50.0);
uniform sampler2D light_factor : filter_linear, repeat_disable;  // a channel for each lamp: its part of the light at each place

varying float way;  // metres from the body to its shadow
varying vec2 ground;

void vertex() {
	vec3 p = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz + normalize(MODEL_NORMAL_MATRIX * NORMAL) * OUTWARD_M;
	p.y = max(p.y, 0.0);
	vec3 ray = p - lamp_place;
	vec3 to_ground = ray / -ray.y * p.y;
	way = length(to_ground);
	ground = (p + to_ground).xz;
	vec2 at = (ground - pes_lamp_shadow_area.xy) / max(pes_lamp_shadow_area.zw, vec2(1e-3));
	vec2 quarter = vec2(float(lamp & 1), float(lamp >> 1)) - 0.5;
	// The strongest shadow of a lamp wins: the nearer to the ground, the nearer to the eye (Godot's depth is 1 at the eye).
	POSITION = vec4(quarter + at * 0.5, 1.0 - min(way / DEPTH_M, 1.0), 1.0);
	if (CAMERA_VISIBLE_LAYERS != SHADOW_LAYER) {
		POSITION = vec4(2.0, 2.0, 2.0, 1.0);  // any other camera
	}
}

void fragment() {
	vec2 at = (ground - pes_lamp_shadow_area.xy) / max(pes_lamp_shadow_area.zw, vec2(1e-3));
	if (max(abs(at.x), abs(at.y)) > 1.0) {
		discard;
	}
	float strength = clamp(1.0 - FADES_PER_M * way, 0.0, 1.0) / (WEAKER.x + WEAKER.y * way + WEAKER.z * way * way);
	ALBEDO = vec3(strength * textureLod(light_factor, ground / FACTOR_SPAN_M + 0.5, 0.0)[lamp]);
}
