/* CE3TSK 2026-12-30 (TODO.md 3.-447): the neural soft demodulator of FT8, computed by our own code - no library.

   The network takes 24 half-tone bins of each of the 79 symbols and gives the likelihoods of the 174 bits: a linear layer, two
   convolutions over five symbols, four transformer layers of 128 numbers and four heads, a linear layer. The network and its
   weights are taken from UberSDR, GPL v3 (https://github.com/madpsy/ubersdr_wsprd, models/ft8nn-jt9.onnx of commit 88e8f6a);
   they are in lib/ft8nn.weights in the order they are read below (16 bytes of heading, then NN_WEIGHTS little-endian numbers).
   The code is ours, and its results are ONNX Runtime's to about one part in 100,000.

   FT4 and FT2 (2026-12-31, TODO.md 3.-448; lib/ft4nn.c compiles this file for them): 12 half-tone bins of each of 103 symbols, the
   same layers. That network's weights, lib/ft4nn.weights, are our own: trained by us from nothing, on made-up signals alone.

   The weights are part of the program - nothing to install, to find or to lose; CMakeLists.txt checks the file when it configures.
   The arithmetic is in ft8nn_run.h; here are the weights, the choice of the routines, and the signal cut into symbols. */
#include "ft8nn.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define NN_TEXT_(x) #x
#define NN_TEXT(x) NN_TEXT_(x)   /* the name as the compiler has it, FT4's too */
#if defined(__APPLE__)
#define NN_SECTION ".section __TEXT,__const\n"
#define NN_BACK    ".text\n"
#define NN_SYMBOL  "_" NN_TEXT(ft8nn_weights)
#elif defined(_WIN32)
#define NN_SECTION ".section .rdata,\"dr\"\n"
#define NN_BACK    ".text\n"
#if defined(__x86_64__) || defined(__aarch64__)
#define NN_SYMBOL  NN_TEXT(ft8nn_weights)
#else
#define NN_SYMBOL  "_" NN_TEXT(ft8nn_weights)
#endif
#else
#define NN_SECTION ".pushsection .rodata\n"
#define NN_BACK    ".popsection\n"
#define NN_SYMBOL  NN_TEXT(ft8nn_weights)
#endif
__asm__ (NN_SECTION ".globl " NN_SYMBOL "\n.balign 16\n" NN_SYMBOL ":\n.incbin \"" FT8NN_WEIGHTS "\"\n" NN_BACK);
extern const unsigned char ft8nn_weights[16+4*NN_WEIGHTS];

static ft8nn_net net;
static const ft8nn_cpu *cpu;
const char *ft8nn_routines(void) { return !cpu ? "none" : cpu==&ft8nn_any ? "any" : "avx2"; }

/* the numbers one after the other */
static const float *vec(const float **r, int n) { const float *p=*r; *r+=n; return p; }
static float *mat_of(const float *b, int k, int m)
{
  /* on a 64 byte line: a vector that crosses two is read at half the speed. Kept as long as the program runs. */
  char *q=malloc(sizeof(float)*(size_t)k*((m+cpu->nr-1)/cpu->nr*cpu->nr)+64);
  float *p = q ? (float*)(q+(64-((uintptr_t)q&63))) : 0;
  if (p) cpu->pack(b,k,m,p);
  return p;
}
static float *mat(const float **r, int k, int m, int *ok)
{
  float *p=mat_of(vec(r,k*m),k,m);
  if (!p) *ok=0;
  return p;
}

int ft8nn_ready(void)
{
  if (cpu) return 1;
  cpu=&ft8nn_any;
#ifdef FT8NN_AVX2
  /* JTDX_FT8NN_ANY=1 (tests): the routines for any processor on one that has better */
  const char *any=getenv("JTDX_FT8NN_ANY");
  if (!(any && any[0]=='1') && __builtin_cpu_supports("avx2") && __builtin_cpu_supports("fma")) cpu=&ft8nn_avx2;
#endif
  /* the bins of the 64-point transform of 32 samples, from NN_LOW up, over sqrt 32: (re,im) times this is (re,im) */
  enum { Q=NN_IN/2 };
  static float d[64*NN_IN];
  for (int i=0; i<32; i++) for (int q=0; q<Q; q++) {
    const double a=-2*3.14159265358979323846*(((q+NN_LOW)*i)&63)/64, c=cos(a)/sqrt(32.), e=sin(a)/sqrt(32.);
    d[i*NN_IN+q]=c; d[(i+32)*NN_IN+q]=-e; d[i*NN_IN+Q+q]=e; d[(i+32)*NN_IN+Q+q]=c;
  }
  const float *r=(const float*)(ft8nn_weights+16);
  int ok = (net.dft=mat_of(d,64,NN_IN))!=0;
  net.inp=mat(&r,NN_IN,NN_D,&ok); net.inpb=vec(&r,NN_D); net.pos=vec(&r,NN_SYM*NN_D);
  for (int i=0; i<2; i++) { net.conv[i]=mat(&r,5*NN_D,NN_D,&ok); net.convb[i]=vec(&r,NN_D); }
  for (int l=0; l<NN_L; l++) {
    net.n1w[l]=vec(&r,NN_D); net.n1b[l]=vec(&r,NN_D);
    net.qkv[l]=mat(&r,NN_D,3*NN_D,&ok); net.qkvb[l]=vec(&r,3*NN_D);
    net.proj[l]=mat(&r,NN_D,NN_D,&ok); net.projb[l]=vec(&r,NN_D);
    net.n2w[l]=vec(&r,NN_D); net.n2b[l]=vec(&r,NN_D);
    net.up[l]=mat(&r,NN_D,NN_F,&ok); net.upb[l]=vec(&r,NN_F);
    net.down[l]=mat(&r,NN_F,NN_D,&ok); net.downb[l]=vec(&r,NN_D);
  }
  net.nw=vec(&r,NN_D); net.nb=vec(&r,NN_D); net.out=mat(&r,NN_D,NN_BITS,&ok); net.outb=vec(&r,NN_BITS);
  if (!ok) cpu=0;
  return ok;
}

int ft8nn_llr(const float *c, int n, int ibest, float df, float *llr)
{
  float seg[NN_SYM*64];
  if (!cpu) return 0;
  const double w=-2*3.14159265358979323846*df/NN_RATE;
  double cr=cos(w*ibest), ci=sin(w*ibest); const double sr=cos(w), si=sin(w);
  for (int s=0, i=ibest; s<NN_SYM; s++) for (int k=0; k<32; k++, i++) {
    const int in = i>=0 && i<n;
    const double re=in?c[2*i]:0., im=in?c[2*i+1]:0., t=cr*sr-ci*si;
    seg[s*64+k]=re*cr-im*ci; seg[s*64+32+k]=re*ci+im*cr;
    ci=cr*si+ci*sr; cr=t;
  }
  return cpu->run(&net,seg,llr);
}
