! CE3TSK 2026-12-02 (Q65_PLAN.md step 3, addition M5): on the averaged spectra, the a priori passes of the QSO's
! progress as well.
!
! WSJT-X's first step decodes the averaged spectra itself (q65_dec0 with iavg=2, its q65_dec_q012): without a
! priori symbols, then with "CQ ? ?" and with "MyCall ? ?" - whatever the QSO's state: the routine sets the QSO
! progress to nought (its line says "TEMPORARY"). A single period's fine search takes the passes of the progress -
! from Tx1 on "MyCall DxCall ?" - but the averages have no fine search. So a station whose call is known and who
! is too weak for one period is read from the averages by the list decode alone, and the list holds what can be
! foreseen of him: his reports, RRR, RR73, 73 - and his grid when the DX Grid box has it. Typed in for a sked
! without a grid, or with a grid that is not the one he sends, his call of us with his grid is on no list, and on
! the averages nothing that knows his call is tried.
!
! With M5 the passes of the progress are tried on the averages as well: behind WSJT-X's own, and those alone that
! WSJT-X's did not make - a type above 2. As the ladder makes them, that is both calls, and at the report and roger
! states both calls with RRR too. (WSJT-X's table has rows for 73 and RR73 there; its loop makes two passes at those
! states and never reaches them, in the fine search or here. The list decode reads those messages.) MSHV hands the
! progress to WSJT-X's routine in the place of the nought (Q65_PLAN.md 6c, M5), which then leaves "CQ ? ?" out from
! Tx1 on; here nothing that WSJT-X tries is left out.
!
! WSJT-X's q65_dec0 calls this in one line, behind its own decode of the averages (test/q65_verbatim holds the
! line). The loop is q65_dec_q012's with the progress in the place of its nought, its pass without a priori
! symbols left out, and a pass skipped whose symbols WSJT-X's q65_ap does not make - it leaves the mask of the
! pass before in place then (a call that is not a standard one, no DX call). test/q65_wiring.sh X8 holds the two
! loops to one text. The host tells the progress before each period (lib/q65/decode_q65.f90, q65_additions.f90).
! Off until asked for (jtdxjt9 --q65 -0 add=128); the running program sets none of it.
!
! CE3TSK 2026-12-03 (the review of 818104d, TODO.md 3.-343) - what the copied loop had brought with it, mended:
!   - "A priori for CQ alone" and Q65 Pileup. q65_dec_q012 asks q65_ap for neither - at its nought the first pass is
!     "CQ ? ?" whatever the first says, and no pass of its two knows both calls, where alone the second matters.
!     With the progress in the nought's place both matter: for CQ alone no pass of the progress is to be made (M5
!     made "MyCall DxCall ?" at the report state), and in Pileup the 78th bit is the partner's to set and must not
!     be taken for known. The host tells this module both, with the progress.
!   - Sub-mode F. q65_dec_q012 names the sub-modes A to E; with F (Q65-120F) the decode took symbol spectra of
!     2176 bins for spectra of 192 and read nothing. Named here. (WSJT-X's routine is left as it is.)
!   - The same average once more. With Max Drift 50 WSJT-X's ladder enters its first step a second time, on the
!     same spectra, for the drift search; M5's passes were made again and could read nothing new. Left out: the
!     passes are made once for an average, a frequency and what is known.
subroutine q65_avg_passes(s3,LL,snr2,dat4,idec,decoded)

  use q65
  use q65_open, only: Q65_OPEN_TYPE
  use q65_additions, only: q65_addition,Q65_ADD_M5,q65_progress,q65_ap_cq_only,q65_ap_pileup,q65_tally,   &
       Q65_T_AVG,Q65_T_AVG_AGAIN,Q65_T_AVG_PASS,Q65_T_AVG_READ,q65_mark_bits
  implicit none
  integer, intent(in) :: LL
  real :: s3(-64:LL-65,63)
  real, intent(inout) :: snr2
  integer, intent(inout) :: dat4(13),idec
  character(len=37), intent(inout) :: decoded
  character(len=78) :: c78
  integer :: nsubmode,iaptype,nQSOprogress,ncontest,ipass,irc      !(ibw is the module's, as in q65_dec_q012)
  real :: baud,b90,b90ts,esnodb
  logical :: lapcqonly,lq65pileup
  real(8) :: mark(10)
  real(8), save :: mark_was(10)=-1.d0
  real, external :: db

  if(.not.q65_addition(Q65_ADD_M5)) return
  nQSOprogress=q65_progress()
  if(nQSOprogress.lt.1 .or. nQSOprogress.gt.5) return
  if(q65_ap_cq_only()) return         !a priori for CQ alone: no pass of the progress - "CQ ? ?" is WSJT-X's own, made
  lq65pileup=q65_ap_pileup()
  call q65_tally(Q65_T_AVG)

! The same average at the same frequency with the same things known, at the same depth, once more: nothing to read
! that was not read. (2026-12-04, the review of a3a1a69: the depth's numbers, and what is known by its places.)
  mark=[sum(real(s3,8)),sum(real(s3(:,1:63:7),8)),real(LL,8),real(i0,8),real(nQSOprogress,8),   &
       q65_mark_bits(apsym0),merge(1.d0,0.d0,lq65pileup),real(ibwa,8),real(ibwb,8),real(maxiters,8)]
  if(all(mark.eq.mark_was)) then
     call q65_tally(Q65_T_AVG_AGAIN)
     return
  endif
  mark_was=mark

  nsubmode=0
  if(mode_q65.eq.2) nsubmode=1
  if(mode_q65.eq.4) nsubmode=2
  if(mode_q65.eq.8) nsubmode=3
  if(mode_q65.eq.16) nsubmode=4
  if(mode_q65.eq.32) nsubmode=5       !(not in q65_dec_q012: sub-mode F)

  baud=12000.0/nsps
  iaptype=0
  ncontest=0
  lapcqonly=.false.

  do ipass=1,npasses                  !Loop over AP passes
     apmask1=0                        !(not WSJT-X's line: a pass q65_ap does not make leaves no mask behind)
     call q65_ap(nQSOprogress,ipass,ncontest,lq65pileup,lapcqonly,iaptype, &
          apsym0,apmask1,apsymbols1)
     if(iaptype.le.2 .or. sum(apmask1).eq.0) cycle   !(not WSJT-X's line: its own passes made these, or there is none)
     if(iaptype.eq.Q65_OPEN_TYPE) cycle              !(2026-12-22, addition X: its pass is one of the ladder's - q65_dec_q012 made it on this average)
     call q65_tally(Q65_T_AVG_PASS)
     write(c78,1050) apmask1
1050 format(78i1)
     read(c78,1060) apmask
1060 format(13b6.6)
     write(c78,1050) apsymbols1
     read(c78,1060) apsymbols

     do ibw=ibwa,ibwb
        b90=1.72**ibw
        b90ts=b90/baud
        call q65_dec2(s3,nsubmode,b90ts,esnodb,irc,dat4,decoded)
        nrc=irc
        if(irc.ge.0) then
           snr2=esnodb - db(2500.0/baud) + 3.0     !Empirical adjustment
           idec=iaptype
           call q65_tally(Q65_T_AVG_READ)
           mark_was=-1.d0             !(what was read is not "the same once more")
           go to 100
        endif
     enddo
  enddo

100 return
end subroutine q65_avg_passes
