#include "pes/sky_tables.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <thread>

namespace pes {
namespace {

// Planet and table sizes, as in the Sky_* shaders' constants.
constexpr float RG = 6360, RT = 6420, RL = 6421;
constexpr int RES_R = 16;
constexpr int RES_X = SKY_NU * SKY_MU_S;
constexpr int TRANSMITTANCE_W = 256, TRANSMITTANCE_H = 64;
constexpr int IRRADIANCE_W = 64, IRRADIANCE_H = 16;
constexpr int TRANSMITTANCE_SAMPLES = 50;
constexpr int SPHERE_THETA = 8, SPHERE_PHI = 16;        // Sky_InscatterS: both steps pi/8
constexpr int HEMISPHERE_THETA = 8, HEMISPHERE_PHI = 32;  // Sky_IrradianceN: both steps pi/16
constexpr float GROUND_REFLECTANCE = 0.1f;              // Sky_InscatterS, 3.1830989e-2 = 0.1/pi
constexpr float PI = 3.14159265358979f;

struct V3 {
  float x = 0, y = 0, z = 0;
};
V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
V3& operator+=(V3& a, V3 b) { return a = a + b; }
V3 Exp(V3 a) { return {std::exp(a.x), std::exp(a.y), std::exp(a.z)}; }
V3 Mix(V3 a, V3 b, float t) { return a * (1 - t) + b * t; }

template <class F>
void ParallelFor(int count, unsigned threads, F&& work) {
  std::atomic<int> next{0};
  auto run = [&] {
    for (int i = next++; i < count; i = next++) work(i);
  };
  std::vector<std::thread> pool;
  for (unsigned i = 1; i < threads; i++) pool.emplace_back(run);
  run();
  for (std::thread& t : pool) t.join();
}

// A clamped, bilinear (depth 1) or trilinear texture, sampled like the GPU does: u = 0.5/width is
// the centre of the first texel.
struct Texture {
  int w, h, d;
  std::vector<V3> texels;
  Texture(int width, int height, int depth = 1)
      : w(width), h(height), d(depth), texels(size_t(width) * height * depth) {}
  V3& At(int x, int y, int z = 0) { return texels[(size_t(z) * h + y) * w + x]; }
  const V3& At(int x, int y, int z = 0) const { return texels[(size_t(z) * h + y) * w + x]; }

  struct Axis {
    int i0, i1;
    float t;
  };
  static Axis Locate(float u, int n) {
    const float p = std::clamp(u * n - 0.5f, 0.0f, float(n - 1));
    const int i = int(p);
    return {i, std::min(i + 1, n - 1), p - i};
  }
  V3 Plane(const Axis& x, const Axis& y, int z) const {
    return Mix(Mix(At(x.i0, y.i0, z), At(x.i1, y.i0, z), x.t),
               Mix(At(x.i0, y.i1, z), At(x.i1, y.i1, z), x.t), y.t);
  }
  V3 Sample(float u, float v) const { return Plane(Locate(u, w), Locate(v, h), 0); }
  V3 Sample(float u, float v, float s) const {
    const Axis x = Locate(u, w), y = Locate(v, h), z = Locate(s, d);
    return Mix(Plane(x, y, z.i0), Plane(x, y, z.i1), z.t);
  }
};

float SafeSqrt(float v) { return std::sqrt(std::max(v, 0.0f)); }
float HorizonCos(float r) { return -SafeSqrt(1 - (RG / r) * (RG / r)); }

// Distance from altitude r along cosine mu to the top of the atmosphere or the ground.
float RayLength(float r, float mu) {
  const double rr = r, m = mu;
  double out = -rr * m + std::sqrt(std::max(rr * rr * (m * m - 1) + double(RL) * RL, 0.0));
  const double ground = rr * rr * (m * m - 1) + double(RG) * RG;
  if (ground >= 0) {
    const double in = -rr * m - std::sqrt(ground);
    if (in >= 0) out = std::min(out, in);
  }
  return float(out);
}

// Cosine-and-radius after d km along the ray.
float RadiusAt(float r, float mu, float d) {
  return std::max(float(std::sqrt(double(r) * r + double(d) * d + 2.0 * r * mu * d)), RG);
}

struct Atmosphere {
  V3 betaR, betaM, betaMExtinction;
  float hR, hM, g;
  int rayIntervals;
  Texture transmittance{TRANSMITTANCE_W, TRANSMITTANCE_H};

