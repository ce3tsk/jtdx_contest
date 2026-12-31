/* CE3TSK 2026-12-30: the network's arithmetic, ONE TEXT for every processor. ft8nn_any.c compiles it with the
   instructions every x86-64 (SSE2) or 64-bit ARM (NEON) processor has, ft8nn_avx2.c with AVX2 and FMA; which one runs
   is chosen in ft8nn.c. The vectors are the compiler's own (gcc, clang), so there is no instruction written here.
   Everything is static but the one table at the end: nothing compiled for AVX2 can be called by other code. */
#include "ft8nn.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef float   vf  __attribute__((vector_size(NN_VB)));
typedef int     vi  __attribute__((vector_size(NN_VB)));
enum { VL=NN_VB/4, NR=2*VL, MR=6 };
#define IN static inline __attribute__((always_inline))
IN vf  ld(const float *p) { vf v; memcpy(&v,p,sizeof v); return v; }         /* any address */
IN void st(float *p, vf v) { memcpy(p,&v,sizeof v); }
IN vf  all(float x) { return x-(vf){0}; }
IN vf  pick(vi m, vf a, vf b) { return (vf)((m&(vi)a)|(~m&(vi)b)); }

/* a matrix b(k,m) in panels of NR columns, the last one filled with noughts */
static void pack(const float *b, int k, int m, float *p)
{
  for (int j=0; j<m; j+=NR) for (int i=0; i<k; i++) for (int q=0; q<NR; q++) *p++ = j+q<m ? b[i*m+j+q] : 0.f;
}

/* mr rows of a times one panel */
IN void kern(int mr, int k, const float *a, int lda, const float *p, const float *bias, float *c, int ldc)
{
  vf s[MR][2];
  for (int r=0; r<mr; r++) { s[r][0]=bias?ld(bias):all(0.f); s[r][1]=bias?ld(bias+VL):all(0.f); }
  for (int i=0; i<k; i++, p+=NR) {
    const vf u=ld(p), v=ld(p+VL);
#ifndef __clang__
#pragma GCC unroll 6
#endif
    for (int r=0; r<mr; r++) { const vf x=all(a[r*lda+i]); s[r][0]+=x*u; s[r][1]+=x*v; }
  }
  for (int r=0; r<mr; r++) { st(c+r*ldc,s[r][0]); st(c+r*ldc+VL,s[r][1]); }
}

/* c(n,m) = a(n,k) b(k,m) + bias(m). c's rows need room for m rounded up to NR, and so does the bias. */
static void mul(int n, int k, int m, const float *a, int lda, const float *p, const float *bias, float *c, int ldc)
{
  for (int j=0; j<m; j+=NR, p+=(size_t)k*NR) {
    const float *b = bias ? bias+j : 0;
    int i=0;
    for (; i+MR<=n; i+=MR) kern(MR,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc);
    switch (n-i) {
      case 5: kern(5,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc); break;
      case 4: kern(4,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc); break;
      case 3: kern(3,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc); break;
      case 2: kern(2,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc); break;
      case 1: kern(1,k,a+i*lda,lda,p,b,c+i*ldc+j,ldc); break;
    }
  }
}

/* e**x for x <= 0, below -87 as at -87 */
IN vf expneg(vf x)
{
  const vf big=all(12582912.f);                                              /* 1.5*2**23: rounds to a whole number */
  x=pick(x>all(-87.f),x,all(-87.f));
  const vf t=x*all(1.44269504f)+big, n=t-big;
  const vf r=(x-n*all(0.693359375f))+n*all(2.12194440e-4f);
  vf p=all(1.f/720)*r+all(1.f/120); p=p*r+all(1.f/24); p=p*r+all(1.f/6); p=p*r+all(.5f); p=p*r+all(1.f); p=p*r+all(1.f);
  return p*(vf)((((vi)t-(vi)big)+127)<<23);
}

