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
!                         one period on one frequency, added: a station sends the same frame all through its period
!   D  second look        the period searched once more when it is over - windows a quarter of a window off the
!                         first ones, more candidates, a lower threshold - knowing what the period gave
!                         (msk144_second, called while we transmit)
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
! One caller at a time, the windows in their order - as mskrtd (msk144_window.f90, msk144decoder.h).

module msk144_extra_mod

  implicit none

  integer, parameter :: MX_F=1, MX_A=2, MX_C=4, MX_B=8, MX_D=16, MX_E=32
  integer, parameter :: NSPM=864, NZ=7168, NFFT1=8192
  integer, parameter :: MXCAND=12                !room for candidates of one window
  integer, parameter :: MXHINT=80                !the QSO's messages
  integer, parameter :: MXMEM=24                 !messages remembered
  integer, parameter :: MXPING=12                !frames kept of one period
  integer, parameter :: MXPRT=60                 !messages printed in one period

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

! ---- of the period being received
  integer :: nprt=0
  character(len=37) :: prtmsg(MXPRT)=''
  integer :: nping=0
  real :: pingsoft(144,MXPING)=0.0
  real :: pinghz(MXPING)=0.0, pingt(MXPING)=0.0, pingeye(MXPING)=0.0
  integer :: pingbad(MXPING)=0

! ---- counts (JTDX_MSK144_TRACE=2)
  integer :: c_win=0, c_frame=0, c_ap=0, c_osd=0, c_sum=0, c_hint=0, c_bad(0:8)=0
  integer :: c_odd=0                             !with F off: a message WSJT-X's own decoding gave HERE and not there
  real :: c_zmax=0.0, c_zmaxpart=0.0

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
  call unpack77(c77,1,msg,unpk77_success,1)     !as msk144decodeframe reads a frame: slice 1 (msk144_hash.f90)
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
  call msk144decodeframe(ct,softbits,msg,nsucc)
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
subroutine msk144_extra_known(softbits,nbad,hz,msg,how,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144),hz
  integer, intent(in) :: nbad
  character(len=37), intent(out) :: msg
  character(len=2), intent(out) :: how
  integer, intent(out) :: nok
  integer, parameter :: spans(3)=(/96,64,48/)
  real :: llr0(128),z,zbest,znext,zpbest,zpnext,p(128),se,cp(0:256),ce(0:256)
  integer :: i,k,ibest,ipbest,j,i0

  nok=0
  how='  '
  msg=' '
  if(nbad.gt.hint_sync .or. nhint+nmem.lt.1) return
  llr0(1:48)=softbits(9:9+47)
  llr0(49:128)=softbits(65:65+80-1)
  zbest=-99.0; znext=-99.0; ibest=0              !the whole frame
  zpbest=-99.0; zpnext=-99.0; ipbest=0           !a piece
  ce(0)=0.0                                      !the soft bits' energy, summed up twice round the ring
  do i=1,256
     ce(i)=ce(i-1)+llr0(mod(i-1,128)+1)**2
  enddo
  se=ce(128)
  if(se.le.0.0) return
  do j=1,nhint+nmem
     if(j.le.nhint) then
        p=llr0*hintcw(:,j)
     else
        if(abs(memhz(j-nhint)-hz).gt.hint_hz) cycle
        p=llr0*memcw(:,j-nhint)
     endif
     c_hint=c_hint+1
     cp(0)=0.0
     do i=1,256
        cp(i)=cp(i-1)+p(mod(i-1,128)+1)
     enddo
     z=cp(128)/sqrt(se)
     if(z.gt.zbest) then
        znext=zbest
        zbest=z; ibest=j
     else if(z.gt.znext) then
        znext=z
     endif
     z=-99.0
     do k=1,3
        do i0=0,120,8
           if(ce(i0+spans(k))-ce(i0).gt.0.0) z=max(z,(cp(i0+spans(k))-cp(i0))/sqrt(ce(i0+spans(k))-ce(i0)))
        enddo
     enddo
     if(z.gt.zpbest) then
        zpnext=zpbest
        zpbest=z; ipbest=j
     else if(z.gt.zpnext) then
        zpnext=z
     endif
  enddo
  c_zmax=max(c_zmax,zbest)
  c_zmaxpart=max(c_zmaxpart,zpbest)
  j=0
  if(ibest.gt.0 .and. zbest.ge.hint_z .and. zbest-znext.ge.hint_gap) then
     j=ibest
     how='C '
  else if(ipbest.gt.0 .and. zpbest.ge.hint_zpart .and. zpbest-zpnext.ge.hint_gap) then
     j=ipbest
     how='Cp'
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
subroutine msk144_extra_sum(softbits,nbad,eye,hz,t,msg,nok)

  use msk144_extra_mod
  implicit none
  real, intent(in) :: softbits(144),eye,hz,t
  integer, intent(in) :: nbad
  character(len=37), intent(out) :: msg
  integer, intent(out) :: nok
  real :: s(144),sall(144),llr(128)
  integer*1 :: apmask(128),cw(128),dec77(77)
  integer :: j,n,k,nhard,niter,ntry
  logical :: lok

  nok=0
  msg=' '
  if(nbad.gt.sum_sync) return
  sall=softbits
  n=1
  ntry=0
  do j=1,nping+1
     if(j.le.nping) then
        if(abs(pinghz(j)-hz).gt.sum_hz .or. abs(pingt(j)-t).lt.sum_dt) cycle
        s=(softbits+pingsoft(:,j))/sqrt(2.0)
        sall=sall+pingsoft(:,j)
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

  k=0
  do j=1,nping                                   !the same moment on the same frequency: the better one stays
     if(abs(pinghz(j)-hz).le.sum_hz .and. abs(pingt(j)-t).lt.sum_dt) then
        if(nbad.gt.pingbad(j) .or. (nbad.eq.pingbad(j) .and. eye.le.pingeye(j))) return
        k=j
        exit
     endif
  enddo
  if(k.eq.0) then
     if(nping.lt.MXPING) then
        nping=nping+1
        k=nping
     else                                        !no room: the worst gives its place, if it is worse
        k=1
        do j=2,MXPING
           if(pingbad(j).gt.pingbad(k) .or. (pingbad(j).eq.pingbad(k) .and. pingeye(j).lt.pingeye(k))) k=j
        enddo
        if(nbad.gt.pingbad(k) .or. (nbad.eq.pingbad(k) .and. eye.le.pingeye(k))) return
     endif
  endif
  pingsoft(:,k)=softbits; pinghz(k)=hz; pingt(k)=t; pingbad(k)=nbad; pingeye(k)=eye

  return