  float PhaseRayleigh(float nu) const { return 3 / (16 * PI) * (1 + nu * nu); }
  float PhaseMie(float nu) const {  // Cornette-Shanks
    const float base = 1 + g * g - 2 * g * nu;
    return 3 / (8 * PI) * (1 - g * g) * (1 + nu * nu) / ((2 + g * g) * base * std::sqrt(base));
  }

  void BuildTransmittance() {
    for (int j = 0; j < TRANSMITTANCE_H; j++) {
      const float v = (j + 0.5f) / TRANSMITTANCE_H;
      const float r = RG + v * v * (RT - RG);
      for (int i = 0; i < TRANSMITTANCE_W; i++) {
        const float u = (i + 0.5f) / TRANSMITTANCE_W;
        const float mu = -0.15f + std::tan(1.5f * u) / std::tan(1.5f) * 1.15f;
        if (mu < HorizonCos(r)) continue;  // into the ground: nothing comes through
        const float step = RayLength(r, mu) / TRANSMITTANCE_SAMPLES;
        float depthR = 0, depthM = 0;
        for (int s = 0; s <= TRANSMITTANCE_SAMPLES; s++) {
          const float altitude = RadiusAt(r, mu, s * step) - RG;
          const float weight = (s == 0 || s == TRANSMITTANCE_SAMPLES ? 0.5f : 1.0f) * step;
          depthR += std::exp(-altitude / hR) * weight;
          depthM += std::exp(-altitude / hM) * weight;
        }
        transmittance.At(i, j) = Exp((betaR * depthR + betaMExtinction * depthM) * -1.0f);
      }
    }
  }

