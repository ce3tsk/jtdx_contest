! CE3TSK 2026-12-31 (TODO.md 3.-448; the operator: "Yes" to it in both trees, off by default, a switch each for FT4 and FT2):
! the neural soft demodulator of FT4 and FT2, ft8nn_mod's sibling. Where every pass, hint and ensemble member of ft4b failed on a
! candidate, the network (lib/ft4nn.c) makes the 174 bit likelihoods from the same baseband once more. They go through the decoder's
! own LDPC and OSD here, and what comes of it through all of ft4b's phantom checks as any other decode. Decode > FT4 decoding (FT2
! decoding) > neural network, jtdxjt9 --neural; off, nothing of it runs. The network is our own (NEURAL_NETWORK_TRAINING.md of the
! work tree); patches/ft4-nn-trial/README.md there has the trial this came from.
module ft4nn_mod
  use, intrinsic :: iso_c_binding
  implicit none
  private
  public :: lft4nn,ft4nn_set,ft4nn_decode
  logical :: lft4nn=.false.   ! set before the decoder's threads start, read by them
  interface
    integer(c_int) function ft4nn_ready() bind(C,name='ft4nn_ready')
      import :: c_int
    end function ft4nn_ready
    integer(c_int) function ft4nn_llr(c,n,ibest,df,llr) bind(C,name='ft4nn_llr')
      import :: c_int,c_float,c_float_complex
      complex(c_float_complex), intent(in) :: c(*)
      integer(c_int), value :: n,ibest
      real(c_float), value :: df
      real(c_float), intent(out) :: llr(174)
    end function ft4nn_llr
  end interface
contains

  subroutine ft4nn_set(lon)
! on or off for the decodes that follow; from the decoder's one main thread
    logical, intent(in) :: lon
    lft4nn=.false.
    if(.not.lon) return
    if(ft4nn_ready().eq.1) then; lft4nn=.true.
    else; write(0,'(a)') 'FT4 neural network: no memory for it, it stays off'
    endif
  end subroutine ft4nn_set

  subroutine ft4nn_decode(cb,nb,ibest,mcq,rvec,nthr,message77,cw,nharderrors,dmin,iaptype,lviaosd)
! The candidate at cb (nb samples, 666.67 S/s, its lowest tone at 0 Hz), its first symbol at cb(ibest); mcq and rvec are ft4b's: CQ
! as an a priori pattern and the scrambling of FT4's 77 bits. nharderrors 0 or more: a codeword within the limits every decode is held
! to, whose message unpacks - message77 still scrambled, as the passes of ft4b leave it; iaptype 0, or 1 when CQ was assumed;
! lviaosd: found by the OSD.
    use packjt77, only : unpack77
    use ft4_mod1, only : nbg4run
    use ft8ensemble, only : lbgabort,bg_lock_gone
    integer, intent(in) :: nb,ibest,mcq(29),nthr
    complex, intent(in) :: cb(0:nb-1)
    integer*1, intent(in) :: rvec(77)
    integer*1, intent(out) :: message77(77),cw(174)
    integer, intent(out) :: nharderrors,iaptype
    real, intent(out) :: dmin
    logical, intent(out) :: lviaosd
    integer, parameter :: NTRY=5
    integer, parameter :: ishift(NTRY)=[0,1,-1,0,0]             ! samples of 1.5 ms (FT2: 0.75)
    real, parameter :: fshift(NTRY)=[0.,0.,0.,-0.3,0.3]         ! Hz (FT2: 0.6)
    real, parameter :: ERRMORE=35.   ! the bit errors the network itself expects, at the first try: up to this many the other
    real, parameter :: ERRCQ=48.     ! four places are tried, below this many CQ is assumed as a last try, and from this many on
    real, parameter :: ERRNOISE=50.  ! it is noise: no LDPC, no OSD (1,226 decodes looked at: none over 46.1; a phantom: 78.9)
    real, parameter :: RMSOWN=2.83   ! the size of ft4b's own metrics, which the limit on nharderrors+dmin was made for
    real :: llr(174),llr0(174),rms,expected,apmag
    integer*1 :: apmask(174),m77(77)
    integer :: itry,niterations,i3,n3
    logical :: lunpacked
    character(len=77) :: c77
    character(len=37) :: msg37

    nharderrors=-1; iaptype=0; dmin=0.; message77=0; cw=0; expected=174.; llr0=0.; lviaosd=.false.
    do itry=1,NTRY+1
      apmask=0
      if(itry.le.NTRY) then
        if(itry.gt.1 .and. expected.gt.ERRMORE) cycle
        iaptype=0
! the TX background: whether the GUI wants the next decode is asked before every call, as in ft8nn_mod
        if(nbg4run.eq.1) then; if(bg_lock_gone()) then; lbgabort=.true.; exit; endif; endif
        if(ft4nn_llr(cb,nb,ibest+ishift(itry),fshift(itry),llr).ne.1) exit
        if(itry.eq.1) then; llr0=llr; expected=sum(1./(1.+exp(abs(llr)))); endif
        if(.not.(expected.lt.ERRNOISE)) exit   ! nor an answer that is no number
      else   ! CQ ??? ???, as ft4b's own a priori pass has it
        if(expected.ge.ERRCQ) cycle
        iaptype=1; llr=llr0; apmag=maxval(abs(llr))*1.1
        apmask(1:29)=1; llr(1:29)=apmag*mcq(1:29)
      endif
      rms=sqrt(sum(llr**2)/174.); cw=0; dmin=0.
      call bpdecode174_91(llr,apmask,30,message77,cw,nharderrors,niterations)
      lviaosd=(nharderrors.lt.0)
      if(lviaosd) call osd174_91(llr,apmask,3,message77,cw,nharderrors,dmin,nthr)
      if(nharderrors.lt.0) cycle
      if(accepted()) return
      nharderrors=-1
    enddo
  contains
    logical function accepted()
      accepted=.false.
      if(count(cw.eq.0).eq.174) return     ! the all-zero codeword
      dmin=dmin*RMSOWN/max(rms,0.01)
      if(nharderrors.gt.39 .or. nharderrors+dmin.ge.60.) return
      m77=int(mod(message77+rvec,2),1); write(c77,'(77i1)') m77
      read(c77(72:74),'(b3)') n3; read(c77(75:77),'(b3)') i3
      if(i3.gt.4 .or. (i3.eq.0 .and. n3.gt.5)) return
      call unpack77(c77,1,msg37,lunpacked,nthr)
      if(.not.lunpacked) return
      if(iaptype.eq.1 .and. msg37(1:10).eq.'CQ DE AA00') return
      accepted=.true.
    end function accepted
  end subroutine ft4nn_decode
end module ft4nn_mod
