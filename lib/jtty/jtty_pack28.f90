! CE3TSK 2026-12-07 (JTTY_PLAN.md step 0, piece B): what stands between WSJT-X 3.3.0-beta11's JTTY files and this
! program's packjt77.
!
! A JTTY frame can carry a callsign in the 28 bits the 77-bit modes use for one. WSJT-X's JTTY files ask WSJT-X's
! packer for two routines, pack28 (c13, n28) and unpack28 (n28, c13, success). This program's packer is another
! one: its pack28 takes a switch that says whether the call goes into the transmit tables, its unpack28 the slice
! whose tables it reads. So the two files of WSJT-X's that asked for "packjt77" ask for THIS module instead - that
! line is the whole of what was changed in them, and test/jtty_verbatim.sh holds the record - and this module
! gives them the two names with WSJT-X's arguments, on top of this program's packer. Nothing else of packjt77's
! reaches them: it has no private part, and a local variable of theirs with the name of one of its variables
! would be that variable (Q65 went the same way, lib/q65/q65_pack77.f90).
!
! WHAT JTTY ASKS OF THE 28 BITS IS LESS THAN THE 77-BIT MODES DO, and that is why so little is needed here. A
! call goes into a frame only when it is a standard call that comes back from the 28 bits as it went in, and a
! frame's call is shown only when it is such a call (jtty_source_codec.f90's standard_call, jtty_mod.f90's
! jtty_standard_call: chkcall, no "/", no leading Q, letters and digits alone, then pack28 and unpack28 and the
! same text). A hashed call, "<...>" or "<K1ABC>", and the tokens DE, QRZ and CQ never pass that. So:
!
!   pack28     this program's, with its switch at 0: NO TABLE OF THE PACKER IS WRITTEN. A call that is not standard
!              gets its 22-bit hash as in WSJT-X, and JTTY then finds it does not come back and does not send it.
!   unpack28   the tokens and the standard calls are arithmetic alone, this program's. A HASH IS ANSWERED HERE, with
!              "<...>", AND NO TABLE OF THE PACKER IS READ: WSJT-X would name the call when its tables hold it, JTTY
!              refuses the answer either way, and this way a JTTY frame's bits never depend on what the 77-bit
!              modes have heard - nor does the JTTY receiver, which has a thread of its own in the program, touch
!              tables that the transmit path and the other decoders write.
!
! This program's unpack28 refuses a call that begins with two digits ("QU1RK", success false) where WSJT-X's
! gives the text; chkcall refuses such a text anyway, so a frame is shown or not as in WSJT-X.
!
! That the two routines answer as WSJT-X's own do, for every one of the 2**28 values a frame can hold and for the
! calls of its test lists, is test/decode/jttyequal.sh's (against WSJT-X's own library); each name against this
! program's packer called the long way is test/fortran/jtty_pack28.f90.
module jtty_pack28

  use packjt77, only: jtdx_pack28=>pack28,jtdx_unpack28=>unpack28

  implicit none
  private
  public :: pack28,unpack28

! the 28 bits' three ranges, as in both packers: tokens, then 2**22 hashes, then the standard calls
  integer, parameter :: NTOKENS=2063592,MAX22=4194304
! this program's slice for a message of ours (lib/q65/q65_pack77.f90: "the service slice, 27: no table touched");
! with the hashes answered here it only names a slice that exists
  integer, parameter :: SERVICE_SLICE=27

contains

subroutine pack28(c13,n28)
  character(len=13) :: c13
  integer, intent(out) :: n28

  call jtdx_pack28(c13,n28,0)
end subroutine pack28

subroutine unpack28(n28_0,c13,success)
  integer, intent(in) :: n28_0
  character(len=13) :: c13
  logical :: success

  if(n28_0.ge.NTOKENS .and. n28_0.lt.NTOKENS+MAX22) then
     c13='<...>'
     success=.true.
     return
  endif
  call jtdx_unpack28(n28_0,c13,success,SERVICE_SLICE)
end subroutine unpack28

end module jtty_pack28
