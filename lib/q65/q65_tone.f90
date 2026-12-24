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
subroutine q65_tone_passes(sp1,iz,jz,ipk,jpk,LL,s3,f0,snr2,dat4,idec,decoded)

  use q65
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
  integer :: itry,moff,nstep_bins,ipk2,i1,i2
  real(8) :: mark(14)
  real(8), save :: mark_was(14)=-1.d0

  if(.not.q65_addition(Q65_ADD_T)) return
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
     call q65_dec_q012(s3t,LL,snr2,dat4,idec,decoded)
     if(idec.ge.0) then
        f0=f0 + (ipk2-ipk)*df
        s3=s3t
        call q65_tally(Q65_T_TONE_READ)
        mark_was=-1.d0                     !(what was read is not "the same once more")
        exit
     endif
  enddo

  return
end subroutine q65_tone_passes
