! CE3TSK 2026-11-30 (TODO.md 3.-320, MSK144_PLAN.md 5e): the MSK144 decoder's frequency search, faster - what
! msk144sync calls in the place of WSJT-X's msk144_freq_search. It gives back what that routine gives back, bit for
! bit: the same trial frequencies, the same quantity for each, the same rule for the best one. WSJT-X's routine
! stays in the library untouched and is the reference of the unit test.
!
! Bit for bit, where no multiply-add is fused: this file, its twin, WSJT-X's two search routines and tweak1 are
! compiled with -ffp-contract=off (CMakeLists.txt). A compiler that may fuse a product into the sum behind it - the
! default on Apple Silicon, any PC built for its own processor - rounds once where the text rounds twice, and it
! would fuse other products in msk144_fast_one's layout than in WSJT-X's: the two then differ in last bits (the
! unit failed 18,428 calls so compiled, the review of 2026-11-30). Without fusing, the numbers are those of every
! PC build, on every processor.
!
! The search is nine tenths of the decoder's work. For every trial frequency WSJT-X's routine turns all the frames
! to it sample by sample, adds up the ones the pattern averages, and correlates the sum with the sync word at each
! of the 864 places a frame can begin. Here:
!
!   msk144_fast_screen  does that for every trial frequency by a cheaper route - the same mathematics, other
!                       rounding: one phasor a frame and the turn inside a frame once; the sync word as its
!                       half-sine pulses, two short filters and sums of their outputs in the place of 42 terms a
!                       shift; real and imaginary parts in arrays of their own, plain loops the compiler does four
!                       values at a time; squared magnitudes and one root.
!   msk144_fast_one     does one trial frequency in WSJT-X's own arithmetic, operation for operation in the same
!                       order, so that every number is WSJT-X's: only what its routine computed and threw away is
!                       left out (frames the pattern does not average), the sum of the two sync places is made
!                       once, and the 864 shifts are the inner loop.
!   msk144_fast_search_r  screens, then does the screen's best frequency and every one within FSMARGIN of it again
!                       with msk144_fast_one, and takes among those by WSJT-X's rule (the first frequency, then a
!                       later one only if it is greater).
!   msk144_fast_bound   says when the screen may be used at all.
!   A sync word that is not made of pulses (msk_sync_pulses) is not screened: every frequency in WSJT-X's arithmetic.
!   The decoder's two words are made of pulses.
!
! Why the frequency WSJT-X's routine takes is always among the ones done again. Both routes add up the same terms
! and differ by their rounding alone. A sum's rounding error is at most the count of its roundings times 2**-24
! times the sum of the terms' magnitudes: 55 roundings a term on WSJT-X's route, 26 on the screen's, 81 together,
! 4.8e-6 of what the terms could add up to if nothing cancelled - that is msk144_fast_bound's number, the same for
! every trial frequency. For the frequency WSJT-X takes to stay within the margin of the screen's best, the two
! routes must agree to half the margin, 5e-4 of the peak; so the peak must be at least 4.8e-6/5e-4, about a
! hundredth, of msk144_fast_bound's number. The screen is used where its peak is at least a 64th of it (FSCOND),
! and not at all where the samples are not numbers or so large or so small that a square would leave the range of
! a real (FSBIG, FSTINY). Where it is not used, every frequency is done with msk144_fast_one - WSJT-X's loop.
! On noise and on recordings the peak is a twentieth of that number and more, and the rounding really seen is a
! hundredth of what the bound allows (MSK144_PLAN.md 5e).
!
! Nothing is kept from call to call and nothing is shared: msk144sync calls this from several threads at once.
! test/fortran/msk_fast_search.f90 (against WSJT-X's routine, bit for bit), test/harness/mutation/mskfast_mutants.py
subroutine msk144_fast_search(cdat,fc,if1,if2,delf,nframes,navmask,cb,    &
     cdat2,xmax,bestf,cs,xccs)

  parameter (NSPM=864)
  complex cdat(NSPM*nframes)
  complex cdat2(NSPM*nframes)        !Work space: a frame's phasors (WSJT-X's routine: the turned frames)
  complex cs(NSPM)
  complex cb(42)                     !Complex waveform for sync word
  real xccs(0:NSPM-1)
  integer navmask(nframes)           !Tells which frames to average

  call msk144_fast_search_r(cdat,fc,if1,if2,delf,nframes,navmask,cb,cdat2,xmax,bestf,cs,xccs,nexact,iroute)

  return
