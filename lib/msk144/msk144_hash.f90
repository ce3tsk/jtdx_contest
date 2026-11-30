! CE3TSK 2026-11-17 (MSK144_PLAN.md step 0): what stands between WSJT-X's MSK144 routines and this program's
! packjt77.
!
! In WSJT-X unpack77 does two things by itself, on every call: it notices a changed own call or DX call and hashes
! it, and it puts the calls of the message it has just unpacked into the hash tables, so that the next message can
! name them by their hash. This program's packjt77 does neither inside unpack77: the first is fillhash (.false.),
! the second is a list per decoding slice that fillhash (.true.) merges into the tables - the FT8 and FT4 decoders
! unpack from many threads and merge once they are done (decoder.f90).
!
! mskrtd is WSJT-X's own text and knows nothing of this, so its caller does the two around every window, as
! decoder.f90's superfox_slot does around a SuperFox slot:
!
!     call msk144_hash_begin (mycall,hiscall)
!     call mskrtd (...)
!     call msk144_hash_commit ()
!
! The slice is 1 (msk144decodeframe.f90). One window at a time, one caller: mskrtd keeps its own state between
! windows and is not re-entrant.
!
! (2026-11-30, the code review's finding 6) Both steps under the generator's lock (genmsk_128_90.f90). The decoder
! runs in a thread of its own in the program, and fillhash writes what the transmit side READS when it makes a
! message - my call and the DX call as packjt77 holds them, their hashes, the flags that say they are set - at every
! window, with the same values but when a call has just changed. What the two threads do NOT share needs no lock
! and has none: the receive tables are read and written by the decoder alone (slices 1 to 25), the transmit tables
! by the generator alone (slices 26 and 27, under its lock), and recent_calls is each thread's own (threadprivate).
! The finding named recent_calls and the tables; what was really open is this narrower thing, and no wrong message
! could be made of it in a test - the lock closes it for a few instructions' price.

subroutine msk144_hash_begin(mycall,hiscall)

  use ft8_mod1, only : mycall12=>mycall, hiscall12=>hiscall
  character*(*), intent(in) :: mycall,hiscall

!$omp critical(genmsk_128_90)
  mycall12=mycall          !fillhash reads the two calls from ft8_mod1
  hiscall12=hiscall
  call fillhash(1,.false.) !the slices' lists emptied; my call and the DX call made known, with their hashes
  call fillhash(1,.true.)  !and a DX call that was typed is resolvable at once, as in WSJT-X
!$omp end critical(genmsk_128_90)

  return
end subroutine msk144_hash_begin

subroutine msk144_hash_commit()

!$omp critical(genmsk_128_90)
  call fillhash(1,.true.)  !the calls of the window's messages into the tables
!$omp end critical(genmsk_128_90)

  return
end subroutine msk144_hash_commit
