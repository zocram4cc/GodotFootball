// The C++ library's text streams (MSVCP140), as far as PES makes and unmakes one.
#pragma once
#include <cstdint>

#include "pes_state.hpp"

// std::setw: PES calls the function in the pair it gets back, (ios, value). The slot's own address stands for that function: nothing
// else is ever called there.
constexpr uint64_t kSetw = 0x14252F990;

void MakeStreambuf(PesState& s);
void MakeOstream(PesState& s);
void MakeIostream(PesState& s);
void Unmake(PesState& s);
void Sputc(PesState& s);
void Sputn(PesState& s);
void ForwardSputn(PesState& s);
void Setstate(PesState& s);
void Setw(PesState& s);
void SetWidth(PesState& s);
template <class Number>
void PutNumber(PesState& s);
void PutBool(PesState& s);
void PutByStream(PesState& s);
void PutByIos(PesState& s);
