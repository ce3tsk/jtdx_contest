! CE3TSK 2026-11-29 (MSK144_PLAN.md step 3, section 21): what this program adds to WSJT-X's MSK144 decoder.
!
! WSJT-X's decoder (mskrtd and what it calls) is not touched and runs first, on every window, as it always did. What
! is here looks only at a window that decoder gave NO line for, and only when the operator has switched an addition
! on - with every addition off this file does nothing, and the lines are WSJT-X's, byte for byte
! (test/decode/msk144equal.sh, test/decode/msk144extra.sh row 1).
!
! The additions, by the letters of MSK144_PLAN.md section 8a - each one a switch of its own (msk144_extra_set):
!
!   F  more candidates    WSJT-X looks at up to 5 places of a window whose squared-signal line stands 3.0 times over
!                         the noise; here up to 7 at 2.6 (MSHV's figures)
!   A  a priori           bits that are known before the frame is read - "CQ", my call, the DX call, and with them
!                         RRR, 73 and RR73 - given to the error correction as certain, as FT8's and FT4's decoders do.
!                         MSK144's message bits are not scrambled, so they are set as they stand.
!   C  known messages     the messages the QSO can bring next, and those decoded on this frequency in the last
!                         periods, laid over the frame's soft bits whole - also over a PIECE of a frame, which is
!                         all a ping shorter than 72 ms gives
!   B  OSD                ordered-statistics decoding (WSJT-X's own osd128_90.f90, which its decoder never calls)
!                         of the best frame of a candidate that synchronised well and did not decode
!   E  pings added        the soft bits of frames that synchronised and did not decode, of different moments of
!                         one period on one frequency, added: a station sends the same frame all through its period;
!                         the first look's frames and D's are kept apart (2026-12-17): the first look adds only its
!                         own, as when D came after the period, D both
!   D  second look        the period's windows a quarter of a window off the first ones, more candidates, a lower
!                         threshold - since 2026-12-16 in the period itself, each a step behind the first look
!                         (msk144_second_window), knowing what the period has given so far; until then the period
!                         was searched once more when it was over, while we transmitted (msk144_second)
!   G  the checks         always, for every line that comes from here and was READ from the signal: the message
!                         screen of the FT8 decoder (chkfalse8) and no call out of an unresolved hash; each message
!                         once a period; and a mark where more than the signal was used - '*' a priori, '^' a known
!                         message, '|' the second look ('#' a known message there: the windows show the cross)
!
! What is WSJT-X's and only CALLED here, unchanged: analytic, msk144sync, msk144decodeframe (phase, matched filter,
! sync bits, belief propagation), bpdecode128_90, osd128_90, encode_128_90. msk144_extra_cand is derived from the
! first half of msk144spd.f90 (WSJT-X 3.3.0-beta6's text): the same search, with the number of candidates and the
! two thresholds handed in instead of fixed.
!
! Every constant below is a SETTING, read once from the environment (JTDX_MSK144_*): nothing here has been measured
! on real meteor-scatter traffic, only on simulated pings and on audio without MSK144 (MSK144_PLAN.md section 21).
!
! One caller at a time, the windows in their order - as mskrtd (msk144_window.f90, msk144decoder.h). Inside a window
! the candidate places are tried side by side since 2026-12-17, on a count of threads that scales with the MSK144
! searches' (msk144_extra_search, msk144_extra_place, msk144_place_threads; MSK144_PLAN.md 23o, 23p), and taken in
! their order: the lines are those of one thread.

module msk144_extra_mod

  implicit none

  integer, parameter :: MX_F=1, MX_A=2, MX_C=4, MX_B=8, MX_D=16, MX_E=32
  integer, parameter :: NSPM=864, NZ=7168, NFFT1=8192
  integer, parameter :: MXCAND=12                !room for candidates of one window
  integer, parameter :: MXHINT=80                !the QSO's messages
  integer, parameter :: MXMEM=24                 !messages remembered
  integer, parameter :: MXPING=12                !frames kept of one period
  integer, parameter :: MXPRT=60                 !messages printed in one period
  integer, parameter :: NCHK1=78                 !a codeword's bits 78 to 128: the CRC's 13 and the parity's 38
  integer, parameter :: MXTOLD=20                !D's lines of one period

! ---- what the operator asks for (msk144_extra_set, before every window)
  integer :: mx_on=0                             !the additions switched on, MX_F + MX_A + ...
  integer :: mx_qso=-1                           !what we are sending: 0 CQ, 1 Tx1 ... 5 Tx5 (WSJT-X's count); -1 not told

! ---- the constants, each a setting (mx_env)
  logical :: mx_ready=.false.
  integer :: mx_trace=0                          !JTDX_MSK144_TRACE: 1 a tag behind each line of ours, 2 counts too
  integer :: t_again=0                           !JTDX_TEST_MSK144_SECOND_AGAIN=1, for the tests alone: the second look
                                                 !tells once more what the period has told (tools/ui-check/msk144qso.sh)
  integer :: f_cand=7                            !F  JTDX_MSK144_CAND
  real :: f_thr=2.6                              !F  JTDX_MSK144_CAND_THR   (WSJT-X 3.0)
  real :: f_thr2=12.0                            !F  JTDX_MSK144_CAND_THR2  (WSJT-X 12.0)
  integer :: ap_sync=4                           !A  JTDX_MSK144_AP_SYNC    bad sync bits allowed (WSJT-X's own limit)
  integer :: ap_err(6)=(/9,9,7,5,5,5/)           !A  JTDX_MSK144_AP_ERR1..6 wrong bits allowed among those not given
                                                 !   (11,11,9,7,7,7 at first: two phantom lines on the recorded FT4
                                                 !   hour, with 11 and 10 wrong - MSK144_PLAN.md section 21b)
  integer :: hint_sync=5                         !C  JTDX_MSK144_HINT_SYNC
  real :: hint_z=6.5                             !C  JTDX_MSK144_HINT_Z     the whole frame
  real :: hint_zpart=6.8                         !C  JTDX_MSK144_HINT_ZPART a piece of it (48 bits: none wrong)
  real :: hint_gap=2.0                           !C  JTDX_MSK144_HINT_GAP   over the next best message
  real :: hint_zcheck=3.0                        !C  JTDX_MSK144_HINT_ZCHECK the winner's CRC and parity bits, by
                                                 !   themselves (0: not asked) - MSK144_PLAN.md section 21f
  real :: hint_hz=20.0                           !C  JTDX_MSK144_HINT_HZ    a remembered message: this near its frequency
  integer :: hint_keep=4                         !C  JTDX_MSK144_HINT_KEEP  periods a message is remembered
  integer :: osd_deep=2                          !B  JTDX_MSK144_OSD_DEPTH  1 to 3
  integer :: osd_sync=1                          !B  JTDX_MSK144_OSD_SYNC   bad sync bits allowed
  integer :: osd_hard=14                         !B  JTDX_MSK144_OSD_HARD   wrong bits allowed
  real :: osd_eye=0.86                           !B  JTDX_MSK144_OSD_EYE    the frame's eye, at least
  integer :: sum_sync=3                          !E  JTDX_MSK144_SUM_SYNC
  real :: sum_hz=20.0                            !E  JTDX_MSK144_SUM_HZ
  real :: sum_dt=0.15                            !E  JTDX_MSK144_SUM_DT     s apart at least: another piece of time
  integer :: d_cand=10                           !D  JTDX_MSK144_2ND_CAND
  real :: d_thr=2.3                              !D  JTDX_MSK144_2ND_THR
  real :: d_thr2=10.0                            !D  JTDX_MSK144_2ND_THR2

! ---- what is known of the QSO
  character(len=12) :: s_my='', s_dx=''
  integer :: s_qso=-99
  logical :: s_myok=.false., s_dxok=.false.     !a standard call: a priori bits can be made for it
  integer*1 :: apsym(77)=0                       !"mycall dxcall RRR", +1 / -1
  integer*1 :: apfull(77,3)=0                    !... RRR, 73, RR73
  integer*1 :: mcq(29)=0                         !"CQ"
  integer :: nhint=0
  character(len=37) :: hintmsg(MXHINT)=''
  integer*1 :: hintcw(128,MXHINT)=0              !+1 / -1

! ---- what is remembered from one period to the next
  integer :: s_utc=-1
  real :: s_tsec=-1.0
  integer :: s_period=0                          !counts the periods
  real :: s_noise=-1.0                           !as mskrtd's pnoise: quick to fall, slow to rise
  integer :: nmem=0
  character(len=37) :: memmsg(MXMEM)=''
  integer*1 :: memcw(128,MXMEM)=0
  real :: memhz(MXMEM)=0.0
  integer :: memper(MXMEM)=0
  logical :: memhint(MXMEM)=.false.              !... is one of the QSO's own messages too (mx_memhint)
  logical :: s_memdirty=.true.                   !the QSO's messages or the remembered ones changed: memhint anew

! ---- of the period being received
  integer :: nprt=0
  character(len=37) :: prtmsg(MXPRT)=''
  integer :: nping(2)=0                          !E's frames kept: (1) the first look's, (2) D's (2026-12-17)
  real :: pingsoft(144,MXPING,2)=0.0
  real :: pinghz(MXPING,2)=0.0, pingt(MXPING,2)=0.0, pingeye(MXPING,2)=0.0
  integer :: pingbad(MXPING,2)=0

! ---- D's lines of the period so far: what it has told (msk144_second_window, msk144_extra_skip)
  integer :: n_told=0
  character(len=37) :: s_told(MXTOLD)=''
  logical :: s_skipped=.false.                   !the pass just made went on behind a message the period had told

! ---- counts (JTDX_MSK144_TRACE=2)
  integer :: c_win=0, c_frame=0, c_ap=0, c_osd=0, c_sum=0, c_hint=0, c_bad(0:8)=0
  integer :: c_odd=0                             !with F off: a message WSJT-X's own decoding gave HERE and not there
  real :: c_zmax=0.0, c_zmaxpart=0.0
  integer :: c_skip=0                            !a find the period had told already: the pass went on behind it
! (2026-12-17, MSK144_PLAN.md 23o) the counts a candidate place adds to: each thread its own, for the places are tried
! side by side; a place's share is handed back and the pass adds it when its order reaches the place
!$omp threadprivate(c_frame,c_ap,c_osd,c_hint,c_bad,c_zmax,c_zmaxpart)
  logical :: mx_warm=.false.                     !WSJT-X's routines that fill tables on their first call have had it

! ---- what one candidate place of a window gave (msk144_extra_place)
  type mx_place
     integer :: kind=0                            !1 a find, 2 a message the period has told (the place is that
                                                 !station's), 0 nothing
     character(len=37) :: msg=' '
     character(len=2) :: how='  '
     real :: fest=0.0, tdec=0.0                   !a find's frequency and moment in the window
     integer :: nbad=99                           !the place's best frame, for E: its wrong sync bits, eye, soft bits,
     real :: eye=0.0, soft(144)=0.0, hz=0.0, t=0.0 !frequency and moment in the period
     integer :: ntold=0                           !finds the period had told
     integer :: cnt(13)=0                         !what it added to c_frame, c_ap, c_osd, c_hint, c_bad(0:8)
     real :: zm(2)=0.0                            !its largest c_zmax and c_zmaxpart
  end type mx_place

contains

  subroutine mx_env_int(name,n,lo,hi)
    character(len=*), intent(in) :: name
    integer, intent(inout) :: n
    integer, intent(in) :: lo,hi
    character(len=32) :: v
    integer :: k,ios,m
    call get_environment_variable(name,v,k,ios)
    if(ios.ne.0 .or. k.lt.1) return
    read(v,*,iostat=ios) m
    if(ios.eq.0 .and. m.ge.lo .and. m.le.hi) n=m
  end subroutine mx_env_int

  subroutine mx_env_real(name,x,lo,hi)
    character(len=*), intent(in) :: name
    real, intent(inout) :: x
    real, intent(in) :: lo,hi
    character(len=32) :: v
    integer :: k,ios
    real :: y
    call get_environment_variable(name,v,k,ios)
    if(ios.ne.0 .or. k.lt.1) return
    read(v,*,iostat=ios) y
    if(ios.eq.0 .and. y.ge.lo .and. y.le.hi) x=y
  end subroutine mx_env_real

  subroutine mx_env()
    integer :: i
    character(len=24) :: name
    if(mx_ready) return
    mx_ready=.true.
    call mx_env_int('JTDX_MSK144_TRACE',mx_trace,0,2)
    call mx_env_int('JTDX_TEST_MSK144_SECOND_AGAIN',t_again,0,1)
    call mx_env_int('JTDX_MSK144_CAND',f_cand,1,MXCAND)
    call mx_env_real('JTDX_MSK144_CAND_THR',f_thr,1.5,10.0)
    call mx_env_real('JTDX_MSK144_CAND_THR2',f_thr2,4.0,40.0)
    call mx_env_int('JTDX_MSK144_AP_SYNC',ap_sync,0,8)
    do i=1,6
       write(name,'(a,i1)') 'JTDX_MSK144_AP_ERR',i
       call mx_env_int(trim(name),ap_err(i),0,60)
    enddo
    call mx_env_int('JTDX_MSK144_HINT_SYNC',hint_sync,0,8)
    call mx_env_real('JTDX_MSK144_HINT_Z',hint_z,3.0,12.0)
    call mx_env_real('JTDX_MSK144_HINT_ZPART',hint_zpart,3.0,12.0)
    call mx_env_real('JTDX_MSK144_HINT_GAP',hint_gap,0.0,6.0)
    call mx_env_real('JTDX_MSK144_HINT_ZCHECK',hint_zcheck,0.0,12.0)
    call mx_env_real('JTDX_MSK144_HINT_HZ',hint_hz,1.0,500.0)
    call mx_env_int('JTDX_MSK144_HINT_KEEP',hint_keep,0,40)
    call mx_env_int('JTDX_MSK144_OSD_DEPTH',osd_deep,1,3)
    call mx_env_int('JTDX_MSK144_OSD_SYNC',osd_sync,0,4)
    call mx_env_int('JTDX_MSK144_OSD_HARD',osd_hard,0,60)
    call mx_env_real('JTDX_MSK144_OSD_EYE',osd_eye,0.0,1.0)
    call mx_env_int('JTDX_MSK144_SUM_SYNC',sum_sync,0,4)
    call mx_env_real('JTDX_MSK144_SUM_HZ',sum_hz,1.0,500.0)
    call mx_env_real('JTDX_MSK144_SUM_DT',sum_dt,0.0,5.0)
    call mx_env_int('JTDX_MSK144_2ND_CAND',d_cand,1,MXCAND)
    call mx_env_real('JTDX_MSK144_2ND_THR',d_thr,1.5,10.0)
    call mx_env_real('JTDX_MSK144_2ND_THR2',d_thr2,4.0,40.0)
    mcq=-1
    mcq(27)=1                                    !"CQ" is the number 2 in 28 bits, and the bit behind it is 0
  end subroutine mx_env

! (2026-11-30, the code review's finding 1) which of the remembered messages are among the QSO's own. Such a one is
! asked once, as the QSO's: asked twice - his roger and report, decoded a moment ago and so remembered, and one of
! the messages the QSO can bring next - the two copies got the same sum, neither stood over "the next best", and
! exactly the message he repeats was never taken.
  subroutine mx_memhint()
    integer :: i,j
    do i=1,nmem
       memhint(i)=.false.
       do j=1,nhint
          if(hintmsg(j).eq.memmsg(i)) memhint(i)=.true.
       enddo
    enddo
    s_memdirty=.false.
  end subroutine mx_memhint

end module msk144_extra_mod

! The additions asked for, and what we are sending - from the caller's thread, before a window or a second look.
!   non   the sum of 1 F, 2 A, 4 C, 8 B, 16 D, 32 E; 0: none - this file does nothing
!   nqso  0 CQ, 1 to 5 the Tx message being sent (WSJT-X's QSO progress), -1 not told: everything is tried
subroutine msk144_extra_set(non,nqso)

  use msk144_extra_mod, only : mx_on,mx_qso
  implicit none
  integer, intent(in) :: non,nqso

  mx_on=iand(max(non,0),63)
  mx_qso=nqso
  if(nqso.lt.0 .or. nqso.gt.5) mx_qso=-1

  return
end subroutine msk144_extra_set

! What is being received has changed - the band, the mode, the T/R period, monitoring switched by hand, a recording
! opened (the running program's "new run", msk144decoder.cpp): what was remembered is of what was received before. A
! message decoded on 6 m is no known message on 2 m.
subroutine msk144_extra_forget()

  use msk144_extra_mod
  implicit none

  nmem=0
  nprt=0
  nping=0
  s_noise=-1.0
  s_utc=-1
  s_tsec=-1.0
  n_told=0
  s_memdirty=.true.

  return
end subroutine msk144_extra_forget

! how many messages are remembered (for the tests: the decoder object's rows ask it)
integer function msk144_extra_remembered()

  use msk144_extra_mod, only : nmem
  implicit none

  msk144_extra_remembered=nmem

  return
end function msk144_extra_remembered

! A message's codeword, +1 / -1 - and whether the message is one that packs and reads back as it was written (a
! call out of an unresolved hash, or a text the packer changes, is no known message). The packer and the encoder
! are also the transmit side's, in another thread: the same lock as the generator's (genmsk_128_90.f90).
subroutine msk144_extra_codeword(msg,bits,cw,lok)

  use packjt77
  implicit none
  character(len=37), intent(in) :: msg
  integer*1, intent(out) :: bits(77),cw(128)
  logical, intent(out) :: lok
  character(len=77) :: c77
  character(len=37) :: back
  integer :: i3,n3
  logical :: unpk77_success

  lok=.false.
  bits=0; cw=0
  if(len_trim(msg).lt.1 .or. index(msg,'<...>').gt.0) return
!$omp critical(genmsk_128_90)
  i3=-1; n3=-1
  call pack77(msg,i3,n3,c77,0)
  call unpack77(c77,0,back,unpk77_success,27)
  if(unpk77_success .and. back.eq.msg) then
     read(c77,'(77i1)') bits
     call encode_128_90(bits,cw)
     lok=.true.
  endif
!$omp end critical(genmsk_128_90)
  if(lok) then
     bits=2*bits-1
     cw=2*cw-1
  endif

  return
end subroutine msk144_extra_codeword

! My call or the DX call has changed, or what we are sending: the a priori bits and the QSO's messages anew.
subroutine msk144_extra_calls(mycall,hiscall)

  use msk144_extra_mod
  implicit none
  character(len=12), intent(in) :: mycall,hiscall
  character(len=37) :: msg
  character(len=4) :: rpt
  integer*1 :: bits(77),cw(128)
  logical :: lok
  integer :: i,n
  logical :: lrep,lrrep,lend

  call mx_env()
  if(mycall.eq.s_my .and. hiscall.eq.s_dx .and. mx_qso.eq.s_qso) return
! (2026-11-29, the review of step 3) Nothing that is remembered is let go here. mskrtd begins anew when a call
! changes, and at first so did this - and the DX call changes at every double click on a CQ and at every QSO's
! end: a CQ heard a moment ago was forgotten at the click that answered it. What is remembered - the messages of
! the last periods with their frequencies, the period's own, the frames kept, the noise level - is of what was
! RECEIVED, whoever we are working; it goes at a new run (msk144_extra_forget).
  s_my=mycall; s_dx=hiscall; s_qso=mx_qso
  s_myok=.false.; s_dxok=.false.; nhint=0
  s_memdirty=.true.

! "mycall mycall RRR" packs as a standard message when my call is a standard one: its first 29 bits are my call's
  if(len_trim(mycall).ge.3) then
     msg=trim(mycall)//' '//trim(mycall)//' RRR'
     call msk144_extra_codeword(msg,bits,cw,lok)
     if(lok .and. bits(75).eq.-1 .and. bits(76).eq.-1 .and. bits(77).eq.1) then
        s_myok=.true.
        apsym=bits
     endif
  endif
  if(s_myok .and. len_trim(hiscall).ge.3 .and. hiscall.ne.mycall) then
     msg=trim(mycall)//' '//trim(hiscall)//' RRR'
     call msk144_extra_codeword(msg,bits,cw,lok)
     if(lok .and. bits(75).eq.-1 .and. bits(76).eq.-1 .and. bits(77).eq.1) then
        s_dxok=.true.
        apsym=bits
        apfull(:,1)=bits
        msg=trim(mycall)//' '//trim(hiscall)//' 73'
        call msk144_extra_codeword(msg,bits,cw,lok); if(lok) apfull(:,2)=bits
        if(.not.lok) s_dxok=.false.
        msg=trim(mycall)//' '//trim(hiscall)//' RR73'
        call msk144_extra_codeword(msg,bits,cw,lok); if(lok) apfull(:,3)=bits
        if(.not.lok) s_dxok=.false.
     endif
  endif
  if(.not.s_dxok) return

! The messages the DX station can send us next, by what we are sending (C):
!   Tx1 (my grid)      his report                                 -10 to +24
!   Tx2 (my report)    his roger and report                       R-10 to R+24
!   Tx3 (R and report) RRR, RR73, 73
!   Tx4 (RRR, RR73)    73, or his roger and report once more
!   Tx5 (73)           73, RR73, RRR
!   CQ                 none: who answers is not known
!   not told           all of them
  lrep=mx_qso.eq.1 .or. mx_qso.lt.0
  lrrep=mx_qso.eq.2 .or. mx_qso.eq.4 .or. mx_qso.lt.0
  lend=mx_qso.ge.3 .or. mx_qso.lt.0
  do n=1,3
     if(.not.lend) exit
     if(n.eq.1) msg=trim(mycall)//' '//trim(hiscall)//' RRR'
     if(n.eq.2) msg=trim(mycall)//' '//trim(hiscall)//' RR73'
     if(n.eq.3) msg=trim(mycall)//' '//trim(hiscall)//' 73'
     if(mx_qso.eq.4 .and. n.ne.3) cycle
     call msk144_extra_codeword(msg,bits,cw,lok)
     if(lok .and. nhint.lt.MXHINT) then
        nhint=nhint+1; hintmsg(nhint)=msg; hintcw(:,nhint)=cw
     endif
  enddo
  do i=-10,24
     write(rpt,'(i3.2)') i
     if(i.ge.0) write(rpt,'(a1,i2.2)') '+',i
     rpt=adjustl(rpt)
     if(lrep) then
        msg=trim(mycall)//' '//trim(hiscall)//' '//trim(rpt)
        call msk144_extra_codeword(msg,bits,cw,lok)
        if(lok .and. nhint.lt.MXHINT) then
           nhint=nhint+1; hintmsg(nhint)=msg; hintcw(:,nhint)=cw
        endif
     endif
     if(lrrep) then
        msg=trim(mycall)//' '//trim(hiscall)//' R'//trim(rpt)
        call msk144_extra_codeword(msg,bits,cw,lok)
        if(lok .and. nhint.lt.MXHINT) then
           nhint=nhint+1; hintmsg(nhint)=msg; hintcw(:,nhint)=cw
        endif
     endif
  enddo

  return
end subroutine msk144_extra_calls

! A new period: what was printed and the frames kept are of the period before; what is remembered grows older.
! mskrtd's own rule for "a new period": another time, or the moment in the period going backwards.
subroutine msk144_extra_period(nutc,tsec)

  use msk144_extra_mod
  implicit none
  integer, intent(in) :: nutc
  real, intent(in) :: tsec
  integer :: i,k

  if(nutc.ne.s_utc .or. tsec.lt.s_tsec) then
     s_period=s_period+1
     nprt=0
     nping=0
     k=0
     do i=1,nmem                                 !the remembered messages that are too old are let go
        if(s_period-memper(i).le.hint_keep) then
           k=k+1
           if(k.ne.i) then
              memmsg(k)=memmsg(i); memcw(:,k)=memcw(:,i); memhz(k)=memhz(i); memper(k)=memper(i)
           endif
        endif
     enddo
     nmem=k
     s_memdirty=.true.
     n_told=0                                    !(2026-12-16) D's lines are the period's: they begin with it
  endif
  s_utc=nutc
  s_tsec=tsec

  return
end subroutine msk144_extra_period

! A message has been printed, by WSJT-X's decoder or from here: it is not printed again in this period from here,
! and it may be remembered with its frequency for the periods to come (C), by nremember:
!   1  remembered - what was READ from the signal: WSJT-X's own lines, and ours of F, B and E
!   2  kept, if it is remembered already - a known message found again: the station is still there, and its message
!      stays known for four periods more. It makes nothing known that was not
!   0  not remembered - a line a priori gave: what was found with foreknowledge is no knowledge for the next period
!      (on the recorded FT4 hour a phantom line of a priori was remembered, and then fitted its own frame once more)
subroutine msk144_extra_note(msg,hz,nremember)

  use msk144_extra_mod
  implicit none
  character(len=37), intent(in) :: msg
  real, intent(in) :: hz
  integer, intent(in) :: nremember
  integer*1 :: bits(77),cw(128)
  logical :: lok
  integer :: i,k

  if(len_trim(msg).lt.1) return
  do i=1,nprt
     if(prtmsg(i).eq.msg) go to 10
  enddo
  if(nprt.lt.MXPRT) then
     nprt=nprt+1
     prtmsg(nprt)=msg
  endif
10 continue
  if(nremember.lt.1) return
  if(msg(1:1).eq.'<' .and. index(msg,' ').lt.index(msg,'>')) return   !a short message: another code
  do i=1,nmem
     if(memmsg(i).eq.msg) then
        memhz(i)=hz; memper(i)=s_period
        return
     endif
  enddo
  if(nremember.ne.1) return
  call msk144_extra_codeword(msg,bits,cw,lok)
  if(.not.lok) return
  if(nmem.lt.MXMEM) then
     nmem=nmem+1
     k=nmem
  else                                           !the oldest gives its place
     k=1
     do i=2,MXMEM
        if(memper(i).lt.memper(k)) k=i
     enddo
  endif
  memmsg(k)=msg; memcw(:,k)=cw; memhz(k)=hz; memper(k)=s_period
  s_memdirty=.true.

  return
end subroutine msk144_extra_note

! how a line of ours was found, and what msk144_extra_note may do with its message: 0 a priori, 2 a known message,
! 1 everything read from the signal alone (F, B, E)
integer function msk144_extra_keeps(how)

  implicit none
  character(len=2), intent(in) :: how

  msk144_extra_keeps=1
  if(how(1:1).eq.'A') msk144_extra_keeps=0
  if(how(1:1).eq.'C') msk144_extra_keeps=2

  return
end function msk144_extra_keeps

logical function msk144_extra_printed(msg)

  use msk144_extra_mod
  implicit none
  character(len=37), intent(in) :: msg
  integer :: i

  msk144_extra_printed=.true.
  do i=1,nprt
     if(prtmsg(i).eq.msg) return
  enddo
  msk144_extra_printed=.false.

  return
end function msk144_extra_printed

! (2026-11-30, the code review's finding 4) Is a message found in a window one the period has told already? Then it
! is no find, and the pass goes on to the PLACES behind it. At first the pass ended at the first find and its
! caller dropped the line: a window that held a station already printed was given up there, and a second station
! in it - weaker, or a little later - was never tried. The place itself is left at once (msk144_extra_pass: cycle
! cand, cycle avg): its other frames are that station's too, and trying every one of them through to a priori and
! the OSD made eight periods of long strong bursts cost 76 s where they had cost 2.6 (measured before it was so).
! And the places behind it are asked for anew (msk144_extra_pass), for the list of a window is filled by its
! strongest ping.
! In the second look with the tests' switch (JTDX_TEST_MSK144_SECOND_AGAIN=1) a message the period has told is a
! find once more - once: what this look has told itself is in s_told.
logical function msk144_extra_skip(msg,lwide)

  use msk144_extra_mod
  implicit none
  character(len=37), intent(in) :: msg
  logical, intent(in) :: lwide
  logical, external :: msk144_extra_printed
  integer :: i

  msk144_extra_skip=.false.
  if(.not.msk144_extra_printed(msg)) return
  if(lwide .and. t_again.eq.1) then
     do i=1,n_told
        if(s_told(i).eq.msg) msk144_extra_skip=.true.
     enddo
     return
  endif
  msk144_extra_skip=.true.

  return
end function msk144_extra_skip

! (2026-11-30, the code review's finding 7) The calls of a message that IS printed, into the slice's list for the hash
! tables (fillhash merges it at the window's end, msk144_hash.f90). This is the one door for what the additions
! find: at first every candidate that came through the screen - or that WSJT-X's own decoding read in a frame the
! additions looked at - left its calls there at once, and a candidate refused a line later (the judge of the FT8
! decoder, a priori's own rules, a message the period had told) stayed in the tables: "DB8NVB/R", of a phantom
! candidate of the recorded FT4 hour, could name a later <...>. The text is packed again and read as a received
! message into slice 1, as msk144decodeframe reads one; the packer is the transmit side's too (the same lock).
subroutine msk144_extra_keep(msg)

  use packjt77
  implicit none
  character(len=37), intent(in) :: msg
  character(len=77) :: c77
  character(len=37) :: back
  integer :: i3,n3
  logical :: unpk77_success

  if(len_trim(msg).lt.1 .or. index(msg,'<...>').gt.0) return
  if(msg(1:1).eq.'<' .and. index(msg,' ').lt.index(msg,'>')) return   !a short message: another code, no call in it
!$omp critical(genmsk_128_90)
  i3=-1; n3=-1
  call pack77(msg,i3,n3,c77,0)
  call unpack77(c77,1,back,unpk77_success,1)
!$omp end critical(genmsk_128_90)

  return
end subroutine msk144_extra_keep

! The places of a window worth a look - derived from the first half of WSJT-X's msk144spd (3.3.0-beta6's text): the
! spectrum of the squared signal every 18 ms, the two lines an MSK144 signal makes there, the stronger one's height
! over the lower quartile, and its height over the mean of its range for the places the first rule left out. What
! differs: the number of candidates and the two thresholds are handed in (WSJT-X: 5, 3.0, 12.0), and the
! candidates are given back instead of being decoded here.
subroutine msk144_extra_cand(cbig,n,ntol,fc,ncmax,thr,thr2,ndet,nstart,ferrs)

  use msk_spectrum, only: msk_clip_spectrum_window,msk_peak_offset
  use, intrinsic :: ieee_arithmetic, only: ieee_is_finite
  implicit none
  integer, parameter :: NSPM=864, MAXSTEPS=100, NFFT=NSPM
  integer, intent(in) :: n,ntol,ncmax
  complex, intent(in) :: cbig(n)
  real, intent(in) :: fc,thr,thr2
  integer, intent(out) :: ndet,nstart(ncmax)
  real, intent(out) :: ferrs(ncmax)
  complex :: ctmp(NFFT)
  integer :: iloc(1),indices(MAXSTEPS)
  logical :: ismask(NFFT),high_window_usable,low_window_usable
  real :: detmet(-2:MAXSTEPS+3),detmet2(-2:MAXSTEPS+3),detfer(MAXSTEPS),rcw(12),tonespec(NFFT)
  real*8 :: df,fs,pi,nfhi,nflo,ihlo_requested,ihhi_requested,illo_requested,ilhi_requested
  integer :: nstep,ihlo,ihhi,illo,ilhi,i2000,i4000,istp,ns,ne,ihpk,ilpk,ip,il,i
  real :: deltah,deltal,ah,al,ahavp,alavp,trath,tratl,ferrh,ferrl,ferr,xmed,angle

  ndet=0
  if(n.lt.3*NSPM .or. ntol.lt.0 .or. ncmax.lt.1 .or. .not.ieee_is_finite(fc)) return
  pi=4d0*datan(1d0)
  fs=12000.0
  df=fs/NFFT
  do i=1,12
     angle=(i-1)*pi/12.0
     rcw(i)=(1-cos(angle))/2
  enddo

  nstep=min(MAXSTEPS,(n-NSPM)/216)  ! 72ms/4=18ms steps
  detmet=0
  detmet2=0
  detfer=-999.99
  nfhi=2d0*(dble(fc)+500d0)
  nflo=2d0*(dble(fc)-500d0)
  ihlo_requested=(nfhi-2d0*dble(ntol))/df + 1d0
  ihhi_requested=(nfhi+2d0*dble(ntol))/df + 1d0
  illo_requested=(nflo-2d0*dble(ntol))/df + 1d0
  ilhi_requested=(nflo+2d0*dble(ntol))/df + 1d0
  call msk_clip_spectrum_window(NFFT,ihlo_requested,ihhi_requested,ihlo,ihhi,high_window_usable)
  call msk_clip_spectrum_window(NFFT,illo_requested,ilhi_requested,illo,ilhi,low_window_usable)
  if(.not.high_window_usable .or. .not.low_window_usable) return
  i2000=nint(nflo/df) + 1
  i4000=nint(nfhi/df) + 1
  do istp=1,nstep
     ns=1+216*(istp-1)
     ne=ns+NSPM-1
     if( ne .gt. n ) exit
     ctmp=cmplx(0.0,0.0)
     ctmp(1:NSPM)=cbig(ns:ne)
     ctmp=ctmp**2
     ctmp(1:12)=ctmp(1:12)*rcw
     ctmp(NSPM-11:NSPM)=ctmp(NSPM-11:NSPM)*rcw(12:1:-1)
     call four2a(ctmp,NFFT,1,-1,1)
     tonespec=abs(ctmp)**2

     ismask=.false.
     ismask(ihlo:ihhi)=.true.  ! high tone search window
     iloc=maxloc(tonespec,ismask)
     ihpk=iloc(1)
     deltah=msk_peak_offset(ctmp,ihpk)
     ah=tonespec(ihpk)
     ahavp=(sum(tonespec,ismask)-ah)/count(ismask)
     trath=ah/(ahavp+0.01)
     ismask=.false.
     ismask(illo:ilhi)=.true.   ! window for low tone
     iloc=maxloc(tonespec,ismask)
     ilpk=iloc(1)
     deltal=msk_peak_offset(ctmp,ilpk)
     al=tonespec(ilpk)
     alavp=(sum(tonespec,ismask)-al)/count(ismask)
     tratl=al/(alavp+0.01)
     ferrh=(ihpk+deltah-i4000)*df/2.0
     ferrl=(ilpk+deltal-i2000)*df/2.0
     if( ah .ge. al ) then
        ferr=ferrh
     else
        ferr=ferrl
     endif
     detmet(istp)=max(ah,al)
     detmet2(istp)=max(trath,tratl)
     detfer(istp)=ferr
  enddo

  call indexx(detmet(1:nstep),nstep,indices) !find median of detection metric vector
  xmed=detmet(indices(nstep/4))
  if(xmed.le.0.0 .or. .not.ieee_is_finite(xmed)) return
  detmet=detmet/xmed ! noise floor of detection metric is 1.0

  do ip=1,ncmax ! Find candidates
     iloc=maxloc(detmet(1:nstep))
     il=iloc(1)
     if( (detmet(il) .lt. thr) ) exit
     if( abs(detfer(il)) .le. ntol ) then
        ndet=ndet+1
        nstart(ndet)=1+(il-1)*216+1
        ferrs(ndet)=detfer(il)
     endif
     detmet(il)=0.0
  enddo

  if( ndet .lt. 3 ) then
     do ip=1,ncmax-ndet ! Find candidates
        iloc=maxloc(detmet2(1:nstep))
        il=iloc(1)
        if( (detmet2(il) .lt. thr2) ) exit
        if( abs(detfer(il)) .le. ntol ) then
           ndet=ndet+1
           nstart(ndet)=1+(il-1)*216+1
           ferrs(ndet)=detfer(il)
        endif
        detmet2(il)=0.0
     enddo
  endif

  return
end subroutine msk144_extra_cand

! The message screen for a line of ours that was READ from the signal (not a known message, whose text was given):
! WSJT-X's own rule for the message types MSK144 carries, no call out of an unresolved hash, and the FT8 decoder's
! judge (chkfalse8: calls that cannot be calls, prefixes nobody has, a square the prefix cannot be in). iaptype: 0,
! or the a priori kind 1 to 3 as chkfalse8 counts them.
subroutine msk144_extra_screen(bits,iaptype,msg,lok)

  use packjt77
  implicit none
  integer*1, intent(in) :: bits(77)              !0 / 1
  integer, intent(in) :: iaptype
  character(len=37), intent(out) :: msg
  logical, intent(out) :: lok
  character(len=77) :: c77
  character(len=37) :: msgchk
  integer :: i3,n3,nbadcrc,ngriddel
  logical :: unpk77_success
  logical(1) :: lcall1hash

  lok=.false.
  msg=' '
  write(c77,'(77i1)') bits
  read(c77(72:77),'(2b3)') n3,i3
  if( (i3.eq.0.and.(n3.eq.1 .or. n3.eq.3 .or. n3.eq.4 .or. n3.gt.5)) .or. i3.eq.3 .or. i3.gt.5 ) return
  call unpack77(c77,1,msg,unpk77_success,25)    !read as a received message, and nothing saved: slice 25, as FT8's a
                                                 !priori and FT4's round trips read theirs (the calls of a message
                                                 !that is printed go in by msk144_extra_keep - finding 7)
  if(.not.unpk77_success) return
  if(index(msg,'<...>').gt.0) return
  msgchk=msg
  nbadcrc=0; ngriddel=0
  lcall1hash=msg(1:1).eq.'<'
  call chkfalse8(msgchk,i3,n3,nbadcrc,iaptype,lcall1hash,ngriddel)
  if(nbadcrc.ne.0) then
     msg=' '
     return
  endif
  lok=.true.

  return
end subroutine msk144_extra_screen

! The same screen for a message that WSJT-X's own decoding (msk144decodeframe) read in a frame the additions looked
! at and WSJT-X's decoder did not - one of the two more places (F), a window of the second look (D). WSJT-X's routine
! gives the text back, not the bits: the text is packed again for its type.
subroutine msk144_extra_screen_text(msg,lok)

  use packjt77
  implicit none
  character(len=37), intent(in) :: msg
  logical, intent(out) :: lok
  character(len=77) :: c77
  character(len=37) :: msgchk
  integer :: i3,n3,nbadcrc,ngriddel
  logical(1) :: lcall1hash

  lok=.false.
  if(len_trim(msg).lt.1 .or. index(msg,'<...>').gt.0) return
!$omp critical(genmsk_128_90)
  i3=-1; n3=-1
  call pack77(msg,i3,n3,c77,0)
!$omp end critical(genmsk_128_90)
  msgchk=msg
  nbadcrc=0; ngriddel=0
  lcall1hash=msg(1:1).eq.'<'
  call chkfalse8(msgchk,i3,n3,nbadcrc,0,lcall1hash,ngriddel)
  lok=nbadcrc.eq.0

  return
end subroutine msk144_extra_screen_text

! One frame - 864 samples, the sync word at its start - through WSJT-X's own decoding (msk144decodeframe) and then
! over the known messages (C, msk144_extra_known). how: 'F' WSJT-X's decoding alone, 'C' a known message over the
! whole frame, 'Cp' over a piece of it. Nothing found: what the frame was like, for A, B and E - its soft bits made
! even (WSJT-X leaves them as they are when more than 4 sync bits are wrong), the wrong sync bits, and the eye (the
! mean size of a soft bit: 0.8 for noise, 1 for a clean signal).
subroutine msk144_extra_frame(ct,hz,msg,how,nok,softbits,nbad,eye)

  use msk144_extra_mod
  implicit none
  complex, intent(inout) :: ct(NSPM)
  real, intent(in) :: hz
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok,nbad
  real, intent(out) :: softbits(144),eye
  integer, parameter :: s8(8)=(/-1,1,1,1,-1,-1,1,-1/)
  real :: sav,s2av,ssig
  integer :: nsucc,hard(144)

  nok=0
  how='  '
  msg=' '
  c_frame=c_frame+1
  call msk144decodeframe(ct,softbits,msg,nsucc)  !into slice 25 (msk144_extra_pass): its calls go in when its line is
                                                 !made (msk144_extra_keep), not here
  if(nsucc.gt.0) then
     nok=1
     how='F '
     nbad=0; eye=1.0
     return
  endif
  msg=' '
  hard=-1
  where(softbits.ge.0.0) hard=1
  nbad=(8-sum(hard(1:8)*s8))/2 + (8-sum(hard(57:64)*s8))/2
  if(nbad.gt.4) then                             !WSJT-X returned before it made the soft bits even
     sav=sum(softbits)/144
     s2av=sum(softbits*softbits)/144
     ssig=sqrt(max(s2av-sav*sav,0.0))
     if(ssig.le.0.0) then
        nbad=99; eye=0.0
        return
     endif
     softbits=softbits/ssig
  endif
  c_bad(min(nbad,8))=c_bad(min(nbad,8))+1
  eye=sum(abs(softbits))/144
  if(iand(mx_on,MX_C).ne.0) call msk144_extra_known(softbits,nbad,hz,msg,how,nok)

  return
end subroutine msk144_extra_frame

! C: a frame's soft bits laid over the messages that are known - those the QSO can bring next (msk144_extra_calls),
! and those remembered from the last periods that were decoded within hint_hz of this frame's frequency. For each
! message the soft bits are multiplied by its codeword's +1 / -1 and summed, over the frame's 128 code bits and over
! every piece of 96, 64 and 48 bits in a row (the frame taken as a ring, a piece beginning at every eighth bit), and
! the sum is divided by the root of the piece's energy: for noise that number is spread as a standard normal one,
! whatever the piece's length, and it cannot be more than the root of the number of bits. A message is taken when
! its number is hint_z or more over the whole frame - or hint_zpart over a piece - AND stands hint_gap over the next
! best message's.
! (2026-11-30, MSK144_PLAN.md section 21f: finding N1) AND when its CRC and parity bits speak for it by themselves:
! the same number over the codeword's bits 78 to 128 alone - those of them that lie in the piece - is hint_zcheck
! or more. "Stands over the next best" compares the messages that are KNOWN, and a message that is not known can
! share most of its message bits with one that is: "W9XYZ K1ABC R-09" has the first 58 bits of the remembered
! "W9XYZ K1ABC EN37", a piece of 48 code bits inside them speaks for both alike, and the remembered one was
! printed in a period that carried the other (a phantom decode; seen with "CQ PJ4/K1ABC" in the period of
! "PJ4/K1ABC <W9XYZ>"). The check bits of two different messages have nothing in common: by them the frame says
! which message it is. The rule only refuses a winner - which messages compete, and by what, is as before.
! (The code review's finding 1) A remembered message that is one of the QSO's own is asked once (mx_memhint).
subroutine msk144_extra_known(softbits,nbad,hz,msg,how,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144),hz
  integer, intent(in) :: nbad
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok
  integer, parameter :: spans(3)=(/96,64,48/)
  real :: llr0(128),z,zz,zc,zok,zbest,znext,zpbest,zpnext,zcbest,zokbest,p(128),se
  real :: cp(0:256),ce(0:256),cpc(0:256),cec(0:256)
  integer :: i,k,ibest,ipbest,j,i0

  nok=0
  how='  '
  msg=' '
  if(nbad.gt.hint_sync .or. nhint+nmem.lt.1) return
  if(s_memdirty) call mx_memhint()
  llr0(1:48)=softbits(9:9+47)
  llr0(49:128)=softbits(65:65+80-1)
  zbest=-99.0; znext=-99.0; ibest=0              !the whole frame
  zpbest=-99.0; zpnext=-99.0; ipbest=0           !a piece
  zcbest=-99.0; zokbest=-99.0                    !the winners' check bits
  ce(0)=0.0                                      !the soft bits' energy, summed up twice round the ring
  cec(0)=0.0                                     !and that of the CRC and parity bits alone
  do i=1,256
     k=mod(i-1,128)+1
     ce(i)=ce(i-1)+llr0(k)**2
     cec(i)=cec(i-1)
     if(k.ge.NCHK1) cec(i)=cec(i)+llr0(k)**2
  enddo
  se=ce(128)
  if(se.le.0.0) return
  do j=1,nhint+nmem
     if(j.le.nhint) then
        p=llr0*hintcw(:,j)
     else
        if(memhint(j-nhint)) cycle                !one of the QSO's own: asked above, once
        if(abs(memhz(j-nhint)-hz).gt.hint_hz) cycle
        p=llr0*memcw(:,j-nhint)
     endif
     c_hint=c_hint+1
     cp(0)=0.0
     cpc(0)=0.0
     do i=1,256
        k=mod(i-1,128)+1
        cp(i)=cp(i-1)+p(k)
        cpc(i)=cpc(i-1)
        if(k.ge.NCHK1) cpc(i)=cpc(i)+p(k)
     enddo
     z=cp(128)/sqrt(se)
     zc=-99.0
     if(cec(128).gt.0.0) zc=cpc(128)/sqrt(cec(128))
     if(z.gt.zbest) then
        znext=zbest
        zbest=z; ibest=j; zcbest=zc
     else if(z.gt.znext) then
        znext=z
     endif
     z=-99.0                                     !the best piece: what the messages are compared by, as before
     zok=-99.0                                   !the best piece whose own check bits speak for the message
     do k=1,3
        do i0=0,120,8
           if(ce(i0+spans(k))-ce(i0).le.0.0) cycle
           zz=(cp(i0+spans(k))-cp(i0))/sqrt(ce(i0+spans(k))-ce(i0))
           z=max(z,zz)
           zc=-99.0
           if(cec(i0+spans(k))-cec(i0).gt.0.0) zc=(cpc(i0+spans(k))-cpc(i0))/sqrt(cec(i0+spans(k))-cec(i0))
           if(hint_zcheck.le.0.0 .or. zc.ge.hint_zcheck) zok=max(zok,zz)
        enddo
     enddo
     if(z.gt.zpbest) then
        zpnext=zpbest
        zpbest=z; ipbest=j; zokbest=zok
     else if(z.gt.zpnext) then
        zpnext=z
     endif
  enddo
  c_zmax=max(c_zmax,zbest)
  c_zmaxpart=max(c_zmaxpart,zpbest)
  j=0
  if(ibest.gt.0 .and. zbest.ge.hint_z .and. zbest-znext.ge.hint_gap) then
     if(hint_zcheck.le.0.0 .or. zcbest.ge.hint_zcheck) then
        j=ibest
        how='C '
     endif
  endif
  if(j.eq.0 .and. ipbest.gt.0 .and. zpbest.ge.hint_zpart .and. zpbest-zpnext.ge.hint_gap) then
     if(zokbest.ge.hint_zpart) then
        j=ipbest
        how='Cp'
     endif
  endif
  if(j.gt.0) then
     if(j.le.nhint) then
        msg=hintmsg(j)
     else
        msg=memmsg(j-nhint)
     endif
     nok=1
  endif

  return
end subroutine msk144_extra_known

! A: the best frame of one synchronisation - of its two peaks and three sample offsets the one with the fewest
! wrong sync bits - given to WSJT-X's belief propagation again with the bits that are known set as certain:
!   1  CQ ? ?              2  mycall ? ?              3  mycall dxcall ?
!   4  mycall dxcall RRR   5  mycall dxcall 73        6  mycall dxcall RR73
! which of them, by what we are sending (WSJT-X's table for FT8). A codeword it then finds is taken when few enough
! of the bits that were NOT given are wrong in the frame, and when the message passes the screen. And with kinds 1
! and 2 - one call given, everything else read - not when it is a contest's roger, "mycall K1ABC R FN42": this
! program has no contest in MSK144, half of all chance codewords have that bit set, and both phantom lines of the
! FT4 hour were of that form.
subroutine msk144_extra_ap(softbits,nbad,msg,how,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144)
  integer, intent(in) :: nbad
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok
  real :: llr0(128),llr(128),apmag
  integer*1 :: apmask(128),cw(128),dec77(77)
  integer :: i,k,it,ntypes,types(6),nhard,niter,nerr
  logical :: lok
  character(len=37) :: cand

  nok=0
  how='  '
  msg=' '
  if(nbad.gt.ap_sync) return
  ntypes=0
  if(mx_qso.lt.0) then
     ntypes=1; types(1)=1
     if(s_myok) then; ntypes=2; types(2)=2; endif
     if(s_dxok) then; ntypes=6; types(3)=3; types(4)=4; types(5)=5; types(6)=6; endif
  else if(mx_qso.eq.0) then
     ntypes=1; types(1)=1
     if(s_myok) then; ntypes=2; types(2)=2; endif
  else if(mx_qso.le.2) then
     if(s_myok) then; ntypes=1; types(1)=2; endif
     if(s_dxok) then; ntypes=2; types(2)=3; endif
  else if(mx_qso.le.4) then
     if(s_dxok) then; ntypes=4; types(1)=3; types(2)=4; types(3)=5; types(4)=6; endif
  else
     ntypes=1; types(1)=1
     if(s_myok) then; ntypes=2; types(2)=2; endif
     if(s_dxok) then; ntypes=3; types(3)=3; endif
  endif
  llr0(1:48)=softbits(9:9+47)
  llr0(49:128)=softbits(65:65+80-1)
  llr0=2.0*llr0/(0.60*0.60)                      !WSJT-X's sigma
  apmag=maxval(abs(llr0))*1.01
  do k=1,ntypes
     it=types(k)
     llr=llr0
     apmask=0
     if(it.le.3) then                            !a standard message: the type's three bits are 0 0 1
        apmask(75:77)=1
        llr(75:76)=-apmag
        llr(77)=apmag
     endif
     select case(it)
     case(1)
        apmask(1:29)=1; llr(1:29)=apmag*mcq
     case(2)
        apmask(1:29)=1; llr(1:29)=apmag*apsym(1:29)
     case(3)
        apmask(1:58)=1; llr(1:58)=apmag*apsym(1:58)
     case default
        apmask(1:77)=1; llr(1:77)=apmag*apfull(:,it-3)
     end select
     c_ap=c_ap+1
     call bpdecode128_90(llr,apmask,10,dec77,cw,nhard,niter)
     if(nhard.lt.0) cycle
     nerr=0                                      !the wrong bits among those that were not given
     do i=1,128
        if(apmask(i).eq.0 .and. (2*cw(i)-1)*llr0(i).lt.0.0) nerr=nerr+1
     enddo
     if(nerr.gt.ap_err(it)) cycle
     call msk144_extra_screen(dec77,min(it,3),cand,lok)
     if(.not.lok) cycle
     if(it.eq.1 .and. cand(1:3).ne.'CQ ') cycle
     if(it.le.2 .and. index(cand,' R ').gt.0) cycle
     msg=cand
     nok=1
     write(how,'(a1,i1)') 'A',it
     return
  enddo

  return
end subroutine msk144_extra_ap

! B: the frame of a candidate that synchronised best and did not decode, through WSJT-X's ordered-statistics
! decoder. It always finds a codeword; the 13-bit check sum, the count of wrong bits, the frame's eye and the
! message screen say whether it is one that was sent.
subroutine msk144_extra_osd(softbits,nbad,eye,msg,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144),eye
  integer, intent(in) :: nbad
  character(len=37), intent(out) :: msg
  integer, intent(out) :: nok
  real :: llr(128),dmin
  integer*1 :: apmask(128),cw(128),dec77(77)
  integer :: nhard,ndeep
  logical :: lok

  nok=0
  msg=' '
  if(nbad.gt.osd_sync .or. eye.lt.osd_eye) return
  llr(1:48)=softbits(9:9+47)
  llr(49:128)=softbits(65:65+80-1)
  llr=2.0*llr/(0.60*0.60)
  apmask=0
  ndeep=osd_deep
  c_osd=c_osd+1
  call osd128_90(llr,apmask,ndeep,dec77,cw,nhard,dmin)
  if(nhard.le.0 .or. nhard.gt.osd_hard) return   !not positive: the check sum does not fit
  call msk144_extra_screen(dec77,0,msg,lok)
  if(lok) nok=1

  return
end subroutine msk144_extra_osd

! E: the best frame of a window that did not decode, added to the frames kept of this period that are of another
! moment and of the same frequency - to each alone, then to all of them - and the sum through WSJT-X's belief
! propagation with WSJT-X's own limit. Then the frame is kept (in the place of one of the same moment that was
! worse).
! (2026-12-17, MSK144_PLAN.md 23m) Each look keeps its frames apart (lwide: D's window). The first look adds only
! its own: with D in the period D's frames came into one store between the first look's windows - they took places,
! won "the better one stays" and joined the sum of all, and the first look lost 2 lines on the decision set that it
! read when D came after the period (KB1HY N8CLZ EN82, CQ N4JP FM14). D adds both looks' frames, of one moment and
! frequency the better one (a tie: the first look's), as one store gave it.
subroutine msk144_extra_sum(softbits,nbad,eye,hz,t,lwide,msg,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144),eye,hz,t
  integer, intent(in) :: nbad
  logical, intent(in) :: lwide
  character(len=37), intent(out) :: msg
  integer, intent(out) :: nok
  real :: s(144),sall(144),llr(128)
  integer*1 :: apmask(128),cw(128),dec77(77)
  integer :: i,j,jj,n,k,nhard,niter,ntry,me,L,Lo,nuse,useL(2*MXPING),usej(2*MXPING)
  logical :: lok,lskip

  nok=0
  msg=' '
  if(nbad.gt.sum_sync) return
  me=1                                           !the look's own store
  if(lwide) me=2
  nuse=0                                         !the frames to add to: the first look its own, D both
  do L=1,me
     do j=1,nping(L)
        if(abs(pinghz(j,L)-hz).gt.sum_hz .or. abs(pingt(j,L)-t).lt.sum_dt) cycle
        if(me.eq.2) then                         !of one moment and frequency in both stores: the better one
           Lo=3-L
           lskip=.false.
           do jj=1,nping(Lo)
              if(abs(pinghz(jj,Lo)-pinghz(j,L)).gt.sum_hz .or. abs(pingt(jj,Lo)-pingt(j,L)).ge.sum_dt) cycle
              if(pingbad(jj,Lo).lt.pingbad(j,L)) lskip=.true.
              if(pingbad(jj,Lo).eq.pingbad(j,L) .and. pingeye(jj,Lo).gt.pingeye(j,L)) lskip=.true.
              if(pingbad(jj,Lo).eq.pingbad(j,L) .and. pingeye(jj,Lo).eq.pingeye(j,L) .and. L.eq.2) lskip=.true.
           enddo
           if(lskip) cycle
        endif
        nuse=nuse+1
        useL(nuse)=L
        usej(nuse)=j
     enddo
  enddo
  sall=softbits
  n=1
  ntry=0
  do i=1,nuse+1
     if(i.le.nuse) then
        s=(softbits+pingsoft(:,usej(i),useL(i)))/sqrt(2.0)
        sall=sall+pingsoft(:,usej(i),useL(i))
        n=n+1
     else
        if(n.lt.3) exit                          !all of them: only when there are more than two
        s=sall/sqrt(real(n))
     endif
     llr(1:48)=s(9:9+47)
     llr(49:128)=s(65:65+80-1)
     llr=2.0*llr/(0.60*0.60)
     apmask=0
     c_sum=c_sum+1
     call bpdecode128_90(llr,apmask,10,dec77,cw,nhard,niter)
     if(nhard.lt.0 .or. nhard.ge.18) cycle
     call msk144_extra_screen(dec77,0,msg,lok)
     if(lok) then
        nok=1
        return
     endif
  enddo

  k=0                                            !kept in the look's own store
  do j=1,nping(me)                               !the same moment on the same frequency: the better one stays
     if(abs(pinghz(j,me)-hz).le.sum_hz .and. abs(pingt(j,me)-t).lt.sum_dt) then
        if(nbad.gt.pingbad(j,me) .or. (nbad.eq.pingbad(j,me) .and. eye.le.pingeye(j,me))) return
        k=j
        exit
     endif
  enddo
  if(k.eq.0) then
     if(nping(me).lt.MXPING) then
        nping(me)=nping(me)+1
        k=nping(me)
     else                                        !no room: the worst gives its place, if it is worse
        k=1
        do j=2,MXPING
           if(pingbad(j,me).gt.pingbad(k,me) .or.                                                            &
                (pingbad(j,me).eq.pingbad(k,me) .and. pingeye(j,me).lt.pingeye(k,me))) k=j
        enddo
        if(nbad.gt.pingbad(k,me) .or. (nbad.eq.pingbad(k,me) .and. eye.le.pingeye(k,me))) return
     endif
  endif
  pingsoft(:,k,me)=softbits; pinghz(k,me)=hz; pingt(k,me)=t; pingbad(k,me)=nbad; pingeye(k,me)=eye

  return
end subroutine msk144_extra_sum

! One window - its analytic signal, eight frames - through the additions that are switched on (msk144_extra_search).
! lwide: the second look's search (D). tabs is the window's moment in the period. Back: nok 1 and the message, its
! frequency, its moment in the window, and how it was found.
! (2026-12-17, MSK144_PLAN.md 23o) Around the search. Its candidate places are tried side by side, and WSJT-X's
! frame decoder unpacks what it reads into slice 1 - the slice of the window's lines, whose list of calls the
! window's end merges into the hash tables (msk144_hash.f90): threads at once would write it together. In the pass
! it unpacks into slice 25 (msk_frame_slice), which keeps nothing, as the screen's unpacking always has
! (msk144_extra_screen); the calls of a message that is printed go in with its line (msk144_extra_keep, finding 7).
! And the recent calls - each thread's own list (packjt77), which MSK40's short messages are matched against
! (msk40decodeframe, update_msk40_hasharray) - are left as the pass found them: every unpacking put the calls of
! what it read there, of candidates the pass then refused (the judge, a priori's rules, a message the period had
! told) too, and on threads the list would have depended on the thread a place ran on. Reproduced first, on the
! build before: after a window of a message the period had told - no line - the list held its two calls
! (test/fortran/msk144_extra_unit, section 9).
subroutine msk144_extra_pass(cdat,ntol,fc,ndepth,lwide,tabs,msg,how,nok,fest,tdec)

  use msk144_extra_mod, only : NFFT1
  use msk144_threads_mod, only : msk_frame_slice
  use packjt77, only : recent_calls
  implicit none
  complex, intent(in) :: cdat(NFFT1)
  integer, intent(in) :: ntol,ndepth
  real, intent(in) :: fc,tabs
  logical, intent(in) :: lwide
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok
  real, intent(out) :: fest,tdec
  character(len=13) :: recent(size(recent_calls))

  recent=recent_calls
  msk_frame_slice=25
  call msk144_extra_search(cdat,ntol,fc,ndepth,lwide,tabs,msg,how,nok,fest,tdec)
  msk_frame_slice=1
  recent_calls=recent

  return
end subroutine msk144_extra_pass

! The pass itself, in WSJT-X's own order: the places of the squared-signal search first (three frames around each,
! six ways of adding them, two sync peaks, three sample offsets: msk144_extra_place), then the long averages over the
! window (depth 2: two, depth 3: four), then E.
subroutine msk144_extra_search(cdat,ntol,fc,ndepth,lwide,tabs,msg,how,nok,fest,tdec)

!$ use omp_lib
  use msk144_extra_mod
  implicit none
  complex, intent(in) :: cdat(NFFT1)
  integer, intent(in) :: ntol,ndepth
  real, intent(in) :: fc,tabs
  logical, intent(in) :: lwide
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok
  real, intent(out) :: fest,tdec
  integer, parameter :: iavpatterns(8,4)=reshape((/1,1,1,1,0,0,0,0, 0,0,1,1,1,1,0,0, 1,1,1,1,1,0,0,0,   &
       1,1,1,1,1,1,1,0/),(/8,4/))
  real, parameter :: xmc(4)=(/2.0,4.5,2.5,3.5/)
  complex :: c8(8*NSPM),c(NSPM),ct(NSPM)
  integer :: ncmax,ndet,nstart(2*MXCAND),icand,iav,iavmask(8),npkloc(10),nsync,ipk,is,ic0,npeaks
  integer :: nfirst,nleft,ileft(2*MXCAND),ndet2,nstart2(MXCAND),i,j
  integer, external :: msk144_try_start   ! (2026-12-16) where a frame is tried around a sync peak: msk144_tries.f90
  integer, external :: msk144_place_threads
  real :: ferrs2(MXCAND)
  logical :: lmore
  integer :: nbad,candbad,winbad,npat,navg
  real :: ferrs(2*MXCAND),thr,thr2,xmax,soft(144),eye,candsoft(144),candeye,candhz
  real :: winsoft(144),wineye,winhz,wint,deltaf,tframe,t
  logical :: lsingle
  type(mx_place) :: pl(2*MXCAND)                 !what each place gave
  logical :: done(2*MXCAND)                      !... once it has been tried
  integer :: nthr,nw,iw,iwave(2*MXCAND)

  nok=0
  msg=' '
  how='  '
  fest=fc
  tdec=0.0
  c_win=c_win+1
  tframe=real(NSPM)/12000.0
  ncmax=5; thr=3.0; thr2=12.0                    !WSJT-X's
  if(iand(mx_on,MX_F).ne.0) then
     ncmax=f_cand; thr=f_thr; thr2=f_thr2
  endif
  if(lwide) then
     ncmax=max(ncmax,d_cand); thr=min(thr,d_thr); thr2=min(thr2,d_thr2)
  endif
  winbad=99; wineye=0.0; winhz=fc; wint=tabs

  call msk144_extra_cand(cdat,8*NSPM,ntol,fc,ncmax,thr,thr2,ndet,nstart(1:MXCAND),ferrs(1:MXCAND))
  npeaks=2
! (2026-11-30, the code review's finding 4) the places, one after the other. Where a message is found that the period
! has told already (mx_told), the place is that station's: it is left at once, places within a frame of it are
! passed over - and when the list is through, the places BEHIND it are asked for, once: the list was filled with
! that station's ping (five places 18 ms apart on a strong one), and another station in the window had no place in
! it. With no told message met, the list and its order are what they were.
! (2026-12-17, MSK144_PLAN.md 23l candidate 1, 23o) ... and side by side. A place's work reads only the window and
! what the period has told, and neither changes during the pass: the places are tried in WAVES - this one and the
! next ones the places told so far do not pass over, as many as there are threads (Decode > MSK144 decoding >
! Threads, -j: msk144_place_threads - since 23p more than the searches' own, FT8's Auto for their processors),
! each on one thread (msk144_extra_place) - and what each gave is taken here in the places' order, by the rules
! above: the first find is the pass's, a told station's place is left and the
! places within a frame of it passed over, the best frame kept for E. A place the order does not reach counts for
! nothing: its counts are handed back, and added here when the order reaches it. On one thread a wave is one
! place - the work and the order of before. What it changes in time, and that it changes no line, measured
! 2026-12-17: MSK144_PLAN.md 23o.
  nfirst=ndet
  nleft=0
  lmore=.false.
  s_skipped=.false.
  done=.false.
  nthr=msk144_place_threads(2*MXCAND)
  icand=0
  cand: do
     icand=icand+1
     if(icand.gt.ndet) then
        if(lmore .or. nleft.eq.0) exit cand
        lmore=.true.
        call msk144_extra_cand(cdat,8*NSPM,ntol,fc,MXCAND,thr,thr2,ndet2,nstart2,ferrs2)
        do j=1,ndet2
           if(any(nstart(1:nfirst).eq.nstart2(j))) cycle
           ndet=ndet+1
           nstart(ndet)=nstart2(j); ferrs(ndet)=ferrs2(j)
        enddo
        if(icand.gt.ndet) exit cand
     endif
     do i=1,nleft
        if(abs(nstart(icand)-ileft(i)).lt.NSPM) cycle cand
     enddo
     if(.not.done(icand)) then                   !a wave, from this place on
        nw=0
        wave: do j=icand,ndet
           if(done(j)) cycle
           do i=1,nleft
              if(abs(nstart(j)-ileft(i)).lt.NSPM) cycle wave
           enddo
           nw=nw+1
           iwave(nw)=j
           if(nw.ge.nthr) exit wave
        enddo wave
        if(nw.gt.1) then
           call msk144_extra_ready()
!$omp parallel do num_threads(nw) schedule(static,1) default(shared) private(iw)
           do iw=1,nw
!$            call omp_set_num_threads(1)         !a place's msk144sync on its own thread
              call msk144_extra_place(cdat,nstart(iwave(iw)),ferrs(iwave(iw)),fc,tabs,lwide,pl(iwave(iw)))
           enddo
!$omp end parallel do
        else
           call msk144_extra_place(cdat,nstart(icand),ferrs(icand),fc,tabs,lwide,pl(icand))
        endif
        done(iwave(1:nw))=.true.
     endif
     c_frame=c_frame+pl(icand)%cnt(1); c_ap=c_ap+pl(icand)%cnt(2); c_osd=c_osd+pl(icand)%cnt(3)
     c_hint=c_hint+pl(icand)%cnt(4); c_bad=c_bad+pl(icand)%cnt(5:13)
     c_zmax=max(c_zmax,pl(icand)%zm(1)); c_zmaxpart=max(c_zmaxpart,pl(icand)%zm(2))
     if(pl(icand)%ntold.gt.0) then               !finds the period had told: the pass went on behind them
        c_skip=c_skip+pl(icand)%ntold
        s_skipped=.true.
     endif
     if(pl(icand)%kind.eq.1) then                !a find: the pass's
        msg=pl(icand)%msg; how=pl(icand)%how; fest=pl(icand)%fest; tdec=pl(icand)%tdec
        nok=1
        return
     endif
     if(pl(icand)%kind.eq.2) then                !told already: the place is that station's, left at once
        nleft=nleft+1
        ileft(nleft)=nstart(icand)
        cycle cand
     endif
     if(pl(icand)%nbad.lt.winbad .or. (pl(icand)%nbad.eq.winbad .and. pl(icand)%eye.gt.wineye)) then
        winbad=pl(icand)%nbad; wineye=pl(icand)%eye; winsoft=pl(icand)%soft; winhz=pl(icand)%hz; wint=pl(icand)%t
     endif
  enddo cand

! the long averages: WSJT-X has tried them plainly; with them a priori, the known messages and OSD
  lsingle=iand(mx_on,MX_A+MX_C+MX_B).ne.0
  npat=4
  if(ndepth.eq.1) npat=0
  if(ndepth.eq.2) npat=2
  if(.not.lsingle) npat=0
  c8=cdat(1:8*NSPM)
  avg: do iav=1,npat
     iavmask=iavpatterns(1:8,iav)
     navg=sum(iavmask)
     deltaf=10.0/real(navg)
     call msk144sync(c8,8,ntol,deltaf,iavmask,npeaks,fc,fest,npkloc,nsync,xmax,c)
     if(nsync.eq.0) cycle
     t=xmc(iav)*tframe
     candbad=99; candeye=0.0; candhz=fest
     do ipk=1,npeaks
        do is=1,3
           ic0=msk144_try_start(npkloc(ipk),is)   !CE3TSK 2026-12-16: 3.0.2's tries (msk144_tries.f90)
           ct=cshift(c,ic0-1)
           call msk144_extra_frame(ct,fest,msg,how,nok,soft,nbad,eye)
           if(nok.gt.0) then
              if(.not.mx_told()) then
                 tdec=t
                 return
              endif
              cycle avg                          !told already: this average holds that station
           endif
           if(nbad.lt.candbad .or. (nbad.eq.candbad .and. eye.gt.candeye)) then
              candbad=nbad; candeye=eye; candsoft=soft
           endif
        enddo
     enddo
     if(iand(mx_on,MX_A).ne.0 .and. candbad.le.8) then
        call msk144_extra_ap(candsoft,candbad,msg,how,nok)
        if(nok.gt.0) then
           if(.not.mx_told()) then
              tdec=t
              return
           endif
        endif
     endif
     if(iand(mx_on,MX_B).ne.0 .and. candbad.le.4) then
        call msk144_extra_osd(candsoft,candbad,candeye,msg,nok)
        if(nok.gt.0) then
           how='B '
           if(.not.mx_told()) then
              fest=candhz
              tdec=t
              return
           endif
        endif
     endif
  enddo avg

  if(iand(mx_on,MX_E).ne.0 .and. winbad.le.4) then
     call msk144_extra_sum(winsoft,winbad,wineye,winhz,wint,lwide,msg,nok)
     if(nok.gt.0) then
        how='E '
        if(.not.mx_told()) then
           fest=winhz
           tdec=wint-tabs
           return
        endif
     endif
  endif

  return

contains

! (the code review's finding 4) a find that the period has told already is none: nothing is given back for it, and
! the pass goes on behind it (msk144_extra_skip has the rule)
  logical function mx_told()
    logical, external :: msk144_extra_skip
    mx_told=msk144_extra_skip(msg,lwide)
    if(mx_told) then
       nok=0
       msg=' '
       how='  '
       c_skip=c_skip+1
       s_skipped=.true.
    endif
  end function mx_told

end subroutine msk144_extra_search

! (2026-12-17, MSK144_PLAN.md 23o) One candidate place of a window, as msk144_extra_search tried each in turn until
! then, unchanged: three frames around it, six ways of adding them, two sync peaks, three starts each - WSJT-X's
! decoding and C on every frame, A on each way's best frame, B on the place's best. It reads the window and what the
! period has told and writes nothing the pass or another place reads, so places are tried side by side with it.
! Back in p: a find, a message the period has told, or nothing; the place's best frame for E; and what it added to
! this thread's counts - which are left as they were: the pass adds the shares of the places its order reaches.
subroutine msk144_extra_place(cdat,nst,ferr,fc,tabs,lwide,p)

  use msk144_extra_mod
  implicit none
  complex, intent(in) :: cdat(NFFT1)
  integer, intent(in) :: nst
  real, intent(in) :: ferr,fc,tabs
  logical, intent(in) :: lwide
  type(mx_place), intent(out) :: p
  integer :: s_frame,s_ap,s_osd,s_hint,s_bad(0:8)
  real :: s_zmax,s_zpart

  s_frame=c_frame; s_ap=c_ap; s_osd=c_osd; s_hint=c_hint; s_bad=c_bad; s_zmax=c_zmax; s_zpart=c_zmaxpart
  c_zmax=-huge(1.0); c_zmaxpart=-huge(1.0)
  call mx_work()
  p%cnt(1)=c_frame-s_frame; p%cnt(2)=c_ap-s_ap; p%cnt(3)=c_osd-s_osd; p%cnt(4)=c_hint-s_hint; p%cnt(5:13)=c_bad-s_bad
  p%zm(1)=c_zmax; p%zm(2)=c_zmaxpart
  c_frame=s_frame; c_ap=s_ap; c_osd=s_osd; c_hint=s_hint; c_bad=s_bad; c_zmax=s_zmax; c_zmaxpart=s_zpart

  return

contains

  subroutine mx_work()
    integer, parameter :: navpatterns(3,6)=reshape((/0,1,0, 1,0,0, 0,0,1, 1,1,0, 0,1,1, 1,1,1/),(/3,6/))
    integer, external :: msk144_try_start
    complex :: c3(3*NSPM),c(NSPM),ct(NSPM)
    integer :: ib,ie,iav,navmask(3),npkloc(10),nsync,ipk,is,ic0,nok,nbad,syncbad,candbad,npeaks,ntol0
    real :: fo,fest,xmax,soft(144),eye,syncsoft(144),synceye,candsoft(144),candeye,candhz,t,deltaf

    npeaks=2
    ntol0=8
    deltaf=2.0
    ib=max(1,nst-NSPM)
    ie=ib-1+3*NSPM
    if( ie .gt. 8*NSPM ) then
       ie=8*NSPM
       ib=ie-3*NSPM+1
    endif
    c3=cdat(ib:ie)
    fo=fc+ferr
    fest=fc
    t=(nst+NSPM/2)/12000.0
    candbad=99; candeye=0.0; candsoft=0.0; candhz=fo
    do iav=1,6
       navmask=navpatterns(1:3,iav)
       call msk144sync(c3,3,ntol0,deltaf,navmask,npeaks,fo,fest,npkloc,nsync,xmax,c)
       if(nsync.eq.0) cycle
       syncbad=99; synceye=0.0
       do ipk=1,npeaks
          do is=1,3
             ic0=msk144_try_start(npkloc(ipk),is)   !CE3TSK 2026-12-16: 3.0.2's tries (msk144_tries.f90)
             ct=cshift(c,ic0-1)
             call msk144_extra_frame(ct,fest,p%msg,p%how,nok,soft,nbad,eye)
             if(nok.gt.0) then
                p%kind=2                       !told already: no find - and the place is that station's
                if(.not.mx_told()) then
                   p%kind=1; p%fest=fest; p%tdec=t
                endif
                return
             endif
             if(nbad.lt.syncbad .or. (nbad.eq.syncbad .and. eye.gt.synceye)) then
                syncbad=nbad; synceye=eye; syncsoft=soft
             endif
          enddo
       enddo
       if(iand(mx_on,MX_A).ne.0 .and. syncbad.le.8) then
          call msk144_extra_ap(syncsoft,syncbad,p%msg,p%how,nok)
          if(nok.gt.0) then
             if(.not.mx_told()) then
                p%kind=1; p%fest=fest; p%tdec=t
                return
             endif
          endif
       endif
       if(syncbad.lt.candbad .or. (syncbad.eq.candbad .and. synceye.gt.candeye)) then
          candbad=syncbad; candeye=synceye; candsoft=syncsoft; candhz=fest
       endif
    enddo
    if(iand(mx_on,MX_B).ne.0 .and. candbad.le.4) then
       call msk144_extra_osd(candsoft,candbad,candeye,p%msg,nok)
       if(nok.gt.0) then
          p%how='B '
          if(.not.mx_told()) then
             p%kind=1; p%fest=candhz; p%tdec=t
             return
          endif
       endif
    endif
    p%nbad=candbad; p%eye=candeye; p%soft=candsoft; p%hz=candhz; p%t=tabs+t
  end subroutine mx_work

! a find that the period has told already is none (msk144_extra_skip has the rule): counted, and the place goes on
  logical function mx_told()
    logical, external :: msk144_extra_skip
    mx_told=msk144_extra_skip(p%msg,lwide)
    if(mx_told) then
       p%msg=' '
       p%how='  '
       p%ntold=p%ntold+1
    endif
  end function mx_told

end subroutine msk144_extra_place

! (2026-12-17, MSK144_PLAN.md 23o) Before places are tried side by side: the first calls of WSJT-X's routines that fill
! tables of their own on their first call - msk144decodeframe and msk144sync (each makes its sync word +1 / -1 in
! place: two threads at once would make it twice), osd128_90 (its generator matrix) - made here, on one thread; and
! C's list of which remembered messages are the QSO's own (mx_memhint), which msk144_extra_known makes when it is
! out of date - in the middle of a wave, on several threads at once.
subroutine msk144_extra_ready()

  use msk144_extra_mod
  implicit none
  complex :: c(NSPM),c3(3*NSPM)
  real :: soft(144),llr(128),fest,xmax,dmin,deltaf,fc
  integer*1 :: apmask(128),cw(128),dec77(77)
  integer :: npkloc(10),nsync,nhard,nav(3),ndeep,ntol0,npeaks
  character(len=37) :: m

  if(s_memdirty) call mx_memhint()
  if(mx_warm) return
  mx_warm=.true.
  c=0.0
  call msk144decodeframe(c,soft,m,nsync)        !zeros: eight wrong sync bits, it returns before it unpacks
  c3=0.0
  nav=1
  ntol0=8; deltaf=2.0; npeaks=2; fc=1500.0
  call msk144sync(c3,3,ntol0,deltaf,nav,npeaks,fc,fest,npkloc,nsync,xmax,c)
  llr=0.0
  apmask=0
  ndeep=1
  call osd128_90(llr,apmask,ndeep,dec77,cw,nhard,dmin)

  return
end subroutine msk144_extra_ready

! The window's samples made into what the decoder works on, as mskrtd makes them: scaled to their own level, the
! analytic signal, and the power of each of the eight frames. lsilent: nothing in it.
subroutine msk144_extra_signal(id2,cdat,pmax,pavg,lsilent)

  use msk144_extra_mod, only : NZ,NFFT1,NSPM
  implicit none
  integer*2, intent(in) :: id2(NZ)
  complex, intent(out) :: cdat(NFFT1)
  real, intent(out) :: pmax,pavg
  logical, intent(out) :: lsilent
  real :: d(NFFT1),rms,pow(8)
  real*8 :: pcoeffs(5)
  logical*1 :: bvar
  integer :: i,ib,ie

  lsilent=.true.
  pmax=0.0; pavg=0.0
  d(1:NZ)=id2
  rms=sqrt(sum(d(1:NZ)*d(1:NZ))/NZ)
  if(rms.lt.1.0) return
  lsilent=.false.
  d(1:NZ)=d(1:NZ)/rms
  d(NZ+1:NFFT1)=0.
  pcoeffs=0.d0
  bvar=.true.
  call analytic(d,NZ,NFFT1,cdat,pcoeffs,bvar)
  pmax=-99
  do i=1,8
     ib=(i-1)*NSPM+1
     ie=ib+NSPM-1
     pow(i)=real(dot_product(cdat(ib:ie),cdat(ib:ie)))*rms**2
     pmax=max(pmax,pow(i))
  enddo
  pavg=sum(pow)/8.0

  return
end subroutine msk144_extra_signal

! A line of ours, as mskrtd writes its own - "hhmmss dB T Freq &  message" and a NUL - with the mark behind the
! message, in the column after it, and with JTDX_MSK144_TRACE how it was found behind that.
subroutine msk144_extra_line(nutc,pmax,t,hz,msg,how,lsecond,line)

  use msk144_extra_mod
  implicit none
  integer, intent(in) :: nutc
  real, intent(in) :: pmax,t,hz
  character(len=37), intent(in) :: msg
  character(len=2), intent(in) :: how
  logical, intent(in) :: lsecond
  character(len=*), intent(out) :: line
  character(len=1) :: mark
  character(len=6) :: tag
  real :: ratio
  integer :: nsnr

  nsnr=-8
  if(s_noise.gt.0.0) then
     ratio=pmax/s_noise-1.0
     if(ratio.gt.0.16) nsnr=nint(10.0*log10(ratio))
  else
     nsnr=0
  endif
  if(nsnr.lt.-8) nsnr=-8
  if(nsnr.gt.24) nsnr=24
  mark=' '
  if(how(1:1).eq.'A') mark='*'
  if(how(1:1).eq.'C') mark='^'
  if(lsecond) then
! (2026-11-30, the code review's finding 8) in the second look a line a priori gave carries the cross too, as a known
! message does: | alone is no hint mark to the readers behind the decoder, and such a line - found with foreknowledge
! in the wider of the two searches, the kind both phantom lines of the recorded FT4 hour were of - went to PSK
! Reporter with its grid and to the UDP clients as a decode like any other.
     mark='|'
     if(how(1:1).eq.'C' .or. how(1:1).eq.'A') mark='#'
  endif
  tag=' '
  if(mx_trace.ge.1) then
     tag=' '//how
     if(lsecond) tag=' D'//how
  endif
  line=' '
  line(1:1)=char(0)
  if(len(line).lt.72) return
  write(line,1021) nutc,nsnr,t,nint(hz),' &  ',msg,mark,trim(tag),char(0)
1021 format(i6.6,i4,f5.1,i5,a4,a37,a1,a,a1)

  return
end subroutine msk144_extra_line

! After mskrtd, between the two hash steps (msk144_window.f90). line: what WSJT-X's decoder wrote for the window - a
! NUL in its first place when nothing. With a line of its own this notes the message; without one, and with an
! addition switched on, the window goes through msk144_extra_pass and the line is ours.
subroutine msk144_extra_window(id2,nutc,tsec,ntol,nrxfreq,ndepth,mycall,hiscall,line)

  use msk144_extra_mod
  implicit none
  integer*2, intent(in) :: id2(NZ)
  integer, intent(in) :: nutc,ntol,nrxfreq,ndepth
  real, intent(in) :: tsec
  character(len=12), intent(in) :: mycall,hiscall
  character(len=*), intent(inout) :: line
  complex, save :: cdat(NFFT1)
  character(len=37) :: msg
  character(len=2) :: how
  real :: pmax,pavg,fest,tdec,hz
  integer :: nok,ios
  logical :: lsilent,lok
  integer, external :: msk144_extra_keeps

  if(mx_on.eq.0) return
  call msk144_extra_calls(mycall,hiscall)
  call msk144_extra_period(nutc,tsec)
  if(line(1:1).ne.char(0)) then                  !WSJT-X's line: i6.6,i4,f5.1,i5,a4,a37
     if(len(line).ge.61) then
        read(line(16:20),*,iostat=ios) hz
        if(ios.ne.0) hz=real(nrxfreq)
        msg=line(25:61)
        call msk144_extra_note(msg,hz,1)
     endif
     return
  endif

  call msk144_extra_signal(id2,cdat,pmax,pavg,lsilent)
  if(lsilent) return
  call msk144_extra_pass(cdat,ntol,real(nrxfreq),ndepth,.false.,tsec,msg,how,nok,fest,tdec)
  if(nok.gt.0) then
! What the pass gives back is no message the period has told (msk144_extra_skip: once a period - WSJT-X's own rule
! is "once, unless stronger"). With F off the places are those WSJT-X had; with F on a find may be a new one.
! (2026-11-30, finding 4) ... unless the pass went on behind a station the period had told: WSJT-X's decoder ended
! its look at that station, and what lies behind it is read here for the first time - by WSJT-X's own decoding too.
     if(how.eq.'F ' .and. iand(mx_on,MX_F).eq.0 .and. .not.s_skipped) then
        c_odd=c_odd+1                            !never, while this file's search is WSJT-X's (msk144_extra_cand)
        return
     endif
     if(how.eq.'F ') then                        !read at one of the two more places: through the screen as the rest
        call msk144_extra_screen_text(msg,lok)
        if(.not.lok) return
     endif
     call msk144_extra_line(nutc,pmax,tsec+tdec,fest,msg,how,.false.,line)
     call msk144_extra_note(msg,fest,msk144_extra_keeps(how))
     call msk144_extra_keep(msg)                 !its calls, for the hash tables: a line was made of it (finding 7)
     return
  endif

! nothing: the noise level, as mskrtd keeps its own - slow to rise, quick to fall
  if(s_noise.lt.0.0) then
     s_noise=pavg
  else if(pavg.gt.s_noise) then
     s_noise=0.9*s_noise+0.1*pavg
  else if(pavg.lt.s_noise) then
     s_noise=pavg
  endif

  return
end subroutine msk144_extra_window

! D, the second look: until 2026-12-16 a period that was over, searched once more while we transmitted (msk144_second);
! since then each of D's windows in the period itself - msk144_second_window, at the end of this file (MSK144_PLAN.md 23m).

! JTDX_MSK144_TRACE=2: what the additions did, for the measurements (the file mode prints it after the last file)
subroutine msk144_extra_counts()

  use msk144_extra_mod
  implicit none

  if(mx_trace.lt.2) return
  write(*,1000) c_win,c_frame,c_ap,c_hint,c_osd,c_sum,c_odd,c_zmax,c_zmaxpart,c_bad,c_skip
1000 format('<Msk144Extra> windows',i8,' frames',i9,' ap',i9,' known',i10,' osd',i7,' sums',i7,' odd',i5,   &
          ' zmax',f7.2,' zpart',f7.2,' badsync 0-8:',9i8,' told',i7)
  call flush(6)

  return
end subroutine msk144_extra_counts

! CE3TSK 2026-12-16 (MSK144_PLAN.md 23m; the operator: "As D is contributing a lot together with B, please create a new
! B+D option in the same period", then "D becomes in-period", "like the period's lines", "keep '|'"): D in the period
! itself. One of D's windows - a quarter of a window after the first look's window j, searched as D searches (more
! candidates, a lower threshold) - decoded after the first look's window j+1: it lies inside the first look's windows
! j and j+1, so what the first look reads in it is told by then, and D looks behind those stations as it did after the
! period. Measured on the decision set (runs/decision_dlive2_20261216): with B the same messages as D after the period
! in every one of 4,507 files, in the same time. Decoded at once instead (D's window as soon as its audio is complete)
! it read a station before the first look had told it, ended its window there and lost the one behind it, and WSJT-X's
! repeat rule printed that station again - 1,477 lines twice (runs/decision_dlive_20261216).
!   id2          D's window, NZ samples
!   tsec         its start in the period, s - EARLIER than the first look's last window: no new period for that
!                (msk144_extra_period takes a moment before the last for one); only a new period time begins one
!   line         its line, as mskrtd's and msk144_extra_window's: a NUL in its first place when there is none
! The line carries D's mark ('|', the cross where A or C found it) and counts as a line of the period.
! test/fortran/msk144_extra_unit.f90, test/decode/msk144extra.sh, test/decode/msk144program.sh
subroutine msk144_second_window(id2,nutc,tsec,ntol,nrxfreq,ndepth,mycall,hiscall,line)
  use msk144_extra_mod
  implicit none
  integer*2, intent(in) :: id2(NZ)
  integer, intent(in) :: nutc,ntol,nrxfreq,ndepth
  real, intent(in) :: tsec
  character(len=*), intent(in) :: mycall,hiscall
  character(len=*), intent(inout) :: line
  complex, save :: cdat(NFFT1)
  character(len=12) :: mycall12,hiscall12
  character(len=37) :: msg
  character(len=2) :: how
  real :: pmax,pavg,fest,tdec
  integer :: nok
  logical :: lsilent,lok
  integer, external :: msk144_extra_keeps

  line=' '
  line(1:1)=char(0)
  if(iand(mx_on,MX_D).eq.0) return
  mycall12=mycall
  hiscall12=hiscall
  call msk144_hash_begin(mycall12,hiscall12)
  call msk144_extra_calls(mycall12,hiscall12)
  if(nutc.ne.s_utc) call msk144_extra_period(nutc,tsec)
  call msk144_extra_signal(id2,cdat,pmax,pavg,lsilent)
  if(.not.lsilent) then
     call msk144_extra_pass(cdat,ntol,real(nrxfreq),ndepth,.true.,tsec,msg,how,nok,fest,tdec)
     if(nok.gt.0 .and. how.eq.'F ') then         !WSJT-X's own decoding, in a window that is not WSJT-X's
        call msk144_extra_screen_text(msg,lok)
        if(.not.lok) nok=0
     endif
     if(nok.gt.0) then
        if(n_told.lt.MXTOLD) then
           n_told=n_told+1
           s_told(n_told)=msg
        endif
        call msk144_extra_line(nutc,pmax,tsec+tdec,fest,msg,how,.true.,line)
        call msk144_extra_note(msg,fest,msk144_extra_keeps(how))
        call msk144_extra_keep(msg)                 !its calls, for the hash tables (finding 7)
     endif
  endif
  call msk144_hash_commit()

  return
end subroutine msk144_second_window
