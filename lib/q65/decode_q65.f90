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
! its lines (red.dat, q65_decodes.txt, decoded.txt), the streaming program's lines. [2026-12-14, Q65_PLAN.md 8h:
! the callers' list of the NA VHF contest's number and its file ARE kept now, as WSJT-X's engine host keeps them -
! see decode_q65: Q65 Pileup hands the decoder that number.] The sync curves (red.dat's content) are fetched from
! the decoder object by the program when it shows them (step 1 of the plan).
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
  use q65_heard, only: q65_heard_period,q65_heard_note,q65_heard_clear   ! CE3TSK 2026-12-01 (Q65_PLAN.md step 3, addition A)
  use q65_additions, only: q65_addition,Q65_ADD_N,Q65_ADD_C   ! CE3TSK 2026-12-02 (step 3, addition C): the second look
  use q65_side, only: q65_side_reset   ! CE3TSK 2026-12-02 (step 3, addition D): the fine search side by side
  use q65_additions, only: Q65_ADD_E   ! CE3TSK 2026-12-02 (step 3, addition E): what was read is taken out, a look under it
  use q65_additions, only: q65_progress_set   ! CE3TSK 2026-12-02 (step 3, addition M5): the QSO's progress, for the averages' passes
  use q65_additions, only: q65_ap_flags_set   ! CE3TSK 2026-12-03 (the review of 818104d): and what the fine search is told about its a priori passes
  use q65_open, only: q65_open_fits,Q65_OPEN_TYPE   ! CE3TSK 2026-12-22 (Q65_PLAN.md 8i, addition X): what a decode of its pass has to be
  use q65_subtract, only: q65_take_out
  use q65_tx, only: genq65_for_state
  use q65_callers, only: Q65_MAX_CALLERS,q65_load_callers,q65_save_callers   ! CE3TSK 2026-12-14 (Q65_PLAN.md 8h): Pileup's callers
  use types, only: q3list
  use prog_args, only: data_dir

  implicit none
  private
  public :: decode_q65,q65_host_reset,q65_host_clear_averages,q65_options
  public :: q65_option_problem,Q65_OPTION_REFUSED
  public :: q65_program_lines,q65_program_line,Q65_MARK
  public :: q65_host_curves
  public :: q65_host_taken

! decode_q65's status for a period that was not handed to the decoder: an option it is not written for
  integer, parameter :: Q65_OPTION_REFUSED=-2

  type, extends(q65_decoder) :: q65_counting_decoder
     integer :: decoded=0
  end type q65_counting_decoder

  type(q65_counting_decoder), target, save :: dec

! CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): THE LINE IN THE RUNNING PROGRAM. File mode prints WSJT-X's line (above); the
! program's windows, its ALL.TXT, its UDP messages and every reader behind them are written for this program's own
! line - the time, the report, DT, the frequency, the mode's character, the message in 26 columns and the mark in
! the column behind it. So, when the program asks (q65_program_lines, set by lib/q65/q65_program.f90 around its
! decode), a decode is printed as
!     hhmmss snr  dt freq = message                   M qXN#
!   - hhmmss at EVERY period (WSJT-X: hhmm from 60 s on). Whether a line carries seconds is asked by the mode and by
!     the mode's character in this program (modetiming.h), and Q65's periods are the operator's choice;
!   - "=" for Q65 (Q65_MARK; Q65_PLAN.md section 9, decision 5: WSJT-X's ":" is FT4's here). modetiming.h's
!     q65_mark is the same character on the program's side;
!   - the message's first 26 characters, as every 77-bit mode's line here;
!   - M, the mark (decision 6): blank for q0, the signal alone; "*" for q1, q2 and q4, the a priori decodes (CQ; my
!     call; both calls and RRR, RR73 or 73); "^" for q3 and q5, the decodes against the list of expected messages;
!   - WSJT-X's own flags behind a blank, as WSJT-X prints them: qX, the count of averaged periods when two or
!     more, "#" for the spare 78th bit.
  logical, save :: program_lines=.false.
! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition C): the second look. What the first look printed of this period is
! kept, and a message the second look reads is printed only when it is not among it.
  integer, parameter :: Q65_SEEN_MAX=100
  character(len=37), save :: seen(Q65_SEEN_MAX)
  integer, save :: nseen=0
  logical, save :: second_look=.false.
! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition E): what the first look read of this period alone - not from the
! averages - is kept with where it was read: the signals to take out of the audio for the look at what lay under
! them. And what that look did, counted for the run (q65_host_taken; the file mode says it).
  integer, parameter :: Q65_OUT_MAX=40
  type :: q65_read
     character(len=37) :: message=' '
     real :: freq=0.,dt=0.
     integer :: flag=0
  end type q65_read
  type(q65_read), save :: got(Q65_OUT_MAX)
  integer, save :: ngot=0
  logical, save :: under_look=.false.
  integer, save :: nlooks=0,ntaken=0,nleft=0,nfound=0
  real, save :: least_db=0.
  character(len=1), parameter :: Q65_MARK='='