end subroutine msk144_extra_sum

! One window - its analytic signal, eight frames - through the additions that are switched on. WSJT-X's own order:
! the places of the squared-signal search first (three frames around each, six ways of adding them, two sync peaks,
! three sample offsets), then the long averages over the window (depth 2: two, depth 3: four). lwide: the second
! look's search (D). tabs is the window's moment in the period. Back: nok 1 and the message, its frequency, its
! moment in the window, and how it was found.
subroutine msk144_extra_pass(cdat,ntol,fc,ndepth,lwide,tabs,msg,how,nok,fest,tdec)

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
  integer, parameter :: navpatterns(3,6)=reshape((/0,1,0, 1,0,0, 0,0,1, 1,1,0, 0,1,1, 1,1,1/),(/3,6/))
  integer, parameter :: iavpatterns(8,4)=reshape((/1,1,1,1,0,0,0,0, 0,0,1,1,1,1,0,0, 1,1,1,1,1,0,0,0,   &
       1,1,1,1,1,1,1,0/),(/8,4/))
  real, parameter :: xmc(4)=(/2.0,4.5,2.5,3.5/)
  complex :: c3(3*NSPM),c8(8*NSPM),c(NSPM),ct(NSPM)
  integer :: ncmax,ndet,nstart(MXCAND),icand,ib,ie,iav,navmask(3),iavmask(8),npkloc(10),nsync,ipk,is,ic0,npeaks
  integer :: nbad,candbad,winbad,syncbad,npat,navg,ntol0
  real :: ferrs(MXCAND),thr,thr2,fo,xmax,soft(144),eye,candsoft(144),candeye,candhz,candt,syncsoft(144),synceye
  real :: winsoft(144),wineye,winhz,wint,deltaf,tframe,t
  logical :: lsingle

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

  call msk144_extra_cand(cdat,8*NSPM,ntol,fc,ncmax,thr,thr2,ndet,nstart,ferrs)
  npeaks=2
  ntol0=8
  deltaf=2.0
  do icand=1,ndet
     ib=max(1,nstart(icand)-NSPM)
     ie=ib-1+3*NSPM
     if( ie .gt. 8*NSPM ) then
        ie=8*NSPM
        ib=ie-3*NSPM+1
     endif
     c3=cdat(ib:ie)
     fo=fc+ferrs(icand)
     t=(nstart(icand)+NSPM/2)/12000.0
     candbad=99; candeye=0.0; candhz=fo; candt=tabs+t
     do iav=1,6
        navmask=navpatterns(1:3,iav)
        call msk144sync(c3,3,ntol0,deltaf,navmask,npeaks,fo,fest,npkloc,nsync,xmax,c)
        if(nsync.eq.0) cycle
        syncbad=99; synceye=0.0
        do ipk=1,npeaks
           do is=1,3
              ic0=npkloc(ipk)
              if(is.eq.2) ic0=max(1,ic0-1)
              if(is.eq.3) ic0=min(NSPM,ic0+1)
              ct=cshift(c,ic0-1)
              call msk144_extra_frame(ct,fest,msg,how,nok,soft,nbad,eye)
              if(nok.gt.0) then
                 tdec=t
                 return
              endif
              if(nbad.lt.syncbad .or. (nbad.eq.syncbad .and. eye.gt.synceye)) then
                 syncbad=nbad; synceye=eye; syncsoft=soft
              endif
           enddo
        enddo
        if(iand(mx_on,MX_A).ne.0 .and. syncbad.le.8) then
           call msk144_extra_ap(syncsoft,syncbad,msg,how,nok)
           if(nok.gt.0) then
              tdec=t
              return
           endif
        endif
        if(syncbad.lt.candbad .or. (syncbad.eq.candbad .and. synceye.gt.candeye)) then
           candbad=syncbad; candeye=synceye; candsoft=syncsoft; candhz=fest
        endif
     enddo
     if(iand(mx_on,MX_B).ne.0 .and. candbad.le.4) then
        call msk144_extra_osd(candsoft,candbad,candeye,msg,nok)
        if(nok.gt.0) then
           how='B '
           fest=candhz
           tdec=t
           return
        endif
     endif
     if(candbad.lt.winbad .or. (candbad.eq.winbad .and. candeye.gt.wineye)) then
        winbad=candbad; wineye=candeye; winsoft=candsoft; winhz=candhz; wint=candt
     endif
  enddo

