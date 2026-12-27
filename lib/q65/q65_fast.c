// CE3TSK 2026-12-26 (Q65_PLAN.md 8s, decision 44; TODO.md 3.-431): F, the same arithmetic laid out for the
// processor - the code's decoding by belief propagation.
//
// Nico Palermo IV3NWV's decoder of the Q-ary repeat-accumulate code (qracodes.c: qra_extrinsic) passes messages
// of 64 probabilities between the code's variables and checks, up to a hundred rounds an attempt, and most
// attempts of a period fail and run all of them. Three quarters of the decoder's time are three small routines
// over those 64 numbers - a Walsh-Hadamard transform (npfwht.c), a product and a normalisation (pdmath.c) -
// written out number by number and called through a table, tens of millions of times a period. No option of
// the compiler makes it do them several at a time (tried, 2026-12-26: TODO.md 3.-429).
//
// This is that routine once more with THE SAME ARITHMETIC IN THE SAME ORDER - every sum, difference and product
// of WSJT-X's, operand for operand - laid out so that the processor does four numbers at a time, with the
// instructions every x86-64 processor has (SSE2) and every 64-bit ARM processor, Apple's among them, has (NEON):
//   - the transform: its six stages are sums and differences of pairs; the first four pair whole vectors of
//     four, the last two pair numbers inside a vector (a difference is made as the sum with the other operand's
//     sign turned, which is the same to the last bit);
//   - the products: four at a time;
//   - the normalisation: a message's sum is ONE CHAIN of 64 additions, each waiting for the one before, and
//     the order of a sum of floating-point numbers is its last bits - so the order stays, and the chains of
//     eight messages are run beside each other (the messages a variable sends are made from the messages it
//     received and from nothing made in the same round, so they can be made in eights);
//   - the greatest of 64: four at a time. (pd_max begins at nought and passes over a value that is no number;
//     so does this. Which of two noughts of different sign it gives is not WSJT-X's - and the sum it goes into,
//     which begins at +0, is the same with either.)
// What comes of it is WSJT-X's result bit for bit: the return code, the probabilities handed back, and both
// message stores as WSJT-X's routine leaves them - for probabilities that are numbers. One that is no number is
// handed on by every operation it meets, and whose bits such a result carries is the compiler's choice of the
// operands' order: handed one, this routine does nothing and WSJT-X's is called. (Should a sum so small that its
// reciprocal is no number ever arise inside, both ways decide the same - a comparison with it is false in both -
// though its bits may not be the same.) That is not left to reading - with the test's setting
// (jtdxjt9 --q65 -0 fasttest=1) every call is made both ways from the same input, everything compared, a
// difference counted, and WSJT-X's result stands (test/decode/q65add2.sh, F's rows).
//
// WSJT-X's files are not touched for it but for the two lines of q65.c that ask here in front of WSJT-X's own
// call (test/q65_verbatim). Nothing until asked for; since 2026-12-27 both hosts
// of the decoder ask, unless told not to (lib/q65/q65_fast.f90).
// On a processor that is neither an x86-64 nor a 64-bit ARM there is nothing here: q65_fast_have() says 0, F is
// off whatever is asked, and WSJT-X's routine is called (lib/q65/q65_fast.f90). Each of D's threads decodes with a codec of
// its own and may be here at the same time: nothing is kept between calls but the counts.
//
// THE CODEC'S C FILES STAND BY THEMSELVES (2026-12-26, found by test/q65_wsjtx_units.sh): a C program that uses
// the codec and links no Fortran - WSJT-X's own unit test of it - has to link. So what this routine is to do and
// what it counted are kept HERE: lib/q65/q65_fast.f90 sets the one (q65_fast_c_set) and reads the other
// (q65_fast_c_counts), and nothing here asks Fortran. Not set, it is 0: WSJT-X's routine.
#include <stdlib.h>
#include <string.h>

#include "npfwht.h"
#include "pdmath.h"
#include "qracodes.h"
#include "q65_fast.h"

