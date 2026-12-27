! CE3TSK 2026-12-03 (Q65_PLAN.md step 3, addition H): a station that began late - the first step again, with the
! period's beginning taken for not received.
!
! A transmission that begins late sends its tail in the tail's own time slots; the head is not sent (WSJT-X
! starts a transmission up to three quarters into its period). WSJT-X's Q65 decoder reads such a period well for
! as long as the signal is strong enough to carry the loss - at -22 dB every period with its first twelve seconds
! of thirty missing. Past that it fails sooner than it has to: the symbols that were never sent are noise, and
! the decoder takes their noise for what was received - in the sync searches, which add them up, and in the
! symbol probabilities, where each of them says something wrong about its tone (measured, Q65_PLAN.md 8f).
!
! With H, where the first step read nothing from a single period, it is made again for K = 24, 36, 48 and 60 of
! the 85 symbols, each time taking everything before symbol K+1 for not received:
!   - WSJT-X's sync searches - the list sync when there is a list, the search for the sync symbols - on the
!     period's spectra with that part set to nought;
!   - the symbol spectra cut by WSJT-X's own routine, at the place found, from the spectra AS THEY ARE, and then
!     the symbols of that part made to say nothing: for the list decode FLAT at the mean level of the others, for
!     the step's own decode (without a priori symbols, "CQ ? ?", "MyCall ? ?") at NOUGHT;
!   - WSJT-X's decodes on them: the list decode under WSJT-X's own condition, its loop over the widths as in
!     q65_dec_q3; q65_dec_q012.
! What a pass reads is handed back with that pass's frequency and time. The list of the period's other signals,
! which the search for the sync symbols leaves for the decoder's later steps, is put back as the first step left
! it. The averaged spectra are not tried this way, and the fine search is not: it follows where nothing was read,
! as it does without H.
!
! Why flat for one decode and nought for the other, and why not from spectra at nought (measured, 8f). The codec
! takes the mean of all bins of all symbols for the noise level. Symbols at nought pull that mean down by their
! share, and the list decode, which holds its best word's likelihood against a fixed bar, then fails; flat at
! the others' level the mean is right. The decode by belief propagation reads more with the symbols at nought.
! And symbol spectra cut from spectra at nought meet WSJT-X's q65_bzap, which takes the first bin of a symbol
! without energy for a birdie and sets that bin to 1.0 in every symbol - a constant, which is much or nothing by
! the audio's level: the first form of H did that, read well at the simulator's level and badly at another.
!
! MSHV has nothing of this kind.
!
! CE3TSK 2026-12-03 (the review of 818104d, R7): the same step once more is left out. With Max Drift 50 WSJT-X's
! ladder enters its first step a second time, on the same spectra, for the drift search - and H's four passes
! were made again, to read nothing that was not read. The passes are made once for a period's spectra, a
! frequency, a range, a drift search, a list and the calls known.
!
! CE3TSK 2026-12-03 (the review of 818104d, R1): what a pass reads has to fit what was received. With the
! beginning taken for not received a pass decodes from the symbols that are left - 29 of 63 at K = 48, 18 at
! K = 60 - against bars WSJT-X set for all of them, and on 600 periods of noise H printed two phantom decodes:
! the list decode of the pass K = 60 and the step's own decode of the pass K = 48. Two bars, in the passes alone:
!   - the list decode is tried when the best word of the list stands LATE_BETTER above the next, 1.25 - where
!     WSJT-X's first step asks 1.10, and no margin at all in the sub-modes D and wider. On noise that margin
!     went up to 1.19 in 3000 searches; the late stations read from the list had 1.28 and more;
!   - the step's own decode is kept when the word read fits the symbols taken for received. The fit is the
!     mean, over those symbols, of the log of 64 times the probability the codec gives the word's tone - its
!     own probabilities, from the symbols as they were cut, at the width that decoded. The fewer symbols are
!     left, the higher a word read from noise comes by chance, so what is asked is the fit times the root of
!     their number: at least LATE_FIT_ROOT, 6.4, at every K. The three such decodes the passes made from 6000
!     periods of noise in two states had 5.9 to 6.0; the ninety-six of late stations had 6.8 and more. (A bar
!     on the fit alone, 1.25 from K = 48 on, was the first form: on new noise the pass K = 60 gave 1.32.)
! A decode that is refused is no decode, and the passes go on. Measured: Q65_PLAN.md 8f.
!
! WSJT-X's q65_dec0 calls this in one line, behind its own decode (test/q65_verbatim holds the line). Nothing
! until H is asked for (jtdxjt9 --q65 -0 add=256); the running program sets none of it.
subroutine q65_late_passes(sp1,iz,jz,nfqso,ntol,ia,ia2,LL,f0,xdt,snr2,dat4,idec,decoded)

  use q65
  use q65_additions, only: q65_addition,Q65_ADD_H,q65_tally,Q65_T_LATE,Q65_T_LATE_AGAIN,Q65_T_LATE_PASS,Q65_T_LATE_READ
  use q65_additions, only: q65_mark_bits,q65_mark_words,Q65_MAXLIST
  implicit none
  integer, intent(in) :: iz,jz,nfqso,ntol,ia,ia2,LL
  real :: sp1(iz,jz)                       !the period's spectra as the first step used them
  real, intent(inout) :: f0,xdt,snr2
  integer, intent(inout) :: dat4(13),idec
  character(len=37), intent(inout) :: decoded
  integer, parameter :: KLATE(4)=[24,36,48,60]   !symbols taken for not received, of 85
  real, parameter :: LATE_BETTER=1.25            !a pass's list decode: the best word's margin over the next
  real, parameter :: LATE_FIT_ROOT=6.4           !a pass's own decode: its fit times the root of the symbols received
  real, external :: db
  real, allocatable :: s1h(:,:),s3h(:,:),s3r(:,:),ccf1h(:),ccf2h(:)
  real :: cand0(Q65_MAXLIST,3),drift0,f0a,xdta,f0l,xdtl,better,baud,b90,b90ts,esnodb,fit
  integer :: ih,jk,ipk,jpk,imsg_best,ncand0,nsubmode,irc,np
  integer :: ifast
  real(8) :: mark(14)
  real(8), save :: mark_was(14)=-1.d0

  if(.not.q65_addition(Q65_ADD_H)) return
  call q65_tally(Q65_T_LATE)
