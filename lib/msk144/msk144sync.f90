subroutine msk144sync(cdat,nframes,ntol,delf,navmask,npeaks,fc,fest,   &
     npklocs,nsuccess,xmax,c)

!$ use omp_lib

  parameter (NSPM=864)
  complex cdat(NSPM*nframes)
  complex cdat2(NSPM*nframes,8)
  complex c(NSPM)                    !Coherently averaged complex data
  complex cs(NSPM,8)
  complex cb(42)                     !Complex waveform for sync word 

  integer s8(8)
  integer iloc(1)
  integer npklocs(npeaks)
  integer navmask(nframes)                 ! defines which frames to average

  real cbi(42),cbq(42)
  real pkamps(npeaks)
  real xcc(0:NSPM-1)
  real xccs(0:NSPM-1,8)
  real xm(8)
  real bf(8)
  real pp(12)                        !Half-sine pulse shape
  logical first
  data first/.true./
  data s8/0,1,1,1,0,0,1,0/
  save first,cb,fs,pi,twopi,dt,s8,pp

  if(first) then
     pi=4.0*atan(1.0)
     twopi=8.0*atan(1.0)
     fs=12000.0
     dt=1.0/fs

     do i=1,12                       !Define half-sine pulse
       angle=(i-1)*pi/12.0
       pp(i)=sin(angle)
     enddo

! Define the sync word waveforms
     s8=2*s8-1  
     cbq(1:6)=pp(7:12)*s8(1)
     cbq(7:18)=pp*s8(3)
     cbq(19:30)=pp*s8(5)
     cbq(31:42)=pp*s8(7)
     cbi(1:12)=pp*s8(2)
     cbi(13:24)=pp*s8(4)
     cbi(25:36)=pp*s8(6)
     cbi(37:42)=pp(1:6)*s8(8)
     cb=cmplx(cbi,cbq)

     first=.false.
  endif

  nfreqs=2*nint(ntol/delf) + 1
  xm=0.0
  bf=0.0
  nthreads=1
! CE3TSK 2026-11-30 (TODO.md 3.-321, MSK144_PLAN.md 5f): the count of threads is the operator's - Decode > MSK144
! decoding > Threads, Auto or one to eight (msk144_threads.f90) - where WSJT-X takes four at most. And the slices are
! cut for the threads that ARE at work (nteam), not for the count asked for: where OpenMP gives fewer - a limit on
! its threads, a call from inside another parallel region - WSJT-X's text left the upper slices out, a part of
! F Tol never searched and nothing said so. test/fortran/msk144_threads.f90
!$ nthreads=msk144_search_threads(nfreqs)

!$OMP PARALLEL NUM_THREADS(nthreads) PRIVATE(id,if1,if2,nteam,nstep)
  id=1
  nteam=1
!$ id=OMP_GET_THREAD_NUM() + 1            !Thread id = 1,2,...
!$ nteam=OMP_GET_NUM_THREADS()
  nstep=nfreqs/nteam
  if1=-nint(ntol/delf) + (id-1)*nstep
  if2=if1+nstep-1
  if(id.eq.nteam) if2=nint(ntol/delf)
! CE3TSK 2026-11-17 (MSK144_PLAN.md step 0, correction 1): xccs (:,id), not xccs (1,id). xccs is declared from 0, so
! its element 1 is the SECOND one: the search wrote every lag one place late, never wrote lag zero, and the peak
! was reported one sample after the sync word - the callers' three tries (the peak, one before, one after) were
! one after, the peak and two after. WSJT-X c7df4aced (2026-02-19, "Fix a bug in msk144sync.f90. Thanks to WA6BEV!"); 3.0.2 has the fault.
! test/fortran/msk144_sync_peak.f90
! (2026-12-16, MSK144_PLAN.md 23) The correction stays; the callers' tries are 3.0.2's again - on real audio the frame
! that decodes starts later than the peak: msk144_tries.f90.
! CE3TSK 2026-11-30 (TODO.md 3.-320, MSK144_PLAN.md 5e): msk144_fast_search, not msk144_freq_search - the same search,
! the same numbers back bit for bit, in less time (msk144_fast_search.f90, where it is told how). WSJT-X's routine
! stays in the library: test/fortran/msk_fast_search.f90 holds the fast one to it.
  call msk144_fast_search(cdat,fc,if1,if2,delf,nframes,navmask,cb,    &
       cdat2(1,id),xm(id),bf(id),cs(1,id),xccs(:,id))
!$OMP END PARALLEL

  xmax=xm(1)
  fest=fc+bf(1)
  c=cs(1:NSPM,1)
  xcc=xccs(0:NSPM-1,1)
  if(nthreads.gt.1) then
     do i=2,nthreads
        if(xm(i).gt.xmax) then
           xmax=xm(i)
           fest=fc+bf(i)
           c=cs(1:NSPM,i)
           xcc=xccs(0:NSPM-1,i)
        endif
     enddo
  endif

! Find npeaks largest peaks
  do ipk=1,npeaks
     iloc=maxloc(xcc)
     ic2=iloc(1)
     npklocs(ipk)=ic2
     pkamps(ipk)=xcc(ic2-1)
! CE3TSK 2026-11-30 (TODO.md 3.-322, MSK144_PLAN.md 5g): a FIX of WSJT-X's text - this program's own correction, not
! one taken from WSJT-X (3.3.0-beta11 still has the line as it was):
!        xcc(max(0,ic2-7):min(NSPM-1,ic2+7))=0.0
! The line is to blank the peak just taken and seven lags either side of it, so that the next peak is ANOTHER place
! where a frame may begin and not a point on this peak's own slope. It had two faults:
!   1. One lag off. xcc is declared from 0 and maxloc counts from 1, so ic2 is the peak's lag PLUS ONE (the line
!      above reads the peak itself as xcc(ic2-1)). Lags peak-6 to peak+8 were blanked, not peak-7 to peak+7: the
!      lag seven below the peak was left standing.
!   2. No way round the frame's end. The correlation is circular - lag 0 and lag NSPM-1 are neighbours - but max
!      and min cut the range off at the two ends: a peak within seven lags of an end kept its slope on the far
!      side of that end.
! Either way the "second peak" could be a point of the FIRST peak's slope, and the caller's second try at decoding
! went to a frame start about a bit away from the first one, where nothing can decode, and not to the next best
! place. Counted on the test audio (pings, recordings, noise, the FT8 and FT4 hours): about one sync call in a hundred.
! The lines printed on that audio are the same with the fix; it matters where the true frame start is the third
! highest place of the correlation, behind such a point.
! Now: the peak's own lag, ic2-1, and seven lags either side of it, taken round the frame's end.
! test/fortran/msk_sync_peaks.f90 (it fails on WSJT-X's line)
     do j=ic2-8,ic2+6
        xcc(modulo(j,NSPM))=0.0
     enddo
  enddo

  nsuccess=0
  if(xmax.ge.1.3) nsuccess=1

  return
end subroutine msk144sync
