! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition M1), in its second form of 2026-12-04: a time step whose level
! stands apart from the period's is brought to the period's level. (What it prints on noise: this file's end.)
!
! WSJT-X's Q65 decoder takes a period's noise for even. Its sync searches add up the spectra of the symbols as
! they are, and the energies its decoder makes its symbol probabilities from are scaled once for the whole period
! (in the fine search: by one percentile of all 63 symbols' bins, and clipped at twenty times that). A moment that
! is louder in every bin - a static crash, a pulse, a transmitter keying up beside the band - then weighs more
! than all the quiet ones together: the sync search follows the loud moments and not the signal's sync tones. And
! a receiver whose gain steps while the period runs (its AGC, pumped by a signal elsewhere in its passband) hands
! over symbols that are scaled one way and symbols that are scaled another, which one scale for all does not undo.
!
! With M1 the level of each time step of the first step's spectra (WSJT-X's q65_dec0: its sync searches, its list
! decode and its own decode read them) is taken - its 45th percentile over the 64 x (sub-mode + 2) bins that hold a
! signal at the Rx frequency - and set against the MEDIAN of the period's levels. A step that stands apart from
! it, more than twice the median or less than half of it (M1_APART), is scaled to the median; every other step is
! left as it is. The symbols of the fine search (WSJT-X's q65_loops, and its copy in q65_side.f90) the same way:
! each symbol's 45th percentile against the median of the 63. A loud moment then weighs what a quiet one weighs,
! and its signal is as weak against its noise as it was received.
!
! THE FIRST FORM (2026-12-02) divided EVERY time step and every symbol by its own level. That level is an estimate
! from some 190 bins and uncertain by a tenth, so every step came out a little too large or too small - and where
! few symbols decide, because many are known a priori, that was enough for a wrong word to pass: a phantom decode
! on an hour of noise with a QSO in progress, where the decoder without M1 prints none (Q65_PLAN.md 8f, "Every
! addition together"; section 9, decision 19). In this form a period without a disturbance is not touched: no
! step and no symbol of it is scaled (they are counted: q65_scaled_count), and its output is the decoder's without
! M1, byte for byte. M1_APART is 2, 3 dB: on even noise no level stood that far from its period's median
! (measured on some 440 thousand; at 1.6 eighteen symbols did), and a disturbance smaller than that costs the
! decoder little and is left to it. What is gained against crashes and against gain steps of 6 dB and more is the
! first form's, within three periods in thirty (measured, 8f).
!
! A SINGLE PERIOD'S SPECTRA ALONE: on the averaged spectra M1 does nothing (WSJT-X's first step asks it only
! for a single period). In the average a time step that a crash filled in one of the periods is one look among
! steps averaged over several; scaled to their median it keeps the scatter of one look, and the list decode read
! a message out of it - "AA1AAA BB2BBB R-22" from the average of two of twenty periods of crashes without a
! signal, where the decoder without M1 reads nothing (2026-12-04; test/decode/q65add2.sh row 59). The average is
! made of the periods' spectra as they were received, as WSJT-X makes it.
!
! WSJT-X computes every second time step, the odd ones, and fills the ones between with the mean of their
! neighbours (q65_symspec). The levels are taken from the computed steps alone - a mean of two has another
! percentile - and a filled step beside a step that was scaled is filled again, from the scaled ones.
!
! MSHV divides every time step by its level (its "AGC", Q65_PLAN.md 6c, M1) and then scales every time step whose
! strongest bin stands above 20 down to 20. WSJT-X took that over in March 2026 (cdd74f238) and took it out in June
! (6a7ee2394). The cap is NOT here: beside a steady strong signal whose tones lie in the weak one's range it
! leaves no period of the weak one read at any level (measured, 8f; why the cap does that was not looked into
! further).
!
! WSJT-X's files call the two routines in one line each (test/q65_verbatim holds the lines); both do nothing until
! M1 is asked for (jtdxjt9 --q65 -0 add=64). The running program sets none of it.

! Does a level stand apart from the period's median - more than twice it, or less than half of it?
logical function q65_agc_apart(level,median)
  implicit none
  real, intent(in) :: level,median
  real, parameter :: M1_APART=2.0

  q65_agc_apart=level.gt.M1_APART*median .or. level*M1_APART.lt.median
end function q65_agc_apart

! The first step's spectra: s1(iz,jz), bins of one baud, jz time steps; i0 the bin of the Rx frequency; LL the
! bins a signal's 64 tones and their margins take.
subroutine q65_agc_spectra(s1,iz,jz,i0,LL)
  use q65_additions, only: q65_addition,Q65_ADD_M1,q65_scaled_count
  use q65_fast, only: q65_fast_scaled   ! CE3TSK 2026-12-27 (Q65_PLAN.md 8v): F's list search asks whether these spectra are one signal's alone
  implicit none
  integer, intent(in) :: iz,jz,i0,LL
  real, intent(inout) :: s1(iz,jz)
  logical, external :: q65_agc_apart
  integer :: j,ia,ib,n,nmoved
  real :: med
  real :: lev(jz),computed((jz+1)/2)
  logical :: moved(jz)

  call q65_fast_scaled(.false.)
  if(.not.q65_addition(Q65_ADD_M1)) return
  ia=max(1,i0-64)
  ib=min(iz,i0-65+LL)
  if(ib.le.ia) return
  n=0
  do j=1,jz,2                                  !the computed time steps
     call pctile(s1(ia:ib,j),ib-ia+1,45,lev(j))
     n=n+1
     computed(n)=lev(j)
  enddo
  call pctile(computed,n,50,med)
  if(med.le.0.) return
  moved=.false.
  nmoved=0
  do j=1,jz,2
     if(lev(j).le.0.) cycle
     if(q65_agc_apart(lev(j),med)) then
        s1(1:iz,j)=s1(1:iz,j)*(med/lev(j))
        moved(j)=.true.
        nmoved=nmoved+1
     endif
  enddo
  do j=2,jz-1,2                                !a filled step beside a scaled one is filled again
     if(moved(j-1) .or. moved(j+1)) s1(1:iz,j)=0.5*(s1(1:iz,j-1)+s1(1:iz,j+1))
  enddo
  call q65_scaled_count(1,nmoved)
  call q65_fast_scaled(nmoved.gt.0)
end subroutine q65_agc_spectra

! The fine search's symbol spectra: s3(LL,NN), NN symbols of LL bins each.
subroutine q65_agc_symbols(s3,LL,NN)
  use q65_additions, only: q65_addition,Q65_ADD_M1,q65_scaled_count
  implicit none
  integer, intent(in) :: LL,NN
  real, intent(inout) :: s3(LL,NN)
  logical, external :: q65_agc_apart
  integer :: n,nmoved
  real :: med
  real :: lev(NN)

  if(.not.q65_addition(Q65_ADD_M1)) return
  do n=1,NN
     call pctile(s3(1:LL,n),LL,45,lev(n))
  enddo
  call pctile(lev,NN,50,med)
  if(med.le.0.) return
  nmoved=0
  do n=1,NN
     if(lev(n).le.0.) cycle
     if(q65_agc_apart(lev(n),med)) then
        s3(1:LL,n)=s3(1:LL,n)*(med/lev(n))
        nmoved=nmoved+1
     endif
  enddo
  call q65_scaled_count(2,nmoved)
end subroutine q65_agc_symbols

! WHAT M1 PRINTS ON NOISE (measured 2026-12-04; Q65_PLAN.md section 9, decision 19). A period that M1 makes
! readable is read as the decoder reads any period: a station's message, and the decoder's own false alarms.
! On 6000 periods of noise with thirty static crashes each - my call and the DX call known, a QSO in progress -
! M1 printed two phantom decodes, both from WSJT-X's a priori pass with both calls: a grid read from noise. The
! decoder without M1, and WSJT-X's, read nothing at all from such a period. On the same 6000 periods without the
! crashes WSJT-X's decoder prints three of that kind itself, and M1 does not touch those periods. So M1 does not
! raise the decoder's rate of phantom decodes; it brings that rate to periods that were lost. What M1 is held
! to: on undisturbed audio, as every addition, no line that WSJT-X's decoder does not print (600 periods of
! noise, alone and beside H, without and with a QSO in progress); on disturbed audio, WSJT-X's rate on the same
! noise without the disturbance. The operator's decision: M1 stays, off unless it is asked for.