! the long averages: WSJT-X has tried them plainly; with them a priori, the known messages and OSD
  lsingle=iand(mx_on,MX_A+MX_C+MX_B).ne.0
  npat=4
  if(ndepth.eq.1) npat=0
  if(ndepth.eq.2) npat=2
  if(.not.lsingle) npat=0
  c8=cdat(1:8*NSPM)
  do iav=1,npat
     iavmask=iavpatterns(1:8,iav)
     navg=sum(iavmask)
     deltaf=10.0/real(navg)
     call msk144sync(c8,8,ntol,deltaf,iavmask,npeaks,fc,fest,npkloc,nsync,xmax,c)
     if(nsync.eq.0) cycle
     t=xmc(iav)*tframe
     candbad=99; candeye=0.0; candhz=fest
     do ipk=1,npeaks
        do is=1,3
           ic0=npkloc(ipk)
           if(is.eq.2) ic0=max(1,ic0-1)
           if(is.eq.3) ic0=min(NSPM,ic0+1)
           ct=cshift(c,ic0-1)
           call msk144_extra_frame(ct,fest,msg,how,nok,soft,nbad,eye)
           if(nok.gt.0) then
              tdec=t
              return
           endif
           if(nbad.lt.candbad .or. (nbad.eq.candbad .and. eye.gt.candeye)) then
              candbad=nbad; candeye=eye; candsoft=soft
           endif
        enddo
     enddo
     if(iand(mx_on,MX_A).ne.0 .and. candbad.le.8) then
        call msk144_extra_ap(candsoft,candbad,msg,how,nok)
        if(nok.gt.0) then
           tdec=t
           return
        endif
     endif
     if(iand(mx_on,MX_B).ne.0 .and. candbad.le.4) then
        call msk144_extra_osd(candsoft,candbad,candeye,msg,nok)
        if(nok.gt.0) then
           how='B '
           fest=candhz
           tdec=t
           return
        endif
     endif
  enddo

  if(iand(mx_on,MX_E).ne.0 .and. winbad.le.4) then
     call msk144_extra_sum(winsoft,winbad,wineye,winhz,wint,msg,nok)
     if(nok.gt.0) then
        how='E '
        fest=winhz
        tdec=wint-tabs
        return
     endif
  endif

  return
end subroutine msk144_extra_pass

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
     mark='|'
     if(how(1:1).eq.'C') mark='#'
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
  logical, external :: msk144_extra_printed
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
! WSJT-X's own decoding found it: with F off these are the candidates WSJT-X had, and the message is one it read
! and did not print again (its rule: once a period, unless stronger). With F on it may be a new one.
     if(msk144_extra_printed(msg)) return
     if(how.eq.'F ' .and. iand(mx_on,MX_F).eq.0) then
        c_odd=c_odd+1                            !never, while this file's search is WSJT-X's (msk144_extra_cand)
        return
     endif
     if(how.eq.'F ') then                        !read at one of the two more places: through the screen as the rest
        call msk144_extra_screen_text(msg,lok)
        if(.not.lok) return
     endif
     call msk144_extra_line(nutc,pmax,tsec+tdec,fest,msg,how,.false.,line)
     call msk144_extra_note(msg,fest,msk144_extra_keeps(how))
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

