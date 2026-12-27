! CE3TSK 2026-12-01 (Q65_PLAN.md step 0): file mode for Q65 - jtdxjt9 --q65 file1.wav [file2.wav ...].
!
! The measuring instrument of the Q65 work, and the twin of WSJT-X 3.3.0-beta11's jt9 --q65: every file is one
! recorded T/R period, handed to the decoder as WSJT-X's own decoder process hands it over, and the lines are
! WSJT-X's (lib/q65/decode_q65.f90 says what they are). After each file a line
!     <DecodeFinished>   0 <messages> <1000 x even periods + odd periods in the averages>
! as WSJT-X prints it. The files of one run are decoded by ONE decoder, in the order given: with averaging on
! (-d 17, 18, 19 or -0 avg) a run of files of the same sequence averages, as periods on the air do.
!
!   --q65                 this mode
!   -p SECONDS            the T/R period: 15 30 60 120 300 (default 60, WSJT-X's) - seconds in this mode
!   -b LETTER             the sub-mode, A to E, and F at a period of 120 s (default A)
!   -f HERTZ              the receive frequency (default 1500)
!   -i HERTZ              F Tol (default 10, what WSJT-X's jt9 takes when its -F is not given). Give it as -i: no
!                         long option that takes a value works (lib/options.f90, see lib/msk144/msk144_files.f90)
!   -L HERTZ  -H HERTZ    the range that is searched for signals (default 0 to 5000, what this program's Wide Graph
!                         can hand over; WSJT-X's jt9 takes 200 to 4000 when not told - give both programs the same)
!   -d DEPTH              1 Fast, 2 Normal, 3 Deep (default 1); as in WSJT-X 16 more is "Enable averaging" and 128
!                         more "Auto Clear Avg after decode" (-d 19: Deep with averaging)
!   -c CALL  -x CALL  -g GRID   my call, the DX call and its grid (blank when not given; WSJT-X's jt9 takes K1ABC
!                         for my call when not told). The DX call is what the list decode (q3) is made of.
!   -0 LIST               the mode's other settings, KEY=VALUE separated by commas; a key alone is KEY=1:
!        qso=N            the QSO progress, 0 to 5 (0 calling CQ ... 5 signing off): which a priori passes are tried
!        drift=N          Max Drift, 0 to 50 (default 0; WSJT-X's jt9 cannot be told and takes 0)
!        single           Single decode: the target signal alone, no other signals of the period
!        avg              Enable averaging (-d's 16)
!        autoclear        Auto Clear Avg after decode (-d's 128)
!        eme=0|1          Decode after EME delay: the start of the signal is looked for up to 5.5 s late and not 1 s.
!                         Not given: on for a period of 60 s and off otherwise - what WSJT-X's jt9 does
!        pileup           Q65 Pileup: the spare 78th bit is not taken for known in the a priori passes
!        contest=N        (2026-12-14, Q65_PLAN.md 8h) WSJT-X's contest number, 0 to 7 (default 0; WSJT-X's jt9 takes
!                         -X's low three bits). With 1, the NA VHF contest's, the callers' list is kept in tsil.3q in
!                         the data folder (-a; the working folder when not given) from file to file and from run to
!                         run, and the list decode is made of it - WSJT-X's jt9 -X 1. Q65 Pileup is contest=1,pileup:
!                         jt9 -X 129. Delete the file for a run that begins with no callers
!        cqonly           a priori "CQ" only (the program hands it over when nothing was transmitted for a while)
!        again            each file is decoded a second time as the Decode button decodes it: Deep, the target alone,
!                         the period's spectra kept and the period not counted into the average a second time
!        add=N            (Q65_PLAN.md step 3) this program's additions to WSJT-X's decoder, a sum of: 1 the list decode
!                         at every signal of the period (B); 2 against the list of the station last heard at that
!                         signal's frequency in this run (A, which asks for B); 4 a second look at each period with
!                         the drift search (C); 8 the fine search side by side, in threads (D: the same lines,
!                         sooner); 16 what a period's first look read is taken out of its audio and the rest is
!                         decoded once more (E: with it the run ends with a line on the error output - the looks,
!                         the signals taken out and left in, the least their tones fell by, the lines found under
!                         them); 32 the fine search steps a quarter of a tone bin in frequency, not a half (M2:
!                         Deep, and Normal with Deep's five steps); 64 a time step whose level stands apart from
!                         the period's is brought to it - against static crashes, pulses and a receiver's
!                         gain steps; a period without a disturbance is not touched (M1: with it the run ends
!                         with a line on the error output - the time steps and the symbols it scaled); 128 on
!                         the averaged spectra the a priori passes of the QSO's progress (qso=N) are tried as well
!                         (M5); 256 where a single period's first step read nothing it is made again with the
!                         period's beginning taken for not received - a station that began late (H); 512 in Q65
!                         Pileup the a priori pass "my call ? ?" with the 78th bit, the flag, left open (P); 1024 in
!                         Q65 Pileup the a priori CQ pass for a plain CQ, as the Pileup DX calls, not "CQ TEST" (Q);
!                         2048 the fine search sees the whole audio, not what lies below 3000 Hz alone (W); 4096
!                         where a single period's first step read nothing its own decode is made again with the
!                         tone taken one and a half tones higher, lower, three higher, three lower (T: with it the
!                         run ends with a line on the error output - the steps that came to it, the decodes made
!                         and what they read); 8192 a station read calling a CQ with a word has that CQ as one
!                         message more of his list - the DX call's, and with A the station's last heard at a
!                         signal (K: a line at the run's end - the lists that got one); 16384 with a DX call set
!                         and no QSO further on than our call of him, one a priori pass more: his CQ whatever
!                         its word - a CQ's first field, his call and his locator known, the word open (X:
!                         decodes of it are marked q7; a line at the run's end - the times the ladder was
!                         given the pass); 32768 more signals of the period searched, behind WSJT-X's own list:
!                         every peak of the sync curve, and one that stands out of its own 250 Hz to either side
!                         where the band is louder elsewhere (N, to be used with W; a line at the run's end - the
!                         walks made longer, the signals added, and those by their own surroundings alone).
!                         Not given, or 0: none - WSJT-X's decoder as it is
!        threads=N        D's threads, 1 to 32 (1: nothing is searched ahead); not given, or 0: Auto - the machine's
!                         processors up to eight, beyond that half of them. With D the run ends with a line on the error output: how often searches were made
!                         ahead, how many, how many of them the ladder used and how many it was refused - and, at
!                         its end, how many were stopped on the way because the ladder was not going to ask
!        sidetest=K       a test's (test/decode/q65add.sh): 1 to 17 - every search D makes ahead is recorded with
!                         its K-th input changed, and not one of them may be used; 99 - every search the ladder
!                         takes is compared with WSJT-X's own, made in its place (the last two counts of the line)
!        fast=0|1         (2026-12-26, Q65_PLAN.md 8s; lib/q65/q65_fast.f90) F: the belief propagation, the list
!                         search, the search for the sync symbols and the fine search's percentile with the same
!                         arithmetic in the same order, laid out for the processor - the same lines, sooner; with D
!                         the list search in D's threads. No addition, and no bit of add=. ON when not given
!                         (2026-12-27); 0: WSJT-X's own routines. On a processor neither x86-64 nor 64-bit ARM it is
!                         off whatever is asked. Given by name - fast=1 - the run ends with a line on the error
!                         output: how many of each of the four were made F's way, the most threads a list search was
!                         shared out over - and, for the test below, how many of each were made both ways and how
!                         many were not the same
!        fasttest=K       a test's (test/decode/q65add2.sh), where F is on: 1 - each of the four is made both ways
!                         from the same input and compared bit for bit, and the original's result stands (the
!                         line's last counts: compared, and not the same); 2 to 6 - the same with F's result of one
!                         of them spoilt by its last bit before it is compared (2 the belief propagation, 3 the list
!                         search, 4 the search for the sync symbols, 5 the percentile, 6 the attempts): each counted
!
! The file: 12000 Hz, 16 bit, mono. It is read as WSJT-X's jt9 reads it - in blocks of 3456 samples, as many whole
! blocks as the period holds (a period of 30 s: 104 blocks, 359424 samples; the last 576 are left at zero), and a
! file that ends before that gives WSJT-X's own line " EOF on input file <name>" and is decoded with what it holds
! (a file that holds fewer samples than its header says - a recording that was cut off - too: what is there is
! counted from the file's length, not believed from the header).
! This is on purpose and unlike lib/msk144/msk144_files.f90, which reads every sample: here the two programs are
! compared line for line, and the last bits of a sum decide a marginal decode.
! The UTC is taken from the name as WSJT-X takes it: six digits before ".wav" are hhmmss, else "_" and four digits
! are hhmm (WSJT-X's simulator writes 000000_0001.wav ...: 00:01, 00:02 ...); the sequence, even or odd, follows
! from it.
!
! CE3TSK 2026-12-01 (TODO.md 3.-325, the review of step 0) - what is not decoded, and what is said:
!   a period with an option the decoder is not written for (lib/q65/decode_q65.f90, q65_option_problem: a depth
!   whose two low bits are nought - -d 4, -d 16 -, a range whose low end is not below its high end, a receive
!   frequency above 5000 Hz, a time in the file's name that does not exist - 00:60) is REFUSED, with WSJT-X's two
!   lines:
!       <DecodeRejected> status=invalid operation=decode mode=66 input=<n> analysis=<n> attempt=1
!       <DecodeFinished>   0   0        0
!   n the file's place on the command line; and on the error output which option it was and what it may be. The
!   averages are left as they were, and "again" does not try such a period a second time.
!   A file that cannot be used is passed over with a line, and the run goes on with the next: one that cannot be
!   opened, one that is no wav file, one that is not 12000 Hz, not 16 bit or not mono. (A stereo file was read as
!   if its two channels were one signal at twice the length - nothing decoded, nothing said; a file that was not
!   there ended the program with gfortran's "Fortran runtime error" and a backtrace.) WSJT-X's jt9 ends its whole
!   run at such a file, status 2.

subroutine q65_files(offset,nfiles,ntrperiod,nsubmode,ndepth,nrxfreq,ntol,nfa,nfb,mycall,hiscall,hisgrid,csettings)

  use readwav
  use, intrinsic :: iso_c_binding, only: c_int16_t,c_int64_t
  use q65_host, only: decode_q65,q65_options,q65_option_problem,Q65_OPTION_REFUSED
  use q65_additions, only: q65_addition,Q65_ADD_D   ! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition D)
  use q65_side, only: q65_side_counts
  use q65_side, only: q65_side_stopped
  use q65_host, only: q65_host_taken   ! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition E)
  use q65_additions, only: Q65_ADD_E
  use q65_additions, only: Q65_ADD_H,Q65_ADD_M5,q65_tally_get   ! CE3TSK 2026-12-03 (the review of 818104d): what H and M5 did, said at the end
  use q65_additions, only: Q65_ADD_M1,q65_scaled_counts   ! CE3TSK 2026-12-04 (M1's second form): what M1 scaled, said at the end
  use q65_additions, only: Q65_ADD_T,Q65_ADD_K,Q65_ADD_X,Q65_ADD_N,Q65_T_MAX   ! CE3TSK 2026-12-22 (Q65_PLAN.md 8i): what T, K and X did, said at the end
  use q65_additions, only: Q65_ADD_B   ! CE3TSK 2026-12-24 (TODO.md 3.-417): what B's step read a second time, said at the end
  use q65_fast, only: q65_fast_tries_threads,q65_fast_answers   ! CE3TSK 2026-12-27 (Q65_PLAN.md 8v)
  use q65_fast, only: q65_fast_set,q65_fast_reported   ! CE3TSK 2026-12-27 (Q65_PLAN.md 8u): F is on unless fast=0 is given
  use q65_fast, only: q65_fast_asked,q65_fast_on,q65_fast_counts,q65_fast_threads_most,Q65_F_KINDS   ! CE3TSK 2026-12-26 (Q65_PLAN.md 8s): what F made its way, said at the end

  implicit none
  integer, parameter :: NBLK=3456            !WSJT-X's WAV_BLOCK_SAMPLES
  integer, intent(in) :: offset,nfiles,ntrperiod,nsubmode,ndepth,nrxfreq,ntol,nfa,nfb
  character(len=12), intent(in) :: mycall,hiscall
  character(len=6), intent(in) :: hisgrid
  character(len=*), intent(in) :: csettings
  type(wav_header) wav
  type(q65_options) :: opt
  integer(c_int16_t), allocatable :: id2(:)
  character(len=500) :: infile
  integer :: iarg,arglen,nutc,npts,nblocks,iblk,k0,k,nread,navail,nvalid,ndecoded,navg,status,neme,ipos,isize
  integer :: ioswav,nbatch,nmade,nused,nrefused,ncompared,ndiffer
  integer :: nlooks,ntaken,nleft,nfound,nstopped
  integer :: ntally(Q65_T_MAX)
  integer :: nagc(2)
  integer :: nfast(Q65_F_KINDS),nfboth(Q65_F_KINDS),nfdiffer(Q65_F_KINDS)
  real :: least
  intrinsic :: time
  logical :: lagain,lseconds,lok

  if(ntrperiod.ne.15 .and. ntrperiod.ne.30 .and. ntrperiod.ne.60 .and. ntrperiod.ne.120 .and. ntrperiod.ne.300) then
     print*,'q65_files: the T/R period (-p) is in seconds here, 15 30 60 120 or 300 - got',ntrperiod
     return
  endif
! CE3TSK 2026-12-01 (Q65_PLAN.md step 2): and F at 120 s - WSJT-X's sixth sub-mode, which its main window and this
! program's offer at that period alone. The file mode refused it, so what the program receives and sends as
! Q65-120F could not be read here (test/decode/q65tx.sh found it).
  if(nsubmode.lt.0 .or. nsubmode.gt.5 .or. (nsubmode.eq.5 .and. ntrperiod.ne.120)) then
     print*,'q65_files: the sub-mode (-b) is A to E, and F at a period of 120 s'
     return
  endif

  opt%period=ntrperiod
  opt%submode=nsubmode
  opt%receive_frequency=nrxfreq
  opt%tolerance=min(ntol,1000)
  opt%low_frequency=nfa
  opt%high_frequency=min(nfb,5000)
  opt%effort=iand(ndepth,3)
  opt%average=iand(ndepth,16).ne.0
  opt%auto_clear=iand(ndepth,128).ne.0
  opt%mycall=mycall
  opt%hiscall=hiscall
  opt%hisgrid=hisgrid
  neme=-1
  lagain=.false.
  call q65_fast_set(1)   ! CE3TSK 2026-12-27 (Q65_PLAN.md 8u): F is on by default; fast=0 among the settings takes it away
  call q65_settings(csettings,opt,neme,lagain,lok)
  if(.not.lok) return
  opt%eme=ntrperiod.eq.60
  if(neme.ge.0) opt%eme=neme.ne.0

  npts=ntrperiod*12000
  nblocks=npts/NBLK
  allocate(id2(npts))

  do iarg=offset+1,offset+nfiles
     call get_command_argument(iarg,infile,arglen)
     if(arglen.gt.len(infile)) then
        print*,'q65_files: argument',iarg-offset,' is longer than ',len(infile),' characters - skipped'; cycle
     endif
     call wav%read(infile,ioswav)
     if(ioswav.eq.1) then
        print*,'q65_files: ',trim(infile),' cannot be opened - skipped'; cycle
     endif
     if(ioswav.ne.0) then
        print*,'q65_files: ',trim(infile),' is not a wav file - skipped'; cycle
     endif
     if(wav%audio_format%num_channels.ne.1) then
        print*,'q65_files: ',trim(infile),' is not mono - skipped'
        close(unit=wav%lun); cycle
     endif
     if(wav%audio_format%sample_rate.ne.12000) then
        print*,'q65_files: ',trim(infile),' is not 12000 Hz - skipped'
        close(unit=wav%lun); cycle
     endif
     if(wav%audio_format%bits_per_sample.ne.16) then
        print*,'q65_files: ',trim(infile),' is not 16 bit - skipped'
        close(unit=wav%lun); cycle
     endif
     inquire(unit=wav%lun,pos=ipos,size=isize)             !where the samples begin, and how long the file is
     navail=max(0,min(wav%data_size/2,(isize-ipos+1)/2))
     id2=0
     nvalid=0
     do iblk=1,nblocks
        k0=(iblk-1)*NBLK
        k=min(iblk*NBLK,npts)
        nread=max(0,min(k-k0,navail-k0))
        if(nread.gt.0) read(unit=wav%lun) id2(k0+1:k0+nread)
        if(nread.eq.0) then
           print*,'EOF on input file ',trim(infile)
           exit
        endif
        nvalid=k0+nread
        if(nread.lt.k-k0) then
           print*,'EOF on input file ',trim(infile)
           exit
        endif
     enddo
     close(unit=wav%lun)

     call q65_wav_utc(infile,nutc,lseconds)
     if(.not.lseconds) nutc=100*nutc

     opt%utc=nutc
     opt%now=time()
     opt%repeat=.false.
     call decode_q65(id2,nvalid,opt,int(iarg-offset,c_int64_t),ndecoded,navg,status)
     if(status.eq.Q65_OPTION_REFUSED) call refused(iarg-offset)
     write(*,1002) 0,ndecodes_or_none(status,ndecoded),navg
1002 format('<DecodeFinished>',2i4,i9)
     call flush(6)
     if(lagain .and. status.ne.Q65_OPTION_REFUSED) then
        opt%repeat=.true.
        call decode_q65(id2,nvalid,opt,int(iarg-offset,c_int64_t),ndecoded,navg,status)
        write(*,1002) 0,ndecodes_or_none(status,ndecoded),navg
        call flush(6)
     endif
  enddo

  ! CE3TSK 2026-12-02 (step 3, D): what was searched ahead, for the tests - said with D on, and whenever anything
  ! was searched ahead at all
  call q65_side_counts(nbatch,nmade,nused,nrefused,ncompared,ndiffer)
  call q65_side_stopped(nstopped)
  if(q65_addition(Q65_ADD_D) .or. nbatch.gt.0) write(0,'(7(a,i0),a)')                                          &
       'q65_files: side by side - searched ahead ',nbatch,' times, ',nmade,' searches, ',nused,' used, ',     &
       nrefused,' refused, ',ncompared,' compared with WSJT-X''s own, ',ndiffer,'; ',nstopped,' stopped'
  ! CE3TSK 2026-12-02 (step 3, E): what was taken out, for the tests - said with E on, and whenever a look was taken
  call q65_host_taken(nlooks,ntaken,nleft,nfound,least)
  if(q65_addition(Q65_ADD_E) .or. nlooks.gt.0) write(0,'(5(a,i0))')                                              &
       'q65_files: taken out - ',nlooks,' looks under what was read, ',ntaken,' signals taken out, ',nleft,      &
       ' left in, the least by ',int(least),' dB, lines found under them ',nfound
  ! CE3TSK 2026-12-03 (the review of 818104d, R7): what H and M5 did, for the tests - said with H or M5 on
  call q65_tally_get(ntally)
  if(q65_addition(Q65_ADD_H)) write(0,'(4(a,i0),a)')                                                           &
       'q65_files: began late - ',ntally(1),' first steps came to it, ',ntally(2),' of them once more and left out, ', &
       ntally(3),' passes made, ',ntally(4),' read'
  if(q65_addition(Q65_ADD_M5)) write(0,'(4(a,i0),a)')                                                          &
       'q65_files: on the averages - ',ntally(5),' averages came to it, ',ntally(6),' of them once more and left out, ', &
       ntally(7),' passes made, ',ntally(8),' read'
  ! CE3TSK 2026-12-22 (Q65_PLAN.md 8i): what T, K and X did, for the tests - each said with its addition on
  if(q65_addition(Q65_ADD_T)) write(0,'(4(a,i0),a)')                                                           &
       'q65_files: the tone''s place - ',ntally(9),' first steps came to it, ',ntally(10),' of them once more and left out, ', &
       ntally(11),' decodes made, ',ntally(12),' read'
  if(q65_addition(Q65_ADD_X)) write(0,'(a,i0,a)')                                                             &
       'q65_files: his CQ whatever its word - the ladder was given the pass ',ntally(13),' times'
  ! CE3TSK 2026-12-24 (the review of c18cf2a): what X took back and what T cleared, each a line of its own behind
  if(q65_addition(Q65_ADD_X)) write(0,'(a,i0,a)')                                                             &
       'q65_files: his CQ whatever its word - ',ntally(15),' decodes of the pass that were no CQ of his, taken back'
  if(q65_addition(Q65_ADD_T)) write(0,'(a,i0,a)')                                                             &
       'q65_files: the tone''s place - the averages cleared ',ntally(16),' times for a decode read beyond F Tol'
  if(q65_addition(Q65_ADD_K)) write(0,'(a,i0,a)')                                                             &
       'q65_files: his CQ with a word - one message more of ',ntally(14),' lists'
  ! CE3TSK 2026-12-24, 2026-12-25 (TODO.md 3.-417, 3.-419, 3.-420): what became of the decodes of B's step, for the
  ! tests - said with B on
  if(q65_addition(Q65_ADD_B)) write(0,'(4(a,i0),a)')                                                          &
       'q65_files: at every signal - ',ntally(18),' decodes of the step kept and ',ntally(20),                  &
       ' of them printed behind the walk, ',ntally(17),' a message read already, ',ntally(19),' no message'
  ! CE3TSK 2026-12-04 (M1's second form): what M1 scaled, for the tests - said with M1 on
  call q65_scaled_counts(nagc)
  if(q65_addition(Q65_ADD_M1)) write(0,'(2(a,i0),a)')                                                          &
       'q65_files: by its level - ',nagc(1),' time steps and ',nagc(2),' symbols brought to their period''s level'
  ! CE3TSK 2026-12-27 (Q65_PLAN.md 8w): what N added, for the tests - said with N on
  if(q65_addition(Q65_ADD_N)) write(0,'(3(a,i0),a)')                                                          &
       'q65_files: more signals - ',ntally(21),' walks made longer by ',ntally(22),' signals, ',ntally(23),     &
       ' of them by their own surroundings alone'
  ! CE3TSK 2026-12-26 (Q65_PLAN.md 8s; TODO.md 3.-431): what F made its way, for the tests - said with F on where
  ! F was named among the settings (2026-12-27: it is on unasked, and a run that did not name it says nothing)
  call q65_fast_counts(nfast,nfboth,nfdiffer)
  if(q65_fast_reported() .and. q65_fast_on()) then
     write(0,'(5(a,i0),a,4(1x,i0),a,4(1x,i0))')                                                                  &
          'q65_files: laid out - ',nfast(1),' decodings, ',nfast(2),' list searches in up to ',                  &
          q65_fast_threads_most(),' threads, ',nfast(3),' sync searches, ',nfast(4),                              &
          ' percentiles; made both ways and compared',nfboth(1:4),', not the same',nfdiffer(1:4)
     ! (2026-12-27, 8v) the steps whose attempts were made side by side, and the list searches a table answered
     write(0,'(5(a,i0))') 'q65_files: laid out, side by side - the attempts of ',nfast(5),' steps in up to ',         &
          q65_fast_tries_threads(0),' threads, ',nfboth(5),' compared, ',nfdiffer(5),                               &
          ' not the same; list searches answered from a table ',q65_fast_answers()
  else if(q65_fast_reported() .and. q65_fast_asked()) then
     write(0,'(a)') 'q65_files: laid out - not on this processor: WSJT-X''s routines'
  endif

  deallocate(id2)
  return

contains

  integer function ndecodes_or_none(istat,n)
    integer, intent(in) :: istat,n
    ndecodes_or_none=n
    if(istat.ne.0 .and. istat.ne.Q65_OPTION_REFUSED) then
       write(0,'(a,i0)') 'q65_files: the decoder refused the period, status ',istat
       ndecodes_or_none=0
    endif
  end function ndecodes_or_none

! WSJT-X's line for a period its engine refuses (lib/decoder_engine.f90, write_decode_rejected - derived from it:
! "invalid" is its word for an option out of range, 66 its number for Q65, the input and the analysis the file's
! place in the run, the attempt 1), and on the error output what WSJT-X's line does not say: which option
  subroutine refused(n)
    integer, intent(in) :: n
    character(len=24) :: field
    character(len=48) :: limit
    write(*,1003) n,n
1003 format('<DecodeRejected> status=invalid operation=decode mode=66 input=',i0,' analysis=',i0,' attempt=1')
    call q65_option_problem(opt,field,limit)
    write(0,'(a)') 'q65_files: '//trim(infile)//' is refused - '//trim(field)//': '//trim(limit)
  end subroutine refused

end subroutine q65_files

! The time in a wav file's name, as WSJT-X 3.3.0-beta11 reads it (lib/jt9_input_validation.f90,
! parse_wav_filename_nutc - derived from it): the six characters before ".wav" or ".WAV" when they are all digits,
! hhmmss; else four digits behind a "_", hhmm; else nought.
subroutine q65_wav_utc(filename,nutc,includes_seconds)

  implicit none
  character(len=*), intent(in) :: filename
  integer, intent(out) :: nutc
  logical, intent(out) :: includes_seconds
  integer :: dot,ios,length,n

  nutc=0
  includes_seconds=.false.
  length=len_trim(filename)
  if(length.eq.0) return
  dot=index(filename(:length),'.',back=.true.)
  if(dot.eq.0) return
  if(length-dot.ne.3) return
  if(filename(dot:length).ne.'.wav' .and. filename(dot:length).ne.'.WAV') return
  n=dot-1                                    !the name without its extension is filename(1:n)
  if(n.ge.6) then
     if(verify(filename(n-5:n),'0123456789').eq.0) then
        read(filename(n-5:n),*,iostat=ios) nutc
        if(ios.eq.0) then
           includes_seconds=.true.
           return
        endif
     endif
  endif
  if(n.ge.5) then
     if(filename(n-4:n-4).eq.'_' .and. verify(filename(n-3:n),'0123456789').eq.0) then
        read(filename(n-3:n),*,iostat=ios) nutc
        if(ios.eq.0) return
     endif
  endif
  nutc=0

  return
end subroutine q65_wav_utc

! -0's list: KEY=VALUE separated by commas, a key alone is KEY=1 (the head of this file says which keys).
subroutine q65_settings(list,opt,neme,lagain,lok)

  use q65_host, only: q65_options
  use q65_additions, only: q65_additions_set,Q65_ADD_ALL   ! CE3TSK 2026-12-01 (Q65_PLAN.md step 3)
  use q65_side, only: q65_side_threads,q65_side_test   ! CE3TSK 2026-12-02 (step 3, addition D)
  use q65_fast, only: q65_fast_set,q65_fast_test,q65_fast_report,Q65_F_KINDS   ! CE3TSK 2026-12-26 (Q65_PLAN.md 8s, F)
  implicit none
  character(len=*), intent(in) :: list
  type(q65_options), intent(inout) :: opt
  integer, intent(inout) :: neme
  logical, intent(inout) :: lagain
  logical, intent(out) :: lok
  integer :: i1,i2,ie,n,ios
  character(len=16) :: key

  lok=.true.
  i1=1
  do while(i1.le.len_trim(list))
     i2=index(list(i1:),',')
     if(i2.eq.0) then
        i2=len_trim(list)
     else
        i2=i1+i2-2
     endif
     if(i2.ge.i1) then
        n=1
        ie=index(list(i1:i2),'=')
        if(ie.eq.0) then
           key=list(i1:i2)
        else
           key=list(i1:i1+ie-2)
           read(list(i1+ie:i2),*,iostat=ios) n
           if(ios.ne.0) then
              print*,'jtdxjt9: -0 '//list(i1:i2)//' - the value is not a number'
              lok=.false.
              return
           endif
        endif
        select case(trim(key))
        case('qso')
           if(n.lt.0 .or. n.gt.5) go to 900
           opt%qso_progress=n
        case('drift')
           if(n.lt.0 .or. n.gt.50) go to 900
           opt%max_drift=n
        case('single');    opt%single_decode=n.ne.0
        case('avg');       opt%average=n.ne.0
        case('autoclear'); opt%auto_clear=n.ne.0
        case('eme');       neme=min(1,abs(n))
        case('pileup');    opt%pileup=n.ne.0
        case('contest')                           ! CE3TSK 2026-12-14 (Q65_PLAN.md 8h): Pileup's number is 1
           if(n.lt.0 .or. n.gt.7) go to 900
           opt%contest=n
        case('cqonly');    opt%ap_cq_only=n.ne.0
        case('again');     lagain=n.ne.0
        case('add')                               ! CE3TSK 2026-12-01 (Q65_PLAN.md step 3): the additions, all off
           if(n.lt.0 .or. n.gt.Q65_ADD_ALL) go to 900
           call q65_additions_set(n)
        case('threads')                           ! CE3TSK 2026-12-02 (step 3, D): its threads
           if(n.lt.0 .or. n.gt.32) go to 900
           call q65_side_threads(n)
        case('sidetest')                          ! and its test
           if(n.lt.0 .or. (n.gt.17 .and. n.ne.99)) go to 900
           call q65_side_test(n)
        case('fast')                              ! CE3TSK 2026-12-26 (Q65_PLAN.md 8s): F, the same arithmetic laid out for the processor
           if(n.lt.0 .or. n.gt.1) go to 900
           call q65_fast_set(n)
           call q65_fast_report()
        case('fasttest')                          ! and its test
           if(n.lt.0 .or. n.gt.Q65_F_KINDS+1) go to 900
           call q65_fast_test(n)
           call q65_fast_report()
        case default
           print*,'jtdxjt9: -0 takes qso= drift= single avg autoclear eme= pileup contest= cqonly again add= threads= '//  &
                'sidetest= fast= fasttest= - not '//  &
                list(i1:i2)
           lok=.false.
           return
        end select
     endif
     i1=i2+2
  enddo
  return

900 print*,'jtdxjt9: -0 '//list(i1:i2)//' - qso is 0 to 5, drift 0 to 50, contest 0 to 7, '//  &
         'add 0 to 65535, threads 0 to 32, sidetest 0 to 17 or 99, fast 0 or 1, fasttest 0 to 6'
  lok=.false.
  return
end subroutine q65_settings