! CE3TSK 2026-12-28 (TODO.md 3.-438): THE FIRST LOOK'S SYNC CURVES, for the plot (q65_host_curves). The decoder holds the
! curves of its last search - behind C's look those of the drift search, F Tol wide alone, behind E's those of the audio
! with what was read taken out. The plot is the period's: its curves and their DT are kept as the first look leaves them.
  real, allocatable, save :: first_current(:),first_average(:)
  real, save :: first_df=0.,first_dt=0.
  integer, save :: first_count=0,first_active=0

contains

  subroutine q65_program_lines(on)
    logical, intent(in) :: on
    program_lines=on
  end subroutine q65_program_lines

! the program's line for a decode (the text alone: tested without a decoder, test/fortran/q65_host.f90)
  subroutine q65_program_line(nutc,nsnr,dt,nfreq,decoded,idec,cflags,line)
    integer, intent(in) :: nutc,nsnr,nfreq,idec
    real, intent(in) :: dt
    character(len=37), intent(in) :: decoded
    character(len=4), intent(in) :: cflags
    character(len=60), intent(out) :: line
    character(len=1) :: mark

    mark=' '
    if(idec.eq.1 .or. idec.eq.2 .or. idec.eq.4) mark='*'
    if(idec.eq.3 .or. idec.eq.5) mark='^'
    if(idec.eq.Q65_OPEN_TYPE) mark='*'   ! CE3TSK 2026-12-22 (Q65_PLAN.md 8i, addition X): its pass, type 7, is an a priori pass (q65_open.f90)
    write(line,1000) nutc,nsnr,dt,nfreq,Q65_MARK,decoded(1:26),mark,cflags
1000 format(i6.6,i4,f5.1,i5,1x,a1,1x,a26,a1,1x,a4)
  end subroutine q65_program_line

