! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition D): the fine search side by side, in threads.
!
! WSJT-X's ladder (q65_decode.f90) searches one signal after another, and each signal one a priori pass after
! another. The search is q65_loops: the audio shifted to the signal, its symbols' spectra, and the decoder tried at
! some offsets in time and frequency and some fading widths. On a full band that is nearly all of a period's time,
! and nothing of it depends on what was searched before: what q65_loops gives is a function of the period's audio,
! the signal's time and frequency, the a priori symbols of the pass and a handful of the decoder's settings.
!
! With D the ladder is left as it is - its order, its rule that a signal inside an earlier decode's width is passed
! over, its callbacks, its history - and only ASKS HERE FIRST, at its two calls of q65_loops:
!
!     if(.not.q65_side_loops(...)) call q65_loops(...)
!
! q65_side_loops answers from a table of searches made ahead, side by side, and only when the search in the table
! was made from exactly what the ladder hands over now: every argument, the a priori symbols, the settings, the
! audio. Anything else, and WSJT-X's own call is made as if D were not there. So what is printed cannot depend on
! the number of threads or on which of them was first: with D on, the lines are those of D off, byte for byte
! (test/decode/q65add.sh).
!
! What is searched ahead:
!   - at the Rx frequency (the ladder's first call of q65_loops): that signal's passes, side by side;
!   - in the loop over the period's other signals, when the ladder comes to the first of them: every signal still
!     to come that the ladder would not pass over, side by side, each with its passes in the ladder's order until
!     one decodes. Their times and frequencies are the sync search's (q65's candidates) and known ahead;
!   - with B or A on (q65_additions.f90) the same since 2026-12-27: what B's step reads at a signal is nothing read
!     there (TODO.md 3.-420), and the fine search behind it starts from the list's time and frequency as without B.
!     Should it ever not, the ladder is refused what was made for another place and makes its own search.
! The a priori symbols of a pass are made as the ladder makes them (q65_ap, and the same conversion), in the
! ladder's order: where q65_ap leaves the mask of the pass before - no call of ours set, a pass that needs one -
! what was there depends on where the signal before stopped; a search made ahead with another mask is not used.
!
! THE SEARCH A THREAD MAKES IS A COPY. WSJT-X's q65_loops and the two routines of its module q65 it calls (q65_dec2,
! q65_bzap) read and write that module's variables, which are one set a process; to run them in several threads the
! variables would have to be each thread's own - a directive in WSJT-X's module, which the program itself links
! too. So side_loops, side_dec2 and side_bzap below are those three routines LINE FOR LINE (WSJT-X 3.3.0-beta11),
! with the module's variables handed in and out as arguments and nothing else changed: the same statements in the
! same order, the same routines called (twkfreq, spec64, pctile, the codec, the unpacker). Each thread has a
! workspace and a codec of its own. That the copy gives what WSJT-X's routine gives is not left to reading: a
! test's setting (q65_side_test 99) has every search the ladder takes compared with WSJT-X's own q65_loops, made
! at that moment in the ladder's place - result for result, bit for bit.
!
! Off until asked for (jtdxjt9 --q65 -0 add=8, threads=N). With one thread nothing is searched ahead.
module q65_side

  use, intrinsic :: iso_c_binding
  !$ use omp_lib
  use q65, only: q65_work,q65_unpack
  use q65_codec, only: q65_codec_create,select_q65_codec,q65_codec_status,q65_intrinsics_ff,q65_dec
  use q65_workspace, only: q65_workspace_type
  use q65_additions, only: q65_addition,Q65_ADD_D,Q65_ADD_B,Q65_MAXLIST
  use q65_additions, only: q65_fine_step,q65_fine_dist,q65_fine_normal   ! (addition M2) what q65_loops asks, asked by its copy here
  use packjt77, only: recent_calls

  implicit none
  private
  public :: q65_side_loops,q65_side_reset,q65_side_threads,q65_side_test,q65_side_counts,q65_side_threads_asked
  public :: q65_side_stopped
  public :: q65_side_threads_now,q65_side_attempts

  integer, parameter :: MAXSIG=Q65_MAXLIST   !q65's candidates (WSJT-X's 20, and N's behind them)
  integer, parameter :: MAXPASS=3        !the ladder's passes are 0 to npasses, and npasses is 1, 2 or 3
  integer, parameter :: MAXTHREADS=32
  integer, parameter :: NMARK=512        !samples of the audio that make its mark
  integer, parameter :: UNSET=-9999      !no value q65_loops or the decoder gives
  integer, parameter :: COMPARE=99       !q65_side_test: every search used is compared with WSJT-X's own

  ! one search: what it was made from, and what came of it
  type :: side_search
     logical :: made=.false.,ibw_set=.false.,nrc_set=.false.,dat4_set=.false.
     integer :: npts2=0,nsps2=0,nsubmode=0,ndepth=0,jpk0=0,iaptype=0
     real :: xdt0=0.,f0=0.
     integer :: apmask(13)=0,apsymbols(13)=0
     integer :: mode_q65=0,ibwa=0,ibwb=0,maxiters=0
     real :: drift=0.,mark(2)=0.
     integer :: idec=-1,dat4(13)=0,ibw=0,idfbest=0,idtbest=0,ndistbest=0,nrc=0
     real :: xdt1=0.,f1=0.,snr2=0.
  end type side_search

  ! a thread's own
  type :: side_slot
     type(q65_workspace_type) :: workspace
     type(c_ptr) :: codec=c_null_ptr
  end type side_slot

  type(side_search), save, target :: memo(0:MAXSIG,0:MAXPASS)   !signal 0 is the one at the Rx frequency
  type(side_slot), allocatable, target, save :: slot(:)
  integer, save :: threads=0             !0: Auto (threads_wanted)
  integer, save :: test=0                !a test's (q65_side_test)
  integer, save :: last_signal=0         !the last of the other signals the ladder asked for
  logical, save :: ahead=.true.          !the other signals are searched ahead (not once one was refused)
  integer, save :: nbatch=0,nmade=0,nused=0,nrefused=0,ncompared=0,ndiffer=0
