! CE3TSK 2026-12-22 (Q65_PLAN.md 8i, addition X): his CQ, whatever its word - one a priori pass more, "CQ <any word>
! DxCall DxGrid".
!
! WSJT-X's a priori passes know the plain CQ ("CQ ? ?", the 29 bits of the first field and its flag), my call
! ("MyCall ? ?"), or both calls ("MyCall DxCall ?", and that with RRR, 73 or RR73). A CQ with a word fits none of
! them: "CQ AU DL8SCQ JN48" has another first field than "CQ DL8SCQ JN48" - and, the code spreading every bit
! over all the tones, 51 of its 63 data tones are others. It is on no list either (addition K puts it there once
! it was read). So the one message a station sends before anybody answers him is the one the decoder knows least
! about, however much is known of him: with his call and locator in the boxes a CQ with a word was read not one
! file more than with nothing known (Q65_PLAN.md 8i).
!
! With X the ladder makes one pass more in which the WORD is not known and the rest of his CQ is:
!   - the first field is a CQ's. Every CQ - plain, with a number, with a word of one to four letters - is a value
!     of that field below 2**20 (the plain CQ is 2, the last word 532443), so its upper eight bits are nought
!     (bits 1 to 8), and so is its flag (29). The twenty bits between them are the word, and are open;
!   - his call with its flag (30 to 58, the ladder's own a priori symbols of the DX call), the bit that says no R
!     stands before the locator (59), his locator (60 to 74) when the DX Grid box holds one, and the message type
!     with the spare bit (75 to 78).
! 58 of the 78 bits; without a locator 42. It needs no word from anywhere, and no list of words.
!
! The first form of this pass left the whole first field open ("??? DxCall DxGrid", 49 bits: his call of another
! station was read too). It was measured on recordings of an aurora and gained 2 dB there with no line that was
! not sent; on the simulator's files it printed "MS1OHW K1ABC FN42" for a "CQ AU K1ABC FN42" - the right call and
! locator behind a call nobody sent - in one period of a hundred near the limit, at each of four levels. A first
! field read wrongly is nearly always a callsign to look at (all but two in a hundred of its values are one). Held
! to a CQ's values the pass read more (231 for 190 of 600 periods) and printed nothing that was not sent.
!
! What is read. Half of the values below 2**20 are no CQ: "DE" and "QRZ" (0 and 1), and the values above the
! last word, which the message format does not use and the unpacker prints as a call it does not know. A decode of
! this pass counts when its first field is a CQ's, DE or QRZ, and is no decode otherwise - so every line of the
! pass is a line of his, about himself.
!
! Where that is asked (2026-12-24, the review of c18cf2a, TODO.md 3.-415): WHERE THE DECODE IS MADE - WSJT-X's
! q65_dec2 and D's copy of it (q65_side.f90) call q65_open_read behind the codec, which knows the pass by its mask
! (no pass of WSJT-X's leaves a part of the first field open) and takes the decode back when the first field is
! none of his: the ladder goes on as if the pass had read nothing. The first form asked at the line (the host,
! decode_q65.f90, q65_open_fits on the text) - after WSJT-X's ladder had taken the decode for read: nothing was
! printed, and nothing more was tried at that signal, the fine search that reads it with nothing known among
! it; with Auto Clear Avg the averages were emptied for a line nobody saw. Shown with a transmission made for it
! (test/fortran/q65txgen's FIELD1, test/decode/q65add2.sh row 85): of sixty periods at -24 dB that are read
! without X, 21 were not read with it. No such message is sent by anybody - a decode that goes wrong lands there,
! and none was found in 1,320 periods near the limit. The host's question stays, behind this one.
!
! Where. The pass is the ladder's third, in the place WSJT-X's table of passes leaves empty, while no QSO is in
! progress or we are calling him (QSO progress 0 and 1: there WSJT-X makes two passes). So it is made wherever
! the ladder's passes are: in the first step (q65_dec_q012 - on a single period and on the averages), in the fine
! search at the Rx frequency and at the period's other signals, and in the searches D makes ahead. Not made:
! with a QSO further on; in a contest and in Q65 Pileup (their messages are others); when a priori is for CQ
! alone; without a DX call, or with one that is not a plain standard call (a compound call, /R, /P - their
! messages have another form, and nothing of them was measured).
!
! How. WSJT-X's files ask in three lines (test/q65_verbatim holds them): q65_decode.f90, where it sets its count
! of passes - at the Rx frequency and in its loop over the other signals - calls q65_open_ask, which says whether
! the pass is to be made for this decode and keeps the locator's bits; q65_ap.f90, at its end, calls q65_open_ap,
! which gives the pass its symbols when the ladder has come to the third pass and WSJT-X's table had none for
! it. A decode of the pass has the type 7 - printed q7, with the a priori mark (decode_q65.f90). M5's passes on
! the averages leave it out: the first step made it there already (q65_avgap.f90).
!
! Nothing until X is asked for (jtdxjt9 --q65 -0 add=16384); the running program sets none of it.
module q65_open
  implicit none
  private
  public :: q65_open_want,q65_open_symbols,q65_open_grid_bits,q65_open_fits
  public :: q65_open_mask,q65_open_cq_field
  public :: Q65_OPEN_TYPE,Q65_OPEN_PASS,Q65_OPEN_LAST_CQ

  integer, parameter :: Q65_OPEN_TYPE=7       !the pass's type (WSJT-X's are 1 to 6): what a decode of it is marked with
  integer, parameter :: Q65_OPEN_PASS=3       !its place in the ladder: behind WSJT-X's two
  integer, parameter :: Q65_OPEN_LAST_CQ=532443   !the first field's last value that is a CQ's (packjt77: DE 0, QRZ 1, CQ 2, CQ 000 to 999, CQ A to ZZZZ)

  logical, save :: wanted=.false.             !this decode's ladder makes the pass
  logical, save :: grid_known=.false.         !... with his locator
  integer, save :: grid_bits(15)=0            !the locator as a standard message carries it, the highest bit first

contains

! Whether the ladder is to make the pass for this decode - asked by q65_open_ask with what the ladder knows, and
! with X's own switch already seen to be on. his_plain: the DX call is a plain standard call.
  subroutine q65_open_want(nQSOprogress,ncontest,lq65pileup,lapcqonly,his_plain,hisgrid,npasses,yes)
    integer, intent(in) :: nQSOprogress,ncontest,npasses
    logical, intent(in) :: lq65pileup,lapcqonly,his_plain
    character(len=6), intent(in) :: hisgrid
    logical, intent(out) :: yes

    wanted=.false.
    grid_known=.false.
    grid_bits=0
    yes=.false.
    if(nQSOprogress.ne.0 .and. nQSOprogress.ne.1) return   !a QSO further on: WSJT-X's own passes are that state's
    if(ncontest.ne.0 .or. lq65pileup .or. lapcqonly) return
    if(.not.his_plain) return
    if(npasses.ne.Q65_OPEN_PASS-1) return                  !WSJT-X's two passes, and ours behind them - or nothing
    call q65_open_grid_bits(hisgrid,grid_bits,grid_known)
    wanted=.true.
    yes=.true.
  end subroutine q65_open_want

! A locator of four characters as the 15 bits a standard message carries (packjt77: 18 fields by 18, each of ten
! by ten squares, counted from AA00), the highest bit first. ok: it is such a locator.
  subroutine q65_open_grid_bits(hisgrid,bits,ok)
    character(len=6), intent(in) :: hisgrid
    integer, intent(out) :: bits(15)
    logical, intent(out) :: ok
    integer :: n,i

    bits=0
    ok=hisgrid(1:1).ge.'A' .and. hisgrid(1:1).le.'R' .and. hisgrid(2:2).ge.'A' .and. hisgrid(2:2).le.'R' .and.   &
         hisgrid(3:3).ge.'0' .and. hisgrid(3:3).le.'9' .and. hisgrid(4:4).ge.'0' .and. hisgrid(4:4).le.'9'
    if(.not.ok) return
    n=(ichar(hisgrid(1:1))-ichar('A'))*1800 + (ichar(hisgrid(2:2))-ichar('A'))*100 +   &
         (ichar(hisgrid(3:3))-ichar('0'))*10 + (ichar(hisgrid(4:4))-ichar('0'))
    do i=1,15
       bits(i)=iand(ishft(n,i-15),1)
    enddo
  end subroutine q65_open_grid_bits

! The pass's symbols, when this is its place: the ladder has come to the third pass and WSJT-X's table had no
! type for it (iaptype 0), and the ladder's a priori symbols hold a DX call. made: they were given.
  subroutine q65_open_symbols(ipass,iaptype,apsym0,apmask,apsymbols,made)
    integer, intent(in) :: ipass,apsym0(58)
    integer, intent(inout) :: iaptype,apmask(78),apsymbols(78)
    logical, intent(out) :: made

    made=.false.
    if(.not.wanted) return
    if(ipass.ne.Q65_OPEN_PASS .or. iaptype.ne.0) return
    if(apsym0(30).gt.1) return                 !no DX call in the ladder's symbols
    apmask=0
    apsymbols=0
    apmask(1:8)=1                              !a CQ's first field: its upper eight bits at nought - the word below them is open
    apmask(29)=1                               !... and its flag at nought
    apmask(30:58)=1                            !his call and its flag
    apsymbols(30:58)=apsym0(30:58)
    if(grid_known) then
       apmask(59:74)=1                         !no R before the locator, and the locator
       apsymbols(60:74)=grid_bits
    endif
    apmask(75:78)=1                            !a standard message; the spare bit at nought
    apsymbols(75:78)=(/0,0,1,0/)
    iaptype=Q65_OPEN_TYPE
    made=.true.
  end subroutine q65_open_symbols

! Whether a mask of a priori symbols, as the decoder holds it - thirteen symbols of six bits, the highest bit
! first - is this pass's: of the first field the upper eight bits and the flag known, the twenty bits between
! them open, and his call's first bit behind them known (q65_open_symbols). Bits 1 to 6 are the first symbol, 7 to
! 12 the second, and so on; the fifth holds bits 25 to 30.
  logical function q65_open_mask(apmask)
    integer, intent(in) :: apmask(13)
    q65_open_mask=apmask(1).eq.63 .and. apmask(2).eq.48 .and. apmask(3).eq.0 .and. apmask(4).eq.0 .and. apmask(5).eq.3
  end function q65_open_mask

! Whether a decoded message's first field - its first 28 bits, in the decoder's thirteen symbols - is a CQ's, DE or
! QRZ: a value up to the last word there is. What q65_open_fits asks of the text.
  logical function q65_open_cq_field(dat4)
    integer, intent(in) :: dat4(13)
    integer :: n28
    n28=ishft(iand(dat4(1),63),22)+ishft(iand(dat4(2),63),16)+ishft(iand(dat4(3),63),10)+ishft(iand(dat4(4),63),4)   &
         +ishft(iand(dat4(5),63),-2)
    q65_open_cq_field=n28.le.Q65_OPEN_LAST_CQ
  end function q65_open_cq_field

! Whether a decode of the pass is printed: its message begins with CQ, DE or QRZ - what a first field below 2**20
! is when it is a message of his about himself. The other half of those values the message format does not use.
! (The host asks it at the line, decode_q65.f90; since 2026-12-24 q65_open_read has asked the same of the bits
! before, where the decode was made.)
  logical function q65_open_fits(decoded)
    character(len=*), intent(in) :: decoded
    q65_open_fits=.false.
    if(len(decoded).lt.4) return
    q65_open_fits=decoded(1:3).eq.'CQ ' .or. decoded(1:3).eq.'DE ' .or. decoded(1:4).eq.'QRZ '
  end function q65_open_fits

end module q65_open

! WSJT-X's q65_decode.f90 calls this where it has set its count of a priori passes: one more when X's pass is to
! be made for this decode.
subroutine q65_open_ask(nQSOprogress,ncontest,lq65pileup,lapcqonly,hiscall,hisgrid,npasses)

  use q65_open, only: q65_open_want,Q65_OPEN_PASS
  use q65_additions, only: q65_addition,Q65_ADD_X
  implicit none
  integer, intent(in) :: nQSOprogress,ncontest
  logical, intent(in) :: lq65pileup,lapcqonly
  character(len=12), intent(in) :: hiscall
  character(len=6), intent(in) :: hisgrid
  integer, intent(inout) :: npasses
  logical :: std,yes
  external :: stdcall

  std=.false.
  if(q65_addition(Q65_ADD_X) .and. len_trim(hiscall).ge.3 .and. index(hiscall,'/').eq.0) call stdcall(hiscall,std)
  call q65_open_want(nQSOprogress,ncontest,lq65pileup,lapcqonly,std,hisgrid,npasses,yes)   !(X off: std is false, and the pass of a decode before is forgotten)
  if(yes) npasses=Q65_OPEN_PASS

  return
end subroutine q65_open_ask

! WSJT-X's q65_dec2 calls this behind the codec's decode, and so does D's copy of that routine (q65_side.f90): a
! decode made with X's mask whose first field is no CQ's, DE or QRZ is taken back - no decode, the symbols at
! nought, as the codec leaves them when it reads nothing - and the ladder goes on. Any other decode is left as it
! is; with X off no mask is the pass's. (From D's threads too: it holds nothing but a count.)
subroutine q65_open_read(apmask,dat4,irc)

  use q65_open, only: q65_open_mask,q65_open_cq_field
  use q65_additions, only: q65_tally,Q65_T_OPEN_REFUSED
  implicit none
  integer, intent(in) :: apmask(13)
  integer, intent(inout) :: dat4(13),irc

  if(irc.lt.0) return
  if(.not.q65_open_mask(apmask)) return
  if(q65_open_cq_field(dat4)) return
  irc=-1
  dat4=0
  call q65_tally(Q65_T_OPEN_REFUSED)

  return
end subroutine q65_open_read

! WSJT-X's q65_ap.f90 calls this at its end: the symbols of X's pass, when the ladder has come to it.
subroutine q65_open_ap(ipass,iaptype,apsym0,apmask,apsymbols)

  use q65_open, only: q65_open_symbols
  use q65_additions, only: q65_tally,Q65_T_OPEN_PASS
  implicit none
  integer, intent(in) :: ipass,apsym0(58)
  integer, intent(inout) :: iaptype,apmask(78),apsymbols(78)
  logical :: made

  call q65_open_symbols(ipass,iaptype,apsym0,apmask,apsymbols,made)
  if(made) call q65_tally(Q65_T_OPEN_PASS)

  return
end subroutine q65_open_ap