! D, the second look: a period that is over, searched once more - while we transmit, when the decoder has nothing
! else to do. The windows lie a quarter of a window off those of the first look, the search is the wide one, and
! the additions that are switched on work as in the first look. Only what the period has not given yet is told,
! each message once. (For the tests alone, JTDX_TEST_MSK144_SECOND_AGAIN=1: it tells once more what the period has
! told - so that a strong signal, which the first look has read, gives a line of the second look, and the way of
! such a line through the running program can be seen without a ping that the first look happens to miss.)
!   id2(npts)        the period's samples
!   nwatch, nwatch0  the look goes on while nwatch stands at nwatch0: another thread counts nwatch on when audio
!                    arrives again, and the look ends at its next window (the file mode hands over 0 and 0)
!   tlate            how late in its period the audio began, s: added to every moment
!   lines            room for nmax lines of 80 characters, each ended by a NUL as mskrtd's
!   nlines           how many were written
subroutine msk144_second(id2,npts,nutc,ntol,nrxfreq,ndepth,mycall,hiscall,nwatch,nwatch0,tlate,nmax,lines,nlines)

  use msk144_extra_mod
  implicit none
  integer, intent(in) :: npts,nutc,ntol,nrxfreq,ndepth,nmax,nwatch0
  integer*2, intent(in) :: id2(npts)
  character(len=*), intent(in) :: mycall,hiscall
  integer, volatile :: nwatch              !read only; another thread counts it on
  real, intent(in) :: tlate
  character(len=80), intent(out) :: lines(nmax)
  integer, intent(out) :: nlines
  complex, save :: cdat(NFFT1)
  character(len=12) :: mycall12,hiscall12
  character(len=37) :: msg
  character(len=2) :: how
  real :: pmax,pavg,fest,tdec,tsec
  integer :: k,nok,i,ntold
  character(len=37) :: told(20)
  logical :: lsilent,lok,lseen
  logical, external :: msk144_extra_printed
  integer, external :: msk144_extra_keeps

  nlines=0
  ntold=0
  if(iand(mx_on,MX_D).eq.0 .or. nmax.lt.1) return
  if(nutc.ne.s_utc) return                       !what that period gave is not known here any more
  mycall12=mycall
  hiscall12=hiscall
  call msk144_hash_begin(mycall12,hiscall12)
  call msk144_extra_calls(mycall12,hiscall12)
  do k=1+NZ/4,npts-NZ+1,NZ/2
     if(nwatch.ne.nwatch0) exit
     if(nlines.ge.nmax) exit
     tsec=k/12000.0+tlate
     call msk144_extra_signal(id2(k:k+NZ-1),cdat,pmax,pavg,lsilent)
     if(lsilent) cycle
     call msk144_extra_pass(cdat,ntol,real(nrxfreq),ndepth,.true.,tsec,msg,how,nok,fest,tdec)
     if(nok.eq.0) cycle
     if(msk144_extra_printed(msg)) then
        if(t_again.eq.0) cycle
        lseen=.false.                            !the tests' switch: once more, but once
        do i=1,ntold
           if(told(i).eq.msg) lseen=.true.
        enddo
        if(lseen) cycle
     endif
     if(how.eq.'F ') then                        !WSJT-X's own decoding, in a window that is not WSJT-X's
        call msk144_extra_screen_text(msg,lok)
        if(.not.lok) cycle
     endif
     if(ntold.lt.20) then
        ntold=ntold+1
        told(ntold)=msg
     endif
     nlines=nlines+1
     call msk144_extra_line(nutc,pmax,tsec+tdec,fest,msg,how,.true.,lines(nlines))
     call msk144_extra_note(msg,fest,msk144_extra_keeps(how))
  enddo
  call msk144_hash_commit()

  return
end subroutine msk144_second

! JTDX_MSK144_TRACE=2: what the additions did, for the measurements (the file mode prints it after the last file)
subroutine msk144_extra_counts()

  use msk144_extra_mod
  implicit none

  if(mx_trace.lt.2) return
  write(*,1000) c_win,c_frame,c_ap,c_hint,c_osd,c_sum,c_odd,c_zmax,c_zmaxpart,c_bad
1000 format('<Msk144Extra> windows',i8,' frames',i9,' ap',i9,' known',i10,' osd',i7,' sums',i7,' odd',i5,   &
          ' zmax',f7.2,' zpart',f7.2,' badsync 0-8:',9i8)
  call flush(6)

  return
end subroutine msk144_extra_counts
