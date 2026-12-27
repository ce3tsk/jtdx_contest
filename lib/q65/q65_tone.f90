! CE3TSK 2026-12-22 (Q65_PLAN.md 8i, addition T): the tone's place - the first step's own decode again, with the
! synchronisation tone taken a step higher and lower.
!
! WSJT-X's first step searches the period's spectra for the 22 synchronisation symbols (q65_ccf_22), takes the
! bin and the time it finds for the signal's place, cuts the 63 data symbols' spectra there (q65_s1_to_s3) and
! decodes them (q65_dec_q012: without a priori symbols, then the a priori passes, each over the fading widths).
! Where that reads nothing its fine search follows, on the audio: half a tone bin and a whole one either side.
! That is right for a signal that is as wide as its tones are apart.
!
! A signal that an aurora has spread is fifteen to twenty tones wide in Q65-30D, and its spread is not the same
! on both sides. Such a signal is read when the decoder is told where the tone is - over a window of that place
! 80 to 100 Hz wide - and the search for the synchronisation symbols put the tone 20 to 70 Hz beside that
! window: three signals of -1 to -3 dB that neither WSJT-X nor this program read were read with the tone's place
! given (measured on a recording of an aurora: Q65_PLAN.md 8i). The decoder's symmetric weights are not what is
! wrong there - weights lopsided either way gained nothing - the place is.
!
! With T, where the first step read nothing from a single period, its own decode is made again from the spectra
! the step has, with the tone's bin taken TONE_STEP tones higher, lower, twice as much higher, twice as much
! lower - one and a half tones a step, 40 Hz and 80 Hz in Q65-30D, which is what was measured; the other
! sub-modes take the same count of their own tones. The time found stays. What a place reads is handed back with
! that place's frequency. The list decode is not tried again (its own search uses all 85 symbols), the averaged
! spectra are not tried this way, and the fine search follows where nothing was read, as it does without T.
!
! The same step once more is left out, as H leaves it out (q65_late.f90): with Max Drift 50 WSJT-X's ladder
! enters its first step a second time on the same spectra.
!
! WSJT-X's q65_dec0 calls this in one line, behind its own decode (test/q65_verbatim holds the line). Nothing
! until T is asked for (jtdxjt9 --q65 -0 add=4096); the running program sets none of it.
!
! Auto Clear Avg (2026-12-24, the review of c18cf2a, TODO.md 3.-415). WSJT-X empties a sequence's averages when a
! decode lies within F Tol of the Rx frequency - the signal the averages are kept for has been read. The search
! finds a signal within F Tol; a decode of T's is handed back up to three tones from there (80 Hz in Q65-30D), so
! with a small F Tol - or a signal found near the window's edge - it lay beyond, the averages were kept, and a
! later period printed the message again from them though it had been read (two quiet periods behind a decode of
! "CQ AU DL8SCQ JN48" printed it a third time, as an average of three: Q65_PLAN.md 8m). So T remembers where the
! search had found the signal it read, and WSJT-X's q65_decode.f90 asks q65_tone_clear behind each of its two
! lines that clear: a decode of T's whose signal was FOUND within F Tol clears the averages as the step's own
! decode there does. Nothing else changes - a decode T did not make, one found beyond F Tol, Auto Clear Avg off, a
! decode asked for again.
module q65_tone
  implicit none
  private
  public :: q65_tone_keep,q65_tone_forget,q65_tone_made,q65_tone_peek

  logical, save :: kept=.false.          !T read a signal, and the decode has not been asked about yet
  real, save :: found_at=0.              !where the search had found it, Hz
  real, save :: read_at=0.               !where T read it: the frequency the decode has

contains

! T read a signal the search had found at f_found, and hands the decode back with f_read.
  subroutine q65_tone_keep(f_found,f_read)
    real, intent(in) :: f_found,f_read
    kept=.true.
    found_at=f_found
    read_at=f_read
  end subroutine q65_tone_keep

  subroutine q65_tone_forget()
    kept=.false.
  end subroutine q65_tone_forget

! Whether the decode at f0dec is the one T read last - and where the search had found it. Asked once: what T
! kept is forgotten with the question, whatever the answer.
  logical function q65_tone_made(f0dec,f_found)
    real, intent(in) :: f0dec
    real, intent(out) :: f_found
    f_found=found_at
    q65_tone_made=kept .and. f0dec.eq.read_at
    kept=.false.
  end function q65_tone_made

! The same question WITHOUT forgetting (2026-12-24, TODO.md 3.-419): B's rule asks where the search had found
! the signal of a decode T made (lib/q65/q65_others.f90), and q65_tone_clear still has to be answered behind it.
  logical function q65_tone_peek(f0dec,f_found)
    real, intent(in) :: f0dec
    real, intent(out) :: f_found
    f_found=found_at
    q65_tone_peek=kept .and. f0dec.eq.read_at
  end function q65_tone_peek

end module q65_tone