! The same spectra at the same frequency with the same things known, at the same depth, once more: nothing to read
! that was not read. (2026-12-04, the review of a3a1a69: the depth's numbers - a repeat is decoded at Deep whatever
! the depth is set to, and is not "the same" below it; and what is known by its places, not by its sum.)
  mark=[sum(real(sp1,8)),sum(real(sp1(:,(jz+1)/2),8)),real(iz,8),real(jz,8),real(nfqso,8),real(ntol,8),   &
       real(max_drift,8),real(ncw,8),q65_mark_words(codewords,ncw),q65_mark_bits(apsym0),                   &
       real(ibwa,8),real(ibwb,8),real(maxiters,8),real(mode_q65,8)]
  if(all(mark.eq.mark_was)) then
     call q65_tally(Q65_T_LATE_AGAIN)
     return
  endif
  mark_was=mark
  nsubmode=0
  if(mode_q65.eq.2) nsubmode=1
  if(mode_q65.eq.4) nsubmode=2
  if(mode_q65.eq.8) nsubmode=3
  if(mode_q65.eq.16) nsubmode=4
  if(mode_q65.eq.32) nsubmode=5
  baud=12000.0/nsps
  allocate(s1h(iz,jz),s3h(-64:LL-65,63),s3r(-64:LL-65,63),ccf1h(-ia2:ia2),ccf2h(iz))
  cand0=candidates                         !what the search for the sync symbols left for the other signals
  ncand0=ncand
  drift0=drift
  do ih=1,size(KLATE)
     jk=j0 + NSTEP*KLATE(ih)               !the last time step before symbol K+1, for a start on time
     if(jk.lt.1 .or. jk.ge.jz) cycle
     call q65_tally(Q65_T_LATE_PASS)
     s1h=sp1
     s1h(:,1:jk)=0.
     if(ncw.gt.0) then
        ccf1h=0.
        call q65_fast_ccf_85(s1h,iz,jz,nfqso,ia,ia2,ipk,jpk,f0l,xdtl,imsg_best,better,ccf1h,ifast); if(ifast.eq.0) &   !(2026-12-26, F: asked first, as WSJT-X's first step asks)
        call q65_ccf_85(s1h,iz,jz,nfqso,ia,ia2,ipk,jpk,f0l,xdtl,imsg_best,better,ccf1h)
        if(better.ge.LATE_BETTER) then                  !(WSJT-X's first step: 1.10, and no margin in D and wider)
           s3h=0.
           call q65_s1_to_s3(sp1,iz,jz,ipk,jpk,LL,mode_q65,sync,s3h)
           call q65_late_symbols(s3h,LL,jpk,jk,.true.)
           do ibw=ibwa,ibwb                             !(WSJT-X's q65_dec_q3, its loop)
              b90=1.72**ibw
              b90ts=b90/baud
              call q65_dec1(s3h,nsubmode,b90ts,esnodb,irc,dat4,decoded)
              nrc=irc
              if(irc.ge.0) then
                 snr2=esnodb - db(2500.0/baud) + 3.0
                 idec=3
                 exit
              endif
           enddo
           if(idec.ge.0) then
              f0=f0l
              xdt=xdtl
              exit
           endif
        endif
     endif
     ccf2h=0.
     call q65_fast_ccf_22(s1h,iz,jz,nfqso,ntol,ipk,jpk,f0a,xdta,ccf2h,ifast); if(ifast.eq.0) &   !(F)
     call q65_ccf_22(s1h,iz,jz,nfqso,ntol,ipk,jpk,f0a,xdta,ccf2h)
     s3h=0.
     call q65_s1_to_s3(sp1,iz,jz,ipk,jpk,LL,mode_q65,sync,s3h)
     s3r=s3h                               !the symbols as they were cut: what the word read is held against
     call q65_late_symbols(s3h,LL,jpk,jk,.false.)
     call q65_fast_q012(s3h,LL,snr2,dat4,idec,decoded,ifast); if(ifast.eq.0) &   !(F)
     call q65_dec_q012(s3h,LL,snr2,dat4,idec,decoded)
     if(idec.ge.0) then
        call q65_late_fit(s3r,LL,jpk,jk,nsubmode,(1.72**ibw)/baud,dat4,fit,np)   !(ibw: the width that decoded)
        if(fit*sqrt(real(np)).lt.LATE_FIT_ROOT) idec=-1   !it does not fit what was received: no decode, the passes go on
     endif
     if(idec.ge.0) then
        f0=f0a
        xdt=xdta
        exit
     endif
  enddo
  candidates=cand0
  ncand=ncand0
  drift=drift0
  if(idec.ge.0) then
     call q65_tally(Q65_T_LATE_READ)
     mark_was=-1.d0                        !(what was read is not "the same once more")
  endif

  return
end subroutine q65_late_passes

! How well a decoded word fits the symbols taken for received: the mean, over them, of the log of 64 times the
! probability the codec gives the word's tone in that symbol (its own probabilities, made from the symbols as
! they were cut, for the fading width b90ts) - nought is a word that fits no better than any other - and how
! many those symbols are.
subroutine q65_late_fit(s3raw,LL,jpk,jk,nsubmode,b90ts,dat4,fit,np)

  use q65
  implicit none
  integer, intent(in) :: LL,jpk,jk,nsubmode,dat4(13)
  real, intent(in) :: s3raw(LL,63),b90ts
  real, intent(out) :: fit
  integer, intent(out) :: np
  real :: s3prob(0:63,63)
  integer :: codeword(63),j,k,n
  logical :: gone(63)

  j=j0+jpk-NSTEP+1
  n=0
  do k=1,85
     j=j+NSTEP
     if(sync(k).gt.0.0) cycle
     n=n+1
     gone(n)=j.le.jk
  enddo
  call q65_enc(dat4,codeword)
  call q65_intrinsics_ff(s3raw,nsubmode,b90ts,1,s3prob)   !(the symbols are read, not changed)
  np=0
  fit=0.
  do n=1,63
     if(gone(n)) cycle
     np=np+1
     fit=fit + log(max(64.0*s3prob(codeword(n),n),1.e-30))
  enddo
  if(np.gt.0) fit=fit/np

  return
end subroutine q65_late_fit

! The symbols that lie in the part taken for not received - a symbol's time step is one of those up to jk, at the
! lag the sync found - made to say nothing: flat at the mean level of the other symbols' bins, or at nought.
subroutine q65_late_symbols(s3,LL,jpk,jk,flat)

  use q65
  implicit none
  integer, intent(in) :: LL,jpk,jk
  real, intent(inout) :: s3(LL,63)
  logical, intent(in) :: flat
  logical :: gone(63)
  integer :: j,k,n,np
  real :: w

  j=j0+jpk-NSTEP+1
  n=0
  do k=1,85
     j=j+NSTEP
     if(sync(k).gt.0.0) cycle
     n=n+1
     gone(n)=j.le.jk
  enddo
  np=count(.not.gone)
  if(np.eq.0 .or. np.eq.63) return
  w=0.
  if(flat) then
     do n=1,63
        if(.not.gone(n)) w=w+sum(s3(1:LL,n))
     enddo
     w=w/(real(np)*LL)
  endif
  do n=1,63
     if(gone(n)) s3(1:LL,n)=w
  enddo

  return
end subroutine q65_late_symbols
