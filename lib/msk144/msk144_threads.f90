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
! (2026-12-17, MSK144_PLAN.md 23o) The same count tries the candidate places of the additions' pass side by side
! (msk144_extra.f90); msk_frame_slice is the hash slice WSJT-X's frame decoder unpacks into - 1, the slice of the
! window's lines, and 25 in that pass, where it runs on several threads at once and keeps nothing.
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
