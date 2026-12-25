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
! (The drift the step found at that signal is left as the step left it - it is that signal's, and the fine search
! that follows is that signal's.)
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
  use q65_additions, only: q65_addition,Q65_ADD_B
  implicit none
  integer, intent(in) :: what           !1: the list and the stage as they stand are kept; 2: they are put back
  integer, intent(inout) :: stage       !the ladder's stage; behind what=1 nought with B on - the single period
  real, save :: kept(20,3)=0.
  integer, save :: nkept=-1             !(nothing kept)
  integer, save :: stage_kept=0

  if(what.eq.1) then
     kept=candidates
     nkept=ncand
     stage_kept=stage
     if(q65_addition(Q65_ADD_B)) stage=0
  else if(what.eq.2 .and. nkept.ge.0) then
     candidates=kept
     ncand=nkept
     nkept=-1
     stage=stage_kept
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
! without it, and B can only add. (The drift is left as the step left it, as above.) WSJT-X's own test path, with
! no addition B, is left as it is.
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

! CE3TSK 2026-12-24 (TODO.md 3.-417, Q65_PLAN.md 8n): A DECODE OF B'S STEP THAT IS NOT THE SIGNAL'S OWN - a signal
! read already, read a second time; or another signal's.
!
! The step B calls at a further signal looks for the sync symbols within F Tol of that signal - it is WSJT-X's
! first step, made for the Rx frequency. Under a wide F Tol a signal of the period that was read already lies
! within it: the step finds that one, the strongest, and reads it once more. The loop took this for the further
! signal's decode; the line was dropped as one printed already, and the signal's own fine search - which reads it
! without B - was never made. Found on Greg SP3RNZ's recordings of a 6 m EME pile-up (three callers in a period
! at F Tol 1000: one read with B, three without), reproduced on them and with the simulator (the row in
! test/decode/q65add2.sh).
!
! And the step can read a signal that was NOT read yet and is not the one it was made for - a stronger one within
! F Tol. That decode is a true one and was printed; but the signal the step was made for lost its fine search all
! the same, and the loop passes the other one by when it comes to it. (The same two periods at F Tol 300 and 500;
! the simulator, the row's second half.)
!
! So, behind the step and in front of q65_cand_back: a decode of the step counts when it is THIS signal's -
!   not when it lies on a signal read already in this period, by the test WSJT-X's loop makes at its head: from a
!   tone below that signal's lowest tone up to its highest;
!   not when it is another signal's: when the signal the step was made for, as the list has it, lies Q65_OWN_BELOW
!   tones or more below the decode, or beside its highest tone. (Up to its highest tone WSJT-X's loop passes a
!   signal by once the decode is taken - there the decode stands for it. Below: the step's place and the list's
!   differ by less than a tone on one signal, and addition T moves a decode by up to three tones; four is T's
!   largest move and that tone.)
! Either counts as nothing read here: q65_cand_back then puts the list's values back, and WSJT-X's fine search is
! made as without B. The other signal has its own turn in the loop. With B a signal is then read by the step made
! for it or as without B - B can only add. WSJT-X's own test path, with no addition B, is left as it is.
!
! WSJT-X's q65_decode.f90 calls this in one line (test/q65_verbatim holds it).
subroutine q65_cand_again(icand,idec,f0,ndecodes,f0decodes,tone)

  use q65
  use q65_additions, only: q65_addition,Q65_ADD_B,q65_tally,Q65_T_STEP_AGAIN,Q65_T_STEP_OTHER
  implicit none
  real, parameter :: Q65_OWN_BELOW=4.0  !tones: so far above the list's place a decode is still this signal's
  integer, intent(in) :: icand          !the list's entry the step was made for
  integer, intent(inout) :: idec        !what the step read: negative, nothing - and so behind this when it is not this signal's
  real, intent(in) :: f0                !where the step's decode lies (its lowest tone)
  integer, intent(in) :: ndecodes       !the period's decodes so far
  real, intent(in) :: f0decodes(*)      !... and where each of them lies
  real, intent(in) :: tone              !the sub-mode's tone spacing, Hz
  integer :: i
  real :: fdiff

  if(.not.q65_addition(Q65_ADD_B)) return
  if(idec.lt.0) return                  !the step read nothing
  do i=1,ndecodes                       !a signal read already, read once more
     fdiff=f0-f0decodes(i)
     if(fdiff.gt.-tone .and. fdiff.lt.65.0*tone) then
        idec=-1
        call q65_tally(Q65_T_STEP_AGAIN)
        return
     endif
  enddo
  if(icand.lt.1 .or. icand.gt.ncand) return
  fdiff=candidates(icand,3)-f0          !this signal's place in the list, from the decode's
  if(fdiff.gt.-Q65_OWN_BELOW*tone .and. fdiff.lt.65.0*tone) return   !this signal's own decode
  idec=-1                               !another signal's
  call q65_tally(Q65_T_STEP_OTHER)

  return
end subroutine q65_cand_again
