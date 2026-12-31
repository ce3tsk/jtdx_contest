! CE3TSK: the FT4 per-candidate machinery, split out of ft4_decode.f90 on 2026-09-01 so the
! two decoders share the file layout as well as the design (FT4_FT8_PARITY.md: ft8_decode.f90
! drives, ft8b.f90 decodes one candidate - now ft4_decode.f90 drives and this file decodes one
! candidate). Pure relocation: the body of the old candidate loop, the per-thread first-run
! tables and the a-priori bit patterns moved here verbatim; the driver keeps the slice loop,
! the passes, getcandidates4 and emit. One inherited knot was preserved through the split and
! untied on 2026-09-02 (item 62): the /R chkflscall rejection used to RETURN from the whole
! slice decode (skipping the remaining candidates, passes and the delta collect); it now
! rejects the candidate only - a RETURN from here - exactly as ft8b's chkflscall rejections do.
subroutine ft4b(f0,snrc,nQSOProgress,nfqso,ndepth,stophint,swl,lswl,nthr,isp,dobigfft, &
                dosubtract,doosd,max_iterations,decodes,ndecodes,lft4timing,lvirt,decrej)
  use packjt77
  use ft4_mod1, only : nFT4decd,nfafilt,nfbfilt,lfilter,lhidetest,lhidetelemetry
  use ft4_mod1, only : dd4,sumxdt4,ndecd4
  use ft4_mod1, only : ft4res,nft4res,NDEC4MAX,ft4used
  use ft4_mod1, only : t4sync_s,t4down_s,t4bp_s,t4osd_s,t4sub_s,t4bits_s,n4sync_s,n4bp_s,n4osd_s
  use ft8_mod1, only : avexdt,mycall,hiscall,mycalllen1,mybcall
  use ft4_mod1, only : nft4hintdepth,ft4hint_find,ft4hint_near
  use ft4_mod1, only : nft4osddeep,nft4syncqual,nft4idfstp,nft4alt,nft4ens,ft4falsegate,ft4ensfreq,nft4dt2
  use ft4_mod1, only : lft2,ft2snroff   ! CE3TSK: FT2 - stretched units, real-second DT, and the SNR offset
  use deleted_decodes, only : deleted_note   ! CE3TSK: what the prefix-to-grid table deletes, for the record
  use ft4_mod1, only : nbg4run,nft4ensfrom   ! CE3TSK: the TX background (item 59)
  use ft4_mod1, only : xdtvirt,nft4rxfsens   ! CE3TSK item 75: the virtual candidate
  use omp_lib, only : omp_get_wtime
  use ft4_sync_mod, only : ft4_sync_twiddle
  use ft4nn_mod, only : lft4nn,ft4nn_decode   ! CE3TSK 2026-12-31 (TODO.md 3.-448): the neural network
  include 'ft4/ft4_params.f90'
  real, intent(in) :: f0,snrc
  integer, intent(in) :: nQSOProgress,nfqso,ndepth,nthr,isp,max_iterations
  logical(1), intent(in) :: stophint,swl
  logical, intent(in) :: lswl,dosubtract,doosd,lft4timing
  logical, intent(in) :: lvirt   ! CE3TSK item 75: the virtual candidate at the QSO frequency - sync around xdtvirt
  integer ibvirt,nwvirt
  logical, intent(inout) :: dobigfft
  character*37 decodes(NDEC4MAX)   ! CE3TSK: was 100
  integer, intent(inout) :: ndecodes
  logical(1), intent(inout) :: decrej(NDEC4MAX)   ! CE3TSK 2026-11-09 (TODO 3.-242): the shared filter rejected that entry
  integer idec,irej                ! ... this message's entry; its text repeats a rejected entry
  integer ngriddel,ndelfreq   ! CE3TSK: chkfalse8's word on a deletion by the table
  integer ndxhalf   ! CE3TSK 2026-11-03: chkdxpedmine's word on a DXpedition message naming my call (chkprefix.f90)
  parameter (NSS=NSPS/NDOWN,NDMAX=NMAX/NDOWN)
  character message*37,msgsent*37,msg37_2*37
  character msgd*37
  character msgchk*37,cremhit*13   ! CE3TSK 2026-10-15 (3.-106): what the phantom checks judge; the call from the list
  integer hintbits(2*ND),ih,kh,npasst,isweep,ipass0
  integer*1 hint77(77)
  logical lhint,lhintok
  real xdtc
  real(8) tw0
  logical lviaosd,lmine
  logical(1) lhash1
  logical(1) lhash2,lwrongcall   ! CE3TSK 2026-10-13: for FT8's checks 8 and 9 (chkdircq, chkrgrid)
  integer nwhy
  integer nsweeps
  integer(8) :: sdit
  real udit,vdit,gdit
  real(8) sumdit
  integer :: imemb,ikind,imdt,ibm
  real smax2g
  logical lnnsweep                 ! CE3TSK 2026-12-31: the network's sweep, and what the first one left for it: the place of each
  integer nnib(4),nnidf(4)         ! segment (-9999: none) that had the signs of a signal and gave no message
  real nnsmax(4)
  integer ib2g,idf2g   ! CE3TSK: the coarse scan's runner-up DT peak (item 57)
  integer :: nsyncloc   ! CE3TSK: this candidate's sync4d_tw calls, added to the shared counter once
  real :: fmoff
  character c77*77
  character*12 mycall0,hiscall0,call_a,call_b
  character*4 servis4
  complex cd2(0:NDMAX-1)
  complex cb(0:NDMAX-1)
  complex cd(0:NN*NSS-1)
  complex ctwk(2*NSS),ctwk2(2*NSS,-16:16)
  complex csa(2*NSS),csb(2*NSS),csc(2*NSS),csd(2*NSS)
  real a(5)
  real bitmetrics(2*NN,3)
  real llr(2*ND),llra(2*ND),llrb(2*ND),llrc(2*ND),llrd(2*ND)
  integer apbits(2*ND)
  integer*1 message77(77),rvec(77),apmask(2*ND),cw(2*ND)
  integer*1 hbits(2*NN)
  integer i4tone(103)
  integer nappasses(0:5)
  integer naptypes(0:5,4)
  integer mcq(29),mrrr(19),m73(19),mrr73(19)
  logical nohiscall,unpk77_success,first,badsync,lFreeText,lhidemsg
  logical(1) falsedec

  data first/.true./
  data     mcq/0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0/
  data    mrrr/0,1,1,1,1,1,1,0,1,0,0,1,0,0,1,0,0,0,1/
  data     m73/0,1,1,1,1,1,1,0,1,0,0,1,0,1,0,0,0,0,1/
  data   mrr73/0,1,1,1,1,1,1,0,0,1,1,1,0,1,0,1,0,0,1/
  data rvec/0,1,0,0,1,0,1,0,0,1,0,1,1,1,1,0,1,0,0,0,1,0,0,1,1,0,1,1,0, &
    1,0,0,1,0,1,1,0,0,0,0,1,0,0,0,1,0,1,0,0,1,1,1,1,0,0,1,0,1, &
    0,1,0,1,0,1,1,0,1,1,1,1,1,0,0,0,1,0,1/
  save fs,dt1,tt,txt,twopi,h,first,apbits,nappasses,naptypes, &
    mycall0,hiscall0,ctwk2,mcq,mrrr,m73,mrr73
