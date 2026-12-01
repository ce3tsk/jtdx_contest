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
!   q65_option_problem   from q65_option_problem and valid_hhmmss (the same file): what WSJT-X's engine refuses
!                 before its decoder sees a period - rule for rule, in its order, with its words;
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
!
! CE3TSK 2026-12-01 (TODO.md 3.-325, the review of step 0): THE OPTIONS ARE CHECKED HERE, as WSJT-X's engine checks
! them. The decoder object checks the audio's length and nothing else: it is written for a caller that hands it a
! depth of 1 to 3, a range whose low end is below its high end, a receive frequency within 0 to 5000 Hz and a time
! of day that exists. The first form of this file handed over whatever it was given: a depth of nought (jtdxjt9
! --q65 -d 4: the two bits of 4) was decoded with less than Fast, a range with its ends the other way round lost
! even the signal at the receive frequency - each without a word, and the period counted into the average.
! Now a period with such an option is REFUSED before the decoder is entered: status Q65_OPTION_REFUSED,
! no message, nought for the periods in the averages (WSJT-X's "<DecodeFinished>   0   0        0" - its engine
! says nought there for a period it did not decode), and the decoder's state as it was. q65_option_problem says
! which option and what it may be.
! Tests: test/fortran/q65_host.f90 (each rule, and that a refused period leaves the averages alone),
! test/decode/q65equal.sh row 15 (the file mode's lines, WSJT-X's own jt9 beside it)
module q65_host

  use, intrinsic :: iso_c_binding, only: c_int16_t,c_int64_t
  use q65_decode, only: q65_decoder,q65_options

  implicit none
  private
  public :: decode_q65,q65_host_reset,q65_host_clear_averages,q65_options
  public :: q65_option_problem,Q65_OPTION_REFUSED

! decode_q65's status for a period that was not handed to the decoder: an option it is not written for
  integer, parameter :: Q65_OPTION_REFUSED=-2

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
! status     0; Q65_OPTION_REFUSED: an option the decoder is not written for (q65_option_problem says which) - the
!            decoder was not entered; or what the decoder says: -1 the audio was refused (no sample, more samples
!            than the period holds), another number the codec's
  subroutine decode_q65(id2,nsamples,options,input_id,ndecoded,navg,status)
    integer(c_int16_t), contiguous, intent(in) :: id2(:)
    integer, intent(in) :: nsamples
    type(q65_options), intent(in) :: options
    integer(c_int64_t), intent(in) :: input_id
    integer, intent(out) :: ndecoded,navg,status
    integer :: even_count,odd_count,count
    real :: df,dt,empty_current(0),empty_average(0)
    character(len=24) :: field
    character(len=48) :: limit

    call q65_option_problem(options,field,limit)
    if(field.ne.' ') then
       ndecoded=0
       navg=0
       status=Q65_OPTION_REFUSED
       return
    endif
    dec%decoded=0
    call dec%decode_pcm(q65_decoded,id2,nsamples,options,input_id,status)
    call dec%get_curves(even_count,odd_count,df,dt,empty_current,empty_average,count)
    ndecoded=dec%decoded
    navg=1000*even_count+odd_count
  end subroutine decode_q65

! The first option the decoder is not handed, and what it may be - field blank when there is none. WSJT-X's
! engine keeps the depth, the switches and the contest as numbers and checks them; here the depth is the decoder's
! "effort" and the switches are logicals, which have no third value.
  subroutine q65_option_problem(options,field,limit)
    type(q65_options), intent(in) :: options
    character(len=*), intent(out) :: field,limit

    field=' '
    limit=' '
    if(.not.any(options%period==[15,30,60,120,300])) then
       field='period_seconds'; limit='one of 15, 30, 60, 120 or 300 s'
    else if(options%submode<0 .or. options%submode>5) then
       field='submode'; limit='from 0 to 5'
    else if(options%effort<1 .or. options%effort>3) then
       field='depth'; limit='from 1 to 3'
    else if(options%max_drift<0 .or. options%max_drift>50) then
       field='max_drift'; limit='from 0 to 50'
    else if(options%low_frequency<0) then
       field='search_low_hz'; limit='at least 0 Hz'
    else if(options%high_frequency>5000) then
       field='search_high_hz'; limit='at most 5000 Hz'
    else if(options%low_frequency>=options%high_frequency) then
       field='search_range'; limit='nfa must be below nfb and below 5000 Hz'
    else if(options%receive_frequency<0 .or. options%receive_frequency>5000) then
       field='receive_frequency_hz'; limit='from 0 to 5000 Hz'
    else if(options%tolerance<0 .or. options%tolerance>5000) then
       field='tolerance_hz'; limit='from 0 to 5000 Hz'
    else if(options%qso_progress<0 .or. options%qso_progress>5) then
       field='qso_progress'; limit='from 0 to 5'
    else if(options%contest<0 .or. options%contest>7) then
       field='contest'; limit='from 0 to 7'
    else if(.not.(options%utc>=0 .and. options%utc<=235959 .and. mod(options%utc/100,100)<=59 .and.   &
         mod(options%utc,100)<=59)) then
       field='utc'; limit='a valid time of day'
    endif
  end subroutine q65_option_problem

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
