// A graphics card that draws nothing, for PES's own start (development builds).
#pragma once

#include <cstdint>

struct PesState;

constexpr uint32_t kFeatureLevel = 0xB000;  // Direct3D 11.0

uint64_t MakeNoSwapChain(const uint32_t (&description)[18]);  // DXGI_SWAP_CHAIN_DESC; answers an IDXGISwapChain
void CreateNoFactory(PesState& s);
void CreateNoDevice(PesState& s);
void (*NoGraphicsMethod(uint64_t va))(PesState&);  // null for any other address
