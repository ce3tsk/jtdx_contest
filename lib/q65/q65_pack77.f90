! CE3TSK 2026-12-01 (Q65_PLAN.md step 0, section 6d): what stands between WSJT-X 3.3.0-beta11's Q65 files and this
! program's packjt77.
!
! WSJT-X 3.3.0-beta11's message packer is another one than this program's. Its Q65 files ask it for
!   - a STATE OBJECT, pack77_state: my call, the DX call and the hash tables of one decoder, handed to every routine
!     ("..._for_state"), where this program's packjt77 keeps them in the module, once for the whole process;
!   - routines with other arguments: WSJT-X's unpack77 has four, this program's a fifth - the slice whose list of
!     calls it writes to; WSJT-X's pack77 gives i3 and n3 back, this program's reads them first as a hint and takes
!     a switch that says whether the message's calls go into the transmit tables.
! The Q65 files are WSJT-X's text and stay so. They do not use this program's packjt77 at all: every "use packjt77"
! of theirs names THIS module instead (and that is the whole of what was changed in them - test/q65_verbatim.sh
! holds the record, line by line), and this module gives them the names they ask for, with WSJT-X's arguments, on
! top of this program's packer. So nothing of packjt77's that they did not ask for reaches them either - packjt77
! has no private part, and a local variable of theirs with the name of one of its variables would be that variable.
!
! How WSJT-X's calls are answered - the two ways this program's packer is used are genft8's (lib/genft8.f90), and
! lib/msk144/genmsk_128_90.f90 says the same at its head:
!
!   with a state - the DECODER's own messages and decodes:
!     unpack77_for_state, a received message (nrx 1)    the state's my call and DX call are made known to the packer
!                                                       (fillhash, as at the start of every FT8 period), the message
!                                                       is unpacked in slice 1, and its calls are merged into the
!                                                       tables at once - what WSJT-X's unpack77 does by itself
!     pack77_for_state, pack77_legacy_..._for_state     a "service message": packed, no table touched (ntxhash 0)
!     unpack77_for_state, a message of ours (nrx 0)     the service slice, 27: no table touched
!     save_hash_call_for_state                          the call into the receive tables, its three hashes given back
!   without a state - a message that is TRANSMITTED (the simulator, q65code, the transmit path of step 2), and what
!   WSJT-X calls its "legacy" mode, in which the Q65 decoder is driven by MAP65 and uses the packer's own calls:
!     pack77, pack77_legacy_truncating_fallback         packed, its hashed calls kept in the transmit tables (ntxhash 1)
!     unpack77, a message of ours (nrx 0)               the transmit slice, 26: "<PJ4/K1ABC>", not "<...>"
!     unpack77, a received message (nrx 1)              slice 1, the packer's own my call and DX call
!     mycall13, dxcall13                                this program's packjt77's own two variables
!
! WSJT-X's "legacy truncating fallback" - a message that fits no type is sent as free text, cut at 13 characters -
! is what this program's pack77 does anyway. But for two things, which WSJT-X does not pack and this program's
! pack77 does (a character it does not know goes out as a blank): no message at all, and a text with a character
! the free text's alphabet lacks among the 13 that would be sent - "HELLO@WORLD". They are refused here, as in
! WSJT-X (q65_free_text_rule; WSJT-X's own unit test test_q65_source_encoding asks for it): the generator then
! gives "*** bad message ***" and no tones. Not taken over: WSJT-X's pack77 without "legacy" in its name refuses
! a free text of more than 13 characters too; the Q65 files give that name three-word messages of calls alone.
!
! CE3TSK 2026-12-01 (TODO.md 3.-326, the review of step 0, its findings R1 and R3): and two things of a TYPE 4
! message - one call in full, one by its hash - are WSJT-X's here and not this program's packer's
! (q65_type4_rule): the sub-type is nought, never the -1 this program's pack77 leaves standing where one of the
! calls is one its chkcall refuses; and a third word that is not RRR, RR73 or 73 makes the message none, where
! this program's pack77 packs it without that word.
!
! WHAT IS NOT WSJT-X'S: the messages themselves are packed and unpacked by this program's packjt77, with its rules.
! It refuses to unpack what WSJT-X prints in a few cases (the RTTY Roundup exchange and telemetry, which are switched
! off at the head of packjt77.f90; a hashed call it has reason to distrust), and it can name a hashed call from the
! remembered compound calls where WSJT-X prints <...>. A Q65 decode that this program's unpack77 refuses is not
! printed, as WSJT-X does not print one its own unpack77 refuses.
!
! ONE CALLER AT A TIME, in the decoder's process: the received path writes my call, the DX call and the receive
! tables as the FT8 decoder does between its passes. The Q65 decoder is entered from one thread (decode_q65.f90).
!
! Tests: test/fortran/q65_pack77.f90 (each name against this program's packer called the long way),
! test/decode/q65equal.sh (the decoder's lines and the code tool's tones against WSJT-X's own programs).
module q65_pack77

  use packjt77, only: jtdx_pack77=>pack77,jtdx_unpack77=>unpack77,save_hash_mycall,mycall13,dxcall13

  implicit none
  private
  public :: pack77_state,initialize_pack77_state,reset_pack77_state
  public :: pack77_for_state,pack77,unpack77_for_state,unpack77
  public :: pack77_legacy_truncating_fallback,pack77_legacy_truncating_fallback_for_state
  public :: save_hash_call_for_state,save_hash_call
  public :: mycall13,dxcall13
  public :: PACK77_STATUS_NOT_ENCODED,PACK77_STATUS_ENCODED,PACK77_TYPE1_RR73_TAIL

! What the Q65 decoder sets and this program's packer has to be told: the two calls. (WSJT-X's type holds the hash
! tables too; here they are packjt77's own.)
  type pack77_state
     character(len=13) :: mycall13='',dxcall13=''
  end type pack77_state

! WSJT-X's two values of a pack's status that the Q65 files ask for
  integer, parameter :: PACK77_STATUS_NOT_ENCODED=0
  integer, parameter :: PACK77_STATUS_ENCODED=1

! The last 19 bits of a standard message that ends in RR73: the "R" bit 0, the 15 bits of the grid field's value
! for RR73 (32403), the type 1. WSJT-X's packjt77_schema has it; q65_ap.f90 makes the a priori mask of "my call, the
! DX call, RR73" of it. test/fortran/q65_pack77.f90 holds it to what pack77 makes of such a message.
  integer, parameter :: PACK77_TYPE1_RR73_TAIL(19)=[0,1,1,1,1,1,1,0,1,0,0,1,0,0,1,1,0,0,1]

contains

subroutine initialize_pack77_state(state)
  type(pack77_state), intent(inout) :: state
! nothing to allocate: the tables are packjt77's (the statement that does nothing says the argument is not forgotten)
  if(.false.) state%mycall13=state%mycall13
end subroutine initialize_pack77_state

subroutine reset_pack77_state(state)
  type(pack77_state), intent(inout) :: state
  state%mycall13=''
  state%dxcall13=''
end subroutine reset_pack77_state

! my call and the DX call of the state made known to this program's packer, with their hashes - the start of a
! decode in the FT8 decoder (lib/fillhash.f90)
subroutine q65_pack77_known(state)
  use ft8_mod1, only : mycall12=>mycall,hiscall12=>hiscall
  type(pack77_state), intent(in) :: state
  mycall12=state%mycall13(1:12)
  hiscall12=state%dxcall13(1:12)
  call fillhash(1,.false.)
end subroutine q65_pack77_known

subroutine pack77_for_state(state,msg0,i3,n3,c77,status)
  type(pack77_state), target, intent(inout) :: state
  character(len=*), intent(in) :: msg0
  integer, intent(out) :: i3,n3
  character(len=77), intent(out) :: c77
  integer, intent(out), optional :: status
  character(len=37) :: msg

  if(.false.) state%mycall13=state%mycall13   !the state is not needed: nothing is written to a table
  msg=msg0
  i3=-1                              !this program's pack77 reads the two as a hint: -1, -1 is "none"
  n3=-1
  c77=' '
  call jtdx_pack77(msg,i3,n3,c77,0)
  call q65_type4_rule(msg0,i3,n3,c77)
  call q65_free_text_rule(msg0,i3,n3,c77)
  if(present(status)) status=merge(PACK77_STATUS_ENCODED,PACK77_STATUS_NOT_ENCODED,i3.ge.0)
end subroutine pack77_for_state

subroutine pack77(msg0,i3,n3,c77,status)
  character(len=*), intent(in) :: msg0
  integer, intent(out) :: i3,n3
  character(len=77), intent(out) :: c77
  integer, intent(out), optional :: status
  character(len=37) :: msg

  msg=msg0
  i3=-1
  n3=-1
  c77=' '
  call jtdx_pack77(msg,i3,n3,c77,1)
  call q65_type4_rule(msg0,i3,n3,c77)
  call q65_free_text_rule(msg0,i3,n3,c77)
  if(present(status)) status=merge(PACK77_STATUS_ENCODED,PACK77_STATUS_NOT_ENCODED,i3.ge.0)
end subroutine pack77

! What this program's pack77 packed and WSJT-X would not: nothing at all (this program's pack77 makes telemetry of
! it, type 0.5, all zeros), or - where it made free text, type 0.0 - a character outside the free text's alphabet
! among the first 13 of the message as WSJT-X reads it: a NUL as a blank, letters in upper case, blanks at its
! head and runs of blanks dropped (WSJT-X's pack77_normalized_message and pack77_free_text_alphabet_ok, written
! out). Then: no type, no bits.
subroutine q65_free_text_rule(msg0,i3,n3,c77)
  character(len=*), intent(in) :: msg0
  integer, intent(inout) :: i3,n3
  character(len=77), intent(inout) :: c77
  character(len=42), parameter :: alphabet=' 0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ+-./?'
  character(len=37) :: norm
  integer :: i
  logical :: ok

  call q65_normal(msg0,norm)
  ok=len_trim(norm).ge.1
  if(ok .and. i3.eq.0 .and. n3.eq.0) then
     do i=1,len_trim(norm(1:13))
        if(index(alphabet,norm(i:i)).eq.0) ok=.false.
     enddo
  endif
  if(ok) return
  i3=-1
  n3=-1
  c77=' '
end subroutine q65_free_text_rule

! The message as WSJT-X reads it before it packs: a NUL as a blank, letters in upper case, blanks at its head and
! runs of blanks dropped
subroutine q65_normal(msg0,norm)
  character(len=*), intent(in) :: msg0
  character(len=37), intent(out) :: norm
  character(len=1) :: c,c0
  integer :: i,j

  norm=' '
  c0=' '
  j=0
  do i=1,min(len_trim(msg0),len(norm))
     c=msg0(i:i)
     if(ichar(c).eq.0) c=' '
     if(c.eq.' ' .and. c0.eq.' ') cycle
     if(c.ge.'a' .and. c.le.'z') c=char(ichar(c)-32)
     j=j+1
     norm(j:j)=c
     c0=c
  enddo
end subroutine q65_normal

! CE3TSK 2026-12-01 (TODO.md 3.-326, the review of step 0: findings R1 and R3) - a message of type 4, one call in
! full and one by its hash, as this program's pack77 gives it back and WSJT-X 3.3.0-beta11's does not. THIS IS A
! FIX OF THE ADAPTER'S FIRST FORM, which handed both on as they came:
!   - THE SUB-TYPE LEFT AT -1 (R1). This program's pack77 sets n3 to nought where it finds both calls well formed.
!     Where one is not - a call its chkcall refuses: YW18FIFA, VK4FABC, 3DA0AB - and the other stands in angle
!     brackets, it sets the type and leaves n3 as it entered: -1, the "no hint" this module hands it. WSJT-X's
!     genq65 takes a message for packed when neither number is below nought ("if(i3.lt.0 .or. n3.lt.0) go to
!     998"), so every message of such a call was "*** bad message ***": no tones from q65sim, and the decoder's
!     list of the messages expected of such a DX call held nothing - "<K1ABC> YW18FIFA RR73" with both calls
!     known was decoded without the list (q0) where WSJT-X decodes it from the list (q3), some 4 dB weaker. A
!     type from 1 on has no sub-type: nought, as WSJT-X gives it.
!   - A THIRD WORD THAT IS NOT RRR, RR73 OR 73 (R3). Type 4 has two bits for those three and for nothing. This
!     program's pack77 takes any other third word - a report, a grid - for nothing and packs the message WITHOUT
!     it; WSJT-X refuses the message ("Cannot encode message"). The decoder's list asks for "<my call> his call
!     -50" to "... R+49" when both calls are compound: 200 entries that were all the one message without a
!     report, and the list decode of that very message failed on its own copies (reproduced: "<PJ4/AA1AAA>
!     VP2E/BB2BBB" at -25 dB, both calls known - q3 in WSJT-X three periods of three, here q0 once and nothing
!     twice). Refused here as in WSJT-X: no type, no bits - the generator then says "*** bad message ***" and
!     the list's entry is empty.
! Tests: test/fortran/q65_pack77.f90, test/decode/q65equal.sh rows 1, 10 and 16
subroutine q65_type4_rule(msg0,i3,n3,c77)
  character(len=*), intent(in) :: msg0
  integer, intent(inout) :: i3,n3
  character(len=77), intent(inout) :: c77
  character(len=37) :: norm,w3
  integer :: i1,i2

  if(i3.lt.1) return
  if(n3.lt.0) n3=0
  if(i3.ne.4) return
  call q65_normal(msg0,norm)
  i1=index(norm,' ')                         !behind the first word
  if(i1.lt.2) return
  i2=index(norm(i1+1:),' ')                  !behind the second
  if(i2.lt.2) return
  w3=norm(i1+i2+1:)                          !the third word, and whatever follows it
  if(w3.eq.' ' .or. w3.eq.'RRR' .or. w3.eq.'RR73' .or. w3.eq.'73') return
  i3=-1
  n3=-1
  c77=' '
end subroutine q65_type4_rule

subroutine pack77_legacy_truncating_fallback(msg0,i3,n3,c77,status)
  character(len=*), intent(in) :: msg0
  integer, intent(out) :: i3,n3
  character(len=77), intent(out) :: c77
  integer, intent(out), optional :: status
  call pack77(msg0,i3,n3,c77,status)
end subroutine pack77_legacy_truncating_fallback

subroutine pack77_legacy_truncating_fallback_for_state(state,msg0,i3,n3,c77,status)
  type(pack77_state), target, intent(inout) :: state
  character(len=*), intent(in) :: msg0
  integer, intent(out) :: i3,n3
  character(len=77), intent(out) :: c77
  integer, intent(out), optional :: status
  call pack77_for_state(state,msg0,i3,n3,c77,status)
end subroutine pack77_legacy_truncating_fallback_for_state

subroutine unpack77_for_state(state,c77,nrx,msg,unpk77_success)
  type(pack77_state), target, intent(inout) :: state
  character(len=77), intent(in) :: c77
  integer, intent(in) :: nrx
  character(len=37), intent(out) :: msg
  logical, intent(out) :: unpk77_success
  character(len=77) :: c

  c=c77
  if(nrx.eq.1) then
     call q65_pack77_known(state)
     call jtdx_unpack77(c,1,msg,unpk77_success,1)
     call fillhash(1,.true.)         !the message's calls into the tables: the next message may name them by hash
  else
     call jtdx_unpack77(c,0,msg,unpk77_success,27)
  endif
end subroutine unpack77_for_state

subroutine unpack77(c77,nrx,msg,unpk77_success)
  character(len=77), intent(in) :: c77
  integer, intent(in) :: nrx
  character(len=37), intent(out) :: msg
  logical, intent(out) :: unpk77_success
  character(len=77) :: c

  c=c77
  if(nrx.eq.1) then
     call jtdx_unpack77(c,1,msg,unpk77_success,1)
  else
     call jtdx_unpack77(c,0,msg,unpk77_success,26)
  endif
end subroutine unpack77

! WSJT-X's save_hash_call: the call into the tables, and its 10, 12 and 22 bit hashes given back. This program's
! packjt77 has that routine under the name save_hash_mycall (its own save_hash_call queues a call for a slice).
! Nothing is given back for a blank, "<...>" or a call under three characters - as in WSJT-X.
subroutine save_hash_call_for_state(state,c13,n10,n12,n22)
  type(pack77_state), target, intent(inout) :: state
  character(len=13), intent(in) :: c13
  integer, intent(inout) :: n10,n12,n22
  character(len=13) :: c

  if(.false.) state%mycall13=state%mycall13   !the tables are packjt77's, not the state's
  c=c13
  call save_hash_mycall(c,n10,n12,n22)
end subroutine save_hash_call_for_state

subroutine save_hash_call(c13,n10,n12,n22)
  character(len=13), intent(in) :: c13
  integer, intent(inout) :: n10,n12,n22
  character(len=13) :: c

  c=c13
  call save_hash_mycall(c,n10,n12,n22)
end subroutine save_hash_call

end module q65_pack77
