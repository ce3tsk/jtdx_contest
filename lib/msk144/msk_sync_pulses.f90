! CE3TSK 2026-11-30 (TODO.md 3.-320, MSK144_PLAN.md 5e): the sync word taken apart into its pulses, for the two fast
! frequency searches (msk144_fast_search.f90, msk40_fast_search.f90).
!
! An MSK sync word of eight bits is 42 samples: eight half-sine pulses of twelve samples each, in turn on the
! imaginary and on the real rail, six samples apart, the first and the last cut in two. msk144sync and msk40sync
! build theirs so. If the word handed over is of that kind, pp is its pulse and sg its eight signs, and a
! correlation with it is two short filters and a few sums; if it is not, ok is false and the caller does not
! screen with it - every frequency is then done in WSJT-X's arithmetic. Nothing is kept from call to call.
! test/fortran/msk_fast_search.f90, test/fortran/msk_fast_syncword.f90
subroutine msk_sync_pulses(cb,pp,sg,ok)

  complex cb(42)                     !Complex waveform for sync word
  real pp(12)                        !Half-sine pulse shape
  real sg(8)                         !The eight pulses' signs
  logical ok
  real cbi(42),cbq(42)

  sg(1)=sign(1.0,aimag(cb(1)))       !a pulse's sign: that of its largest sample
  sg(3)=sign(1.0,aimag(cb(13)))
  sg(5)=sign(1.0,aimag(cb(25)))
  sg(7)=sign(1.0,aimag(cb(37)))
  sg(2)=sign(1.0,real(cb(7)))
  sg(4)=sign(1.0,real(cb(19)))
  sg(6)=sign(1.0,real(cb(31)))
  sg(8)=sign(1.0,real(cb(42)))
  pp=sg(2)*real(cb(1:12))            !the pulse: the first whole one

  cbq(1:6)=pp(7:12)*sg(1)            !the word made of them, as msk144sync makes it
  cbq(7:18)=pp*sg(3)
  cbq(19:30)=pp*sg(5)
  cbq(31:42)=pp*sg(7)
  cbi(1:12)=pp*sg(2)
  cbi(13:24)=pp*sg(4)
  cbi(25:36)=pp*sg(6)
  cbi(37:42)=pp(1:6)*sg(8)
  ok=all(cbi.eq.real(cb)) .and. all(cbq.eq.aimag(cb))

  return
end subroutine msk_sync_pulses
