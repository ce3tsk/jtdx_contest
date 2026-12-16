! CE3TSK 2026-12-16 (MSK144_PLAN.md section 23, TODO.md 3.-394): where a frame is tried around a peak of the sync
! correlation - the one place that says it, for WSJT-X's two callers (msk144spd, mskrtd) and the additions' two
! (msk144_extra_pass); and (2026-12-16, MSK144_PLAN.md 23j) for the short messages' one, msk40spd: msk40_try_start
! at the end of this file.
!
! msk144sync hands back npkloc, a peak's lag plus one (maxloc counts from 1, the correlation from 0). A caller cuts the
! frame there and at two neighbours, try after try, and the first try that decodes ends the window.
!
! WSJT-X 3.0.2 wrote every lag of the correlation one place late (msk144sync's xccs(1,id)): its tries were the peak
! plus one, the peak, the peak plus two. WSJT-X 3.3.0-beta6 corrected the correlation (c7df4aced; correction 1 of
! MSK144_PLAN.md 12c - kept here) and with it the tries became the peak, one before, one after. On the HamSCI Meteor
! Scatter QSO Party's recordings that lost 248 of the 255 messages 3.0.2 reads and the corrected tries do not - 150
! of the stations' own logged messages in 4,507 periods; on real audio the frame that decodes starts later than the
! peak, how often depending on the receiving station (MSK144_PLAN.md 23f). On WSJT-X's simulated pings the two orders
! decode alike. So the correlation stays corrected, and the tries are 3.0.2's again, in 3.0.2's order: the peak plus
! one, the peak, the peak plus two. test/fortran/msk144_tries.f90
integer function msk144_try_start(npk,is)
  implicit none
  integer, intent(in) :: npk                     ! a peak of msk144sync: its lag plus one, 1 to NSPM
  integer, intent(in) :: is                      ! the try, 1 to 3
  integer, parameter :: NSPM=864
  select case(is)
  case(1)
     msk144_try_start=min(NSPM,npk+1)
  case(2)
     msk144_try_start=npk
  case default
     msk144_try_start=min(NSPM,npk+2)
  end select
end function msk144_try_start

! CE3TSK 2026-12-16 (MSK144_PLAN.md 23j, TODO.md 3.-394; the operator: "yes, build R3 frame starts into MSK40"): the
! same for the short messages, MSK40, whose frame is 240 samples. msk40sync had the same fault as msk144sync (its
! xccs(1,id); WSJT-X 591214b05 corrected it - kept here), and with it 3.0.2 tried the short frames at the peak plus
! one, the peak, the peak plus two as well. The recordings hold too few short messages to choose between the two
! orders (4, read by both; MSK144_PLAN.md 23i), and simulated pings favour the corrected tries by as little as they do
! for MSK144, where real traffic said the opposite: so 3.0.2's order here too, and the short messages are 3.0.2's
! again, as the long ones are. test/fortran/msk144_tries.f90, test/decode/msk144tries.sh
integer function msk40_try_start(npk,is)
  implicit none
  integer, intent(in) :: npk                     ! a peak of msk40sync: its lag plus one, 1 to NSPM
  integer, intent(in) :: is                      ! the try, 1 to 3
  integer, parameter :: NSPM=240
  select case(is)
  case(1)
     msk40_try_start=min(NSPM,npk+1)
  case(2)
     msk40_try_start=npk
  case default
     msk40_try_start=min(NSPM,npk+2)
  end select
end function msk40_try_start