! CE3TSK: ft4b runs once per candidate under the parallel slice loop, so everything it keeps
! between calls - the a-priori bit patterns rebuilt when the QSO state changes, the twiddle
! table, the constants - has to be one set per thread (the mcq-in-place-transform race of
! DECODER_IMPROVEMENTS item 52).
!$omp threadprivate(fs,dt1,tt,txt,twopi,h,first,apbits,nappasses,naptypes,mycall0,hiscall0,ctwk2, &
!$omp              mcq,mrrr,m73,mrr73)

    if(first) then
    fs=12000.0/NDOWN                !Sample rate after downsampling
    dt1=1/fs                         !Sample interval after downsample (s)
    tt=NSPS*dt1                      !Duration of "itone" symbols (s)
    txt=NZ*dt1                       !Transmission length (s) without ramp up/down
    twopi=8.0*atan(1.0)
    h=1.0

    do idf=-16,16
      a=0.
      a(1)=real(idf)
      ctwk=1.
! CE3TSK 2026-09-05: twkfreq1 fills cb(nbot:npts) - "do i=0,npts" - so with npts=ntop=2*NSS it wrote
! 65 elements into the 64-element column ctwk2(:,idf) (and read ctwk(65)). Column idf+1's first
! element was overwritten by the next iteration, so the tables were never wrong, but the last
! column (idf=16) ran 8 bytes past the end of ctwk2. As a static array that landed in whatever
! followed it; threadprivate under MinGW's emulated TLS it is an exactly-sized heap block, and
! the overrun hit the next block's header: STATUS_HEAP_CORRUPTION (c0000374) at the first
! malloc after it - the allocate in ft4_downsample, on the first FT4 candidate of the first
! period. -fcheck=bounds cannot see it (an explicit-shape dummy sized by the caller). Last
! index 2*NSS-1: 64 elements, the same cumulative product, bit-identical tables.
      call twkfreq1(ctwk,0,2*NSS-1,2*NSS-1,fs/2.0,a,ctwk2(:,idf))
    enddo

    mcq=2*mod(mcq+rvec(1:29),2)-1
    mrrr=2*mod(mrrr+rvec(59:77),2)-1
    m73=2*mod(m73+rvec(59:77),2)-1
    mrr73=2*mod(mrr73+rvec(59:77),2)-1
    nappasses(0)=2; nappasses(1)=2; nappasses(2)=2; nappasses(3)=2; nappasses(4)=2; nappasses(5)=3

! iaptype
!   1        CQ     ???    ???           (29 ap bits)
!   2        MyCall ???    ???           (29 ap bits)
!   3        MyCall DxCall ???           (58 ap bits)
!   4        MyCall DxCall RRR           (77 ap bits)
!   5        MyCall DxCall 73            (77 ap bits)
!   6        MyCall DxCall RR73          (77 ap bits)

    naptypes(0,1:4)=(/1,2,0,0/) ! Tx6 selected (CQ)
    naptypes(1,1:4)=(/2,3,0,0/) ! Tx1
    naptypes(2,1:4)=(/2,3,0,0/) ! Tx2
    naptypes(3,1:4)=(/3,6,0,0/) ! Tx3
    naptypes(4,1:4)=(/3,6,0,0/) ! Tx4
    naptypes(5,1:4)=(/3,1,2,0/) ! Tx5

    mycall0=''; hiscall0=''; first=.false.
  endif

  l1=index(mycall,char(0)); if(l1.ne.0) mycall(l1:)=" "
  l1=index(hiscall,char(0)); if(l1.ne.0) hiscall(l1:)=" "
  if(mycall.ne.mycall0 .or. hiscall.ne.hiscall0) then
    apbits=0; apbits(1)=99; apbits(30)=99
    if(len(trim(mycall)) .lt. 3) go to 10
    nohiscall=.false.; hiscall0=hiscall
! use mycall for dummy hiscall - mycall won't be hashed
    if(len(trim(hiscall0)).lt.3) then; hiscall0=mycall; nohiscall=.true.; endif
    message=trim(mycall)//' '//trim(hiscall0)//' RR73'
    i3=-1; n3=-1
    call pack77(message,i3,n3,c77,0); call unpack77(c77,1,msgsent,unpk77_success,25)   ! CE3TSK: round trip only, save no hashes (as ft8apset.f90)
    if(i3.ne.1 .or. (message.ne.msgsent) .or. .not.unpk77_success) go to 10
    read(c77,'(77i1)') message77
    message77=mod(message77+rvec,2)
    call encode174_91(message77,cw)
    apbits=2*cw-1
    if(nohiscall) apbits(30)=99
10    continue
    mycall0=mycall; hiscall0=hiscall
  endif

    nf0=nint(f0); if(lfilter .and. (nf0.lt.nfafilt .or. nf0.gt.nfbfilt)) return
    snr=snrc-1.0
    tw0=omp_get_wtime(); call ft4_downsample(dobigfft,f0,cd2); t4down_s(nthr)=t4down_s(nthr)+omp_get_wtime()-tw0  !Downsample to 32 Sam/Sym
    if(dobigfft) dobigfft=.false.
    sum2=sum(cd2*conjg(cd2))/(real(NMAX)/real(NDOWN))
    if(sum2.gt.0.0) cd2=cd2/sqrt(sum2)
! Sample rate is now 12000/18 = 666.67 samples/second
! +/- 1.1 +/- 735 (1470); +/- 1.4 +/- 934.5 (1869); 0.5 sec 334 samples
    if(lswl) then; ibwindow=623; else; ibwindow=490; endif ! /3
    if(lft2) then
! CE3TSK: an ib index is virtual time, avexdt is real seconds. Virtual time is twice real time (the
! stretch starts at the period start), the chain's zero is FT4's 0.5 s start and FT2 transmits 0.15 s
! in, so xdt_real = 0.5*xdt_virtual + 0.10 and back ib = (2*xdt_real + 0.3)*666.67. The window keeps
! its width in ib, which is half as wide in real seconds - right for a period half as long.
      ibottom=(2.0*avexdt+0.3)*666.67-667
    else
      ibottom=(0.5+avexdt)*666.67-667
    endif