/* x (1+erf(x/sqrt 2))/2, by Abramowitz and Stegun 7.1.26 (1.5e-7); n a multiple of VL */
static void gelu(float *x, int n)
{
  for (int i=0; i<n; i+=VL) {
    const vf v=ld(x+i), a=(vf)((vi)v&0x7fffffff)*all(0.70710678f), t=all(1.f)/(all(1.f)+all(0.3275911f)*a);
    vf p=all(1.061405429f)*t+all(-1.453152027f); p=p*t+all(1.421413741f); p=p*t+all(-0.284496736f); p=p*t+all(0.254829592f);
    const vf g=v*all(.5f)*p*t*expneg(-a*a);
    st(x+i,pick(v>all(0.f),v-g,g));
  }
}

/* each row to mean 0 and variance 1, then weight and bias */
static void norm(const float *x, int rows, const float *w, const float *b, float *y)
{
  for (; rows--; x+=NN_D, y+=NN_D) {
    vf s=all(0.f), q=all(0.f); float m=0.f, v=0.f;
    for (int i=0; i<NN_D; i+=VL) s+=ld(x+i);
    for (int i=0; i<VL; i++) m+=s[i];
    const vf mean=all(m/NN_D);
    for (int i=0; i<NN_D; i+=VL) { const vf d=ld(x+i)-mean; q+=d*d; }
    for (int i=0; i<VL; i++) v+=q[i];
    const vf r=all(1.f/sqrtf(v/NN_D+1e-5f));
    for (int i=0; i<NN_D; i+=VL) st(y+i,(ld(x+i)-mean)*r*ld(w+i)+ld(b+i));
  }
}

static void add(float *x, const float *y, int n) { for (int i=0; i<n; i+=VL) st(x+i,ld(x+i)+ld(y+i)); }

/* the attention of one head: q, k and v are columns of the rows of qkv, y the head's columns of the result */
enum { NC=(NN_SYM+NR-1)/NR*NR };
static void head(const float *q, float *y, float *att, float *p)
{
  const float *k=q+NN_D, *v=k+NN_D, scale=1.f/sqrtf((float)NN_HD);
  float *o=p;
  for (int j=0; j<NN_SYM; j+=NR) for (int t=0; t<NN_HD; t++) for (int c=0; c<NR; c++) *o++ = j+c<NN_SYM ? k[(j+c)*3*NN_D+t]*scale : 0.f;
  mul(NN_SYM,NN_HD,NN_SYM,q,3*NN_D,p,0,att,NC);
  for (int i=0; i<NN_SYM; i++) {
    float *a=att+i*NC, sum=0.f, top;
    vf m=all(-1e30f), s=all(0.f);
    for (int c=NN_SYM; c<NC; c++) a[c]=-1e30f;
    for (int c=0; c<NC; c+=VL) { const vf x=ld(a+c); m=pick(x>m,x,m); }
    top=m[0]; for (int c=1; c<VL; c++) if (m[c]>top) top=m[c];
    for (int c=0; c<NC; c+=VL) { const vf e=expneg(ld(a+c)-all(top)); st(a+c,e); s+=e; }
    for (int c=0; c<VL; c++) sum+=s[c];
    for (int c=0; c<NC; c+=VL) st(a+c,ld(a+c)*all(1.f/sum));
  }
  o=p;
  for (int j=0; j<NN_HD; j+=NR) for (int t=0; t<NN_SYM; t++, o+=NR) memcpy(o,v+t*3*NN_D+j,NR*sizeof(float));
  mul(NN_SYM,NN_SYM,NN_HD,att,NC,p,0,y,NN_D);
}

/* the k-th smallest of n values that are not negative; as whole numbers they have the same order, and one that is no
   number cannot lead it astray */
static float kth(int *a, int n, int k)
{
  int lo=0, hi=n-1; float f;
  while (lo<hi) {
    const int x=a[(lo+hi)/2]; int i=lo, j=hi;
    do { while (a[i]<x) i++; while (x<a[j]) j--; if (i<=j) { const int t=a[i]; a[i++]=a[j]; a[j--]=t; } } while (i<=j);
    if (k<=j) hi=j; else if (k>=i) lo=i; else break;
  }
  memcpy(&f,a+k,4); return f;
}

