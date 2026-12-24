#version 450
// PES's ambient obscurance (SSAO_Noise_HighQuality, SSAO_BlurX, SSAO_BlurY; docs/ports/pes-port-Lighting.md). It multiplies the whole lit picture,
// as DeferredRendering does with t13. View space here: x right, y up, z the distance forward, metres.
// RE-APPROX: PES's 2x2 filter inside the noise pass and its SSAO_TemporalAA are left out, so the noise does not move with time either.

layout(push_constant, std430) uniform Push {
	vec4 view;    // xy: view x and y at distance 1 per pixel (y falls down the picture); zw: the projection's [2][2] and [3][2]
	vec4 obscure; // radius in metres, bias, intensity, contrast (cb5[9])
	vec4 misc;    // x: pixels per metre at distance 1 (cb5[10].x); y: the blur's depth weight
} pc;

float distance_of(float depth) {  // Godot's depth is reversed: 1 near, 0 far
	return pc.view.w / (depth + pc.view.z);
}

#ifdef PASS_NOISE
layout(local_size_x = 8, local_size_y = 8) in;
layout(set = 0, binding = 0) uniform sampler2D depth_tex;
layout(set = 0, binding = 1) uniform sampler2D normal_tex;
layout(rg16f, set = 0, binding = 2) uniform writeonly image2D result;

vec3 position_at(ivec2 px, ivec2 size) {
	vec2 offset = vec2(px) + 0.5 - vec2(size) * 0.5;
	return vec3(offset * pc.view.xy, 1.0) * distance_of(texelFetch(depth_tex, px, 0).r);
}

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy), size = imageSize(result);
	if (any(greaterThanEqual(px, size))) return;
	if (texelFetch(depth_tex, px, 0).r <= 0.0) {  // the sky
		imageStore(result, px, vec4(1.0, 1e4, 0.0, 0.0));
		return;
	}
	vec3 at = position_at(px, size);
	vec3 n = normalize(texelFetch(normal_tex, px, 0).xyz * 2.0 - 1.0) * vec3(1.0, 1.0, -1.0);
	vec2 ndc = (vec2(px) + 0.5) / vec2(size) * vec2(2.0, -2.0) + vec2(-1.0, 1.0);
	float random = fract(sin(dot(ndc, vec2(17.0, 0.1))) * 1e4 * (abs(sin(ndc.y * 13.0 + ndc.x)) + 0.1));
	float away = clamp((at.z - 35.0) * 0.01, 0.0, 1.0);
	float radius = pc.obscure.x * (1.0 + 14.0 * away);
	float bias = pc.obscure.y * (1.0 + 3.0 * away);
	float intensity = pc.obscure.z * (0.6 + 0.4 * clamp((at.z - 10.0) / 15.0, 0.0, 1.0));
	float sum = 0.0;
	for (int ring = 0; ring < 3; ++ring) {  // half the radius, the radius, twice the radius
		float r = radius * 0.5 * float(1 << ring);
		float reach = max(r * pc.misc.x / at.z, 8.0);
		for (int i = 0; i < 12; ++i) {
			float angle = random * 2.0 + 3.44833374 + 8.89666653 * float(i);
			vec2 to = vec2(px) + round(vec2(cos(angle), sin(angle)) * (reach * float(2 * i + 1) / 24.0 + 0.707106769));
			if (any(lessThan(to, vec2(0.0))) || any(greaterThanEqual(to, vec2(size)))) continue;
			vec3 v = position_at(ivec2(to), size) - at;
			float d2 = dot(v, v);
			if (d2 > 0.0) sum += clamp(dot(n, v) * inversesqrt(d2) - bias, 0.0, 1.0) * max(1.0 - d2 / (r * r), 0.0);
		}
	}
	float open = pow(clamp(1.0 - intensity * sum / 12.0, 0.0, 1.0), pc.obscure.w);
	imageStore(result, px, vec4(max(open, 0.3), at.z, 0.0, 0.0));
}
#endif

#if defined(PASS_BLUR_X) || defined(PASS_BLUR_Y)
layout(local_size_x = 8, local_size_y = 8) in;
layout(rg16f, set = 0, binding = 0) uniform readonly image2D source;
layout(rg16f, set = 0, binding = 1) uniform writeonly image2D result;
#ifdef PASS_BLUR_X
const ivec2 ALONG = ivec2(1, 0);
#else
const ivec2 ALONG = ivec2(0, 1);
#endif
const float WEIGHT[5] = float[](0.153170004, 0.444893003, 0.422649026, 0.392902017, 0.362969995);

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy), size = imageSize(result);
	if (any(greaterThanEqual(px, size))) return;
	vec2 here = imageLoad(source, px).xy;
	float edge = max(clamp(1.0 - here.y / 150.0, 0.0, 1.0), 0.5) * pc.misc.y;
	float sum = here.x * WEIGHT[0], weights = WEIGHT[0];
	for (int i = -4; i <= 4; ++i) {
		if (i == 0) continue;
		vec2 there = imageLoad(source, clamp(px + ALONG * i, ivec2(0), size - 1)).xy;
		float w = WEIGHT[abs(i)] * clamp(1.0 - edge * abs(there.y - here.y), 0.0, 1.0);
		sum += there.x * w;
		weights += w;
	}
	imageStore(result, px, vec4(sum / (weights + 1e-4), here.y, 0.0, 0.0));
}
#endif

#ifdef PASS_APPLY
layout(local_size_x = 8, local_size_y = 8) in;
layout(rg16f, set = 0, binding = 0) uniform readonly image2D open;
layout(rgba16f, set = 0, binding = 1) uniform image2D color;

void main() {
	ivec2 px = ivec2(gl_GlobalInvocationID.xy);
	if (any(greaterThanEqual(px, imageSize(color)))) return;
	vec4 lit = imageLoad(color, px);
	imageStore(color, px, vec4(lit.rgb * imageLoad(open, px).x, lit.a));
}
#endif