! CE3TSK: two sweeps over the DT segments - the ordinary passes first, the hint pass only in a
! second sweep once all three segments failed, so a hint can never pre-empt a decode a later
! segment would have made with better sync (measured: 8 decodes lost that way for 32 gained)
    nharderror=-1; smax2g=-99.; ib2g=-9999; idf2g=0
    nsweeps=2+nft4ens   ! CE3TSK: sweeps 3.. = the ensemble members (JTDX_FT4_DITHER=N, N=1 is the dither alone)
! CE3TSK 2026-12-31 (TODO.md 3.-448): one sweep more, the last, when the neural network is on (lib/ft4nn_mod.f90): where every pass,
! hint and member failed, it reads the places the first sweep found once more. What it reads goes on as any decode of the passes.
    nnib=-9999; nnidf=0; nnsmax=0.
    do isweep=1,nsweeps+merge(1,0,lft4nn)
    lnnsweep=(isweep.gt.nsweeps)
    if(isweep.ge.2 .and. nharderror.ge.0) exit
    if(isweep.eq.2 .and. (nft4hintdepth.le.0 .or. .not.ft4hint_near(f0))) cycle   ! no hint to try near this candidate
    do iseg=1,4                ! DT search: 3 segments, then the second near-DT peak (item 57)
      if(lnnsweep .and. nnib(iseg).lt.-9000) cycle
      if(lvirt .and. iseg.ge.2) exit   ! item 75: the virtual candidate has one window, around the partner's DT
      if(iseg.eq.4 .and. .not.lnnsweep) then
! CE3TSK: FT8's second-DT-peak-per-bin (DECODER_IMPROVEMENTS item 2) mapped to FT4's
! architecture. FT4 has no per-bin DT surface - the DT search lives here, per candidate - so
! the coarse scan's runner-up (32 samples / ~48 ms or more from the winner, kept by
! displacement) gets one fine-scan-and-decode attempt when all three segments failed: the
! co-channel station whose weaker DT peak sat in a stronger one's shadow. Ordinary sweep
! only; costs one fine scan per failed candidate. JTDX_FT4_DT2=0 switches it off.
        if(isweep.ne.1 .or. nft4dt2.eq.0 .or. smax2g.lt.1.2 .or. ib2g.lt.-900) exit
        idfbest=idf2g; ibest=ib2g; smax=smax2g
      endif
      do isync=merge(3,1,lnnsweep),2   ! CE3TSK 2026-12-31: no search in the network's sweep
        if(iseg.eq.4 .and. isync.eq.1) cycle   ! the coarse result is the runner-up itself
        if(isync.eq.1) then
          idfmin=-12
          idfmax=12
          idfstp=nft4idfstp   ! CE3TSK: 3 by default
!-1.0..+1.4; -1.2..+1.7 start window
          if(lvirt) then   ! item 75: xdt = ib/666.67 - 0.5, so ib = (xdt+0.5)*666.67; +-0.12 s, +-0.25 s at level 3
            if(lft2) then; ibvirt=nint((2.0*xdtvirt+0.3)*666.67); else; ibvirt=nint((xdtvirt+0.5)*666.67); endif
            nwvirt=80; if(nft4rxfsens.ge.3) nwvirt=167
            ibmin=ibvirt-nwvirt; ibmax=ibvirt+nwvirt
          else if(abs(avexdt).lt.1.e-6) then
            if(iseg.eq.1) then
              if(lswl) then; ibmin=179; ibmax=823; else; ibmin=194; ibmax=730; endif
            elseif(iseg.eq.2) then
              smax1=smax
              if(lswl) then; ibmin=824; ibmax=1467; else; ibmin=731; ibmax=1266; endif
            elseif(iseg.eq.3) then
              if(lswl) then; ibmin=-467; ibmax=178; else; ibmin=-344; ibmax=193; endif
            endif
          else
            if(iseg.eq.1) then
              ibmin=ibottom+ibwindow+1; ibmax=ibottom+ibwindow*2
            elseif(iseg.eq.2) then
              smax1=smax
              ibmin=ibottom+ibwindow*2+1; ibmax=ibottom+ibwindow*3
            elseif(iseg.eq.3) then
              ibmin=ibottom; ibmax=ibottom+ibwindow
            endif
          endif
          ibstp=4
        else
          idfmin=idfbest-4
          idfmax=idfbest+4
          idfstp=1
          ibmin=ibest-5
          ibmax=ibest+5
          ibstp=1
        endif
        ibest=-1
        idfbest=0
        smax=-99.
        tw0=omp_get_wtime()
        ! CE3TSK: counted locally and added once below, as the sibling counters at the bit-metrics
        ! and OSD calls already are. n4sync_s is plain shared storage - the file's threadprivate
        ! directives cover only the sample and subtraction buffers - so all entries share a cache
        ! line, and incrementing it here put hundreds of thousands of contended read-modify-writes
        ! across twelve threads against work of a few hundred nanoseconds a call. The count, which
        ! only the JTDX_FT4_TIMING trace reads, is identical either way.
        nsyncloc=0
        do idf=idfmin,idfmax,idfstp
          call ft4_sync_twiddle(ctwk2(:,idf),csa,csb,csc,csd)   ! CE3TSK: once per frequency step, not per DT start
          do istart=ibmin,ibmax,ibstp
            nsyncloc=nsyncloc+1
            call sync4d_tw(cd2,istart,csa,csb,csc,csd,sync)  !Find sync power
            if(sync.gt.smax) then
              if(isync.eq.1 .and. isweep.eq.1 .and. abs(istart-ibest).ge.32 .and. smax.gt.smax2g) then
                smax2g=smax; ib2g=ibest; idf2g=idfbest   ! the displaced winner becomes the runner-up
              endif
              smax=sync
              ibest=istart
              idfbest=idf
            else if(isync.eq.1 .and. isweep.eq.1 .and. sync.gt.smax2g .and. abs(istart-ibest).ge.32) then
              smax2g=sync; ib2g=istart; idf2g=idf
            endif
          enddo
        enddo
        t4sync_s(nthr)=t4sync_s(nthr)+omp_get_wtime()-tw0
        n4sync_s(nthr)=n4sync_s(nthr)+nsyncloc
      enddo
      if(lnnsweep) then; ibest=nnib(iseg); idfbest=nnidf(iseg); smax=nnsmax(iseg); smax1=smax; endif
      if(iseg.eq.1) smax1=smax
      if(smax.lt.1.2 .and. .not.lvirt) cycle   ! item 75: the virtual candidate trusts the partner's DT, as FT8's does, not a sync score
      if(iseg.gt.1 .and. iseg.ne.4 .and. smax.lt.smax1) cycle   ! CE3TSK: the runner-up is weaker by definition 
      ! CE3TSK: the ensemble members (JTDX_FT4_DITHER=N). FT8's ensemble perturbs a failed candidate