end subroutine msk144_fast_search

! nexact: how many times a trial frequency was done in WSJT-X's arithmetic.
! iroute: 0 nothing to search (no frame to average, no frequency); 1 screened; 3 one frequency, nothing to screen;
! 4 the screen not used, every frequency in WSJT-X's arithmetic.
subroutine msk144_fast_search_r(cdat,fc,if1,if2,delf,nframes,navmask,cb,    &
     wt,xmax,bestf,cs,xccs,nexact,iroute)

  parameter (NSPM=864)
  parameter (FSMARGIN=1.0e-3)        !the screen's best and every frequency this near to it are done again
  parameter (FSCOND=1.0/64.0)        !the screen is used where its peak is this much of what the terms could add up to
  parameter (FSTINY=1.0e-12,FSBIG=1.0e18)  !and where that is neither so small nor so large that a square fails
  complex cdat(NSPM*nframes)
  complex wt(NSPM)                   !Work space
  complex c(NSPM)                    !Coherently averaged complex data
  complex cs(NSPM)
  complex cb(42)                     !Complex waveform for sync word
  real xcc(0:NSPM-1)
  real xccs(0:NSPM-1)
  real xs(if1:if2)                   !The screen's value of every trial frequency
  real pp(12),sg(8)
  integer navmask(nframes)           !Tells which frames to average
  logical ok,screened,pulses

  xmax=0.0
  bestf=0.0
  cs=0.0
  xccs=0.0
  nexact=0
  iroute=0

  navg=sum(navmask)
  if(navg.le.0 .or. if1.gt.if2) return
  fac=1.0/(48.0*sqrt(float(navg)))
  last=0                             !the last frame the pattern averages
  do i=1,nframes
     if(navmask(i).eq.1) last=i
  enddo

  screened=.false.
  thr=0.0
  iroute=3
  if(if2.gt.if1) then
     iroute=4
     call msk_sync_pulses(cb,pp,sg,pulses)
     sterms=0.0
     if(pulses) call msk144_fast_bound(cdat,nframes,navmask,last,pp,sterms)
     if(pulses .and. sterms.ge.FSTINY .and. sterms.le.FSBIG) then
        call msk144_fast_screen(cdat,fc,if1,if2,delf,nframes,navmask,last,pp,sg,fac,xs)
        smax=maxval(xs)
        if(smax.ge.FSCOND*fac*sterms) then
           screened=.true.
           thr=smax*(1.0-FSMARGIN)
           iroute=1
        endif
     endif
  endif

  do ifr=if1,if2                     !Find freq that maximizes sync
     if(screened) then
        if(xs(ifr).lt.thr) cycle
     endif
     ferr=ifr*delf
     call msk144_fast_one(cdat,-(fc+ferr),nframes,navmask,last,cb,fac,wt,c,xcc,xb,ok)
     nexact=nexact+1
     if(.not.ok) cycle
     if(ifr.eq.if1 .or. xb.gt.xmax) then
        xmax=xb
        bestf=ferr
        cs=c
        xccs=xcc
     endif
  enddo

  return
end subroutine msk144_fast_search_r

! What the terms of the sync correlation could add up to if nothing cancelled: for every shift the magnitudes of the
! averaged frames' samples (|real|+|imaginary|, frame by frame) times the magnitudes of the sync word's samples (rail
! by rail: its pulses), over the word's 42 samples at its two places - and the largest of the 864. It does not
! depend on the trial frequency. Larger than any real where a sample is not a number.
subroutine msk144_fast_bound(cdat,nframes,navmask,last,pp,sterms)

  parameter (NSPM=864)
  parameter (ND=NSPM+41,NH=NSPM+36,NY=NSPM+30)
  complex cdat(NSPM*nframes)
  real pp(12)
  real aa(NSPM),da(ND),h1(NH),h2(NH),y(NY),ps(NSPM)
  integer navmask(nframes)           !Tells which frames to average

  aa=0.0
  do i=1,last
     if(navmask(i).ne.1) cycle
     ib=(i-1)*NSPM
     aa=aa+(abs(real(cdat(ib+1:ib+NSPM)))+abs(aimag(cdat(ib+1:ib+NSPM))))
  enddo
  da(1:NSPM-336)=aa(1:NSPM-336)+aa(337:NSPM)
  da(NSPM-335:NSPM)=aa(NSPM-335:NSPM)+aa(1:336)
  da(NSPM+1:ND)=aa(1:41)+aa(337:377)

  h2=0.0
  h1=0.0
  do m=1,6
     h2=h2+abs(pp(m))*da(m:m+NH-1)
     h1=h1+abs(pp(6+m))*da(m:m+NH-1)
  enddo
  y=h2(1:NY)+h1(7:NY+6)
  ps=y(1:NSPM)+y(13:NSPM+12)+y(25:NSPM+24)+h2(37:NSPM+36)   &
       +h1(1:NSPM)+y(7:NSPM+6)+y(19:NSPM+18)+y(31:NSPM+30)

  sterms=maxval(ps)
  if(.not.all(ps.le.huge(sterms))) sterms=huge(sterms)

  return
