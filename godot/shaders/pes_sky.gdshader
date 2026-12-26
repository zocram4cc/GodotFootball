// PES match sky: Sky_Draw (docs/re/pes-re-lighting.md Part B §1-2). The inscatter comes from PES's
// table (Bruneton & Neyret, orders up to multiScatteringOrder), worked out at match load from the
// rig's TppAtmosphere (src/pes/sky_tables.cpp; clear and cloudy sets already mixed by cloudiness).
// Sun disk: 10·I·T inside cos 1° (§2); below the horizon the flat ground colour; night airglow
// star·π·skyColorSunScale.
// AT_CUBEMAP_PASS renders the span's .atsh SH9 radiance (Fox's sky light, Part B §5), which Godot
// convolves into the ambient light; the analytic sky above feeds the background only.

shader_type sky;

#include "res://shaders/pes_common.gdshaderinc"

uniform vec3 beta_rayleigh = vec3(0.0058, 0.0135, 0.0331);
uniform float height_rayleigh = 4.0; // km, used verbatim for the clear set (§10)
uniform vec3 beta_mie = vec3(0.004);
uniform float height_mie = 1.2; // km
uniform float mie_g = 0.8;
uniform float mie_absorption = 0.1;
// The bad weather's atmosphere (§10): PES builds a second pair of tables from it and mixes both by the rig's cloudiness. The cloud dome
// over it (§7) is not drawn: its texture is one plain colour in this install, 2 % of the sky's light in fine weather.
uniform float cloudiness = 0.0;
uniform vec3 beta_rayleigh_cloudy = vec3(0.0058, 0.0135, 0.0331);
uniform vec3 beta_mie_cloudy = vec3(0.05, 0.05, 0.03);
uniform float height_rayleigh_cloudy = 8.0; // km
uniform float height_mie_cloudy = 3.0; // km
// BuildSkyTable: 8 nu blocks of 32 mu_s texels by the 64 sky mu rows of the two lowest layers.
uniform sampler2D sky_table : filter_linear, repeat_disable;
uniform vec3 sun_direction = vec3(0.0, 1.0, 0.0);
uniform float sun_intensity = 471239.0; // lux·π·skyColorSunScale (§10): 150000·π·1
uniform float star_intensity = 0.0; // starLight·π·skyColorSunScale
uniform vec3 ground_color = vec3(0.5);
uniform vec3 ambient_sh9_0 = vec3(0.0);  // .atsh row, span time: L00 (cd/m²·√4π)
uniform vec3 ambient_sh9_1 = vec3(0.0);  // L1-1
uniform vec3 ambient_sh9_2 = vec3(0.0);  // L10 (world up)
uniform vec3 ambient_sh9_3 = vec3(0.0);  // L11
uniform vec3 ambient_sh9_4 = vec3(0.0);  // L2-2
uniform vec3 ambient_sh9_5 = vec3(0.0);  // L2-1
uniform vec3 ambient_sh9_6 = vec3(0.0);  // L20
uniform vec3 ambient_sh9_7 = vec3(0.0);  // L21
uniform vec3 ambient_sh9_8 = vec3(0.0);  // L22
uniform float ambient_scale = 1.0; // skyLightLuminanceScale

const float Rg = 6360.0;
const float Rt = 6420.0;
// PES's SH basis: the constants FUN_14178f8d0 reads (PES VA 0x142a26568..0x142a26580). It is the
// real SH9 with z = up and its own signs (the m = ±1 terms are negative), so the caller passes
// EYEDIR.xzy. The atsh coefficients use this basis and order.
const float SH_Y00 = 0.282094806;   // 0x142a26568
const float SH_Y20 = 0.315391570;   // 0x142a2656c
const float SH_Y1 = 0.488602519;    // 0x142a26570; -Y1 at 0x142a2657c
const float SH_Y22 = 0.546274245;   // 0x142a26574
const float SH_Y2X = 1.09254849;    // 0x142a26578; -Y2X at 0x142a26580

