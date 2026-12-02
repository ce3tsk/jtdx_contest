module q65_subtract
! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition E): a decoded signal taken out of the period's audio, so that
! what lay under it can be looked for. FT8's and FT4's way (lib/ft8/subtractft8.f90), for Q65's 85 tones:
!
!   the tones are known (the message), their place nearly (the decoder's frequency is good to half a tone
!   spacing, its time to a sixteenth of a symbol). Both are looked for again here - the frequency and the start
!   at which the 85 symbols, each summed against its own tone, hold the most power - because what a wrong start
!   leaves behind is the stronger signal's tone at every one of its 84 changes.
!   Then the audio times the conjugate of the tones' wave (one wave, its phase running on from symbol to symbol
!   as a transmitter's does) is the signal's amplitude and phase, slowly changing, plus everything else moved
!   away in frequency; a mean over a symbol's length keeps the first, and that times the wave is taken out.
!
! What is taken out with it: whatever else lies within a symbol's bandwidth of the signal's tone of the moment -
! a track one tone wide through the period. A weaker signal under it loses the symbols in which its tone is the
! same one, one in 64 at most.
!
! WHAT IS NOT TAKEN OUT: a signal whose tones are not the message's. The 22 sync symbols are every message's; the
! 63 others are this message's alone. Where they are the signal's, a data symbol holds what a sync symbol holds;
! where they are not - the message was printed with a call it does not carry (<...>), or is a phantom on a real
! signal - the data symbols hold the noise. Under half of the sync symbols' power, nothing is touched (found on
! the first try: a message printed as "<...> W9XYZ -10" came back from the generator as printed, with another
! call's tones, and its sync tones and a part of the rest were taken out of a signal that was still there).
  implicit none
  private
  public :: q65_take_out

  integer, parameter :: NSYM=85
  real(8), parameter :: TWOPI=6.283185307179586d0

contains

! dd        the period's audio at 12000 samples a second (changed: the signal taken out)
! itone     the signal's 85 tones, 0 the sync tone (genq65's)
! nsps      samples a symbol; nspace the tone spacing in symbol rates (1 for sub-mode A, 2, 4, 8, 16)
! f0, xdt   the sync tone's frequency and the time (DT) the decoder printed; tstart 0.5 s (periods of 15 and 30 s)
!           or 1.0 s
! f, dt     where the signal was found; gone_db by how much its tones' power fell (0 when nothing was done)
  subroutine q65_take_out(dd,npts,itone,nsps,nspace,f0,xdt,tstart,f,dt,gone_db)
    integer, intent(in) :: npts,itone(NSYM),nsps,nspace
    real, intent(inout) :: dd(npts)
    real, intent(in) :: f0,xdt,tstart
    real, intent(out) :: f,dt,gone_db
    real(8) :: baud,fbest,fstep,p,pbest,p1,p2,before,after,psync,pdata
    integer :: i0,ibest,istep,k,i,n1,n2
    complex, allocatable :: cref(:),camp(:),cfilt(:)

    f=f0
    dt=xdt
    gone_db=0.
    if(nsps.lt.64 .or. npts.lt.NSYM*nsps/2) return
    baud=12000.d0/nsps
    i0=nint((xdt+tstart)*12000.0)
    ! the frequency within three quarters of a tone spacing, the start within an eighth of a symbol: a grid first
    fbest=f0
    ibest=i0
    pbest=power(dd,npts,itone,nsps,nspace,baud,fbest,ibest)
    do k=-6,6
       do i=-4,4
          if(k.eq.0 .and. i.eq.0) cycle
          p=power(dd,npts,itone,nsps,nspace,baud,f0+0.125d0*k*baud,i0+i*(nsps/32))
          if(p.gt.pbest) then
             pbest=p
             fbest=f0+0.125d0*k*baud
             ibest=i0+i*(nsps/32)
          endif
       enddo
    enddo
    ! then each in halved steps, in turn
    fstep=0.0625d0*baud
    istep=nsps/64
    do while(istep.ge.1 .or. fstep.gt.0.002d0*baud)
       if(fstep.gt.0.002d0*baud) then
          p1=power(dd,npts,itone,nsps,nspace,baud,fbest-fstep,ibest)
          p2=power(dd,npts,itone,nsps,nspace,baud,fbest+fstep,ibest)
          if(p1.gt.pbest .and. p1.ge.p2) then
             pbest=p1
             fbest=fbest-fstep
          else if(p2.gt.pbest) then
             pbest=p2
             fbest=fbest+fstep
          endif
          fstep=0.5d0*fstep
       endif
       if(istep.ge.1) then
          p1=power(dd,npts,itone,nsps,nspace,baud,fbest,ibest-istep)
          p2=power(dd,npts,itone,nsps,nspace,baud,fbest,ibest+istep)
          if(p1.gt.pbest .and. p1.ge.p2) then
             pbest=p1
             ibest=ibest-istep
          else if(p2.gt.pbest) then
             pbest=p2
             ibest=ibest+istep
          endif
          istep=istep/2
       endif
    enddo
    before=pbest
    if(before.le.0.d0) return
    p=power(dd,npts,itone,nsps,nspace,baud,fbest,ibest,psync,pdata)
    if(pdata.lt.0.5d0*psync) return                  !the message's tones are not the signal's: nothing is touched

    ! the part of the 85 symbols that lies in the period
    n1=max(1,ibest+1)
    n2=min(npts,ibest+NSYM*nsps)
    if(n2-n1.lt.nsps) return
    allocate(cref(n1:n2),camp(n1:n2),cfilt(n1:n2))
    call wave(cref,n1,n2,itone,nsps,nspace,baud,fbest,ibest)
    do i=n1,n2
       camp(i)=dd(i)*conjg(cref(i))
    enddo
    call smooth(camp,cfilt,n1,n2,nsps)
    do i=n1,n2
       dd(i)=dd(i)-2.0*real(cfilt(i)*cref(i))
    enddo
    after=power(dd,npts,itone,nsps,nspace,baud,fbest,ibest)
    f=real(fbest)
    dt=real(ibest)/12000.0-tstart
    gone_db=99.
    if(after.gt.0.d0) gone_db=real(10.d0*log10(before/after))
    deallocate(cref,camp,cfilt)
  end subroutine q65_take_out