! three ways - a delay, additive dither and a frequency shift (ft8ensemble.f90, ens_perturb) -
! and FT4 only ever got the dither one. Member 1 is that same dither, so N=1 is unchanged; the
! rest walk the other kinds. A delay moves the alignment, so the reported DT follows it; a
! frequency shift moves the candidate onto f1, so the signal really sat at f1 + the offset and
! the reported frequency follows that.
      ikind=0; imdt=0; fmoff=0.
      if(isweep.ge.3 .and. .not.lnnsweep) then
        imemb=isweep-2+nft4ensfrom-1   ! CE3TSK: the background continues where the RX members stopped (item 59)
        ikind=mod(imemb-1,6)+1
        select case(ikind)
          case(2); fmoff=ft4ensfreq
          case(3); fmoff=-ft4ensfreq
          case(4); imdt=1
          case(5); imdt=-1
        end select
      endif
      f1=f0+real(idfbest)+fmoff   ! CE3TSK: the frequency members move the final downsample
                                  ! centre, so the candidate is demodulated as if it sat
                                  ! there - and f1, which the report and the subtraction
                                  ! both use, already carries the offset
      if( f1.le.10.0 .or. f1.ge.4990.0 ) cycle
      call ft4_downsample(dobigfft,f1,cb) !Final downsample, corrected f0
      sum2=sum(abs(cb)**2)/(real(NSS)*NN)
      if(sum2.gt.0.0) cb=cb/sqrt(sum2)
      cd=0.
      ibm=ibest+imdt   ! CE3TSK: the delay members shift the alignment by a sample
      if(ibm.ge.0) then
        it=min(NDMAX-1,ibm+NN*NSS-1)
        np=it-ibm+1
        cd(0:np-1)=cb(ibm:it)
      else
        cd(-ibm:ibm+NN*NSS-1)=cb(0:NN*NSS+2*ibm-1)
      endif
      if(ikind.eq.1 .or. ikind.eq.6) then   ! CE3TSK: the dither members - ens_dither_cd0 on the aligned candidate
        sumdit=0.d0
        do i=0,NN*NSS-1; sumdit=sumdit+dble(real(cd(i)))**2+dble(aimag(cd(i)))**2; enddo
        gdit=0.03*real(sqrt(sumdit/dble(NN*NSS)/2.d0))
        sdit=int(nint(f1*10.),8)*40503_8+int(ibest,8)*2654435761_8+88172645463325252_8
        if(ikind.eq.6) sdit=sdit+7919_8*int(imemb,8)   ! the second dither draws a different noise
        do i=0,NN*NSS-1
          udit=0.; vdit=0.
          do j=1,12
            sdit=ieor(sdit,ishft(sdit,13)); sdit=ieor(sdit,ishft(sdit,-7)); sdit=ieor(sdit,ishft(sdit,17))
            udit=udit+real(ishft(sdit,-40))/16777216.
            sdit=ieor(sdit,ishft(sdit,13)); sdit=ieor(sdit,ishft(sdit,-7)); sdit=ieor(sdit,ishft(sdit,17))
            vdit=vdit+real(ishft(sdit,-40))/16777216.
          enddo
          cd(i)=cd(i)+cmplx((udit-6.)*gdit,(vdit-6.)*gdit)
        enddo
      endif
      tw0=omp_get_wtime(); call get_ft4_bitmetrics(cd,bitmetrics,badsync); t4bits_s(nthr)=t4bits_s(nthr)+omp_get_wtime()-tw0
      if(badsync) cycle
      hbits=0
      where(bitmetrics(:,1).ge.0) hbits=1
      ns1=count(hbits(  1:  8).eq.(/0,0,0,1,1,0,1,1/))
      ns2=count(hbits( 67: 74).eq.(/0,1,0,0,1,1,1,0/))
      ns3=count(hbits(133:140).eq.(/1,1,1,0,0,1,0,0/))
      ns4=count(hbits(199:206).eq.(/1,0,1,1,0,0,0,1/))
      nsync_qual=ns1+ns2+ns3+ns4
      if(nsync_qual.lt.nft4syncqual .and. .not.lvirt) cycle   ! CE3TSK: 20 by default; item 75: not for the virtual candidate
      if(isweep.eq.1) then; nnib(iseg)=ibest; nnidf(iseg)=idfbest; nnsmax(iseg)=smax; endif   ! CE3TSK 2026-12-31: for the network

      scalefac=2.83
      llra(  1: 58)=bitmetrics(  9: 66, 1)
      llra( 59:116)=bitmetrics( 75:132, 1)
      llra(117:174)=bitmetrics(141:198, 1)
      llra=scalefac*llra
      llrb(  1: 58)=bitmetrics(  9: 66, 2)
      llrb( 59:116)=bitmetrics( 75:132, 2)
      llrb(117:174)=bitmetrics(141:198, 2)
      llrb=scalefac*llrb
      llrc(  1: 58)=bitmetrics(  9: 66, 3)
      llrc( 59:116)=bitmetrics( 75:132, 3)
      llrc(117:174)=bitmetrics(141:198, 3)
      llrc=scalefac*llrc

      apmag=maxval(abs(llra))*1.1
      npasses=3+nappasses(nQSOProgress)
      if(stophint) npasses=4
      if(ndepth.eq.1) npasses=3
