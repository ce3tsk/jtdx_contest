/* CE3TSK 2026-12-30 (TODO.md 3.-447): the neural soft demodulator of FT8, computed by our own code (ft8nn.c). */
#ifndef FT8NN_H
#define FT8NN_H
enum { NN_SYM=79, NN_D=128, NN_H=4, NN_HD=NN_D/NN_H, NN_F=384, NN_L=4, NN_IN=48, NN_DATA=58, NN_WEIGHTS=842627 };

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
   (lib/ft8nn_mod.f90). A second call finds it ready. */
int ft8nn_ready(void);
/* 174 likelihoods, log P(1)/P(0), of the signal whose first symbol starts at c[ibest] of a 200 S/s baseband of n complex samples
   with its lowest tone at 0 + df Hz. From any thread. 0: not ready, or no memory. */
int ft8nn_llr(const float *c, int n, int ibest, float df, float *llr);
/* "any", "avx2", or "none" before ft8nn_ready */
const char *ft8nn_routines(void);
#endif