end subroutine msk144_fast_bound

! One trial frequency as WSJT-X's msk144_freq_search does it (with its tweak1): the same operations on the same
! numbers in the same order. c is the average of the frames turned to f0, xcc the 864 magnitudes of its correlation
! with the sync word, xb the largest of them scaled; ok false where WSJT-X passes the frequency over (a value that
! is not a number).
subroutine msk144_fast_one(cdat,f0,nframes,navmask,last,cb,fac,wt,c,xcc,xb,ok)

  use, intrinsic :: ieee_arithmetic, only: ieee_is_finite

  parameter (NSPM=864)
  complex cdat(NSPM*nframes)
  complex c(NSPM)                    !Coherently averaged complex data
  complex cb(42)                     !Complex waveform for sync word
  complex cc(0:NSPM-1)
  complex d(NSPM+41)                 !The two sync places' sum, and its first 41 samples again
  complex wt(NSPM)                   !Work space: a frame's phasors
  real xcc(0:NSPM-1)
  integer navmask(nframes)           !Tells which frames to average
  logical ok
  real*8 twopi
  complex*16 w,wstep

  twopi=8.d0*atan(1.d0)
  w=1.d0
  dphi=twopi*f0/12000.d0
  wstep=cmplx(cos(dphi),sin(dphi))
  c=0
  do i=1,last                        !tweak1 and the average in one: the phasor steps through every sample,
     ib=(i-1)*NSPM                   !a frame that is not averaged is not multiplied
     if(navmask(i).eq.1) then
        do k=1,NSPM
           w=w*wstep
           wt(k)=w
        enddo
        c=c+wt*cdat(ib+1:ib+NSPM)
     else
        do k=1,NSPM
           w=w*wstep
        enddo
     endif
  enddo

  d(1:NSPM-336)=c(1:NSPM-336)+c(337:NSPM)            !ct2(j)+ct2(j+336), ct2 being c twice
  d(NSPM-335:NSPM)=c(NSPM-335:NSPM)+c(1:336)
  d(NSPM+1:NSPM+41)=c(1:41)+c(337:377)
  cc=0
  do k=1,42                          !dot_product's sum, a term at a time for all the shifts
     cc=cc+conjg(d(k:k+NSPM-1))*cb(k)
  enddo

  xcc=abs(cc)
  ok=.false.
  xb=0.0
  if(.not.all(ieee_is_finite(xcc))) return
  xb=maxval(xcc)*fac
  if(.not.ieee_is_finite(xb)) return
  ok=.true.

  return
end subroutine msk144_fast_one

! Every trial frequency by the cheaper route: xs(ifr) is what msk144_fast_one's xb would be, but for the rounding.
! Called where msk144_fast_bound's number is a real that is neither too large nor too small.
subroutine msk144_fast_screen(cdat,fc,if1,if2,delf,nframes,navmask,last,pp,sg,fac,xs)

  parameter (NSPM=864)
  parameter (ND=NSPM+41,NH=NSPM+36,NY=NSPM+30)
  complex cdat(NSPM*nframes)
  real pp(12),sg(8)                  !The sync word's pulse and its eight signs
  real xs(if1:if2)
  real ar(NSPM),ai(NSPM)             !The averaged frames before the turn inside the frame
  real cr(NSPM),ci(NSPM)             !The average
  real dr(ND),di(ND)                 !The two sync places' sum, conjugated
  real h1r(NH),h1i(NH),h2r(NH),h2i(NH),yr(NY),yi(NY)
  real s2(NSPM)
  integer navmask(nframes)           !Tells which frames to average
  real*8 twopi,ur,ui
  real*8 vr(NSPM),vi(NSPM)           !The turn inside a frame
  complex*16 w,wstep,wf,wframe

  twopi=8.d0*atan(1.d0)
  m1=1
  if(pp(1).eq.0.0) m1=2              !a half-sine pulse begins at zero

  do ifr=if1,if2
     ferr=ifr*delf
     f0=-(fc+ferr)
     dphi=twopi*f0/12000.d0
     wstep=cmplx(cos(dphi),sin(dphi))

