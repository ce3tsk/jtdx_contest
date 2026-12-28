! CE3TSK 2026-12-03 (Q65_PLAN.md step 3, addition B; the review of 818104d, R2, TODO.md 3.-343): the list of a
! period's other signals, kept for the loop that walks it - and (2026-12-04) the ladder's stage with it.
!
! WSJT-X's ladder decodes a period at the Rx frequency and then walks a list of the period's other signals - the
! list its search for the sync symbols (q65_ccf_22) left in the module, with their count. With addition B the
! ladder's own first step is called at each of those signals, and that step makes the same search again: it
! writes the list and the count ANEW, while the loop over them is running. As long as the search gives the same
! list again nothing is seen of it. It does not always: with addition M1 the spectra are scaled by the level at the
! signal's own frequency, and with a Max Drift other than nought the search's range hangs on the frequency asked -
! the loop then took a signal twice, passed others by, or went to an entry that held nothing (0 Hz).
!
! So the list is kept before the step is called and put back after it: the loop walks the list it began with.
! CE3TSK 2026-12-25 (TODO.md 3.-420): and with B the DRIFT the search had found before the step stands again behind
! it. At first it was left as the step left it - "that signal's" - but the step looks F Tol wide and its drift is
! the strongest signal's in that reach; the fine search behind it is to be the one made without B (q65_cand_again
! below), and that one has the drift the walk had.
!
! CE3TSK 2026-12-04 (the review of a3a1a69, TODO.md 3.-351): THE STAGE. Where the Rx frequency read nothing and
! averaging is at work, the ladder has been through the averages before it walks the list, and its stage number says
! so. The step B calls took that number: at first it read the AVERAGED spectra at each other signal - stations that
! had stopped were printed again (decision 18) - and then, mended the wrong way, B's place was passed by at that
! stage, which is nearly every period with averaging on. What decision 18 asked is here: the step is made for the
! SINGLE PERIOD, stage nought, whatever stage the ladder is in - and the ladder's stage stands again behind it. It
! has to: the ladder asks it at the loop's end, and at nought it would go back to the averages for ever.
! (WSJT-X's own test path, with no addition B, is left as it is.)
!
! WSJT-X's q65_decode.f90 calls this in two lines, around its test region's call of the first step
! (test/q65_verbatim holds the lines). Without B the region is not entered and nothing is kept.
subroutine q65_others(what,stage)

  use q65
  use q65_additions, only: q65_addition,Q65_ADD_B,Q65_MAXLIST
  implicit none
  integer, intent(in) :: what           !1: the list and the stage as they stand are kept; 2: they are put back
  integer, intent(inout) :: stage       !the ladder's stage; behind what=1 nought with B on - the single period
  real, save :: kept(Q65_MAXLIST,3)=0.
  integer, save :: nkept=-1             !(nothing kept)
  integer, save :: stage_kept=0
  real, save :: drift_kept=0.
  ! (2026-12-28, TODO.md 3.-438) what the program draws: this period's sync curve and the DT are the Rx frequency's, and
  ! the step at another signal writes its own over them - its DT, and with M1 a curve of spectra rescaled for that signal
  real, save :: dt_kept=0.
  real, allocatable, save :: ccf2_kept(:)

  if(what.eq.1) then
     kept=candidates
     nkept=ncand
     stage_kept=stage
     drift_kept=drift
     if(q65_addition(Q65_ADD_B) .and. associated(ccf2)) then
        dt_kept=curve_dt
        ccf2_kept=ccf2
     endif
     if(q65_addition(Q65_ADD_B)) stage=0
  else if(what.eq.2 .and. nkept.ge.0) then
     candidates=kept
     ncand=nkept
     nkept=-1
     stage=stage_kept
     if(q65_addition(Q65_ADD_B)) drift=drift_kept
     if(q65_addition(Q65_ADD_B) .and. allocated(ccf2_kept)) then
        curve_dt=dt_kept
        if(size(ccf2).eq.size(ccf2_kept)) ccf2=ccf2_kept
     endif
  endif

  return
end subroutine q65_others

! CE3TSK 2026-12-23 (Q65_PLAN.md 8k, decision 40; TODO.md 3.-413): THE SIGNAL ITSELF, where B's step read nothing.
!
! WSJT-X's loop over the period's other signals takes each signal's strength, time and frequency from the list
! (snr1, xdt, f0) and gives them to the fine search. With addition B the ladder's first step is called at the
! signal before that - and the step is handed those three as its own in-and-out arguments: it searches the sync
! symbols again within the tolerance and leaves ITS place in them. Where it reads the signal, that place is the
! decode's. Where it reads nothing, the fine search behind it went on from the step's place and not from the
! list's - and a signal that WSJT-X's decoder reads was not read with B, nor with A, which asks for B: eight of
! 540 real periods of an aurora with noise added, one of them reproduced (the row in test/decode/q65add2.sh).
! On a signal spread over many tones the two places differ by more than the fine search steps.
!
! So, behind the step and behind the list put back (q65_others, what=2): when the step read nothing, the three
! are the list's again, as WSJT-X's loop had set them - with B the fine search is then the one WSJT-X makes
! without it. (2026-12-25: with B the step reads nothing HERE any more - q65_cand_again keeps what it read - so
! the three are put back at every signal; and the drift is, in q65_others.) WSJT-X's own test path, with no
! addition B, is left as it is.
!
! WSJT-X's q65_decode.f90 calls this in one line (test/q65_verbatim holds it).
subroutine q65_cand_back(icand,idec,snr1,xdt,f0)

  use q65
  use q65_additions, only: q65_addition,Q65_ADD_B
  implicit none
  integer, intent(in) :: icand          !the list's entry the loop is at
  integer, intent(in) :: idec           !what the step read there: negative, nothing
  real, intent(inout) :: snr1,xdt,f0    !the signal as the step left it; back: as the list has it

  if(.not.q65_addition(Q65_ADD_B)) return
  if(idec.ge.0) return                  !the step read the signal: its place is the decode's
  if(icand.lt.1 .or. icand.gt.ncand) return
  snr1=candidates(icand,1)
  xdt= candidates(icand,2)
  f0=  candidates(icand,3)

  return
end subroutine q65_cand_back

! CE3TSK 2026-12-24 and 2026-12-25 (TODO.md 3.-417, 3.-419, 3.-420; Q65_PLAN.md 8n): WHAT B'S STEP READS IS KEPT, AND
! WSJT-X'S WALK OVER THE PERIOD'S OTHER SIGNALS IS MADE AS WITHOUT B.
!
! The step B calls at a further signal looks for the sync symbols within F Tol of that signal - it is WSJT-X's
! first step, made for the Rx frequency. Whatever it reads within that reach it hands back, and WSJT-X's loop took
! any decode of the step for the decode of the signal it was at: the signal's own fine search was not made, and the
! decode went into the loop's list of decoded frequencies, where every later signal within its 65 tones is passed
! by. Found on Greg SP3RNZ's recordings of a 6 m EME pile-up (three callers in a period at F Tol 1000: one read with
! B, three without). Two forms of a rule that JUDGED whose decode it was each lost lines the decoder prints without
! B: the first (78867bb) threw another signal's decode away; the second, never committed, kept that one, but took
! a decode for the signal's own when the signal lay within the decode's 65 tones, and let a kept decode pass later
! signals by (the reviews: TODO.md 3.-419 and 3.-420).
!
! So nothing is judged any more. With B:
!   - A decode of the step NEVER ends the walk at a signal. Behind the step the signal's strength, time and
!     frequency are the list's again (q65_cand_back), the drift is the one the walk had (q65_others), and WSJT-X's
!     fine search is made as without B: the same signals passed by, the same searches, the same lines from them,
!     in the same order.
!   - What the step read is KEPT, when it is a message (it unpacks - WSJT-X's own test where it prints) that has no
!     line yet and is not kept already. "Has a line" goes by the message's 77 BITS, which q65_cand_said notes at
!     every line WSJT-X prints, and by its text as WSJT-X compares it: a transmission read a second time is known
!     although a hashed call in it has become known meanwhile and its text is another.
!   - Behind the walk's LAST search - no later signal of the list is left that the loop would not pass by, asked
!     with the loop's own test - q65_cand_kept hands the kept decodes back one after the other, in the order they
!     were read, and WSJT-X's own lines at its label 200 print them, or drop one whose text is printed. One the
!     search has read meanwhile is not handed back: its line is there, WSJT-X's own. Behind the last of them the
!     signal's own values stand again.
!   - A line printed this way is taken out of the loop's list of decoded frequencies again (Q65_NO_PLACE): a second
!     walk of the same decode (averaging) passes by what it passes by without B. For the contest's list of places
!     to look at again (WSJT-X's label 900) the line's own place is taken out of that list (q65_cand_places) and
!     no other: the signals within its 65 tones are looked at again as without B, the one just printed is not.
! So within a walk B prints every line the decoder prints without it - its message, time, frequency and mark; the
! REPORT is computed from the spectra as B's last step left them, and can differ where M1 or the averages had
! made them others - and behind them what its step read beside them. NOT promised: a line of B's is a line like
! any other - within F Tol of the Rx frequency it clears the averages (Auto Clear Avg), and it is in the history,
! the list of stations heard and the table of hashed calls: a later stage of the decode and later periods differ.
! WSJT-X's own test path, with no addition B, is left as it is.
!
! WSJT-X's q65_decode.f90 calls these in one line each - q65_cand_again behind the step, q65_cand_kept in front of
! its label 800, q65_cand_said where it prints (two places), q65_cand_places behind its list of places to look at
! again (test/q65_verbatim holds the lines).
module q65_step_kept
  use q65_additions, only: Q65_MAXLIST
  implicit none
  private :: Q65_MAXLIST
  integer, parameter :: MAXHELD=Q65_MAXLIST   !q65's candidates (WSJT-X's 20, and N's behind them): a walk keeps one decode at a signal at most
  integer, parameter :: MAXSAID=100        !WSJT-X's decodes(100), f0decodes(100)
  real, parameter :: Q65_NO_PLACE=-1.0e9   !a frequency no signal of the list lies "within the 65 tones of"
  ! the decodes kept in this walk, in the order they were read
  integer, save :: n_kept=0                !so many
  integer, save :: i_next=1                !the next to hand back
  integer, save :: h_utc=-1                !the period they are of
  integer, save :: h_idec(MAXHELD)=-1      !what was read ...
  integer, save :: h_dat4(13,MAXHELD)=0    !... the word
  real, save :: h_snr1(MAXHELD)=0.,h_xdt(MAXHELD)=0.,h_f0(MAXHELD)=0.   !... and the step's strength, time and frequency for it
  logical, save :: h_tone(MAXHELD)=.false. !T made it ...
  real, save :: h_found(MAXHELD)=0.        !... of a signal the search had found here
  ! handing them back
  logical, save :: flushing=.false.        !the walk's last search is made: the kept decodes are being handed back
  logical, save :: handed=.false.          !one was handed back at the call before ...
  integer, save :: w_handed(13)=0          !... its bits
  integer, save :: o_idec=-1,o_dat4(13)=0  !what the signal's own search had left, to stand again behind the last of them
  real, save :: o_snr1=0.,o_xdt=0.,o_f0=0.,o_dtdec=0.,o_f0dec=0.
  ! the lines of this decode, counted as WSJT-X's decodes() and f0decodes() count them
  integer, save :: s_word(13,MAXSAID)=0    !a line's bits
  logical, save :: s_step(MAXSAID)=.false. !the line is one B's step gave, taken out of the decoded frequencies ...
  real, save :: s_freq(MAXSAID)=0.         !... and this is where it was read

contains

! A word's 77 message bits, as WSJT-X's lines unpack them (the 78th, spare, bit is not the message's).
  pure function q65_word(dat4) result(w)
    integer, intent(in) :: dat4(13)
    integer :: w(13)
    w(1:12)=dat4(1:12)
    w(13)=dat4(13)/2
  end function q65_word

! Whether one of the decode's first n lines has these bits.
  pure logical function q65_word_said(w,n)
    integer, intent(in) :: w(13),n
    integer :: i
    q65_word_said=.false.
    do i=1,min(n,MAXSAID)
       if(all(s_word(:,i).eq.w)) q65_word_said=.true.
    enddo
  end function q65_word_said

end module q65_step_kept

! A line is printed: its bits, under WSJT-X's count of the decode's lines. Nothing until B is asked for.
subroutine q65_cand_said(ndecodes,dat4)

  use q65_step_kept
  use q65_additions, only: q65_addition,Q65_ADD_B
  implicit none
  integer, intent(in) :: ndecodes       !WSJT-X's count, this line counted
  integer, intent(in) :: dat4(13)       !the word of the line

  if(.not.q65_addition(Q65_ADD_B)) return
  if(ndecodes.lt.1 .or. ndecodes.gt.MAXSAID) return
  s_word(:,ndecodes)=q65_word(dat4)
  s_step(ndecodes)=.false.

  return
end subroutine q65_cand_said

! Behind B's step at a signal, in front of q65_cand_back: what the step read is nothing read HERE, always - it is
! kept for behind the walk when it is a message with no line yet.
subroutine q65_cand_again(nutc,idec,snr1,xdt,f0,dat4,ndecodes,decodes)

  use q65, only: q65_unpack
  use q65_step_kept
  use q65_tone, only: q65_tone_peek,q65_tone_forget
  use q65_additions, only: q65_addition,Q65_ADD_B,q65_tally,Q65_T_STEP_AGAIN,Q65_T_STEP_KEPT,Q65_T_STEP_NOMSG
  implicit none
  integer, intent(in) :: nutc           !the period's time
  integer, intent(inout) :: idec        !what the step read: negative, nothing - and so behind this, with B
  real, intent(in) :: snr1,xdt,f0       !the step's strength, time and frequency (the decode's lowest tone)
  integer, intent(in) :: dat4(13)       !the word it read
  integer, intent(in) :: ndecodes       !the decode's lines so far
  character(len=37), intent(in) :: decodes(*)   !... their messages
  character(len=77) :: c77
  character(len=37) :: msg
  logical :: ok,tone_made,again
  real :: found
  integer :: i,w(13)

  if(.not.q65_addition(Q65_ADD_B)) return
  if(n_kept.gt.0 .and. nutc.ne.h_utc) then   !(never: the walk's last search hands them all back)
     write(0,'(a,i0,a)') 'q65_cand_again: ',n_kept,   &
          ' decodes kept at the signals of another period were never handed back - dropped'
     n_kept=0
     i_next=1
     flushing=.false.
     handed=.false.
  endif
  h_utc=nutc
  tone_made=.false.
  found=0.
  if(idec.ge.0) tone_made=q65_tone_peek(f0,found)   !T's decode: where the search had found the signal
  call q65_tone_forget()                !what T knew of the step's decode goes with the decode - and comes back with it
  if(idec.lt.0) return                  !the step read nothing
  write(c77,'(12b6.6,b5.5)') dat4(1:12),dat4(13)/2
  call q65_unpack(c77,1,msg,ok)         !as WSJT-X's lines unpack it where they print
  if(.not.ok) then                      !no message
     idec=-1
     call q65_tally(Q65_T_STEP_NOMSG)
     return
  endif
  w=q65_word(dat4)
  again=q65_word_said(w,ndecodes)       !a message that has a line: its bits ...
  do i=1,ndecodes                       !... or its text, as WSJT-X's lines compare it
     if(decodes(i).eq.msg) again=.true.
  enddo
  do i=1,n_kept                         !or one kept already
     if(all(q65_word(h_dat4(:,i)).eq.w)) again=.true.
  enddo
  if(again) then
     idec=-1
     call q65_tally(Q65_T_STEP_AGAIN)
     return
  endif
  if(n_kept.ge.MAXHELD) then            !(never: one a signal of the list) no room - the step's decode stands, and is printed here
     write(0,'(a)') 'q65_cand_again: no room to keep a decode of the step - it is printed at its signal'
     return
  endif
  n_kept=n_kept+1
  h_idec(n_kept)=idec
  h_dat4(:,n_kept)=dat4
  h_snr1(n_kept)=snr1
  h_xdt(n_kept)=xdt
  h_f0(n_kept)=f0
  h_tone(n_kept)=tone_made
  h_found(n_kept)=found
  idec=-1
  call q65_tally(Q65_T_STEP_KEPT)

  return
end subroutine q65_cand_again

! In front of WSJT-X's label 800, behind a signal's own search and line - and behind each line this hands back.
! While a later signal of the list is still to be searched (the loop's own test, with the decoded frequencies as
! they stand: what is passed by now is passed by later too, and the first that is not will come here): nkept 0.
! Behind the walk's last search: the next kept decode with the step's values and nkept 1 - WSJT-X's lines at its
! label 200 unpack it, drop a text printed already, and print it; what T knew of it is put back for q65_tone_clear.
! A line printed that way is taken out of the decoded frequencies (see the head). Behind the last of them the
! signal's own values stand again and nkept is 0. Always 0 without B.
subroutine q65_cand_kept(icand,baud,ndecodes,f0decodes,nkept,idec,snr1,xdt,f0,dat4,dtdec,f0dec)

  use q65, only: candidates,ncand,mode_q65
  use q65_step_kept
  use q65_tone, only: q65_tone_keep,q65_tone_forget
  use q65_additions, only: q65_addition,Q65_ADD_B,q65_tally,Q65_T_STEP_SAID
  implicit none
  integer, intent(in) :: icand          !the list's entry the loop is at
  real, intent(in) :: baud              !a bin of the loop's test, Hz
  integer, intent(in) :: ndecodes       !the decode's lines so far ...
  real, intent(inout) :: f0decodes(*)   !... and their frequencies, by which the loop passes signals by
  integer, intent(out) :: nkept         !1: a decode is handed back
  integer, intent(inout) :: idec,dat4(13)
  real, intent(inout) :: snr1,xdt,f0    !the step's, as WSJT-X's lines have them behind a decode of the step
  real, intent(inout) :: dtdec,f0dec    !the decode's time and frequency, as those lines print them
  real :: fk,fdiff
  integer :: i,k,j,w(13)
  logical :: inside

  nkept=0
  if(.not.q65_addition(Q65_ADD_B)) return
  if(handed) then                       !the one handed back before this: did WSJT-X's lines print it?
     handed=.false.
     call q65_tone_forget()
     if(ndecodes.ge.1 .and. ndecodes.le.MAXSAID) then
        if(all(s_word(:,ndecodes).eq.w_handed)) then
           s_step(ndecodes)=.true.      !they did: a line of B's step
           s_freq(ndecodes)=f0decodes(ndecodes)
           f0decodes(ndecodes)=Q65_NO_PLACE
           call q65_tally(Q65_T_STEP_SAID)
        endif
     endif
  endif
  if(.not.flushing) then
     do k=icand+1,ncand                 !a later signal still to be searched?
        fk=candidates(k,3)
        inside=.false.
        do i=1,min(ndecodes,MAXSAID)
           fdiff=fk-f0decodes(i)
           if(fdiff.gt.-baud*mode_q65 .and. fdiff.lt.65*baud*mode_q65) inside=.true.   !WSJT-X's test, as its loop has it
        enddo
        if(.not.inside) return          !yes: the kept decodes wait for it
     enddo
     flushing=.true.                    !no: this was the walk's last search
     o_idec=idec
     o_dat4=dat4
     o_snr1=snr1
     o_xdt=xdt
     o_f0=f0
     o_dtdec=dtdec
     o_f0dec=f0dec
  endif
  do while(i_next.le.n_kept)
     j=i_next
     i_next=i_next+1
     w=q65_word(h_dat4(:,j))
     if(q65_word_said(w,ndecodes)) cycle   !the search has read it meanwhile: its line is there
     idec=h_idec(j)
     dat4=h_dat4(:,j)
     snr1=h_snr1(j)
     xdt=h_xdt(j)
     f0=h_f0(j)
     dtdec=h_xdt(j)
     f0dec=h_f0(j)
     if(h_tone(j)) call q65_tone_keep(h_found(j),h_f0(j))
     handed=.true.
     w_handed=w
     nkept=1
     return
  enddo
  n_kept=0                              !all handed back: the signal's own values again
  i_next=1
  flushing=.false.
  idec=o_idec
  dat4=o_dat4
  snr1=o_snr1
  xdt=o_xdt
  f0=o_f0
  dtdec=o_dtdec
  f0dec=o_f0dec

  return
end subroutine q65_cand_kept

! Behind WSJT-X's list of the places to look at again (its label 900: Q65-60A in the NA VHF Contest): a place where
! B's step gave a line is not looked at again - within WSJT-X's own 5 Hz of the line's frequency. The line is out
! of the decoded frequencies, so the list is the one made without B; this takes out the line's own place and
! leaves the others within its 65 tones in. Nothing without B.
subroutine q65_cand_places(ndecodes,nqf)

  use q65_step_kept
  use q65_additions, only: q65_addition,Q65_ADD_B,Q65_MAXLIST
  implicit none
  integer, intent(in) :: ndecodes       !the decode's lines
  integer, intent(inout) :: nqf(Q65_MAXLIST)     !the places, Hz; 0: none
  integer :: i,k

  if(.not.q65_addition(Q65_ADD_B)) return
  do i=1,min(ndecodes,MAXSAID)
     if(.not.s_step(i)) cycle
     do k=1,Q65_MAXLIST
        if(real(nqf(k)).gt.s_freq(i)-5.0 .and. real(nqf(k)).lt.s_freq(i)+5.0) nqf(k)=0
     enddo
  enddo

  return
end subroutine q65_cand_places
