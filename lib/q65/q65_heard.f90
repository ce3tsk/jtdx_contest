! CE3TSK 2026-12-01 (Q65_PLAN.md step 3, addition A): who was heard where - and, for a signal of the period, the list
! of expected messages of the station last heard at its frequency.
!
! WSJT-X's list decode (q3) reads a message some 3.5 to 4 dB deeper than the plain decode, and it needs to know whose
! messages to expect: the DX call's. A station that is not the DX call - one calling CQ a second time, one calling us
! while we work another - has no list. This module keeps the stations heard in this run with the frequency and the
! sequence (even or odd periods) they were heard in, and hands WSJT-X's ladder, for one of the period's signals,
! WSJT-X's OWN list (q65_set_list: his CQ again, his call of us with his grid, every report and R+report, RRR, RR73,
! 73) of the station last heard there - as if he were the DX call. The guard and the threshold of the list decode
! are WSJT-X's, untouched.
!
! A list of the one message heard before would not do: WSJT-X tries the list decode only when the best message of
! the list stands 10 per cent above the next best (q65_ccf_85) - it needs the others to compare with.
!
! WSJT-X keeps a history of its own (q65_hist: the last hundred messages and their frequencies, no time, no
! sequence; its lookup passes a station by that was heard calling CQ). This table is this program's: fed by the
! host from every message it prints (decode_q65.f90), asked by the ladder in one place (q65_decode.f90, the test
! region addition B enters), emptied with everything else the decoder keeps (q65_host_reset).
module q65_heard
  use q65_additions, only: q65_addition,Q65_ADD_A
  implicit none
  private
  public :: q65_heard_period,q65_heard_note,q65_heard_at,q65_heard_list,q65_heard_clear,q65_heard_count
  public :: Q65_HEARD_MAX,Q65_HEARD_TOL,Q65_HEARD_AGE

  integer, parameter :: Q65_HEARD_MAX=100     !stations kept (WSJT-X's own history keeps as many messages)
  integer, parameter :: Q65_HEARD_TOL=10      !Hz either side of where he was heard (WSJT-X's own lookup's)
  integer, parameter :: Q65_HEARD_AGE=1800    !seconds a station is kept for: half an hour

  type heard_station
     character(len=12) :: call=' '
     character(len=6) :: grid=' '
     integer :: freq=0                        !where he was heard, Hz
     integer :: nsec=0                        !the start of that period, seconds of the day
     integer :: iseq=0                        !its sequence: 0 the even periods, 1 the odd ones
  end type heard_station

  type(heard_station), save :: heard(Q65_HEARD_MAX)
  integer, save :: nheard=0

! The lists made, kept: a list is WSJT-X's 206 messages (411 at the most) packed and encoded one by one, a tenth of a
! second, and the ladder asks for one at every signal of every period. It depends on the three names alone - our
! call, his call, his grid - so the last few are kept under them and handed out again as they were made.
  integer, parameter :: Q65_LIST_KEPT=16      !lists kept
  integer, parameter :: Q65_LIST_MAX=411      !messages in a list at the most (q65_set_list's MAX_NCW)
  integer, save :: kept_words(63,Q65_LIST_MAX,Q65_LIST_KEPT)
  integer, save :: kept_count(Q65_LIST_KEPT)=-1
  character(len=30), save :: kept_names(Q65_LIST_KEPT)=' '
  integer, save :: kept_next=1
  integer, save :: now_sec=0,now_seq=0        !the period that is being decoded
  character(len=12), save :: my_call=' '

contains

  subroutine q65_heard_clear()
    integer :: i
    do i=1,Q65_HEARD_MAX
       heard(i)=heard_station(' ',' ',0,0,0)
    enddo
    nheard=0                      !(the lists kept stay: a list is its three names' and nothing else's)
  end subroutine q65_heard_clear

  integer function q65_heard_count()
    q65_heard_count=nheard
  end function q65_heard_count

! The period that is decoded next - its start as hhmmss and its length - and our own call: told by the host.
  subroutine q65_heard_period(nutc,ntrperiod,mycall)
    integer, intent(in) :: nutc,ntrperiod
    character(len=*), intent(in) :: mycall
    now_sec=3600*(nutc/10000) + 60*mod(nutc/100,100) + mod(nutc,100)
    now_seq=0
    if(ntrperiod.gt.0) now_seq=mod(now_sec/ntrperiod,2)
    my_call=mycall
  end subroutine q65_heard_period

! A message of this period, as it is printed: its sender is kept with the frequency, the period and the sequence.
! The sender is the second word - or, behind CQ, the word before the grid, the last one when there is no grid. A
! word that is no callsign (no digit, no letter, a hash that was not resolved), our own call, a message of more
! than four words: nothing is kept.
  subroutine q65_heard_note(message,freq)
    character(len=*), intent(in) :: message
    integer, intent(in) :: freq
    character(len=37) :: text
    character(len=13) :: w(4)
    character(len=13) :: c
    character(len=6) :: g
    integer :: nw,i,k,oldest,age,oldest_age

    if(.not.q65_addition(Q65_ADD_A)) return
    text=message
    call split(text,w,nw)
    if(nw.lt.2) return
    g=' '
    if(w(1).eq.'CQ') then
       if(is_grid(w(nw))) then
          if(nw.lt.3) return
          c=w(nw-1)
          g=w(nw)(1:4)
       else
          c=w(nw)
       endif
    else
       c=w(2)
       if(nw.ge.3) then
          if(is_grid(w(3))) g=w(3)(1:4)
       endif
    endif
    if(c(1:1).eq.'<') c=c(2:)
    k=index(c,'>')
    if(k.gt.0) c(k:)=' '
    if(.not.is_call(c)) return
    if(c(1:12).eq.my_call) return

    do i=1,nheard
       if(heard(i)%call.ne.c(1:12)) cycle
       heard(i)%freq=freq
       heard(i)%nsec=now_sec
       heard(i)%iseq=now_seq
       if(g.ne.' ') heard(i)%grid=g
       return
    enddo
    if(nheard.eq.Q65_HEARD_MAX) then                !full: the one heard longest ago goes
       oldest=1
       oldest_age=-1
       do i=1,nheard
          age=modulo(now_sec-heard(i)%nsec,86400)
          if(age.gt.oldest_age) then
             oldest=i
             oldest_age=age
          endif
       enddo
       heard(oldest:nheard-1)=heard(oldest+1:nheard)
       nheard=nheard-1
    endif
    nheard=nheard+1
    heard(nheard)=heard_station(c(1:12),g,freq,now_sec,now_seq)
  end subroutine q65_heard_note

! The station last heard within Q65_HEARD_TOL of freq, in this period's sequence, not longer ago than Q65_HEARD_AGE.
  subroutine q65_heard_at(freq,call,grid,found)
    integer, intent(in) :: freq
    character(len=12), intent(out) :: call
    character(len=6), intent(out) :: grid
    logical, intent(out) :: found
    integer :: i,age,best_age

    call=' '
    grid=' '
    found=.false.
    best_age=Q65_HEARD_AGE+1
    do i=1,nheard
       if(heard(i)%iseq.ne.now_seq) cycle
       if(abs(heard(i)%freq-freq).gt.Q65_HEARD_TOL) cycle
       age=modulo(now_sec-heard(i)%nsec,86400)
       if(age.gt.Q65_HEARD_AGE .or. age.ge.best_age) cycle
       best_age=age
       call=heard(i)%call
       grid=heard(i)%grid
       found=.true.
    enddo
  end subroutine q65_heard_at

! The list for the signal at freq: of the station last heard there, as if he were the DX call - WSJT-X's own list.
! Nobody heard there, or the DX call himself: the DX call's list, what the ladder holds at the Rx frequency.
  subroutine q65_heard_list(freq,mycall,hiscall,hisgrid,codewords,ncw)
    integer, intent(in) :: freq
    character(len=12), intent(in) :: mycall,hiscall
    character(len=6), intent(in) :: hisgrid
    integer, intent(inout) :: codewords(63,*)
    integer, intent(out) :: ncw
    character(len=12) :: c,mine,his
    character(len=6) :: g,hisg
    logical :: found

    mine=mycall
    call q65_heard_at(freq,c,g,found)
    if(found .and. c.ne.hiscall) then
       call list_of(mine,c,g,codewords,ncw)
    else
       his=hiscall
       hisg=hisgrid
       call list_of(mine,his,hisg,codewords,ncw)
    endif
  end subroutine q65_heard_list

! WSJT-X's list for (our call, his call, his grid): made by q65_set_list the first time, handed out again after
  subroutine list_of(mine,his,hisg,codewords,ncw)
    character(len=12), intent(in) :: mine,his
    character(len=6), intent(in) :: hisg
    integer, intent(inout) :: codewords(63,*)
    integer, intent(out) :: ncw
    character(len=12) :: a,b
    character(len=6) :: g
    character(len=30) :: names
    integer :: i
    external :: q65_set_list

    names=mine//his//hisg
    do i=1,Q65_LIST_KEPT
       if(kept_count(i).lt.0) cycle
       if(kept_names(i).ne.names) cycle
       ncw=kept_count(i)
       if(ncw.gt.0) codewords(:,1:ncw)=kept_words(:,1:ncw,i)
       return
    enddo
    a=mine
    b=his
    g=hisg
    call q65_set_list(a,b,g,codewords,ncw)
    if(ncw.lt.0 .or. ncw.gt.Q65_LIST_MAX) return
    i=kept_next
    kept_next=mod(kept_next,Q65_LIST_KEPT)+1
    kept_names(i)=names
    kept_count(i)=ncw
    if(ncw.gt.0) kept_words(:,1:ncw,i)=codewords(:,1:ncw)
  end subroutine list_of

! ---- the words of a message: up to four; more, or none: nw=0
  subroutine split(text,w,nw)
    character(len=*), intent(in) :: text
    character(len=13), intent(out) :: w(4)
    integer, intent(out) :: nw
    integer :: i,i0,n
    w=' '
    nw=0
    n=len_trim(text)
    i=1
    do while(i.le.n)
       if(text(i:i).eq.' ') then
          i=i+1
          cycle
       endif
       i0=i
       do while(i.le.n)
          if(text(i:i).eq.' ') exit
          i=i+1
       enddo
       nw=nw+1
       if(nw.gt.4 .or. i-i0.gt.13) then
          nw=0
          return
       endif
       w(nw)=text(i0:i-1)
    enddo
  end subroutine split

  logical function is_grid(word)
    character(len=*), intent(in) :: word
    is_grid=.false.
    if(len_trim(word).ne.4) return
    is_grid=word(1:1).ge.'A' .and. word(1:1).le.'R' .and. word(2:2).ge.'A' .and. word(2:2).le.'R' .and.   &
         word(3:3).ge.'0' .and. word(3:3).le.'9' .and. word(4:4).ge.'0' .and. word(4:4).le.'9' .and.        &
         word(1:4).ne.'RR73'
  end function is_grid

! a callsign: three to eleven characters, letters, digits and "/" alone, a letter and a digit among them
  logical function is_call(word)
    character(len=*), intent(in) :: word
    integer :: i,n
    logical :: letter,digit
    character(len=1) :: ch
    is_call=.false.
    n=len_trim(word)
    if(n.lt.3 .or. n.gt.11) return
    letter=.false.
    digit=.false.
    do i=1,n
       ch=word(i:i)
       if(ch.ge.'A' .and. ch.le.'Z') then
          letter=.true.
       else if(ch.ge.'0' .and. ch.le.'9') then
          digit=.true.
       else if(ch.ne.'/') then
          return
       endif
    enddo
    is_call=letter .and. digit
  end function is_call

end module q65_heard