! (2026-12-02, after the first form made a period with a strong signal in it slower, not faster:) a search made
! ahead that the ladder will not ask for is STOPPED. The ladder passes over a signal that lies inside the width of
! one it has decoded, and takes a signal's passes only until one decodes. So, among the searches made at one
! time, a signal's is not wanted once a signal BEFORE it in the ladder's order has decoded with it inside its
! width, and a pass's is not wanted once a pass before it has decoded. A search asks before every fading width
! it tries (side_loops) and before it is kept. Stopping one the ladder then asks for after all (the earlier
! decode was a message read before: the ladder does not note such a one) costs time alone - the ladder makes
! its own.
  integer, save :: nstopped=0                    !searches stopped on the way
  integer, save :: btasks=0                      !the searches of this time: how many,
  integer, save :: bdone(MAXSIG+1)=0             !  which of them have decoded,
  real, save :: bf0(MAXSIG+1)=0.                 !  where each one's signal is
  real, save :: bf1(MAXSIG+1)=0.                 !  and where it was decoded
  real, save :: blow=0.,bhigh=0.                 !  the ladder's width: a signal from blow to bhigh above a decode
  logical, save :: bpasses=.false.               !  one signal, a search a pass

contains

! The host, before a period is decoded and before it is decoded again: nothing searched for another decode is kept.
  subroutine q65_side_reset()
    memo%made=.false.
    last_signal=0
    ahead=.true.
  end subroutine q65_side_reset

! The number of threads; 0 is Auto: the machine's processors up to eight, and beyond that half of them - on a machine
! that runs two threads a core that is a thread a core. (2026-12-27; it was eight at most. Measured on eight cores
! with sixteen threads: beyond eight nothing is sooner and the processor works a third more at twelve, two thirds
! more at sixteen.)
  subroutine q65_side_threads(n)
    integer, intent(in) :: n
    threads=min(max(n,0),MAXTHREADS)
  end subroutine q65_side_threads

