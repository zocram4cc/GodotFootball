// The C runtime and Windows calls the layer has no model for: rcx, rdx or xmm0, xmm1 in, rax or xmm0 out. The table of them by
// their import slots stands at the end.
#include <xmmintrin.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <string>

#include "os/file.hpp"
#include "os/program.hpp"
#include "pes_match_heap.hpp"
#include "pes_match_process.hpp"
#include "pes_match_streams.hpp"
#include "pes_match_system.hpp"

namespace {

int Char(const PesState& s) { return int(uint32_t(s.gpr[RCX])); }
bool Ascii(int c) { return c >= 0 && c < 0x80; }
void Atol(PesState& s) { s.gpr[RAX] = uint32_t(std::clamp<long long>(std::strtoll(Text(s.gpr[RCX]), nullptr, 10), INT32_MIN, INT32_MAX)); }
void Atof(PesState& s) { s.set_x_f64(0, std::strtod(Text(s.gpr[RCX]), nullptr)); }
void Fmodf(PesState& s) { s.set_x_f32(0, std::fmod(s.x_f32(0), s.x_f32(1))); }
void Pow(PesState& s) { s.set_x_f64(0, std::pow(s.x_f64(0), s.x_f64(1))); }  // only the officials' kit pick asks for it
void Ceil(PesState& s) { s.set_x_f64(0, std::ceil(s.x_f64(0))); }
void Floor(PesState& s) { s.set_x_f64(0, std::floor(s.x_f64(0))); }
void Strcmp(PesState& s) {
  const int d = std::strcmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]));
  s.gpr[RAX] = uint32_t((d > 0) - (d < 0));
}
// The answers are ucrtbase's class bits (_DIGIT; _UPPER, _LOWER; _PUNCT; _HEX; _CONTROL) in the C locale.
void Isdigit(PesState& s) { s.gpr[RAX] = Char(s) >= '0' && Char(s) <= '9' ? 0x4 : 0; }
void Isalpha(PesState& s) { s.gpr[RAX] = Char(s) >= 'A' && Char(s) <= 'Z' ? 0x1 : Char(s) >= 'a' && Char(s) <= 'z' ? 0x2 : 0; }
void Isupper(PesState& s) { s.gpr[RAX] = Char(s) >= 'A' && Char(s) <= 'Z' ? 0x1 : 0; }
void Islower(PesState& s) { s.gpr[RAX] = Char(s) >= 'a' && Char(s) <= 'z' ? 0x2 : 0; }
void Isalnum(PesState& s) { Char(s) >= '0' && Char(s) <= '9' ? Isdigit(s) : Isalpha(s); }
void Ispunct(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && std::ispunct(Char(s)) ? 0x10 : 0; }
void Isxdigit(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && std::isxdigit(Char(s)) ? 0x80 : 0; }
void Iscntrl(PesState& s) { s.gpr[RAX] = Ascii(Char(s)) && (Char(s) < 0x20 || Char(s) == 0x7F) ? 0x20 : 0; }
void CreateLocale(PesState& s) {
  static uint64_t c_locale[2];  // a handle only: every call that would read it is modelled in the C locale
  s.gpr[RAX] = reinterpret_cast<uint64_t>(c_locale);
}
void FreeLocale(PesState&) {}
void Sleep(PesState&) {}  // one thread: nobody to wait for
// Windows' locks: with one thread nobody ever waits, only the record is made as Windows makes it (nobody in it: count -1).
void InitializeLock(PesState& s) {
  constexpr uint64_t kRecordBytes = 0x28, kLockCount = 8;
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), 0, kRecordBytes);
  s.wr(s.gpr[RCX] + kLockCount, uint32_t(-1), 4);
  s.gpr[RAX] = 1;
}
void Yes(PesState& s) { s.gpr[RAX] = 1; }
void MakeMutex(PesState& s) { s.gpr[RAX] = 1; }  // a handle: nobody else is here to hold one, and the layer lets every wait through
void Modf(PesState& s) {  // (x, where the whole part goes): the rest
  double whole;
  const double rest = std::modf(s.x_f64(0), &whole);
  std::memcpy(reinterpret_cast<void*>(s.gpr[RDX]), &whole, sizeof whole);
  s.set_x_f64(0, rest);
}
void Frexp(PesState& s) {  // (x, where the exponent goes): the mantissa
  int exponent;
  s.set_x_f64(0, std::frexp(s.x_f64(0), &exponent));
  s.wr(s.gpr[RDX], uint32_t(exponent), 4);
}
// strncpy_s and strncat_s (to, room, from, count), strcpy_s's cousins: the text and its end fit, or the target becomes empty; count -1 cuts to what fits.
void Append(PesState& s, size_t held, uint64_t count) {
  constexpr uint64_t kTruncate = ~0ull;
  constexpr uint32_t kRange = 34, kCut = 80;  // ERANGE, STRUNCATE
  char* to = reinterpret_cast<char*>(s.gpr[RCX]);
  const char* from = Text(s.gpr[R8]);
  const uint64_t room = s.gpr[RDX];
  uint64_t size = ::strnlen(from, count == kTruncate ? room : count);
  s.gpr[RAX] = 0;
  if (held + size >= room) {
    s.gpr[RAX] = count == kTruncate ? kCut : kRange;
    if (count != kTruncate) return void(to[0] = 0);
    size = room - held - 1;
  }
  std::memcpy(to + held, from, size);
  to[held + size] = 0;
}
void StrncpyS(PesState& s) { Append(s, 0, s.gpr[R9]); }
void StrncatS(PesState& s) { Append(s, ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]), s.gpr[R9]); }
void StrcatS(PesState& s) { Append(s, ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]), ~0ull - 1); }
void Strncpy(PesState& s) { std::strncpy(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[R8]), s.gpr[RAX] = s.gpr[RCX]; }
void Strncat(PesState& s) { std::strncat(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[R8]), s.gpr[RAX] = s.gpr[RCX]; }
void Strnlen(PesState& s) { s.gpr[RAX] = ::strnlen(Text(s.gpr[RCX]), s.gpr[RDX]); }
void Strspn(PesState& s) { s.gpr[RAX] = std::strspn(Text(s.gpr[RCX]), Text(s.gpr[RDX])); }
void Strcspn(PesState& s) { s.gpr[RAX] = std::strcspn(Text(s.gpr[RCX]), Text(s.gpr[RDX])); }
void Strpbrk(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strpbrk(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void Stricmp(PesState& s) { s.gpr[RAX] = uint32_t(::strcasecmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void Strnicmp(PesState& s) { s.gpr[RAX] = uint32_t(::strncasecmp(Text(s.gpr[RCX]), Text(s.gpr[RDX]), s.gpr[R8])); }
void Wcslen(PesState& s) { s.gpr[RAX] = std::char_traits<char16_t>::length(reinterpret_cast<const char16_t*>(s.gpr[RCX])); }
void No(PesState& s) { s.gpr[RAX] = 0; }
// qsort(base, count, width, compare), compare a function of PES's. ucrtbase's own steps (a quicksort around the middle of three, short stretches by choosing
// the greatest), because the order in which equal entries end up depends on them.
struct Sorter {
  PesState& s;
  uint64_t width, compare;
  int Compare(uint64_t a, uint64_t b) { return int(uint32_t(CallBack(s, compare, a, b))); }
  void Swap(uint64_t a, uint64_t b) {
    if (a != b) std::swap_ranges(reinterpret_cast<char*>(a), reinterpret_cast<char*>(a) + width, reinterpret_cast<char*>(b));
  }
  void Sort(uint64_t lo, uint64_t hi) {  // the first and the last entry
    constexpr uint64_t kShort = 8;
    const uint64_t count = (hi - lo) / width + 1;
    if (count <= kShort) {
      for (; hi > lo; hi -= width) {
        uint64_t greatest = lo;
        for (uint64_t p = lo + width; p <= hi; p += width)
          if (Compare(p, greatest) > 0) greatest = p;
        Swap(greatest, hi);
      }
      return;
    }
    uint64_t mid = lo + count / 2 * width;
    if (Compare(lo, mid) > 0) Swap(lo, mid);
    if (Compare(lo, hi) > 0) Swap(lo, hi);
    if (Compare(mid, hi) > 0) Swap(mid, hi);
    uint64_t low = lo, high = hi;
    for (;;) {
      if (mid > low) do low += width; while (low < mid && Compare(low, mid) <= 0);
      if (mid <= low) do low += width; while (low <= hi && Compare(low, mid) <= 0);
      do high -= width; while (high > mid && Compare(high, mid) > 0);
      if (high < low) break;
      Swap(low, high);
      if (mid == high) mid = low;
    }
    high += width;
    if (mid < high) do high -= width; while (high > mid && Compare(high, mid) == 0);
    if (mid >= high) do high -= width; while (high > lo && Compare(high, mid) == 0);
    if (lo < high) Sort(lo, high);
    if (low < hi) Sort(low, hi);
  }
};
void Qsort(PesState& s) {
  const uint64_t base = s.gpr[RCX], count = s.gpr[RDX], width = s.gpr[R8];
  if (count > 1 && width) Sorter{s, width, s.gpr[R9]}.Sort(base, base + width * (count - 1));
}
void Ldexp(PesState& s) { s.set_x_f64(0, std::ldexp(s.x_f64(0), int(uint32_t(s.gpr[RDX])))); }
// Of these the last bit can differ from ucrtbase's; none has been asked for in a match so far.
template <float (*kOf)(float)>
void OfFloat(PesState& s) { s.set_x_f32(0, kOf(s.x_f32(0))); }
template <float (*kOf)(float, float)>
void OfFloats(PesState& s) { s.set_x_f32(0, kOf(s.x_f32(0), s.x_f32(1))); }
template <double (*kOf)(double)>
void OfDouble(PesState& s) { s.set_x_f64(0, kOf(s.x_f64(0))); }
void LocalTime(PesState& s) {  // rcx: a SYSTEMTIME; the date on the match's record (0x14213A420)
  const auto now = std::chrono::system_clock::now();
  const auto second = std::chrono::floor<std::chrono::seconds>(now);
  const tm t = os::LocalTime(std::chrono::system_clock::to_time_t(second));
  constexpr int kFirstYear = 1900;
  const uint16_t fields[] = {uint16_t(t.tm_year + kFirstYear), uint16_t(t.tm_mon + 1), uint16_t(t.tm_wday), uint16_t(t.tm_mday),
                             uint16_t(t.tm_hour), uint16_t(t.tm_min), uint16_t(t.tm_sec), uint16_t(std::chrono::duration_cast<std::chrono::milliseconds>(now - second).count())};
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), fields, sizeof fields);
}
void Chkstk(PesState&) {}  // touches the stack's pages below rsp, changes no register
// The layer copies in place where PES calls these; here a jump of the packer's enters them.
void Memcpy(PesState& s) {
  std::memmove(reinterpret_cast<void*>(s.gpr[RCX]), reinterpret_cast<const void*>(s.gpr[RDX]), s.gpr[R8]);
  s.gpr[RAX] = s.gpr[RCX];
}
void Memset(PesState& s) {
  std::memset(reinterpret_cast<void*>(s.gpr[RCX]), int(uint8_t(s.gpr[RDX])), s.gpr[R8]);
  s.gpr[RAX] = s.gpr[RCX];
}
void Malloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX], PesHeap::kMinAlign); }
void Calloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX] * s.gpr[RDX], PesHeap::kMinAlign); }
void Realloc(PesState& s) { s.gpr[RAX] = g_heap.Resize(s.gpr[RCX], s.gpr[RDX]); }
void AlignedMalloc(PesState& s) { s.gpr[RAX] = g_heap.Alloc(s.gpr[RCX], s.gpr[RDX]); }
void FreeBlock(PesState& s) { g_heap.Free(s.gpr[RCX]); }
template <double (*F)(double)>
void Real(PesState& s) { s.set_x_f64(0, F(s.x_f64(0))); }
template <float (*F)(float)>
void Single(PesState& s) { s.set_x_f32(0, F(s.x_f32(0))); }
void Fmod(PesState& s) { s.set_x_f64(0, std::fmod(s.x_f64(0), s.x_f64(1))); }
// GetSystemMetrics: PES asks it only yes-or-no things (mouse buttons swapped, a remote session, the Windows edition); none holds here.
void NoSuchThing(PesState& s) { s.gpr[RAX] = 0; }
void Strtol(PesState& s) {
  char* end;
  const long long v = std::strtoll(Text(s.gpr[RCX]), &end, int(uint32_t(s.gpr[R8])));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
  s.gpr[RAX] = uint32_t(std::clamp<long long>(v, INT32_MIN, INT32_MAX));
}
void Strtoul(PesState& s) {
  char* end;
  const unsigned long long v = std::strtoull(Text(s.gpr[RCX]), &end, int(uint32_t(s.gpr[R8])));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
  s.gpr[RAX] = uint32_t(std::min<unsigned long long>(v, UINT32_MAX));
}
void Strtod(PesState& s) {  // strtold is the same on Windows
  char* end;
  s.set_x_f64(0, std::strtod(Text(s.gpr[RCX]), &end));
  if (s.gpr[RDX]) s.wr(s.gpr[RDX], reinterpret_cast<uint64_t>(end), 8);
}
void Tolower(PesState& s) { s.gpr[RAX] = uint32_t(Char(s) >= 'A' && Char(s) <= 'Z' ? Char(s) + ('a' - 'A') : Char(s)); }
void Isspace(PesState& s) { s.gpr[RAX] = Char(s) == ' ' || (Char(s) >= '\t' && Char(s) <= '\r') ? 0x8 : 0; }
void Strchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strchr(Text(s.gpr[RCX]), int(uint32_t(s.gpr[RDX])))); }
void Strrchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strrchr(Text(s.gpr[RCX]), int(uint32_t(s.gpr[RDX])))); }
void Memchr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::memchr(Text(s.gpr[RCX]), int(s.gpr[RDX]), s.gpr[R8])); }
void Strstr(PesState& s) { s.gpr[RAX] = reinterpret_cast<uint64_t>(std::strstr(Text(s.gpr[RCX]), Text(s.gpr[RDX]))); }
void StrtokS(PesState& s) {  // (text or null, delimiters, where it goes on): strtok_r
  s.gpr[RAX] = reinterpret_cast<uint64_t>(::strtok_r(reinterpret_cast<char*>(s.gpr[RCX]), Text(s.gpr[RDX]), reinterpret_cast<char**>(s.gpr[R8])));
}
void Swap16(PesState& s) { s.gpr[RAX] = __builtin_bswap16(uint16_t(s.gpr[RCX])); }
void Swap32(PesState& s) { s.gpr[RAX] = __builtin_bswap32(uint32_t(s.gpr[RCX])); }
void Swap64(PesState& s) { s.gpr[RAX] = __builtin_bswap64(s.gpr[RCX]); }
// The solver of a stadium's light takes the time it needs, for a statistic.
constexpr uint64_t kCounterRate = 10000000;  // Windows' own on today's machines: 10 MHz
void CounterRate(PesState& s) { std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), &kCounterRate, sizeof kCounterRate), s.gpr[RAX] = 1; }
void Counter(PesState& s) {
  using Tick = std::chrono::duration<uint64_t, std::ratio<1, kCounterRate>>;
  const uint64_t ticks = std::chrono::duration_cast<Tick>(std::chrono::steady_clock::now().time_since_epoch()).count();
  std::memcpy(reinterpret_cast<void*>(s.gpr[RCX]), &ticks, sizeof ticks), s.gpr[RAX] = 1;
}
// _controlfp(new, mask) for what the solver asks of it: numbers too small for a normal exponent count as zero, and back.
void ControlFloats(PesState& s) {
  constexpr uint32_t kSmallMask = 0x3000000, kSmallAsZero = 0x1000000, kBoth = 0x8040;  // MXCSR's "flush to zero" and "denormals are zero"
  const uint32_t before = _mm_getcsr(), wanted = uint32_t(s.gpr[RCX]), mask = uint32_t(s.gpr[RDX]);
  if (mask & kSmallMask) _mm_setcsr((wanted & kSmallMask) == kSmallAsZero ? before | kBoth : before & ~kBoth);
  s.gpr[RAX] = (before & kBoth) == kBoth ? kSmallAsZero : 0;
}
void Finite(PesState& s) {
  double v;
  std::memcpy(&v, s.xmm[0], sizeof v), s.gpr[RAX] = std::isfinite(v);
}
constexpr struct { uint64_t slot; void (*model)(PesState&); } kRuntime[] = {
    {0x14252F428, CounterRate}, {0x14252F430, Counter}, {0x1425301D0, Finite}, {0x142530350, ControlFloats},  // the light's solver
    {0x142530708, Swap16}, {0x142530700, Swap32}, {0x142530710, Swap64},  // the big-endian menu movies
    {0x142530118, Malloc}, {0x142530148, Calloc}, {0x142530110, Realloc}, {0x142530120, AlignedMalloc}, {0x142530108, FreeBlock},
    {0x142530128, FreeBlock}, {0x142530268, Fmod}, {0x142530190, Single<std::round>}, {0x1425301B0, Single<std::log10>},
    {0x142530258, Single<std::exp>}, {0x1425302C0, Real<std::log10>}, {0x1425302C8, Real<std::exp>}, {0x1425302E8, Real<std::log>},
    {0x1425302B8, Real<std::sin>}, {0x1425302D8, Real<std::cos>}, {0x1425302A0, Real<std::tan>}, {0x1425300A0, Strtol}, {0x142530098, Strtoul},
    {0x14252FC90, NoSuchThing},
    {0x1425305C0, Tolower}, {0x142530628, Isspace}, {0x14252FD60, Strchr}, {0x14252FD58, Strrchr}, {0x14252FDA8, Strstr}, {0x14252FDC8, Memchr}, {0x142530670, StrtokS}, {0x15B9606C0, StrtokS},
    {0x142530070, Atol},   {0x142530090, Strtod},   {0x15B960100, Strtod},     {0x1425300B0, Atof},     {0x142530158, FreeLocale}, {0x142530160, CreateLocale},
    {0x142530198, Fmodf},  {0x1425301E0, Pow},  {0x142530248, Ceil},     {0x142530260, Floor},      {0x1425305A0, Strcmp},
    {0x1425305B0, Isdigit}, {0x1425305B8, Isalpha}, {0x142530608, Iscntrl},
    {0x14252F390, Sleep},  {0x15B960E20, Sleep}, {0x15B960F00, Chkstk}, 
    {0x142530250, Modf}, {0x15B960300, Modf}, {0x142530210, Frexp}, {0x15B9602D0, Frexp}, {0x142530220, Ldexp}, {0x15B9602D8, Ldexp}, {0x142530188, OfFloat<::cbrtf>}, {0x15B960268, OfFloat<::cbrtf>}, {0x1425301F8, OfFloat<::tanf>}, {0x15B960350, OfFloat<::tanf>}, {0x142530208, OfFloat<::cosf>}, {0x15B960288, OfFloat<::cosf>}, {0x142530218, OfFloat<::sinf>}, {0x15B960328, OfFloat<::sinf>}, {0x142530228, OfFloat<::acosf>}, {0x15B960230, OfFloat<::acosf>}, {0x142530230, OfFloat<::asinf>}, {0x15B960240, OfFloat<::asinf>}, {0x142530240, OfFloat<::atanf>}, {0x15B960260, OfFloat<::atanf>}, {0x142530278, OfFloat<::logf>}, {0x15B9602F8, OfFloat<::logf>}, {0x142530238, OfFloats<::atan2f>}, {0x15B960258, OfFloats<::atan2f>}, {0x142530290, OfFloats<::powf>}, {0x15B960310, OfFloats<::powf>}, {0x1425301A0, OfDouble<::fabs>}, {0x15B9602A8, OfDouble<::fabs>}, {0x142530270, OfDouble<::acos>}, {0x15B960228, OfDouble<::acos>}, {0x142530280, OfDouble<::asin>}, {0x15B960238, OfDouble<::asin>}, {0x142530288, OfDouble<::atan>}, {0x15B960248, OfDouble<::atan>}, {0x142530298, OfDouble<::tanh>}, {0x15B960358, OfDouble<::tanh>}, {0x1425302B0, OfDouble<::sinh>}, {0x15B960330, OfDouble<::sinh>}, {0x1425302D0, OfDouble<::cosh>}, {0x15B960290, OfDouble<::cosh>},
    {0x1425306F8, Qsort}, {0x15B960768, Qsort}, 
    {0x1425305C8, StrncpyS}, {0x15B9606A0, StrncpyS}, {0x1425305D0, StrncatS}, {0x15B960688, StrncatS}, {0x142530658, StrcatS}, {0x15B960650, StrcatS}, {0x142530630, Strncpy}, {0x15B960698, Strncpy}, {0x142530668, Strncat}, {0x15B960680, Strncat}, {0x142530648, Strnlen}, {0x15B9606A8, Strnlen}, {0x142530678, Strspn}, {0x15B9606B8, Strspn}, {0x142530640, Strcspn}, {0x15B960670, Strcspn}, {0x142530618, Strpbrk}, {0x15B9606B0, Strpbrk}, {0x142530588, Stricmp}, {0x15B9605E0, Stricmp}, {0x142530590, Strnicmp}, {0x15B9605E8, Strnicmp}, {0x142530680, Wcslen}, {0x15B9606E0, Wcslen},
    {0x1425305F8, Isupper}, {0x15B960640, Isupper}, {0x142530688, Islower}, {0x15B960628, Islower}, {0x142530610, Isalnum}, {0x15B960608, Isalnum}, {0x1425305E0, Ispunct}, {0x15B960630, Ispunct}, {0x1425305F0, Isxdigit}, {0x15B960648, Isxdigit},
    {0x14252FA10, MakeStreambuf}, {0x15B960F98, MakeStreambuf}, {0x14252F940, MakeOstream}, {0x15B960F90, MakeOstream}, {0x14252FAC8, MakeIostream}, {0x14252FAB0, Unmake}, {0x14252F990, Setw}, {0x14252F918, PutNumber<int32_t>}, {0x14252F948, Unmake}, {0x15B960F78, Unmake}, {0x14252FA08, Unmake}, {0x15B960FD8, Unmake}, {0x14252F930, Unmake}, {0x15B960FD0, Unmake}, {0x14252F968, Unmake}, {0x15B960FB8, Unmake},
    {0x14252F9F0, Sputc}, {0x15B961240, Sputc}, {0x14252F8D8, Sputn}, {0x15B9612A8, Sputn}, {0x14252F958, Setstate}, {0x15B961218, Setstate}, {0x14252FA48, No}, {0x15B961280, No}, {0x14252F7C0, Unmake}, {0x14252F7C8, Unmake}, {0x14252F7D0, Unmake}, {0x15B9610D8, Unmake}, {0x15B961118, Unmake}, {0x15B9611C8, Unmake}, {0x14252F928, Unmake}, {0x15B9610E0, Unmake},
    {0x14252F9E8, ForwardSputn}, {0x15B961248, ForwardSputn}, {0x14252F418, LocalTime}, {0x15B960B20, LocalTime}, {0x14252F338, InitializeLock}, {0x15B960C30, InitializeLock}, {0x14252F210, InitializeLock}, {0x15B960C40, InitializeLock}, {0x14252F1A8, MakeMutex}, {0x15B9609B0, MakeMutex}, {0x14252F1D8, Yes}, {0x15B960E80, Yes}, {0x14252FD70, Memcpy}, {0x14252FD68, Memcpy}, {0x14252FD98, Memset}};  // the table and the packer's copy of it
std::map<uint64_t, void (*)(PesState&)> g_runtime;  // by the address a call reaches: the state's import, or the one the layer was built from

}  // namespace

void ReadRuntimeSlots(const char* image) {
  std::FILE* const exe = std::fopen(image, "rb");
  for (const auto& r : kRuntime) {
    uint64_t built = 0;
    if (!exe || !os::SeekFile(exe, r.slot - kImageBase) || std::fread(&built, sizeof built, 1, exe) != 1) Die("the image lacks an import slot", r.slot);
    g_runtime[built] = g_runtime[At<uint64_t>(r.slot)] = r.model;
  }
  g_runtime[kSetw] = SetWidth;
  std::fclose(exe);
}

void (*RuntimeModel(uint64_t va))(PesState&) {
  const auto runtime = g_runtime.find(va);
  return runtime != g_runtime.end() ? runtime->second : nullptr;
}
