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
