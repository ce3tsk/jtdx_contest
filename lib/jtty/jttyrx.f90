program jttyrx

! CE3TSK 2026-12-07 (JTTY_PLAN.md step 0): JTTY's receiver on recordings, with no window - the instrument.
!
! A recording is walked through WSJT-X 3.3.0-beta11's JTTY receiver (lib/jtty, its text) the way WSJT-X's own
! window walks one that is opened from disk (widgets/mainwindow_jtty_receive.cpp, decodeJttyDisk and
! finishJttyDisk): the receiver is begun at sample 0; after every block of 3456 samples it is handed the whole
! recording so far and asked for every step it can now do; what it has to say is fetched after each block; at the
! end it is told that reception has ended, and what it says then is fetched too.
!
! That is WSJT-X's walk of a FILE. Its walk of live audio (pumpJttyReceive) asks for one step at a time and fetches
! after each. The messages and each message's last line are the same either way; the lines of a message that is
! still growing may be fewer here - the receiver keeps one line a message until it is fetched, the newest - and
! fewer still with a larger block. And WSJT-X's window reads a file in JTTY as far as 180 s (its period there);
! this reads the whole of it, to an hour.
!
!   jttyrx [-L HZ] [-H HZ] [-f HZ] [-i HZ] [-b SAMPLES] [-s NSPS] [-t] file.wav ...
!
!   -L -H   the range searched, 200 and 2800 Hz when not given (WSJT-X's rjtty has these two fixed; in WSJT-X's
!           window they are the waterfall's first and last frequency)
!   -f -i   the Rx frequency and its tolerance, 1500 and 20 Hz (20 is WSJT-X's F Tol when none is stored)
!   -b      the block, 3456 samples (WSJT-X's, 0.288 s); a message's last line does not depend on it, how many of
!           its lines are seen while it grows does (above)
!   -s      samples a symbol at 12000 Hz: 384, what is on the air (31.25 baud); 240, 320 and 480 are the receiver's
!           other three, for the simulators
!   -t      only what is final: no line for a message that is still growing
!
! One decoder for the run, begun anew for each file, as WSJT-X's window has one for the files it opens. A line is
! one update of one message, as the receiver hands it out - nothing is dropped, nothing is joined:
!
!   <file> <message> <state> <start> <latest> <frequency> <snr>  <text>
!
!   file        its number in the run, from 1
!   message     the receiver's own number of the message; a message keeps it from frame to frame
!   state       0 growing, 1 complete (its last frame said so), 2 expired (no frame followed), 3 reception ended
!   start       seconds from the recording's first sample to the message's first frame; latest: to its last so far
!   frequency   Hz, of the frame read last; snr: dB in 2500 Hz, of the message's first frame
!   text        up to 80 characters, as the receiver gives it: " ... " where a frame was missed, and the idle
!               frames' "<<<<<" still in it (the window takes them out; here nothing is taken out)
!
! A file that cannot be used - not there, no wav file, not one channel of 16 bits at 12000 Hz - is passed over
! with a line on the error output, and the run goes on; the exit status is then 1.
!
! THE SAME TEXT, linked with WSJT-X's own library in place of this program's, is the reference of
! test/decode/jttyequal.sh (test/decode/jttyref_build.sh).

  use, intrinsic :: iso_c_binding, only: c_int,c_int16_t,c_int64_t,c_float,c_double,c_char
  use wavhdr
  use jtty_receive_context, only: jtty_rx_create,jtty_rx_destroy,jtty_rx_begin,jtty_rx_process,   &
       jtty_rx_take_updates,jtty_rx_end

  implicit none

  integer, parameter :: CAPACITY=30                 ! updates fetched at a time, as WSJT-X's window does
  integer, parameter :: RECEPTION_ENDED=3
  integer, parameter :: MAXSAMPLES=3600*12000       ! an hour; a longer recording is read that far, and said
  type(hdr) :: h
  character(len=1024) :: arg,fname
  integer(c_int16_t), allocatable :: iwave(:)
  integer(c_int) :: handle,nfa,nfb,nsps,nsteps
  real(c_float) :: f0,ftol
  integer :: nargs,iarg,ifile,nblock,nwave,k,ios,nbad,fsize
  logical :: lfinal

  nfa=200; nfb=2800; f0=1500.0; ftol=20.0; nblock=3456; nsps=384; lfinal=.false.
  nargs=command_argument_count()
  iarg=1
  do while(iarg.le.nargs)
     call get_command_argument(iarg,arg)
     if(arg(1:1).ne.'-') exit
     if(trim(arg).eq.'-t') then
        lfinal=.true.
        iarg=iarg+1
        cycle
     endif
     if(iarg.eq.nargs .or. index('LHfibs',arg(2:2)).eq.0 .or. len_trim(arg).ne.2) call usage()
     call get_command_argument(iarg+1,fname)
     ios=0
     select case(arg(2:2))
     case('L'); read(fname,*,iostat=ios) nfa
     case('H'); read(fname,*,iostat=ios) nfb
     case('f'); read(fname,*,iostat=ios) f0
     case('i'); read(fname,*,iostat=ios) ftol
     case('b'); read(fname,*,iostat=ios) nblock
     case('s'); read(fname,*,iostat=ios) nsps
     end select
     if(ios.ne.0) call usage()
     iarg=iarg+2
  enddo
  if(iarg.gt.nargs .or. nblock.lt.1 .or. nfb.le.nfa .or.   &
       (nsps.ne.240 .and. nsps.ne.320 .and. nsps.ne.384 .and. nsps.ne.480)) call usage()

  handle=jtty_rx_create()
  if(handle.eq.0) then
     write(0,'(a)') 'jttyrx: the receiver gave no decoder'
     call exit(2)
  endif

  nbad=0
  ifile=0
  do while(iarg.le.nargs)
     call get_command_argument(iarg,fname)
     iarg=iarg+1
     ifile=ifile+1
     open(10,file=trim(fname),status='old',access='stream',form='unformatted',action='read',iostat=ios)
     if(ios.ne.0) then
        call passed_over('cannot be opened')
        cycle
     endif
     inquire(unit=10,size=fsize)
     h%ndata=0
     if(fsize.ge.44) read(10,iostat=ios) h
     if(fsize.lt.44 .or. ios.ne.0 .or. h%ariff.ne.'RIFF' .or. h%awave.ne.'WAVE' .or. h%adata.ne.'data') then
        close(10)
        call passed_over('is no wav file of the plain kind (a 44-byte header, then the samples)')
        cycle
     endif
     if(h%nfmt2.ne.1 .or. h%nchan2.ne.1 .or. h%nsamrate.ne.12000 .or. h%nbitsam2.ne.16) then
        close(10)
        call passed_over('is not one channel of 16 bits at 12000 Hz')
        cycle
     endif
     ! the header's count of the samples where it can be the truth - WSJT-X's own JTTY recordings carry more behind
     ! their samples - and what the file holds where it cannot: no count or less than none (a recording that was
     ! never closed), more than there is (one cut off)
     nwave=(fsize-44)/2
     if(h%ndata.gt.0 .and. h%ndata/2.lt.nwave) nwave=h%ndata/2
     if(nwave.gt.MAXSAMPLES) then
        write(0,'(3a,i0,a)') 'jttyrx: ',trim(fname),': read as far as ',MAXSAMPLES/12000,' s'
        nwave=MAXSAMPLES
     endif
     if(nwave.lt.1) then
        close(10)
        call passed_over('holds no sample')
        cycle
     endif
     if(allocated(iwave)) deallocate(iwave)
     allocate(iwave(nwave))
     read(10,iostat=ios) iwave
     close(10)
     if(ios.ne.0) then
        call passed_over('could not be read to its end')
        cycle
     endif

     call jtty_rx_begin(handle,int(ifile,c_int64_t),0_c_int64_t,0_c_int64_t,nsps)
     k=0
     do while(k.lt.nwave)
        k=min(k+nblock,nwave)
        ! the recording so far and not a sample more: handed as a part of the array with its end named, so that
        ! the build's bounds check stops a walk that runs past the recording (the receiver reads what it is told)
        nsteps=jtty_rx_process(handle,iwave(1:k),int(k,c_int),0_c_int64_t,int(k,c_int64_t),huge(1_c_int),nfa,nfb,f0,ftol)
        if(nsteps.lt.0) then
           write(0,'(3a,i0,a,i0)') 'jttyrx: ',trim(fname),': the receiver refused the audio (',nsteps,') at sample ',k
           nbad=nbad+1
           exit
        endif
        call say_updates()
     enddo
     call jtty_rx_end(handle,RECEPTION_ENDED)
     call say_updates()
  enddo
  call jtty_rx_destroy(handle)
  ! (the status alone: a STOP with a number has the runtime add a line of its own to the error output)
  if(nbad.gt.0) call exit(1)

contains

  subroutine say_updates()
    character(kind=c_char) :: text(80*CAPACITY)
    integer(c_int64_t) :: ids(CAPACITY)
    real(c_float) :: frequencies(CAPACITY)
    real(c_double) :: starts(CAPACITY),latest(CAPACITY)
    integer(c_int) :: terminals(CAPACITY),snrs(CAPACITY)
    character(len=80) :: line
    integer :: n,i,j

    do
       n=jtty_rx_take_updates(handle,CAPACITY,text,ids,frequencies,starts,latest,terminals,snrs)
       do i=1,n
          if(lfinal .and. terminals(i).eq.0) cycle
          do j=1,80
             line(j:j)=text(80*(i-1)+j)
          enddo
          write(*,'(i0,1x,i0,1x,i0,2f10.3,f9.2,i5,2x,a)') ifile,ids(i),terminals(i),starts(i),latest(i),   &
               frequencies(i),snrs(i),trim(line)
       enddo
       if(n.lt.CAPACITY) exit
    enddo
  end subroutine say_updates

  subroutine passed_over(why)
    character(len=*), intent(in) :: why

    write(0,'(4a)') 'jttyrx: ',trim(fname),' ',why
    nbad=nbad+1
  end subroutine passed_over

  subroutine usage()
    write(0,'(a)') 'Usage:   jttyrx [-L HZ] [-H HZ] [-f HZ] [-i HZ] [-b SAMPLES] [-s NSPS] [-t] file.wav ...'
    write(0,'(a)') 'Example: jttyrx -f 1500 -i 20 261105_101915_567.wav'
    write(0,'(a)') '-L -H the range searched (200 2800), -f -i the Rx frequency and its tolerance (1500 20),'
    write(0,'(a)') '-b the block in samples (3456), -s samples a symbol: 384 (on the air), 240, 320 or 480,'
    write(0,'(a)') '-t only what is final. A line: file message state start latest frequency snr  text'
    call exit(2)
  end subroutine usage

end program jttyrx
