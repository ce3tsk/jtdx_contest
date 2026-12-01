module packjt77

! These variables are accessible from outside via "use packjt77":
  parameter (MAXHASH=1000,MAXTXHASH=5,MAXRECENT=10)
! CE3TSK: source-level switch, not exposed in the GUI or the ini. Type 3 (ARRL RTTY Roundup
! exchange, "W9XYZ K1ABC R 579 MA") is no longer worked in FT8/FT4 on the air, so every
! type-3 decode we see is a false one (random serial and report behind a CRC hit, ~10 a
! month at -19 dB and below). With the switch off unpack77 rejects the type; set it to
! .true. to decode RTTY Roundup exchanges again (the pack side, i.e. transmitting them from
! the RTTY special activity, is unaffected).
  logical, parameter :: LRTTYRU_DECODE=.false.
! CE3TSK: the same for type 0.5 telemetry (18 hex digits, "1564C7B008B8AD4BAC"): nobody sends
! FT8 telemetry on the HF bands, and a random 71-bit codeword behind a CRC hit prints as
! exactly that (~50 a month, nearly all at -20 dB and below). Set to .true. to decode it.
  logical, parameter :: LTELEMETRY_DECODE=.false.
  character (len=13), dimension(0:1023) ::  calls10=''
  character (len=13), dimension(0:4095) ::  calls12=''
  character (len=13), dimension(1:MAXHASH) :: calls22=''
  character (len=13), dimension(0:1023) ::  txcalls10=''
  character (len=13), dimension(0:4095) ::  txcalls12=''
  character (len=13), dimension(1:MAXTXHASH) :: txcalls22=''
  character (len=13), dimension(1:MAXRECENT) :: recent_calls=''
  character (len=13), dimension(1:4800) :: last_calls=''   ! CE3TSK: 48 slices x 100
  character (len=13) :: mycall13=''
  character (len=13) :: dxcall13=''
  character (len=13) :: mycall13_0=''
  character (len=13) :: dxcall13_0=''
  integer hashmy10,hashmy12,hashmy22,hashdx10
  logical :: dxcall13_set=.false.
  logical :: mycall13_set=.false.

  integer, dimension(1:MAXHASH) :: ihash22=-1
  integer, dimension(1:5) :: itxhash22=-1
  integer, dimension(1:48) :: nlast_calls=0   ! CE3TSK: per slice
  parameter (NSLICECALLS=100)   ! CE3TSK: 100 hash slots per slice, slice k at (k-1)*NSLICECALLS in last_calls (a single
  ! thread keeps the whole band in slice 1; the old graded layout gave it 200, a crowded slice needs well over 20)
  ! CE3TSK 2026-09-25: this was a table, nthrindex=(/ ((i-1)*100, i=1,49) /). gfortran makes the
  ! implied-do's i a module variable (__packjt77_MOD_i), so every unit that uses packjt77 without
  ! ONLY, and this module's own procedures, shared one global i as their loop counter across the
  ! decoder threads: ft4b's dither loop ran to cd(3296) and genft4's to itmp(1343) under
  ! -fbounds-check, and without it the loops silently skipped or repeated elements.
! CE3TSK 2026-10-15 (TODO 3.-97): the calls heard SENDING, by their 12-bit hash, and when - a type 4 message to a hash
! that is mine reads as my call unless a station of that hash was on the air in the last NSENT12AGE seconds (unpack77).
! Noted per slice as last_calls are (note_sender), merged by fillhash; the time is the decoder's own (hash_clock);
! emptied with calls12 on a band change or a real mode change (decoder.f90).
  character (len=13), dimension(0:4095) :: sent12call=''
  integer, dimension(0:4095) :: sent12time=0
  character (len=13), dimension(1:4800) :: last_senders=''
  integer, dimension(1:48) :: nlast_senders=0
  integer, parameter :: NSENT12AGE=600
  integer :: nsecrun=0
  integer :: nsecday=-1
! CE3TSK 2026-10-15 (TODO 3.-108): the wall clock beside the periods' UTC (hash_clock) - the UTC alone read a gap of a day
! or more as minutes. nwallskip: file mode's JTDX_WALLCLOCK_SKIP, seconds added to it (the tests)
  integer(8) :: nwalllast=-1
  integer :: nwallskip=0
! CE3TSK 2026-10-15 (TODO 3.-108): the sender of each slice's last unpacked message (note_sender), committed to
! last_senders only when the decoder accepts the decode (note_decode) - a phantom the decoder rejected after unpacking it
! was taken for a station heard sending
  character (len=13), dimension(1:24) :: lastsender=''
! CE3TSK 2026-10-15 (TODO 3.-101): the REMEMBERED compound calls - every nonstandard call (one a transmitter sends as
! a 22-bit hash) decoded in full in two periods or more, kept NREMAGE days in the data directory's compound_calls.txt,
! across band and mode changes and restarts. hash22 reads it when the live table (calls22, emptied on a band or mode
! change) has nothing; two remembered calls of one hash read <...>. With ~1650 such calls in 4.2 million hash values a
! wrong reading is about 0.04 % likely. fillhash loads, fills (remember_call) and saves it; file mode leaves it alone
! unless JTDX_REMEMBER_CALLS=1 (lremember, jt9.f90), so tests and benchmarks are not changed by an earlier run.
  integer, parameter :: MAXREM=10000, NREMAGE=365
  character (len=13), dimension(1:MAXREM) :: remcall=''
  integer, dimension(1:MAXREM) :: remhash=-1
  integer, dimension(1:MAXREM) :: remday=0
  integer, dimension(1:MAXREM) :: remseen=0
  integer, dimension(1:MAXREM) :: remlast=-1
  integer :: nrem=0
  integer :: nremwrite=-1
  integer :: ntoday=0
  logical :: lremember=.true.
  logical :: lremloaded=.false.
  logical :: lremdirty=.false.
  logical :: lremnew=.false.
! CE3TSK 2026-10-15 (TODO 3.-105, the review): a list on disk that could not be read whole is never written over in this
! run (lremnosave); a save that fails leaves the file on disk as it was. Wav files opened in the program (File > Open,
! params%ndiskdat) are read with the list but feed nothing to it (lonair, decoder.f90) - their calls are of another
! day, and a file opened again would count as a second period. CE3TSK 2026-10-16 (TODO 3.-113, the review 3.-111 D3): nor
! do they give option C its senders (sent12call, fillhash) or move the decoder's clock (hash_clock, decoder.f90) - a
! recording of 09:57 opened after the period of 10:00 made its stations "heard sending" a moment ago, and put the clock
! a day on. File mode takes its files for periods on the air; JTDX_REMEMBER_CALLS=2 for files opened in the program,
! JTDX_OPENED=n the n-th file alone (jt9.f90).
  logical :: lremnosave=.false.
  logical :: lonair=.true.
