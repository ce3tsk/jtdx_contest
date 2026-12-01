! CE3TSK 2026-12-01 (Q65_PLAN.md step 0): the Q65 decoder's host in this program.
!
! WSJT-X 3.3.0-beta11's Q65 decoder is an object (q65_decode.f90, type q65_decoder) that is entered through
! decode_pcm: a T/R period's audio, a list of options (q65_options), and a routine that is called for each decode.
! In WSJT-X the caller is its "decoder engine" and the routine that prints is one of its callbacks; neither file is
! taken over. This file is what stands in their place here, and it is DERIVED FROM WSJT-X's text:
!
!   decode_q65    from run_q65_attempt (WSJT-X 3.3.0-beta11, lib/decoder_engine.f90): the count of decodes set to
!                 nought, decode_pcm, and the two numbers of the "<DecodeFinished>" line - how many messages, and
!                 1000 x the even periods + the odd periods that are in the averages;
!   q65_decoded   from q65_decoded (lib/decoder_callbacks.f90): the line, character for character -
!                     hhmmss snr  dt freq :  message                               qXN
!                 hhmm for periods of 60 s and more; X how the message was decoded (0 the signal alone, 1 a priori
!                 CQ, 2 a priori my call, 3 the list or both calls, 4 both calls and RRR or RR73 or 73, 5 the list
!                 after the deep drift search), N how many periods were averaged when two or more, and "#" behind
!                 them when the sender set the spare 78th bit (Q65 Pileup: "I copied your last transmission").
!
! What WSJT-X's two routines do beside that and this file does not: the files WSJT-X's decoder process writes beside
! its lines (red.dat, q65_decodes.txt, decoded.txt), the callers list of the NA VHF contest and its file, the
! streaming program's lines. The sync curves (red.dat's content) are fetched from the decoder object by the program
! when it shows them (step 1 of the plan).
!
! The ":" behind the frequency is WSJT-X's character for Q65. It is FT4's in this program's own lines; which
! character Q65 gets in the running program is decided with step 1 (Q65_PLAN.md section 9, decision 5). File mode
! prints WSJT-X's line, so that it can be compared with WSJT-X's own decoder byte for byte (test/decode/q65equal.sh).
!
! ONE DECODER, ONE CALLER. The decoder object below lives as long as the process: it keeps the averages of the even
! and of the odd periods, the period's spectra for a repeat of the same period (the Decode button) and the history
! of decodes by frequency. WSJT-X's decoder switches a module-wide pointer to its state while it runs (q65_select):
! it is entered from one thread at a time.
module q65_host

  use, intrinsic :: iso_c_binding, only: c_int16_t,c_int64_t
  use q65_decode, only: q65_decoder,q65_options

  implicit none
  private
  public :: decode_q65,q65_host_reset,q65_host_clear_averages,q65_options

  type, extends(q65_decoder) :: q65_counting_decoder
     integer :: decoded=0
  end type q65_counting_decoder

  type(q65_counting_decoder), target, save :: dec

contains

! id2        the period's audio at 12000 samples a second: options%period*12000 samples, of which the first
!            nsamples were received and the rest is zero
! input_id   a number that is another for every period and the same for a repeat of a period (options%repeat)
! ndecoded   the messages printed
! navg       1000 x the even periods + the odd periods in the averages
! status     0, or what the decoder says: -1 the audio or the options were refused, another number the codec's
  subroutine decode_q65(id2,nsamples,options,input_id,ndecoded,navg,status)
    integer(c_int16_t), contiguous, intent(in) :: id2(:)
    integer, intent(in) :: nsamples
    type(q65_options), intent(in) :: options
    integer(c_int64_t), intent(in) :: input_id
    integer, intent(out) :: ndecoded,navg,status
    integer :: even_count,odd_count,count
    real :: df,dt,empty_current(0),empty_average(0)

    dec%decoded=0
    call dec%decode_pcm(q65_decoded,id2,nsamples,options,input_id,status)
    call dec%get_curves(even_count,odd_count,df,dt,empty_current,empty_average,count)
    ndecoded=dec%decoded
    navg=1000*even_count+odd_count
  end subroutine decode_q65

! the averages of both sequences emptied: the program's Clear Avg
  subroutine q65_host_clear_averages()
    call dec%clear_averages()
  end subroutine q65_host_clear_averages

! everything the decoder keeps between periods forgotten: the averages, the kept spectra, the history
  subroutine q65_host_reset()
    call dec%reset()
  end subroutine q65_host_reset

  subroutine q65_decoded(this,nutc,snr1,nsnr,dt,freq,decoded,idec,nused,ntrperiod,iflagdec)
    class(q65_decoder), intent(inout) :: this
    integer, intent(in) :: nutc
    real, intent(in) :: snr1
    integer, intent(in) :: nsnr
    real, intent(in) :: dt
    real, intent(in) :: freq
    character(len=37), intent(in) :: decoded
    integer, intent(in) :: idec
    integer, intent(in) :: nused
    integer, intent(in) :: ntrperiod
    integer, intent(in) :: iflagdec  !Recovered spare 78th bit (see genq65/q65_ap)
    character*4 cflags
    integer display_utc

    if(.false.) display_utc=nint(snr1)          !the sync's strength: WSJT-X writes it to decoded.txt, not to the line
    display_utc=nutc
    if(ntrperiod.ge.60) display_utc=nutc/100

    cflags='    '
    if(idec.ge.0) then
       cflags='q   '
       write(cflags(2:2),'(i1)') idec
       if(nused.ge.2) write(cflags(3:3),'(i1)') nused
       ! Append '#' (e.g. "q0#", "q3#") when the sender flagged bit78=1,
       ! copying our last transmission -- leave the qualifier unchanged
       ! ("q0", "q3", ...) otherwise.
       if(iflagdec.eq.1) cflags=trim(cflags)//'#'
    endif

    if(ntrperiod.lt.60) then
       if(len_trim(cflags).gt.3) then
          write(*,1005) display_utc,nsnr,dt,nint(freq),decoded,cflags
       else
          write(*,1001) display_utc,nsnr,dt,nint(freq),decoded,cflags
       endif
1001   format(i6.6,i4,f5.1,i5,' : ',1x,a37,1x,a3)
1005   format(i6.6,i4,f5.1,i5,' : ',1x,a37,1x,a4)
    else
       if(len_trim(cflags).gt.3) then
          write(*,1006) display_utc,nsnr,dt,nint(freq),decoded,cflags
       else
          write(*,1003) display_utc,nsnr,dt,nint(freq),decoded,cflags
       endif
1003   format(i4.4,i4,f5.1,i5,' : ',1x,a37,1x,a3)
1006   format(i4.4,i4,f5.1,i5,' : ',1x,a37,1x,a4)
    endif

    select type (this)
    type is (q65_counting_decoder)
       if(idec.ge.0) this%decoded=this%decoded+1
    end select
  end subroutine q65_decoded

end module q65_host
