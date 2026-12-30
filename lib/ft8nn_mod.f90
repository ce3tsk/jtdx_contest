! CE3TSK 2026-12-30 (TODO.md 3.-447; the operator: "yes, build it into both trees, off by default"): FT8's neural soft demodulator.
! Where every pass of ft8b has failed on a candidate, the network (lib/ft8nn.c) makes the 174 bit likelihoods from the same
! baseband once more. They go through the decoder's own LDPC and OSD here, and what comes of it through all of ft8b's phantom
! checks as any other decode. Decode > FT8 decoding > neural network, jtdxjt9 --neural; off, nothing of it runs.
! patches/ft8-nn-trial/README.md of the work tree has the trial this came from.
module ft8nn_mod
  use, intrinsic :: iso_c_binding
  implicit none
  private
  public :: lft8nn,ft8nn_set,ft8nn_decode
  logical :: lft8nn=.false.   ! set before the decoder's threads start, read by them
  interface
    integer(c_int) function ft8nn_ready() bind(C,name='ft8nn_ready')
      import :: c_int
    end function ft8nn_ready
    integer(c_int) function ft8nn_llr(c,n,ibest,df,llr) bind(C,name='ft8nn_llr')
      import :: c_int,c_float,c_float_complex
      complex(c_float_complex), intent(in) :: c(*)
      integer(c_int), value :: n,ibest
      real(c_float), value :: df
      real(c_float), intent(out) :: llr(174)
    end function ft8nn_llr
  end interface
contains

  subroutine ft8nn_set(lon)
! on or off for the decodes that follow; from the decoder's one main thread
    logical, intent(in) :: lon
    lft8nn=.false.
    if(.not.lon) return
    if(ft8nn_ready().eq.1) then; lft8nn=.true.
    else; write(0,'(a)') 'FT8 neural network: no memory for it, it stays off'
    endif
  end subroutine ft8nn_set

  subroutine ft8nn_decode(c0,ibest,nthr,message77,msg37,i3,n3,nharderrors,dmin,iaptype,lfound)
! The candidate at c0 (200 S/s, its lowest tone at 0 Hz), its first symbol at c0(ibest). lfound: a codeword within the limits every
! decode of ft8b is held to, whose message unpacks; iaptype 0, or 1 when CQ was assumed.
    use packjt77, only : unpack77,losdslice
    use ft8_mod1, only : mcq
    use ft8ensemble, only : nbgrun,lbgabort,bg_lock_gone
    complex, intent(in) :: c0(0:3199)
    integer, intent(in) :: ibest,nthr
    integer*1, intent(out) :: message77(77)
    character(len=37), intent(out) :: msg37
    integer, intent(out) :: i3,n3,nharderrors,iaptype
    real, intent(out) :: dmin
    logical, intent(out) :: lfound
    integer, parameter :: NTRY=5
    integer, parameter :: ishift(NTRY)=[0,-1,1,0,0]             ! samples of 5 ms
    real, parameter :: fshift(NTRY)=[0.,0.,0.,-0.25,0.25]       ! Hz
    real, parameter :: ERRMORE=35.   ! the bit errors the network itself expects, at the first try: up to this many the other
    real, parameter :: ERRCQ=48.     ! four places are tried, and below this many CQ is assumed as a last try
! CE3TSK 2026-12-30: giving a candidate of 48 or more up before the LDPC and the OSD was tried and dropped, and
! so was the size (rms, below) of the CQ try without the bits assumed: each cost a decode now and then
    real, parameter :: RMSOWN=2.83   ! the size of ft8b's own metrics, which the limit on nharderrors+dmin was made for
    real :: llr(174),llr0(174),rms,expected,apmag
    integer*1 :: apmask(174),cw(174)
    integer :: itry,niterations
    logical :: lunpacked
    character(len=77) :: c77

    lfound=.false.; msg37=''; i3=0; n3=0; nharderrors=-1; iaptype=0; dmin=0.; message77=0; expected=174.; llr0=0.
    do itry=1,NTRY+1
      apmask=0
      if(itry.le.NTRY) then
        if(itry.gt.1 .and. expected.gt.ERRMORE) cycle
        iaptype=0
! CE3TSK 2026-12-30: a pass of the TX background asks at its start only whether the GUI wants the next decode; the network makes the
! pass longer, so it asks too, before each of its calls - the wait is then the one without it
        if(nbgrun.eq.1) then; if(bg_lock_gone()) then; lbgabort=.true.; return; endif; endif
        if(ft8nn_llr(c0,3200,ibest+ishift(itry),fshift(itry),llr).ne.1) return
        if(itry.eq.1) then; llr0=llr; expected=sum(1./(1.+exp(abs(llr)))); endif
      else   ! CQ ??? ???, type 1, as ft8b's own a priori pass has it
        if(expected.ge.ERRCQ) cycle
        iaptype=1; llr=llr0; apmag=maxval(abs(llr))*1.1
        apmask(1:29)=1; llr(1:29)=apmag*mcq(1:29); apmask(75:77)=1; llr(75:76)=apmag*(-1); llr(77)=apmag*(+1)
      endif
      rms=sqrt(sum(llr**2)/174.); cw=0; dmin=0.
      call bpdecode174_91(llr,apmask,30,message77,cw,nharderrors,niterations)
      if(nthr.ge.1 .and. nthr.le.48) losdslice(nthr)=(nharderrors.lt.0)   ! OSD's, if it decodes (as in ft8b)
      if(nharderrors.lt.0) call osd174_91(llr,apmask,3,message77,cw,nharderrors,dmin,nthr)
      if(nharderrors.lt.0 .or. count(cw.eq.0).eq.174) cycle     ! none, or the all-zero codeword
      dmin=dmin*RMSOWN/max(rms,0.01)
      if(nharderrors.gt.39 .or. nharderrors+dmin.ge.60.) cycle
      write(c77,'(77i1)') message77
      read(c77(72:74),'(b3)') n3; read(c77(75:77),'(b3)') i3
      if(i3.gt.4 .or. (i3.eq.0 .and. n3.gt.5)) cycle
      call unpack77(c77,1,msg37,lunpacked,nthr)
      if(.not.lunpacked) cycle
      if(iaptype.eq.1 .and. msg37(1:10).eq.'CQ DE AA00') cycle
      lfound=.true.; return
    enddo
  end subroutine ft8nn_decode
end module ft8nn_mod
