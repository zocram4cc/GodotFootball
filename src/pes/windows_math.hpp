// The functions of Windows' C library that PES's match takes from it (ucrtbase.dll, with its FMA3 switch off, as PES sets it), to their last bit: the system's own
// differ from them there in up to one argument of fifteen, and a match that is a bit away is another match. The arithmetic is the textbook's: the argument
// brought into a small range, the first terms of a series, one rounding at the end. What makes the last bit is the number of the terms and the order of the
// steps, so neither may be "simplified", nor two of them contracted into one. Held against the library itself: tools/dev/windows_math.
#pragma once
#include <bit>
#include <cmath>
#include <cstdint>
#include <utility>

namespace pes::windows {

// What the library answers to no number, and to one outside the function's range.
inline float NoNumber(float x) { return std::bit_cast<float>(std::bit_cast<uint32_t>(x) | 0x400000); }
inline float OutOfRange() { return std::bit_cast<float>(0xFFC00000); }

inline constexpr double kHalfTurnQuarter = 0x1.921fb54442d18p-1;  // pi / 4

struct Quarter {
  double rest;  // what is left of the angle, at most an eighth of a turn and a hair
  int nth;      // how many quarter turns were taken off
};

inline int Exponent(double x) { return int(std::bit_cast<uint64_t>(x) << 1 >> 53); }

// A huge angle: its product with 2 / pi is worked out in whole numbers, of which only the lowest two bits and the fraction matter.
inline Quarter QuarterOfHuge(double angle) {
  // 2 / pi, 32 binary digits a word
  constexpr uint32_t kTwoByPi[] = {0xA2F9836E, 0x4E441529, 0xFC2757D1, 0xF534DDC0, 0xDB629599, 0x3C439041, 0xFE5163AB};
  constexpr double kHalfPi = 0x1.921fb54442d18p+0;
  const uint64_t bits = std::bit_cast<uint64_t>(angle);
  const uint64_t mantissa = ((bits & 0xFFFFFFFFFFFFFull) | 1ull << 52) >> 29;  // a float's 24 digits
  const int shift = Exponent(angle) - 1023 - 23;                                // angle = mantissa * 2^shift, shift >= 0
  // 128 binary digits of 2 / pi from where the product's fours begin: what lies before them gives whole turns.
  const int from = shift >= 2 ? shift - 2 : 0;
  unsigned __int128 window = 0;
  for (int i = 0; i < 128; ++i) {
    const int digit = from + i - 24;  // the product needs 24 digits before its first as well
    window = window << 1 | (digit >= 0 ? kTwoByPi[digit / 32] >> (31 - digit % 32) & 1 : 0);
  }
  // window * 2^-(from + 104) is 2/pi without its first digits; times mantissa * 2^shift.
  const unsigned __int128 product = window * mantissa;            // modulo 2^128
  const int point = from + 104 - shift;                            // binary digits behind the point
  const unsigned __int128 turned = product << (126 - point);       // the lowest two whole digits come to stand at the top
  int nth = int(turned >> 126);
  unsigned __int128 fraction = turned << 2;
  const bool up = fraction >> 127 != 0;                            // nearer to the next quarter
  if (up) ++nth, fraction = -fraction;
  const uint64_t top = uint64_t(fraction >> 64), low = uint64_t(fraction);
  const double part = std::ldexp(double(top), -64) + std::ldexp(double(low), -128);
  return {up ? -part * kHalfPi : part * kHalfPi, nth & 3};
}

inline Quarter QuarterOf(double angle, double huge) {  // of a positive one above an eighth of a turn; `huge`: from where on it is worked out in whole numbers
  constexpr double kTwoByPi = 0x1.45f306dc9c883p-1;
  // pi / 2 in three pieces, each with so few digits that a count of quarters times it is exact
  constexpr double kFirst = 0x1.921fb544p+0, kSecond = 0x1.0b4611a6p-34, kAfterFirst = 0x1.0b4611a626331p-34, kAfterSecond = 0x1.3198a2e037073p-69;
  constexpr int kDigitsLost = 15;
  if (angle >= huge) return QuarterOfHuge(angle);
  const int nth = int(angle * kTwoByPi + 0.5);
  const double n = nth;
  double head = angle - n * kFirst, tail = n * kAfterFirst, rest = head - tail;
  if (Exponent(angle) - Exponent(rest) > kDigitsLost) {  // close to a whole quarter: the next piece
    const double before = head;
    tail = n * kSecond, head = before - tail;
    tail = n * kAfterSecond - ((before - head) - tail), rest = head - tail;
  }
  return {rest, nth & 3};
}

inline double SineSeries(double x) {
  constexpr double k3 = -1.0 / 6, k5 = 1.0 / 120, k7 = -1.0 / 5040, k9 = 1.0 / 362880;
  const double x2 = x * x, x3 = x * x2, x4 = x2 * x2;
  return x + ((k9 * x2 + k7) * x4 + (k5 * x2 + k3)) * x3;
}
inline double CosineSeries(double x) {
  constexpr double k4 = 1.0 / 24, k6 = -1.0 / 720, k8 = 0x1.a01a01a01a019p-16, k10 = -0x1.27e4fb7789f5cp-22;  // 1/8! and -1/10!, as rounded there
  const double x2 = x * x, x4 = x2 * x2;
  return (-0.5 * x2 + 1) + ((k10 * x2 + k8) * x4 + (k6 * x2 + k4)) * x4;
}
// Of a small rest fewer terms.
inline double Sine(double x) {
  constexpr int kTwoTerms = 0x3F2, kOneTerm = 0x3DE;
  const int e = Exponent(x);
  return e >= kTwoTerms ? SineSeries(x) : e > kOneTerm ? x - 1.0 / 6 * x * (x * x) : x;
}
inline double Cosine(double x) {
  constexpr int kTwoTerms = 0x3F2, kOneTerm = 0x3DE;
  const int e = Exponent(x);
  return e >= kTwoTerms ? CosineSeries(x) : e > kOneTerm ? 1 - x * x * 0.5 : 1;
}

inline float sinf(float angle) {
  constexpr double kSeries = 0x1p-7, kTwoTerms = 0x1p-13;
  if (!std::isfinite(angle)) return std::isnan(angle) ? NoNumber(angle) : OutOfRange();
  const double x = angle, far = std::abs(x);
  if (far <= kHalfTurnQuarter) return float(far >= kSeries ? SineSeries(x) : far >= kTwoTerms ? x - x * x * x * (1.0 / 6) : x);
  constexpr double kHuge = 1.6e7;
  const Quarter q = QuarterOf(far, kHuge);
  const double value = q.nth & 1 ? Cosine(q.rest) : Sine(q.rest);
  return float((q.nth >> 1 & 1) == int(x < 0) ? value : 0 - value);
}

inline float cosf(float angle) {
  if (!std::isfinite(angle)) return std::isnan(angle) ? NoNumber(angle) : OutOfRange();
  const double far = std::abs(double(angle));
  if (far <= kHalfTurnQuarter) return float(CosineSeries(angle));
  constexpr double kHuge = 5e5;
  const Quarter q = QuarterOf(far, kHuge);
  const double value = q.nth & 1 ? Sine(q.rest) : Cosine(q.rest);
  return float(q.nth + 1 & 2 ? 0 - value : value);
}

inline constexpr float kHalfPi = 1.5707964f, kPi = 3.1415927f;
inline constexpr double kHalfPi_d = 0x1.921fb54442d18p+0, kPi_d = 0x1.921fb54442d18p+1, kHalfPiTail_d = 6.123233995736766e-17;

// What an arcsine is more than its sine, per sine: the quotient AMD's published library works out, from the sine's square. In single precision.
inline float ArcsineExcess(float square) {
  constexpr float p1 = 0.184161606965100694821398249421f, p2 = 0.0565298683201845211985026327361f, p3 = 0.0133819288943925804214011424456f,
                  p4 = 0.00396137437848476485201154797087f, q0 = 1.10496961524520294485512696706f, q1 = 0.836411276854206731913362287293f;
  return (((-p3 - square * p4) * square - p2) * square + p1) * square / (q0 - square * q1);
}
inline float UpperHalf(float x) { return std::bit_cast<float>(std::bit_cast<uint32_t>(x) & 0xFFFF0000); }  // few enough digits that its square is exact
inline int Exponent(float x) { return int(std::bit_cast<uint32_t>(x) >> 23 & 0xFF) - 127; }

inline float asinf(float x) {
  constexpr int kItself = -14;
  constexpr float kQuarterPi = 0.7853981256484985f, kHalfPiTail = 7.549789415861596e-08f;  // pi / 4 rounded down, and what pi / 2 is more than twice that
  if (std::isnan(x)) return NoNumber(x);
  const float y = std::fabs(x);
  if (y == 1) return std::copysign(kHalfPi, x);
  if (y > 1) return OutOfRange();
  if (Exponent(x) < kItself) return x;
  if (y < 0.5f) return std::copysign(ArcsineExcess(y * y) * y + y, x);
  // From a half on by the angle that is left to the quarter turn.
  const float square = (1 - y) * 0.5f, root = std::sqrt(square), head = UpperHalf(root);
  const float tail = (square - head * head) / (head + root);
  const float less = root * 2 * ArcsineExcess(square) - (kHalfPiTail - tail * 2) - (kQuarterPi - head * 2);
  return std::copysign(kQuarterPi - less, x);
}

inline float acosf(float x) {
  constexpr int kNone = -26;
  if (std::isnan(x)) return NoNumber(x);
  if (x == 1) return 0;
  if (x == -1) return kPi;
  if (std::fabs(x) > 1) return OutOfRange();
  if (Exponent(x) < kNone) return kHalfPi;
  const float y = std::fabs(x);
  if (y < 0.5f) return float(kHalfPi_d - (double(x) - (kHalfPiTail_d - double(ArcsineExcess(y * y) * x))));
  const float square = (1 - y) * 0.5f, root = std::sqrt(square), excess = ArcsineExcess(square);
  if (x < 0) return float(kPi_d - (double(excess * root) - kHalfPiTail_d + double(root)) * 2);
  const float head = UpperHalf(root), tail = (square - head * head) / (head + root);
  return tail * 2 + root * 2 * excess + head * 2;
}

// An arctangent is that of the nearest of five angles and of the rest.
inline float atanf(float angle) {
  constexpr double kFlat = 5.512405943901487e+18;  // from here on a quarter turn
  constexpr double k05 = 0.4636476090008061, k1 = 0x1.921fb54442d18p-1, k15 = 0.982793723247329;  // of 1/2, 1, 3/2
  constexpr double p0 = 0.296528598819239217902158651186, p1 = 0.192324546402108583211697690500, p2 = 0.00470677934286149214138357545549;
  constexpr double q0 = 0.889585796862432286486651434570, q1 = 1.11072499995399550138837673349, q2 = 0.299309699959659728404442796915;
  if (std::isnan(angle)) return NoNumber(angle);
  const double x = std::fabs(double(angle));
  if (x > kFlat) return std::copysign(kHalfPi, angle);
  double near = 0, rest = x;
  if (x >= 2.4375) near = kHalfPi_d, rest = -1 / x;
  else if (x >= 1.1875) near = k15, rest = (x - 1.5) / (x * 1.5 + 1);
  else if (x >= 0.6875) near = k1, rest = (x - 1) / (x + 1);
  else if (x >= 0.4375) near = k05, rest = (x * 2 - 1) / (x + 2);
  const double s = rest * rest;
  const double less = ((s * p2 + p1) * s + p0) * (s * rest) / ((s * q2 + q1) * s + q0);
  return float(std::signbit(angle) ? -(near - (less - rest)) : near - (less - rest));
}

inline double Cut(long double x) {  // the library's tables are rounded toward zero
  const double near = double(x);
  return near > x ? std::nextafter(near, 0.0) : near;
}

inline const double* ArctangentsOf256ths() {  // of 16/256 to 256/256
  static const auto table = [] {
    struct { double of[241]; } t;
    for (int i = 0; i < 241; ++i) t.of[i] = Cut(std::atan((i + 16) / 256.0L));
    return t;
  }();
  return table.of;
}

inline float atan2f(float y_, float x_) {
  constexpr int kOnlyY = 26, kOnlyX = -26, kQuotient = -13, kNothing = -150;  // how far apart the powers of two of y and x may be
  if (std::isnan(x_)) return NoNumber(x_);
  if (std::isnan(y_)) return NoNumber(y_);
  const bool back = std::signbit(x_), below = std::signbit(y_);
  const auto side = [&](float a) { return below ? -a : a; };
  if (y_ == 0) return back ? side(kPi) : y_;
  if (x_ == 0) return side(kHalfPi);
  double x = x_, y = y_;
  const int apart = Exponent(y) - Exponent(x);
  if (apart > kOnlyY) return side(kHalfPi);
  if (apart < kQuotient && !back) return apart < kNothing ? side(0.0f) : float(y / x);
  if (apart < kOnlyX && back) return side(kPi);
  if (std::isinf(x_) && std::isinf(y_)) return back ? side(2.3561945f) : side(0.7853982f);
  x = std::fabs(x), y = std::fabs(y);
  const bool steep = y > x;
  if (steep) std::swap(x, y);
  double angle = y / x;
  if (angle > 0.0625) {
    const unsigned nth = unsigned(int(angle * 256 + 0.5));
    const double n = nth, r = (y * 256 - n * x) / (n * y + x * 256);
    angle = r + ArctangentsOf256ths()[nth - 16] - r * r * r * 0.33333333333224097;
  } else if (angle >= 0.0001) {
    const double s = angle * angle;
    angle -= (0.3333333333333317 - (0.19999999999393223 - s * 0.1428571356180717) * s) * (s * angle);
  }
  if (steep) angle = kHalfPi_d - angle;
  if (back) angle = kPi_d - angle;
  return float(below ? -angle : angle);
}

inline float tanf(float angle) {
  constexpr double kHuge = 8388608, kItself = 0x1p-27, kTwoTerms = 0x1p-13;
  constexpr double p0 = 0.3852960712639954, p1 = -0.017203248047148168, q0 = 1.1558882143468838, q1 = -0.5139650547885454, q2 = 0.01844239256901656;
  if (!std::isfinite(angle)) return std::isnan(angle) ? NoNumber(angle) : OutOfRange();
  const double x = angle, far = std::abs(x);
  const auto series = [&](double r) {
    const double s = r * r;
    return r + s * r * ((s * p1 + p0) / ((s * q2 + q1) * s + q0));
  };
  if (far <= kHalfTurnQuarter) return float(far >= kTwoTerms ? series(x) : far >= kItself ? x * x * x * (1.0 / 3) + x : x);
  Quarter q;
  if (far >= kHuge) {
    q = QuarterOfHuge(far);
  } else {
    q.nth = int(far * 0x1.45f306dc9c883p-1 + 0.5) & 3;
    const double n = int(far * 0x1.45f306dc9c883p-1 + 0.5);
    q.rest = (far - n * 0x1.921fb544p+0) - n * 0x1.0b4611a626331p-34;
  }
  const double t = series(q.rest), value = q.nth & 1 ? -1 / t : t;
  return float(angle < 0 ? -value : value);
}

// A logarithm is the power of two, the logarithm of the nearest 128th (two pieces, the first with few digits), and a short series for the rest.
inline float logf(float x) {
  struct Tables { float head[129], tail[129], inverse[129]; };
  static const Tables tables = [] {
    Tables t;
    for (int i = 0; i <= 128; ++i) {
      const long double whole = std::log(1 + i / 128.0L);
      t.head[i] = std::bit_cast<float>(std::bit_cast<uint32_t>(float(Cut(whole))) & 0xFFFFF000);
      const long double rest = whole - t.head[i];
      const float near = float(rest);
      t.tail[i] = std::fabs(static_cast<long double>(near)) > std::fabs(rest) ? std::nextafterf(near, 0.0f) : near;
      t.inverse[i] = float(2 / (1 + i / 128.0));
    }
    return t;
  }();
  constexpr uint32_t kMantissa = 0x7FFFFF, kHalf = 0x3F000000;
  constexpr float kLn2Head = 0x1.62ep-1f, kLn2Tail = 0x1.0bfbe8p-15f, kNearOne = 0.0625f;
  if (std::isnan(x)) return NoNumber(x);
  if (x == 0) return -INFINITY;
  if (x < 0) return OutOfRange();
  if (std::isinf(x)) return x;
  uint32_t bits = std::bit_cast<uint32_t>(x);
  float power = float(int(bits >> 23) - 127);
  const float above = x - 1;
  if (bits >> 23 == 0) {  // a number below the normal ones
    const float normal = std::bit_cast<float>(bits & kMantissa | 0x3F800000) - 1;
    bits = std::bit_cast<uint32_t>(normal) & kMantissa, power = float(int(std::bit_cast<uint32_t>(normal) >> 23) - 253);
  }
  if (std::fabs(above) < kNearOne) {
    const float half = above / (above + 2), square_part = above * half, u = half + half, v = u * u;
    return above + ((v * 0.0125f + 0.083333336f) * (u * v) - square_part);
  }
  const uint32_t place = (bits & 0x7F0000) + ((bits & 0x8000) << 1);  // to the nearest 128th; the last one's is the next power's first
  const uint32_t i = place >> 16;
  const float near = std::bit_cast<float>(place | kHalf), here = std::bit_cast<float>(bits & kMantissa | kHalf);
  const float r = (near - here) * tables.inverse[i];
  const float series = r + (r * 0.33333334f + 0.5f) * (r * r);
  return power * kLn2Head + tables.head[i] + (power * kLn2Tail - series + tables.tail[i]);
}

// e^(y ln x), all in double precision but for the answer.
inline float powf(float x_, float y_) {
  struct Tables { double inverse[257], log[257], two_to[64]; };
  static const Tables tables = [] {
    Tables t;
    for (int i = 0; i <= 256; ++i) t.inverse[i] = 2 / (1 + i / 256.0), t.log[i] = double(std::log(1 + i / 256.0L));
    for (int i = 0; i < 64; ++i) t.two_to[i] = double(std::exp2(i / 64.0L));
    return t;
  }();
  constexpr uint64_t kMantissa = 0xFFFFFFFFFFFFF, kHalf = 0x3FE0000000000000;
  if (std::isnan(x_) || std::isnan(y_) || std::isinf(x_) || std::isinf(y_) || x_ == 0 || y_ == 0 || y_ == 1 || (x_ < 0 && std::rint(y_) != y_))
    return float(std::pow(double(x_), double(y_)));  // nothing is worked out here
  const bool negative = x_ < 0 && std::fmod(std::fabs(double(y_)), 2.0) == 1;
  const double x = x_ < 0 ? -double(x_) : double(x_), y = y_, above = double(x_) - 1;  // a negative one is never near 1
  double log;
  if (std::fabs(above) >= 0.0625) {
    const uint64_t bits = std::bit_cast<uint64_t>(x), mantissa = bits & kMantissa;
    const uint64_t i = (mantissa >> 44) + (mantissa >> 43 & 1);
    const double near = std::bit_cast<double>((i << 44) + kHalf), here = std::bit_cast<double>(mantissa | kHalf);
    const double r = (near - here) * tables.inverse[i];
    log = double(int64_t(bits >> 52) - 1023) * 0x1.62e42fefa39efp-1 + tables.log[i] - (r * r * (r * (1.0 / 3) + 0.5) + r);
  } else {
    const double half = above / (above + 2), part = half * above, u = half + half, v = u * u, uv = u * v;
    log = above + ((uv * (v * 0x1.9999999bac6d4p-7 + 0x1.55555555554e6p-4) + v * v * uv * (v * 0x1.c8034c85dfff0p-12 + 0x1.2492307f1519fp-9)) - part);
  }
  const double w = y * log;
  float value;
  if (w > 88.72283935546875) value = INFINITY;
  else if (w <= -103.2789306640625) value = 0;
  else {
    const int n = int(std::nearbyint(w * 0x1.71547652b82fep+6));
    const double r = w - double(n) * 0x1.62e42fefa39efp-7, t = tables.two_to[n & 63];
    const double z = (r * r * (r * (1.0 / 6) + 0.5) + r) * t + t;
    value = float(std::bit_cast<double>(std::bit_cast<uint64_t>(z) + (uint64_t(int64_t(n >> 6)) << 52)));
  }
  return negative ? -value : value;
}

}  // namespace pes::windows
