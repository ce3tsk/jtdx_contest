! CE3TSK 2026-12-26 (Q65_PLAN.md 8s, decisions 44 and 45; TODO.md 3.-431): F - the same arithmetic, laid out for the
! processor.
!
! Where the Q65 decoder's time goes was measured on the runtime set (wav/files/q65_sets, TODO.md 3.-429): the code's
! decoding by belief propagation, the search over the list of the DX call's messages, the search for the
! synchronisation symbols with its drift search, and a sort of twelve thousand values and more for one percentile.
! In all four the processor adds or multiplies one number at a time, whatever the compiler is allowed: a test of
! the bounds stands in the innermost loop, or the routine is written out number by number.
!
! F is each of the four once more WITH THE ORIGINAL'S ARITHMETIC, OPERATION FOR OPERATION, IN THE ORIGINAL'S ORDER
! - only laid out so that the processor does several numbers at a time. What comes of it is the original's result
! to the last bit, so with F the decoder prints what it prints without F, and sooner. F IS FOR SPECTRA: values that
! are numbers and not below nought. Handed anything else - a value that is no number, one below nought, a nought
! with a minus - a routine of F's does nothing and the original is called (the decoder hands over nothing else;
! the sums' and the greatest's meaning for such values is the original's to say):
!   - the belief propagation: lib/q65/q65_fast.c (WSJT-X's qra_extrinsic);
!   - the list search, q65_fast_ccf_85 (WSJT-X's q65_ccf_85): for every message of the list, every lag and every
!     frequency within F Tol the 85 symbols' energies are added up, symbol after symbol, and what is asked of the
!     sums is each message's greatest and where it is first found. The sums of one lag are made in a row of their
!     own for a block of eight messages, the bounds taken out of the innermost loop - a plain addition of two
!     rows - and the greatest is taken lag by lag. The blocks are made side by side in D's threads when D is on:
!     each message's greatest and its place are its own, and the messages are gone through in their order
!     afterwards, so nothing depends on the threads;
!   - the search for the sync symbols, q65_fast_ccf_22 (WSJT-X's q65_ccf_22): the sum over the 22 symbols for all
!     frequencies of one lag and one drift as a row. Its beginning and its end - the range, the best place, the
!     list of the period's signals - are WSJT-X's text statement for statement (test/q65_wiring.sh holds them to
!     it); where a frequency has nothing above nought WSJT-X's loop keeps the lag of the frequency before, and
!     so does this;
!   - the percentile of the fine search, q65_fast_pctile (decision 45: Q65's own, lib/pctile.f90 is every
!     mode's and is not touched): the value asked for is the j-th smallest, and it is found by selection
!     (Hoare's FIND) where pctile sorts all the values.
!
! And since 2026-12-27 (Q65_PLAN.md 8v), for the many first steps B, H and T make:
!   - a step's own decoding attempts side by side, q65_fast_q012 (WSJT-X's q65_dec_q012): the passes and the fading
!     widths, up to some thirty attempts on the same symbols, nearly all of which fail. In D's threads; the first in
!     WSJT-X's order that reads something is the one kept (lib/q65/q65_side.f90, q65_side_attempts);
!   - the list search once for all the places of a look, q65_fast_table: a sum depends on the spectra, the message,
!     the lag and the ABSOLUTE frequency of its synchronisation tone, not on the signal that asks. For each message
!     and frequency the greatest over the lags is kept, with the first lag that has it, and a question is answered
!     from them; frequencies nobody asked for yet are made then. With B alone (without it one place asks), and not
!     of spectra M1 has rescaled for one signal. A table is taken only for the very spectra it was made of;
!   - time steps that hold nothing - H's, before the symbol it begins at - are passed over in the sums.
!
! WSJT-X'S FILES ASK FIRST and are otherwise as they were: a line in front of WSJT-X's own call, which stays
! (test/q65_verbatim has the eight lines - five in q65.f90 at its calls of the two searches and of its own decode, one in q65_loops.f90
! at its percentile, two in q65.c). Our own files ask the same way (q65_late.f90's two searches, q65_side.f90's
! copy of the fine search).
!
! NOT LEFT TO READING: with the test's setting (jtdxjt9 --q65 -0 fasttest=1) every one of the four is made BOTH
! WAYS from the same input, everything it gives is compared bit for bit, a difference is counted, and the
! original's result stands. The file mode says the counts at its end (test/decode/q65add2.sh, F's rows). And that
! the comparison itself would notice: fasttest=2 to 6 spoils F's result of one of the four by its last bit before
! it is compared (2 the belief propagation, 3 the list search, 4 the search for the sync symbols, 5 the
! percentile, 6 the attempts) - every such comparison has to be counted as not the same, and the lines stay the original's.
!
! ON BY DEFAULT since 2026-12-27 (the operator: "yes, switch the fast routines on by default"; Q65_PLAN.md 8u): this
! module does nothing until it is asked, and both of the decoder's hosts ask - the file mode unless it is given
! -0 fast=0 (q65_files.f90), the running program unless its settings file says Q65Fast=false under [Common]
! (q65_program.f90, the block's lq65fast). F is not an addition - it
! reads nothing that is not read without it - and is no bit of add=. ON A PROCESSOR THAT IS NEITHER AN X86-64 NOR
! A 64-BIT ARM F IS OFF WHATEVER IS ASKED: the belief propagation is written with those processors' instructions
! (ARM, Apple's processors among them, since 2026-12-26: Q65_PLAN.md 8t, test/arm/q65_arm.py).
!
! NO FUSED MULTIPLY-ADD (2026-12-26, a code review's finding; Q65_PLAN.md decision 47). A compiler that may fuse a
! product and a sum into one operation - gfortran with -march=native or -mfma - rounds once where the text rounds
! twice, and it fuses in F's layout what it does not fuse in WSJT-X's: the product taken off each sum of the search
! for the sync symbols (reproduced: on such a build every one of those searches came out with other last bits than
! WSJT-X's, by F's own test). So this file and WSJT-X's q65.f90 are compiled without fusing (CMakeLists.txt,
! -ffp-contract=off, as MSK144's fast searches) - which changes nothing on a build that fuses nothing: every
! ordinary PC build. On ARM a compiler fuses unasked; q65_fast.c has the flag too. test/q65_fusing.sh compiles the two with fusing allowed: with the build's flag
! F's unit passes, without it the search for the sync symbols is not WSJT-X's.
module q65_fast

  use, intrinsic :: iso_c_binding, only: c_int

  implicit none
  private
  public :: q65_fast_set,q65_fast_asked,q65_fast_on,q65_fast_test,q65_fast_way,q65_fast_note,q65_fast_counts
  public :: q65_fast_report,q65_fast_reported
  public :: q65_fast_spoilt,q65_fast_threads,q65_fast_threads_most
  public :: q65_fast_same,q65_fast_same_all,q65_fast_spectra
  public :: Q65_F_DECODE,Q65_F_LIST,Q65_F_SYNC,Q65_F_PCT,Q65_F_TRIES,Q65_F_KINDS
  public :: q65_fast_scaled,q65_fast_is_scaled,q65_fast_answered,q65_fast_answers,q65_fast_tries_threads

  integer, parameter :: Q65_F_DECODE=1         !the belief propagation (q65_fast.c)
  integer, parameter :: Q65_F_LIST=2           !the list search
  integer, parameter :: Q65_F_SYNC=3           !the search for the sync symbols
  integer, parameter :: Q65_F_PCT=4            !the fine search's percentile
  integer, parameter :: Q65_F_TRIES=5          !a step's decoding attempts side by side (2026-12-27)
  integer, parameter :: Q65_F_KINDS=5

  logical, save :: asked=.false.               !F is asked for
  logical, save :: report=.false.              !the file mode was asked about F by name: it says at its end what F did
  logical, save :: both=.false.                !the test's: every routine both ways, compared; the original's stands
  integer, save :: spoil=0                     !the test's: the kind whose result of F's is spoilt before it is compared
  integer, save :: nmade(Q65_F_KINDS)=0        !since the program began, of each kind: made F's way,
  integer, save :: ncompared(Q65_F_KINDS)=0    !  made both ways and compared,
  integer, save :: ndiffer(Q65_F_KINDS)=0      !  and of those, not the same
  integer, save :: nthreads=0                  !the most threads a list search was shared out over
  integer, save :: nttries=0                   !the most threads a step's attempts were shared out over
  integer, save :: nanswers=0                  !list searches answered from a table made before
  logical, save :: scaled=.false.              !M1 has rescaled the spectra of the step that is being made

  interface
     integer(c_int) function q65_fast_have() bind(C,name='q65_fast_have')   !lib/q65/q65_fast.c: 1 on an x86-64 and a 64-bit ARM
       import :: c_int
     end function q65_fast_have
     subroutine q65_fast_c_set(mode) bind(C,name='q65_fast_c_set')         !what the belief propagation is to do
       import :: c_int
       integer(c_int), value :: mode
     end subroutine q65_fast_c_set
     subroutine q65_fast_c_counts(made,compared,differ) bind(C,name='q65_fast_c_counts')   !and what it did
       import :: c_int
       integer(c_int), intent(out) :: made,compared,differ
     end subroutine q65_fast_c_counts
  end interface

contains

! Asked for or not (the file mode's -0 fast=N).
  subroutine q65_fast_set(n)
    integer, intent(in) :: n
    asked=n.ne.0
    call told()
  end subroutine q65_fast_set

  logical function q65_fast_asked()
    q65_fast_asked=asked
  end function q65_fast_asked

! Whether the file mode says at its end what F did: only where fast= or fasttest= was given.
  subroutine q65_fast_report()
    report=.true.
  end subroutine q65_fast_report

  logical function q65_fast_reported()
    q65_fast_reported=report
  end function q65_fast_reported

! Asked for, and this processor has it.
  logical function q65_fast_on()
    q65_fast_on=asked .and. q65_fast_have().ne.0
  end function q65_fast_on

! The test's (the file mode's -0 fasttest=N): 1 every routine both ways; 2 to 5 the same, and F's result of one
! kind - N-1 - spoilt by its last bit before it is compared.
  subroutine q65_fast_test(n)
    integer, intent(in) :: n
    both=n.ge.1
    spoil=0
    if(n.ge.2 .and. n.le.Q65_F_KINDS+1) spoil=n-1
    call told()
  end subroutine q65_fast_test

! The belief propagation is C's (lib/q65/q65_fast.c), and the codec's C files ask nothing of Fortran: it is TOLD
! what to do whenever that changes - q65_fast_way's answer, and 3 for both ways with its result spoilt.
  subroutine told()
    integer :: mode
    mode=q65_fast_way()
    if(mode.eq.2 .and. q65_fast_spoilt(Q65_F_DECODE)) mode=3
    call q65_fast_c_set(int(mode,c_int))
  end subroutine told

  logical function q65_fast_spoilt(kind)
    integer, intent(in) :: kind
    q65_fast_spoilt=both .and. spoil.eq.kind
  end function q65_fast_spoilt

! What a routine is to do: 0 nothing - the original is called; 1 F's way; 2 both ways, compared, and the
! original's result stands.
  integer function q65_fast_way()
    q65_fast_way=0
    if(.not.q65_fast_on()) return
    q65_fast_way=1
    if(both) q65_fast_way=2
  end function q65_fast_way

! One more of a kind: what 1 made F's way, 2 compared, 3 not the same. (The decodings are counted in C.)
  subroutine q65_fast_note(kind,what)
    integer, intent(in) :: kind,what
    if(kind.lt.1 .or. kind.gt.Q65_F_KINDS) return
    select case(what)
    case(1)
       !$omp atomic
       nmade(kind)=nmade(kind)+1
    case(2)
       !$omp atomic
       ncompared(kind)=ncompared(kind)+1
    case(3)
       !$omp atomic
       ndiffer(kind)=ndiffer(kind)+1
    end select
  end subroutine q65_fast_note

  subroutine q65_fast_counts(made,compared,differ)
    integer, intent(out) :: made(Q65_F_KINDS),compared(Q65_F_KINDS),differ(Q65_F_KINDS)
    integer(c_int) :: m,c,d
    made=nmade
    compared=ncompared
    differ=ndiffer
    call q65_fast_c_counts(m,c,d)          !the decodings: lib/q65/q65_fast.c's own counts
    made(Q65_F_DECODE)=int(m)
    compared(Q65_F_DECODE)=int(c)
    differ(Q65_F_DECODE)=int(d)
  end subroutine q65_fast_counts

! The threads a list search is shared out over (said before its threads begin), and the most so far.
  subroutine q65_fast_threads(n)
    integer, intent(in) :: n
    nthreads=max(nthreads,n)
  end subroutine q65_fast_threads

  integer function q65_fast_threads_most()
    q65_fast_threads_most=nthreads
  end function q65_fast_threads_most

! M1 (lib/q65/q65_agc.f90) says here whether it changed the spectra of the step that begins: they are another signal's
! alone then, and a table of the list search made of them would be asked by nobody else.
  subroutine q65_fast_scaled(l)
    logical, intent(in) :: l
    scaled=l
  end subroutine q65_fast_scaled

  logical function q65_fast_is_scaled()
    q65_fast_is_scaled=scaled
  end function q65_fast_is_scaled

  subroutine q65_fast_answered()
    nanswers=nanswers+1
  end subroutine q65_fast_answered

  integer function q65_fast_answers()
    q65_fast_answers=nanswers
  end function q65_fast_answers

  integer function q65_fast_tries_threads(n)
    integer, intent(in) :: n
    nttries=max(nttries,n)
    q65_fast_tries_threads=nttries
  end function q65_fast_tries_threads

! The same to the last bit (a comparison of values takes two noughts of different sign for the same, and a value
! that is no number for another than itself).
  logical function q65_fast_same(a,b)
    real, intent(in) :: a,b
    q65_fast_same=transfer(a,0).eq.transfer(b,0)
  end function q65_fast_same

  logical function q65_fast_same_all(a,b,n)
    integer, intent(in) :: n
    real, intent(in) :: a(n),b(n)
    q65_fast_same_all=.true.
    if(n.ge.1) q65_fast_same_all=all(transfer(a,0,n).eq.transfer(b,0,n))
  end function q65_fast_same_all

! Whether each of n values is a number that is not below nought, and no nought has a minus - what F's routines are
! for. By the bits: such a value's, read as a whole number, are from nought up to below infinity's.
  logical function q65_fast_spectra(a,n)
    integer, intent(in) :: n
    real, intent(in) :: a(n)
    integer, parameter :: INFINITY=int(z'7F800000')
    integer :: i,k,other
    other=0
    do i=1,n
       k=transfer(a(i),0)
       other=max(other,merge(1,0,k.lt.0 .or. k.ge.INFINITY))
    enddo
    q65_fast_spectra=other.eq.0
  end function q65_fast_spectra

end module q65_fast

! The fine search's percentile (decision 45). WSJT-X's q65_loops.f90 and its copy in q65_side.f90 ask here in front
! of their own call of pctile, with pctile's arguments: ifast 0 - nothing done, pctile is called; 1 - xpct is what
! pctile gives.
subroutine q65_fast_pctile(x,npts,npct,xpct,ifast)

  use q65_fast, only: q65_fast_way,q65_fast_note,q65_fast_same,q65_fast_spoilt,q65_fast_spectra,Q65_F_PCT
  implicit none
  integer, intent(in) :: npts,npct
  real, intent(in) :: x(npts)
  real, intent(inout) :: xpct
  integer, intent(out) :: ifast
  real, allocatable :: w(:)
  real :: xfast
  integer :: j,way

  ifast=0
  way=q65_fast_way()
  if(way.eq.0 .or. npts.lt.1) return
  if(.not.q65_fast_spectra(x,npts)) return   !a value that is no number, one below nought, a nought with a minus: the sort's
  allocate(w(npts))
  w=x
  j=nint(npts*0.01*npct)                   !(pctile's own place)
  if(j.lt.1) j=1
  if(j.gt.npts) j=npts
  call q65_fast_kth(w,npts,j,xfast)
  ifast=1
  if(way.eq.1) then
     xpct=xfast
     call q65_fast_note(Q65_F_PCT,1)
     return
  endif
  if(q65_fast_spoilt(Q65_F_PCT)) xfast=nearest(xfast,1.0)
  call pctile(x,npts,npct,xpct)            !both ways: pctile's stands
  call q65_fast_note(Q65_F_PCT,2)
  if(.not.q65_fast_same(xpct,xfast)) call q65_fast_note(Q65_F_PCT,3)

  return
end subroutine q65_fast_pctile

! The k-th smallest of a(1:n), 1 <= k <= n, by selection (Hoare's FIND); a is rearranged. For values that are
! numbers.
subroutine q65_fast_kth(a,n,k,val)

  implicit none
  integer, intent(in) :: n,k
  real, intent(inout) :: a(n)
  real, intent(out) :: val
  integer :: l,r,i,j
  real :: p,t

  l=1
  r=n
  do while(l.lt.r)
     p=a(k)
     i=l
     j=r
     do
        do while(a(i).lt.p)
           i=i+1
        enddo
        do while(p.lt.a(j))
           j=j-1
        enddo
        if(i.le.j) then
           t=a(i)
           a(i)=a(j)
           a(j)=t
           i=i+1
           j=j-1
        endif
        if(i.gt.j) exit
     enddo
     if(j.lt.k) l=i
     if(k.lt.i) r=j
  enddo
  val=a(k)

  return
end subroutine q65_fast_kth

! The list search. WSJT-X's q65.f90 (twice in q65_dec0) and our q65_late.f90 ask here in front of their own call of
! q65_ccf_85, with its arguments: ifast 0 - nothing done, q65_ccf_85 is called; 1 - everything q65_ccf_85 gives
! is given.
subroutine q65_fast_ccf_85(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1,ifast)

  use q65, only: q65_work,ncw,q65_ccf_85
  use q65_fast, only: q65_fast_way,q65_fast_note,q65_fast_same,q65_fast_same_all,q65_fast_spoilt,q65_fast_spectra,Q65_F_LIST
  implicit none
  integer, intent(in) :: iz,jz,nfqso,ia,ia2
  real :: s1(iz,jz)
  integer, intent(inout) :: ipk,jpk,imsg_best
  real, intent(inout) :: f0,xdt,better,ccf1(-ia2:ia2)
  integer, intent(out) :: ifast
  real, allocatable :: ccf1f(:),bestf(:)
  real :: f0f,xdtf,betterf
  integer :: ipkf,jpkf,imsgf,way,n
  logical :: same,made

  ifast=0
  way=q65_fast_way()
  if(way.eq.0) return
  if(.not.q65_fast_spectra(s1,iz*jz)) return   !no spectra: q65_ccf_85's
  ifast=1
  if(way.eq.1) then
     call q65_fast_table(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1,made)
     if(.not.made) call q65_fast_list(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1)
     call q65_fast_note(Q65_F_LIST,1)
     return
  endif
  n=max(ncw,0)                             !both ways, from the same input; q65_ccf_85's stands
  allocate(ccf1f(-ia2:ia2),bestf(n))
  ccf1f=ccf1
  f0f=f0
  xdtf=xdt
  call q65_fast_table(s1,iz,jz,nfqso,ia,ia2,ipkf,jpkf,f0f,xdtf,imsgf,betterf,ccf1f,made)
  if(.not.made) call q65_fast_list(s1,iz,jz,nfqso,ia,ia2,ipkf,jpkf,f0f,xdtf,imsgf,betterf,ccf1f)
  if(n.gt.0) bestf=q65_work%best_list(1:n)
  if(q65_fast_spoilt(Q65_F_LIST)) betterf=nearest(betterf,1.0)
  call q65_ccf_85(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1)
  same=ipk.eq.ipkf .and. jpk.eq.jpkf .and. imsg_best.eq.imsgf .and. q65_fast_same(f0,f0f) .and.   &
       q65_fast_same(xdt,xdtf) .and. q65_fast_same(better,betterf) .and. q65_fast_same_all(ccf1,ccf1f,2*ia2+1)
  if(same .and. n.gt.0) same=q65_fast_same_all(q65_work%best_list(1:n),bestf,n)
  call q65_fast_note(Q65_F_LIST,2)
  if(.not.same) call q65_fast_note(Q65_F_LIST,3)

  return
end subroutine q65_fast_ccf_85

! What q65_ccf_85 gives: the place and the lag of the greatest sum of the list's messages, its message, how far it
! stands above the next message's greatest (better), each message's greatest (the module's best_list, the best
! message's at nought), and the best message's sums at its lag (ccf1) - f0, xdt and ccf1 only when a message has a
! sum above nought, as WSJT-X's routine leaves them.
subroutine q65_fast_list(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1)

  use q65, only: q65_work,ncw,codewords,i0,j0,lag1,lag2,mode_q65,df,dtstep,isync,NSTEP
  use q65_callers, only: Q65_MAX_CODEWORDS
  use q65_side, only: q65_side_threads_now
  use q65_fast, only: q65_fast_threads
  implicit none
  integer, parameter :: MB=8               !messages a block
  integer, intent(in) :: iz,jz,nfqso,ia,ia2
  real :: s1(iz,jz)
  integer, intent(out) :: ipk,jpk,imsg_best
  real, intent(inout) :: f0,xdt,ccf1(-ia2:ia2)
  real, intent(out) :: better
  real, allocatable :: cmax(:),row(:)
  integer, allocatable :: cip(:),cjp(:)
  integer :: itone(85)
  integer :: iia,nblk,nthr,ib,m0,nb,imsg,i,j,k,ioff,ilo,ihi,ki0,kj0,klag1,klag2,kmode
  real :: ccf_best,ccfmax

  if(.not.allocated(q65_work%best_list)) allocate(q65_work%best_list(Q65_MAX_CODEWORDS))
  ipk=0
  jpk=0
  ccf_best=0.
  imsg_best=-1
  iia=200.0/df
  ki0=i0                                   !(the module's are pointers into the decoder's state: read here, once)
  kj0=j0
  klag1=lag1
  klag2=lag2
  kmode=mode_q65
  if(ncw.ge.1) then
     allocate(cmax(ncw),cip(ncw),cjp(ncw))
     nblk=(ncw+MB-1)/MB
     nthr=max(1,min(q65_side_threads_now(),nblk))
     call q65_fast_threads(nthr)
     !$omp parallel do if(nthr.gt.1) num_threads(nthr) schedule(dynamic,1) default(shared) private(ib,m0,nb)
     do ib=1,nblk
        m0=(ib-1)*MB+1
        nb=min(MB,ncw-m0+1)
        call q65_fast_list_block(s1,iz,jz,ia,ia2,iia,ki0,kj0,klag1,klag2,kmode,nb,codewords(:,m0:m0+nb-1),   &
             cmax(m0:m0+nb-1),cip(m0:m0+nb-1),cjp(m0:m0+nb-1))
     enddo
     !$omp end parallel do
     do imsg=1,ncw                          !in the messages' order: the first greatest is the one kept
        ccfmax=cmax(imsg)
        if(ccfmax.gt.ccf_best) then
           ccf_best=ccfmax
           ipk=cip(imsg)
           jpk=cjp(imsg)
           f0=nfqso + ipk*df
           xdt=jpk*dtstep
           imsg_best=imsg
        endif
        q65_work%best_list(imsg)=ccfmax
     enddo
  endif

  if(imsg_best.gt.0) then                  !the best message's sums at its lag
     i=1
     k=0
     do j=1,85
        if(j.eq.isync(i)) then
           i=i+1
           itone(j)=0
        else
           k=k+1
           itone(j)=codewords(k,imsg_best) + 1
        endif
     enddo
     allocate(row(-ia2:ia2))
     row=0.
     do k=1,85
        j=kj0 + NSTEP*(k-1) + 1 + jpk
        if(j.lt.1 .or. j.gt.jz) cycle
        ioff=ki0+kmode*itone(k)
        ilo=max(-ia2,iia-ioff)
        ihi=min(ia2,iz-ioff)
        if(ilo.le.ihi) row(ilo:ihi)=row(ilo:ihi) + s1(ioff+ilo:ioff+ihi,j)
     enddo
     ccf1=row
  endif

  better=0.
  if(imsg_best.gt.0) then
     q65_work%best_list(imsg_best)=0.
     if(maxval(q65_work%best_list(1:ncw))>0.) better=ccf_best/maxval(q65_work%best_list(1:ncw))
  endif

  return
end subroutine q65_fast_list

! A block of nb messages of the list (cw: their code words): each one's greatest sum over the lags and the
! frequencies within F Tol (-ia to ia), and the frequency step and lag at which it is first found - WSJT-X's
! maxval and maxloc of its sums, which go through the frequencies of a lag and then to the next lag. A message
! with nothing above nought has nought, and its place is not asked. Made in D's threads: it reads what it is
! handed and nothing of the module's but two constants.
subroutine q65_fast_list_block(s1,iz,jz,ia,ia2,iia,i0,j0,lag1,lag2,mode_q65,nb,cw,cmax,cip,cjp)

  use q65, only: isync,NSTEP
  implicit none
  integer, intent(in) :: iz,jz,ia,ia2,iia,i0,j0,lag1,lag2,mode_q65,nb
  real, intent(in) :: s1(iz,jz)
  integer, intent(in) :: cw(63,nb)
  real, intent(out) :: cmax(nb)
  integer, intent(out) :: cip(nb),cjp(nb)
  integer :: jempty,itone(85,nb),m,i,k,j,lag,ioff,ilo,ihi
  real, allocatable :: rows(:,:)

  call q65_fast_empty(s1,iz,jz,jempty)     !(sums of what is not below nought: a time step of noughts changes no bit)
  allocate(rows(-ia2:ia2,nb))
  do m=1,nb
     i=1
     k=0
     do j=1,85
        if(j.eq.isync(i)) then
           i=i+1
           itone(j,m)=0
        else
           k=k+1
           itone(j,m)=cw(k,m) + 1
        endif
     enddo
  enddo
  cmax=0.
  cip=0
  cjp=0
  do lag=lag1,lag2
     rows=0.
     do k=1,85
        j=j0 + NSTEP*(k-1) + 1 + lag
        if(j.le.jempty .or. j.gt.jz) cycle
        do m=1,nb
           ioff=i0+mode_q65*itone(k,m)
           ilo=max(-ia2,iia-ioff)
           ihi=min(ia2,iz-ioff)
           if(ilo.le.ihi) rows(ilo:ihi,m)=rows(ilo:ihi,m) + s1(ioff+ilo:ioff+ihi,j)
        enddo
     enddo
     do m=1,nb
        if(maxval(rows(-ia:ia,m)).gt.cmax(m)) then
           do i=-ia,ia
              if(rows(i,m).gt.cmax(m)) then
                 cmax(m)=rows(i,m)
                 cip(m)=i
                 cjp(m)=lag
              endif
           enddo
        endif
     enddo
  enddo

  return
end subroutine q65_fast_list_block

! The search for the sync symbols. WSJT-X's q65.f90 (twice in q65_dec0) and our q65_late.f90 ask here in front of
! their own call of q65_ccf_22, with its arguments: ifast 0 - nothing done, q65_ccf_22 is called; 1 - everything
! q65_ccf_22 gives is given (the place, the curve, and the module's drift and list of the period's signals).
subroutine q65_fast_ccf_22(s1,iz,jz,nfqso,ntol,ipk,jpk,f0,xdt,ccf2,ifast)

  use q65, only: q65_work,drift,ncand,candidates,q65_ccf_22
  use q65_additions, only: Q65_MAXLIST
  use q65_fast, only: q65_fast_way,q65_fast_note,q65_fast_same,q65_fast_same_all,q65_fast_spoilt,q65_fast_spectra,Q65_F_SYNC
  implicit none
  integer, intent(in) :: iz,jz,nfqso,ntol
  real :: s1(iz,jz)
  integer, intent(inout) :: ipk,jpk
  real, intent(inout) :: f0,xdt,ccf2(iz)
  integer, intent(out) :: ifast
  real, allocatable :: ccf2f(:),timef(:)
  real :: f0f,xdtf,driftf,candf(Q65_MAXLIST,3)
  integer :: ipkf,jpkf,ncandf,way
  logical :: same

  ifast=0
  way=q65_fast_way()
  if(way.eq.0) return
  if(.not.q65_fast_spectra(s1,iz*jz)) return   !no spectra: q65_ccf_22's
  ifast=1
  if(way.eq.1) then
     call q65_fast_sync(s1,iz,jz,nfqso,ntol,ipk,jpk,f0,xdt,ccf2)
     call q65_fast_note(Q65_F_SYNC,1)
     return
  endif
  allocate(ccf2f(iz),timef(iz))             !both ways, from the same input; q65_ccf_22's stands
  ccf2f=ccf2
  call q65_fast_sync(s1,iz,jz,nfqso,ntol,ipkf,jpkf,f0f,xdtf,ccf2f)
  driftf=drift
  ncandf=ncand
  candf=candidates
  timef=0.
  if(allocated(q65_work%timing)) timef=q65_work%timing(1:iz)
  if(q65_fast_spoilt(Q65_F_SYNC)) xdtf=nearest(xdtf,1.0)
  call q65_ccf_22(s1,iz,jz,nfqso,ntol,ipk,jpk,f0,xdt,ccf2)
  same=ipk.eq.ipkf .and. jpk.eq.jpkf .and. ncand.eq.ncandf .and. q65_fast_same(f0,f0f) .and.   &
       q65_fast_same(xdt,xdtf) .and. q65_fast_same(drift,driftf) .and. q65_fast_same_all(ccf2,ccf2f,iz) .and.   &
       q65_fast_same_all(candidates,candf,3*Q65_MAXLIST)
  if(same .and. allocated(q65_work%timing)) same=q65_fast_same_all(q65_work%timing(1:iz),timef,iz)
  call q65_fast_note(Q65_F_SYNC,2)
  if(.not.same) call q65_fast_note(Q65_F_SYNC,3)

  return
end subroutine q65_fast_ccf_22

! WSJT-X's q65_ccf_22 with its loop over the frequencies, the lags and the drifts laid out as rows. Everything
! before that loop and everything behind it is WSJT-X's text (test/q65_wiring.sh).
subroutine q65_fast_sync(s1,iz,jz,nfqso,ntol,ipk,jpk,f0,xdt,ccf2)

  use q65, only: q65_work,nfa,nfb,df,max_drift,drift,ncand,candidates,lag1,lag2,j0,i0,dtstep,ftol,mode_q65,   &
       isync,NSTEP
  implicit none
  integer :: iz,jz,nfqso,ntol,ipk,jpk
  real :: f0,xdt
  real s1(iz,jz)
  real ccf2(iz)                               !Orange sync curve
  real tmp(20,3)
  real, pointer :: xdt2(:),s1avg(:)
  integer, pointer :: indx(:)
  real, allocatable :: row(:),cm(:)
  integer, allocatable :: lg(:),dr(:)
  integer, parameter :: NOLAG=-99999          !no lag: the frequency had nothing above nought
  integer :: ia,ib,i,j,k,kk,n,lag,idrift,ish,ilo,ihi,ibest,lagpk,lagbest,idrift_max,idrift_best,jzz,maxcand,i3,i4
  real :: ccft,ccfmax,ccfbest,c22,ave,base,rms,f,biggest,snr

  if(allocated(q65_work%timing)) then
     if(size(q65_work%timing)<iz) deallocate(q65_work%timing,q65_work%spectrum_average,q65_work%ordering)
  endif
  if(.not.allocated(q65_work%timing)) then
     allocate(q65_work%timing(iz),q65_work%spectrum_average(iz),q65_work%ordering(iz))
  endif
  xdt2=>q65_work%timing(:iz)
  s1avg=>q65_work%spectrum_average(:iz)
  indx=>q65_work%ordering(:iz)

  ia=max(nfa,100)/df
  ib=min(nfb,4900)/df
  if(max_drift.ne.0) then
     ia=max(nint(100/df),nint((nfqso-ntol)/df))
     ib=min(nint(4900/df),nint((nfqso+ntol)/df))
  endif
  if(ia.ge.ib) ia=ib-ntol/df
  ia=max(1,ia)
  ib=min(iz,ib)
  if(ia>ib) then
     ipk=0
     jpk=0
     f0=nfqso
     xdt=0.
     drift=0.
     ncand=0
     candidates=0.
     ccf2=0.
     return
  endif

! (F's layout begins) each frequency's sum over the time steps, in their order
  allocate(row(ia:ib),cm(ia:ib),lg(ia:ib),dr(ia:ib))
  s1avg(ia:ib)=0.
  do j=1,jz
     s1avg(ia:ib)=s1avg(ia:ib) + s1(ia:ib,j)
  enddo

  ccfbest=0.
  ibest=0
  lagpk=0
  lagbest=0
  idrift_max=0
  idrift_best=0
! each frequency's greatest over the lags and the drifts, and the first lag and drift that have it: a lag and a
! drift at a time, the 22 symbols' energies added up for all frequencies as a row
  cm=0.
  lg=NOLAG
  dr=0
  c22=22.0/jz
  do lag=lag1,lag2
     do idrift=-max_drift,max_drift
        row=0.
        do kk=1,22
           k=isync(kk)
           ish=nint(idrift*(k-43)/85.0)
           n=NSTEP*(k-1) + 1
           j=n+lag+j0
           if(j.lt.1 .or. j.gt.jz) cycle
           ilo=max(ia,1-ish)
           ihi=min(ib,iz-ish)
           if(ilo.le.ihi) row(ilo:ihi)=row(ilo:ihi) + s1(ilo+ish:ihi+ish,j)
        enddo  ! kk
        do i=ia,ib
           ccft=row(i) - c22*s1avg(i)
           if(ccft.gt.cm(i)) then
              cm(i)=ccft
              lg(i)=lag
              dr(i)=idrift
           endif
        enddo
     enddo  ! idrift
  enddo  ! lag

! the frequencies in their order, as WSJT-X's loop goes through them: one with nothing above nought keeps the lag
! and the drift of the frequency before
  do i=ia,ib
     ccfmax=cm(i)
     if(lg(i).ne.NOLAG) then
        lagpk=lg(i)
        idrift_max=dr(i)
     endif

     ccf2(i)=ccfmax
     xdt2(i)=lagpk*dtstep

     if(ccfmax.gt.ccfbest .and. abs(i*df-nfqso).le.ftol) then
        ccfbest=ccfmax
        ibest=i
        lagbest=lagpk
        idrift_best=idrift_max
     endif
  enddo  ! i
! (F's layout ends)

! Parameters for the top candidate:
  ipk=ibest - i0
  jpk=lagbest
  f0=nfqso + ipk*df
  xdt=jpk*dtstep
  drift=df*idrift_best
  ccf2(:ia)=0.
  ccf2(ib:)=0.

! Save parameters for best candidates
  jzz=ib-ia+1
  call indexx(ccf2(ia:ib),jzz,indx)

  call pctile(ccf2(ia:ib),jzz,50,ave)
  call pctile(ccf2(ia:ib),jzz,84,base)
  rms=base-ave
  ncand=0
  candidates=0.
  if(rms<=0.) return
  maxcand=20
  do j=1,20
     k=jzz-j+1
     if(k.lt.1 .or. k.gt.iz) cycle
     i=indx(k)+ia-1
     f=i*df
     i3=max(1, i-mode_q65)
     i4=min(iz,i+mode_q65)
     biggest=maxval(ccf2(i3:i4))
     if(ccf2(i).ne.biggest) cycle
     snr=(ccf2(i)-ave)/rms
     if(snr.lt.6.0) exit
     ncand=ncand+1
     candidates(ncand,1)=snr
     candidates(ncand,2)=xdt2(i)
     candidates(ncand,3)=f
     if(ncand.ge.maxcand) exit
  enddo

! Resort the candidates back into frequency order
  tmp(1:ncand,1:3)=candidates(1:ncand,1:3)
  candidates=0.
  call indexx(tmp(1:ncand,3),ncand,indx)
  do i=1,ncand
     candidates(i,1:3)=tmp(indx(i),1:3)
  enddo

  return
end subroutine q65_fast_sync

! How many time steps at the beginning hold nothing but noughts.
subroutine q65_fast_empty(s1,iz,jz,jempty)

  implicit none
  integer, intent(in) :: iz,jz
  real, intent(in) :: s1(iz,jz)
  integer, intent(out) :: jempty

  jempty=0
  do while(jempty.lt.jz)
     if(any(s1(:,jempty+1).ne.0.)) exit
     jempty=jempty+1
  enddo

  return
end subroutine q65_fast_empty

! The list search once for all the places of a look (the head of this file). made .false.: not this way - without B,
! of rescaled spectra, or a table too large (the long periods: they have the time) - and nothing is touched.
module q65_fast_tables

  implicit none
  integer, parameter :: MAXTABLES=6        !a look's five kinds of spectra - the period's, and H's four - and one more
  integer, parameter :: MAXBYTES=48000000  !a table's
  type :: list_table
     integer :: iz=0,jz=0,ncw=0,mode=0,lag1=0,lag2=0,j0=0,iia=0
     integer :: blow=1,lo=1,hi=0           !the lowest bin there is room for; the bins that are made: lo to hi
     integer :: used=0
     real, allocatable :: s1(:,:)          !what it was made of
     integer, allocatable :: words(:,:)
     real, allocatable :: top(:,:)         !(bin,message): the greatest sum over the lags, nought when none is above it
     integer, allocatable :: lag(:,:)      !  and the first lag that has it
  end type list_table
  type(list_table), save, target :: tables(MAXTABLES)
  integer, save :: clock=0

end module q65_fast_tables

subroutine q65_fast_table(s1,iz,jz,nfqso,ia,ia2,ipk,jpk,f0,xdt,imsg_best,better,ccf1,made)

  use q65, only: q65_work,ncw,codewords,i0,j0,lag1,lag2,mode_q65,df,dtstep,isync,NSTEP
  use q65_callers, only: Q65_MAX_CODEWORDS
  use q65_additions, only: q65_addition,Q65_ADD_B
  use q65_fast, only: q65_fast_is_scaled,q65_fast_answered
  use q65_fast_tables
  implicit none
  integer, intent(in) :: iz,jz,nfqso,ia,ia2
  real :: s1(iz,jz)
  integer, intent(inout) :: ipk,jpk,imsg_best
  real, intent(inout) :: f0,xdt,better,ccf1(-ia2:ia2)
  logical, intent(out) :: made
  type(list_table), pointer :: t
  integer :: n,j,k,m,b,lo,hi,iia,blow,first,itone(85),ioff,ilo,ihi
  real :: ccf_best,ccfmax
  real, allocatable :: row(:)

  made=.false.
  if(ncw.lt.1) return
  if(.not.q65_addition(Q65_ADD_B) .or. q65_fast_is_scaled()) return
  iia=200.0/df
  blow=min(1,iia-64*mode_q65)              !below it no symbol of a message lies at 200 Hz or above: every sum is nought
  if(4.*iz*jz+8.*(iz-blow+1)*ncw.gt.real(MAXBYTES)) return
  if(.not.allocated(q65_work%best_list)) allocate(q65_work%best_list(Q65_MAX_CODEWORDS))
  made=.true.
  clock=clock+1
  nullify(t)
  search: do n=1,MAXTABLES
     if(tables(n)%iz.ne.iz .or. tables(n)%jz.ne.jz .or. tables(n)%ncw.ne.ncw .or. tables(n)%mode.ne.mode_q65) cycle
     if(tables(n)%lag1.ne.lag1 .or. tables(n)%lag2.ne.lag2 .or. tables(n)%j0.ne.j0 .or. tables(n)%iia.ne.iia) cycle
     do j=1,jz
        if(any(tables(n)%s1(:,j).ne.s1(:,j))) cycle search
     enddo
     if(any(tables(n)%words.ne.codewords(:,1:ncw))) cycle
     t=>tables(n)
     exit
  enddo search
  if(.not.associated(t)) then              !none: the one not asked for longest makes room
     t=>tables(1)
     do n=2,MAXTABLES
        if(tables(n)%used.lt.t%used) t=>tables(n)
     enddo
     if(allocated(t%s1)) deallocate(t%s1,t%words,t%top,t%lag)
     allocate(t%s1(iz,jz),t%words(63,ncw),t%top(blow:iz,ncw),t%lag(blow:iz,ncw))
     t%s1=s1
     t%words=codewords(:,1:ncw)
     t%iz=iz; t%jz=jz; t%ncw=ncw; t%mode=mode_q65; t%lag1=lag1; t%lag2=lag2; t%j0=j0; t%iia=iia
     t%blow=blow; t%lo=1; t%hi=0
  endif
  t%used=clock

  lo=max(i0-ia,blow)                       !the bins asked for; beyond the room there is every sum is nought
  hi=min(i0+ia,iz)
  if(lo.le.hi) then
     if(t%hi.lt.t%lo) then
        call q65_fast_table_fill(n_of(),lo,hi)
        t%lo=lo
        t%hi=hi
     else
        if(lo.ge.t%lo .and. hi.le.t%hi) call q65_fast_answered()
        if(lo.lt.t%lo) then
           call q65_fast_table_fill(n_of(),lo,t%lo-1)
           t%lo=lo
        endif
        if(hi.gt.t%hi) then
           call q65_fast_table_fill(n_of(),t%hi+1,hi)
           t%hi=hi
        endif
     endif
  endif

  ipk=0
  jpk=0
  ccf_best=0.
  imsg_best=-1
  do m=1,ncw                               !in the messages' order: the first greatest is the one kept
     ccfmax=0.
     if(lo.le.hi) ccfmax=maxval(t%top(lo:hi,m))
     if(ccfmax.gt.ccf_best) then
        first=huge(first)                  !of equal sums the first lag, and of those the first frequency
        b=lo
        do k=lo,hi
           if(t%top(k,m).eq.ccfmax .and. t%lag(k,m).lt.first) then
              first=t%lag(k,m)
              b=k
           endif
        enddo
        ccf_best=ccfmax
        ipk=b-i0
        jpk=first
        f0=nfqso + ipk*df
        xdt=jpk*dtstep
        imsg_best=m
     endif
     q65_work%best_list(m)=ccfmax
  enddo

  if(imsg_best.gt.0) then                  !the best message's sums at its lag
     call q65_fast_tones(codewords(1:63,imsg_best),itone)
     allocate(row(-ia2:ia2))
     row=0.
     do k=1,85
        j=j0 + NSTEP*(k-1) + 1 + jpk
        if(j.lt.1 .or. j.gt.jz) cycle
        ioff=i0+mode_q65*itone(k)
        ilo=max(-ia2,iia-ioff)
        ihi=min(ia2,iz-ioff)
        if(ilo.le.ihi) row(ilo:ihi)=row(ilo:ihi) + s1(ioff+ilo:ioff+ihi,j)
     enddo
     ccf1=row
  endif
  better=0.
  if(imsg_best.gt.0) then
     q65_work%best_list(imsg_best)=0.
     if(maxval(q65_work%best_list(1:ncw))>0.) better=ccf_best/maxval(q65_work%best_list(1:ncw))
  endif

  return

contains

  integer function n_of()                  !the table's number
    n_of=1
    do n=1,MAXTABLES
       if(associated(t,tables(n))) n_of=n
    enddo
  end function n_of

end subroutine q65_fast_table

! A message's 85 tones: the 22 synchronisation symbols at nought, its code word's between them.
subroutine q65_fast_tones(word,itone)

  use q65, only: isync
  implicit none
  integer, intent(in) :: word(63)
  integer, intent(out) :: itone(85)
  integer :: i,j,k

  itone=0
  i=1
  k=0
  do j=1,85
     if(i.le.22) then
        if(j.eq.isync(i)) then
           i=i+1
           cycle
        endif
     endif
     k=k+1
     itone(j)=word(k) + 1
  enddo

  return
end subroutine q65_fast_tones

! The bins lo to hi of table nt, made for every message: blocks of messages in D's threads, each writes its own.
subroutine q65_fast_table_fill(nt,lo,hi)

  use q65, only: NSTEP
  use q65_side, only: q65_side_threads_now
  use q65_fast, only: q65_fast_threads
  use q65_fast_tables
  implicit none
  integer, intent(in) :: nt,lo,hi
  integer, parameter :: MB=8
  type(list_table), pointer :: t
  integer :: nblk,nthr,ib,m,m0,m1,n,i,j,k,lag,ilo,ihi,ioff,jempty,itone(85,MB)
  real, allocatable :: rows(:,:)

  t=>tables(nt)
  call q65_fast_empty(t%s1,t%iz,t%jz,jempty)
  nblk=(t%ncw+MB-1)/MB
  nthr=max(1,min(q65_side_threads_now(),nblk))
  call q65_fast_threads(nthr)
  !$omp parallel do if(nthr.gt.1) num_threads(nthr) schedule(dynamic,1) default(shared) &
  !$omp& private(ib,m,m0,m1,n,i,j,k,lag,ilo,ihi,ioff,itone,rows)
  do ib=1,nblk
     m0=(ib-1)*MB+1
     m1=min(t%ncw,m0+MB-1)
     allocate(rows(lo:hi,m0:m1))
     do m=m0,m1
        call q65_fast_tones(t%words(1:63,m),itone(1:85,m-m0+1))
        t%top(lo:hi,m)=0.
        t%lag(lo:hi,m)=huge(lag)
     enddo
     do lag=t%lag1,t%lag2
        rows=0.
        do k=1,85
           j=t%j0 + NSTEP*(k-1) + 1 + lag
           if(j.le.jempty .or. j.gt.t%jz) cycle
           do m=m0,m1
              ioff=t%mode*itone(k,m-m0+1)
              ilo=max(lo,t%iia-ioff)
              ihi=min(hi,t%iz-ioff)
              if(ilo.le.ihi) rows(ilo:ihi,m)=rows(ilo:ihi,m) + t%s1(ioff+ilo:ioff+ihi,j)
           enddo
        enddo
        do m=m0,m1
           do i=lo,hi
              t%lag(i,m)=merge(lag,t%lag(i,m),rows(i,m).gt.t%top(i,m))
              t%top(i,m)=merge(rows(i,m),t%top(i,m),rows(i,m).gt.t%top(i,m))
           enddo
        enddo
     enddo
     deallocate(rows)
  enddo
  !$omp end parallel do

  return
end subroutine q65_fast_table_fill

! A step's own decoding attempts side by side. WSJT-X's q65.f90 (q65_dec0) and our q65_tone.f90 and q65_late.f90 ask
! here in front of their own call of q65_dec_q012, with its arguments: ifast 0 - nothing done, q65_dec_q012 is
! called; 1 - everything q65_dec_q012 gives is given, the module's a priori symbols, width and return code too.
subroutine q65_fast_q012(s3,LL,snr2,dat4,idec,decoded,ifast)

  use q65
  use q65_side, only: q65_side_attempts
  use q65_fast, only: q65_fast_way,q65_fast_note,q65_fast_same,q65_fast_spoilt,q65_fast_tries_threads,Q65_F_TRIES
  implicit none
  integer, intent(in) :: LL
  real :: s3(LL,63)
  real, intent(inout) :: snr2
  integer, intent(inout) :: dat4(13),idec
  character(len=37), intent(inout) :: decoded
  integer, intent(out) :: ifast
  integer, parameter :: MAXP=4,MAXT=80
  real, external :: db
  external q65_ap
  integer :: nsubmode,iaptype,ip,iw,nt,iwin,irc,nthr,way
  integer :: itype(0:MAXP),m78(78,0:MAXP),s78(78,0:MAXP),m13(13,0:MAXP),s13(13,0:MAXP)
  integer :: tmask(13,MAXT),tsym(13,MAXT),tpass(MAXT),twidth(MAXT),d4(13)
  integer :: ibwf,idecf,dat4o(13),ideco
  real :: tb90ts(MAXT),baud,esnodb,snr2f,snr2o
  character(len=78) :: c78
  character(len=77) :: c77
  character(len=37) :: decodedf,decodedo
  logical :: ok,same

  ifast=0
  way=q65_fast_way()
  if(way.eq.0) return
  nt=(npasses+1)*(ibwb-ibwa+1)
  if(npasses.lt.0 .or. npasses.gt.MAXP .or. ibwb.lt.ibwa .or. nt.gt.MAXT) return
  if(maxval(s3)<=0.) return
  nsubmode=0                               !(q65_dec_q012's own table: A to E)
  if(mode_q65.eq.2) nsubmode=1
  if(mode_q65.eq.4) nsubmode=2
  if(mode_q65.eq.8) nsubmode=3
  if(mode_q65.eq.16) nsubmode=4
  baud=12000.0/nsps

! each pass's a priori symbols as q65_dec_q012 makes them, in its order; the first has none
  iaptype=0
  itype(0)=0
  m78(:,0)=apmask1
  s78(:,0)=apsymbols1
  m13(:,0)=0
  s13(:,0)=0
  do ip=1,npasses
     m78(:,ip)=m78(:,ip-1)
     s78(:,ip)=s78(:,ip-1)
     call q65_ap(0,ip,0,.false.,.false.,iaptype,apsym0,m78(1,ip),s78(1,ip))
     itype(ip)=iaptype
     write(c78,1050) m78(:,ip)
1050 format(78i1)
     read(c78,1060) m13(:,ip)
1060 format(13b6.6)
     write(c78,1050) s78(:,ip)
     read(c78,1060) s13(:,ip)
  enddo
  nt=0
  do ip=0,npasses
     do iw=ibwa,ibwb
        nt=nt+1
        tmask(:,nt)=m13(:,ip)
        tsym(:,nt)=s13(:,ip)
        tb90ts(nt)=1.72**iw/baud
        tpass(nt)=ip
        twidth(nt)=iw
     enddo
  enddo
  call q65_side_attempts(s3,LL,nsubmode,maxiters,nt,tb90ts,tmask,tsym,iwin,esnodb,irc,d4,nthr,ok)
  if(.not.ok) return
  nthr=q65_fast_tries_threads(nthr)
  ip=npasses                               !what the loops leave when nothing is read
  ibwf=ibwb+1
  snr2f=snr2
  idecf=idec
  decodedf='                                     '
  if(iwin.gt.0) then
     ip=tpass(iwin)
     ibwf=twidth(iwin)
     snr2f=esnodb - db(2500.0/baud) + 3.0  !Empirical adjustment
     idecf=itype(ip)
     write(c77,1000) d4(1:12),d4(13)/2
1000 format(12b6.6,b5.5)
     call q65_unpack(c77,0,decodedf,ok)
  endif
  ifast=1
  if(way.eq.1) then
     snr2=snr2f
     idec=idecf
     dat4=d4
     decoded=decodedf
     ibw=ibwf
     nrc=irc
     apmask1=m78(:,ip)
     apsymbols1=s78(:,ip)
     apmask=m13(:,ip)
     apsymbols=s13(:,ip)
     call q65_fast_note(Q65_F_TRIES,1)
     return
  endif
  if(q65_fast_spoilt(Q65_F_TRIES)) ibwf=ibwf+1
  snr2o=snr2                               !both ways, from the same input; q65_dec_q012's stands
  ideco=idec
  dat4o=dat4
  decodedo=decoded
  call q65_dec_q012(s3,LL,snr2o,dat4o,ideco,decodedo)
  same=q65_fast_same(snr2o,snr2f) .and. ideco.eq.idecf .and. all(dat4o.eq.d4) .and. decodedo.eq.decodedf .and.   &
       ibw.eq.ibwf .and. nrc.eq.irc .and. all(apmask1.eq.m78(:,ip)) .and. all(apsymbols1.eq.s78(:,ip)) .and.     &
       all(apmask.eq.m13(:,ip)) .and. all(apsymbols.eq.s13(:,ip))
  snr2=snr2o
  idec=ideco
  dat4=dat4o
  decoded=decodedo
  call q65_fast_note(Q65_F_TRIES,2)
  if(.not.same) call q65_fast_note(Q65_F_TRIES,3)

  return
end subroutine q65_fast_q012