! CE3TSK: the hint pass - a message decoded in one of the last nft4hintdepth same-parity
! periods at this frequency and DT is tried once more with all 77 bits fixed (the RR73 AP
! type 6 mechanism), after every ordinary pass has failed on this candidate
      lhint=.false.; npasst=npasses; ih=0; kh=0
      if(isweep.eq.2) then
        xdtc=ibest/666.67 - 0.5
        if(lft2) xdtc=0.5*xdtc + 0.10   ! CE3TSK: the hint lists hold real seconds
        ! CE3TSK: no lock needed any more - the previous periods' lists are read only while
        ! the slices run (they are retired in emit(), after the loop) and the "already spent"
        ! mask ft4used is per thread.
        call ft4hint_find(f1,xdtc,msgd,ih,kh,lhint)
        if(lhint) then
          i3=-1; n3=-1; call pack77(msgd,i3,n3,c77,0); call unpack77(c77,1,msgsent,lhintok,25)   ! CE3TSK: round trip only, save no hashes
          if(lhintok .and. msgsent.eq.msgd) then
            read(c77,'(77i1)') hint77; hint77=mod(hint77+rvec,2)
            call encode174_91(hint77,cw); hintbits=2*cw-1; npasst=npasses+1
          else
            lhint=.false.
          endif
        endif
      endif
      ipass0=1; if(isweep.eq.2) then; if(.not.lhint) cycle; ipass0=npasst; endif   ! sweep 2: the hint pass alone
      if(isweep.ge.3) then; lhint=.false.; npasst=npasses; endif   ! members: the ordinary passes on the perturbed candidate
      if(lnnsweep) then; ipass0=99; npasst=99; endif   ! CE3TSK 2026-12-31: one pass, the network's
      do ipass=ipass0,npasst
        if(ipass.eq.1) llr=llra; if(ipass.eq.2) llr=llrb; if(ipass.eq.3) llr=llrc
        if(ipass.le.3) then; apmask=0; iaptype=0; endif
        if(lhint .and. ipass.eq.npasst) then   ! CE3TSK: the hint pass
          llrd=llra; iaptype=7; apmask=0; apmask(1:77)=1; llrd(1:77)=apmag*hintbits(1:77); llr=llrd
        else if(ipass.gt.3 .and. .not.lnnsweep) then
          llrd=llra
          iaptype=naptypes(nQSOProgress,ipass-3)
          if(stophint) iaptype=1
! Conditions that cause us to bail out of AP decoding
          napwid=50
          if(iaptype.ge.3 .and. (abs(f1-nfqso).gt.napwid)) cycle
          if(iaptype.ge.2 .and. apbits(1).gt.1) cycle  ! No, or nonstandard, mycall
          if(iaptype.ge.3 .and. apbits(30).gt.1) cycle ! No, or nonstandard, dxcall

          if(iaptype.eq.1) then; apmask=0; apmask(1:29)=1; llrd(1:29)=apmag*mcq(1:29); endif ! CQ
          if(iaptype.eq.2) then; apmask=0; apmask(1:29)=1; llrd(1:29)=apmag*apbits(1:29); endif ! MyCall,???,???
          if(iaptype.eq.3) then; apmask=0; apmask(1:58)=1; llrd(1:58)=apmag*apbits(1:58); endif ! MyCall,DxCall,???
          if(iaptype.eq.4 .or. iaptype.eq.5 .or. iaptype.eq.6) then ! mycall, hiscall, RRR|73|RR73
            apmask=0; apmask(1:77)=1; if(iaptype.eq.6) llrd(1:77)=apmag*apbits(1:77)
          endif
          llr=llrd
        endif
        message77=0; dmin=0.0
        if(lnnsweep) then
          call ft4nn_decode(cb,NDMAX,ibest,mcq,rvec,nthr,message77,cw,nharderror,dmin,iaptype,lviaosd)
          if(nharderror.lt.0) cycle
        else
        tw0=omp_get_wtime(); n4bp_s(nthr)=n4bp_s(nthr)+1
        call bpdecode174_91(llr,apmask,max_iterations,message77,cw,nharderror,niterations)
        t4bp_s(nthr)=t4bp_s(nthr)+omp_get_wtime()-tw0
        lviaosd=.false.
        if(doosd .and. nharderror.lt.0) then
          lviaosd=.true.
          ndeep=nft4osddeep   ! CE3TSK: 3 by default
!              if(abs(nfqso-f1).le.napwid) ndeep=4
          if(lvirt) ndeep=max(ndeep,merge(5,4,nft4rxfsens.ge.3))   ! item 75: the virtual candidate gets the deep OSD JTDX left commented out here - one candidate, a QSO's reply
          tw0=omp_get_wtime(); n4osd_s(nthr)=n4osd_s(nthr)+1
! CE3TSK: the FT8 OSD - the same (174,91) code and the same search, but GF(2) rows packed in
! three 64-bit words (DECODER_IMPROVEMENTS.md item 18); osd4_174_91 was a stock copy differing
! only in the thread plumbing. Thread slot 1: FT4 decodes on one thread.
          ! CE3TSK: this slice's index, as ft8b.f90 passes nthr. osd174_91's fetchit91p keeps
          ! lastpat/inext per slice; FT4 passed a literal 1 from its single-threaded days, so
          ! every slice shared one enumeration state and OSD returned different index pairs
          ! depending on the interleaving - the same candidate decoded via OSD in one run and
          ! not in the next (DECODER_IMPROVEMENTS item 52).
          call osd174_91(llr,apmask,ndeep,message77,cw,nharderror,dmin,nthr)
          t4osd_s(nthr)=t4osd_s(nthr)+omp_get_wtime()-tw0
        endif
        endif   ! not the network

        if(lft4timing .and. lvirt) write(0,9015) ipass,iaptype,isweep,idfbest,ibest,smax,nharderror,dmin   ! item 75 trace
9015    format('ft4 virt pass ',i2,' ap ',i1,' sweep ',i1,' idf ',i3,' ib ',i5,' smax ',f6.2,' nhard ',i4,' dmin ',f7.2)
        if(sum(message77).eq.0) cycle
        if(nharderror.ge.0) then
          message77=mod(message77+rvec,2) ! remove rvec scrambling
          write(c77,'(77i1)') message77(1:77); read(c77(72:74),'(b3)') n3; read(c77(75:77),'(b3)') i3
          call unpack77(c77,1,message,unpk77_success,nthr)   ! CE3TSK: this slice's own hash window, as ft8b.f90 passes nthr
          if(message.eq."") cycle ! being treated as false decode