subroutine q65_tone_passes(sp1,iz,jz,ipk,jpk,LL,s3,f0,snr2,dat4,idec,decoded)

  use q65
  use q65_tone, only: q65_tone_keep,q65_tone_forget
  use q65_additions, only: q65_addition,Q65_ADD_T,q65_tally,Q65_T_TONE,Q65_T_TONE_AGAIN,Q65_T_TONE_PASS,Q65_T_TONE_READ
  use q65_additions, only: q65_mark_bits,q65_mark_words
  implicit none
  integer, intent(in) :: iz,jz,ipk,jpk,LL
  real :: sp1(iz,jz)                       !the period's spectra as the first step used them
  real, intent(inout) :: s3(-64:LL-65,63)  !the step's symbol spectra: those of the place that read, when one did
  real, intent(inout) :: f0,snr2
  integer, intent(inout) :: dat4(13),idec
  character(len=37), intent(inout) :: decoded
  real, parameter :: TONE_STEP=1.5         !a step, in tones of the sub-mode
  integer, parameter :: TONE_SIDE=2        !steps either side
  real, allocatable :: s3t(:,:)
  integer :: itry,moff,nstep_bins,ipk2,i1,i2,ifast
  real(8) :: mark(14)
  real(8), save :: mark_was(14)=-1.d0

  if(.not.q65_addition(Q65_ADD_T)) return
  call q65_tone_forget()                   !(a decode of an earlier step that was never printed is nobody's now)
  call q65_tally(Q65_T_TONE)
! The same spectra at the same place with the same things known, at the same depth, once more: nothing to read
! that was not read.
  mark=[sum(real(sp1,8)),sum(real(sp1(:,(jz+1)/2),8)),real(iz,8),real(jz,8),real(i0,8),real(ipk,8),real(jpk,8),   &
       real(npasses,8),q65_mark_bits(apsym0),real(ibwa,8),real(ibwb,8),real(maxiters,8),real(mode_q65,8),real(LL,8)]
  if(all(mark.eq.mark_was)) then
     call q65_tally(Q65_T_TONE_AGAIN)
     return
  endif
  mark_was=mark

  nstep_bins=nint(TONE_STEP*mode_q65)      !(a tone is mode_q65 bins of the step's spectra)
  allocate(s3t(-64:LL-65,63))
  do itry=1,2*TONE_SIDE
     moff=(itry+1)/2
     if(mod(itry,2).eq.0) moff=-moff
     ipk2=ipk + moff*nstep_bins
     i1=i0+ipk2-64 + mode_q65              !(q65_s1_to_s3's own range: outside it that routine cuts nothing)
     i2=i1+LL-1
     if(i1.lt.1 .or. i2.gt.iz) cycle
     call q65_tally(Q65_T_TONE_PASS)
     s3t=0.
     call q65_s1_to_s3(sp1,iz,jz,ipk2,jpk,LL,mode_q65,sync,s3t)
     call q65_fast_q012(s3t,LL,snr2,dat4,idec,decoded,ifast); if(ifast.eq.0) &   !(2026-12-27, F: asked first, as WSJT-X's first step asks)
     call q65_dec_q012(s3t,LL,snr2,dat4,idec,decoded)
     if(idec.ge.0) then
        call q65_tone_keep(f0,f0 + (ipk2-ipk)*df)
        f0=f0 + (ipk2-ipk)*df
        s3=s3t
        call q65_tally(Q65_T_TONE_READ)
        mark_was=-1.d0                     !(what was read is not "the same once more")
        exit
     endif
  enddo

  return
end subroutine q65_tone_passes

! WSJT-X's q65_decode.f90 calls this behind each of its two lines that clear the averages for a decode within F Tol
! of the Rx frequency (test/q65_verbatim holds the lines): autoclear is WSJT-X's own condition before the distance
! - Auto Clear Avg on, and no decode asked for again. Where the decode is one T made, of a signal the search had
! found within F Tol, and WSJT-X's line did not clear because T read it beyond, the averages are cleared here.
subroutine q65_tone_clear(autoclear,f0dec,nfqso,ntol)

  use q65, only: q65_clravg
  use q65_tone, only: q65_tone_made
  use q65_additions, only: q65_tally,Q65_T_TONE_CLEARED
  implicit none
  logical, intent(in) :: autoclear
  real, intent(in) :: f0dec
  integer, intent(in) :: nfqso,ntol
  real :: f_found

  if(.not.q65_tone_made(f0dec,f_found)) return      !not T's decode (with T off there is none)
  if(.not.autoclear) return
  if(int(abs(f0dec-nfqso)).le.ntol) return          !WSJT-X's own line has cleared
  if(int(abs(f_found-nfqso)).gt.ntol) return        !found beyond F Tol: not the signal the averages are kept for
  call q65_clravg
  call q65_tally(Q65_T_TONE_CLEARED)

  return
end subroutine q65_tone_clear
