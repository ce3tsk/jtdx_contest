! CE3TSK 2026-12-03 (Q65_PLAN.md step 3, addition B; the review of 818104d, R2, TODO.md 3.-343): the list of a
! period's other signals, kept for the loop that walks it.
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
! WSJT-X's q65_decode.f90 calls this in two lines, around its test region's call of the first step
! (test/q65_verbatim holds the lines). Without B the region is not entered and nothing is kept.
subroutine q65_others(what)

  use q65
  implicit none
  integer, intent(in) :: what           !1: the list as it stands is kept; 2: the list kept is put back
  real, save :: kept(20,3)=0.
  integer, save :: nkept=-1             !(nothing kept)

  if(what.eq.1) then
     kept=candidates
     nkept=ncand
  else if(what.eq.2 .and. nkept.ge.0) then
     candidates=kept
     ncand=nkept
     nkept=-1
  endif

  return
end subroutine q65_others