// Radiance in direction d (SH frame, z up) from the span's nine .atsh coefficients, in
// the order L00, L1-1, L10, L11, L2-2, L2-1, L20, L21, L22.
vec3 sh9_radiance(vec3 d) {
	return ambient_sh9_0 * SH_Y00
		- ambient_sh9_1 * (SH_Y1 * d.y)
		+ ambient_sh9_2 * (SH_Y1 * d.z)
		- ambient_sh9_3 * (SH_Y1 * d.x)
		+ ambient_sh9_4 * (SH_Y2X * d.x * d.y)
		- ambient_sh9_5 * (SH_Y2X * d.y * d.z)
		+ ambient_sh9_6 * (SH_Y20 * (3.0 * d.z * d.z - 1.0))
		- ambient_sh9_7 * (SH_Y2X * d.x * d.z)
		+ ambient_sh9_8 * (SH_Y22 * (d.x * d.x - d.y * d.y));
}

// Bruneton's texture4D as Sky_Draw.ps runs it, for a view above the horizon (mu >= 0) from a
// camera `altitude` km up (PES: cb4[4].y, 0.0296 in the captured walk-in).
vec4 sky_inscatter(float mu, float nu, float mu_s, float altitude) {
	float h = sqrt(Rt * Rt - Rg * Rg);
	float r = Rg + altitude;
	float rho = sqrt(altitude * (2.0 * Rg + altitude)); // r² - Rg² without the cancellation
	float rmu = r * mu;
	float delta = rmu * rmu - rho * rho;
	float u_mu = 0.50390625 + (-rmu + sqrt(max(delta + h * h, 0.0))) / (rho + h) * 0.4921875;
	float u_mu_s = 0.015625 + 0.484375 * (atan(max(mu_s, -0.1975) * 5.34962368) / 1.1 + 0.74);
	float position = (nu + 1.0) * 3.5;
	float block = floor(position);
	// the 64 rows of one layer, kept off the neighbouring layer's edge texels
	float row = clamp((u_mu - 0.5) * 128.0, 0.5, 63.5);
	float layer = clamp((0.03125 + rho * 1.07060745e-3) * 16.0 - 0.5, 0.0, 1.0);
	float u0 = (block + u_mu_s) / 8.0, u1 = u0 + 0.125;
	vec4 low = mix(texture(sky_table, vec2(u0, row / 128.0)), texture(sky_table, vec2(u1, row / 128.0)), position - block);
	vec4 high = mix(texture(sky_table, vec2(u0, (row + 64.0) / 128.0)), texture(sky_table, vec2(u1, (row + 64.0) / 128.0)), position - block);
	return mix(low, high, layer);
}

void sky() {
	// No early returns: the sky processor forbids them.
	vec3 v = EYEDIR;
	float below = step(v.y, 0.0);
	float mu = max(v.y, 0.02);
	float nu = dot(normalize(vec3(v.x, mu, v.z)), sun_direction);
	vec3 T = pes_transmittance(mu, beta_rayleigh, height_rayleigh, beta_mie / (1.0 - mie_absorption), height_mie);
	if (cloudiness > 0.0) {
		T = mix(T, pes_transmittance(mu, beta_rayleigh_cloudy, height_rayleigh_cloudy, beta_mie_cloudy / (1.0 - mie_absorption), height_mie_cloudy), cloudiness);
	}
	vec4 S4 = sky_inscatter(max(v.y, 0.0), nu, sun_direction.y, max(POSITION.y * 0.001, 0.001));
	vec3 S = S4.rgb;
	vec3 mie_part = S * S4.a / max(S.r, 1e-4) * (beta_rayleigh.r / max(beta_rayleigh, vec3(1e-6)));
	float k = 1.55 * mie_g - 0.55 * mie_g * mie_g * mie_g;  // 0.9584 live for g = 0.8 (§10)
	vec3 L = S * 0.0596831031 * (1.0 + nu * nu) // Rayleigh 3/(16π)
		+ mie_part * (1.0 - k * k) * 0.0795774683 / pow(max(1.0 - k * nu, 1e-4), 2.0); // Schlick
	L = max(L, vec3(0.0)) * sun_intensity;
	float disk = step(0.999847690, nu); // the 1° disk (§2)
	L += (10.0 * sun_intensity * T) * disk;
	L += star_intensity * vec3(3.284e-3, 4.11e-3, 6.24e-3); // night airglow
	vec3 sky_col = mix(L, ground_color, below);
	if (AT_CUBEMAP_PASS) {
		// The sky-light SH9 radiance (docs/re/pes-re-lighting.md Part B §5): Godot convolves this
		// cubemap into the ambient light, as Fox convolves its atsh row.
		sky_col = max(sh9_radiance(EYEDIR.xzy), vec3(0.0)) * ambient_scale;
	}
	COLOR = sky_col;
}
