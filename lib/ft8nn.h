/* CE3TSK 2026-12-30 (TODO.md 3.-447): the neural soft demodulator of FT8, computed by our own code (ft8nn.c).
   2026-12-31 (TODO.md 3.-448): and of FT4 and FT2 - the same text compiled once more, with NN_FT4 set (ft4nn*.c): the sizes of that
   mode, and every name with a 4. FT2 is FT4 here: lib/ft4b.f90 gets its signals stretched to FT4's. */
#ifndef FT8NN_H
#define FT8NN_H
enum { NN_D=128, NN_H=4, NN_HD=NN_D/NN_H, NN_F=384, NN_L=4 };
/* symbols; numbers in, two for each half tone, and the lowest of them; bits a symbol; the runs of 29 data symbols between the Costas
   arrays and where they start; samples a second */
#ifdef NN_FT4
enum { NN_SYM=103, NN_IN=24, NN_LOW=-2, NN_BITS=2, NN_RUNS=3, NN_WEIGHTS=842498 };
#define NN_STARTS {4,37,70}
#define NN_RATE (12000./18)
#define ft8nn_net      ft4nn_net
#define ft8nn_cpu      ft4nn_cpu
#define ft8nn_any      ft4nn_any
#define ft8nn_avx2     ft4nn_avx2
#define ft8nn_ready    ft4nn_ready
#define ft8nn_llr      ft4nn_llr
#define ft8nn_routines ft4nn_routines
#define ft8nn_weights  ft4nn_weights
#else
enum { NN_SYM=79, NN_IN=48, NN_LOW=-4, NN_BITS=3, NN_RUNS=2, NN_WEIGHTS=842627 };
#define NN_STARTS {7,43}
#define NN_RATE 200.
#endif
enum { NN_RUN=29, NN_DATA=NN_RUNS*NN_RUN };

/* The weights: matrices packed for the processor's routines, the rest as the file has it. */
typedef struct {
  float *dft,*inp,*conv[2],*qkv[NN_L],*proj[NN_L],*up[NN_L],*down[NN_L],*out;
  const float *inpb,*pos,*convb[2],*n1w[NN_L],*n1b[NN_L],*qkvb[NN_L],*projb[NN_L],*n2w[NN_L],*n2b[NN_L],
              *upb[NN_L],*downb[NN_L],*nw,*nb,*outb;
} ft8nn_net;

/* One of these for each kind of processor: ft8nn_run.h compiled for it. */
typedef struct {
  int nr;                                                    /* columns a packed panel has */
  void (*pack)(const float *b, int k, int m, float *p);
  int  (*run)(const ft8nn_net *n, const float *seg, float *llr);
} ft8nn_cpu;
extern const ft8nn_cpu ft8nn_any, ft8nn_avx2;

/* Makes the network ready: 1, or 0 when there is no memory for it. Not thread-safe: called before the decoder's threads
   (lib/ft8nn_mod.f90, lib/ft4nn_mod.f90). A second call finds it ready. */
int ft8nn_ready(void);
/* 174 likelihoods, log P(1)/P(0), of the signal whose first symbol starts at c[ibest] of a baseband of n complex samples, 200 a second
   (FT4 and FT2: 666.67), with its lowest tone at 0 + df Hz. From any thread. 0: not ready, or no memory. */
int ft8nn_llr(const float *c, int n, int ibest, float df, float *llr);
/* "any", "avx2", or "none" before ft8nn_ready */
const char *ft8nn_routines(void);
#endif
