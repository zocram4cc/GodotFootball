// The C runtime and Windows calls the layer has no model for: rcx, rdx or xmm0, xmm1 in, rax or xmm0 out. The table of them by
// the imports' names stands at the end.
#include <xmmintrin.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <string>

#include "pes_match_heap.hpp"
#include "pes_match_process.hpp"
#include "pes_match_program.hpp"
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
  timespec now;
  clock_gettime(CLOCK_REALTIME, &now);
  tm t;
  localtime_r(&now.tv_sec, &t);
  constexpr int kFirstYear = 1900;
  constexpr long kNsPerMs = 1'000'000;
  const uint16_t fields[] = {uint16_t(t.tm_year + kFirstYear), uint16_t(t.tm_mon + 1), uint16_t(t.tm_wday), uint16_t(t.tm_mday),
                             uint16_t(t.tm_hour), uint16_t(t.tm_min), uint16_t(t.tm_sec), uint16_t(now.tv_nsec / kNsPerMs)};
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
  timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  const uint64_t ticks = uint64_t(now.tv_sec) * kCounterRate + uint64_t(now.tv_nsec) / (1000000000 / kCounterRate);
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
constexpr struct { std::string_view name; void (*model)(PesState&); } kRuntime[] = {
    {"QueryPerformanceFrequency", CounterRate}, {"QueryPerformanceCounter", Counter}, {"_finite", Finite}, {"_controlfp", ControlFloats},  // the light's solver
    {"_byteswap_ushort", Swap16}, {"_byteswap_ulong", Swap32}, {"_byteswap_uint64", Swap64},  // the big-endian menu movies
    {"malloc", Malloc}, {"calloc", Calloc}, {"realloc", Realloc}, {"_aligned_malloc", AlignedMalloc}, {"free", FreeBlock}, {"_aligned_free", FreeBlock}, {"fmod", Fmod}, {"roundf", Single<std::round>},
    {"log10f", Single<std::log10>}, {"expf", Single<std::exp>}, {"log10", Real<std::log10>}, {"exp", Real<std::exp>}, {"log", Real<std::log>},
    {"sin", Real<std::sin>}, {"cos", Real<std::cos>}, {"tan", Real<std::tan>}, {"strtol", Strtol}, {"strtoul", Strtoul}, {"GetSystemMetrics", NoSuchThing},
    {"tolower", Tolower}, {"isspace", Isspace}, {"strchr", Strchr}, {"strrchr", Strrchr}, {"strstr", Strstr}, {"memchr", Memchr}, {"strtok_s", StrtokS},
    {"atoi", Atol}, {"atol", Atol}, {"strtod", Strtod}, {"atof", Atof}, {"_free_locale", FreeLocale}, {"_create_locale", CreateLocale}, {"fmodf", Fmodf}, {"pow", Pow},
    {"ceil", Ceil}, {"floor", Floor}, {"strcmp", Strcmp}, {"isdigit", Isdigit}, {"isalpha", Isalpha}, {"iscntrl", Iscntrl}, {"Sleep", Sleep},
    {"__chkstk", Chkstk}, {"modf", Modf}, {"frexp", Frexp}, {"ldexp", Ldexp}, {"cbrtf", OfFloat<::cbrtf>}, {"tanf", OfFloat<::tanf>},
    {"cosf", OfFloat<::cosf>}, {"sinf", OfFloat<::sinf>}, {"acosf", OfFloat<::acosf>}, {"asinf", OfFloat<::asinf>}, {"atanf", OfFloat<::atanf>},
    {"logf", OfFloat<::logf>}, {"atan2f", OfFloats<::atan2f>}, {"powf", OfFloats<::powf>}, {"fabs", OfDouble<::fabs>}, {"acos", OfDouble<::acos>},
    {"asin", OfDouble<::asin>}, {"atan", OfDouble<::atan>}, {"tanh", OfDouble<::tanh>}, {"sinh", OfDouble<::sinh>}, {"cosh", OfDouble<::cosh>},
    {"qsort", Qsort}, {"strncpy_s", StrncpyS}, {"strncat_s", StrncatS}, {"strcat_s", StrcatS}, {"strncpy", Strncpy}, {"strncat", Strncat},
    {"strnlen", Strnlen}, {"strspn", Strspn}, {"strcspn", Strcspn}, {"strpbrk", Strpbrk}, {"_stricmp", Stricmp}, {"_strnicmp", Strnicmp}, {"wcslen", Wcslen},
    {"isupper", Isupper}, {"islower", Islower}, {"isalnum", Isalnum}, {"ispunct", Ispunct}, {"isxdigit", Isxdigit},
    // PES's C++ streams
    {"??0?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAA@XZ", MakeStreambuf},
    {"??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z", MakeOstream},
    {"??0?$basic_iostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@@Z", MakeIostream},
    {"??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ", Unmake}, {"?setw@std@@YA?AU?$_Smanip@_J@1@_J@Z", Setw},
    {"??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z", PutNumber}, {"??0?$basic_ios@DU?$char_traits@D@std@@@std@@IEAA@XZ", Unmake},
    {"??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAA@XZ", Unmake}, {"??1?$basic_ostream@DU?$char_traits@D@std@@@std@@UEAA@XZ", Unmake},
    {"??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ", Unmake}, {"?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHD@Z", Sputc},
    {"?xsputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEBD_J@Z", Sputn},
    {"?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z", Setstate}, {"?uncaught_exception@std@@YA_NXZ", No},
    {"?imbue@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAXAEBVlocale@2@@Z", Unmake},
    {"?_Unlock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ", Unmake}, {"?_Lock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ", Unmake},
    {"?_Osfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ", Unmake},
    {"?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEBD_J@Z", ForwardSputn}, {"GetLocalTime", LocalTime},
    {"InitializeCriticalSection", InitializeLock}, {"InitializeCriticalSectionEx", InitializeLock}, {"CreateMutexW", MakeMutex},
    {"TryEnterCriticalSection", Yes}, {"memcpy", Memcpy}, {"memmove", Memcpy}, {"memset", Memset}};
std::map<uint64_t, void (*)(PesState&)> g_runtime;  // by the address a call reaches
std::map<uint64_t, std::string> g_imported;          // every address that stands for an import, with its name

}  // namespace

void BindRuntime() {
  std::map<std::string_view, void (*)(PesState&)> models;
  for (const auto& r : kRuntime) models.emplace(r.name, r.model);
  for (Import& i : BindImports()) {
    if (const auto model = models.find(i.name); model != models.end()) g_runtime[i.address] = model->second;
    g_imported[i.address] = std::move(i.name);
  }
  g_runtime[kSetw] = SetWidth;
}

std::string_view ImportName(uint64_t va) {
  const auto import = g_imported.find(va);
  return import != g_imported.end() ? std::string_view(import->second) : std::string_view();
}

void (*RuntimeModel(uint64_t va))(PesState&) {
  const auto runtime = g_runtime.find(va);
  return runtime != g_runtime.end() ? runtime->second : nullptr;
}
