// PES's sky table (docs/re/pes-re-lighting.md Part B §1-2): Bruneton & Neyret 2008 as Fox runs it
// (Sky_Transmittance, Sky_Inscatter1, Sky_InscatterS, Sky_IrradianceN, Sky_InscatterN,
// Sky_CopyInscatterN), worked out once per match on the CPU. Lengths are km.
#pragma once

#include <vector>

namespace pes {

struct SkyColour {
  float r = 0, g = 0, b = 0;
};

// One precompute cbuffer (cb4, Part B §10).
struct SkyAtmosphere {
  SkyColour betaRayleigh;
  float heightRayleigh = 4;
  SkyColour betaMie;
  float heightMie = 1.2f;
  float mieG = 0.8f;
  float mieAbsorption = 0.1f;
  // Trapezoid intervals along the view ray (Sky_Inscatter1 and Sky_InscatterN). PES's 12 are steps of
  // 5 km straight up, wider than the air's scale heights: its sky comes out brighter than the
  // integral. Only the test against brute force takes more.
  int rayIntervals = 12;
};

// What Sky_Draw reads from a camera near the ground: the sky half of the two lowest altitude layers
// (of PES's four uploaded ones; the second starts 268 m up). Width is RES_NU blocks of RES_MU_S
// texels, height the upper RES_MU / 2 rows of layer 0 and then of layer 1; RGBA per texel: rgb the Rayleigh single scatter plus
// every higher order with the Rayleigh phase divided out, a the red Mie single scatter.
constexpr int SKY_NU = 8, SKY_MU_S = 32, SKY_MU = 128;
constexpr int SKY_ROWS = SKY_MU / 2, SKY_LAYERS = 2;
constexpr int SKY_WIDTH = SKY_NU * SKY_MU_S, SKY_HEIGHT = SKY_ROWS * SKY_LAYERS;

// The bad weather's scale heights (Part B §10): engine constants, TppAtmosphere has no field.
constexpr float CLOUDY_HEIGHT_RAYLEIGH = 8, CLOUDY_HEIGHT_MIE = 3;  // km

// passes is TppAtmosphere.multiScatteringOrder: PES runs that many scattering passes after the single
// one (0x1417F68D0, counter param+0x1d8 against param+0x1ac = 3), so 3 adds the orders 2, 3 and 4.
std::vector<float> BuildSkyTable(const SkyAtmosphere& atmosphere, int passes, unsigned threads);

struct SkySample {
  SkyColour rayleigh;  // the table's rgb
  float mie = 0;       // the table's a
};

// The look-up of Sky_Draw (and pes_sky.gdshader) in a table of BuildSkyTable: view cosine mu >= 0,
// sun cosine muS, view-sun cosine nu, camera altitude in km.
SkySample SampleSkyTable(const std::vector<float>& table, float mu, float muS, float nu, float altitude);

}  // namespace pes
