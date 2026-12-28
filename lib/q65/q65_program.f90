! CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65 in the running program - what stands between the block the program
! and its decoder process share (commons.h, jt9com.f90) and the Q65 decoder's host (decode_q65.f90).
!
! The program hands a period over as every mode's: the audio in the block's id2, the settings in its parameter
! block, nmode 66. jt9a.f90 calls q65_program_audio with the block's audio and decoder.f90 calls q65_program where
! its modes branch. DERIVED FROM WSJT-X 3.3.0-beta11's lib/decoder_engine.f90: params_to_request (which field is
! which option), engine_host_decode_request (the averages cleared first when Clear Avg asks; the samples received,
! and nothing behind them) and engine_host_decode (a repeat of a period is the Decode button's).
!
! WHAT IS OURS, and not WSJT-X's:
!   1. THE LINE is this program's (decode_q65.f90, q65_program_line): hhmmss at every period, the mode's character
!      "=", the message in 26 columns, the mark in the column every mode's mark stands in, WSJT-X's "qXN" behind it.
!   2. THE AUDIO IS KEPT HERE. The program copies the whole block when a period ends and only the settings when
!      Decode is pressed again - and by then its count of samples (kin) is the NEXT period's, which is being
!      received. So a period's audio and its count are taken once, when it is new (newdat), and a repeat decodes
!      what was kept.
!   3. A REPEAT is any decode of audio that is not new - the Decode button and "decode again" alike - as long as
!      the period's length and the sub-mode are those it was first decoded with: the period is not counted into
!      the averages a second time. With another length or sub-mode the decoder begins afresh, and so does the
!      period's number.
!   4. FORGOTTEN on a band change and when the mode was another one at the last decode (q65_program_forget, asked
!      by decoder.f90 where it empties the hash tables and the hint lists): the averages, the kept spectra, the
!      history of decodes by frequency. WSJT-X keeps them until Clear Avg is pressed.
!   5. A PERIOD THE HOST REFUSES (an option out of its range - decode_q65.f90) is said in the window, as this
!      program's decoders say what they cannot do: a line with the mark "d". The program does not send such a
!      setting; a line is better than a period that silently gives nothing.
!   6. THE LAST LINE is this program's "<DecodeFinished>" with its four fields - nought in the first three, which
!      are FT8's and FT4's - and behind them "<q65avg>": 1000 x the even periods + the odd periods that are in the
!      averages (WSJT-X's third number), for the two counts beside Clear Avg; and "<q65dec>", the messages printed
!      (WSJT-X's second).
!   7. (step 1b) THE SYNC CURVES go to "red.dat" in the program's temporary folder after every decode that was
!      entered, as WSJT-X's decoder process writes them (decode_q65.f90, q65_host_curves): the Wide Graph's plot
!      "Q65_Sync" reads the file when the decode has ended.
!   8. (2026-12-03) THE THREADS. Decode > Q65 decoding > Threads is the block's nq65threads: the fine search side
!      by side (this program's addition D, q65_side.f90) on that many threads - 0, Auto, the
!      machine's processors up to eight and beyond that half of them; 1 one search after the other, as WSJT-X makes them and with
!      that addition not set. The lines are the same at every count; the time a period takes is not.
!   9. (2026-12-14, Q65_PLAN.md 8h) PILEUP. Decode > Q65 decoding > Pileup is the block's lq65pileup: the decoder is
!      told what WSJT-X's Pileup tells it, the NA VHF contest's number and the Pileup bit (nexp_decode 1 + 128) -
!      the callers' list (kept in tsil.3q by the host, decode_q65.f90), the list decode of all each caller can
!      send, the 78th bit left open in the a priori pass for both calls, the second pass at 60A. Off, no contest
!      and no Pileup, as before. And (the operator, 2026-12-14: "Yes, P goes" - decision 36's addition P, measured
!      first in file mode) while Pileup is on the decoder makes the a priori pass for my call with that bit open too
!      (q65_additions.f90, P): a caller never heard whose first call carries the flag; and (the review of 8h, finding
!      4) its a priori pass for a CQ expects the Pileup DX's plain CQ (Q). Off, neither is set - they do nothing
!      outside Pileup in any case (test/decode/q65add2.sh rows 62 and 64).
!  10. (2026-12-27, Q65_PLAN.md 8u) THE FAST ROUTINES (F, q65_fast.f90): four of the decoder's routines with the same
!      arithmetic laid out for the processor - the same lines, sooner. On unless the block's lq65fast is off: the
!      settings file's Q65Fast=false under [Common], for which the program has no control.
!  11. (2026-12-27, Q65_PLAN.md 8x; the operator: "let's create presets for it") THE PRESET. Decode > Q65 decoding >
!      Presets is the block's nq65add: the sum of the additions the preset switches on (q65preset.h), as the file
!      mode's add= takes them. D, P and Q are not a preset's: the threads and Pileup set them (items 8 and 9), whatever
!      the sum says. None is WSJT-X's decoder.
! Tests: test/q65_wiring.sh (the fields, one by one), tools/ui-check/q65rx.sh (the program's lines against the
! file mode's for the same recordings)
module q65_program_mod

  use, intrinsic :: iso_c_binding, only: c_int16_t,c_int64_t,c_short
  use q65_host, only: decode_q65,q65_options,q65_option_problem,q65_host_reset,q65_host_clear_averages,   &
       q65_program_lines,q65_host_curves,Q65_OPTION_REFUSED
  use prog_args, only: temp_dir
  use q65_additions, only: q65_additions_set,Q65_ADD_D,Q65_ADD_P,Q65_ADD_Q,Q65_ADD_ALL
  use q65_side, only: q65_side_threads
  use q65_fast, only: q65_fast_set

  implicit none
  private
  public :: q65_program_audio,q65_program,q65_program_forget,q65_program_options,q65_program_threads

  integer, parameter, public :: Q65_PROGRAM_MAX_THREADS=24   !the menu's highest count (q65mode.h max_threads)

  integer, parameter :: NQ65MAX=300*12000         !the longest period's samples
  integer(c_int16_t), allocatable, save :: audio(:)
  integer, save :: nkept=0                        !the samples of the period that is kept
  integer(c_int64_t), save :: period_id=0         !another number for every period
  integer, save :: last_period=0,last_submode=-1  !what the kept period was first decoded with

contains

! A new period's audio, out of the block: its first kin samples, and nothing behind them (what stands there in
! the block is an earlier period's).
  subroutine q65_program_audio(id2,kin,newdat)
    integer(c_short), intent(in) :: id2(NQ65MAX)
    integer, intent(in) :: kin
    logical, intent(in) :: newdat

    if(.not.allocated(audio)) then
       allocate(audio(NQ65MAX))
       audio=0
       nkept=0
    endif
    if(.not.newdat) return
    nkept=max(0,min(kin,NQ65MAX))
    if(nkept.gt.0) audio(1:nkept)=id2(1:nkept)
    if(nkept.lt.NQ65MAX) audio(nkept+1:NQ65MAX)=0
    period_id=period_id+1
    last_period=0                                 !a new period: its first decode is no repeat
    last_submode=-1
  end subroutine q65_program_audio

! everything the decoder keeps between periods, forgotten
  subroutine q65_program_forget()
    call q65_host_reset()
    last_period=0
    last_submode=-1
  end subroutine q65_program_forget

! The parameter block's fields as the decoder's options - WSJT-X's params_to_request, field for field, with the
! names this program's block has (commons.h). No contest in Q65 here (Q65_PLAN.md, decisions 7, 8) - but Pileup
! (8h, decisions 32 and 33) is WSJT-X's special activity Q65_PILEUP, which hands the decoder the NA VHF contest's
! number and the Pileup bit: contest 1 and pileup while lpileup is on, 0 and off while it is not.
  subroutine q65_program_options(nutc,ntrperiod,nsubmode,nfqso,ntol,nfa,nfb,ndepth,maxdrift,nqsoprogress,   &
       laverage,lautoclear,lsingle,leme,lcqonly,lpileup,mycall,hiscall,hisgrid,options)
    integer, intent(in) :: nutc,ntrperiod,nsubmode,nfqso,ntol,nfa,nfb,ndepth,maxdrift,nqsoprogress
    logical, intent(in) :: laverage,lautoclear,lsingle,leme,lcqonly,lpileup
    character(len=12), intent(in) :: mycall,hiscall
    character(len=6), intent(in) :: hisgrid
    type(q65_options), intent(out) :: options

    options%utc=nutc
    options%period=ntrperiod
    options%submode=nsubmode
    options%receive_frequency=nfqso
    options%tolerance=ntol
    options%low_frequency=nfa
    options%high_frequency=min(nfb,5000)
    options%effort=iand(ndepth,3)
    options%max_drift=maxdrift
    options%qso_progress=nqsoprogress
    options%contest=0
    if(lpileup) options%contest=1
    options%average=laverage
    options%auto_clear=lautoclear
    options%single_decode=lsingle
    options%eme=leme
    options%pileup=lpileup
    options%ap_cq_only=lcqonly
    options%now=time()
    options%mycall=mycall
    options%hiscall=hiscall
    options%hisgrid=hisgrid
    options%repeat=.false.
  end subroutine q65_program_options

! Decode > Q65 decoding > Threads, as the block carries it: 1 - one search after the other, D not set; any other
! count - the fine search side by side (D) on that many threads, 0 for Auto
! (q65_side.f90, threads_wanted). What is no count of the menu's is Auto. (2026-12-14) And P while Pileup is on (item 9).
! (2026-12-27) And the preset's additions, nadd (item 11): every one but the three this routine sets itself.
  subroutine q65_program_threads(nthreads,lpileup,nadd)
    integer, intent(in) :: nthreads,nadd
    logical, intent(in) :: lpileup
    integer :: n,p

    n=nthreads
    if(n.lt.0 .or. n.gt.Q65_PROGRAM_MAX_THREADS) n=0
    p=iand(max(nadd,0),Q65_ADD_ALL-Q65_ADD_D-Q65_ADD_P-Q65_ADD_Q)
    if(lpileup) p=p+Q65_ADD_P+Q65_ADD_Q   ! (the review of 8h, finding 4) and Q: Pileup's CQ pass for a plain CQ
    if(n.eq.1) then
       call q65_additions_set(p)
    else
       call q65_additions_set(Q65_ADD_D+p)
    endif
    call q65_side_threads(n)
  end subroutine q65_program_threads

! One decode asked by the program: the lines, and the line that ends them.
  subroutine q65_program(nutc,ntrperiod,nsubmode,nfqso,ntol,nfa,nfb,ndepth,maxdrift,nqsoprogress,   &
       laverage,lautoclear,lsingle,leme,lcqonly,lclearavg,newdat,nthreads,lpileup,lfast,nadd,mycall,hiscall,hisgrid)
    !$ use omp_lib
    integer, intent(in) :: nutc,ntrperiod,nsubmode,nfqso,ntol,nfa,nfb,ndepth,maxdrift,nqsoprogress,nthreads,nadd
    logical, intent(in) :: laverage,lautoclear,lsingle,leme,lcqonly,lclearavg,newdat,lpileup,lfast
    character(len=12), intent(in) :: mycall,hiscall
    character(len=6), intent(in) :: hisgrid
    type(q65_options) :: options
    integer :: ndecoded,navg,status,npts,nvalid,ncurve
    character(len=24) :: field
    character(len=48) :: limit
    character(len=40) :: said
    real(8) :: t0,seconds

    t0=0.d0
    seconds=0.d0
    !$ t0=omp_get_wtime()
    call q65_program_options(nutc,ntrperiod,nsubmode,nfqso,ntol,nfa,nfb,ndepth,maxdrift,nqsoprogress,   &
         laverage,lautoclear,lsingle,leme,lcqonly,lpileup,mycall,hiscall,hisgrid,options)
    call q65_program_threads(nthreads,lpileup,nadd)
    call q65_fast_set(merge(1,0,lfast))
    ndecoded=0
    navg=0
    status=0
    call q65_option_problem(options,field,limit)
    if(field.ne.' ') then
       said='Q65 refused: '//field
       write(*,1020) nutc,said,'d'
1020   format(i6.6,2x,a40,1x,a1)
    else
       if(.not.allocated(audio)) then
          allocate(audio(NQ65MAX))
          audio=0
          nkept=0
       endif
       if(lclearavg) call q65_host_clear_averages()
       options%repeat=(.not.newdat) .and. ntrperiod.eq.last_period .and. nsubmode.eq.last_submode
       if(.not.newdat .and. .not.options%repeat) period_id=period_id+1   !the kept audio at another length or sub-mode
       last_period=ntrperiod
       last_submode=nsubmode
       npts=ntrperiod*12000
       nvalid=min(nkept,npts)
       call q65_program_lines(.true.)
       call decode_q65(audio(1:npts),nvalid,options,period_id,ndecoded,navg,status)
       call q65_program_lines(.false.)
       if(status.ne.0) ndecoded=0
       if(status.eq.0) call q65_host_curves(options%low_frequency,options%high_frequency,trim(temp_dir)//'/red.dat',ncurve)
    endif
    !$ seconds=omp_get_wtime()-t0
    write(*,1010) 0.0,0,0,seconds,navg,ndecoded
1010 format('<DecodeFinished><avexdt>',f6.2,'<ncand>',i5,'<rxm>',i3,'<rxs>',f7.2,'<q65avg>',i9,'<q65dec>',i5)
    call flush(6)
  end subroutine q65_program

end module q65_program_mod
