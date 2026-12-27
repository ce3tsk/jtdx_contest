// CE3TSK 2026-12-26 (Q65_PLAN.md 8s, decision 44; TODO.md 3.-431): F, the same arithmetic laid out for the
// processor - the code's belief propagation. lib/q65/q65_fast.c has it, lib/q65/q65_fast.f90 says what F is.
// WSJT-X's q65.c asks q65_fast_extrinsic in front of its own call of qra_extrinsic (two lines of its record,
// test/q65_verbatim).
#ifndef _q65_fast_h_
#define _q65_fast_h_

#include "qracodes.h"

#ifdef __cplusplus
extern "C" {
#endif

// 1 where this build has the routine (an x86-64 processor: SSE2; a 64-bit ARM, Apple's too: NEON), 0 where WSJT-X's own is all there is
int q65_fast_have(void);

// lib/q65/q65_fast.f90's: what q65_fast_extrinsic is to do - 0 nothing (WSJT-X's routine is called), 1 the routine
// here, 2 both ways and compared, 3 the same with the result here spoilt by a bit first - and what it did: the
// decodings made here, those made both ways, and of those the ones not the same. Not set, it is 0.
void q65_fast_c_set(int mode);
void q65_fast_c_counts(int *made, int *compared, int *differ);

// WSJT-X's qra_extrinsic, asked first. 0: nothing done - the caller makes WSJT-X's own call. 1: *rc is what
// qra_extrinsic gives, and pex and the two message stores hold what it leaves there.
int q65_fast_extrinsic(int *rc, const qracode *pcode, float *pex, const float *pix, int maxiter,
		       float *qra_v2cmsg, float *qra_c2vmsg);

#ifdef __cplusplus
}
#endif

#endif // _q65_fast_h_