#if defined(__SSE2__) && (defined(__x86_64__) || defined(_M_X64))
#define Q65_FAST_HAVE 1
#include <emmintrin.h>
#elif defined(__aarch64__) && defined(__ARM_NEON) && __BYTE_ORDER__==__ORDER_LITTLE_ENDIAN__
// CE3TSK 2026-12-26 (Q65_PLAN.md 8t; TODO.md 3.-432): 64-bit ARM. THE ROUTINES BELOW ARE ONE TEXT FOR BOTH
// PROCESSORS: the few operations on four numbers they use are given here in NEON's terms under the names they have
// on an x86-64, each doing what that one does, number for number. Two need care:
//   - the greater of two: NEON's own (vmaxq_f32) hands on a value that is no number; the x86-64's gives the SECOND
//     operand whenever the first is not greater. So it is made as a comparison and a choice;
//   - _mm_shuffle_ps is given for the two patterns that are used, both of one vector with itself, and no other.
// A PRODUCT AND A SUM MUST NOT BE FUSED here: on ARM a compiler may do that unasked, across these operations too,
// and it rounds once where WSJT-X's text rounds twice. gcc 13 found nothing to fuse in this file; so that no other
// compiler does, CMakeLists.txt compiles it with -ffp-contract=off.
#define Q65_FAST_HAVE 1
#include <arm_neon.h>
typedef float32x4_t __m128;
#define _MM_SHUFFLE(z,y,x,w)    (((z)<<6)|((y)<<4)|((x)<<2)|(w))
#define _mm_shuffle_ps(a,b,p)   ((p)==_MM_SHUFFLE(3,3,1,1) ? vtrn2q_f32(a,b) : vtrn1q_f32(a,b))   // else (2,2,0,0)
#define _mm_loadu_ps(p)         vld1q_f32(p)
#define _mm_storeu_ps(p,a)      vst1q_f32(p,a)
#define _mm_setzero_ps()        vdupq_n_f32(0.0f)
#define _mm_set1_ps(x)          vdupq_n_f32(x)
#define _mm_add_ps(a,b)         vaddq_f32(a,b)
#define _mm_sub_ps(a,b)         vsubq_f32(a,b)
#define _mm_mul_ps(a,b)         vmulq_f32(a,b)
#define _mm_movelh_ps(a,b)      vcombine_f32(vget_low_f32(a),vget_low_f32(b))
#define _mm_movehl_ps(a,b)      vcombine_f32(vget_high_f32(b),vget_high_f32(a))
#define _mm_xor_ps(a,b)         vreinterpretq_f32_u32(veorq_u32(vreinterpretq_u32_f32(a),vreinterpretq_u32_f32(b)))
#define _mm_castsi128_ps(a)     vreinterpretq_f32_s32(a)
static inline int32x4_t _mm_set_epi32(int d, int c, int b, int a)
{
	const int32_t t[4] = {a,b,c,d};
	return vld1q_s32(t);
}
static inline __m128 _mm_max_ps(__m128 a, __m128 b)
{
	return vbslq_f32(vcgtq_f32(a,b),a,b);
}
#else
#define Q65_FAST_HAVE 0
#endif

// What the routine is to do, set by lib/q65/q65_fast.f90: 0 WSJT-X's routine, 1 this one, 2 both and compared,
// 3 the same with this one's result spoilt by a bit before it is compared (a test of the comparison). And what it
// did: the decodings made here, those made both ways and compared, and of those the ones that were not the same.
static int fast_mode = 0;
static int fast_counts[3] = {0,0,0};

int q65_fast_have(void)
{
	return Q65_FAST_HAVE;
}

void q65_fast_c_set(int mode)
{
	fast_mode = mode;
}

void q65_fast_c_counts(int *made, int *compared, int *differ)
{
	*made = fast_counts[0];
	*compared = fast_counts[1];
	*differ = fast_counts[2];
}

// whether each of n values is a number: not infinite, and not what is no number at all
static int numbers(const float *p, int n)
{
	unsigned int u, other = 0;
	int i;
	for (i=0;i<n;i++) {
		memcpy(&u,p+i,sizeof(u));
		other |= (u & 0x7F800000u)==0x7F800000u;
		}
	return !other;
}

