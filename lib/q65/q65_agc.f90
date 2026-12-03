! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition M1): each time step of the spectra divided by its own level.
!
! WSJT-X's Q65 decoder takes a period's noise for even. Its sync searches add up the spectra of the symbols as
! they are, and the energies its decoder makes its symbol probabilities from are scaled once for the whole period
! (in the fine search: by one percentile of all 63 symbols' bins, and clipped at twenty times that). A moment that
! is louder in every bin - a static crash, a pulse, a transmitter keying up beside the band - then weighs more
! than all the quiet ones together: the sync search follows the loud moments and not the signal's sync tones. And
! a receiver whose gain steps while the period runs (its AGC, pumped by a signal elsewhere in its passband) hands
! over symbols that are scaled one way and symbols that are scaled another, which one scale for all does not undo.
!
! With M1 each time step of the first step's spectra (WSJT-X's q65_dec0: its sync searches, its list decode and
! its own decode read them) is divided by its own 45th percentile over the 64 x (sub-mode + 2) bins that hold a
! signal at the Rx frequency; and each symbol's spectrum of the fine search (WSJT-X's q65_loops, and its copy in
! q65_side.f90) by its own 45th percentile. A loud moment then weighs what a quiet one weighs, and its signal is
! as weak against its noise as it was received.
!
! MSHV does the first of the two (its "AGC", Q65_PLAN.md 6c, M1) and then scales every time step whose strongest
! bin stands above 20 down to 20. WSJT-X took that over in March 2026 (cdd74f238) and took it out in June
! (6a7ee2394). The cap is NOT here: beside a steady strong signal whose tones lie in the weak one's range it
! leaves no period of the weak one read at any level, where the division alone reads what is read without it
! (measured, 8f; why the cap does that was not looked into further).
!
! WSJT-X's files call the two routines in one line each (test/q65_verbatim holds the lines); both do nothing until
! M1 is asked for (jtdxjt9 --q65 -0 add=64). The running program sets none of it.

! The first step's spectra: s1(iz,jz), bins of one baud, jz time steps; i0 the bin of the Rx frequency; LL the
! bins a signal's 64 tones and their margins take.
subroutine q65_agc_spectra(s1,iz,jz,i0,LL)
  use q65_additions, only: q65_addition,Q65_ADD_M1
  implicit none
  integer, intent(in) :: iz,jz,i0,LL
  real, intent(inout) :: s1(iz,jz)
  integer :: j,ia,ib
  real :: base

  if(.not.q65_addition(Q65_ADD_M1)) return
  ia=max(1,i0-64)
  ib=min(iz,i0-65+LL)
  if(ib.le.ia) return
  do j=1,jz
     call pctile(s1(ia:ib,j),ib-ia+1,45,base)
     if(base.gt.0.) s1(1:iz,j)=s1(1:iz,j)/base
  enddo
end subroutine q65_agc_spectra

! The fine search's symbol spectra: s3(LL,NN), NN symbols of LL bins each.
subroutine q65_agc_symbols(s3,LL,NN)
  use q65_additions, only: q65_addition,Q65_ADD_M1
  implicit none
  integer, intent(in) :: LL,NN
  real, intent(inout) :: s3(LL,NN)
  integer :: n
  real :: base

  if(.not.q65_addition(Q65_ADD_M1)) return
  do n=1,NN
     call pctile(s3(1:LL,n),LL,45,base)
     if(base.gt.0.) s3(1:LL,n)=s3(1:LL,n)/base
  enddo
end subroutine q65_agc_symbols
