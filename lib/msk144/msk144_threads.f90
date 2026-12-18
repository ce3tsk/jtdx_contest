! CE3TSK 2026-11-30 (TODO.md 3.-321, MSK144_PLAN.md 5f): how many threads the MSK144 decoder's frequency searches run
! on - Decode > MSK144 decoding > Threads in the running program, -j with jtdxjt9 --msk144.
!
! WSJT-X's msk144sync cuts the trial frequencies of a search into slices, a thread a slice, and takes four threads
! at most (msk40sync eight). What comes back is the same whatever the count - the slices are put together in
! their order - so the count is a matter of time alone, and the best one is the machine's: measured with the fast
! search on machines of one to eight cores, with and without two processors a core, a thread a CORE up to eight was
! the fastest every time, and a thread more than the cores cost a tenth to a half (MSK144_PLAN.md 5f).
!
!   msk144_threads_set     the operator's pick: 0 Auto, 1 to MSKTMAX threads
!   msk144_auto_threads    Auto, from the count of processors - the program is told processors, not cores: a thread
!                          for every two of them, four where there are four, eight at most. On a machine with two
!                          processors a core that is a thread a core; where it cannot tell it is WSJT-X's four.
!   msk144_search_threads  what a search of nfreqs trial frequencies asks for now: the pick or Auto, no more than
!                          OpenMP allows (OMP_NUM_THREADS), than there are frequencies, than MSKTMAX
!   msk144_place_threads   (2026-12-17, MSK144_PLAN.md 23p) what a wave of the additions' candidate places asks for:
!                          the searches' count n stands for n cores of two processors, and the places get FT8's
!                          Auto for those 2n processors (lib/thread_ladder.f90) - 1 3 4 6 7 9 11 12 for n = 1 to 8;
!                          no more than OpenMP allows, than there are places
! (2026-12-17, MSK144_PLAN.md 23o) The candidate places of the additions' pass are tried side by side
! (msk144_extra.f90) - on a count of their own since 23p; msk_frame_slice is the hash slice WSJT-X's frame decoder
! unpacks into - 1, the slice of the window's lines, and 25 in that pass, where it runs on several threads at once
! and keeps nothing.
!
! test/fortran/msk144_threads.f90, test/harness/mutation/msk144threads_mutants.py
module msk144_threads_mod
  implicit none
  integer, parameter :: MSKTMAX=8        !msk144sync and msk40sync keep the results of eight threads
  integer, save :: mt_setting=0          !0 Auto, 1 to MSKTMAX as picked
  integer, save :: msk_frame_slice=1     !msk144decodeframe's hash slice: 25 in the additions' pass (2026-12-17)
end module msk144_threads_mod

subroutine msk144_threads_set(n)

  use msk144_threads_mod
  implicit none
  integer, intent(in) :: n

  mt_setting=max(0,min(n,MSKTMAX))

  return
end subroutine msk144_threads_set

! the pick as it stands (for the tests, and for what jtdxjt9 says when it is asked to)
subroutine msk144_threads_get(n)

  use msk144_threads_mod
  implicit none
  integer, intent(out) :: n

  n=mt_setting

  return
end subroutine msk144_threads_get

integer function msk144_auto_threads(nproc)

  use msk144_threads_mod, only : MSKTMAX
  implicit none
  integer, intent(in) :: nproc
  integer :: n

  n=max(1,nproc)
  msk144_auto_threads=max(min(4,n),min(MSKTMAX,n/2))

  return
end function msk144_auto_threads

integer function msk144_search_threads(nfreqs)

!$ use omp_lib
  use msk144_threads_mod
  implicit none
  integer, intent(in) :: nfreqs
  integer :: n
  integer, external :: msk144_auto_threads

  n=1
!$ n=mt_setting
!$ if(n.le.0) n=msk144_auto_threads(int(omp_get_num_procs()))
!$ n=min(n,int(omp_get_max_threads()))
  msk144_search_threads=max(1,min(n,MSKTMAX,nfreqs))

  return
end function msk144_search_threads

! (2026-12-17, MSK144_PLAN.md 23p) A candidate place is seconds of decoding on one thread, side by side with the
! others, as FT8's slices of the band are - not a search's slice of milliseconds that the others wait for. There a
! thread more than the cores pays, as it does for FT8: on a machine of 8 cores of 2 processors, waves of 12 with the
! searches kept at 8 took the heaviest periods less time for the same processor time, where 12 threads for the
! searches too made every rung slower (measured: MSK144_PLAN.md 23p). So the count scales with the searches': n
! threads stand for n cores of two processors each, and the places get what FT8's Auto gives those 2n processors -
! 12 for 8, 6 for 4, 3 for 2, one for one -, no more than OpenMP allows and than there are places.
integer function msk144_place_threads(nplaces)

!$ use omp_lib
  use msk144_threads_mod
  use thread_ladder, only : auto_threads
  implicit none
  integer, intent(in) :: nplaces
  integer :: n
  integer, external :: msk144_auto_threads

  n=1
!$ n=mt_setting
!$ if(n.le.0) n=msk144_auto_threads(int(omp_get_num_procs()))
!$ n=auto_threads(2*n)
!$ n=min(n,int(omp_get_max_threads()))
  msk144_place_threads=max(1,min(n,nplaces))

  return
end function msk144_place_threads