#if Q65_FAST_HAVE

// one more of what was made (0), compared (1), not the same (2) - from D's threads too. (2026-12-26: the compiler's
// own atomic addition, not OpenMP's - Apple's C compiler has no OpenMP and passes over its lines without a word.)
static void counted(int what)
{
	__atomic_fetch_add(&fast_counts[what],1,__ATOMIC_RELAXED);
}

#define ADDRMSG(fp, msgidx)    PD_ROWADDR(fp,qra_M,msgidx)
#define C2VMSG(msgidx)         PD_ROWADDR(qra_c2vmsg,qra_M,msgidx)
#define V2CMSG(msgidx)         PD_ROWADDR(qra_v2cmsg,qra_M,msgidx)
#define MSGPERM(logw)          PD_ROWADDR(qra_pmat,qra_M,logw)

#define NB 8                   // messages normalised beside each other

// np_fwht64: dst may be src
static inline void fwht64(float *dst, const float *src)
{
	__m128 v[16], a, b;
	const __m128 neg_hi  = _mm_castsi128_ps(_mm_set_epi32((int)0x80000000,(int)0x80000000,0,0));
	const __m128 neg_odd = _mm_castsi128_ps(_mm_set_epi32((int)0x80000000,0,(int)0x80000000,0));
	int i, b0;

	for (i=0;i<16;i++) v[i]=_mm_loadu_ps(src+4*i);
	// group 1: [i] and [i+32]
	for (i=0;i<8;i++) { a=v[i]; b=v[i+8]; v[i]=_mm_add_ps(a,b); v[i+8]=_mm_sub_ps(a,b); }
	// group 2: 16 apart
	for (b0=0;b0<16;b0+=8) for (i=0;i<4;i++) { a=v[b0+i]; b=v[b0+i+4]; v[b0+i]=_mm_add_ps(a,b); v[b0+i+4]=_mm_sub_ps(a,b); }
	// group 3: 8 apart
	for (b0=0;b0<16;b0+=4) for (i=0;i<2;i++) { a=v[b0+i]; b=v[b0+i+2]; v[b0+i]=_mm_add_ps(a,b); v[b0+i+2]=_mm_sub_ps(a,b); }
	// group 4: 4 apart
	for (b0=0;b0<16;b0+=2) { a=v[b0]; b=v[b0+1]; v[b0]=_mm_add_ps(a,b); v[b0+1]=_mm_sub_ps(a,b); }
	for (i=0;i<16;i++) {
		// group 5: 2 apart - [x0+x2, x1+x3, x0-x2, x1-x3]
		a=_mm_movelh_ps(v[i],v[i]);
		b=_mm_movehl_ps(v[i],v[i]);
		a=_mm_add_ps(a,_mm_xor_ps(b,neg_hi));
		// group 6: neighbours - [y0+y1, y0-y1, y2+y3, y2-y3]
		b=_mm_shuffle_ps(a,a,_MM_SHUFFLE(3,3,1,1));
		a=_mm_shuffle_ps(a,a,_MM_SHUFFLE(2,2,0,0));
		_mm_storeu_ps(dst+4*i,_mm_add_ps(a,_mm_xor_ps(b,neg_odd)));
		}
}

// pd_imul64
static inline void imul64(float *dst, const float *src)
{
	int i;
	for (i=0;i<64;i+=4) _mm_storeu_ps(dst+i,_mm_mul_ps(_mm_loadu_ps(dst+i),_mm_loadu_ps(src+i)));
}

// pd_max of 64
static inline float max64(const float *src)
{
	__m128 m = _mm_setzero_ps();
	float t[4], r;
	int i;
	for (i=0;i<64;i+=4) m = _mm_max_ps(_mm_loadu_ps(src+i),m);   // (a value that is no number: the second operand stays)
	_mm_storeu_ps(t,m);
	r = t[0];
	if (t[1]>r) r = t[1];
	if (t[2]>r) r = t[2];
	if (t[3]>r) r = t[3];
	return r;
}

