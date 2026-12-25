#define EACH 1
#define ROUNDS 3000
#define MORE_REGS Launch(s)
struct PesState; namespace pes{ static void Launch(PesState&); }
#define MORE_KICKER(p) More(s,p)
#include <cstdint>
static uint64_t g_rsp=0;
#define WRITTEN {{s.gpr[8],12},{s.gpr[9],12},{s.gpr[2]+0x39,1},{s.gpr[2]+0x110,16},{0x1436F2720,3000},{p,0x3B90}}
#ifndef EACH
#define EACH 1
#endif
#ifndef ROUNDS
#define ROUNDS 3000
#endif
void pes_fn_140A48A10(PesState&); void pes_fn_140A48910(PesState&); void pes_fn_140A48A30(PesState&);
namespace pes{ static void More(PesState&,uint64_t); static void Velocity(uint64_t); }
#ifndef MORE_REGS
#define MORE_REGS Velocity(At<uint64_t>(s.gpr[4]+48)); Set(At<uint64_t>(s.gpr[4]+40),3); Set(At<uint64_t>(s.gpr[4]+56),0.f); Set(At<uint64_t>(s.gpr[4]+64),1.f)
#endif
#include "kicker.inc"
namespace pes{
static void Velocity(uint64_t at){ const float v=(Pick(2)?Rnd(2,16):Rnd(8,36))/54, b=Rnd(0,6.283f), e=Pick(3)?Rnd(-.1f,.2f):Rnd(-.6f,1.2f); Set(at,v*std::cos(e)*std::cos(b)); Set(at+4,v*std::sin(e)); Set(at+8,v*std::cos(e)*std::sin(b)); }
static void More(PesState& s,uint64_t p){
  static const uint16_t clips[]={2480,2484,2625,2626,2629,2494,2592,2685,2545,2197,2428,2436,2579,2563,2564,2594,2643,2474,2477,2617,2554,2082,2122,2146,4243,2092,2113,2179,2183,2000,2900}; Set(p+0xAE0,Pick(4)?At<uint16_t>(p+0xAE0):clips[Pick(31)]);
  static const int8_t acts[]={8,9,10,11,13,14,21,1,2,4,72,72,12}; const uint64_t main=At<uint64_t>(0x1436F3DC8);
  const int me=At<int8_t>(p+0x2458); const uint64_t A=At<uint64_t>(At<uint64_t>(p+0x3AC0)+0x18); const uint64_t L=A+0x22E4C+200*me;
  Set(p+0x20,Rnd(0,360)); Set(p+0xBE4,Rnd(0,360)); Set(p+0x247C,Rnd(-10,370)); Set(p+0x275C,Rnd(0,360)); Set(p+0x2760,Pick(3)?0.f:Rnd(0,1)); Set(p+0x2816,uint8_t(Pick(3)?Pick(60):255));
  for(int k:{0x2480,0x2488}) Set(p+k,Rnd(-.12f,.12f)); Set(p+0x2484,Rnd(-.02f,.02f)); Set(p+0x2BD0,Rnd(0,1)); Set(p+0x32E0,uint32_t(g_rng()&0x7FFFFFFF)); Set(p+0x281C,Pick(2)?Rnd(0,100):0.f); Set(p+0xB1C,Rnd(0,30)); Set(p+0xB04,uint8_t(Pick(4))); Set(p+0xAE4,uint16_t(Pick(80)));
  Set(p+0x2460,uint32_t(At<uint32_t>(p+0x2460)&~(1u<<29))|(Pick(5)?0u:1u<<29)); Set(p+0x2D14,uint8_t((Pick(4)==0)|(Pick(4)==0?32:0))); Set(p+0x2BC8,Rnd(0,360));
  const uint64_t ball=At<uint64_t>(main+0x40); const float v=Pick(2)?Rnd(0,8):Rnd(0,26), d=Rnd(0,6.283f), up=Pick(2)?0:Rnd(-7,7), y=Pick(2)?0.1087f:Rnd(.1f,2.6f);
  Set(ball+0x2948,v*std::cos(d)); Set(ball+0x2950,v*std::sin(d)); Set(ball+0x294C,up); Set(ball+0x2924,uint8_t(Pick(2))); Set(ball+0x2944,BearingOf(std::cos(d),std::sin(d)));
  const float bx=At<float>(p+8)+Rnd(-1,1), bz=At<float>(p+16)+Rnd(-1,1);
  for(int k=0;k<4;++k){ Set(ball+0x88+40*k,bx+k*v*std::cos(d)/54); Set(ball+0x8C+40*k,y+k*up/54); Set(ball+0x90+40*k,bz+k*v*std::sin(d)/54); }
  for(int i=0;i<22;++i){ Set(L+8*i+4,Rnd(0,Pick(2)?6:200)); Set(A+0x23F7C+88*me+4*i,Rnd(0,360)); const uint64_t m=Call<uint64_t>(s,pes_fn_140A48A10,main,i); Set(m+0x554,Rnd(0,360)); const uint64_t I=Call<uint64_t>(s,pes_fn_140A48910,main,i); Set(I+1,acts[Pick(13)]); Set(I+0x3C,uint8_t(Pick(4))); Set(I+0x2C,uint8_t(Pick(70))); }
  const uint64_t m=Call<uint64_t>(s,pes_fn_140A48A10,main,me); Set(m+0x661,uint8_t(Pick(2))); const int o=Pick(5)?Pick(22):255; Set(m+0x610,o); Set(m+0x63C,Rnd(0,.6f)); Set(m+0x658,At<uint32_t>(At<uint64_t>(main+0x270)+0x1198)-Pick(90));
  if(o<22){ const uint64_t i=Call<uint64_t>(s,pes_fn_140A48910,main,o); Set(i+8,uint32_t(Pick(2)?g_rng():0u)); }
  const uint64_t users=At<uint64_t>(main+0x180); const int u=Pick(3); if(u){ Set(users+0x20,uint32_t(me)); Set(users+0xD,uint8_t(Pick(4)==0)); Set(users+0x6B,int8_t(Pick(3))); Set(users+0x6D,uint8_t(Pick(3))); }
  const uint64_t f=At<uint64_t>(main+0x2AA8); (void)f;
} }

namespace pes{ static void Launch(PesState& s){ Velocity(s.gpr[8]); for(int k:{0,4,8}) Set(s.gpr[9]+k,k==8?0.f:Pick(3)?Rnd(-7,7):0.f); Set(s.gpr[2]+0x39,uint8_t(Pick(3)?0:3));
  const uint64_t t=At<uint64_t>(s.gpr[4]+40); const float x=At<float>(s.gpr[1]+8); Set(t,Pick(2)?(x<0?-52.5f:52.5f):Rnd(-55,55)); Set(t+4,Rnd(0,2.4f)); Set(t+8,Pick(2)?Rnd(-3.7f,3.7f):Rnd(-34,34)); } }
