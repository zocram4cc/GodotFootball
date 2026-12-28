// Shared PES character-shading helpers (docs/re/pes-re-shaders.md).

// Normal maps: x = R·A·2−1, y = G·2−1, z reconstructed (BC5 and DXT5nm alike).
vec3 pes_normal(vec4 t) {
	vec2 xy = vec2(t.r * t.a, t.g) * 2.0 - 1.0;
	return vec3(xy, sqrt(max(0.0, 1.0 - dot(xy, xy))));
}

// Roughness remap of skin, face, arms, hair and eye (5th-order polynomial).
float pes_f(float r) {
	return 0.15 + 0.85 * (15.0 * r + 15.0 * r * r + 10.0 * r * r * r + 5.0 * r * r * r * r + 2.0 * r * r * r * r * r) / 47.0;
}

// PES specular is SRM.r scaled by a preset F0. Godot's dielectric F0 is
// 0.16·specular²; at Godot's default F0 (0.04) that gives sqrt(SRM.r)/2.
// ponytail: preset F0 from material_params.fmtt not applied yet.
float pes_specular(float srm_r) {
	return sqrt(max(srm_r, 0.0)) * 0.5;
}

// The same for grass whose metal is not 0 (paint on the pitch): F0 = 0.04 + 0.96 metal, as PES's light has it.
float pes_specular_metal(float srm_r, float metal) {
	return sqrt(max(srm_r, 0.0) * (0.04 + 0.96 * metal) / 0.16);
}

vec3 srgb_to_linear(vec3 c) {
	return mix(c / 12.92, pow((c + 0.055) / 1.055, vec3(2.4)), step(0.04045, c));
}

// Match atmosphere (docs/re/pes-re-lighting.md Part B §1-2), in km (Rg 6360, Rt 6420): the
// transmittance to space the sun disk shows, the optical depth of the exponential density in 8
// march steps from the camera at 10 m altitude (r0 = 6360.00977 in §3).
float pes_density(float h, float y) {
	return exp(-max(y, 0.0) / h);
}

float pes_ray_length(float mu) {
	float r = 6360.00977;
	float b = r * mu;
	float det = b * b - (r * r - 6420.0 * 6420.0);
	return -b + sqrt(max(det, 0.0)); // km to the top of the atmosphere
}

float pes_optical_depth(float mu, float h) {
	float len = pes_ray_length(mu);
	float od = 0.0;
	for (int i = 0; i < 8; i++) {
		float s = (float(i) + 0.5) / 8.0 * len;
		float y = sqrt(max(6360.00977 * 6360.00977 + s * s + 2.0 * 6360.00977 * mu * s, 0.0)) - 6360.0;
		od += pes_density(h, y) * (len / 8.0);
	}
	return od;
}

vec3 pes_transmittance(float mu, vec3 beta_r, float h_r, vec3 beta_m_ext, float h_m) {
	return exp(-(beta_r * pes_optical_depth(mu, h_r) + beta_m_ext * pes_optical_depth(mu, h_m)));
}

// What a lit surface's alpha is tested against: PES has no fixed threshold but a tile of 8 x 8 pixels of the screen (g_tex_mesh, t15; discard where
// alpha < mesh.w * cb0[0].w), so a half transparent surface is a checkerboard and an edge frays instead of ending in a line.
// Read out of two captured frames: the factor is 1 where a mesh is tested, and the tile a Bayer pattern of 1 to 127 in 255, so that whatever is half
// covered or more is solid. A mesh with the flag for it has a tile of 64 throughout (docs/ports/pes-port-HandsAndHair.md 5).
const float PES_MESH_REACH = 127.0 / 255.0;
const float PES_FIXED_TEST = 64.0 / 255.0;
// An older material's own alpha reference (PES 14 to 17, the .mtl's `alpharef`): it draws where alpha is above it, in
// place of PES 2021's test. Below 0: not such a material. INF: the older program's comparison is not read; most of its
// materials test against 0, which only "above" makes a test. The hair shaders do not ask: the older hair materials' 254
// marks the solid pass of a hair drawn in two, as PES 2021's own hair shader draws it, and cutting at it thins the head.
uniform float older_alpha_ref = -1.0;
bool pes_older_cut(float alpha) {
	return older_alpha_ref >= 0.0 && alpha <= older_alpha_ref;
}
float pes_mesh(vec2 pixel) {
	uvec2 at = uvec2(pixel) & uvec2(7u);
	uint across = at.x ^ at.y, rank = 0u;
	for (uint bit = 0u; bit < 3u; ++bit) {
		rank |= (((across >> bit) & 1u) << (5u - 2u * bit)) | (((at.y >> bit) & 1u) << (4u - 2u * bit));
	}
	return float(2u * rank + 1u) / 255.0;
}