// pd_norm64 for the first n of NB messages beside each other: each message's sum in its own order
static inline void norm64_beside(float buf[NB][64], int n)
{
	float t[NB];
	int i, k;
	for (k=0;k<NB;k++) t[k]=buf[k][0];
	for (i=1;i<64;i++) {
		t[0]+=buf[0][i]; t[1]+=buf[1][i]; t[2]+=buf[2][i]; t[3]+=buf[3][i];
		t[4]+=buf[4][i]; t[5]+=buf[5][i]; t[6]+=buf[6][i]; t[7]+=buf[7][i];
		}
	for (k=0;k<n;k++) {
		if (t[k]<=0) {
			pd_init(buf[k],pd_uniform(6),64);
			}
		else {
			__m128 s=_mm_set1_ps(1.0f/t[k]);
			for (i=0;i<64;i+=4) _mm_storeu_ps(buf[k]+i,_mm_mul_ps(_mm_loadu_ps(buf[k]+i),s));
			}
		}
}

// the first nb messages of buf normalised, weighted and put where they belong (bmsg: which messages they are)
static inline void v2c_out(const qracode *pcode, float *qra_v2cmsg, float buf[NB][64], const int *bmsg, int nb)
{
	const int qra_M = 64;
	const int *qra_pmat = pcode->gfpmat;
	const int *qra_msgw = pcode->msgw;
	int j, imsg, wmsg;

	norm64_beside(buf,nb);
	for (j=0;j<nb;j++) {
		imsg = bmsg[j];
		wmsg = qra_msgw[imsg];
		if (wmsg==0)
			pd_init(V2CMSG(imsg),buf[j],qra_M);
		else
			pd_fwdperm(V2CMSG(imsg),buf[j], MSGPERM(wmsg), qra_M);
		}
}

// WSJT-X's qra_extrinsic for an alphabet of 64, statement for statement but for the layout
static int extrinsic64(const qracode *pcode, float *pex, const float *pix, int maxiter,
		       float *qra_v2cmsg, float *qra_c2vmsg)
{
	const int qra_M		= 64;
	const int qra_V		= pcode->V;
	const int qra_MAXVDEG  = pcode->MAXVDEG;
	const int  *qra_vdeg    = pcode->vdeg;
	const int qra_C		= pcode->C;
	const int qra_MAXCDEG  = pcode->MAXCDEG;
	const int *qra_cdeg    = pcode->cdeg;
	const int  *qra_v2cmidx = pcode->v2cmidx;
	const int  *qra_c2vmidx = pcode->c2vmidx;
	const int  *qra_pmat    = pcode->gfpmat;
	const int *qra_msgw    = pcode->msgw;
	const float *uni = pd_uniform(6);

	float msgout[64];
	float buf[NB][64];
	int bmsg[NB];
	int nb;
	float totex;
	int nit, nv, nc, k, kk, ndeg, msgbase, imsg, wmsg;
	int rc = -1;

	// message initialization
	pd_init(C2VMSG(0),pix,qra_M*qra_V);
	for (nv=0;nv<qra_V;nv++) {
		ndeg = qra_vdeg[nv];
		msgbase = nv*qra_MAXVDEG;
		for (k=1;k<ndeg;k++) {
			imsg = qra_v2cmidx[msgbase+k];
			pd_init(V2CMSG(imsg),ADDRMSG(pix,nv),qra_M);
			}
		}

	memset(buf,0,sizeof(buf));
	for (nit=0;nit<maxiter;nit++) {

		// c->v step
		for (nc=qra_V;nc<qra_C;nc++) {
			ndeg = qra_cdeg[nc];
			if (ndeg==1)
				return -2;
			msgbase = nc*qra_MAXCDEG;
			for (k=0;k<ndeg;k++) {
				imsg = qra_c2vmidx[msgbase+k];
				fwht64(V2CMSG(imsg),V2CMSG(imsg));
				}
			for (k=0;k<ndeg;k++) {
				pd_init(msgout,uni,qra_M);
				for (kk=0;kk<ndeg;kk++)
					if (kk!=k) {
						imsg = qra_c2vmidx[msgbase+kk];
						imul64(msgout,V2CMSG(imsg));
						}
				msgout[0]+=1E-7f;
				fwht64(msgout,msgout);
				imsg = qra_c2vmidx[msgbase+k];
				wmsg = qra_msgw[imsg];
				if (wmsg==0)
					pd_init(C2VMSG(imsg),msgout,qra_M);
				else
					pd_bwdperm(C2VMSG(imsg),msgout, MSGPERM(wmsg), qra_M);
				}
			}

		// v->c step: the products read the c->v messages alone and what comes of them goes to the v->c
		// messages, so the messages are made in eights, normalised beside each other, and then put out
		nb = 0;
		for (nv=0;nv<qra_V;nv++) {
			ndeg = qra_vdeg[nv];
			msgbase = nv*qra_MAXVDEG;
			for (k=0;k<ndeg;k++) {
				pd_init(buf[nb],uni,qra_M);
				for (kk=0;kk<ndeg;kk++)
					if (kk!=k) {
						imsg = qra_v2cmidx[msgbase+kk];
						imul64(buf[nb],C2VMSG(imsg));
						}
				bmsg[nb++] = qra_v2cmidx[msgbase+k];
				if (nb==NB) {
					v2c_out(pcode,qra_v2cmsg,buf,bmsg,nb);
					nb = 0;
					}
				}
			}
		if (nb>0)
			v2c_out(pcode,qra_v2cmsg,buf,bmsg,nb);

		// check extrinsic information
		totex = 0;
		for (nv=0;nv<qra_V;nv++)
			totex += max64(V2CMSG(nv));

		if (totex>(1.*(qra_V)-0.01)) {
			rc = nit;
			break;
			}
		}

	pd_init(pex,V2CMSG(0),(qra_M*qra_V));
	return rc;
}