! the power the 85 symbols hold, each summed against its own tone, for a sync tone at f and a first sample i0+1;
! and, when asked, what a sync symbol holds and what a data symbol holds (the means)
  real(8) function power(dd,npts,itone,nsps,nspace,baud,f,i0,psync,pdata)
    integer, intent(in) :: npts,itone(NSYM),nsps,nspace,i0
    real, intent(in) :: dd(npts)
    real(8), intent(in) :: baud,f
    real(8), intent(out), optional :: psync,pdata
    complex(8) :: w,z,s
    real(8) :: ps,pd
    integer :: k,i,ia,ib,ns,nd

    power=0.d0
    ps=0.d0
    pd=0.d0
    ns=0
    nd=0
    do k=1,NSYM
       ia=i0+(k-1)*nsps+1
       ib=ia+nsps-1
       if(ia.lt.1 .or. ib.gt.npts) cycle
       w=exp(cmplx(0.d0,-TWOPI*(f+itone(k)*baud*nspace)/12000.d0,kind=8))
       z=(1.d0,0.d0)
       s=(0.d0,0.d0)
       do i=ia,ib
          s=s+dd(i)*z
          z=z*w
       enddo
       power=power+real(s)**2+aimag(s)**2
       if(itone(k).eq.0) then
          ps=ps+real(s)**2+aimag(s)**2
          ns=ns+1
       else
          pd=pd+real(s)**2+aimag(s)**2
          nd=nd+1
       endif
    enddo
    if(present(psync)) then
       psync=0.d0
       if(ns.gt.0) psync=ps/ns
    endif
    if(present(pdata)) then
       pdata=0.d0
       if(nd.gt.0) pdata=pd/nd
    endif
  end function power

! the tones' wave from sample n1 to n2: one phase running on from symbol to symbol, as the transmitter's
  subroutine wave(cref,n1,n2,itone,nsps,nspace,baud,f,i0)
    integer, intent(in) :: n1,n2,itone(NSYM),nsps,nspace,i0
    complex, intent(out) :: cref(n1:n2)
    real(8), intent(in) :: baud,f
    real(8) :: phi,dphi
    integer :: i,k

    phi=0.d0
    do i=i0+1,n2
       k=(i-i0-1)/nsps+1
       if(k.gt.NSYM) exit
       dphi=TWOPI*(f+itone(k)*baud*nspace)/12000.d0
       phi=phi+dphi
       if(phi.gt.TWOPI) phi=phi-TWOPI
       if(i.ge.n1) cref(i)=cmplx(cos(phi),sin(phi))
    enddo
  end subroutine wave

! a mean over a symbol's length, twice over half of it (a triangle), each mean over the samples there are - so the
! signal's first and last half symbols are taken out as the rest is
  subroutine smooth(c,cs,n1,n2,nsps)
    integer, intent(in) :: n1,n2,nsps
    complex, intent(in) :: c(n1:n2)
    complex, intent(out) :: cs(n1:n2)
    complex, allocatable :: t(:)
    complex(8), allocatable :: acc(:)
    integer :: i,h,ia,ib,pass

    h=max(1,nsps/4)
    allocate(t(n1:n2),acc(n1-1:n2))
    t=c
    do pass=1,2
       acc(n1-1)=(0.d0,0.d0)
       do i=n1,n2
          acc(i)=acc(i-1)+t(i)
       enddo
       do i=n1,n2
          ia=max(n1,i-h)
          ib=min(n2,i+h)
          cs(i)=cmplx((acc(ib)-acc(ia-1))/(ib-ia+1))
       enddo
       t=cs
    enddo
    deallocate(t,acc)
  end subroutine smooth

end module q65_subtract