! CE3TSK: honour unpack77's verdict as the FT8 path does - it is where the report-range gate
! and the RTTY-Roundup / telemetry switches live (packjt77.f90); FT4 accepted any non-empty
! text, so "TU; F09NJF WZ8DWC 559 7995" at -20 dB slipped through on the WSJT-X FT4 sample
          if(.not.unpk77_success) cycle
          cremhit=remhit(nthr)   ! CE3TSK 2026-10-15 (3.-106): a call of this message from the remembered list, or ''
          if(unpk77_success.and.dosubtract) then
            call get_ft4_tones_from_77bits(message77,i4tone)
            dt=real(ibest)/666.67
            tw0=omp_get_wtime(); call subtractft4(i4tone,f1,dt); t4sub_s(nthr)=t4sub_s(nthr)+omp_get_wtime()-tw0
          endif

          lhidemsg=.false.
          if(lhidetelemetry .and. i3.eq.0 .and. n3.eq.5) lhidemsg=.true.
          if(lhidetest) then
            if((i3.eq.0 .and. n3.gt.1 .and. n3.lt.5) .or. i3.eq.3 .or. i3.gt.4) then
              if(mycalllen1.lt.4 .or. message(1:mycalllen1).ne.trim(mycall)//' ') lhidemsg=.true.
            endif
            if(message(1:3).eq.'CQ ') then
              if(message(1:6).eq.'CQ RU ' .or. message(1:6).eq.'CQ FD ' .or. message(1:8).eq.'CQ TEST ') &
                lhidemsg=.true.
            endif
          endif

          lFreeText=.false.; if(i3.eq.0 .and. n3.eq.0) lFreeText=.true.
! delete braces
          lhash2=.false.   ! CE3TSK 2026-10-13: the second call came out of the hash table (ft8b's lcall2hash)
          if(.not.lFreeText .and. index(message,'<').gt.4) lhash2=.true.
          if(.not.lFreeText .and. index(message,'<').gt.0) then ! DXpedition being not supported in FT4
            ispc1=index(message,' '); ispc2=index(message((ispc1+1):),' ')+ispc1
            ispc3=index(message((ispc2+1):),' ')+ispc2
            ieoc1=ispc1-1; iboc2=ispc1+1; ieoc2=ispc2-1
            if(message(1:1).eq.'<' .and. message(2:2).ne.'.') then
              message(ieoc1:37)=message(ieoc1+1:37)//' '; message(1:37)=message(2:37)//' '
            else if(message(iboc2:iboc2).eq.'<' .and. message(iboc2+1:iboc2+1).ne.'.') then
              message(ieoc2:37)=message(ieoc2+1:37)//' '; message(iboc2:37)=message(iboc2+1:37)//' '
            else
              iboc3=ispc2+1; ieoc3=ispc3-1
              if(message(iboc3:iboc3).eq.'<' .and. message(iboc3+1:iboc3+1).ne.'.') then
                message(ieoc3:37)=message(ieoc3+1:37)//' '; message(iboc3:37)=message(iboc3+1:37)//' '
              endif
            endif
          endif

! CE3TSK 2026-11-09 (TODO 3.-242): a repeat of a message this slice has already judged ends the candidate - the first
! verdict on a message wins, and the checks rely on that (a directed CQ the plain pass deleted on its prefix is not
! shown by the CQ a-priori pass, which that check does not judge: test/decode/deleted.sh). With one exception now: a
! message the shared filter (chkfalse8) rejected no longer ends a pass that knows the whole message - types 4-6 and the
! hint memory's 7, the decodes the program trusts without a check. That is how FT4 and FT2 lost the DX station's RR73
! (LATE_START_AP.md F1): type 3 decoded it and the filter rejected it, the same candidate's type 6 decoded it next and
! found it in this list, and the candidate ended; so did the virtual candidate's type 3, before its type 6. Only the
! filter's rejects are marked: the other checks judge messages no whole-message pass decodes - CQs, rogers with a
! grid, i3=2, "TU;", DXpedition messages.
! CE3TSK 2026-12-31 (TODO.md 3.-448, the review): and what the gate below rejects of the neural network's leaves no text here. Its decodes
! are judged at any strength, an ordinary pass's only when they are weak: one that reads the same text later is judged by its own rules, as
! with the network off. The entry stays, empty: the count is what the next subtraction pass is run for, and this one was subtracted.
          idupe=0; irej=0
          do i=1,ndecodes
            if(decodes(i).eq.message) then
              if(decrej(i)) then; irej=1; else; idupe=1; endif
            endif
          enddo
          if(idupe.eq.1) exit
          if(irej.eq.1 .and. (iaptype.lt.4 .or. iaptype.gt.7)) exit
! CE3TSK 2026-10-12: the same fault as ft8b's msgsrcvd, in the FT4 and FT2 decoder. The slice's list for the
! duplicate test held 100 and nothing checked the count: the 101st message of ONE slice was written past its
! end - "Index '101' of dimension 1 of array 'decodes'" in the bounds-checked build, and not a line of the
! period is printed, because this decoder emits after the slice loop. Stock took 100 candidates a pass at
! most; this fork takes up to 400 (nft4maxcand), and 104 signals on one decoder thread are enough. The list
! is now as long as the slice's result buffer (NDEC4MAX), and a full list takes no more. The two do not fill
! alike: a message enters this list BEFORE the checks below, whose rejects never reach the buffer, so the list
! can be full while the buffer is not. Then a message decoded again is not seen as a repeat - it is kept and
! counted a second time - and the third pass, which ft4_decode.f90 runs only when the second one added to
! this list, is skipped. That takes more than NDEC4MAX (200) messages in one slice.
          idec=0   ! CE3TSK 2026-11-09 (TODO 3.-242): this message's entry, for the filter's reject to mark
          if(ndecodes.lt.size(decodes)) then
            ndecodes=ndecodes+1; decodes(ndecodes)=message; idec=ndecodes
          endif
          if(snr.gt.0.0) then; xsnr=10*log10(snr)-14.8; else; xsnr=-21.0; endif
          if(lft2 .and. snr.gt.0.0) xsnr=xsnr+ft2snroff   ! CE3TSK: FT2's own scale, see ft4_mod1
          nsnr=nint(max(-21.0,xsnr))
          xdt=ibm/666.67 - 0.5   ! CE3TSK: ibm carries the member's delay, ibest for every other sweep
          if(lft2) xdt=0.5*xdt + 0.10   ! CE3TSK: FT2's own seconds - the stretch doubled the time axis
! check for false decodes
! i3=3 n3=4  TU; B69FWJ 8Z6IB 559 580  
! i3=3 n3=3  TU; FD9GRU HT1HHY R 529 11
          if(message(1:3).eq.'TU;' .and. nsnr.lt.-15 .and. i3.eq.3 .and. (n3.eq.3 .or. n3.eq.4)) then
            ispc1=index(message,' '); ispc2=index(message((ispc1+1):),' ')+ispc1 
            ispc3=index(message((ispc2+1):),' ')+ispc2
            call_a=''; call_b=''; call_a=message(ispc1+1:ispc2-1); call_b=message(ispc2+1:ispc3-1)
            falsedec=.false.; call chkflscall(call_a,call_b,falsedec)
            if(falsedec) then; message=''; cycle; endif
          endif
! CE3TSK: FT8's gating of chkfalse8 (ft8b.f90): every doubtful decode - weak, or from an
! a-priori type 1..3 - goes through the message-level checks (the callsign prefix against the
! grid, the two-unknown-calls test), unless it carries my own or the DX base call and is not an
! a-priori guess about them. JTDX's FT4 ran it only on CQ a-priori decodes below -15 dB, so a
! plain-decoded ghost with an impossible prefix/grid pair passed. The full-AP types 4-6 and the
! hint pass (7) are known messages, nothing to check. SNR gate: -17.5 on FT4's scale, as -20.5
! sits 3.5 dB above FT8's floor (JTDX_FT4_FALSEGATE overrides).
! CE3TSK 2026-12-31 (TODO.md 3.-448): the network's decodes are judged at any strength, as in ft8b.
          if(iaptype.lt.4 .and. (lnnsweep .or. &
             xsnr.lt.ft4falsegate+merge(ft2snroff,0.0,lft2) .or. (iaptype.ge.1 .and. iaptype.le.3))) then
! CE3TSK 2026-11-03 (TODO.md 3.-219): FT8's check 12 (ft8b.f90; lib/chkprefix.f90, chkdxpedmine). Types 2 and 3 fix my call
! and leave the message type free, so a guess can read "CE3TSK RR73; X5KPD <V26JJ> -12", whose first half is an RR73 to me.
! Asked first, as there: the skip below passes over a message naming my call. msgparser rewrites what it is given: a copy.
            if(i3.eq.0 .and. n3.eq.1) then
              msgchk=message; call msgparser(msgchk,msg37_2)
              call chkdxpedmine(msgchk,msg37_2,mybcall,ndxhalf)
              if(ndxhalf.gt.0) then
                ndelfreq=nint(f1); if(lft2) ndelfreq=nint(2.0*f1)
                call deleted_note(nthr,merge(msgchk,msg37_2,ndxhalf.eq.1),nsnr,xdt,ndelfreq,-12)
                if(lft4timing) write(0,9020) i3,n3,iaptype,nsnr,msgchk(1:26)
                if(lnnsweep .and. idec.gt.0) decodes(idec)=' '
                message=''; cycle
              endif
            endif
            lmine=.false.
            if(iaptype.ne.2 .and. iaptype.ne.3) then
              if(len_trim(mycall).gt.2) then; if(index(message,trim(mycall)).gt.0) lmine=.true.; endif
              if(len_trim(hiscall).gt.2) then; if(index(message,trim(hiscall)).gt.0) lmine=.true.; endif
            endif
            if(.not.lmine) then
! CE3TSK 2026-10-15 (TODO 3.-106, item 4 of the review 3.-104): as in ft8b.f90 - an a-priori decode whose call came from
! the REMEMBERED list only is judged as <...>; what is shown, if it passes, keeps the call
              msgchk=message; if(iaptype.gt.0 .and. len_trim(cremhit).gt.0) call remember_hide(msgchk,cremhit)
              nbadcrc=0; msg37_2=msgchk; lhash1=message(1:1).eq.'<'
              call chkfalse8(msgchk,i3,n3,nbadcrc,iaptype,lhash1,ngriddel)
! CE3TSK 2026-10-12: the table's deletions go on record as FT8's do (deleted_decodes.f90); FT2's frequency
! is the one received, as emit() reports it
              if(nbadcrc.eq.1 .and. ngriddel.ne.0) then
                ndelfreq=nint(f1); if(lft2) ndelfreq=nint(2.0*f1)
                call deleted_note(nthr,msg37_2,nsnr,xdt,ndelfreq,ngriddel)
              endif
              if(nbadcrc.eq.1) then
                if(lft4timing) write(0,9020) i3,n3,iaptype,nsnr,msg37_2(1:26)
9020                format('ft4 reject i3 ',i2,' n3 ',i2,' iaptype ',i2,' snr ',i4,' ',a)
                if(idec.gt.0) decrej(idec)=.true.   ! 2026-11-09 (TODO 3.-242): a whole-message pass may still take it
                if(lnnsweep .and. idec.gt.0) decodes(idec)=' '   ! and any pass a text of the network's
                message=''; cycle
              endif
            endif
          endif
! CE3TSK 2026-10-13: FT8's checks 8 and 9 (ft8b.f90, label 256 and the ' R ' block after it), which FT4
! and FT2 did not have: a directed CQ and "CALL1 CALL2 R GRID" whose call has a prefix the table lists as
! not allocated are deleted, at any strength, and go on record under the same numbers. The routines are the
! ones ft8b calls (chkprefix.f90); the square is not judged by either. As there, an a-priori decode about my
! own call (types 2 and 3) has been through chkfalse8 and is not looked at again, and a second call that
! came out of the hash table is not asked about.
          if(iaptype.lt.2) then
            nwhy=0
            call chkdircq(message,i3,iaptype,lhash2,lwrongcall)   ! CE3TSK 2026-10-15 (3.-106): a hashed call, resolved or not
            if(lwrongcall) nwhy=-8
            if(nwhy.eq.0 .and. .not.lhash2) call chkrgrid(message,i3,nwhy)
            if(nwhy.ne.0) then
              if(nwhy.lt.0) then
                ndelfreq=nint(f1); if(lft2) ndelfreq=nint(2.0*f1)
                call deleted_note(nthr,message,nsnr,xdt,ndelfreq,nwhy)
              endif
              if(lft4timing) write(0,9022) i3,n3,iaptype,nsnr,nwhy,message(1:26)
9022          format('ft4 reject prefix i3 ',i2,' n3 ',i2,' iaptype ',i2,' snr ',i4,' why ',i2,' ',a)
              message=''; cycle
            endif
          endif
! CE3TSK 2026-10-14 (review 3.-72): FT8's protocol check (ft8b.f90, "protocol violations"), which FT4 and FT2 did
! not have: a message of type i3=2 is a standard message with /P, and one without /P is a phantom no
! transmitter sends - pack77 makes it i3=1. FT8 deleted it, FT4 and FT2 showed it: "CQ DX <...> FN42" of type 2,
! about half of the hash phantoms chkdircq is for (that one chkdircq now deletes first, on record), and every
! other i3=2 text without /P. Off the record, as in FT8 - the record is the table's verdicts, grid and prefix.
! (Unlike FT8, which checks before it subtracts, FT4 has subtracted the message and put it in the slice's list of
! decodes before any of its checks - as for every other reject here; review 3.-79.)
          if(i3.eq.2 .and. index(message,'/P ').lt.1) then   ! the candidate is rejected, the slice goes on (as ft8b)
            if(lft4timing) write(0,9023) i3,n3,iaptype,nsnr,message(1:26)
9023        format('ft4 reject i3=2 without /P i3 ',i2,' n3 ',i2,' iaptype ',i2,' snr ',i4,' ',a)
            nbadcrc=1; message=''; return
          endif
! EA1AHY M83WN/R R QA79   *
! MS8QQS UX3QBS/P R NG63  i3=2 n3=7
! 3B4NDC/R C40AUZ/R R IR83  i3=1 n3=7
! EA1AHY PW1BSL R GR47 i3=1 n3=3 mycall
! EA1AHY PW1BSL R GR47 *  i3=1 n3=1 mycall
          if((i3.eq.1 .or. i3.eq.2) .and. index(message,' R ').gt.0) then
            ispc1=index(message,' '); ispc2=index(message((ispc1+1):),' ')+ispc1
            ispc3=index(message((ispc2+1):),' ')+ispc2
            if(message(ispc2:ispc3).eq.' R ') then 
              call_a='            '; call_b='            '
              if(message(1:ispc1-1).eq.trim(mycall)) then
                call_a='CQ          '
              else
                if((i3.eq.1 .and. message(ispc1-2:ispc1-1).eq.'/R') .or. &
                   (i3.eq.2 .and. message(ispc1-2:ispc1-1).eq.'/R')) then
                  call_a=message(1:ispc1-3)
                else
                  call_a=message(1:ispc1-1)
                endif
              endif
              if((i3.eq.1 .and. message(ispc2-2:ispc2-1).eq.'/R') .or. &
                 (i3.eq.2 .and. message(ispc2-2:ispc2-1).eq.'/P')) then
                call_b=message(ispc1+1:ispc2-3)
              else
                call_b=message(ispc1+1:ispc2-1)
              endif
              falsedec=.false.; call chkflscall(call_a,call_b,falsedec)
              if(falsedec) then   ! CE3TSK item 62: this candidate is rejected, the slice goes on (as ft8b)
                if(lft4timing) write(0,9021) i3,n3,iaptype,nsnr,call_a,call_b
9021            format('ft4 reject /R i3 ',i2,' n3 ',i2,' iaptype ',i2,' snr ',i4,' ',a,' ',a)
                nbadcrc=1; message=''; return
              endif
            endif
          endif
!write(21,'(i6.6,i5,2x,f4.1,i6,2x,a37,2x,f4.1,3i3,f5.1,i4,i4,i4)') &
!  nutc,nsnr,xdt,nint(f1),message,smax,iaptype,ipass,isp,dmin,nsync_qual,nharderror,iseg
          ! CE3TSK: buffered, not emitted. The dedupe, the callback and the hint memory
          ! all happen in emit() once the slice loop is over, in slice order - see ft4_mod1.
          if(nft4res(nthr).lt.NDEC4MAX) then
            nft4res(nthr)=nft4res(nthr)+1; ir=nft4res(nthr)
            ft4res(ir,nthr)%msg=message; ft4res(ir,nthr)%nsnr=nsnr
            ft4res(ir,nthr)%xdt=xdt; ft4res(ir,nthr)%f1=f1
            ft4res(ir,nthr)%ih=0; ft4res(ir,nthr)%kh=0
            if(iaptype.eq.7) then; ft4res(ir,nthr)%ih=ih; ft4res(ir,nthr)%kh=kh; endif
            if(i3.eq.0 .and. n3.eq.1) then ! special DXpedition msg
              call msgparser(message,msg37_2)
              ft4res(ir,nthr)%srv="1"; ft4res(ir,nthr)%ltwo=.true.; ft4res(ir,nthr)%lemit=.true.
              ! CE3TSK 2026-11-03 (TODO.md 3.-218): a decode with help keeps its mark, as FT8's rules below. Types 2 and 3 do
              ! not fix the message type, so "CE3TSK RR73; DL1ABC <V26JJ> -12" can be type 2's work; and every decode is a
              ! hint for the next periods, this one too, full text and all (iaptype 7).
              if(iaptype.eq.7) then; ft4res(ir,nthr)%srv='^'; else if(iaptype.ne.0) then; ft4res(ir,nthr)%srv='*'; endif
              if(nbg4run.gt.0) ft4res(ir,nthr)%srv='|'   ! CE3TSK: the background overrides '1' as FT8's does
              ft4res(ir,nthr)%m26a=message(1:26); ft4res(ir,nthr)%m26b=msg37_2(1:26)
            else
              ! CE3TSK: the markers, FT8's rules verbatim (ft8_decode.f90 ~368): a plain decode is
              ! blank, or ',' / '.' for free text at / off the QSO frequency; a hint decode '^'
              ! (iaptype 7, FT8's lft8sd/lft8s); any other AP decode '*' (types 1-6, unmarked until
              ! item 61); the hint and AP markers take precedence over the free-text ones as in FT8
              servis4=""
              if(iaptype.eq.0) then
                if(lFreeText) then; if(abs(nfqso-nint(f1)).le.10) then; servis4=','; else; servis4='.'; endif; endif
              else if(iaptype.eq.7) then; servis4='^'
              else; servis4='*'
              endif
              if(nbg4run.gt.0) then   ! CE3TSK: a background decode - '|', '#' for a hint (item 59)
                if(servis4.eq.'^') then; servis4='#'; else; servis4='|'; endif
              endif
              ft4res(ir,nthr)%srv=servis4; ft4res(ir,nthr)%ltwo=.false.
              ! CE3TSK 2026-10-15: the remembered compound calls take trusted decodes only (packjt77 note_decode);
              ! the phantom gate is ft4falsegate, on FT2's scale for FT2 (chkfalse8 below it, as above)
              call note_decode(message,nthr,iaptype,iaptype.eq.7,lviaosd, &
                               xsnr.lt.ft4falsegate+merge(ft2snroff,0.0,lft2)-remsnrdrop)
              ft4res(ir,nthr)%m26a=message(1:26); ft4res(ir,nthr)%lemit=.not.lhidemsg
            endif
          endif
          ! this slice must not spend the same hint twice; the shared list is retired in emit()
          if(iaptype.eq.7 .and. ih.gt.0) ft4used(ih,kh)=.true.
          ndecd4(nthr)=ndecd4(nthr)+1; sumxdt4(nthr)=sumxdt4(nthr)+dble(xdt)   ! CE3TSK: per slice, summed in order
          if(lft4timing) write(0,9010) ipass,lviaosd,nsync_qual,smax,iseg,nsnr,isp,nthr,message(1:26)   ! CE3TSK: provenance
9010          format('ft4 decode pass ',i2,' osd ',l1,' nsync ',i3,' smax ',f6.2,' iseg ',i2,' snr ',i3,' isp ',i2,' thr ',i3,' ',a)
          exit
        endif
      enddo !Sequence estimation
      if(nharderror.ge.0) exit
    enddo !DT segments + the second peak (item 57)
    enddo !two sweeps

  return
end subroutine ft4b
