! CE3TSK 2026-12-01 (Q65_PLAN.md step 3): the additions to WSJT-X's Q65 decoder - each a setting, every one OFF until
! it is asked for. With none on, the decoder is WSJT-X 3.3.0-beta11's and prints what WSJT-X's prints, byte for byte
! (test/decode/q65equal.sh).
!
! This module holds the switches alone. WSJT-X's own files ask it where an addition changes what they do
! (q65_decode.f90, one line each, on record in test/q65_verbatim); the file mode sets it (jtdxjt9 --q65 -0 add=N).
! The running program does not set it: step 3 is the file mode's.
!
!   B (1)  the list decode at every signal of the period. WSJT-X tries its list of the DX call's expected messages
!          at the Rx frequency alone; the other signals of a period get the search with and without a priori symbols
!          and no list. With B each of them gets WSJT-X's own first step (q65_dec0: the sync against the list, the
!          list decode, then the plain decode) at its frequency before those passes - the "TEST REGION" WSJT-X's
!          ladder carries, which it never enters (its condition asks for a contest number of -1).
!
!   A (2)  a list for the station last heard at a signal's frequency (lib/q65/q65_heard.f90): each signal of the
!          period is tried against WSJT-X's own list of the station that was last read there, as if he were the DX
!          call. A stands in B's place in the ladder, so asking for A asks for B.
!
!   C (4)  a second look at the period: once it is decoded as the operator set it, it is decoded once more with
!          WSJT-X's drift search (Max Drift 50) - as the Decode button decodes: Deep, the signal at the Rx frequency
!          alone, the period's spectra kept, nothing counted into the averages a second time - and what the first
!          look did not print is printed. A signal that drifts 20 Hz a minute is not read at all without the drift
!          search, and the search costs a steady weak signal a little: neither setting is right for every signal
!          (Q65_PLAN.md 8f). The host does it (decode_q65.f90); nothing of WSJT-X's is touched.
!
!   D (8)  the fine search side by side, in threads (lib/q65/q65_side.f90): the search WSJT-X's ladder makes for one
!          signal after another, and one a priori pass after another, is made ahead for several at once; the ladder
!          asks for a search before it makes it and takes it only when it was made from exactly what the ladder
!          hands over. What is printed is what is printed without D - only sooner.
!
!   E (16) what was read is taken out, and a look under it (lib/q65/q65_subtract.f90): each signal the period's first
!          look read from this period alone is taken out of the period's audio - its 85 tones are known - and what is
!          left is decoded once more, everything of it, nothing counted into the averages a second time; what the
!          first look did not print is printed. FT8's and FT4's subtraction, for Q65: a signal that lies under one
!          some 13 dB stronger is not read without it, and WSJT-X passes over every signal that begins inside the
!          width of one it has decoded (Q65_PLAN.md 8f). The host does it (decode_q65.f90); nothing of WSJT-X's is
!          touched.
!
! One decoder a process (decode_q65.f90), so one set of switches.
module q65_additions
  implicit none
  private
  public :: q65_additions_set,q65_additions_get,q65_addition
  public :: Q65_ADD_B,Q65_ADD_A,Q65_ADD_C,Q65_ADD_D,Q65_ADD_E,Q65_ADD_ALL

  integer, parameter :: Q65_ADD_B=1            !the list decode at every signal of the period
  integer, parameter :: Q65_ADD_A=2            !... against the list of the station last heard there
  integer, parameter :: Q65_ADD_C=4            !a second look at the period with the drift search
  integer, parameter :: Q65_ADD_D=8            !the fine search side by side, in threads
  integer, parameter :: Q65_ADD_E=16           !what was read is taken out of the audio, and a look under it
  integer, parameter :: Q65_ADD_ALL=Q65_ADD_B+Q65_ADD_A+Q65_ADD_C+Q65_ADD_D+Q65_ADD_E  !every addition there is

  integer, save :: additions=0

contains

! What is not an addition is not kept: a number above what exists sets what exists of it.
  subroutine q65_additions_set(n)
    integer, intent(in) :: n
    additions=iand(max(n,0),Q65_ADD_ALL)
    if(iand(additions,Q65_ADD_A).ne.0) additions=ior(additions,Q65_ADD_B)   !A stands in B's place
  end subroutine q65_additions_set

  integer function q65_additions_get()
    q65_additions_get=additions
  end function q65_additions_get

  logical function q65_addition(which)
    integer, intent(in) :: which
    q65_addition=iand(additions,which).ne.0
  end function q65_addition

end module q65_additions
