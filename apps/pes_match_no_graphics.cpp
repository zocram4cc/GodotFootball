// A graphics card that draws nothing, for PES's own start: PES sets up its objects around Direct3D 11, and Godot draws.
// Whatever PES creates becomes an empty object of ours that remembers its description; everything else is answered "done".
#include "pes_match_no_graphics.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <new>
#include <utility>

#include "pes_dispatch.hpp"
#include "pes_match_heap.hpp"
#include "pes_match_process.hpp"
#include "pes_match_system.hpp"

namespace {

enum Interface : uint8_t { kFactory, kAdapter, kOutput, kSwapChain, kDevice, kDxgiDevice, kContext, kResource, kOther, kInterfaces };
constexpr int kMethods = 128;                         // more than the largest interface, the context, has
constexpr uint64_t kFirstMethod = 0x6FFE'0000'0000;   // no code there: the addresses NoGraphicsMethod knows
constexpr uint32_t kDone = 0, kNotFound = 0x887A0002, kNoInterface = 0x80004002;  // S_OK, DXGI_ERROR_NOT_FOUND, E_NOINTERFACE

struct Object {
  const uint64_t* methods;
  uint8_t description[64];  // the longest of a resource's: D3D11_TEXTURE2D_DESC has 44 bytes
};

// The tables and the objects lie in PES's heap: a saved state holds them.
const uint64_t* MethodsOf(Interface kind) {
  static const uint64_t* const tables = [] {
    constexpr uint64_t kAll = uint64_t{kInterfaces} * kMethods;
    auto* t = reinterpret_cast<uint64_t*>(g_heap.Alloc(kAll * sizeof(uint64_t), PesHeap::kMinAlign));
    for (uint64_t m = 0; m < kAll; ++m) t[m] = kFirstMethod + m;
    return t;
  }();
  return tables + kind * kMethods;
}

// The n-th argument of a method, the object itself being the first (0).
uint64_t Argument(const PesState& s, int n) {
  constexpr uint64_t kOnStack = 0x08;  // behind the return address; the first four have room there too
  constexpr int kRegisters[] = {RCX, RDX, R8, R9};
  return n < 4 ? s.gpr[kRegisters[n]] : At<uint64_t>(s.gpr[RSP] + kOnStack + uint64_t(n) * 8);
}

uint64_t Make(Interface kind, uint64_t description = 0, size_t bytes = 0) {
  auto* made = new (reinterpret_cast<void*>(g_heap.Alloc(sizeof(Object), PesHeap::kMinAlign))) Object{MethodsOf(kind), {}};
  if (description) std::memcpy(made->description, reinterpret_cast<const void*>(description), bytes);
  return reinterpret_cast<uint64_t>(made);
}

// Methods that hand back a new object: which argument takes it, what it is, and for resources the argument that describes them.
constexpr struct { Interface of; uint8_t method, out; Interface kind; uint8_t described_by, bytes; } kMakers[] = {
    {kFactory, 10, 3, kSwapChain, 2, 64},  // CreateSwapChain
    {kAdapter, 6, 2, kFactory, 0, 0}, {kSwapChain, 6, 2, kFactory, 0, 0}, {kDxgiDevice, 6, 2, kAdapter, 0, 0},  // GetParent
    {kDxgiDevice, 7, 1, kAdapter, 0, 0},  // GetAdapter
    {kSwapChain, 7, 2, kDevice, 0, 0},    // GetDevice
    {kSwapChain, 15, 1, kOutput, 0, 0},   // GetContainingOutput
    {kDevice, 3, 3, kResource, 1, 24},    // CreateBuffer
    {kDevice, 4, 3, kResource, 1, 32},    // CreateTexture1D
    {kDevice, 5, 3, kResource, 1, 44},    // CreateTexture2D
    {kDevice, 6, 3, kResource, 1, 36},    // CreateTexture3D
    {kDevice, 7, 3, kOther, 0, 0}, {kDevice, 8, 3, kOther, 0, 0}, {kDevice, 9, 3, kOther, 0, 0}, {kDevice, 10, 3, kOther, 0, 0},  // views
    {kDevice, 11, 5, kOther, 0, 0},       // CreateInputLayout
    {kDevice, 12, 4, kOther, 0, 0}, {kDevice, 13, 4, kOther, 0, 0}, {kDevice, 14, 9, kOther, 0, 0}, {kDevice, 15, 4, kOther, 0, 0},
    {kDevice, 16, 4, kOther, 0, 0}, {kDevice, 17, 4, kOther, 0, 0}, {kDevice, 18, 4, kOther, 0, 0},  // shaders
    {kDevice, 19, 1, kOther, 0, 0},       // CreateClassLinkage
    {kDevice, 20, 2, kOther, 0, 0}, {kDevice, 21, 2, kOther, 0, 0}, {kDevice, 22, 2, kOther, 0, 0}, {kDevice, 23, 2, kOther, 0, 0},  // states
    {kDevice, 24, 2, kOther, 0, 0}, {kDevice, 25, 2, kOther, 0, 0}, {kDevice, 26, 2, kOther, 0, 0},  // queries
    {kDevice, 27, 2, kContext, 0, 0},     // CreateDeferredContext
    {kDevice, 40, 1, kContext, 0, 0},     // GetImmediateContext
    {kDevice, 43, 1, kContext, 0, 0}, {kDevice, 44, 2, kContext, 0, 0}, {kDevice, 45, 2, kOther, 0, 0}, {kDevice, 46, 2, kOther, 0, 0},
    {kDevice, 47, 7, kOther, 0, 0},       // the same again of Direct3D 11.1, and CreateDeviceContextState
    {kContext, 114, 2, kOther, 0, 0},     // FinishCommandList
    {kResource, 3, 1, kDevice, 0, 0}, {kOther, 3, 1, kDevice, 0, 0}, {kContext, 3, 1, kDevice, 0, 0},  // GetDevice
};

constexpr uint32_t kWidth = 1280, kHeight = 720;  // of the picture nobody sees: `render` is told PES's window size by the settings
constexpr uint32_t kColours = 28;                 // DXGI_FORMAT_R8G8B8A8_UNORM

void DescribeAdapter(uint64_t to, bool longer) {
  constexpr uint32_t kVendor = 0x1414;  // Microsoft's drawing without a card; PES asks for a maker's own library at 0x1002, 0x10DE and 0x8086
  constexpr uint64_t kVendorAt = 0x100, kMemoryAt = 0x110, kMemory = uint64_t{8} << 30, kBytes = 0x130, kLongerBytes = 0x138;
  constexpr char16_t kName[] = u"none";
  std::memset(reinterpret_cast<void*>(to), 0, longer ? kLongerBytes : kBytes);
  std::memcpy(reinterpret_cast<void*>(to), kName, sizeof kName);
  Store(to + kVendorAt, kVendor), Store(to + kMemoryAt, kMemory);
}

// DXGI_MODE_DESC: width, height, 60/1 pictures a second, colours, two orders left open.
void DescribeMode(uint64_t to) {
  const uint32_t mode[] = {kWidth, kHeight, 60, 1, kColours, 0, 0};
  std::memcpy(reinterpret_cast<void*>(to), mode, sizeof mode);
}

uint32_t OneOnly(const PesState& s, Interface kind) {  // Enum...(index, out): there is one
  if (uint32_t(Argument(s, 1)) != 0) return kNotFound;
  Store(Argument(s, 2), Make(kind));
  return kDone;
}

uint32_t Modes(const PesState& s) {  // GetDisplayModeList(format, flags, count, modes)
  const uint64_t count = Argument(s, 3), modes = Argument(s, 4);
  if (modes && At<uint32_t>(count)) DescribeMode(modes);
  Store(count, uint32_t{1});
  return kDone;
}

// ID3D11DeviceContext::Map: memory to write to, which nobody reads. Rows as wide as any texture's, and so long that one place serves all.
uint32_t Map(const PesState& s) {
  constexpr size_t kRoom = size_t{64} << 20;
  constexpr uint32_t kRowBytes = 16384 * 4;
  static uint8_t* const room = new uint8_t[kRoom];
  const uint64_t mapped = Argument(s, 5);
  Store(mapped, reinterpret_cast<uint64_t>(room)), Store(mapped + 8, kRowBytes), Store(mapped + 12, uint32_t(kRoom));
  return kDone;
}

uint32_t BackBuffer(const PesState& s) {  // IDXGISwapChain::GetBuffer(index, which interface, out)
  uint32_t mode[5];  // the chain's description begins with width, height, rate (two numbers), colours
  std::memcpy(mode, reinterpret_cast<const Object*>(Argument(s, 0))->description, sizeof mode);
  const uint32_t description[11] = {mode[0], mode[1], 1, 1, mode[4], 1, 0, 0, 0x20};  // one of everything; drawn to
  Store(Argument(s, 3), Make(kResource, reinterpret_cast<uint64_t>(description), sizeof description));
  return kDone;
}

// QueryInterface(which, out): an object is its own interface and those it extends; the device has its DXGI side besides. By the number's first part.
uint32_t OtherSide(const PesState& s, Interface of) {
  constexpr uint32_t kDxgiDeviceIds[] = {0x54EC77FA, 0x77DB970F};  // IDXGIDevice, IDXGIDevice1
  constexpr uint32_t kOwnIds[] = {0x00000000,                          // IUnknown
                                  0x7B7166EC, 0x770AAE78, 0x2411E7E1, 0x29038F61, 0xAE02EEDB, 0x310D36A0,  // factories, adapters, output, swap chain
                                  0xDB6F6DDB, 0xA04BFB29, 0xC0BFA96C, 0xBB2C6FAA,                          // ID3D11Device, -DeviceContext, each also of 11.1
                                  0xDC8E63F3, 0x48570B85, 0xF8FB5C27, 0x6F15AAF2, 0x037E866E};             // resource, buffer, textures
  const uint32_t which = At<uint32_t>(Argument(s, 1));
  const uint64_t out = Argument(s, 2);
  if (of == kDevice && std::ranges::find(kDxgiDeviceIds, which) != std::end(kDxgiDeviceIds)) return Store(out, Make(kDxgiDevice)), kDone;
  const bool own = std::ranges::find(kOwnIds, which) != std::end(kOwnIds);
  if (!own) std::fprintf(stderr, "boot: no graphics: interface %08x is not there\n", which);
  Store(out, own ? Argument(s, 0) : uint64_t{0});
  return own ? kDone : kNoInterface;
}

uint32_t Answer(PesState& s, Interface of, int method) {
  constexpr int kQueryInterface = 0, kAddRef = 1, kRelease = 2;
  if (method == kQueryInterface) return OtherSide(s, of);
  if (method == kAddRef || method == kRelease) return 1;  // our objects stay
  for (const auto& maker : kMakers)
    if (maker.of == of && maker.method == method) {
      if (const uint64_t out = Argument(s, maker.out)) Store(out, Make(maker.kind, maker.bytes ? Argument(s, maker.described_by) : 0, maker.bytes));
      return kDone;
    }
  const auto is = [&](Interface i, int m) { return of == i && method == m; };
  if (is(kFactory, 7) || is(kFactory, 12)) return OneOnly(s, kAdapter);  // EnumAdapters, EnumAdapters1
  if (is(kFactory, 13)) return 1;                                        // IsCurrent
  if (is(kAdapter, 7)) return OneOnly(s, kOutput);
  if (is(kAdapter, 8) || is(kAdapter, 10)) return DescribeAdapter(Argument(s, 1), method == 10), kDone;
  if (is(kOutput, 8)) return Modes(s);
  if (is(kOutput, 9)) return DescribeMode(Argument(s, 2)), kDone;  // FindClosestMatchingMode
  if (is(kSwapChain, 9)) return BackBuffer(s);
  if (is(kSwapChain, 12)) return DescribeMode(Argument(s, 1)), kDone;  // GetDesc begins with the mode
  if (is(kDevice, 29) || is(kDevice, 30)) return Store(Argument(s, method == 29 ? 2 : 3), method == 29 ? ~uint32_t{0} : uint32_t{1}), kDone;  // all formats; one quality
  if (is(kDevice, 37)) return kFeatureLevel;
  if (is(kContext, 14)) return Map(s);
  if (is(kResource, 10)) {  // GetDesc
    const auto* resource = reinterpret_cast<const Object*>(Argument(s, 0));
    constexpr size_t kLongest = 44;
    std::memcpy(reinterpret_cast<void*>(Argument(s, 1)), resource->description, kLongest);
  }
  return kDone;
}

template <size_t N>
void Method(PesState& s) { s.gpr[RAX] = Answer(s, Interface(N / kMethods), int(N % kMethods)); }

template <size_t... N>
constexpr auto AllMethods(std::index_sequence<N...>) { return std::array<void (*)(PesState&), sizeof...(N)>{Method<N>...}; }

}  // namespace

void (*NoGraphicsMethod(uint64_t va))(PesState&) {
  static constexpr auto methods = AllMethods(std::make_index_sequence<kInterfaces * kMethods>{});
  return va - kFirstMethod < methods.size() ? methods[va - kFirstMethod] : nullptr;
}

uint64_t MakeNoSwapChain(const uint32_t (&description)[18]) { return Make(kSwapChain, reinterpret_cast<uint64_t>(description), sizeof(Object::description)); }

void CreateNoFactory(PesState& s) {  // CreateDXGIFactory1(which interface, out)
  Store(s.gpr[RDX], Make(kFactory));
  s.gpr[RAX] = kDone;
}

// D3D11CreateDevice(adapter, driver, software, flags, levels, how many, version, device, level, context)
void CreateNoDevice(PesState& s) {
  if (const uint64_t device = Argument(s, 7)) Store(device, Make(kDevice));
  if (const uint64_t level = Argument(s, 8)) Store(level, kFeatureLevel);
  if (const uint64_t context = Argument(s, 9)) Store(context, Make(kContext));
  s.gpr[RAX] = kDone;
}