! CE3TSK 2026-12-14 (Q65_PLAN.md 8h): WITH THE NA VHF CONTEST'S NUMBER (options%contest 1 - Q65 Pileup hands it over)
! the callers' list is the file tsil.3q in the data folder, as WSJT-X's engine host keeps it (lib/q65_host_support.f90,
! load_q65_history and save_q65_history, called by decoder_engine.f90 around the decode): read before the decode and
! handed to the decoder, which expires, records and uses it; written back behind the decode - and behind this
! program's looks C and E, which may record callers too - when the decode did not fail and the file was read (a
! file that could not be read is not overwritten; one that is not there or is empty reads as an empty list). With
! any other number the file is neither read nor written, and the decoder's own list is not used.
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
    integer :: even_count,odd_count,count,status2
    type(q65_options) :: look
    type(q3list) :: callers(Q65_MAX_CALLERS)
    integer :: ncallers,history_status,save_status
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
    history_status=0
    if(options%contest.eq.1) then   ! (8h) WSJT-X's load_q65_history
       call q65_load_callers(trim(data_dir)//'/tsil.3q',callers,ncallers,history_status)
       call dec%set_callers(callers,ncallers)
    endif
    call q65_heard_period(options%utc,options%period,options%mycall)   ! (step 3, A) the period whose messages are kept
    call q65_progress_set(options%qso_progress)   ! (step 3, M5) the QSO's progress - asked on the averages when M5 is on
    call q65_ap_flags_set(options%ap_cq_only,options%pileup)   ! (M5) a priori for CQ alone: no pass of the progress; Q65 Pileup: the 78th bit left free
    nseen=0
    second_look=.false.
    call q65_side_reset()   ! (step 3, D) nothing searched ahead for another decode is kept
    call dec%decode_pcm(q65_decoded,id2,nsamples,options,input_id,status)
    call keep_curves()   ! (2026-12-28) the plot's, before another look writes its own
    ! (step 3, C) once more with the drift search, as the Decode button decodes - unless this already is such a
    ! decode, or the operator's Max Drift is the drift search's own
    if(q65_addition(Q65_ADD_C) .and. status.eq.0 .and. .not.options%repeat .and. options%max_drift.lt.50) then
       look=options
       look%repeat=.true.
       look%max_drift=50
       second_look=.true.
       call q65_side_reset()
       call dec%decode_pcm(q65_decoded,id2,nsamples,look,input_id,status2)
       second_look=.false.
    endif
    ! (step 3, E) what the first look read of this period is taken out of its audio, and what is left is decoded
    ! once more, for what lay under it - not of a repeat
    if(q65_addition(Q65_ADD_E) .and. status.eq.0 .and. .not.options%repeat .and. ngot.gt.0) then
       call look_under(id2,nsamples,options,input_id)
    endif
    ngot=0
    if(options%contest.eq.1 .and. status.eq.0 .and. history_status.eq.0) then   ! (8h) WSJT-X's save_q65_history
       call dec%get_callers(callers,ncallers)
       call q65_save_callers(trim(data_dir)//'/tsil.3q',callers,ncallers,save_status)
    endif
    call dec%get_curves(even_count,odd_count,df,dt,empty_current,empty_average,count)
    ndecoded=dec%decoded
    navg=1000*even_count+odd_count
  end subroutine decode_q65

! CE3TSK 2026-12-02 (step 3, E): the period once more with what was read taken out of it.
! A signal is taken out only when its message comes back from WSJT-X's own generator as it was printed (a call
! shown as <...> does not), with the decoder's own hash tables and codec; one read from the averages was not kept
! (it may not be readable in this period at all), and the second look's (C's, a drifting signal) neither.
! The decode: the same period number and not a repeat - so nothing is counted into the averages a second time and
! every signal is looked for, not the one at the Rx frequency alone. The engine keeps a period's spectra and its
! analytic signal for a repeat: they are another audio's now, and are set aside before the look and after it (a
! repeat of the period that follows decodes the audio as it came).
  subroutine look_under(id2,nsamples,options,input_id)
    integer(c_int16_t), contiguous, intent(in) :: id2(:)
    integer, intent(in) :: nsamples
    type(q65_options), intent(in) :: options
    integer(c_int64_t), intent(in) :: input_id
    integer(c_int16_t), allocatable :: rest(:)
    real, allocatable :: dd(:)
    integer :: npts,nsps,i,itone(85),i3,n3,ichk,iflag,nout,status2
    real :: tstart,f,dt,gone
    character(len=37) :: msg,msgsent

    npts=options%period*12000
    if(size(id2).lt.npts .or. .not.associated(dec%state)) return
    nsps=1800
    if(options%period.eq.30) nsps=3600
    if(options%period.eq.60) nsps=7200
    if(options%period.eq.120) nsps=16000
    if(options%period.eq.300) nsps=41472
    tstart=0.5
    if(options%period.ge.60) tstart=1.0
    allocate(dd(npts))
    dd=id2(1:npts)
    nout=0
    do i=1,ngot
       msg=got(i)%message
       ichk=0
       iflag=got(i)%flag
       i3=-1
       n3=-1
       itone=0
       call genq65_for_state(msg,ichk,msgsent,itone,i3,n3,iflag,dec%knowledge,dec%codec)
       gone=0.
       if(msgsent.eq.got(i)%message .and. i3.ge.0) then
          call q65_take_out(dd,npts,itone,nsps,2**options%submode,got(i)%freq,got(i)%dt,tstart,f,dt,gone)
       endif
       if(gone.gt.0.) then
          nout=nout+1
          if(ntaken.eq.0 .or. gone.lt.least_db) least_db=gone
          ntaken=ntaken+1
       else
          nleft=nleft+1
       endif
    enddo
    if(nout.eq.0) return
    allocate(rest(size(id2)))
    rest=id2
    rest(1:npts)=int(max(-32768.,min(32767.,anint(dd))),c_int16_t)
    nlooks=nlooks+1
    dec%state%spectra_valid=.false.
    dec%state%analytic_valid=.false.
    second_look=.true.
    under_look=.true.
    call q65_side_reset()
    call dec%decode_pcm(q65_decoded,rest,nsamples,options,input_id,status2)
    under_look=.false.
    second_look=.false.
    dec%state%spectra_valid=.false.
    dec%state%analytic_valid=.false.
  end subroutine look_under

! What the looks under what was read did in this run: how many there were, the signals taken out and those left
! in, the least a signal's tones fell by (dB), and the lines found under them.
  subroutine q65_host_taken(looks,taken,left,found,least)
    integer, intent(out) :: looks,taken,left,found
    real, intent(out) :: least
    looks=nlooks
    taken=ntaken
    left=nleft
    found=nfound
    least=least_db
  end subroutine q65_host_taken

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

! CE3TSK 2026-12-28 (TODO.md 3.-438): the decoder's sync curves as they stand, kept for the plot.
  subroutine keep_curves()
    integer :: even_count,odd_count
    real :: empty_current(0),empty_average(0)

    call dec%get_curves(even_count,odd_count,first_df,first_dt,empty_current,empty_average,first_count)
    if(allocated(first_current)) deallocate(first_current,first_average)
    allocate(first_current(first_count),first_average(first_count))
    call dec%get_curves(even_count,odd_count,first_df,first_dt,first_current,first_average,first_count,first_active)
  end subroutine keep_curves

! CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): THE SYNC CURVES, for the program's Wide Graph (its plot "Q65_Sync").
! DERIVED FROM WSJT-X 3.3.0-beta11's write_q65_curves (lib/q65_host_support.f90), value for value and in WSJT-X's
! format, so that a file written here is one WSJT-X's own plotter draws: the first line holds the DT of the best
! sync and the lowest and the highest value of the averaged curve; then, for every bin of the decoder's spectra
! between the search range's two ends, the frequency, the AVERAGED sequence's sync (WSJT-X draws it red; all
! nought until two periods are in the average) and THIS period's (orange) - each above its own lowest value in the
! range, times 0.4. WSJT-X's routine also sends the values to its streaming program; that is not taken over.
! nrows: the bins written; nought - and no file touched - when the decoder has no curve (it was not entered yet,
! or the range holds no bin) or the file cannot be written.
! (2026-12-28) The curves are the ones keep_curves kept behind the period's first look.
  subroutine q65_host_curves(low_frequency,high_frequency,filename,nrows)
    integer, intent(in) :: low_frequency,high_frequency
    character(len=*), intent(in) :: filename
    integer, intent(out) :: nrows
    real, allocatable :: current(:),average(:)
    real :: df,dt,y0,y0_average,g_average
    integer :: count,i1,i2,i,unit,status,active_count

    nrows=0
    count=first_count
    df=first_df
    dt=first_dt
    active_count=first_active
    if(count<=0.or.df<=0) return
    current=first_current
    average=first_average
    i1=max(1,nint(low_frequency/df))
    i2=min(count,int(high_frequency/df))
    if(i2<i1) return
    y0=minval(current(i1:i2))
    y0_average=minval(average(i1:i2))
    g_average=0
    if(active_count>=2) g_average=0.4
    open(newunit=unit,file=filename,status='replace',iostat=status)
    if(status/=0) return
    write(unit,1000) dt,g_average*minval(average),g_average*maxval(average)
    do i=i1,i2
       write(unit,1000) i*df,g_average*(average(i)-y0_average),0.4*(current(i)-y0)
    enddo
1000 format(f10.3,2f15.6)
    close(unit)
    nrows=i2-i1+1
  end subroutine q65_host_curves

! everything the decoder keeps between periods forgotten: the averages, the kept spectra, the history
  subroutine q65_host_reset()
    call dec%reset()
    call q65_heard_clear()   ! (step 3, A) and who was heard where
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
    character(len=60) :: line

    if(.false.) display_utc=nint(snr1)          !the sync's strength: WSJT-X writes it to decoded.txt, not to the line
    ! (X) a decode of the pass "CQ <any word> DxCall DxGrid" is a CQ of his, or it is no line: not printed, not kept
    ! (2026-12-24, the review of c18cf2a: the decoder takes such a decode back where it is made - q65_open_read -
    ! so that its ladder goes on; this is the second question, of the text, for what should not come this far)
    if(idec.eq.Q65_OPEN_TYPE) then
       if(.not.q65_open_fits(decoded)) return
    endif
    ! (step 3, C) the second look prints what the first did not; the first look's messages are kept for that
    if(idec.ge.0) then
       ! (2026-12-27, N) and the NA VHF Contest's second look, a decode of its own for every place, prints again what the
       ! period has given already when two places lie beside one signal - with N there are more places: said once
       if(second_look .or. q65_addition(Q65_ADD_N)) then
          if(any(seen(1:nseen).eq.decoded)) return
       endif
       if(nseen.lt.Q65_SEEN_MAX) then
          nseen=nseen+1
          seen(nseen)=decoded
       endif
    endif
    ! (step 3, E) what the first look reads of this period alone is kept with where it was read; what the look
    ! under it prints is counted
    if(idec.ge.0 .and. .not.second_look .and. nused.lt.2 .and. ngot.lt.Q65_OUT_MAX) then
       ngot=ngot+1
       got(ngot)%message=decoded
       got(ngot)%freq=freq
       got(ngot)%dt=dt
       got(ngot)%flag=iflagdec
    endif
    if(idec.ge.0 .and. under_look) nfound=nfound+1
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

    if(program_lines) then
       call q65_program_line(nutc,nsnr,dt,nint(freq),decoded,idec,cflags,line)
       write(*,'(a)') trim(line)
       call flush(6)
    else if(ntrperiod.lt.60) then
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
    if(idec.ge.0) call q65_heard_note(decoded,nint(freq))   ! (step 3, A) its sender is kept with where he was heard - when A is on
  end subroutine q65_decoded

end module q65_host