#endif // Q65_FAST_HAVE

int q65_fast_extrinsic(int *rc, const qracode *pcode, float *pex, const float *pix, int maxiter,
		       float *qra_v2cmsg, float *qra_c2vmsg)
{
#if Q65_FAST_HAVE
	int mode = fast_mode;

	if (mode==0 || pcode->M!=64 || pcode->m!=6)
		return 0;
	if (!numbers(pix,pcode->M*pcode->V))
		return 0;
	if (mode==2 || mode==3) {
		// the test's: both ways from the same input - the stores as they stand - and WSJT-X's result stands
		size_t nmsg = (size_t)pcode->NMSG*pcode->M*sizeof(float), nex = (size_t)pcode->M*pcode->V*sizeof(float);
		float *v = malloc(nmsg), *c = malloc(nmsg), *x = malloc(nex);
		int rcf, same;
		if (v==NULL || c==NULL || x==NULL) {
			free(v); free(c); free(x);
			return 0;
			}
		memcpy(v,qra_v2cmsg,nmsg);
		memcpy(c,qra_c2vmsg,nmsg);
		memcpy(x,pex,nex);
		rcf = extrinsic64(pcode,x,pix,maxiter,v,c);
		if (mode==3) {
			unsigned int u;
			memcpy(&u,x,sizeof(u)); u ^= 1u; memcpy(x,&u,sizeof(u));
			}
		*rc = qra_extrinsic(pcode,pex,pix,maxiter,qra_v2cmsg,qra_c2vmsg);
		same = *rc==rcf && memcmp(x,pex,nex)==0 && memcmp(v,qra_v2cmsg,nmsg)==0 && memcmp(c,qra_c2vmsg,nmsg)==0;
		free(v); free(c); free(x);
		counted(1);
		if (!same)
			counted(2);
		return 1;
		}
	*rc = extrinsic64(pcode,pex,pix,maxiter,qra_v2cmsg,qra_c2vmsg);
	counted(0);
	return 1;
#else
	(void)rc; (void)pcode; (void)pex; (void)pix; (void)maxiter; (void)qra_v2cmsg; (void)qra_c2vmsg;
	return 0;
#endif
}
