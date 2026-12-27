! CE3TSK 2026-12-27 (Q65_PLAN.md 8w; TODO.md 3.-436): addition N (add=32768) - MORE SIGNALS OF THE PERIOD SEARCHED.
!
! WSJT-X's ladder walks a list of the period's signals: the peaks its search for the 22 synchronisation symbols
! (q65_ccf_22) finds over the whole passband. Two things keep a signal off that list, however well it stands out:
!
!   - the curve's strength is a sum of the sound's power, and one median and one spread are taken over the whole
!     passband. A receiver whose passband falls off - on Bent LA0GE's 70 cm EME recordings the noise at 3500 Hz lies
!     16 dB below that at 1500 Hz - has quiet noise there, and a signal that is 61 times the spread of its own
!     surroundings does not reach six times the band's;
!   - the search takes the curve's twenty highest BINS and then leaves out those that are no peak. A few strong
!     stations fill the twenty, and a weaker one's peak is never looked at.
!
! With N, behind WSJT-X's own list and in front of its walk, the same curve of the single period is gone through once
! more: every peak that is six times the band's spread above its median, or six times that of its own surroundings
! (250 Hz to either side), and is not on the list is put BEHIND it - the strongest first, 40 at the most: up to 20 of
! them that do not lie among the tones of a signal twice as strong, then the strongest of the others. WSJT-X's list
! stays in front as it was, so the walk is made as without N first, and nothing is read later than without it.
!
! It is done for a decode's first walk alone - a second one is the averages' -, not with a drift search (Max Drift,
! and C's second look: the search has another curve then), and not for a passband of less than a hundred bins.
!
! In the NA VHF Contest (Q65-60A) WSJT-X looks once more at every signal of the list that was not read, against the
! list of the callers. That second look has as much room as the list (q65_decode.f90's nqf and retry, WSJT-X's 20
! places before), so what N found and the walk did not read is looked at again as WSJT-X's own signals are.
! With more places two of them lie beside one signal more often, and WSJT-X prints it for each: with N the host says a
! period's message once (decode_q65.f90).
!
! N finds, and reads nothing itself. Above 3000 Hz the fine search is deaf without W (add=2048): the two belong together.
!
! The first of the two is an idea of Q65Lib's (Carsten Groen OZ9AAR), written anew from its description.
!
! WSJT-X's q65_decode.f90 calls the two routines in one line each (test/q65_verbatim holds the lines).
! Unit test: test/fortran/q65_near.f90; rows 105 to 110 of test/decode/q65add2.sh.
module q65_near
  implicit none
  private
  public :: q65_near_new,q65_near_more

  integer, parameter :: MORE=40             !so many signals more at the most ...
  integer, parameter :: CLEAR=20            !... of them first so many that lie under no strong one
  real, parameter :: STRONG=6.0             !a signal of the list: WSJT-X's own six
  real, parameter :: AROUND=250.0           !Hz to either side: a peak's own surroundings
  integer, parameter :: AROUND_BINS=30      !and no fewer bins than these
  integer, parameter :: FEWEST=100          !bins of a passband worth it

  logical, save :: walked=.true.            !the decode's first walk is made, or none has begun

contains

! A decode begins.
  subroutine q65_near_new()
    walked=.false.
  end subroutine q65_near_new

! In front of the walk: the signals WSJT-X's list has not.
  subroutine q65_near_more()
    use q65, only: q65_work,candidates,ncand,mode_q65,df,dtstep,nfa,nfb,max_drift
    use q65_additions, only: q65_addition,Q65_ADD_N,q65_tally,Q65_T_NEAR_WALK,Q65_T_NEAR_MORE,Q65_T_NEAR_OWN
    real, allocatable :: c(:),score(:),near(:)
    integer, allocatable :: lagof(:),bin(:),order(:)
    logical, allocatable :: listed(:)
    real :: fs(MORE+20),ss(MORE+20)          !the signals that throw a shadow: their frequency and strength
    real :: ave,rms,f,width
    integer :: iz,ia,ib,i,j,k,m,np,ns,nplain,nclear,nroom,pass

    if(walked) return
    walked=.true.
    if(.not.q65_addition(Q65_ADD_N) .or. max_drift.ne.0) return
    if(.not.q65_work%spectra_valid .or. .not.allocated(q65_work%prepared)) return
    iz=size(q65_work%prepared,1)
    ia=max(1,int(max(nfa,100)/df))           !WSJT-X's passband (q65_ccf_22)
    ib=min(iz,int(min(nfb,4900)/df))
    if(ib-ia.lt.FEWEST) return

    allocate(c(iz),lagof(iz),bin(iz),score(iz),near(iz),order(iz),listed(iz))
    call curve(q65_work%prepared,iz,size(q65_work%prepared,2),ia,ib,c,lagof)
    call spread(c(ia:ib),ib-ia+1,ave,rms)
    if(rms.le.0.) return

    np=0
    do i=ia,ib
       if(c(i).le.0.) cycle
       if(c(i).lt.maxval(c(max(1,i-mode_q65):min(iz,i+mode_q65)))) cycle     !no peak
       np=np+1
       bin(np)=i
       score(np)=(c(i)-ave)/rms
       near(np)=stands_out(c,iz,ia,ib,i,rms)
       if(max(score(np),near(np)).lt.STRONG) np=np-1
    enddo
    if(np.eq.0) return
    listed(1:np)=.false.
    do m=1,np
       do k=1,ncand
          if(nint(candidates(k,3)/df).eq.bin(m) .and. nint(candidates(k,2)/dtstep).eq.lagof(bin(m))) listed(m)=.true.
       enddo
    enddo
    call indexx(max(score(1:np),near(1:np)),np,order)

    ns=min(ncand,20)
    fs(1:ns)=candidates(1:ns,3)
    ss(1:ns)=candidates(1:ns,1)
    nplain=ncand
    nroom=min(size(candidates,1),nplain+MORE)
    nclear=0
    width=mode_q65*df                        !a tone
    do pass=1,2                              !1: those under no strong signal; 2: the others
       do j=np,1,-1
          m=order(j)
          if(listed(m)) cycle
          if(ncand.ge.nroom .or. (pass.eq.1 .and. nclear.ge.CLEAR)) exit
          f=bin(m)*df
          if(pass.eq.1) then
             if(any(ss(1:ns).ge.2*max(score(m),near(m)) .and. f.ge.fs(1:ns)-20*width .and. f.le.fs(1:ns)+65*width)) cycle
             ns=ns+1
             fs(ns)=f
             ss(ns)=max(score(m),near(m))
             nclear=nclear+1
          endif
          listed(m)=.true.
          ncand=ncand+1
          candidates(ncand,1)=max(score(m),near(m))
          candidates(ncand,2)=lagof(bin(m))*dtstep
          candidates(ncand,3)=f
          call q65_tally(Q65_T_NEAR_MORE)
          if(score(m).lt.STRONG) call q65_tally(Q65_T_NEAR_OWN)
       enddo
    enddo
    if(ncand.gt.nplain) call q65_tally(Q65_T_NEAR_WALK)
  end subroutine q65_near_more

! The curve of WSJT-X's q65_ccf_22 without a drift: a bin's greatest sum of the 22 symbols less its average, and the
! lag it has it at.
  subroutine curve(s,iz,jz,ia,ib,c,lagof)
    use q65, only: isync,NSTEP,lag1,lag2,j0
    integer, intent(in) :: iz,jz,ia,ib
    real, intent(in) :: s(iz,jz)
    real, intent(out) :: c(iz)
    integer, intent(out) :: lagof(iz)
    real :: a(ia:ib),avg(ia:ib)
    integer :: lag,k,j
    avg=0.
    do j=1,jz
       avg=avg+s(ia:ib,j)
    enddo
    c=0.
    lagof=0
    do lag=lag1,lag2
       a=0.
       do k=1,22
          j=NSTEP*(isync(k)-1)+1+lag+j0
          if(j.ge.1 .and. j.le.jz) a=a+s(ia:ib,j)
       enddo
       a=a-(22.0/jz)*avg
       where(a.gt.c(ia:ib))
          c(ia:ib)=a
          lagof(ia:ib)=lag
       end where
    enddo
  end subroutine curve

! WSJT-X's measure of a curve's noise: its median, and the step from there to the 84th percentile.
  subroutine spread(c,n,ave,rms)
    integer, intent(in) :: n
    real, intent(in) :: c(n)
    real, intent(out) :: ave,rms
    real :: base
    call pctile(c,n,50,ave)
    call pctile(c,n,84,base)
    rms=base-ave
  end subroutine spread

! How far bin i stands out of its own surroundings - asked where they are quieter than the band, else nought.
  real function stands_out(c,iz,ia,ib,i,rms)
    use q65, only: df
    integer, intent(in) :: iz,ia,ib,i
    real, intent(in) :: c(iz),rms
    real :: ave,own
    integer :: half,i1,i2
    stands_out=0.
    half=max(AROUND_BINS,nint(AROUND/df))
    i1=max(ia,i-half)
    i2=min(ib,i+half)
    call spread(c(i1:i2),i2-i1+1,ave,own)
    if(own.gt.0. .and. own.lt.rms) stands_out=(c(i)-ave)/own
  end function stands_out

end module q65_near