! only TRUSTED decodes feed it (the operator): unpack77 keeps the full nonstandard call of each slice's last type 4
! message (lastfull); the decoder that accepts the decode hands it on with note_decode when the decode is a plain one
! (no a-priori, no hint), by belief propagation (not OSD - losdslice, FT8's flag; FT4 has its own) and above the phantom
! gate. A call filled in from a hash never counts: it is not a type 4 message's full call.
  character (len=13), dimension(1:48) :: lastfull=''
! CE3TSK 2026-10-15 (TODO 3.-107, item 11 of the review 3.-104): written and read for slices 1 to 24 only, as note_sender's
! and remhit are - FT4's round-trip unpacks (nthr 25) ran in several slices at once and all wrote lastfull(25), which
! nothing reads: a race on paper
  logical, dimension(1:48) :: losdslice=.false.
  character (len=13), dimension(1:4800) :: last_trusted=''
  integer, dimension(1:48) :: nlast_trusted=0
  logical :: lremtrace=.false.   ! file mode's JTDX_REMEMBER_TRACE=1: every decision on stderr, with its reasons
! CE3TSK 2026-10-15 (TODO 3.-106, item 4 of the review 3.-104): the call hash22 took from the REMEMBERED list in each
! decoding slice's last unpack77 ('' when none) - a station not heard since the band or mode change. A phantom's random
! 22-bit hash resolves when any call the decoder knows has it; the phantom checks of an a-priori decode judge such a
! call as <...> (remember_hide), as before the list existed, and the message shown keeps it. Slices 1 to 24 only (25 is
! FT4's round trip, above 25 transmitted messages - neither reads the list).
  character (len=13), dimension(1:24) :: remhit=''
! CE3TSK 2026-11-16 (TODO 3.-263, the operator: "check the reports for compound call signs and add them to the local
! compound call sign data so that we get more hashes and reduce <...> place holders"): the FEED's compound calls -
! nonstandard calls that two receivers or more reported to PSK Reporter while the program's Reception map was open.
! The PROGRAM writes them to the data directory's compound_calls_feed.txt (feedcalls.h: a call and the day it was last
! reported, as compound_calls.txt); this decoder only reads them - at its first decode and whenever the file is
! another (its size or its time), feed_refresh in fillhash. hash22 asks them LAST: after the live table
! and after the remembered calls, which this decoder heard in full itself; two of them of one hash read <...>. Not
! reported for NFEEDAGE days when the file is read: not taken. A call read from here counts as one from a list (remhit): the phantom checks
! of an a-priori decode judge it as <...>. File mode leaves the file alone unless JTDX_REMEMBER_CALLS is set, as the
! remembered list - a benchmark must not depend on what a map once heard. Deleting the file undoes all of it.
  integer, parameter :: MAXFEED=5000, NFEEDAGE=30
  character (len=13), dimension(1:MAXFEED) :: feedcall=''
  integer, dimension(1:MAXFEED) :: feedhash=-1
  integer :: nfeed=0
  integer :: nfeedsize=-1, nfeedtime=-1   ! the file as it was last read: -1 never looked, -2 not there
  real :: remsnrdrop=0.0          ! file mode's JTDX_REMEMBER_SNRDROP=n: the SNR gates n dB lower, for the tests only
  integer :: nzhash=0
  integer :: nztxhash=0
  integer n28a,n28b
!$omp threadprivate(recent_calls,n28a,n28b)
  logical(1) lcommonft8b

  contains

subroutine hash10(n10,c13,nthr)

  character*13 c13
  integer, intent(in) :: nthr

  c13='<...>'
  if(n10.lt.0 .or. n10.gt.1023) return
  if(nthr.gt.25) then ! TX message
    if(len(trim(txcalls10(n10))).gt.0) then
      c13=txcalls10(n10)
      c13='<'//trim(c13)//'>'
    endif
  else
    if(len(trim(calls10(n10))).gt.0) then
      c13=calls10(n10)
      c13='<'//trim(c13)//'>'
    endif
  endif
  return

end subroutine hash10

subroutine hash12(n12,c13,nthr)

  character*13 c13
  integer, intent(in) :: nthr
  
  c13='<...>'
  if(n12.lt.0 .or. n12.gt.4095) return
  if(nthr.gt.25) then ! TX message
    if(len(trim(txcalls12(n12))).gt.0) then
      c13=txcalls12(n12)
      c13='<'//trim(c13)//'>'
    endif
  else
    if(len(trim(calls12(n12))).gt.0) then
      c13=calls12(n12)
      c13='<'//trim(c13)//'>'
    endif
  endif

  return

end subroutine hash12


subroutine hash22(n22,c13,nthr)

  character*13 c13
  integer, intent(in) :: nthr
  integer k
  
  c13='<...>'
  if(nthr.gt.25) then ! TX message
    do i=1,nztxhash
      if(itxhash22(i).eq.n22) then
        c13=txcalls22(i)
        c13='<'//trim(c13)//'>'
        go to 900
      endif
    enddo
  else
    do i=1,nzhash
      if(ihash22(i).eq.n22) then
        c13=calls22(i)
        c13='<'//trim(c13)//'>'
        go to 900
      endif
    enddo
! CE3TSK 2026-10-15 (TODO 3.-101): not in the live table - a remembered compound call, when exactly one has the hash
    k=0
    do i=1,nrem
      if(remhash(i).eq.n22 .and. remseen(i).ge.2) then
        if(k.ne.0) then; k=-1; exit; endif
        k=i
      endif
    enddo
    if(k.gt.0) then
      c13='<'//trim(remcall(k))//'>'
      if(nthr.ge.1 .and. nthr.le.24) remhit(nthr)=remcall(k)   ! CE3TSK 2026-10-15 (3.-106): from the list
    else if(k.eq.0) then
! CE3TSK 2026-11-16 (TODO 3.-263): nor a remembered one - a compound call of the feed's, when exactly one has the hash
      do i=1,nfeed
        if(feedhash(i).eq.n22) then
          if(k.ne.0) then; k=-1; exit; endif
          k=i
        endif
      enddo
      if(k.gt.0) then
        c13='<'//trim(feedcall(k))//'>'
        if(nthr.ge.1 .and. nthr.le.24) remhit(nthr)=feedcall(k)   ! a call from a list, as a remembered one (3.-106)
      endif
    endif
  endif

900 return
end subroutine hash22


integer function ihashcall(c0,m)

  integer*8 n8
  character*13 c0
  character*38 c
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/'/

  n8=0
  do i=1,11
     j=index(c,c0(i:i)) - 1
     n8=38*n8 + j
  enddo
  ihashcall=ishft(47055833459_8*n8,m-64)

  return
end function ihashcall

subroutine save_hash_mycall(c13,n10,n12,n22)

  character*13 c13,cw
  integer m   ! CE3TSK 2026-12-01: how many entries are moved down (below)

  cw=c13 
  if(cw(1:1).eq.' ' .or. cw(1:5).eq.'<...>') return
  if(cw(1:1).eq.'<') cw=cw(2:)
  i=index(cw,'>')
  if(i.gt.0) cw(i:)='         '
  if(len(trim(cw)) .lt. 3) return

  n12=ihashcall(cw,12)
  if(n12.ge.0 .and. n12 .le. 4095 .and. cw.ne.mycall13) calls12(n12)=cw

  n10=ihashcall(cw,10)
  if(n10.ge.0 .and. n10 .le. 1023 .and. cw.ne.mycall13) calls10(n10)=cw

  n22=ihashcall(cw,22)
  if(any(ihash22.eq.n22)) then   ! If entry exists, make sure callsign is the most recently received one
    where(ihash22.eq.n22) calls22=cw
    go to 1900
  endif

! New entry: move table down, making room for new one at the top
! CE3TSK 2026-12-01 (TODO.md 3.-326, the review of Q65's step 0, finding R5; seen 2026-10-18, 3.-134, and
! 2026-11-18, 3.-270): THE FIRST CALL PUT INTO AN EMPTY TABLE WAS LOST WHEN THE SECOND WENT IN. This read
! "TABLE(COUNT:2:-1)=TABLE(COUNT-1:1:-1)" - the entries moved down were one fewer than the table held, which is
! right only once it is full (the oldest drops out). With one entry nothing moved, and the new entry was written
! over it (WSJT-X moves the whole table, MAXHASH entries, whatever it holds). Now the entries the table holds are
! moved, up to its size.
! In the running program the first call is my own, put in when my call is set, and the DX call or the first
! station heard took its place: my call by its 22-bit hash as the station SENDING read <...> (as the station
! called it is known by its own hash). In a decoder run without my call (jtdxjt9's file modes without -c) it is
! the first station heard: "CQ YW18FIFA", then "<YW18FIFA> BB2BBB -05" read, then "<...> BB2BBB RR73".
! The same lines: save_hash_txcall below, lib/fillhash.f90. Test: test/fortran/hash_insert.f90
  m=min(nzhash+1,MAXHASH)
  ihash22(m:2:-1)=ihash22(m-1:1:-1)

! Add the new entry
  calls22(m:2:-1)=calls22(m-1:1:-1)
  ihash22(1)=n22
  calls22(1)=cw
  if(nzhash.lt.MAXHASH) nzhash=nzhash+1

1900 continue

  return 
end subroutine save_hash_mycall

subroutine save_hash_txcall(c13,n10,n12,n22,lhashit)

  character*13 c13,cw
  logical, intent(in) :: lhashit
  integer m   ! CE3TSK 2026-12-01: how many entries are moved down (below)

  cw=c13 
  if(cw(1:1).eq.' ' .or. cw(1:5).eq.'<...>') return
  if(cw(1:1).eq.'<') cw=cw(2:)
  i=index(cw,'>')
  if(i.gt.0) cw(i:)='         '
  if(len(trim(cw)) .lt. 3) return

  n12=ihashcall(cw,12)

  if(lhashit) then
    if(n12.ge.0 .and. n12 .le. 4095 .and. cw.ne.mycall13) txcalls12(n12)=cw

    n10=ihashcall(cw,10)
    if(n10.ge.0 .and. n10 .le. 1023 .and. cw.ne.mycall13) txcalls10(n10)=cw

    n22=ihashcall(cw,22)
    if(any(itxhash22.eq.n22)) then   ! If entry exists, make sure callsign is the most recently received one
      where(itxhash22.eq.n22) txcalls22=cw
      go to 1900
    endif

! New entry: move table down, making room for new one at the top
! CE3TSK 2026-12-01 (TODO.md 3.-326, the review of Q65's step 0, finding R5; seen 2026-10-18, 3.-134, and
! 2026-11-18, 3.-270): THE FIRST CALL PUT INTO AN EMPTY TABLE WAS LOST WHEN THE SECOND WENT IN. This read
! "TABLE(COUNT:2:-1)=TABLE(COUNT-1:1:-1)" - the entries moved down were one fewer than the table held, which is
! right only once it is full (the oldest drops out). With one entry nothing moved, and the new entry was written
! over it (WSJT-X moves the whole table, MAXHASH entries, whatever it holds). Now the entries the table holds are
! moved, up to its size.
! This is the table of the calls WE send by their hash, five of them: a message of ours that names two - "<PJ4/K1ABC>
! W9XYZ -11" puts both in - read its own first call back as <...> when the table was empty (q65code's and
! msk144code's "Message sent" line). The same lines: save_hash_mycall above, lib/fillhash.f90.
    m=min(nztxhash+1,MAXTXHASH)
    itxhash22(m:2:-1)=itxhash22(m-1:1:-1)

! Add the new entry
    txcalls22(m:2:-1)=txcalls22(m-1:1:-1)
    itxhash22(1)=n22
    txcalls22(1)=cw
    if(nztxhash.lt.MAXTXHASH) nztxhash=nztxhash+1

1900 continue
  endif

  return 
end subroutine save_hash_txcall

subroutine save_hash_call(c13,nthr)

  character*13 c13,cw
  integer, intent(in) :: nthr

  if(nthr.gt.24) return
  cw=c13 
  if(cw(1:1).eq.' ' .or. cw(1:5).eq.'<...>') return
  if(cw(1:1).eq.'<') cw=cw(2:)
  i=index(cw,'>')
  if(i.gt.0) cw(i:)='         '
  if(len(trim(cw)) .lt. 3) return

  nposition=(nthr-1)*NSLICECALLS+nlast_calls(nthr)
  if(nposition.lt.nthr*NSLICECALLS) then
    nlast_calls(nthr)=nlast_calls(nthr)+1
    last_calls(nposition+1)=cw
!print *,nthr,nlast_calls(nthr),nposition+1,last_calls(nposition+1)
  endif

  return 
end subroutine save_hash_call

subroutine note_sender(c13,nthr)
! CE3TSK 2026-10-15: a call decoded in full as the SENDER of a message, for sent12call (fillhash merges it). (3.-108) Kept
! for the slice's message only: note_decode commits it when the decoder accepts the decode - the decoder deletes phantoms
! after unpacking them (a type 2 message without /P, the table's checks), and such a "sender" made option C read my hash
! as a station that never was on the air
  character*13 c13,cw
  integer, intent(in) :: nthr

  if(nthr.lt.1 .or. nthr.gt.24) return
  cw=c13
  if(cw(1:1).eq.' ' .or. cw(1:1).eq.'<') return   ! a hash is no call heard
  if(len(trim(cw)) .lt. 3) return
  lastsender(nthr)=cw
  return
end subroutine note_sender

subroutine note_decode(msg,nthr,iap,lhint,losd,lweak)
! CE3TSK 2026-10-15: the decoder accepted a decode in slice nthr. When its type 4 message carried a nonstandard call in
! full, and the decode is TRUSTED - no a-priori (iap 0), no hint, by belief propagation (not OSD), not under the
! decoder's phantom gate (lweak) - the call goes to the slice's list for the remembered compound calls (fillhash merges
! it). The call must be a word of the accepted message - a later unpack in the slice cannot slip another one in.
  character(len=*), intent(in) :: msg
  integer, intent(in) :: nthr,iap
  logical, intent(in) :: lhint,losd,lweak
  character*13 cw
  integer np

  if(nthr.lt.1 .or. nthr.gt.24) return
! (3.-108) the sender of the accepted message, for option C (note_sender); a word of the message, as the full call below
  cw=lastsender(nthr); lastsender(nthr)=''
  if(len_trim(cw).gt.0 .and. index(' '//trim(msg)//' ',' '//trim(cw)//' ').gt.0) then
    np=(nthr-1)*NSLICECALLS+nlast_senders(nthr)
    if(np.lt.nthr*NSLICECALLS) then
      nlast_senders(nthr)=nlast_senders(nthr)+1
      last_senders(np+1)=cw
    endif
  endif
  cw=lastfull(nthr); lastfull(nthr)=''
  if(len_trim(cw).eq.0) return
  if(.not.hashed_call(cw)) return
  if(index(' '//trim(msg)//' ',' '//trim(cw)//' ').eq.0) return
  if(lremtrace) write(0,'(a,a,a,4(1x,a))') 'remember ',merge('TRUSTED  ','untrusted',iap.eq.0 .and. .not.lhint .and. &
       .not.losd .and. .not.lweak),' '//trim(cw),merge('ap  ','    ',iap.ne.0),merge('hint','    ',lhint),          &
       merge('osd ','    ',losd),merge('weak','    ',lweak)
  if(iap.ne.0 .or. lhint .or. losd .or. lweak) return
  np=(nthr-1)*NSLICECALLS+nlast_trusted(nthr)
  if(np.lt.nthr*NSLICECALLS) then
    nlast_trusted(nthr)=nlast_trusted(nthr)+1
    last_trusted(np+1)=cw
  endif
  return
end subroutine note_decode

logical function hashed_call(c13)
! CE3TSK 2026-10-15: is this a call a transmitter sends as a 22-bit hash in a standard message - pack28's test for a
! standard call, without its side effects (a standard call with /P or /R is no such call: the suffix is a flag bit)
  character*13, intent(in) :: c13
  character*13 cw
  character*1 c
  logical is_digit,is_letter
  integer n,i,iarea,npdig,nplet,nslet
  is_digit(c)=c.ge.'0' .and. c.le.'9'
  is_letter(c)=c.ge.'A' .and. c.le.'Z'

  hashed_call=.false.
  cw=c13
  n=len_trim(cw)
  if(n.lt.3 .or. n.gt.11) return
  do i=1,n
     if(.not.(is_digit(cw(i:i)) .or. is_letter(cw(i:i)) .or. cw(i:i).eq.'/')) return
  enddo
  if(cw(n-1:n).eq.'/P' .or. cw(n-1:n).eq.'/R') then
     cw(n-1:n)='  '; n=n-2
  endif
  do i=n,2,-1
     if(is_digit(cw(i:i))) exit
  enddo
  iarea=i
  npdig=0; nplet=0; nslet=0
  do i=1,iarea-1
     if(is_digit(cw(i:i))) npdig=npdig+1
     if(is_letter(cw(i:i))) nplet=nplet+1
  enddo
  do i=iarea+1,n
     if(is_letter(cw(i:i))) nslet=nslet+1
  enddo
  hashed_call=(iarea.lt.2 .or. iarea.gt.3 .or. nplet.eq.0 .or. npdig.ge.iarea-1 .or. nslet.gt.3 .or. index(cw,'/').gt.0)
  return
end function hashed_call

integer function remjday(ymd)
! CE3TSK 2026-10-15: the day number of a date yyyymmdd, for the age of a remembered call
  integer, intent(in) :: ymd
  integer y,m,d,a,yy,mm
  y=ymd/10000; m=mod(ymd/100,100); d=mod(ymd,100)
  a=(14-m)/12; yy=y+4800-a; mm=m+12*a-3
  remjday=d+(153*mm+2)/5+365*yy+yy/4-yy/100+yy/400-32045
  return
end function remjday

subroutine remember_today()
  character(len=8) :: cd
  integer ios
  call date_and_time(date=cd)
  read(cd,'(i8)',iostat=ios) ntoday
  if(ios.ne.0) ntoday=0
  return
end subroutine remember_today

subroutine remember_add(c13,nday,nseen)
! a call to the list, or the one already there: nseen 2 is a confirmed call, 1 a call heard in one period so far
  character*13, intent(in) :: c13
  integer, intent(in) :: nday,nseen
  integer n22,i,k
  integer(8) :: key,kmin

  n22=ihashcall(c13,22); k=0
  do i=1,nrem
     if(remhash(i).eq.n22) then
        if(remcall(i).eq.c13) then; k=i; exit; endif
     endif
  enddo
  if(k.gt.0) then
     remseen(k)=max(remseen(k),nseen); remday(k)=max(remday(k),nday)
     return
  endif
  if(nrem.lt.MAXREM) then
     nrem=nrem+1; k=nrem
  else   ! full: the oldest unconfirmed call goes first, then the oldest confirmed one
     kmin=huge(kmin)
     do i=1,nrem
        key=int(remseen(i),8)*100000000_8+int(remday(i),8)
        if(key.lt.kmin) then; kmin=key; k=i; endif
     enddo
  endif
  remcall(k)=c13; remhash(k)=n22; remseen(k)=nseen; remday(k)=nday; remlast(k)=-1
  return
end subroutine remember_add

subroutine remember_call(c13)
! CE3TSK 2026-10-15: a nonstandard call from a trusted decode (note_decode, merged by fillhash) is remembered once it
! was heard in a second period (a re-decode of the same period does not count); never my own call
  character*13, intent(in) :: c13
  integer n22,i,k

  if(.not.lremember .or. .not.hashed_call(c13)) return
  if(c13.eq.mycall13) return
  n22=ihashcall(c13,22); k=0
  do i=1,nrem
     if(remhash(i).eq.n22) then
        if(remcall(i).eq.c13) then; k=i; exit; endif
     endif
  enddo
  if(k.eq.0) then
     call remember_add(c13,ntoday,1)
     do i=1,nrem
        if(remhash(i).eq.n22 .and. remcall(i).eq.c13) then; remlast(i)=nsecrun; exit; endif
     enddo
     return
  endif
  if(nsecrun.ne.remlast(k)) then
     if(remseen(k).lt.2) then; remseen(k)=2; lremnew=.true.; lremdirty=.true.; endif
     remlast(k)=nsecrun
  endif
  if(remseen(k).ge.2 .and. remday(k).lt.ntoday) then; remday(k)=ntoday; lremdirty=.true.; endif
  return
end subroutine remember_call

subroutine remember_load(dir)
! CE3TSK 2026-10-15: dir/compound_calls.txt, once - a line is a call and the day it was last heard (yyyymmdd); a line
! that is no such call, a date that is none, or a call not heard for NREMAGE days is passed over
  character(len=*), intent(in) :: dir
  character(len=80) :: line
  character*13 cw
  integer iu,ios,nd,i
  logical lthere

  lremloaded=.true.
  call remember_today()
  if(.not.lremember) return
  open(newunit=iu,file=trim(dir)//'/compound_calls.txt',status='old',action='read',iostat=ios)
  if(ios.ne.0) then   ! no file is a first start; a file that is there and cannot be opened is kept as it is (3.-105)
     inquire(file=trim(dir)//'/compound_calls.txt',exist=lthere)
     if(lthere) call remember_unreadable()
     return
  endif
  do
     read(iu,'(a)',iostat=ios) line
     if(ios.gt.0) call remember_unreadable()   ! a read error part-way: what was read is used, the file kept (3.-105)
     if(ios.ne.0) exit
     line=adjustl(line)
     if(line(1:1).eq.'#' .or. len_trim(line).eq.0) cycle
     i=index(line,' ')
     if(i.lt.4 .or. i.gt.12) cycle
     cw=line(1:i-1)
     read(line(i:),*,iostat=ios) nd
     if(ios.ne.0) cycle
     if(nd.lt.19000101 .or. nd.gt.99991231 .or. mod(nd/100,100).lt.1 .or. mod(nd/100,100).gt.12 .or. mod(nd,100).lt.1) cycle
     if(ntoday.gt.0 .and. remjday(ntoday)-remjday(nd).gt.NREMAGE) cycle
     if(.not.hashed_call(cw)) cycle
     call remember_add(cw,nd,2)
  enddo
  close(iu,iostat=ios)
  return
end subroutine remember_load

subroutine feed_refresh(dir)
! CE3TSK 2026-11-16 (TODO 3.-263): the feed's compound calls read again when their file is another than at the last
! look - its size or its time: asked at the start of every decode (fillhash), one question of the file system. The
! program writes the file at most once a minute, so two versions never share a second.
  character(len=*), intent(in) :: dir
  integer :: ivals(13),ios,nsize,ntime

  if(.not.lremember) return
  call stat(trim(dir)//'/compound_calls_feed.txt',ivals,ios)
  if(ios.ne.0) then; nsize=-2; ntime=-2; else; nsize=ivals(8); ntime=ivals(10); endif
  if(nsize.eq.nfeedsize .and. ntime.eq.nfeedtime) return
  nfeedsize=nsize; nfeedtime=ntime
  call feed_load(dir)
  return
end subroutine feed_refresh

subroutine feed_load(dir)
! CE3TSK 2026-11-16 (TODO 3.-263): dir/compound_calls_feed.txt, whole - a line is a call and the day it was last
! reported (yyyymmdd), as in compound_calls.txt; a line that is no such call, a date that is none, a call not reported
! for NFEEDAGE days, my own call and a call already taken are passed over; MAXFEED calls at most, the file's first.
! No file: no calls. The decoder never writes this file.
  character(len=*), intent(in) :: dir
  character(len=80) :: line
  character*13 cw
  integer iu,ios,nd,i,n22,k
  logical lhave

  nfeed=0
  open(newunit=iu,file=trim(dir)//'/compound_calls_feed.txt',status='old',action='read',iostat=ios)
  if(ios.ne.0) then
     if(lremtrace) write(0,'(a)') 'feed no list'
     return
  endif
  do
     read(iu,'(a)',iostat=ios) line
     if(ios.ne.0) exit
     line=adjustl(line)
     if(line(1:1).eq.'#' .or. len_trim(line).eq.0) cycle
     i=index(line,' ')
     if(i.lt.4 .or. i.gt.12) cycle
     cw=line(1:i-1)
     read(line(i:),*,iostat=ios) nd
     if(ios.ne.0) cycle
     if(nd.lt.19000101 .or. nd.gt.99991231 .or. mod(nd/100,100).lt.1 .or. mod(nd/100,100).gt.12 .or. mod(nd,100).lt.1) cycle
     if(ntoday.gt.0 .and. remjday(ntoday)-remjday(nd).gt.NFEEDAGE) cycle
     if(.not.hashed_call(cw)) cycle
     if(cw.eq.mycall13) cycle
     n22=ihashcall(cw,22); lhave=.false.
     do k=1,nfeed
        if(feedhash(k).eq.n22 .and. feedcall(k).eq.cw) then; lhave=.true.; exit; endif
     enddo
     if(lhave) cycle
     if(nfeed.ge.MAXFEED) exit
     nfeed=nfeed+1; feedcall(nfeed)=cw; feedhash(nfeed)=n22
  enddo
  close(iu,iostat=ios)
  if(lremtrace) write(0,'(a,i0,a)') 'feed read ',nfeed,' calls'
  return
end subroutine feed_load

subroutine remember_hide(msg37,crem)
! CE3TSK 2026-10-15 (TODO 3.-106): the message as the phantom checks judge an a-priori decode - crem, the call hash22
! took from the remembered list (remhit), written <...> as if no table had held it. The decoders hand over a copy;
! what they show keeps the call. The message has lost its brackets (delbraces), so the call is found as a word.
  character*37, intent(inout) :: msg37
  character*13, intent(in) :: crem
  integer i,n

  n=len_trim(crem)
  if(n.lt.3) return
  if(msg37(1:n+1).eq.crem(1:n)//' ') then
     msg37='<...>'//msg37(n+1:)
  else
     i=index(msg37,' '//crem(1:n)//' ')
     if(i.gt.0) msg37=msg37(1:i)//'<...>'//msg37(i+n+1:)
  endif
  return
end subroutine remember_hide

subroutine remember_unreadable()
! CE3TSK 2026-10-15 (TODO 3.-105): the list on disk is there but could not be read whole - this run never writes over it
  lremnosave=.true.
  if(lremtrace) write(0,'(a)') 'remember the list on disk could not be read whole - it is not written in this run'
  return
end subroutine remember_unreadable

subroutine remember_save(dir)
! CE3TSK 2026-10-15: the confirmed calls to dir/compound_calls.txt, through a new file renamed over the old one.
! (3.-105, the review) A full disk wrote an empty or cut .new and renamed it over the list. gfortran (13) does not
! report a failed write - write(2) gives ENOSPC and the statement's iostat stays 0 -, so the .new is measured once it
! is closed: its size must be the bytes written (with LF or CRLF line ends). A failure removes the .new, leaves the list
! on disk as it was, and the calls are written again ten minutes on (the list stays dirty). A list that could not be
! read whole at the start (remember_unreadable) is never written over.
  character(len=*), intent(in) :: dir
  character(len=*), parameter :: chead1= &
       '# JTDX_contest: nonstandard calls decoded in full in two periods or more, kept 365 days - a 22-bit'
  character(len=*), parameter :: chead2= &
       '# hash the decoder has not seen since the band or mode changed is read from here. Call, day last heard.'
  integer iu,ios,ios2,i,n,nbytes,nsize

  if(.not.lremember .or. lremnosave) return
  lremnew=.false.; nremwrite=nsecrun   ! the next try: a newly confirmed call, or ten minutes on
  open(newunit=iu,file=trim(dir)//'/compound_calls.txt.new',status='replace',action='write',iostat=ios)
  if(ios.ne.0) go to 90
  write(iu,'(a)',iostat=ios) chead1
  if(ios.eq.0) write(iu,'(a)',iostat=ios) chead2
  n=0; nbytes=len(chead1)+len(chead2)+2
  do i=1,nrem
     if(ios.ne.0) exit
     if(remseen(i).ge.2) then
        write(iu,'(a,1x,i8.8)',iostat=ios) trim(remcall(i)),remday(i)
        n=n+1; nbytes=nbytes+len_trim(remcall(i))+10
     endif
  enddo
  if(ios.eq.0) flush(iu,iostat=ios)
  if(ios.ne.0) then
     close(iu,status='delete',iostat=ios2); go to 90
  endif
  close(iu,iostat=ios)
  if(ios.eq.0) then   ! what reached the disk: every byte, or it failed
     inquire(file=trim(dir)//'/compound_calls.txt.new',size=nsize,iostat=ios)
     if(ios.eq.0 .and. nsize.ne.nbytes .and. nsize.ne.nbytes+n+2) ios=1
  endif
  if(ios.ne.0) then
     open(newunit=iu,file=trim(dir)//'/compound_calls.txt.new',status='old',iostat=ios2)
     if(ios2.eq.0) close(iu,status='delete',iostat=ios2)
     go to 90
  endif
  call rename(trim(dir)//'/compound_calls.txt.new',trim(dir)//'/compound_calls.txt',ios)
  if(ios.ne.0) then   ! where a rename does not replace a file (Windows): the old one goes first
     open(newunit=iu,file=trim(dir)//'/compound_calls.txt',status='old',iostat=ios2)
     if(ios2.eq.0) close(iu,status='delete',iostat=ios2)
     call rename(trim(dir)//'/compound_calls.txt.new',trim(dir)//'/compound_calls.txt',ios)
     if(ios.ne.0) go to 90   ! the complete .new stays on disk
  endif
  lremdirty=.false.
  if(lremtrace) write(0,'(a,i0,a)') 'remember saved ',n,' calls'
  return
90 if(lremtrace) write(0,'(a)') 'remember save FAILED - the list on disk kept, written again ten minutes on'
  return
end subroutine remember_save

subroutine hash_clock(nutc)
! CE3TSK 2026-10-15: the decoder's own clock for sent12time, in seconds, from each FT period's UTC (hhmmss) - the program
! sends nothing new for it. Across midnight it runs on; a period earlier in the day than the last one counts as the next
! day's, so all that was heard is old then; a re-decode of the same period moves nothing (test/decode/myhash.sh).
! (3.-108) The UTC has no date: 10:00 one day and 10:05 the next made five minutes, and what was heard a day ago counted
! as heard just now. The decoder's wall clock (date_and_time: it runs on while the computer sleeps) decides when it has
! moved on by more than 12 hours since the last period - file mode's wall clock does not, its files say the time.
! (3.-113, the review 3.-111 D2, D3) Called for a fresh period on the air only (decoder.f90): Decode pressed again 13
! hours later moved it on by 13 hours, and a compound call heard in one period was taken for one heard in two.
  integer, intent(in) :: nutc
  integer nsec,ndelta
  integer(8) nwall

  nsec=3600*(nutc/10000)+60*mod(nutc/100,100)+mod(nutc,100)
  ndelta=0
  if(nsecday.ge.0) ndelta=mod(nsec-nsecday+86400,86400)
  nwall=wall_seconds()+nwallskip
  if(nwalllast.ge.0) then
     if(nwall-nwalllast.gt.43200_8 .and. nwall-nwalllast.gt.int(ndelta,8)) ndelta=int(min(nwall-nwalllast,864000_8))   ! 10 days at most: as old as any
  endif
  nwalllast=nwall
  nsecrun=nsecrun+ndelta; nsecday=nsec
  return
end subroutine hash_clock

integer(8) function wall_seconds()
! CE3TSK 2026-10-15 (3.-108): the wall clock in seconds - days since a fixed day (the civil calendar) and the time of day
  integer v(8)

  call date_and_time(values=v)
  wall_seconds=days_from_civil(v(1),v(2),v(3))*86400_8+3600_8*v(5)+60_8*v(6)+v(7)-60_8*v(4)   ! v(4): minutes from UTC
  return
end function wall_seconds

integer(8) function days_from_civil(y0,m0,d)
! CE3TSK 2026-10-16 (TODO 3.-110): the day number of the civil (Gregorian) date y0-m0-d, counted from a fixed day - only
! differences mean anything. March is the year's first month here, so February's last day, 28 or 29, ends it
! (test/fortran/hashclock_unit: every day from 1899 to 2101 one more than the day before, and known spans)
  integer, intent(in) :: y0,m0,d
  integer(8) y,m

  y=y0; m=m0
  if(m.le.2) then; y=y-1; m=m+12; endif
  days_from_civil=365_8*y+y/4-y/100+y/400+(153_8*(m-3)+2)/5+d
  return
end function days_from_civil

subroutine pack77(msg0,i3,n3,c77,ntxhash)

  use packjt
  character*37 msg,msg0
  character*18 c18
  character*13 w(19)
  character*77 c77
  integer nw(19)
  integer ntel(3)
  integer, intent(in) :: ntxhash

  msg=msg0
  i3_hint=i3
  n3_hint=n3
  i3=-1
  n3=-1
  if(i3_hint.eq.0 .and. n3_hint.eq.5) go to 5

! Convert msg to upper case; collapse multiple blanks; parse into words.
  call split77(msg,nwords,nw,w)
  if(msg(1:3).eq.'CQ ' .or. msg(1:3).eq.'DE ' .or. msg(1:4).eq.'QRZ ') go to 100

! Check 0.1 (DXpedition mode)
  call pack77_01(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0 .or. n3.ge.1) go to 900
! Check 0.2 (EU VHF contest exchange)
!  call pack77_02(nwords,w,i3,n3,c77)
!  if(i3.ge.0) go to 900

! Check 0.3 and 0.4 (ARRL Field Day exchange)
  call pack77_03(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0) go to 900
  if(nwords.ge.2) go to 100

  ! Check 0.5 (telemetry)
5  i0=index(msg,' ')
  c18=msg(1:i0-1)
  c18=adjustr(c18)
  ntel=-99
  read(c18,1005,err=6) ntel
1005 format(3z6)
  if(ntel(1).ge.2**23) go to 800
6 if(ntel(1).ge.0 .and. ntel(2).ge.0 .and. ntel(3).ge.0) then
     i3=0
     n3=5
     write(c77,1006) ntel,n3,i3
1006 format(b23.23,2b24.24,2b3.3)
     go to 900
  endif

100 call pack77_06(nwords,w,i3,n3,c77,i3_hint,n3_hint,ntxhash)
  if(i3.ge.0) go to 900

! Check Type 1 (Standard 77-bit message) or Type 2, with optional "/P"
  call pack77_1(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0) go to 900

! Check Type 3 (ARRL RTTY contest exchange)
  call pack77_3(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0) go to 900

! Check Type 4 (One nonstandard call and one hashed call)
  call pack77_4(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0) go to 900

! Check Type 5 (EU VHF Contest with 2 hashed calls, report, serial, and grid6)
  call pack77_5(nwords,w,i3,n3,c77,ntxhash)
  if(i3.ge.0) go to 900

! It defaults to free text
800 i3=0
  n3=0
  msg(14:)='                        '
  call packtext77(msg(1:13),c77(1:71))
  write(c77(72:77),'(2b3.3)') n3,i3

900 return
end subroutine pack77

subroutine unpack77(c77,nrx,msg,unpk77_success,nthr)
!
! nrx=1 when unpacking a received message
! nrx=0 when unpacking a to-be-transmitted message
! the value of nrx is used to decide when mycall13 or dxcall13 should
! be used in place of a callsign from the hashtable
!
  parameter (NSEC=85)      !Number of ARRL Sections
  parameter (NUSCAN=65)    !Number of US states and Canadian provinces
  parameter (MAXGRID4=32400)
  integer*8 n58
  integer ntel(3)
  character*77 c77
  character*37 msg
  character*13 call_1,call_2,call_3,call_1a
  character*11 c11
  character*3 crpt,cntx,cpfx
  character*3 cmult(NUSCAN)
  character*6 cexch,grid6
  character*4 grid4,cserial
  character*3 csec(NSEC)
  character*38 c
  character*36 a2
  logical unpk28_success,unpk77_success,unpkg4_success
  integer, intent(in) :: nthr

  data a2/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/,nzzz/46656/
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/'/
  data csec/                                                         &
       "AB ","AK ","AL ","AR ","AZ ","BC ","CO ","CT ","DE ","EB ",  &       
       "EMA","ENY","EPA","EWA","GA ","GTA","IA ","ID ","IL ","IN ",  &       
       "KS ","KY ","LA ","LAX","MAR","MB ","MDC","ME ","MI ","MN ",  &       
       "MO ","MS ","MT ","NC ","ND ","NE ","NFL","NH ","NL ","NLI",  &       
       "NM ","NNJ","NNY","NT ","NTX","NV ","OH ","OK ","ONE","ONN",  &       
       "ONS","OR ","ORG","PAC","PR ","QC ","RI ","SB ","SC ","SCV",  &       
       "SD ","SDG","SF ","SFL","SJV","SK ","SNJ","STX","SV ","TN ",  &       
       "UT ","VA ","VI ","VT ","WCF","WI ","WMA","WNY","WPA","WTX",  &       
       "WV ","WWA","WY ","DX ","PE "/
  data cmult/                                                        &
       "AL ","AK ","AZ ","AR ","CA ","CO ","CT ","DE ","FL ","GA ",  &
       "HI ","ID ","IL ","IN ","IA ","KS ","KY ","LA ","ME ","MD ",  &
       "MA ","MI ","MN ","MS ","MO ","MT ","NE ","NV ","NH ","NJ ",  &
       "NM ","NY ","NC ","ND ","OH ","OK ","OR ","PA ","RI ","SC ",  &
       "SD ","TN ","TX ","UT ","VT ","VA ","WA ","WV ","WI ","WY ",  &
       "NB ","NS ","QC ","ON ","MB ","SK ","AB ","BC ","NWT","NF ",  &
       "LB ","NU ","YT ","PEI","DC "/

  unpk77_success=.true.

! Check for bad data
  do i=1,77
     if(c77(i:i).ne.'0' .and. c77(i:i).ne.'1') then
        msg='failed unpack'
        unpk77_success=.false.
        return
     endif
  enddo

  if(nrx.eq.1 .and. nthr.ge.1 .and. nthr.le.24) lastfull(nthr)=''   ! CE3TSK 2026-10-15: note_decode (slices 1-24: 3.-107)
  if(nrx.eq.1 .and. nthr.ge.1 .and. nthr.le.24) lastsender(nthr)=''   ! CE3TSK 2026-10-15 (3.-108): note_sender, note_decode
  if(nrx.eq.1 .and. nthr.ge.1 .and. nthr.le.24) remhit(nthr)=''   ! CE3TSK 2026-10-15 (3.-106): hash22 sets it again
  read(c77(72:77),'(2b3)') n3,i3
  msg=repeat(' ',37)
  if(i3.eq.0 .and. n3.eq.0) then
! 0.0  Free text
     call unpacktext77(c77(1:71),msg(1:13))
     msg(14:)='                        '
     msg=adjustl(msg)
     if(msg(1:1).eq.' ') then
        unpk77_success=.false.
        return
     endif
  else if(i3.eq.0 .and. n3.eq.1) then
! 0.1  K1ABC RR73; W9XYZ <KH1/KH7Z> -11   28 28 10 5       71   DXpedition Mode
     read(c77,1010) n28a,n28b,n10,n5
1010 format(2b28,b10,b5)
     irpt=2*n5 - 30
     write(crpt,1012) irpt
1012 format(i3.2)
     if(irpt.ge.0) crpt(1:1)='+'
     call unpack28(n28a,call_1,unpk28_success,nthr) 
     if(.not.unpk28_success .or. n28a.le.2) unpk77_success=.false.
     call unpack28(n28b,call_2,unpk28_success,nthr)
     if(.not.unpk28_success .or. n28b.le.2) unpk77_success=.false.
     call hash10(n10,call_3,nthr)
     if(nrx.eq.1) then
       if(dxcall13_set .and. hashdx10.eq.n10) then; call_3='<'//trim(dxcall13)//'>'
       elseif(.not.dxcall13_set .and. .not.lcommonft8b .and. hashdx10.eq.n10) then; call_3='<'//trim(dxcall13_0)//'>'
       elseif(.not.dxcall13_set .and. .not.lcommonft8b .and. hashdx10.ne.n10) then; call_3=trim(call_3)
       elseif(.not.dxcall13_set .and. lcommonft8b .and. hashdx10.eq.n10)  then; call_3='<'//trim(dxcall13_0)//'>'
       elseif(.not.dxcall13_set .and. lcommonft8b .and. hashdx10.ne.n10)  then; call_3='<...>'
       else; call_3='<...>'
       endif
     endif
     if(nrx.eq.0 .and. mycall13_set .and. n10.eq.hashmy10) call_3='<'//trim(mycall13)//'>'
     msg=trim(call_1)//' RR73; '//trim(call_2)//' '//trim(call_3)//' '//crpt

  else if(i3.eq.0 .and. n3.eq.2) then
     unpk77_success=.false.
  else if(i3.eq.0 .and. (n3.eq.3 .or. n3.eq.4)) then
! 0.3   WA9XYZ KA1ABC R 16A EMA            28 28 1 4 3 7    71   ARRL Field Day
! 0.4   WA9XYZ KA1ABC R 32A EMA            28 28 1 4 3 7    71   ARRL Field Day
     read(c77,1030) n28a,n28b,ir,intx,nclass,isec
1030 format(2b28,b1,b4,b3,b7)
     if(isec.gt.NSEC .or. isec.lt.1) then
         unpk77_success=.false.
         isec=1
     endif
     call unpack28(n28a,call_1,unpk28_success,nthr)
     if(.not.unpk28_success .or. n28a.le.2) unpk77_success=.false.
     call unpack28(n28b,call_2,unpk28_success,nthr)
     if(.not.unpk28_success .or. n28b.le.2) unpk77_success=.false.
     ntx=intx+1
     if(n3.eq.4) ntx=ntx+16
     write(cntx(1:2),1032) ntx
1032 format(i2)
     cntx(3:3)=char(ichar('A')+nclass)
     if(ir.eq.0 .and. ntx.lt.10) msg=trim(call_1)//' '//trim(call_2)//     &
          cntx//' '//csec(isec)
     if(ir.eq.1 .and. ntx.lt.10) msg=trim(call_1)//' '//trim(call_2)//     &
          ' R'//cntx//' '//csec(isec)
     if(ir.eq.0 .and. ntx.ge.10) msg=trim(call_1)//' '//trim(call_2)//     &
          ' '//cntx//' '//csec(isec)
     if(ir.eq.1 .and. ntx.ge.10) msg=trim(call_1)//' '//trim(call_2)//     &
          ' R '//cntx//' '//csec(isec)

  else if(i3.eq.0 .and. n3.eq.5) then
! 0.5   0123456789abcdef01                 71               71   Telemetry (18 hex)
     if(.not.LTELEMETRY_DECODE) unpk77_success=.false.   ! CE3TSK: see the switch at the top of the module
     read(c77,1006) ntel
1006 format(b23,2b24)
     write(msg,1007) ntel
1007 format(3z6.6)
     do i=1,18
        if(msg(i:i).ne.'0') exit
        msg(i:i)=' '
     enddo
     msg=adjustl(msg)

  else if(i3.eq.0 .and. n3.eq.6) then
     read(c77(49:50),'(2b1)') j2a,j2b
     itype=2
     if(j2b.eq.0 .and. j2a.eq.0) itype=1
     if(j2b.eq.0 .and. j2a.eq.1) itype=3
     if(itype.eq.1) then
! WSPR Type 1
        read(c77,2010) n28,igrid4,idbm
2010    format(b28.28,b15.15,b5.5)
        idbm=nint(idbm*10.0/3.0)
        call unpack28(n28,call_1,unpk28_success,nthr) 
        if(.not.unpk28_success) unpk77_success=.false.
        call to_grid4(igrid4,grid4,unpkg4_success)
        if(.not.unpkg4_success) unpk77_success=.false.
        write(crpt,'(i3)') idbm
        msg=trim(call_1)//' '//grid4//' '//trim(adjustl(crpt))
        if (unpk77_success) call save_hash_call(call_1,nthr) !### Is this OK here? ###

     else if(itype.eq.2) then
! WSPR Type 2
        read(c77,2020) n28,npfx,idbm
2020    format(b28.28,b16.16,b5.5)
        idbm=nint(idbm*10.0/3.0)        
        call unpack28(n28,call_1,unpk28_success,nthr) 
        if(.not.unpk28_success) unpk77_success=.false.
        write(crpt,'(i3)') idbm
        cpfx='   '
        if(npfx.lt.nzzz) then
! Prefix
           do i=3,1,-1
              j=mod(npfx,36)+1
              cpfx(i:i)=a2(j:j)
              npfx=npfx/36
              if(npfx.eq.0) exit
           enddo
           msg=trim(adjustl(cpfx))//'/'//trim(call_1)//' '//trim(adjustl(crpt))
           call_1a=trim(adjustl(cpfx))//'/'//trim(call_1)
           call save_hash_call(call_1a,nthr)  !### Is this OK here? ###
        else
! Suffix
           npfx=npfx-nzzz
           if(npfx.le.35) then
              cpfx(1:1)=a2(npfx+1:npfx+1)
           else if(npfx.gt.35 .and. npfx.le.1295) then
              cpfx(1:1)=a2(npfx/36+1:npfx/36+1)
              cpfx(2:2)=a2(mod(npfx,36)+1:mod(npfx,36)+1)
           else if(npfx.gt.1295 .and. npfx.le.12959) then
              cpfx(1:1)=a2(npfx/360+1:npfx/360+1)
              cpfx(2:2)=a2(mod(npfx/10,36)+1:mod(npfx/10,36)+1)
              cpfx(3:3)=a2(mod(npfx,10)+1:mod(npfx,10)+1)
           else
              unpk77_success=.false.
              return
           endif
           msg=trim(call_1)//'/'//trim(adjustl(cpfx))//' '//trim(adjustl(crpt))
           call_1a=trim(call_1)//'/'//trim(adjustl(cpfx))
           call save_hash_call(call_1a,nthr)  !### Is this OK here? ###
        endif
        
     else if(itype.eq.3) then
! WSPR Type 3
        read(c77,2030) n22,igrid6
2030    format(b22.22,b25.25)
        n28=n22+2063592
        call unpack28(n28,call_1,unpk28_success,nthr) 
        if(.not.unpk28_success) unpk77_success=.false.
        call to_grid(igrid6,grid6,unpkg4_success)
        if(.not.unpkg4_success) unpk77_success=.false.
        msg=trim(call_1)//' '//grid6
     endif
  
  else if(i3.eq.0 .and. n3.gt.6) then
     unpk77_success=.false.

  else if(i3.eq.1 .or. i3.eq.2) then
! Type 1 (standard message) or Type 2 ("/P" form for EU VHF contest)
     read(c77,1000) n28a,ipa,n28b,ipb,ir,igrid4,i3
1000 format(2(b28,b1),b1,b15,b3)
     call unpack28(n28a,call_1,unpk28_success,nthr)
     if(nrx.eq.1 .and. mycall13_set .and. hashmy22.eq.(n28a-2063592)) then
        call_1='<'//trim(mycall13)//'>'
        unpk28_success=.true.
     endif
     if(.not.unpk28_success) unpk77_success=.false.
     call unpack28(n28b,call_2,unpk28_success,nthr)
     if(.not.unpk28_success) unpk77_success=.false.
     if(call_1(1:3).eq.'CQ_') call_1(3:3)=' '
     if(index(call_1,'<').le.0) then
        i=index(call_1,' ')
        if(i.ge.4 .and. ipa.eq.1 .and. i3.eq.1) call_1(i:i+1)='/R'
        if(i.ge.4 .and. ipa.eq.1 .and. i3.eq.2) call_1(i:i+1)='/P'
        if(i.ge.4) call add_call_to_recent_calls(call_1,nthr)
     endif
     if(index(call_2,'<').le.0) then
        i=index(call_2,' ')
        if(i.ge.4 .and. ipb.eq.1 .and. i3.eq.1) call_2(i:i+1)='/R'
        if(i.ge.4 .and. ipb.eq.1 .and. i3.eq.2) call_2(i:i+1)='/P'
        if(i.ge.4) then
           call add_call_to_recent_calls(call_2,nthr)
           call note_sender(call_2,nthr)   ! CE3TSK 2026-10-15: the second call is the one sending
        endif
     endif
! CE3TSK 2026-10-14 (review 3.-81): pack77 makes no type 1 or 2 of a hashed call beside a call that has a "/" - pack77_1
! returns ("if(w(1)(1:1).eq.'<' .and. index(w(2),'/').gt.0) return", and the other way round) and the message goes out
! as type 4. Such a decode is random bits: "<...> W9XYZ/P RR73" of type 2 passed the "/P" check of FT8 and FT4/FT2. The
! rule below for "<...> CALL/R GRID" is one case of it.
     if((call_1(1:1).eq.'<' .and. index(call_2,'/').gt.0) .or. (call_2(1:1).eq.'<' .and. index(call_1,'/').gt.0)) &
        unpk77_success=.false.
     if(igrid4.le.MAXGRID4) then
        call to_grid4(igrid4,grid4,unpkg4_success)
        if(.not.unpkg4_success) unpk77_success=.false.
        if(ir.eq.0) msg=trim(call_1)//' '//trim(call_2)//' '//grid4
        if(ir.eq.1) msg=trim(call_1)//' '//trim(call_2)//' R '//grid4
        if(msg(1:3).eq.'CQ ' .and. ir.eq.1) unpk77_success=.false.
!out of current realisation of protocol: GRID is always dropped at WSJT-X/JTDX transmission of the messages below
!           i3          n3
!           1           0
!110015 -23  0.5 1450 ~ <...> Y96IHQ/R GL12
!112215 -23  0.0 1606 ~ <...> 3U1TBM/R CC65
!000102 -23  0.5  801 ~ <...> NV3QHV/R JF62
        if(ir.eq.0 .and. call_1(1:1).eq.'<' .and. grid4.ne.'RR73') then ! hash value can also be associated with a valid callsign
          nlencall2=len_trim(call_2)
          if(nlencall2.gt.1) then
            if(call_2(nlencall2-1:nlencall2).eq.'/R') unpk77_success=.false.
          endif
        endif
     else
        irpt=igrid4-MAXGRID4
! CE3TSK: a transmitter encodes reports -50..+49 only (irpt 5..105, see pack77 below); a larger
! value is a phantom decode - random bits behind an a-priori callsign passing the CRC - that
! used to print as "CE3TSK JW1GPY/R 216"
        if(irpt.gt.105) unpk77_success=.false.
        if(irpt.eq.1) msg=trim(call_1)//' '//trim(call_2)
        if(irpt.eq.2) msg=trim(call_1)//' '//trim(call_2)//' RRR'
        if(irpt.eq.3) msg=trim(call_1)//' '//trim(call_2)//' RR73'
        if(irpt.eq.4) msg=trim(call_1)//' '//trim(call_2)//' 73'
        if(irpt.ge.5) then
           isnr=irpt-35
           if(isnr.gt.50) isnr=isnr-101
           write(crpt,'(i3.2)') isnr
           if(crpt(1:1).eq.' ') crpt(1:1)='+'
           if(ir.eq.0) msg=trim(call_1)//' '//trim(call_2)//' '//crpt
           if(ir.eq.1) msg=trim(call_1)//' '//trim(call_2)//' R'//crpt
        endif
        if(msg(1:3).eq.'CQ ' .and. irpt.ge.2) unpk77_success=.false.
     endif

  else if(i3.eq.3) then
! Type 3: ARRL RTTY Contest
     if(.not.LRTTYRU_DECODE) unpk77_success=.false.   ! CE3TSK: see the switch at the top of the module
     read(c77,1040) itu,n28a,n28b,ir,irpt,nexch,i3
1040 format(b1,2b28.28,b1,b3.3,b13.13,b3.3)
     write(crpt,1042) irpt+2
1042 format('5',i1,'9')
     nserial=nexch
     imult=-1
     if(nexch.gt.8000) then
        imult=nexch-8000
        nserial=-1
     endif
     call unpack28(n28a,call_1,unpk28_success,nthr)
     if(.not.unpk28_success) unpk77_success=.false.
     call unpack28(n28b,call_2,unpk28_success,nthr)
     if(.not.unpk28_success) unpk77_success=.false.
     imult=0
     nserial=0
     if(nexch.gt.8000) imult=nexch-8000
     if(nexch.lt.8000) nserial=nexch
     
     if(imult.ge.1 .and.imult.le.NUSCAN) then
        if(itu.eq.0 .and. ir.eq.0) msg=trim(call_1)//' '//trim(call_2)//             &
             ' '//crpt//' '//cmult(imult)
        if(itu.eq.1 .and. ir.eq.0) msg='TU; '//trim(call_1)//' '//trim(call_2)//     &
             ' '//crpt//' '//cmult(imult)
        if(itu.eq.0 .and. ir.eq.1) msg=trim(call_1)//' '//trim(call_2)//             &
             ' R '//crpt//' '//cmult(imult)
        if(itu.eq.1 .and. ir.eq.1) msg='TU; '//trim(call_1)//' '//trim(call_2)//     &
             ' R '//crpt//' '//cmult(imult)
     else if(nserial.ge.1 .and. nserial.le.7999) then
        write(cserial,'(i4.4)') nserial
        if(itu.eq.0 .and. ir.eq.0) msg=trim(call_1)//' '//trim(call_2)//             &
             ' '//crpt//' '//cserial
        if(itu.eq.1 .and. ir.eq.0) msg='TU; '//trim(call_1)//' '//trim(call_2)//     &
             ' '//crpt//' '//cserial
        if(itu.eq.0 .and. ir.eq.1) msg=trim(call_1)//' '//trim(call_2)//             &
             ' R '//crpt//' '//cserial
        if(itu.eq.1 .and. ir.eq.1) msg='TU; '//trim(call_1)//' '//trim(call_2)//     &
             ' R '//crpt//' '//cserial
     endif

  else if(i3.eq.4) then
! Type 4     
     read(c77,1050) n12,n58,iflip,nrpt,icq
1050 format(b12,b58,b1,b2,b1)
     do i=11,1,-1
        j=mod(n58,38)+1
        c11(i:i)=c(j:j)
        n58=n58/38
     enddo
     call hash12(n12,call_3,nthr)
     if(iflip.eq.0) then       ! 12 bit hash for TO call
        call_1=call_3          
        call_2=adjustl(c11)//'  '
        call add_call_to_recent_calls(call_2,nthr)
        call note_sender(call_2,nthr)
        if(nrx.eq.1 .and. nthr.ge.1 .and. nthr.le.24) lastfull(nthr)=call_2   ! CE3TSK 2026-10-15: the full call (note_decode)
! CE3TSK 2026-10-15 (TODO 3.-97): a hash that is mine is my call - when the sender is my DX call, as before, and now
! also unless a station of that hash was heard SENDING in the last NSENT12AGE seconds (then it is that station's). It
! was my call only when no call at all sat under the hash in calls12, which every call decoded since the band change
! fills, called or calling: a compound call answering my CQ read as answering a station that was not on the air.
! (3.-105, the review) Never the sender itself: a caller whose own hash is mine (PJ4/K5EF's is 692, as CE3TSK's) is
! noted as sending when it calls, and its next call read "PJ4/K5EF PJ4/K5EF" - no station calls itself.
        if(nrx.eq.1 .and. mycall13_set .and. n12.eq.hashmy12) then
           if(dxcall13_set .and. call_2.eq.dxcall13) then
              call_1='<'//trim(mycall13)//'>'
           else if(len_trim(sent12call(n12)).gt.0 .and. sent12call(n12).ne.call_2 .and. &
                   nsecrun-sent12time(n12).le.NSENT12AGE) then
              call_1='<'//trim(sent12call(n12))//'>'
           else
              call_1='<'//trim(mycall13)//'>'
           endif
        endif
     else                      ! 12 bit hash for DE call
        call_1=adjustl(c11)
        call_2=call_3          
        call add_call_to_recent_calls(call_1,nthr)
        if(nrx.eq.1 .and. nthr.ge.1 .and. nthr.le.24) lastfull(nthr)=call_1   ! CE3TSK 2026-10-15: the full call (note_decode)
        if(nrx.eq.0 .and.                        & 
           mycall13_set .and. & 
           n12.eq.hashmy12) call_2='<'//trim(mycall13)//'>'
     endif
     if(icq.eq.0) then
        if(nrpt.eq.0) msg=trim(call_1)//' '//trim(call_2)
        if(nrpt.eq.1) msg=trim(call_1)//' '//trim(call_2)//' RRR'
        if(nrpt.eq.2) msg=trim(call_1)//' '//trim(call_2)//' RR73'
        if(nrpt.eq.3) msg=trim(call_1)//' '//trim(call_2)//' 73'
     else
        msg='CQ '//trim(call_2)
     endif
     if(call_2(1:1).lt.':' .and. call_2(1:1).gt.'/' .and. call_2(2:2).lt.':' .and. call_2(2:2).gt.'/') unpk77_success=.false.
     if(len_trim(call_2).eq.11) then
       ispace=index(call_2,' '); if(ispace.gt.0 .and. ispace.lt.12) unpk77_success=.false.
       islash=index(call_2,'/'); if(islash.eq.1 .or. islash.eq.2 .or. islash.eq.11 .or. (islash.eq.10 .and. &
       call_2(11:11).gt.'@' .and. call_2(11:11).lt.'[' .and. call_2(11:11).ne.'P')) unpk77_success=.false.
       if(islash.lt.6 .and. call_2(11:11).lt.':' .and. call_2(11:11).gt.'/') unpk77_success=.false.
     endif
     if(msg(1:3).ne.'CQ ') then
       if(call_1(1:1).lt.':' .and. call_1(1:1).gt.'/' .and. call_1(2:2).lt.':' .and.call_1(2:2).gt.'/') unpk77_success=.false.
       if(len_trim(call_1).eq.11) then
         ispace=index(call_1,' '); if(ispace.gt.0 .and. ispace.lt.12) unpk77_success=.false.
         islash=index(call_1,'/'); if(islash.eq.1 .or. islash.eq.2 .or. islash.eq.11 .or. (islash.eq.10 .and. &
         call_1(11:11).gt.'@' .and. call_1(11:11).lt.'[' .and. call_1(11:11).ne.'P')) unpk77_success=.false.
         if(islash.lt.6 .and. call_1(11:11).lt.':' .and. call_1(11:11).gt.'/') unpk77_success=.false.
       endif
     endif
     nmsglen=len_trim(msg)
! protocol violations, also reported at wrong TX message packing
! prevent broken message transmission
     if(unpk77_success .and. nmsglen.gt.0) then
       indxp=index(msg,'/P ')
       if((icq.eq.0 .and. nrpt.eq.0 .and. (indxp.lt.1 .or. indxp.gt.7)) .or. icq.eq.1) then
! -23 -3.3 N0S/W45ETOE <...>
!071445 -14  0.1  779 ~ <...>
!071445 -14  0.1  779 ~ W5JZ  ! hash was associated
! CQ <...>
! with exception to broken by packing message 'JQ1AHT/P <JL1LOF/1> -15' wrongly being transmitted as type 4 message 'JQ1AHT/P <JL1LOF/1>'
         if(msg(nmsglen:nmsglen).eq.'>') unpk77_success=.false.
       endif
     endif
! <...> /BZZ/0ZZ/C
! <...> ZZZZ/0Z/Z/
! <...> OZZZZ/0ZZZ/
! <...> 0I/IZZZ/O K
! <...> J/IZZZ/O K
     if(unpk77_success .and. iflip.eq.0 .and. icq.eq.0 .and. nrpt.eq.0) then
       nlencall2=len_trim(call_2)
       if(nlencall2.gt.9) then
         if(call_2(1:1).eq.'/' .or. call_2(nlencall2:nlencall2).eq.'/') unpk77_success=.false.
         nindxspace=index(call_2,' ')
         if(nindxspace.gt.0 .and. nindxspace.lt.nlencall2) unpk77_success=.false.
       endif
     endif

  else if(i3.eq.5) then
     
! Type 5  <PA3XYZ> <G4ABC/P> R 590003 IO91NP      h12 h22 r1 s3 S11 g25
! EU VHF contest
     read(c77,1060) n12,n22,ir,irpt,iserial,igrid6
1060 format(b12,b22,b1,b3,b11,b25)
     if(igrid6.lt.0 .or. igrid6.gt.18662399) then
        unpk77_success=.false.
        return
     endif
     call hash12(n12,call_1,nthr)
     if(n12.eq.hashmy12) call_1='<'//trim(mycall13)//'>'
     call hash22(n22,call_2,nthr)
     nrs=52+irpt
     write(cexch,1022) nrs,iserial
1022 format(i2,i4.4)
     call to_grid6(igrid6,grid6,unpk77_success)
     if(ir.eq.0) msg=trim(call_1)//' '//trim(call_2)//' '//cexch//' '//grid6
     if(ir.eq.1) msg=trim(call_1)//' '//trim(call_2)//' R '//cexch//' '//grid6

  else if(i3.ge.6) then ! i3 values 6 and 7 are not yet defined
     unpk77_success=.false.
  endif
  if(msg(1:4).eq.'CQ <') unpk77_success=.false.

  return
end subroutine unpack77

subroutine pack28(c13,n28,ntxhash)

! Pack a special token, a 22-bit hash code, or a valid base call into a 28-bit
! integer.

  parameter (NTOKENS=2063592,MAX22=4194304)
  logical is_digit,is_letter,lhashit
  character*13 c13
  character*6 callsign
  character*1 c
  character*4 c4
  character*37 a1
  character*36 a2
  character*10 a3
  character*27 a4
  integer, intent(in) :: ntxhash
  data a1/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/
  data a2/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/
  data a3/'0123456789'/
  data a4/' ABCDEFGHIJKLMNOPQRSTUVWXYZ'/
  
  is_digit(c)=c.ge.'0' .and. c.le.'9'
  is_letter(c)=c.ge.'A' .and. c.le.'Z'

  n28=-1
! Work-around for Swaziland prefix:
  if(c13(1:4).eq.'3DA0') callsign='3D0'//c13(5:7)
! Work-around for Guinea prefixes:
  if(c13(1:2).eq.'3X' .and. c13(3:3).ge.'A' .and.          &
       c13(3:3).le.'Z') callsign='Q'//c13(3:6)

! Check for special tokens first
  if(c13(1:3).eq.'DE ') then
     n28=0
     go to 900
  endif
  
  if(c13(1:4).eq.'QRZ ') then
     n28=1
     go to 900
  endif

  if(c13(1:3).eq.'CQ ') then
     n28=2
     go to 900
  endif

  if(c13(1:3).eq.'CQ_') then
     n=len(trim(c13))
     if(n.ge.4 .and. n.le.7) then
        nlet=0
        nnum=0
        do i=4,n
           c=c13(i:i)
           if(c.ge.'A' .and. c.le.'Z') nlet=nlet+1
           if(c.ge.'0' .and. c.le.'9') nnum=nnum+1
        enddo
        if(nnum.eq.3 .and. nlet.eq.0) then
           read(c13(4:3+nnum),*) nqsy
           n28=3+nqsy
           go to 900
        endif
        if(nlet.ge.1 .and. nlet.le.4 .and. nnum.eq.0) then
           c4=c13(4:n)
           c4=adjustr(c4)
           m=0
           do i=1,4
              j=0
              c=c4(i:i)
              if(c.ge.'A' .and. c.le.'Z') j=ichar(c)-ichar('A')+1
              m=27*m + j
           enddo
           n28=3+1000+m
           go to 900
        endif
     endif
  endif

  lhashit=.false.; if(ntxhash.eq.1) lhashit=.true.
! Check for <...> callsign
  if(c13(1:1).eq.'<')then
     call save_hash_txcall(c13,n10,n12,n22,lhashit)   !Save callsign in hash table
     i2=index(c13,'>')
     c13=c13(2:i2-1)
     n22=ihashcall(c13,22)
     n28=NTOKENS + n22
     go to 900
  endif

! Check for standard callsign
  iarea=-1
  n=len(trim(c13))
  do i=n,2,-1
     if(is_digit(c13(i:i))) exit
  enddo
  iarea=i                                   !Call-area digit
  npdig=0                                   !Digits before call area
  nplet=0                                   !Letters before call area
  do i=1,iarea-1
     if(is_digit(c13(i:i))) npdig=npdig+1
     if(is_letter(c13(i:i))) nplet=nplet+1
  enddo
  nslet=0
  do i=iarea+1,n
     if(is_letter(c13(i:i))) nslet=nslet+1
  enddo
  if(iarea.lt.2 .or. iarea.gt.3 .or. nplet.eq.0 .or.       &
       npdig.ge.iarea-1 .or. nslet.gt.3) then
! Treat this as a nonstandard callsign: compute its 22-bit hash
     call save_hash_txcall(c13,n10,n12,n22,lhashit)   !Save callsign in hash table
     n22=ihashcall(c13,22)
     n28=NTOKENS + n22
     go to 900
  endif
  
  n=len(trim(c13))
! This is a standard callsign
  call save_hash_txcall(c13,n10,n12,n22,lhashit)   !Save callsign in hash table
  if(iarea.eq.2) callsign=' '//c13(1:5)
  if(iarea.eq.3) callsign=c13(1:6)
  i1=index(a1,callsign(1:1))-1
  i2=index(a2,callsign(2:2))-1
  i3=index(a3,callsign(3:3))-1
  i4=index(a4,callsign(4:4))-1
  i5=index(a4,callsign(5:5))-1
  i6=index(a4,callsign(6:6))-1
  n28=36*10*27*27*27*i1 + 10*27*27*27*i2 + 27*27*27*i3 + 27*27*i4 + &
       27*i5 + i6
  n28=n28 + NTOKENS + MAX22

900 n28=iand(n28,ishft(1,28)-1)
  return
end subroutine pack28


subroutine unpack28(n28_0,c13,success,nthr)

  parameter (NTOKENS=2063592,MAX22=4194304)
  logical success
  character*13 c13
  character*37 c1
  character*36 c2
  character*10 c3
  character*27 c4
  integer, intent(in) :: nthr
  data c1/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/
  data c2/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/
  data c3/'0123456789'/
  data c4/' ABCDEFGHIJKLMNOPQRSTUVWXYZ'/

  success=.true.
  n28=n28_0
  if(n28.lt.NTOKENS) then
! Special tokens DE, QRZ, CQ, CQ_nnn, CQ_aaaa
     if(n28.eq.0) c13='DE           '
     if(n28.eq.1) c13='QRZ          '
     if(n28.eq.2) c13='CQ           '
     if(n28.le.2) go to 900
     if(n28.le.1002) then
        write(c13,1002) n28-3
1002    format('CQ_',i3.3)
        go to 900
     endif
     if(n28.le.532443) then
        n=n28-1003
        n0=n
        i1=n/(27*27*27)
        n=n-27*27*27*i1
        i2=n/(27*27)
        n=n-27*27*i2
        i3=n/27
        i4=n-27*i3
        c13=c4(i1+1:i1+1)//c4(i2+1:i2+1)//c4(i3+1:i3+1)//c4(i4+1:i4+1)
        c13=adjustl(c13)
        c13='CQ_'//c13(1:10)
        go to 900
     endif
  endif
  n28=n28-NTOKENS
  if(n28.lt.MAX22) then
! This is a 22-bit hash of a callsign
     n22=n28
     call hash22(n22,c13,nthr)     !Retrieve callsign from hash table
     go to 900
  endif
  
! Standard callsign
  n=n28 - MAX22
  i1=n/(36*10*27*27*27)
  n=n-36*10*27*27*27*i1
  i2=n/(10*27*27*27)
  n=n-10*27*27*27*i2
  i3=n/(27*27*27)
  n=n-27*27*27*i3
  i4=n/(27*27)
  n=n-27*27*i4
  i5=n/27
  i6=n-27*i5
  c13=c1(i1+1:i1+1)//c2(i2+1:i2+1)//c3(i3+1:i3+1)//c4(i4+1:i4+1)//     &
       c4(i5+1:i5+1)//c4(i6+1:i6+1)
  c13=adjustl(c13)

900 i0=index(c13,' ')

  if((i0.ne.0 .and. i0.lt.len(trim(c13))) .or. (c13(1:1).lt.':' .and. c13(1:1).gt.'/' .and. &
     c13(2:2).lt.':' .and. c13(2:2).gt.'/')) then
     c13='QU1RK'
     success=.false.
  endif

  return
end subroutine unpack28

subroutine split77(msg,nwords,nw,w)

! Convert msg to upper case; collapse multiple blanks; parse into words.

  character*37 msg
  character*13 w(19)
  character*1 c,c0
  character*6 bcall_1
  logical ok1
  integer nw(19)
    
  iz=len(trim(msg))
  j=0
  k=0
  n=0
  c0=' '
  w='             '
  do i=1,iz
     if(ichar(msg(i:i)).eq.0) msg(i:i)=' '
     c=msg(i:i)                                 !Single character
     if(c.eq.' ' .and. c0.eq.' ') cycle         !Skip leading/repeated blanks
     if(c.ne.' ' .and. c0.eq.' ') then
        k=k+1                                   !New word
        n=0
     endif
     j=j+1                                      !Index in msg
     n=n+1                                      !Index in word
     if(c.ge.'a' .and. c.le.'z') c=char(ichar(c)-32)  !Force upper case
     msg(j:j)=c
     if(n.le.13) w(k)(n:n)=c                    !Copy character c into word
     c0=c
  enddo
  iz=j                                          !Message length
  nwords=k                                      !Number of words in msg
  if(nwords.le.0) go to 900
  nw(k)=len(trim(w(k)))
  msg(iz+1:)='                                     '
  if(nwords.lt.3) go to 900
  call chkcall(w(3),bcall_1,ok1)
  if(ok1 .and. w(1)(1:3).eq.'CQ ') then
     w(1)='CQ_'//w(2)(1:10)             !Make "CQ " into "CQ_"
     w(2:12)=w(3:13)                    !Move all remeining words down by one
     nwords=nwords-1
  endif
  
900 return
end subroutine split77


subroutine pack77_01(nwords,w,i3,n3,c77,ntxhash)

! Pack a Type 0.1 message: DXpedition mode
! Example message:  "K1ABC RR73; W9XYZ <KH1/KH7Z> -11"   28 28 10 5

  character*13 w(19),c13
  character*77 c77
  character*6 bcall_1,bcall_2
  logical ok1,ok2,lhashit
  integer, intent(in) :: ntxhash

  if(nwords.ne.5) go to 900                !Must have 5 words
  if(trim(w(2)).ne.'RR73;') go to 900      !2nd word must be "RR73;"
  if(w(4)(1:1).ne.'<') go to 900           !4th word must have <...>
  if(index(w(4),'>').lt.1) go to 900
  n=-99
  read(w(5),*,err=1) n
1 if(n.eq.-99) go to 900                   !5th word must be a valid report
  n5=(n+30)/2
  if(n5.lt.0) n5=0
  if(n5.gt.31) n5=31
  call chkcall(w(1),bcall_1,ok1)
  if(.not.ok1) go to 900                   !1st word must be a valid basecall
  call chkcall(w(3),bcall_2,ok2)
  if(.not.ok2) go to 900                   !3rd word must be a valid basecall

! Type 0.1:  K1ABC RR73; W9XYZ <KH1/KH7Z> -11   28 28 10 5       71   DXpedition special msg
  i3=0
  n3=1
  call pack28(w(1),n28a,ntxhash)
  call pack28(w(3),n28b,ntxhash)
  lhashit=.false.; if(ntxhash.eq.1) lhashit=.true.
  call save_hash_txcall(w(4),n10,n12,n22,lhashit)
  i2=index(w(4),'>')
  c13=w(4)(2:i2-1)
  n10=ihashcall(c13,10)
  write(c77,1010) n28a,n28b,n10,n5,n3,i3
1010 format(2b28.28,b10.10,b5.5,2b3.3)
  
900 return
end subroutine pack77_01

subroutine pack77_03(nwords,w,i3,n3,c77,ntxhash)

! Check 0.3 and 0.4 (ARRL Field Day exchange)
! Example message:  WA9XYZ KA1ABC R 16A EMA       28 28 1 4 3 7    71  

  parameter (NSEC=85)      !Number of ARRL Sections
  character*13 w(19)
  character*77 c77
  character*6 bcall_1,bcall_2
  character*3 csec(NSEC)
  logical ok1,ok2
  integer, intent(in) :: ntxhash
  data csec/                                                         &
       "AB ","AK ","AL ","AR ","AZ ","BC ","CO ","CT ","DE ","EB ",  &       
       "EMA","ENY","EPA","EWA","GA ","GTA","IA ","ID ","IL ","IN ",  &       
       "KS ","KY ","LA ","LAX","MAR","MB ","MDC","ME ","MI ","MN ",  &       
       "MO ","MS ","MT ","NC ","ND ","NE ","NFL","NH ","NL ","NLI",  &       
       "NM ","NNJ","NNY","NT ","NTX","NV ","OH ","OK ","ONE","ONN",  &       
       "ONS","OR ","ORG","PAC","PR ","QC ","RI ","SB ","SC ","SCV",  &       
       "SD ","SDG","SF ","SFL","SJV","SK ","SNJ","STX","SV ","TN ",  &       
       "UT ","VA ","VI ","VT ","WCF","WI ","WMA","WNY","WPA","WTX",  &       
       "WV ","WWA","WY ","DX ","PE "/

  if(nwords.lt.4 .or. nwords.gt.5) return  
  call chkcall(w(1),bcall_1,ok1)
  call chkcall(w(2),bcall_2,ok2)
  if(.not.ok1 .or. .not.ok2) return
  isec=-1
  do i=1,NSEC
     if(csec(i).eq.w(nwords)(1:3)) then
        isec=i
        exit
     endif
  enddo
  if(isec.eq.-1) return
  if(nwords.eq.5 .and. trim(w(3)).ne.'R') return
  
  ntx=-1
  j=len(trim(w(nwords-1)))-1
  read(w(nwords-1)(1:j),*,err=1,end=1) ntx          !Number of transmitters
1 if(ntx.lt.1 .or. ntx.gt.32) return
  nclass=ichar(w(nwords-1)(j+1:j+1))-ichar('A')
  
  m=len(trim(w(nwords)))                            !Length of section abbreviation
  if(m.lt.2 .or. m.gt.3) return

! 0.3   WA9XYZ KA1ABC R 16A EMA            28 28 1 4 3 7    71   ARRL Field Day
! 0.4   WA9XYZ KA1ABC R 32A EMA            28 28 1 4 3 7    71   ARRL Field Day
  
  i3=0
  n3=3                                 !Type 0.3 ARRL Field Day
  intx=ntx-1
  if(intx.ge.16) then
     n3=4                              !Type 0.4 ARRL Field Day
     intx=ntx-17
  endif
  call pack28(w(1),n28a,ntxhash)
  call pack28(w(2),n28b,ntxhash)
  ir=0
  if(w(3)(1:2).eq.'R ') ir=1
  write(c77,1010) n28a,n28b,ir,intx,nclass,isec,n3,i3
1010 format(2b28.28,b1,b4.4,b3.3,b7.7,2b3.3)

  return
end subroutine pack77_03

subroutine pack77_06(nwords,w,i3,n3,c77,i3_hint,n3_hint,ntxhash)

  character*13 w(19)
  character*77 c77
  character*6 bcall,grid6
  character*4 grid4
  character*1 c
  character*36 a2
  integer, intent(in) :: ntxhash
  data a2/'0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ'/,nzzz/46656/
  
  logical is_grid4,is_grid6,is_digit,ok
  is_grid4(grid4)=len(trim(grid4)).eq.4 .and.                        &
       grid4(1:1).ge.'A' .and. grid4(1:1).le.'R' .and.               &
       grid4(2:2).ge.'A' .and. grid4(2:2).le.'R' .and.               &
       grid4(3:3).ge.'0' .and. grid4(3:3).le.'9' .and.               &
       grid4(4:4).ge.'0' .and. grid4(4:4).le.'9'

  is_grid6(grid6)=(len(trim(grid6)).eq.6.or.len(trim(grid6)).eq.4).and. &
       grid6(1:1).ge.'A' .and. grid6(1:1).le.'R' .and.               &
       grid6(2:2).ge.'A' .and. grid6(2:2).le.'R' .and.               &
       grid6(3:3).ge.'0' .and. grid6(3:3).le.'9' .and.               &
       grid6(4:4).ge.'0' .and. grid6(4:4).le.'9' .and.               &
       (len(trim(grid6)).eq.4.or.                                    &
       (grid6(5:5).ge.'A' .and. grid6(5:5).le.'X' .and.              &
       grid6(6:6).ge.'A' .and. grid6(6:6).le.'X'))

  is_digit(c)=c.ge.'0' .and. c.le.'9'

  m1=len(trim(w(1)))
  m2=len(trim(w(2)))
  m3=len(trim(w(3)))
  if(nwords.eq.3 .and. m1.ge.3 .and. m1.le.6 .and. m2.eq.4 .and. m3.le.2) then
! WSPR Type 1
     if(.not.is_grid4(w(2)(1:4))) go to 900
     if(.not.is_digit(w(3)(1:1))) go to 900
     if(m3.eq.2) then
        if(.not.is_digit(w(3)(2:2))) go to 900
     endif
     i3=0
     n3=6
     call pack28(w(1),n28,ntxhash)
     grid4=w(2)(1:4)
     k1=(ichar(grid4(1:1))-ichar('A'))*18*10*10
     k2=(ichar(grid4(2:2))-ichar('A'))*10*10
     k3=(ichar(grid4(3:3))-ichar('0'))*10
     k4=(ichar(grid4(4:4))-ichar('0'))
     igrid4=k1+k2+k3+k4
     read(w(3),*) idbm
     if(idbm.lt.0) idbm=0
     if(idbm.gt.60) idbm=60
     idbm=nint(0.3*idbm)
     write(c77,1010) n28,igrid4,idbm,0,0,0,n3,i3
1010 format(b28.28,b15.15,b5.5,2i1,b21.21,2b3.3)
     go to 900
  endif
  if(nwords.eq.2 .and. m1.ge.5 .and. m1.le.10 .and. m2.le.2) then
! WSPR Type 2
     i1=index(w(1),'/')
     if(i1.lt.2 .or. i1.eq.m1) go to 900
     if(.not.is_digit(w(2)(1:1))) go to 900
     if(i1.eq.(m1-3) .and. .not.is_digit(w(1)(m1:m1))) go to 900
     if(m2.eq.2) then
        if(.not.is_digit(w(2)(2:2))) go to 900
     endif
     call chkcall(w(1),bcall,ok)
     if(.not.ok) go to 900
     if(i1.le.4) then
! We have a prefix
        npfx=index(a2,w(1)(1:1))-1
        if(i1.ge.3) npfx=36*npfx + index(a2,w(1)(2:2))-1
        if(i1.eq.4) npfx=36*npfx + index(a2,w(1)(3:3))-1
     else
! We have a suffix
        if((m1-i1).eq.1) npfx=index(a2,w(1)(i1+1:i1+1))-1
        if((m1-i1).eq.2) npfx=36*(index(a2,w(1)(i1+1:i1+1))-1) +             &
             index(a2,w(1)(i1+2:i1+2))-1
        if((m1-i1).eq.3) then
! Third character of a suffix must be a digit
           if(.not.is_digit(w(1)(i1+3:i1+3))) go to 900
           npfx=36*10*(index(a2,w(1)(i1+1:i1+1))-1) +                        &
             10*(index(a2,w(1)(i1+2:i1+2))-1) + index(a2,w(1)(i1+3:i1+3))-1
        endif
        npfx=npfx + nzzz
     endif
     i3=0
     n3=6
     call pack28(bcall//'       ',n28,ntxhash)
     read(w(2),*) idbm
     if(idbm.lt.0) idbm=0
     if(idbm.gt.60) idbm=60
     idbm=nint(0.3*idbm)
     write(c77,1020) n28,npfx,idbm,1,0,n3,i3
1020 format(b28.28,b16.16,b5.5,i1,b21.21,2b3.3)
     go to 900
  endif

  if(i3_hint.eq.0.and.n3_hint.eq.6.and.nwords.eq.2 .and. m1.ge.5  &
       .and. m1.le.12 .and. m2.le.6) then
! WSPR Type 3

     !n3_hint=6 and i3_hint=0 is a hint that the caller wanted a
     !50-bit encoding rather than the possible alternative n3=4 77-bit
     !encoding
     if(index(w(1),'<').lt.1 .or. index(w(1),'>').lt.1) go to 900
     grid6=w(2)(1:6)
     if(.not.is_grid6(grid6)) go to 900
     i3=0
     n3=6
     call pack28(w(1),n28,ntxhash)
     n22=n28-2063592
     k1=(ichar(grid6(1:1))-ichar('A'))*18*10*10*25*25
     k2=(ichar(grid6(2:2))-ichar('A'))*10*10*25*25
     k3=(ichar(grid6(3:3))-ichar('0'))*10*25*25
     k4=(ichar(grid6(4:4))-ichar('0'))*25*25
     if (grid6(5:6).eq.'  ') then
        igrid6=k1+k2+k3+k4+24*25+24
     else
        k5=(ichar(grid6(5:5))-ichar('A'))*25
        k6=(ichar(grid6(6:6))-ichar('A'))
        igrid6=k1+k2+k3+k4+k5+k6
     endif
     write(c77,1030) n22,igrid6,2,0,n3,i3
1030 format(b22.22,b25.25,b3.3,b21.21,2b3.3)
  endif

900 return  
end subroutine pack77_06

subroutine pack77_1(nwords,w,i3,n3,c77,ntxhash)

! Check Type 1 (Standard 77-bit message) and Type 2 (ditto, with a "/P" call)
! Example message:  WA9XYZ/R KA1ABC/R R FN42     28 1 28 1 1 15   74

  parameter (MAXGRID4=32400)
  character*13 w(19),c13
  character*77 c77
  character*6 bcall_1,bcall_2
  character*4 grid4
  character c1*1,c2*2
  logical is_grid4
  logical ok1,ok2
  integer, intent(in) :: ntxhash
  is_grid4(grid4)=len(trim(grid4)).eq.4 .and.                        &
       grid4(1:1).ge.'A' .and. grid4(1:1).le.'R' .and.               &
       grid4(2:2).ge.'A' .and. grid4(2:2).le.'R' .and.               &
       grid4(3:3).ge.'0' .and. grid4(3:3).le.'9' .and.               &
       grid4(4:4).ge.'0' .and. grid4(4:4).le.'9'

  if(nwords.lt.2 .or. nwords.gt.4) return
  call chkcall(w(1),bcall_1,ok1)
  call chkcall(w(2),bcall_2,ok2)
  if(w(1)(1:3).eq.'DE ' .or. w(1)(1:3).eq.'CQ_' .or.  w(1)(1:3).eq.'CQ ' .or. &
       w(1)(1:4).eq.'QRZ ') ok1=.true.
  if(w(1)(1:1).eq.'<' .and. index(w(1),'>').ge.5) ok1=.true.
  if(w(2)(1:1).eq.'<' .and. index(w(2),'>').ge.5) ok2=.true.
  if(.not.ok1 .or. .not.ok2) return
  if(w(1)(1:1).eq.'<' .and. index(w(2),'/').gt.0) return
  if(w(2)(1:1).eq.'<' .and. index(w(1),'/').gt.0) return
  if(nwords.eq.2 .and. (.not.ok2 .or. index(w(2),'/').ge.2)) return
  if(nwords.eq.2) go to 10

  c1=w(nwords)(1:1)
  c2=w(nwords)(1:2)
  if(.not.is_grid4(w(nwords)(1:4)) .and. c1.ne.'+' .and. c1.ne.'-'              &
       .and. c2.ne.'R+' .and. c2.ne.'R-' .and. trim(w(nwords)).ne.'RRR' .and.   &
       trim(w(nwords)).ne.'RR73' .and. trim(w(nwords)).ne.'73') return
  if(c1.eq.'+' .or. c1.eq.'-') then
     ir=0
     read(w(nwords),*,err=900) irpt
     if(irpt.ge.-50 .and. irpt.le.-31) irpt=irpt+101
     irpt=irpt+35
  else if(c2.eq.'R+' .or. c2.eq.'R-') then
     ir=1
     read(w(nwords)(2:),*,err=900) irpt
     if(irpt.ge.-50 .and. irpt.le.-31) irpt=irpt+101
     irpt=irpt+35
  else if(trim(w(nwords)).eq.'RRR') then
     ir=0
     irpt=2
  else if(trim(w(nwords)).eq.'RR73') then
     ir=0
     irpt=3
  else if(trim(w(nwords)).eq.'73') then
     ir=0
     irpt=4
  endif

! 1     WA9XYZ/R KA1ABC/R R FN42           28 1 28 1 1 15   74   Standard msg
! 2     PA3XYZ/P GM4ABC/P R JO22           28 1 28 1 1 15   74   EU VHF contest  

10 i1psuffix=index(w(1)//' ' ,'/P ')
  i2psuffix=index(w(2)//' ','/P ')
  if(nwords.eq.2 .or. nwords.eq.3 .or. (nwords.eq.4 .and.               &
       w(3)(1:2).eq.'R ')) then
     n3=0
     i3=1                          !Type 1: Standard message, possibly with "/R"
     if (i1psuffix.ge.4.or.i2psuffix.ge.4) i3=2 !Type 2, with "/P"
  endif
  c13=bcall_1
  if(c13(1:3).eq.'CQ_' .or. w(1)(1:1).eq.'<') c13=w(1)
  call pack28(c13,n28a,ntxhash)
  c13=bcall_2
  if(w(2)(1:1).eq.'<') c13=w(2)
  call pack28(c13,n28b,ntxhash)
  ipa=0
  ipb=0
  if(i1psuffix.ge.4.or.index(w(1)//' ','/R ').ge.4) ipa=1
  if(i2psuffix.ge.4.or.index(w(2)//' ','/R ').ge.4) ipb=1
  
  grid4=w(nwords)(1:4)
  if(is_grid4(grid4)) then
     ir=0
     if(w(3).eq.'R ') ir=1
     j1=(ichar(grid4(1:1))-ichar('A'))*18*10*10
     j2=(ichar(grid4(2:2))-ichar('A'))*10*10
     j3=(ichar(grid4(3:3))-ichar('0'))*10
     j4=(ichar(grid4(4:4))-ichar('0'))
     igrid4=j1+j2+j3+j4
  else
     igrid4=MAXGRID4 + irpt
  endif
  if(nwords.eq.2) then
     ir=0
     irpt=1
     igrid4=MAXGRID4+irpt
  endif
  write(c77,1000) n28a,ipa,n28b,ipb,ir,igrid4,i3
1000 format(2(b28.28,b1),b1,b15.15,b3.3)
  return

900 return
end subroutine pack77_1


subroutine pack77_3(nwords,w,i3,n3,c77,ntxhash)
! Check Type 3 (ARRL RTTY contest exchange)
!ARRL RTTY   - US/Can: rpt state/prov      R 579 MA
!     	     - DX:     rpt serial          R 559 0013
! Example message:  TU; W9XYZ K1ABC R 579 MA           1 28 28 1 3 13   74

  parameter (NUSCAN=65)    !Number of US states and Canadian provinces/territories
  character*13 w(19)
  character*77 c77
  character*6 bcall_1,bcall_2
  character*3 cmult(NUSCAN),mult
  character crpt*3
  integer, intent(in) :: ntxhash
  logical ok1,ok2
  data cmult/                                                        &
       "AL ","AK ","AZ ","AR ","CA ","CO ","CT ","DE ","FL ","GA ",  &
       "HI ","ID ","IL ","IN ","IA ","KS ","KY ","LA ","ME ","MD ",  &
       "MA ","MI ","MN ","MS ","MO ","MT ","NE ","NV ","NH ","NJ ",  &
       "NM ","NY ","NC ","ND ","OH ","OK ","OR ","PA ","RI ","SC ",  &
       "SD ","TN ","TX ","UT ","VT ","VA ","WA ","WV ","WI ","WY ",  &
       "NB ","NS ","QC ","ON ","MB ","SK ","AB ","BC ","NWT","NF ",  &
       "LB ","NU ","YT ","PEI","DC "/

  if(w(1)(1:1).eq.'<' .and. w(2)(1:1).eq.'<') go to 900
  if(nwords.eq.4 .or. nwords.eq.5 .or. nwords.eq.6) then
     i1=1
     if(trim(w(1)).eq.'TU;') i1=2
     call chkcall(w(i1),bcall_1,ok1)
     call chkcall(w(i1+1),bcall_2,ok2)
     if(.not.ok1 .or. .not.ok2) go to 900
     crpt=w(nwords-1)(1:3)
     if(index(crpt,'-').ge.1 .or. index(crpt,'+').ge.1) go to 900
! CE3TSK 2026-10-18 (TODO.md 3.-133): set only for a 5x9 report below, and read whatever the report - "CE3TSK K1ABC
! 73 TU" or a free text "K1A W9X 73 GL" was Type 3 or free text by what the stack held
     nserial=0
     if(crpt(1:1).eq.'5' .and. crpt(2:2).ge.'2' .and. crpt(2:2).le.'9' .and.    &
          crpt(3:3).eq.'9') then
        nserial=0
        read(w(nwords),*,err=1) nserial
     endif
1    mult='   '
     imult=-1
     do i=1,NUSCAN
        if(cmult(i).eq.w(nwords)) then
           imult=i
           mult=cmult(i)
           exit
        endif
     enddo
     nexch=0
     if(nserial.gt.0) nexch=nserial
     if(imult.gt.0) nexch=8000+imult
     if(mult.ne.'   ' .or. nserial.gt.0) then
        i3=3
        n3=0
        itu=0
        if(trim(w(1)).eq.'TU;') itu=1
        call pack28(w(1+itu),n28a,ntxhash)
        call pack28(w(2+itu),n28b,ntxhash)
        ir=0
        if(w(3+itu)(1:2).eq.'R ') ir=1
        read(w(3+itu+ir),*,err=899) irpt
        irpt=(irpt-509)/10 - 2
        if(irpt.lt.0) irpt=0
        if(irpt.gt.7) irpt=7
! 3     TU; W9XYZ K1ABC R 579 MA             1 28 28 1 3 13       74   ARRL RTTY contest
! 3     TU; W9XYZ G8ABC R 559 0013           1 28 28 1 3 13       74   ARRL RTTY (DX)
        write(c77,1010) itu,n28a,n28b,ir,irpt,nexch,i3
1010    format(b1,2b28.28,b1,b3.3,b13.13,b3.3)
     endif
  endif
  return

! CE3TSK 2026-10-18 (TODO.md 3.-135): a report that does not read ("K1ABC W9XYZ R ABC MA") is not Type 3 - i3 was left
! 3 here with c77 unwritten, and what the buffer held went out (genft8) or was taken for this message (stdmsg ())
899 i3=-1
  n3=-1
900 return
end subroutine pack77_3

subroutine pack77_4(nwords,w,i3,n3,c77,ntxhash)

! Check Type 4 (One nonstandard call and one hashed call)
! Example message: <WA9XYZ> PJ4/KA1ABC RR73           12 58 1 2 1      74

  integer*8 n58
  logical ok1,ok2,lhashit
  character*13 w(19)
  character*77 c77
  character*13 call_1,call_2
  character*11 c11
  character*6 bcall_1,bcall_2
  character*38 c
  integer, intent(in) :: ntxhash
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ/'/

  iflip=0
  i3=-1
  if(nwords.eq.2 .or. nwords.eq.3) then
     call_1=w(1)
     if(call_1(1:1).eq.'<') call_1=w(1)(2:len(trim(w(1)))-1)
     call_2=w(2)
     if(call_2(1:1).eq.'<') call_2=w(2)(2:len(trim(w(2)))-1)
     call chkcall(call_1,bcall_1,ok1)
     call chkcall(call_2,bcall_2,ok2)
     if(call_1.eq.bcall_1 .and. call_2.eq.bcall_2 .and. ok1 .and. ok2) go to 900
     icq=0
     if(trim(w(1)).eq.'CQ' .or. (ok1.and.ok2)) then
        if(trim(w(1)).eq.'CQ' .and. len(trim(w(2))).le.4) go to 900
        i3=4
        n3=0
        if(trim(w(1)).eq.'CQ') icq=1
     endif

     lhashit=.false.; if(ntxhash.eq.1) lhashit=.true.
     n12=0   ! CE3TSK 2026-10-18: save_hash_txcall leaves it as it was for "<...>" - the hash went out from the stack
     if(icq.eq.1) then
        iflip=0
        n12=0
        c11=adjustr(call_2(1:11))
        call save_hash_txcall(w(2),n10,n12,n22,lhashit)
     else if(w(1)(1:1).eq.'<') then
        iflip=0
        i3=4
        call save_hash_txcall(w(1),n10,n12,n22,lhashit)
        c11=adjustr(call_2(1:11))
     else if(w(2)(1:1).eq.'<') then
        iflip=1
        i3=4
        call save_hash_txcall(w(2),n10,n12,n22,lhashit)
        c11=adjustr(call_1(1:11))
     else if(i3.eq.4) then
! CE3TSK 2026-10-18 (TODO.md 3.-133): two calls, no CQ, neither in brackets - "AF0G W6/UT5UF", as a Type 4 decode
! is shown. c11 and n12 were left unset here, and the message was packed from whatever the stack held (stdmsg () was
! told Type 4 all the same, and still is). The standard call is the hashed one, as the program writes its own.
        if(call_2.ne.bcall_2) then
           iflip=0
           call save_hash_txcall(w(1),n10,n12,n22,lhashit)
           c11=adjustr(call_2(1:11))
        else
           iflip=1
           call save_hash_txcall(w(2),n10,n12,n22,lhashit)
           c11=adjustr(call_1(1:11))
        endif
     else
        go to 900   ! CE3TSK 2026-10-18: not Type 4 (i3 is -1) - c11 was read unset here and the result thrown away
     endif
     n58=0
     do i=1,11
        n58=n58*38 + index(c,c11(i:i)) - 1
     enddo
     nrpt=0
     if(trim(w(3)).eq.'RRR') nrpt=1
     if(trim(w(3)).eq.'RR73') nrpt=2
     if(trim(w(3)).eq.'73') nrpt=3
     if(icq.eq.1) then
        iflip=0
        nrpt=0
     endif
     write(c77,1010) n12,n58,iflip,nrpt,icq,i3
1010 format(b12.12,b58.58,b1,b2.2,b1,b3.3)
     do i=1,77
        if(c77(i:i).eq.'*') c77(i:i)='0'     !### Clean up any illegal chars ###
     enddo
  endif

900 return
end subroutine pack77_4

subroutine pack77_5(nwords,w,i3,n3,c77,ntxhash)

! Pack a Type 0.2 message: EU VHF Contest mode
! Example message:  PA3XYZ/P R 590003 IO91NP           28 1 1 3 12 25
!                 <PA3XYZ> <G4ABC/P> R 590003 IO91NP   h10 h20 r1 s3 s12 g25

  character*13 w(19),c13
  character*77 c77
  character*6 grid6
  logical is_grid6,lhashit
  integer, intent(in) :: ntxhash

  is_grid6(grid6)=len(trim(grid6)).eq.6 .and.                        &
       grid6(1:1).ge.'A' .and. grid6(1:1).le.'R' .and.               &
       grid6(2:2).ge.'A' .and. grid6(2:2).le.'R' .and.               &
       grid6(3:3).ge.'0' .and. grid6(3:3).le.'9' .and.               &
       grid6(4:4).ge.'0' .and. grid6(4:4).le.'9' .and.               &
       grid6(5:5).ge.'A' .and. grid6(5:5).le.'X' .and.               &
       grid6(6:6).ge.'A' .and. grid6(6:6).le.'X'

  if(nwords.lt.4 .or. nwords.gt.5) return        !nwords must be 4 or 5
  if(w(1)(1:1).ne.'<' .or. w(2)(1:1).ne.'<') return !Both calls must be hashed
  nx=-1
  read(w(nwords-1),*,err=2) nx
2 if(nx.lt.520001 .or. nx.gt.594095) return   !Exchange between 520001 - 594095
  if(.not.is_grid6(w(nwords)(1:6))) return    !Last word must be a valid grid6

! Type 0.2: <PA3XYZ> <G4ABC/P> R 590003 IO91NP     h10 h20 r1 s3 s12 g25

  i3=5
  n3=0

  lhashit=.false.; if(ntxhash.eq.1) lhashit=.true.

  call save_hash_txcall(w(1),n10,n12,n22,lhashit)
  i2=index(w(1),'>')
  c13=w(1)(2:i2-1)
  n12=ihashcall(c13,12)

  call save_hash_txcall(w(2),n10a,n12a,n22,lhashit)
  i2=index(w(2),'>')
  c13=w(2)(2:i2-1)
  n22=ihashcall(c13,22)

  ir=0
  if(w(3)(1:2).eq.'R ') ir=1
  irpt=nx/10000 - 52
  iserial=mod(nx,10000)
  if(iserial.gt.2047) iserial=2047
  grid6=w(nwords)(1:6)
  j1=(ichar(grid6(1:1))-ichar('A'))*18*10*10*24*24
  j2=(ichar(grid6(2:2))-ichar('A'))*10*10*24*24
  j3=(ichar(grid6(3:3))-ichar('0'))*10*24*24
  j4=(ichar(grid6(4:4))-ichar('0'))*24*24
  j5=(ichar(grid6(5:5))-ichar('A'))*24
  j6=(ichar(grid6(6:6))-ichar('A'))
  igrid6=j1+j2+j3+j4+j5+j6
  write(c77,1010) n12,n22,ir,irpt,iserial,igrid6,i3
1010 format(b12.12,b22.22,b1,b3.3,b11.11,b25.25,b3.3)

  return
end subroutine pack77_5

subroutine packtext77(c13,c71)

  character*13 c13,w
  character*71 c71
  character*42 c
  character*1 qa(10),qb(10)
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?'/

  call mp_short_init
  qa=char(0)
  w=adjustr(c13)
  do i=1,13
     j=index(c,w(i:i))-1
     if(j.lt.0) j=0
     call mp_short_mult(qb,qa(2:10),9,42)     !qb(1:9)=42*qa(2:9)
     call mp_short_add(qa,qb(2:10),9,j)      !qa(1:9)=qb(2:9)+j
  enddo

  write(c71,1010) qa(2:10)
1010 format(b7.7,8b8.8)

  return
end subroutine packtext77

subroutine unpacktext77(c71,c13)

  integer*1   ia(10)
  character*1 qa(10),qb(10)
  character*13 c13
  character*71 c71
  character*42 c
  equivalence (qa,ia),(qb,ib)
  data c/' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?'/

  qa(1)=char(0)
  read(c71,1010) qa(2:10)
1010 format(b7.7,8b8.8)

  do i=13,1,-1
     call mp_short_div(qb,qa(2:10),9,42,ir)
     c13(i:i)=c(ir+1:ir+1)
     qa(2:10)=qb(1:9)
  enddo

  return
end subroutine unpacktext77

subroutine mp_short_ops(w,u)
  character*1 w(*),u(*)
  integer i,ireg,j,n,ir,iv,ii1,ii2
  character*1 creg(4)
  save ii1,ii2
  equivalence (ireg,creg)

  entry mp_short_init
  ireg=256*ichar('2')+ichar('1')
  do j=1,4
     if (creg(j).eq.'1') ii1=j
     if (creg(j).eq.'2') ii2=j
  enddo
  return

  entry mp_short_add(w,u,n,iv)
  ireg=256*iv
  do j=n,1,-1
     ireg=ichar(u(j))+ichar(creg(ii2))
     w(j+1)=creg(ii1)
  enddo
  w(1)=creg(ii2)
  return

  entry mp_short_mult(w,u,n,iv)
  ireg=0
  do j=n,1,-1
     ireg=ichar(u(j))*iv+ichar(creg(ii2))
     w(j+1)=creg(ii1)
  enddo
  w(1)=creg(ii2)
  return

  entry mp_short_div(w,u,n,iv,ir)
  ir=0
  do j=1,n
     i=256*ir+ichar(u(j))
     w(j)=char(i/iv)
     ir=mod(i,iv)
  enddo
  return
  
  return
end subroutine mp_short_ops

subroutine add_call_to_recent_calls(callsign,nthr)

  character*13 callsign
  logical ladd
  integer, intent(in) :: nthr

! only add if the callsign is not already on the list
  ladd=.true.
  do i=1,MAXRECENT-1 ! if callsign is at the end of the list add it again
     if(recent_calls(i).eq.callsign) ladd=.false.
  enddo

  if(ladd) then
     do i=MAXRECENT,2,-1
        recent_calls(i)=recent_calls(i-1)
     enddo
     recent_calls(1)=callsign
  endif

! Make sure that callsign is hashed
  call save_hash_call(callsign,nthr)

  return
end subroutine add_call_to_recent_calls

subroutine to_grid4(n,grid4,ok)
  character*4 grid4
  logical ok

  ok=.false.
  j1=n/(18*10*10)
  if (j1.lt.0.or.j1.gt.17) goto 900
  n=n-j1*18*10*10
  j2=n/(10*10)
  if (j2.lt.0.or.j2.gt.17) goto 900
  n=n-j2*10*10
  j3=n/10
  if (j3.lt.0.or.j3.gt.9) goto 900
  j4=n-j3*10
  if (j4.lt.0.or.j4.gt.9) goto 900
  grid4(1:1)=char(j1+ichar('A'))
  grid4(2:2)=char(j2+ichar('A'))
  grid4(3:3)=char(j3+ichar('0'))
  grid4(4:4)=char(j4+ichar('0'))
  ok=.true.

900 return
end subroutine to_grid4

subroutine to_grid6(n,grid6,ok)
  character*6 grid6
  logical ok

  ok=.false.
  j1=n/(18*10*10*24*24)
  if (j1.lt.0.or.j1.gt.17) goto 900
  n=n-j1*18*10*10*24*24
  j2=n/(10*10*24*24)
  if (j2.lt.0.or.j2.gt.17) goto 900
  n=n-j2*10*10*24*24
  j3=n/(10*24*24)
  if (j3.lt.0.or.j3.gt.9) goto 900
  n=n-j3*10*24*24
  j4=n/(24*24)
  if (j4.lt.0.or.j4.gt.9) goto 900
  n=n-j4*24*24
  j5=n/24
  if (j5.lt.0.or.j5.gt.23) goto 900
  j6=n-j5*24
  if (j6.lt.0.or.j6.gt.23) goto 900
  grid6(1:1)=char(j1+ichar('A'))
  grid6(2:2)=char(j2+ichar('A'))
  grid6(3:3)=char(j3+ichar('0'))
  grid6(4:4)=char(j4+ichar('0'))
  grid6(5:5)=char(j5+ichar('A'))
  grid6(6:6)=char(j6+ichar('A'))  
  ok=.true.

900 return
end subroutine to_grid6

subroutine to_grid(n,grid6,ok)
  ! 4-, or 6-character grid
  character*6 grid6
  logical ok

  ok=.false.
  j1=n/(18*10*10*25*25)
  if (j1.lt.0.or.j1.gt.17) goto 900
  n=n-j1*18*10*10*25*25
  j2=n/(10*10*25*25)
  if (j2.lt.0.or.j2.gt.17) goto 900
  n=n-j2*10*10*25*25
  j3=n/(10*25*25)
  if (j3.lt.0.or.j3.gt.9) goto 900
  n=n-j3*10*25*25
  j4=n/(25*25)
  if (j4.lt.0.or.j4.gt.9) goto 900
  n=n-j4*25*25
  j5=n/25
  if (j5.lt.0.or.j5.gt.24) goto 900
  j6=n-j5*25
  if (j6.lt.0.or.j6.gt.24) goto 900
  grid6=''
  grid6(1:1)=char(j1+ichar('A'))
  grid6(2:2)=char(j2+ichar('A'))
  grid6(3:3)=char(j3+ichar('0'))
  grid6(4:4)=char(j4+ichar('0'))
  if (j5.ne.24.or.j6.ne.24) then
     grid6(5:5)=char(j5+ichar('A'))
     grid6(6:6)=char(j6+ichar('A'))
  endif
  ok=.true.

900 return
end subroutine to_grid

end module packjt77
