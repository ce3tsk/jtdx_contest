! This source code file was last time modified by Igor Chernikov UA3DJY on May 25th, 2016.
! All changes are shown in the patch file coming together with the full JTDX source code.

subroutine pctile(x,npts,npct,xpct)

  parameter (NMAX=32768)
  real*4 x(npts)
  real*4 tmp(NMAX)
  real*4 xpct
  real*4, allocatable :: big(:)   ! CE3TSK 2026-12-01: more than NMAX values, see below
  
  if(npts.le.0) then
     xpct=1.0
     go to 900
  endif
! CE3TSK 2026-12-01 (Q65_PLAN.md step 0, TODO.md 3.-323): this was "if(npts.gt.NMAX) stop" - handed more than 32768
! values, the routine ended the PROGRAM, without a word and with status 0. No caller of JTDX's reached it. The Q65
! decoder does: in its fine search it takes the 40th percentile of 63 symbols' spectra, 64 x (2**submode + 2) bins
! each - 12096 values in sub-mode A, 40320 in D, 72576 in E. A period of Q65-30D ended the decoder process in the
! middle of its work: no line, no "<DecodeFinished>" (reproduced on WSJT-X's sample 30A_Ionoscatter_6m/201203_022700.wav
! decoded as sub-mode D and as E; WSJT-X's own pctile allocates its work array for any length). Now: above NMAX the
! work array is allocated, and the same sort and the same pick give the percentile; up to NMAX nothing is changed -
! the array on the stack, as it was for every decoder that calls this from its threads.
! Test: test/fortran/pctile_large.f90
  if(npts.gt.NMAX) then
     allocate(big(npts))
     big=x
     call shell(npts,big)
     j=nint(npts*0.01*npct)
     if(j.lt.1) j=1
     if(j.gt.npts) j=npts
     xpct=big(j)
     deallocate(big)
     go to 900
  endif

  tmp(1:npts)=x
  call shell(npts,tmp)
  j=nint(npts*0.01*npct)
  if(j.lt.1) j=1
  if(j.gt.npts) j=npts
  xpct=tmp(j)

900 continue
  return
end subroutine pctile
