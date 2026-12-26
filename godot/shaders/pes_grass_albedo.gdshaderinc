// The albedo pes3ddf_pitch_2020 writes (asm 97-112), as its G-buffer holds it: encoded. The pitch draws it, and the paint
// on the pitch mixes with it (pes_pitch_paint.gdshader).

// `base` the turf's colour, `pitch` pitch_alp, `repair_at` the grain's alpha, `spend` 1 - slope green x match;
// `withers` WithersParameter0..2 and `withered` 3..5; the mask's r, g and 1 - 0.1 b (none in st002: 0, 0, 1).
vec3 pes_grass_albedo(vec3 base, vec4 pitch, float repair_at, float spend, vec3 repair, vec3 withers, vec3 withered,
		float mask_r, float mask_g, float m2) {
	vec3 c = vec3(1.0) - (vec3(1.0) - base) * spend;                     // asm 97-98
	vec3 repaired = base + repair_at * (repair - base);                  // asm 99-100
	vec3 curve = clamp(base * withers + withered, 0.0, 1.0);             // asm 101-102
	float ao = max(pitch.a, mask_r);                                     // asm 105
	float g = max(pitch.g, mask_g);                                      // asm 105
	vec3 n = c * (g * (curve - repaired) + repaired);                    // asm 103, 106-107
	vec3 t = n * m2;                                                     // asm 110
	return clamp(ao * (vec3(0.8) - t) + t, 0.0, 1.0);                    // asm 111-112
}