  V3 Transmittance(float r, float mu) const {
    const float v = SafeSqrt((r - RG) / (RT - RG));
    const float u = std::atan((mu + 0.15f) / 1.15f * std::tan(1.5f)) / 1.5f;
    return transmittance.Sample(u, v);
  }
  // Over the first d km of the ray only.
  V3 Transmittance(float r, float mu, float d) const {
    const float r1 = RadiusAt(r, mu, d);
    const float mu1 = (r * mu + d) / r1;
    const V3 a = mu > 0 ? Transmittance(r, mu) : Transmittance(r1, -mu1);
    const V3 b = mu > 0 ? Transmittance(r1, mu1) : Transmittance(r, -mu);
    auto ratio = [](float n, float m) { return m > 0 ? std::min(n / m, 1.0f) : 0.0f; };
    return {ratio(a.x, b.x), ratio(a.y, b.y), ratio(a.z, b.z)};
  }
};

// ---- the 4-D tables' parameterisation -------------------------------------------------

float MuSCoordinate(float muS) {
  return 0.5f / SKY_MU_S +
         (std::atan(std::max(muS, -0.1975f) * std::tan(1.26f * 1.1f)) / 1.1f + (1 - 0.26f)) * 0.5f *
             (1 - 1.0f / SKY_MU_S);
}

float MuCoordinate(float r, float mu) {
  const float h = std::sqrt(RT * RT - RG * RG);
  const float rho = SafeSqrt(r * r - RG * RG);
  const float rmu = r * mu;
  const float delta = rmu * rmu - r * r + RG * RG;
  const float half = 0.5f - 1.0f / SKY_MU;
  if (rmu < 0 && delta > 0)  // at the ground itself the ground half is a single point
    return 0.5f - 0.5f / SKY_MU + (rho > 0 ? (rmu + SafeSqrt(delta)) / rho : 0.0f) * half;
  return 0.5f + 0.5f / SKY_MU + (-rmu + SafeSqrt(delta + h * h)) / (rho + h) * half;
}

// Sky_Draw's atlas look-up: linear between the two nu blocks around nu.
template <class Fetch>
V3 SampleNu(float muS, float nu, Fetch&& fetch) {
  const float position = (nu + 1) / 2 * (SKY_NU - 1);
  const float block = std::floor(position);
  const float t = position - block;
  const float uMuS = MuSCoordinate(muS);
  return Mix(fetch((block + uMuS) / SKY_NU), fetch((block + uMuS + 1) / SKY_NU), t);
}

float RCoordinate(float r) {
  const float h = std::sqrt(RT * RT - RG * RG);
  return 0.5f / RES_R + SafeSqrt(r * r - RG * RG) / h * (1 - 1.0f / RES_R);
}

V3 Sample4D(const Texture& table, float r, float mu, float muS, float nu) {
  const float uMu = MuCoordinate(r, mu), uR = RCoordinate(r);
  return SampleNu(muS, nu, [&](float u) { return table.Sample(u, uMu, uR); });
}

struct Layer {
  float r;
  float dmin, dmax, dminp, dmaxp;
};
Layer LayerAt(int k) {
  const float h2 = RT * RT - RG * RG;
  const float f = float(k) / (RES_R - 1);
  float r = std::sqrt(RG * RG + f * f * h2);
  r += k == 0 ? 0.01f : k == RES_R - 1 ? -0.001f : 0.0f;
  const float rho = SafeSqrt(r * r - RG * RG);
  return {r, RT - r, rho + std::sqrt(h2), r - RG, rho};
}

float TexelMu(const Layer& layer, int j) {
  const float r = layer.r;
  if (j < SKY_MU / 2) {
    float d = 1 - j / (SKY_MU / 2.0f - 1);
    d = std::min(std::max(layer.dminp, d * layer.dmaxp), layer.dmaxp * 0.999f);
    const float mu = (RG * RG - r * r - d * d) / (2 * r * d);
    return std::min(mu, HorizonCos(r) - 0.001f);
  }
  float d = (j - SKY_MU / 2.0f) / (SKY_MU / 2.0f - 1);
  d = std::min(std::max(layer.dmin, d * layer.dmax), layer.dmax * 0.999f);
  return (RT * RT - r * r - d * d) / (2 * r * d);
}

float TexelMuS(int x) {
  const float f = float(x % SKY_MU_S) / (SKY_MU_S - 1);
  return std::tan((2 * f - 1 + 0.26f) * 1.1f) / std::tan(1.26f * 1.1f);
}
float TexelNu(int x) { return -1 + float(x / SKY_MU_S) * 2 / (SKY_NU - 1); }

// Calls work(r, mu, muS, nu, x, j) for every texel of one layer's rows [firstRow, SKY_MU).
template <class F>
void ForEachTexel(int layers, int firstRow, unsigned threads, F&& work) {
  const int rows = SKY_MU - firstRow;
  ParallelFor(layers * rows, threads, [&](int index) {
    const int k = index / rows, j = firstRow + index % rows;
    const Layer layer = LayerAt(k);
    const float mu = TexelMu(layer, j);
    for (int x = 0; x < RES_X; x++) work(layer.r, mu, TexelMuS(x), TexelNu(x), x, j, k);
  });
}

// ---- the precompute passes ------------------------------------------------------------

// Sky_Inscatter1: single scattering without the phases.
void Inscatter1(const Atmosphere& a, float r, float mu, float muS, float nu, V3& rayleigh, V3& mie) {
  const float step = RayLength(r, mu) / a.rayIntervals;
  V3 sumR, sumM;
  for (int s = 0; s <= a.rayIntervals; s++) {
    const float d = s * step;
    const float ri = RadiusAt(r, mu, d);
    const float muSi = (nu * d + muS * r) / ri;
    if (muSi < HorizonCos(ri)) continue;
    const V3 t = a.Transmittance(r, mu, d) * a.Transmittance(ri, muSi);
    const float weight = s == 0 || s == a.rayIntervals ? 0.5f : 1.0f;
    sumR += t * (std::exp(-(ri - RG) / a.hR) * weight);
    sumM += t * (std::exp(-(ri - RG) / a.hM) * weight);
  }
  rayleigh = sumR * a.betaR * step;
  mie = sumM * a.betaM * step;
}

// The sky light of one order: after the first it carries its phases already (mie == nullptr).
struct Scattered {
  const Texture& light;
  const Texture* mie;
  V3 At(const Atmosphere& a, float r, float mu, float muS, float nu) const {
    if (!mie) return Sample4D(light, r, mu, muS, nu);
    return Sample4D(light, r, mu, muS, nu) * a.PhaseRayleigh(nu) +
           Sample4D(*mie, r, mu, muS, nu) * a.PhaseMie(nu);
  }
};

V3 SampleIrradiance(const Texture& irradiance, float r, float muS) {
  return irradiance.Sample((muS + 0.2f) / 1.2f, (r - RG) / (RT - RG));
}

// Sky_InscatterS for one row (r, mu) of a layer: what the air there sends on of the light arriving
// from all round. The arriving light depends on (r, muS, theta) and on its angle to the sun only, and
// is linear between the table's nu blocks: the blocks are fetched once per muS, not per direction.
void InscatterS(const Atmosphere& a, const Texture& groundLight, const Scattered& previous, float r,
                float mu, V3* row) {
  r = std::clamp(r, RG, RT);
  mu = std::clamp(mu, -1.0f, 1.0f);
  const float horizon = HorizonCos(r);
  const float vx = std::sqrt(1 - mu * mu);
  const float dtheta = PI / SPHERE_THETA, dphi = 2 * PI / SPHERE_PHI;
  const float uR = RCoordinate(r);
  const V3 scatterR = a.betaR * std::exp(-(r - RG) / a.hR);
  const V3 scatterM = a.betaM * std::exp(-(r - RG) / a.hM);

  struct Ring {
    float cosTheta, sinTheta, solidAngle, uMu;
    float groundDistance = -1;
    V3 ground;  // reflectance / pi x transmittance to the ground
  };
  Ring rings[SPHERE_THETA];
  for (int itheta = 0; itheta < SPHERE_THETA; itheta++) {
    Ring& ring = rings[itheta];
    const float theta = (itheta + 0.5f) * dtheta;
    ring.cosTheta = std::cos(theta), ring.sinTheta = std::sin(theta);
    ring.solidAngle = dtheta * dphi * ring.sinTheta;
    ring.uMu = MuCoordinate(r, ring.cosTheta);
    if (ring.cosTheta < horizon) {
      ring.groundDistance =
          -r * ring.cosTheta - SafeSqrt(r * r * (ring.cosTheta * ring.cosTheta - 1) + RG * RG);
      ring.ground = a.Transmittance(RG, -(r * ring.cosTheta + ring.groundDistance) / RG, ring.groundDistance) *
                    (GROUND_REFLECTANCE / PI);
    }
  }
  float cosPhi[SPHERE_PHI], sinPhi[SPHERE_PHI];
  for (int iphi = 0; iphi < SPHERE_PHI; iphi++) {
    cosPhi[iphi] = std::cos((iphi + 0.5f) * dphi), sinPhi[iphi] = std::sin((iphi + 0.5f) * dphi);
  }

  for (int iMuS = 0; iMuS < SKY_MU_S; iMuS++) {
    const float muS = std::clamp(TexelMuS(iMuS), -1.0f, 1.0f);
    const float uMuS = MuSCoordinate(muS);
    V3 light[SPHERE_THETA][SKY_NU], mie[SPHERE_THETA][SKY_NU];
    for (int itheta = 0; itheta < SPHERE_THETA; itheta++) {
      for (int block = 0; block < SKY_NU; block++) {
        const float u = (block + uMuS) / SKY_NU;
        light[itheta][block] = previous.light.Sample(u, rings[itheta].uMu, uR);
        if (previous.mie) mie[itheta][block] = previous.mie->Sample(u, rings[itheta].uMu, uR);
      }
    }
    for (int iNu = 0; iNu < SKY_NU; iNu++) {
      const int x = iNu * SKY_MU_S + iMuS;
      const float spread = std::sqrt(1 - mu * mu) * std::sqrt(1 - muS * muS);
      const float nu = std::clamp(TexelNu(x), muS * mu - spread, muS * mu + spread);
      const float sx = vx == 0 ? 0 : (nu - muS * mu) / vx;
      const float sy = SafeSqrt(1 - sx * sx - muS * muS);
      V3 result;
      for (int itheta = 0; itheta < SPHERE_THETA; itheta++) {
        const Ring& ring = rings[itheta];
        for (int iphi = 0; iphi < SPHERE_PHI; iphi++) {
          const float wx = cosPhi[iphi] * ring.sinTheta, wy = sinPhi[iphi] * ring.sinTheta;
          const float nu1 = std::clamp(sx * wx + sy * wy + muS * ring.cosTheta, -1.0f, 1.0f);
          const float nu2 = vx * wx + mu * ring.cosTheta;
          const float position = (nu1 + 1) / 2 * (SKY_NU - 1);
          const int block = std::min(int(position), SKY_NU - 2);
          const float t = position - block;
          V3 incoming = Mix(light[itheta][block], light[itheta][block + 1], t);
          if (previous.mie)
            incoming = incoming * a.PhaseRayleigh(nu1) +
                       Mix(mie[itheta][block], mie[itheta][block + 1], t) * a.PhaseMie(nu1);
          if (ring.groundDistance >= 0) {
            // the ground's normal where the ray lands, dotted with the sun
            const float muSGround = ((sx * wx + sy * wy) * ring.groundDistance +
                                     muS * (r + ring.groundDistance * ring.cosTheta)) /
                                    RG;
            incoming += ring.ground * SampleIrradiance(groundLight, RG, muSGround);
          }
          result += incoming * (scatterR * a.PhaseRayleigh(nu2) + scatterM * a.PhaseMie(nu2)) * ring.solidAngle;
        }
      }
      row[x] = result;
    }
  }
}

// Sky_IrradianceN: the sky light of one order on a level surface.
Texture IrradianceN(const Atmosphere& a, const Scattered& previous, unsigned threads) {
  Texture out(IRRADIANCE_W, IRRADIANCE_H);
  const float dtheta = PI / 2 / HEMISPHERE_THETA, dphi = 2 * PI / HEMISPHERE_PHI;
  ParallelFor(IRRADIANCE_H, threads, [&](int j) {
    const float r = RG + float(j) / (IRRADIANCE_H - 1) * (RT - RG);
    for (int i = 0; i < IRRADIANCE_W; i++) {
      const float muS = -0.2f + float(i) / (IRRADIANCE_W - 1) * 1.2f;
      const float sx = SafeSqrt(1 - muS * muS);
      for (int iphi = 0; iphi < HEMISPHERE_PHI; iphi++) {
        const float cosPhi = std::cos((iphi + 0.5f) * dphi);
        for (int itheta = 0; itheta < HEMISPHERE_THETA; itheta++) {
          const float theta = (itheta + 0.5f) * dtheta;
          const float wz = std::cos(theta);
          const float nu = sx * cosPhi * std::sin(theta) + muS * wz;
          out.At(i, j) += previous.At(a, r, wz, muS, nu) * (wz * dtheta * dphi * std::sin(theta));
        }
      }
    }
  });
  return out;
}

// Sky_InscatterN: the next order, the scattered light J gathered along the ray.
V3 InscatterN(const Atmosphere& a, const Texture& j, float r, float mu, float muS, float nu) {
  const float step = RayLength(r, mu) / a.rayIntervals;
  V3 sum;
  for (int s = 0; s <= a.rayIntervals; s++) {
    const float d = s * step;
    const float ri = RadiusAt(r, mu, d);
    const float mui = (r * mu + d) / ri;
    const float muSi = (nu * d + muS * r) / ri;
    const float weight = s == 0 || s == a.rayIntervals ? 0.5f : 1.0f;
    sum += Sample4D(j, ri, mui, muSi, nu) * a.Transmittance(r, mu, d) * weight;
  }
  return sum * step;
}

V3 From(SkyColour c) { return {c.r, c.g, c.b}; }

}  // namespace

std::vector<float> BuildSkyTable(const SkyAtmosphere& atmosphere, int passes, unsigned threads) {
  const int orders = passes + 1;
  Atmosphere a;
  a.betaR = From(atmosphere.betaRayleigh);
  a.betaM = From(atmosphere.betaMie);
  a.betaMExtinction = a.betaM * (1 / (1 - atmosphere.mieAbsorption));
  a.hR = atmosphere.heightRayleigh;
  a.hM = atmosphere.heightMie;
  a.g = atmosphere.mieG;
  a.rayIntervals = atmosphere.rayIntervals;
  a.BuildTransmittance();

  // With single scattering only, the drawn layers' sky rows are all that is ever read.
  const int layers = orders > 1 ? RES_R : SKY_LAYERS;
  const int firstRow = orders > 1 ? 0 : SKY_MU / 2;
  Texture rayleigh(RES_X, SKY_MU, layers), mie(RES_X, SKY_MU, layers);
  ForEachTexel(layers, firstRow, threads, [&](float r, float mu, float muS, float nu, int x, int j, int k) {
    Inscatter1(a, r, mu, muS, nu, rayleigh.At(x, j, k), mie.At(x, j, k));
  });

  std::vector<float> table(size_t(SKY_WIDTH) * SKY_HEIGHT * 4);
  // The texel of layer k < SKY_LAYERS, sky row j (from SKY_MU / 2 up).
  auto texel = [&](int x, int j, int k) {
    return &table[(size_t(k * SKY_ROWS + j - SKY_ROWS) * SKY_WIDTH + x) * 4];
  };
  for (int k = 0; k < SKY_LAYERS; k++) {
    for (int j = SKY_ROWS; j < SKY_MU; j++) {
      for (int x = 0; x < SKY_WIDTH; x++) {
        float* out = texel(x, j, k);
        const V3 ray = rayleigh.At(x, j, k);
        out[0] = ray.x, out[1] = ray.y, out[2] = ray.z;
        out[3] = mie.At(x, j, k).x;
      }
    }
  }
  if (orders < 2) return table;

  // Sky_Irradiance1: the sun itself on the ground.
  Texture groundLight(IRRADIANCE_W, IRRADIANCE_H);
  for (int j = 0; j < IRRADIANCE_H; j++) {
    const float r = RG + float(j) / (IRRADIANCE_H - 1) * (RT - RG);
    for (int i = 0; i < IRRADIANCE_W; i++) {
      const float muS = -0.2f + float(i) / (IRRADIANCE_W - 1) * 1.2f;
      groundLight.At(i, j) = a.Transmittance(r, muS) * std::max(muS, 0.0f);
    }
  }

  Texture deltaS(RES_X, SKY_MU, RES_R);
  Texture gathered(RES_X, SKY_MU, RES_R);
  for (int order = 2; order <= orders; order++) {
    const Scattered previous = order == 2 ? Scattered{rayleigh, &mie} : Scattered{deltaS, nullptr};
    ParallelFor(RES_R * SKY_MU, threads, [&](int index) {
      const int k = index / SKY_MU, j = index % SKY_MU;
      const Layer layer = LayerAt(k);
      InscatterS(a, groundLight, previous, layer.r, TexelMu(layer, j), &gathered.At(0, j, k));
    });
    const bool last = order == orders;
    if (!last) groundLight = IrradianceN(a, previous, threads);
    // The last order is only read where Sky_Draw reads.
    ForEachTexel(last ? SKY_LAYERS : RES_R, last ? SKY_MU / 2 : 0, threads,
                 [&](float r, float mu, float muS, float nu, int x, int j, int k) {
                   const V3 next = InscatterN(a, gathered, r, mu, muS, nu);
                   if (!last) deltaS.At(x, j, k) = next;
                   if (k >= SKY_LAYERS || j < SKY_ROWS) return;
                   // Sky_CopyInscatterN: added with the Rayleigh phase divided out.
                   const V3 add = next * (1 / a.PhaseRayleigh(nu));
                   float* out = texel(x, j, k);
                   out[0] += add.x, out[1] += add.y, out[2] += add.z;
                 });
  }
  return table;
}

SkySample SampleSkyTable(const std::vector<float>& table, float mu, float muS, float nu, float altitude) {
  const float r = RG + altitude;
  const float row = std::clamp(MuCoordinate(r, std::max(mu, 0.0f)) - 0.5f, 0.0f, 0.5f) * SKY_MU;
  const Texture::Axis y = Texture::Locate(row / SKY_ROWS, SKY_ROWS);
  const float layer = std::clamp(RCoordinate(r) * RES_R - 0.5f, 0.0f, float(SKY_LAYERS - 1));
  const float position = (nu + 1) / 2 * (SKY_NU - 1);
  const float block = std::floor(position);
  const float uMuS = MuSCoordinate(muS);
  float out[4] = {};
  for (int k = 0; k < SKY_LAYERS; k++) {
    for (int side = 0; side < 2; side++) {
      const Texture::Axis x = Texture::Locate((block + side + uMuS) / SKY_NU, SKY_WIDTH);
      const float weight = (k ? layer : 1 - layer) * (side ? position - block : 1 - (position - block));
      for (int c = 0; c < 4; c++) {
        auto at = [&](int i, int j) { return table[(size_t(k * SKY_ROWS + j) * SKY_WIDTH + i) * 4 + c]; };
        out[c] += weight * ((at(x.i0, y.i0) * (1 - x.t) + at(x.i1, y.i0) * x.t) * (1 - y.t) +
                            (at(x.i0, y.i1) * (1 - x.t) + at(x.i1, y.i1) * x.t) * y.t);
      }
    }
  }
  return {{out[0], out[1], out[2]}, out[3]};
}

}  // namespace pes