/* seg: a row a symbol, the real parts of its 32 samples and then the imaginary ones */
static int run(const ft8nn_net *n, const float *seg, float *llr)
{
  enum { NX=(NN_SYM+4)*NN_D, NT=NN_SYM*NN_D, NW=NN_SYM*NN_F };
  char *room=calloc((2*NX+NT+NW+NN_SYM*NC+NC*NN_SYM+NN_DATA*NR)*sizeof(float)+64,1);
  if (!room) return 0;
  float *mem=(float*)(room+(64-((uintptr_t)room&63)));
  /* two empty rows on either side of x and u, for the convolutions */
  float *x=mem+2*NN_D, *u=mem+NX+2*NN_D, *t=mem+2*NX, *w=t+NT, *att=w+NW, *p=att+NN_SYM*NC, *o=p+NC*NN_SYM;

  /* the half-tone bins of each symbol; their middle power is made 1 */
  mul(NN_SYM,64,NN_IN,seg,64,n->dft,0,w,NN_IN+NR);
  int pw[NN_SYM*NN_IN/2];
  for (int s=0; s<NN_SYM; s++) for (int q=0; q<NN_IN/2; q++) {
    const float re=w[s*(NN_IN+NR)+q], im=w[s*(NN_IN+NR)+NN_IN/2+q], z=re*re+im*im; memcpy(pw+s*NN_IN/2+q,&z,4); }
  const float mid=kth(pw,NN_SYM*NN_IN/2,(NN_SYM*NN_IN/2-1)/2), g=1.f/sqrtf(mid>1e-6f?mid:1e-6f);
  for (int i=0; i<NN_SYM*(NN_IN+NR); i++) w[i]*=g;

  mul(NN_SYM,NN_IN,NN_D,w,NN_IN+NR,n->inp,n->inpb,x,NN_D);
  add(x,n->pos,NT);
  /* a convolution over five symbols is a product with rows of five symbols, each a symbol after the one before */
  mul(NN_SYM,5*NN_D,NN_D,x-2*NN_D,NN_D,n->conv[0],n->convb[0],u,NN_D); gelu(u,NT);
  mul(NN_SYM,5*NN_D,NN_D,u-2*NN_D,NN_D,n->conv[1],n->convb[1],t,NN_D); gelu(t,NT);
  add(x,t,NT);
  for (int l=0; l<NN_L; l++) {
    norm(x,NN_SYM,n->n1w[l],n->n1b[l],t);
    mul(NN_SYM,NN_D,3*NN_D,t,NN_D,n->qkv[l],n->qkvb[l],w,3*NN_D);
    for (int h=0; h<NN_H; h++) head(w+h*NN_HD,t+h*NN_HD,att,p);
    mul(NN_SYM,NN_D,NN_D,t,NN_D,n->proj[l],n->projb[l],u,NN_D); add(x,u,NT);
    norm(x,NN_SYM,n->n2w[l],n->n2b[l],t);
    mul(NN_SYM,NN_D,NN_F,t,NN_D,n->up[l],n->upb[l],w,NN_F); gelu(w,NW);
    mul(NN_SYM,NN_F,NN_D,w,NN_F,n->down[l],n->downb[l],u,NN_D); add(x,u,NT);
  }
  /* the data symbols between the Costas arrays */
  static const int first[NN_RUNS]=NN_STARTS;
  for (int r=0; r<NN_RUNS; r++) norm(x+first[r]*NN_D,NN_RUN,n->nw,n->nb,t+r*NN_RUN*NN_D);
  mul(NN_DATA,NN_D,NN_BITS,t,NN_D,n->out,0,o,NR);
  for (int s=0; s<NN_DATA; s++) for (int b=0; b<NN_BITS; b++) llr[NN_BITS*s+b]=o[s*NR+b]+n->outb[b];
  free(room);
  return 1;
}

const ft8nn_cpu NN_NAME={NR,pack,run};