! the turn inside a frame, wstep**k: eight chains, so that no step waits for the one before it
     w=1.d0
     do k=1,8
        w=w*wstep
        vr(k)=real(w)
        vi(k)=aimag(w)
     enddo
     ur=vr(8)
     ui=vi(8)
     do k=9,NSPM
        vr(k)=vr(k-8)*ur-vi(k-8)*ui
        vi(k)=vr(k-8)*ui+vi(k-8)*ur
     enddo

! one phasor a frame, wstep**(NSPM*(i-1)), and the frames added up
     wframe=cmplx(vr(NSPM),vi(NSPM),kind=8)
     wf=1.d0
     ar=0.0
     ai=0.0
     do i=1,last
        if(navmask(i).eq.1) then
           fr=real(wf)
           fi=aimag(wf)
           ib=(i-1)*NSPM
           ar=ar+fr*real(cdat(ib+1:ib+NSPM))-fi*aimag(cdat(ib+1:ib+NSPM))
           ai=ai+fr*aimag(cdat(ib+1:ib+NSPM))+fi*real(cdat(ib+1:ib+NSPM))
        endif
        wf=wf*wframe
     enddo
     cr=real(vr)*ar-real(vi)*ai
     ci=real(vr)*ai+real(vi)*ar

! conjg(ct2(j)+ct2(j+336)), ct2 being the average twice
     dr(1:NSPM-336)=cr(1:NSPM-336)+cr(337:NSPM)
     dr(NSPM-335:NSPM)=cr(NSPM-335:NSPM)+cr(1:336)
     dr(NSPM+1:ND)=cr(1:41)+cr(337:377)
     di(1:NSPM-336)=-(ci(1:NSPM-336)+ci(337:NSPM))
     di(NSPM-335:NSPM)=-(ci(NSPM-335:NSPM)+ci(1:336))
     di(NSPM+1:ND)=-(ci(1:41)+ci(337:377))

     h2r=0.0                      !a pulse's first half, pp(1:6), on the samples from j on
     h2i=0.0
     do m=m1,6
        h2r=h2r+pp(m)*dr(m:m+NH-1)
        h2i=h2i+pp(m)*di(m:m+NH-1)
     enddo
     h1r=0.0                      !its second half, pp(7:12), on the samples from j on
     h1i=0.0
     do m=1,6
        h1r=h1r+pp(6+m)*dr(m:m+NH-1)
        h1i=h1i+pp(6+m)*di(m:m+NH-1)
     enddo
     yr=h2r(1:NY)+h1r(7:NY+6)     !the whole pulse on the samples from j on
     yi=h2i(1:NY)+h1i(7:NY+6)
! the real rail's pulses begin at samples 1, 13, 25 and (half a pulse) 37 of the word, the imaginary rail's at
! (half a pulse) 1, 7, 19 and 31
     do j=1,NSPM
        pr=sg(2)*yr(j)+sg(4)*yr(j+12)+sg(6)*yr(j+24)+sg(8)*h2r(j+36)
        pi=sg(2)*yi(j)+sg(4)*yi(j+12)+sg(6)*yi(j+24)+sg(8)*h2i(j+36)
        qr=sg(1)*h1r(j)+sg(3)*yr(j+6)+sg(5)*yr(j+18)+sg(7)*yr(j+30)
        qi=sg(1)*h1i(j)+sg(3)*yi(j+6)+sg(5)*yi(j+18)+sg(7)*yi(j+30)
        s2(j)=(pr-qi)**2+(pi+qr)**2
     enddo

     xs(ifr)=sqrt(maxval(s2))*fac
  enddo

  return
end subroutine msk144_fast_screen