! The number asked for, as it stands (a test's: test/fortran/q65_program).
  integer function q65_side_threads_asked()
    q65_side_threads_asked=threads
  end function q65_side_threads_asked

! A test's (test/decode/q65add.sh). 1 to 17: every search made ahead is recorded with one of its inputs changed -
! k says which - so that not one of them may be used. 99: every search the ladder takes is compared with WSJT-X's
! own q65_loops, made in the ladder's place, and WSJT-X's result stands. 0: neither.
  subroutine q65_side_test(k)
    integer, intent(in) :: k
    test=max(k,0)
  end subroutine q65_side_test

! Since the program began: the times searches were made ahead, the searches made, those the ladder used, those it
! asked for and was refused because they were made from something else; and under test 99 those compared with
! WSJT-X's own search and those that were not the same.
  subroutine q65_side_counts(batches,made,used,refused,compared,differ)
    integer, intent(out) :: batches,made,used,refused,compared,differ
    batches=nbatch
    made=nmade
    used=nused
    refused=nrefused
    compared=ncompared
    differ=ndiffer
  end subroutine q65_side_counts

! ... and the searches stopped on the way, because the ladder was not going to ask for them.
  subroutine q65_side_stopped(stopped)
    integer, intent(out) :: stopped
    stopped=nstopped
  end subroutine q65_side_stopped

  integer function threads_wanted()
    threads_wanted=threads
    if(threads_wanted.le.0) then
       threads_wanted=1
       !$ threads_wanted=max(min(omp_get_num_procs(),8),omp_get_num_procs()/2)
    endif
    threads_wanted=min(threads_wanted,MAXTHREADS)
  end function threads_wanted

! CE3TSK 2026-12-26 (Q65_PLAN.md 8s, F; lib/q65/q65_fast.f90): the threads there are for work side by side now -
! D's when D is asked for, one when it is not. F's list search shares its blocks of messages out over them: they
! stand idle while WSJT-X's first step is made.
  integer function q65_side_threads_now()
    q65_side_threads_now=1
    if(q65_addition(Q65_ADD_D)) q65_side_threads_now=threads_wanted()
  end function q65_side_threads_now

! The audio's mark: a search is used only for the audio it was made from.
  subroutine audio_mark(c00,npts2,mark)
    integer, intent(in) :: npts2
    complex, intent(in) :: c00(0:npts2-1)
    real, intent(out) :: mark(2)
    integer :: i,step

    step=max(1,npts2/NMARK)
    mark=0.
    do i=0,npts2-1,step
       mark(1)=mark(1)+real(c00(i))
       mark(2)=mark(2)+aimag(c00(i))
    enddo
  end subroutine audio_mark

! Was the search made from what the ladder hands over now?
  logical function same(e,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype,mark)
    type(side_search), intent(in) :: e
    integer, intent(in) :: npts2,nsps2,nsubmode,ndepth,jpk0,iaptype
    real, intent(in) :: xdt0,f0,mark(2)

    same=.false.
    if(e%npts2.ne.npts2 .or. e%nsps2.ne.nsps2 .or. e%nsubmode.ne.nsubmode .or. e%ndepth.ne.ndepth) return
    if(e%jpk0.ne.jpk0 .or. e%iaptype.ne.iaptype) return
    if(e%xdt0.ne.xdt0 .or. e%f0.ne.f0) return
    if(any(e%apmask.ne.q65_work%apmask) .or. any(e%apsymbols.ne.q65_work%apsymbols)) return
    if(e%mode_q65.ne.q65_work%mode_q65 .or. e%ibwa.ne.q65_work%ibwa .or. e%ibwb.ne.q65_work%ibwb) return
    if(e%maxiters.ne.q65_work%maxiters .or. e%drift.ne.q65_work%drift) return
    if(e%mark(1).ne.mark(1) .or. e%mark(2).ne.mark(2)) return
    same=.true.
  end function same

! Is the search itask, of those made at this time, one the ladder will not ask for? (Outside such a time: no.)
  logical function unwanted(itask)
    integer, intent(in) :: itask
    integer :: m
    real :: fdiff

    unwanted=.false.
    if(itask.le.1 .or. itask.gt.btasks) return
    !$omp critical(q65_side_done)
    do m=1,itask-1
       if(bdone(m).eq.0) cycle
       fdiff=bf0(itask)-bf1(m)
       if(bpasses .or. (fdiff.gt.blow .and. fdiff.lt.bhigh)) unwanted=.true.
    enddo
    !$omp end critical(q65_side_done)
  end function unwanted

! The ladder's question before a call of q65_loops, with that call's arguments: icand the signal (0 the one at the
! Rx frequency, else its number among the period's other signals), ipass the pass, codec the decoder's own, and
! what the ladder makes a pass's a priori symbols from. .true.: the call's results are given, and the decoder's
! state is as the call would have left it. .false.: nothing is touched - the ladder calls q65_loops.
  logical function q65_side_loops(icand,ipass,workspace,codec,c00,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,   &
       iaptype,nQSOprogress,ncontest,lq65pileup,lapcqonly,ndecodes,f0decodes,xdt1,f1,snr2,dat4,idec) result(served)
    integer, intent(in) :: icand,ipass,npts2,nsps2,nsubmode,ndepth,jpk0,iaptype,nQSOprogress,ncontest,ndecodes
    type(q65_workspace_type), intent(inout) :: workspace
    type(c_ptr), intent(in) :: codec
    complex, intent(in) :: c00(0:npts2-1)
    real, intent(in) :: xdt0,f0,f0decodes(100)
    logical, intent(in) :: lq65pileup,lapcqonly
    real, intent(inout) :: xdt1,f1,snr2
    integer, intent(inout) :: dat4(13),idec
    type(side_search), pointer :: e
    real :: mark(2)
    integer :: dat4_was(13),ibw_was,nrc_was
    character(len=77) :: c77
    character(len=37) :: decoded
    logical :: unpacked,equal
    external q65_loops

    served=.false.
    if(.not.q65_addition(Q65_ADD_D)) return
    if(threads_wanted().le.1) return
    if(icand.lt.0 .or. icand.gt.MAXSIG .or. ipass.lt.0 .or. ipass.gt.MAXPASS) return
    if(.not.associated(q65_work)) return
    call audio_mark(c00,npts2,mark)

    if(ipass.eq.0) then
       if(icand.eq.0) then
          memo(0,:)%made=.false.
       else
          if(icand.le.last_signal) then              !the loop over the other signals begins again
             memo(1:,:)%made=.false.
             ahead=.true.
          endif
          last_signal=icand
       endif
       e=>memo(icand,0)
       if(e%made) then
          if(.not.same(e,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype,mark)) then
             ahead=.false.                           !what was thought ahead of this signal was not so
             nrefused=nrefused+1
             memo(icand,:)%made=.false.
          endif
       endif
       if(.not.e%made) call search(icand,codec,c00,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype, &
            nQSOprogress,ncontest,lq65pileup,lapcqonly,ndecodes,f0decodes,mark)
    endif

    e=>memo(icand,ipass)
    if(.not.e%made) return
    if(.not.same(e,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype,mark)) then
       nrefused=nrefused+1
       return
    endif
    nused=nused+1
    served=.true.

    if(test.eq.COMPARE) then                         !WSJT-X's own search in the ladder's place, and the two compared
       dat4_was=dat4
       ibw_was=q65_work%ibw
       nrc_was=q65_work%nrc
       call q65_loops(workspace,c00,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype,xdt1,f1,snr2,dat4,idec)
       equal=idec.eq.e%idec .and. xdt1.eq.e%xdt1 .and. f1.eq.e%f1
       if(e%idec.ge.0) equal=equal .and. snr2.eq.e%snr2
       if(e%dat4_set) then
          equal=equal .and. all(dat4.eq.e%dat4)
       else
          equal=equal .and. all(dat4.eq.dat4_was)
       endif
       equal=equal .and. q65_work%idfbest.eq.e%idfbest .and. q65_work%idtbest.eq.e%idtbest
       equal=equal .and. q65_work%ndistbest.eq.e%ndistbest
       if(e%ibw_set) then
          equal=equal .and. q65_work%ibw.eq.e%ibw
       else
          equal=equal .and. q65_work%ibw.eq.ibw_was
       endif
       if(e%nrc_set) then
          equal=equal .and. q65_work%nrc.eq.e%nrc
       else
          equal=equal .and. q65_work%nrc.eq.nrc_was
       endif
       ncompared=ncompared+1
       if(.not.equal) ndiffer=ndiffer+1
       return
    endif

    ! as q65_loops leaves them
    xdt1=e%xdt1
    f1=e%f1
    idec=e%idec
    if(e%idec.ge.0) snr2=e%snr2
    if(e%dat4_set) dat4=e%dat4
    q65_work%idfbest=e%idfbest
    q65_work%idtbest=e%idtbest
    q65_work%ndistbest=e%ndistbest
    if(e%ibw_set) q65_work%ibw=e%ibw
    if(e%nrc_set) q65_work%nrc=e%nrc
    if(e%idec.ge.0) then                             !q65_dec2 unpacks what it decoded, once
       write(c77,1000) dat4(1:12),dat4(13)/2
1000   format(12b6.6,b5.5)
       call q65_unpack(c77,0,decoded,unpacked)
    endif
  end function q65_side_loops

! Searches made ahead, side by side: the signal the ladder is at, and - in the loop over the other signals, while
! their times and frequencies are known ahead - the signals still to come.
  subroutine search(icand,codec,c00,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype, &
       nQSOprogress,ncontest,lq65pileup,lapcqonly,ndecodes,f0decodes,mark)
    integer, intent(in) :: icand,npts2,nsps2,nsubmode,ndepth,jpk0,iaptype,nQSOprogress,ncontest,ndecodes
    type(c_ptr), intent(in) :: codec
    complex, intent(in) :: c00(0:npts2-1)
    real, intent(in) :: xdt0,f0,f0decodes(100),mark(2)
    logical, intent(in) :: lq65pileup,lapcqonly
    type(side_search), pointer :: e
    integer :: nthr,np,nsig,sig(MAXSIG+1),sjpk(MAXSIG+1),stype(0:MAXPASS,MAXSIG+1)
    integer :: smask(13,0:MAXPASS,MAXSIG+1),ssym(13,0:MAXPASS,MAXSIG+1)
    real :: sxdt(MAXSIG+1),sf0(MAXSIG+1)
    integer :: m1(78),s1(78),it,i,k,n,p,p1,p2,me,ntask,itask,nuse,jp,dat4(13),idec
    integer :: mode_q65,ibwa,ibwb,maxiters,ibw,idfbest,idtbest,ndistbest,nrc
    real :: baud,fk,fdiff,xdt1,f1,snr2,drift
    character(len=78) :: c78
    character(len=13) :: recent(size(recent_calls))
    logical :: failed,inside,stopped
    external q65_ap

    np=q65_work%npasses
    if(np.lt.0 .or. np.gt.MAXPASS) return
    if(q65_codec_status().ne.0) return               !the codec has failed in this decode: the ladder's business
    !$ if(omp_in_parallel()) return
    nthr=threads_wanted()
    mode_q65=q65_work%mode_q65                       !the settings the search reads
    ibwa=q65_work%ibwa
    ibwb=q65_work%ibwb
    maxiters=q65_work%maxiters
    drift=q65_work%drift

    ! the signals: the one the ladder is at, as it hands it over
    nsig=1
    sig(1)=icand
    sjpk(1)=jpk0
    sxdt(1)=xdt0
    sf0(1)=f0
    ! and those to come, as the ladder will take them from the sync search (2026-12-27: with B or A too, see the head)
    if(icand.ge.1 .and. ahead) then
       baud=6000.0/nsps2
       do k=icand+1,min(q65_work%ncand,MAXSIG)
          fk=q65_work%candidates(k,3)
          inside=.false.
          do i=1,min(ndecodes,100)                   !inside a decode's width: the ladder passes it over
             fdiff=fk-f0decodes(i)
             if(fdiff.gt.-baud*mode_q65 .and. fdiff.lt.65*baud*mode_q65) inside=.true.
          enddo
          if(inside) cycle
          if(memo(k,0)%made) cycle                   !searched an earlier time
          nsig=nsig+1
          sig(nsig)=k
          sxdt(nsig)=q65_work%candidates(k,2)
          sf0(nsig)=fk
          jp=(sxdt(nsig)+1.0)*6000
          if(npts2.le.30*6000) jp=(sxdt(nsig)+0.5)*6000
          if(jp.lt.0) jp=0
          sjpk(nsig)=jp
       enddo
    endif

    ! each pass's a priori symbols, as the ladder makes them and in its order
    m1=q65_work%apmask1
    s1=q65_work%apsymbols1
    do n=1,nsig
       it=0
       if(n.eq.1) it=iaptype
       stype(0,n)=it
       smask(:,0,n)=0
       ssym(:,0,n)=0
       do p=1,np
          call q65_ap(nQSOprogress,p,ncontest,lq65pileup,lapcqonly,it,q65_work%apsym0,m1,s1)
          write(c78,1050) m1
1050      format(78i1)
          read(c78,1060) smask(:,p,n)
1060      format(13b6.6)
          write(c78,1050) s1
          read(c78,1060) ssym(:,p,n)
          stype(p,n)=it
       enddo
    enddo

    ! several signals: one task a signal, its passes in order until one decodes. One signal: one task a pass.
    ntask=nsig
    if(nsig.eq.1) ntask=np+1
    nuse=min(nthr,ntask)
    if(nuse.le.1) return

    if(.not.allocated(slot)) allocate(slot(0:MAXTHREADS-1))
    do i=0,nuse-1
       if(.not.c_associated(slot(i)%codec)) slot(i)%codec=q65_codec_create()
       if(.not.c_associated(slot(i)%codec)) return
    enddo

    failed=.false.
    recent=recent_calls                              !the unpacker's, this thread's own: as the ladder left it
    btasks=ntask                                     !what "not wanted" is asked of (unwanted)
    bdone(1:ntask)=0
    bpasses=nsig.eq.1
    blow=-(6000.0/nsps2)*mode_q65
    bhigh=65*(6000.0/nsps2)*mode_q65
    do i=1,ntask
       bf0(i)=sf0(min(i,nsig))
    enddo
    !$omp parallel do num_threads(nuse) schedule(dynamic,1) default(shared) &
    !$omp& private(me,n,p,p1,p2,xdt1,f1,snr2,dat4,idec,ibw,idfbest,idtbest,ndistbest,nrc,e,stopped)
    do itask=1,ntask
       me=0
       !$ me=omp_get_thread_num()
       if(nsig.gt.1) then
          n=itask
          p1=0
          p2=np
       else
          n=1
          p1=itask-1
          p2=itask-1
       endif
       call select_q65_codec(slot(me)%codec)
       do p=p1,p2
          if(unwanted(itask)) exit                   !the ladder will not ask for it: not begun
          ibw=UNSET
          nrc=UNSET
          dat4=UNSET
          snr2=0.
          call side_loops(slot(me)%workspace,c00,npts2,nsps2,nsubmode,ndepth,sjpk(n),sxdt(n),sf0(n),stype(p,n),   &
               mode_q65,ibwa,ibwb,drift,maxiters,smask(:,p,n),ssym(:,p,n),xdt1,f1,snr2,dat4,idec,                &
               ibw,idfbest,idtbest,ndistbest,nrc,itask,stopped)
          if(q65_codec_status().ne.0) then
             !$omp critical(q65_side_failed)
             failed=.true.
             !$omp end critical(q65_side_failed)
             exit
          endif
          if(stopped) then                           !stopped on the way: nothing of it is kept
             !$omp atomic
             nstopped=nstopped+1
             exit
          endif
          if(unwanted(itask)) exit                   !not wanted any more when it ended: not kept either
          e=>memo(sig(n),p)                          !one task alone writes a signal's pass
          e%npts2=npts2
          e%nsps2=nsps2
          e%nsubmode=nsubmode
          e%ndepth=ndepth
          e%jpk0=sjpk(n)
          e%iaptype=stype(p,n)
          e%xdt0=sxdt(n)
          e%f0=sf0(n)
          e%apmask=smask(:,p,n)
          e%apsymbols=ssym(:,p,n)
          e%mode_q65=mode_q65
          e%ibwa=ibwa
          e%ibwb=ibwb
          e%maxiters=maxiters
          e%drift=drift
          e%mark=mark
          e%idec=idec
          e%xdt1=xdt1
          e%f1=f1
          e%snr2=snr2
          e%dat4_set=any(dat4.ne.UNSET)
          e%dat4=dat4
          e%idfbest=idfbest
          e%idtbest=idtbest
          e%ndistbest=ndistbest
          e%ibw_set=ibw.ne.UNSET
          e%ibw=ibw
          e%nrc_set=nrc.ne.UNSET
          e%nrc=nrc
          if(test.ge.1 .and. test.lt.COMPARE) call spoil(e)
          e%made=.true.
          if(idec.ge.0) then                         !decoded: what it covers is not wanted from here on
             !$omp critical(q65_side_done)
             bf1(itask)=f1
             bdone(itask)=1
             !$omp end critical(q65_side_done)
             exit
          endif
       enddo
    enddo
    !$omp end parallel do
    btasks=0
    call select_q65_codec(codec)                     !this thread's, as the ladder had it
    recent_calls=recent

    nbatch=nbatch+1
    do n=1,nsig
       do p=0,np
          if(failed) memo(sig(n),p)%made=.false.     !a codec failed: nothing of this is used
          if(memo(sig(n),p)%made) nmade=nmade+1
       enddo
    enddo
  end subroutine search

! WSJT-X's q65_loops (lib/q65/q65_loops.f90), line for line. Its module's variables are arguments here: read -
! mode_q65, ibwa, ibwb, drift, and for the decoder maxiters and the pass's a priori mask and symbols; written -
! ibw, idfbest, idtbest, ndistbest, nrc (each left alone where q65_loops leaves it alone).
  subroutine side_loops(workspace,c00,npts2,nsps2,nsubmode,ndepth,jpk0,xdt0,f0,iaptype,                &
       mode_q65,ibwa,ibwb,drift,maxiters,apmask,apsymbols,xdt1,f1,snr2,dat4,idec,                     &
       ibw,idfbest,idtbest,ndistbest,nrc,iask,stopped)
    integer, parameter :: NN=63
    type(q65_workspace_type), intent(inout) :: workspace
    integer, intent(in) :: npts2,nsps2,nsubmode,ndepth,jpk0,iaptype,mode_q65,ibwa,ibwb,maxiters
    integer, intent(in) :: apmask(13),apsymbols(13)
    complex, intent(in) :: c00(0:npts2-1)            !Analytic representation of dd(), 6000 Hz
    real, intent(in) :: xdt0,f0,drift
    real, intent(inout) :: xdt1,f1,snr2
    integer, intent(inout) :: dat4(13),idec,ibw,idfbest,idtbest,ndistbest,nrc
    real :: a(3)                                     !twkfreq params f,f1,f2
    integer :: LL,irc,idfmax,idtmax,maxdist,ibw0,idf,ndf,idt,ndt,jpk,ndist
    integer :: ifast                                 !(2026-12-26, F: what WSJT-X's q65_loops asks before its percentile, asked by its copy here)
    real :: s3lim,baud,base,b90,b90ts,esnodb
    real, external :: db
    integer, intent(in) :: iask                      !not WSJT-X's: which of this time's searches this one is,
    logical, intent(out) :: stopped                  !  and that it was stopped on the way (unwanted)

    stopped=.false.
    LL=64*(mode_q65+2)
    call workspace%ensure(npts2,LL)
    call workspace%prepare_fft(nsps2)
    idec=-1
    irc=-99
    s3lim=20.
    baud=6000.0/nsps2

    idfmax=1
    idtmax=1
    maxdist=4
    ibw0=(ibwa+ibwb)/2
    if(iand(ndepth,3).eq.2) then
       idfmax=q65_fine_normal()
       idtmax=3
       maxdist=5
    endif
    if(iand(ndepth,3).eq.3) then
       idfmax=5
       idtmax=5
       maxdist=5
    endif

    xdt1=xdt0
    f1=f0
    idfbest=0
    idtbest=0
    ndistbest=0
    ndf=0
    ndt=0

    do idf=1,idfmax
       ndf=idf/2
       if(mod(idf,2).eq.0) ndf=-ndf
       a=0.
       a(1)=-(f0+q65_fine_step()*baud*ndf)
! Variable 'drift' is frequency increase over full TxT.  Therefore we want:
       a(2)=-0.5*drift
       call twkfreq(c00,workspace%c0(0:npts2-1),npts2,6000.0,a)
       do idt=1,idtmax
          ndt=idt/2
          if(mod(idt,2).eq.0) ndt=-ndt
          jpk=jpk0 + nsps2*ndt/16              !tsym/16
          jpk=max(0,jpk)
          jpk=min(29000,jpk)
          call spec64(workspace%c0(0:npts2-1),workspace%cs,npts2,nsps2,  &
               mode_q65,jpk,workspace%s3(1:LL*NN),LL,NN,workspace%plan)
          call q65_agc_symbols(workspace%s3(1:LL*NN),LL,NN)
          call q65_fast_pctile(workspace%s3(1:LL*NN),LL*NN,40,base,ifast); if(ifast.eq.0) &
          call pctile(workspace%s3(1:LL*NN),LL*NN,40,base)
          if(base<=0.) cycle
          workspace%s3(1:LL*NN)=workspace%s3(1:LL*NN)/base
          where(workspace%s3(1:LL*NN)>s3lim) workspace%s3(1:LL*NN)=s3lim
          call side_bzap(workspace%s3(1:LL*NN),LL) !Zap birdies
          do ibw=ibwa,ibwb
             if(unwanted(iask)) then                 !(not WSJT-X's line: the ladder will not ask for this search)
                stopped=.true.
                return
             endif
             ndist=q65_fine_dist(ndf) + ndt**2 + (ibw-ibw0)**2
             if(ndist.gt.maxdist) cycle
             b90=1.72**ibw
             if(b90.gt.345.0) cycle
             b90ts = b90/baud
             call side_dec2(workspace%s3(1:LL*NN),LL,nsubmode,b90ts,maxiters,apmask,apsymbols,esnodb,irc,dat4,nrc)
                ! irc > 0 ==> number of iterations required to decode
                !  -1 = invalid params
                !  -2 = decode failed
                !  -3 = CRC mismatch
             if(irc.ge.0) then
                idfbest=idf
                idtbest=idt
                ndistbest=ndist
                nrc=irc
                go to 100
             endif
          enddo  ! ibw (b90 loop)
       enddo  ! idt (DT loop)
    enddo  ! idf (f0 loop)

100 if(irc.ge.0) then
       idec=iaptype
       snr2=esnodb - db(2500.0/baud)
       xdt1=xdt0 +  nsps2*ndt/(16.0*6000.0)
       f1=f0 + q65_fine_step()*baud*ndf
    endif

    return
  end subroutine side_loops

! WSJT-X's q65_dec2 (module q65), line for line: a q0, q1 or q2 decode with the a priori information handed in.
  subroutine side_dec2(s3,LL,nsubmode,b90ts,maxiters,apmask,apsymbols,esnodb,irc,dat4,nrc)
    integer, intent(in) :: LL,nsubmode,maxiters,apmask(13),apsymbols(13)
    real, intent(in) :: s3(LL,63),b90ts
    real, intent(out) :: esnodb
    integer, intent(out) :: irc
    integer, intent(inout) :: dat4(13),nrc
    real :: s3prob(0:63,63)                          !Symbol-value probabilities
    character(len=77) :: c77
    character(len=37) :: decoded
    logical :: unpk77_success
    integer :: nFadingModel

    nFadingModel=1
    decoded='                                     '
    dat4=0
    esnodb=0.
    irc=-1
    if(maxval(s3)<=0.) return
    call q65_intrinsics_ff(s3,nsubmode,b90ts,nFadingModel,s3prob)
    call q65_dec(s3,s3prob,apmask,apsymbols,maxiters,esnodb,dat4,irc)
    if(sum(dat4).le.0) irc=-2
    call q65_open_read(apmask,dat4,irc)   ! (X, 2026-12-24) WSJT-X's routine has this line too: a decode of X's pass that is no CQ of his is no decode
    nrc=irc
    if(irc.ge.0) then
       write(c77,1000) dat4(1:12),dat4(13)/2
1000   format(12b6.6,b5.5)
       call q65_unpack(c77,0,decoded,unpk77_success) !Unpack to get msgsent
    endif

    return
  end subroutine side_dec2

! WSJT-X's q65_bzap (module q65), line for line; the histogram is the routine's own, not the decoder state's.
  subroutine side_bzap(s3,LL)
    integer, parameter :: NBZAP=15
    integer, intent(in) :: LL
    real, intent(inout) :: s3(-64:LL-65,63)
    integer :: ipk1(1),hist(-64:LL-65),i,j

    hist=0
    do j=1,63
       ipk1=maxloc(s3(:,j))
       i=ipk1(1) - 65
       hist(i)=hist(i)+1
    enddo
    if(maxval(hist).gt.NBZAP) then
       do i=-64,LL-65
          if(hist(i).gt.NBZAP) s3(i,1:63)=1.0
       enddo
    endif

    return
  end subroutine side_bzap

! CE3TSK 2026-12-27 (Q65_PLAN.md 8v; F, lib/q65/q65_fast.f90): nt decoding attempts on the same symbol spectra, side by
! side in D's threads - the i-th with the width b90ts(i) and the a priori mask and symbols of its column. The
! ladder makes them one after another and stops at the first that reads something: so the FIRST IN THEIR ORDER that
! does is the one handed back (iwin; 0: none, and then what the last attempt left), whichever ended first. One that
! comes behind an attempt that has read is not begun. ok .false.: not made - D is off, one thread, called from
! within threads, or a codec failed - and nothing is touched.
  subroutine q65_side_attempts(s3,LL,nsubmode,maxiters,nt,b90ts,mask,sym,iwin,esnodb,irc,dat4,nthr,ok)
    integer, intent(in) :: LL,nsubmode,maxiters,nt,mask(13,nt),sym(13,nt)
    real, intent(in) :: s3(LL,63),b90ts(nt)
    integer, intent(out) :: iwin,irc,dat4(13),nthr
    real, intent(out) :: esnodb
    logical, intent(out) :: ok
    integer :: i,me,first,win,ircs(nt),dats(13,nt),dat4i(13),irci,nrci
    real :: es(nt),esi
    character(len=13) :: recent(size(recent_calls))
    logical :: failed

    ok=.false.
    iwin=0
    irc=-1
    dat4=0
    esnodb=0.
    nthr=0
    if(nt.lt.1 .or. .not.q65_addition(Q65_ADD_D)) return
    nthr=min(threads_wanted(),nt)
    if(nthr.le.1) return
    !$ if(omp_in_parallel()) return
    if(q65_codec_status().ne.0) return
    if(.not.allocated(slot)) allocate(slot(0:MAXTHREADS-1))
    do i=1,nthr-1
       if(.not.c_associated(slot(i)%codec)) slot(i)%codec=q65_codec_create()
       if(.not.c_associated(slot(i)%codec)) return
    enddo
    recent=recent_calls                              !the unpacker's, this thread's own: as the ladder left it
    failed=.false.
    win=nt+1
    !$omp parallel do num_threads(nthr) schedule(dynamic,1) default(shared) &
    !$omp& private(i,me,first,irci,dat4i,nrci,esi)
    do i=1,nt
       me=0
       !$ me=omp_get_thread_num()
       !$omp atomic read
       first=win
       if(i.gt.first) cycle                          !behind one that has read: the ladder would not make it
       if(me.gt.0) call select_q65_codec(slot(me)%codec)   !(the first thread is the ladder's own and keeps its codec)
       call side_dec2(s3,LL,nsubmode,b90ts(i),maxiters,mask(:,i),sym(:,i),esi,irci,dat4i,nrci)
       if(q65_codec_status().ne.0) then
          !$omp atomic write
          failed=.true.
       endif
       ircs(i)=irci
       dats(:,i)=dat4i
       es(i)=esi
       if(irci.ge.0) then
          !$omp atomic
          win=min(win,i)
       endif
    enddo
    !$omp end parallel do
    recent_calls=recent
    if(failed) return
    i=nt
    if(win.le.nt) then
       iwin=win
       i=win
    endif
    irc=ircs(i)
    dat4=dats(:,i)
    esnodb=es(i)
    ok=.true.
  end subroutine q65_side_attempts

! A test's: one input of the search recorded wrongly (q65_side_test).
  subroutine spoil(e)
    type(side_search), intent(inout) :: e

    select case(test)
    case(1);  e%jpk0=e%jpk0+1
    case(2);  e%xdt0=e%xdt0+0.001
    case(3);  e%f0=e%f0+0.5
    case(4);  e%iaptype=e%iaptype+1
    case(5);  e%apmask(1)=ieor(e%apmask(1),1)
    case(6);  e%apsymbols(1)=ieor(e%apsymbols(1),1)
    case(7);  e%mode_q65=e%mode_q65+1
    case(8);  e%ibwa=e%ibwa+1
    case(9);  e%ibwb=e%ibwb+1
    case(10); e%maxiters=e%maxiters+1
    case(11); e%drift=e%drift+1.0
    case(12); e%npts2=e%npts2+1
    case(13); e%nsps2=e%nsps2+1
    case(14); e%nsubmode=e%nsubmode+1
    case(15); e%ndepth=e%ndepth+1
    case(16); e%mark(1)=e%mark(1)+1.0
    case(17); e%mark(2)=e%mark(2)+1.0
    end select
  end subroutine spoil

end module q65_side
