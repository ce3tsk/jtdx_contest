! CE3TSK 2026-12-01 (Q65_PLAN.md step 3): the additions to WSJT-X's Q65 decoder - each a setting, every one OFF until
! it is asked for. With none on, the decoder is WSJT-X 3.3.0-beta11's and prints what WSJT-X's prints, byte for byte
! (test/decode/q65equal.sh).
!
! This module holds the switches alone. WSJT-X's own files ask it where an addition changes what they do
! (q65_decode.f90, one line each, on record in test/q65_verbatim); the file mode sets it (jtdxjt9 --q65 -0 add=N).
! The running program sets the ones the preset picked in Decode > Q65 decoding > Presets stands for (2026-12-27,
! q65preset.h), D by its threads, and P and Q while Pileup is on (q65_program.f90, q65_program_threads).
!
!   B (1)  the list decode at every signal of the period. WSJT-X tries its list of the DX call's expected messages
!          at the Rx frequency alone; the other signals of a period get the search with and without a priori symbols
!          and no list. With B each of them gets WSJT-X's own first step (q65_dec0: the sync against the list, the
!          list decode, then the plain decode) at its frequency before those passes - the "TEST REGION" WSJT-X's
!          ladder carries, which it never enters (its condition asks for a contest number of -1).
!
!   A (2)  a list for the station last heard at a signal's frequency (lib/q65/q65_heard.f90): each signal of the
!          period is tried against WSJT-X's own list of the station that was last read there, as if he were the DX
!          call. A stands in B's place in the ladder, so asking for A asks for B.
!
!   C (4)  a second look at the period: once it is decoded as the operator set it, it is decoded once more with
!          WSJT-X's drift search (Max Drift 50) - as the Decode button decodes: Deep, the signal at the Rx frequency
!          alone, the period's spectra kept, nothing counted into the averages a second time - and what the first
!          look did not print is printed. A signal that drifts 20 Hz a minute is not read at all without the drift
!          search, and the search costs a steady weak signal a little: neither setting is right for every signal
!          (Q65_PLAN.md 8f). The host does it (decode_q65.f90); WSJT-X's files untouched. A phantom: file's end.
!
!   D (8)  the fine search side by side, in threads (lib/q65/q65_side.f90): the search WSJT-X's ladder makes for one
!          signal after another, and one a priori pass after another, is made ahead for several at once; the ladder
!          asks for a search before it makes it and takes it only when it was made from exactly what the ladder
!          hands over. What is printed is what is printed without D - only sooner.
!
!   E (16) what was read is taken out, and a look under it (lib/q65/q65_subtract.f90): each signal the period's first
!          look read from this period alone is taken out of the period's audio - its 85 tones are known - and what is
!          left is decoded once more, everything of it, nothing counted into the averages a second time; what the
!          first look did not print is printed. FT8's and FT4's subtraction, for Q65: a signal that lies under one
!          some 13 dB stronger is not read without it, and WSJT-X passes over every signal that begins inside the
!          width of one it has decoded (Q65_PLAN.md 8f). The host does it (decode_q65.f90); nothing of WSJT-X's is
!          touched.
!
!   M2 (32) the fine search steps a quarter of a tone bin in frequency (lib/q65/q65_loops.f90 and its copy in
!          q65_side.f90). WSJT-X's fine search tries the frequency the sync search found, half a bin either side
!          of it and a whole bin either side. The sync search's spectra have bins of one baud: a signal that lies
!          a quarter of a bin from a bin's centre lies a quarter of a bin from every frequency that is tried, and
!          a decode attempt a quarter of a bin off has lost most of a dB. With M2 the five steps are the
!          frequency itself, a quarter of a bin either side and half a bin either side; in the search's distance
!          a quarter counts as the frequency itself and the half as WSJT-X's half. MSHV's fine search steps a
!          quarter too, with another set that never tries the frequency itself (Q65_PLAN.md 6c, M2; measured
!          against this one in 8f). Deep takes these five; Normal, which takes three of WSJT-X's (the frequency
!          and half a bin either side), takes the five too - three quarter steps would leave the half bin out
!          and lose the signals that lie there; Fast tries the one frequency, with M2 as without.
!
!   M1 (64) a time step whose level stands apart from the period's is brought to the period's level
!          (lib/q65/q65_agc.f90): the first step's spectra - what the sync searches, the list decode and the
!          first step's own decode read - time step by time step, by their 45th percentile at the Rx frequency
!          against the median of the period's, and each symbol's spectrum of the fine search the same way;
!          apart is more than twice the median or less than half of it. WSJT-X scales a period once: a
!          static crash, a pulse, a receiver whose gain steps then weigh more than the quiet moments
!          together, and the sync search follows them. A period without a disturbance is not touched; one
!          made readable has the decoder's own rate of phantom decodes (q65_agc.f90, its end). (The first
!          form divided every step, and printed one on even noise with a QSO in progress.) MSHV's "AGC" caps
!          a step's strongest bin too: not taken - it loses a weak signal beside a strong one (Q65_PLAN.md 6c; 8f).
!
!   M5 (128) on the averaged spectra, the a priori passes of the QSO's progress as well (lib/q65/q65_avgap.f90):
!          WSJT-X decodes the averages with "CQ ? ?" and "MyCall ? ?" whatever the QSO's state; from Tx1 on
!          "MyCall DxCall ?" is tried there too, behind WSJT-X's own passes. It reads the station whose call is
!          known and whose grid is not - or is another than the DX Grid box holds: his call of us with his grid
!          is on no list. The host tells this module the progress (q65_progress_set) before each period - and
!          whether a priori is for CQ alone, when M5 makes no pass, and whether this is Q65 Pileup, when its
!          passes leave the 78th bit free (q65_ap_flags_set), as WSJT-X's fine search is told both.
!
!   P (512) (2026-12-14, Q65_PLAN.md 8h, decision 36) Q65 Pileup's new caller: WSJT-X's a priori pass "MyCall ? ?"
!          keeps the 78th bit at nought in Pileup too (lib/q65/q65_ap.f90, iaptype 2), so a caller never heard who
!          sets the flag - he decoded the DX's CQ - has no pass that fits his first call, and is read WORSE than
!          one who does not set it, until the callers' list holds him. With P, and only in Pileup, that pass
!          leaves the bit open, as WSJT-X's pass for both calls does. Measured in file mode first, then (the
!          operator: "Yes, P goes") made by the running program while Pileup is in force (q65_program_threads ()).
!
!   Q (1024) (2026-12-14, the review of 8h, finding 4) Q65 Pileup's CQ: Pileup tells the decoder the NA VHF contest's
!          number, and with it WSJT-X's a priori pass for a CQ (iaptype 1) expects "CQ TEST" - but the Pileup DX
!          calls a plain CQ (WSJT-X's too), so a station waiting for his CQ in Pileup had no pass that fits it and
!          read it about a dB worse than with Pileup off (Q65-30A, forty periods: -25 dB 20 against 29, -26 dB 3
!          against 12). With Q, and only in Pileup, that pass expects the plain CQ. Made by the running program
!          in Pileup with P; file mode: add=1024.
!
!   H (256) a station that began late (lib/q65/q65_late.f90): where the first step read nothing from a single
!          period, it is made again for K = 24, 36, 48 and 60 of the 85 symbols, each time taking everything
!          before symbol K+1 for not received. WSJT-X's sync searches are made on the period's spectra with
!          that part at nought; the symbol spectra are cut, at the place found, from the spectra as they are,
!          and the symbols of that part made to say nothing - flat at the others' level for the list decode,
!          at nought for the step's own decode. Symbols that were never sent are noise, and the decoder takes
!          that noise for what was received. (H's first form decoded spectra at nought, and read by the
!          audio's level: Q65_PLAN.md 8f.)
!
!   W (2048) (2026-12-22, Q65_PLAN.md 8i) the fine search sees the whole audio (lib/q65/q65.f90, q65_analytic). WSJT-X
!          makes the fine search's signal from the period's spectrum with everything from 3000 Hz up set to nought
!          (its ana64) - and the first step, which reads to 5000 Hz, sends it signals with their tone anywhere. A
!          signal reaches 65 tones above its synchronisation tone - 1733 Hz in Q65-30D: with the tone above some
!          1250 Hz the fine search has its upper part cut off, and reads it worse or not at all. With W nothing is
!          set to nought. The line of WSJT-X's asks this module where its zeros begin; without W the answer is
!          WSJT-X's own number. Nothing changes for a signal that ends below 3000 Hz, and it costs no time.
!
!   T (4096) (2026-12-22, Q65_PLAN.md 8i) the tone's place: the first step again, a step higher and lower
!          (lib/q65/q65_tone.f90). The search for the synchronisation symbols gives one place for the tone, and
!          WSJT-X's first step decodes there; its fine search moves half a tone bin and a whole one. A signal spread
!          over many tones, with a spread that is not the same on both sides - an aurora's - is read over a
!          window of the tone's place some three tones wide, and the search puts the tone to one side of it.
!          Strong signals are lost that way. With T, where the first step read
!          nothing from a single period, its own decode is made again with the tone taken one and a half tones
!          higher, lower, three higher, three lower (40 and 80 Hz in Q65-30D), from the spectra the step has.
!
!   K (8192) (2026-12-22, Q65_PLAN.md 8i) his directed CQ on the list (lib/q65/q65_heard.f90). WSJT-X's list of the
!          messages a station can send holds one CQ, the plain one; "CQ AU DL8SCQ JN48" is another message (the
!          word after CQ is part of the 77 bits, and the code spreads every bit over all the tones), so it is on
!          no list and is read 4 dB worse than everything else that station sends. With K a station that was read
!          calling a CQ with a word is remembered with that CQ, as it was read (A's table), and wherever his list
!          is taken - for the DX call, and with A for the station last heard at a signal - that CQ is one message
!          more of it. A plain CQ heard from him later takes it away again. No list of CQ words anywhere.
!
!   X (16384) (2026-12-22, Q65_PLAN.md 8i) his CQ, whatever its word: one a priori pass more, "CQ <any word> DxCall
!          DxGrid" (lib/q65/q65_open.f90). WSJT-X's a priori passes know the plain CQ (its 29 bits), my call, or
!          both calls; a CQ with a word fits none of them. With X, while no QSO is in progress or we are calling
!          him (progress 0 and 1), and a DX call is set that is a plain standard one, the ladder makes a third pass
!          in which the first field is known to be a CQ's (its upper eight bits and its flag at nought - the word
!          is the twenty bits between, and is open), and his call, his locator when the DX Grid box holds one, and
!          the message type are known: 58 of the 78 bits, 42 without the locator. It needs no word and no list of
!          words. A decode of it carries q7 and the a priori mark, and is printed when it begins with CQ, DE or
!          QRZ. Not in a contest, not in Q65 Pileup, not when a priori is for CQ alone. (Its first form left the
!          whole first field open, 49 bits, and printed a call that was not sent: q65_open.f90.)
!
!   N (32768) (2026-12-27, Q65_PLAN.md 8w) more signals of the period searched (lib/q65/q65_near.f90). WSJT-X's list
!          of the period's signals is made of the twenty highest bins of its sync curve, measured against the noise of
!          the whole passband: where a receiver's passband falls off a plain signal in the quiet part is no signal,
!          and a few strong stations fill the twenty. With N every peak of that curve that stands out of the band, or
!          out of its own 250 Hz to either side, is searched too, behind WSJT-X's own. To be used with W: a signal
!          above 3000 Hz is found by N and read by W, and by neither alone.
!
! One decoder a process (decode_q65.f90), so one set of switches.
module q65_additions
  implicit none
  private
  public :: q65_additions_set,q65_additions_get,q65_addition
  public :: q65_fine_step,q65_fine_dist,q65_fine_normal
  public :: q65_fine_from
  public :: q65_progress_set,q65_progress
  public :: q65_ap_flags_set,q65_ap_cq_only,q65_ap_pileup
  public :: q65_tally,q65_tally_get
  public :: q65_scaled_count,q65_scaled_counts
  public :: q65_mark_bits,q65_mark_words
  public :: Q65_T_LATE,Q65_T_LATE_AGAIN,Q65_T_LATE_PASS,Q65_T_LATE_READ
  public :: Q65_T_AVG,Q65_T_AVG_AGAIN,Q65_T_AVG_PASS,Q65_T_AVG_READ
  public :: Q65_T_TONE,Q65_T_TONE_AGAIN,Q65_T_TONE_PASS,Q65_T_TONE_READ
  public :: Q65_T_OPEN_PASS,Q65_T_CQ_LISTED,Q65_T_OPEN_REFUSED,Q65_T_TONE_CLEARED,Q65_T_STEP_AGAIN,Q65_T_STEP_KEPT
  public :: Q65_T_STEP_NOMSG,Q65_T_STEP_SAID
  public :: Q65_T_MAX
  public :: Q65_ADD_B,Q65_ADD_A,Q65_ADD_C,Q65_ADD_D,Q65_ADD_E,Q65_ADD_M2,Q65_ADD_M1,Q65_ADD_M5,Q65_ADD_H,Q65_ADD_ALL
  public :: Q65_ADD_P,Q65_ADD_Q
  public :: Q65_ADD_W,Q65_ADD_T,Q65_ADD_K,Q65_ADD_X,Q65_ADD_N
  public :: Q65_T_NEAR_WALK,Q65_T_NEAR_MORE,Q65_T_NEAR_OWN
  public :: Q65_MAXLIST

  integer, parameter :: Q65_ADD_B=1            !the list decode at every signal of the period
  integer, parameter :: Q65_ADD_A=2            !... against the list of the station last heard there
  integer, parameter :: Q65_ADD_C=4            !a second look at the period with the drift search
  integer, parameter :: Q65_ADD_D=8            !the fine search side by side, in threads
  integer, parameter :: Q65_ADD_E=16           !what was read is taken out of the audio, and a look under it
  integer, parameter :: Q65_ADD_M2=32          !the fine search steps a quarter of a tone bin in frequency
  integer, parameter :: Q65_ADD_M1=64          !a time step whose level stands apart is brought to the period's
  integer, parameter :: Q65_ADD_M5=128         !on the averages, the a priori passes of the QSO's progress as well
  integer, parameter :: Q65_ADD_H=256          !the first step again with the period's beginning taken for not received
  integer, parameter :: Q65_ADD_P=512          !(2026-12-14) Pileup: "MyCall ? ?" with the 78th bit open
  integer, parameter :: Q65_ADD_Q=1024         !(2026-12-14) Pileup: the a priori CQ pass for a plain CQ, not "CQ TEST"
  integer, parameter :: Q65_ADD_W=2048         !(2026-12-22) the fine search sees the whole audio, not what lies below 3000 Hz alone
  integer, parameter :: Q65_ADD_T=4096         !(2026-12-22) the first step again with the tone a step higher and lower
  integer, parameter :: Q65_ADD_K=8192         !(2026-12-22) his directed CQ, as last heard, one message more of his list
  integer, parameter :: Q65_ADD_X=16384        !(2026-12-22) one a priori pass more: his CQ, whatever its word
  integer, parameter :: Q65_ADD_N=32768        !(2026-12-27) more signals of the period searched: peaks by their own surroundings, and all of them
  integer, parameter :: Q65_ADD_ALL=Q65_ADD_B+Q65_ADD_A+Q65_ADD_C+Q65_ADD_D+Q65_ADD_E+Q65_ADD_M2+Q65_ADD_M1+Q65_ADD_M5+Q65_ADD_H &
       +Q65_ADD_P+Q65_ADD_Q+Q65_ADD_W+Q65_ADD_T+Q65_ADD_K+Q65_ADD_X+Q65_ADD_N  !every addition there is

! The room in the decoder's list of the period's signals (q65.f90's candidates): WSJT-X's 20, and 40 of N's behind
! them (2026-12-27). What keeps the list, or something for each of its signals, has as much.
  integer, parameter :: Q65_MAXLIST=60

  integer, save :: additions=0
  integer, save :: progress=0                  !the QSO's progress of the period being decoded (M5), 0 to 5
  logical, save :: cq_only=.false.             !a priori is asked for CQ alone (M5 makes no pass then)
  logical, save :: pileup=.false.              !Q65 Pileup: the 78th bit is the partner's (M5's passes leave it free)

! What H and M5 did in a run, counted for the tests (the file mode says it at its end, q65_files.f90)
  integer, parameter :: Q65_T_LATE=1           !H: the first steps that came to it
  integer, parameter :: Q65_T_LATE_AGAIN=2     !   of them, the same step once more - left out
  integer, parameter :: Q65_T_LATE_PASS=3      !   the passes made, one for a K
  integer, parameter :: Q65_T_LATE_READ=4      !   the passes that read a message
  integer, parameter :: Q65_T_AVG=5            !M5: the averages that came to it
  integer, parameter :: Q65_T_AVG_AGAIN=6      !   of them, the same average once more - left out
  integer, parameter :: Q65_T_AVG_PASS=7       !   the passes made
  integer, parameter :: Q65_T_AVG_READ=8       !   the passes that read a message
  integer, parameter :: Q65_T_TONE=9           !T: the first steps that came to it
  integer, parameter :: Q65_T_TONE_AGAIN=10    !   of them, the same step once more - left out
  integer, parameter :: Q65_T_TONE_PASS=11     !   the decodes made, one for a place of the tone
  integer, parameter :: Q65_T_TONE_READ=12     !   the decodes that read a message
  integer, parameter :: Q65_T_OPEN_PASS=13     !X: the times the ladder was given its pass
  integer, parameter :: Q65_T_CQ_LISTED=14     !K: the lists that got a directed CQ as one message more
  integer, parameter :: Q65_T_OPEN_REFUSED=15  !X (2026-12-24): the decodes of its pass that were no CQ of his, taken back where they were made
  integer, parameter :: Q65_T_TONE_CLEARED=16  !T (2026-12-24): the times a decode of it cleared the averages where WSJT-X's own line did not
  integer, parameter :: Q65_T_STEP_AGAIN=17    !B (2026-12-24, 2026-12-25): the decodes of its step that were a message with a line already, or one kept already
  integer, parameter :: Q65_T_STEP_KEPT=18     !   those that were kept for behind the walk
  integer, parameter :: Q65_T_STEP_NOMSG=19    !   those that were no message
  integer, parameter :: Q65_T_STEP_SAID=20     !   and the kept ones that WSJT-X's lines printed behind the walk (the others the search had read too)
  integer, parameter :: Q65_T_NEAR_WALK=21     !N (2026-12-27): the walks that were made longer
  integer, parameter :: Q65_T_NEAR_MORE=22     !   the signals put behind their lists
  integer, parameter :: Q65_T_NEAR_OWN=23      !   of them, those that stand out of their own surroundings alone
  integer, parameter :: Q65_T_MAX=23           !so many counts
  integer, save :: scaled_by_level(2)=0              !M1: the time steps and the fine search's symbols brought to their period's level
  integer, save :: tally(Q65_T_MAX)=0

contains

! What is not an addition is not kept: a number above what exists sets what exists of it.
  subroutine q65_additions_set(n)
    integer, intent(in) :: n
    additions=iand(max(n,0),Q65_ADD_ALL)
    if(iand(additions,Q65_ADD_A).ne.0) additions=ior(additions,Q65_ADD_B)   !A stands in B's place
  end subroutine q65_additions_set

  integer function q65_additions_get()
    q65_additions_get=additions
  end function q65_additions_get

  logical function q65_addition(which)
    integer, intent(in) :: which
    q65_addition=iand(additions,which).ne.0
  end function q65_addition

! M2, asked by the fine search (WSJT-X's q65_loops and its copy in q65_side.f90) where WSJT-X's text has a number.
! The frequency step in tone bins: WSJT-X's half, a quarter with M2.
  real function q65_fine_step()
    q65_fine_step=0.5
    if(iand(additions,Q65_ADD_M2).ne.0) q65_fine_step=0.25
  end function q65_fine_step

! A frequency step's part of the search's distance, ndf the step's number (0, -1, 1, -2, 2). WSJT-X's is its
! square: 0 for the frequency itself, 1 for half a bin either side, 4 for a whole bin. With M2 the steps are a
! quarter and a half: the quarter counts 0 - a signal is as likely to lie there as at the frequency itself - and
! the half 1, as WSJT-X's half does.
  integer function q65_fine_dist(ndf)
    integer, intent(in) :: ndf
    q65_fine_dist=ndf**2
    if(iand(additions,Q65_ADD_M2).ne.0) q65_fine_dist=(ndf/2)**2
  end function q65_fine_dist

! How many frequency steps Normal takes: WSJT-X's three - the frequency and half a bin either side. With M2 five,
! as Deep: the frequency and a quarter either side alone would leave out the half bin, where a signal half a bin
! from the bins' centres is found.
  integer function q65_fine_normal()
    q65_fine_normal=3
    if(iand(additions,Q65_ADD_M2).ne.0) q65_fine_normal=5
  end function q65_fine_normal

! W, asked by WSJT-X's q65_analytic where its text has a number: the first bin of the fine search's spectrum that is
! set to nought, of bins 0 to nfft2-1 (0 to 6000 Hz). WSJT-X's is nfft2/2+1 - everything above 3000 Hz goes. With W
! it is nfft2: the range that is set to nought is empty.
  integer function q65_fine_from(nfft2)
    integer, intent(in) :: nfft2
    q65_fine_from=nfft2/2+1
    if(iand(additions,Q65_ADD_W).ne.0) q65_fine_from=nfft2
  end function q65_fine_from

! M5: the QSO's progress (0 calling CQ ... 5 signing off), told by the host before it decodes a period and asked
! by the averages' passes (q65_avgap.f90). What is no progress is nought.
  subroutine q65_progress_set(n)
    integer, intent(in) :: n
    progress=0
    if(n.ge.1 .and. n.le.5) progress=n
  end subroutine q65_progress_set

  integer function q65_progress()
    q65_progress=progress
  end function q65_progress

! M5 (the review of 818104d): what WSJT-X's fine search is told about its a priori passes, told by the host with
! the progress - a priori for CQ alone, and Q65 Pileup.
  subroutine q65_ap_flags_set(only_cq,in_pileup)
    logical, intent(in) :: only_cq,in_pileup
    cq_only=only_cq
    pileup=in_pileup
  end subroutine q65_ap_flags_set

  logical function q65_ap_cq_only()
    q65_ap_cq_only=cq_only
  end function q65_ap_cq_only

  logical function q65_ap_pileup()
    q65_ap_pileup=pileup
  end function q65_ap_pileup

! One more of what H, M5, T, X or K did (Q65_T_...), and the counts so far. (X's count is made in D's threads too.)
! For the marks of "the same once more" (H's and M5's): what is known - the a priori symbols, the list's words - as
! one number in which every value counts by its place. A plain sum is the same for two calls with as many bits set.
  real(8) function q65_mark_bits(v)
    integer, intent(in) :: v(:)
    integer :: i
    q65_mark_bits=0.d0
    do i=1,size(v)
       q65_mark_bits=q65_mark_bits + real(i,8)*real(v(i),8)
    enddo
  end function q65_mark_bits

  real(8) function q65_mark_words(w,n)
    integer, intent(in) :: w(:,:),n          !the list's first n words, a column each
    integer :: i,k
    q65_mark_words=0.d0
    do k=1,min(max(n,0),size(w,2))
       do i=1,size(w,1)
          q65_mark_words=q65_mark_words + real(i+size(w,1)*(k-1),8)*real(w(i,k),8)
       enddo
    enddo
  end function q65_mark_words

  subroutine q65_tally(which)
    integer, intent(in) :: which
    if(which.lt.1 .or. which.gt.size(tally)) return
    !$omp atomic
    tally(which)=tally(which)+1
  end subroutine q65_tally

  subroutine q65_tally_get(counts)
    integer, intent(out) :: counts(Q65_T_MAX)
    counts=tally
  end subroutine q65_tally_get

! CE3TSK 2026-12-04 (M1's second form): so many more time steps of the first step's spectra (which = 1) or symbols
! of the fine search (2) brought to their period's level - the fine search's from D's threads too - and the counts
! so far. A period without a disturbance adds nothing to either: that is what the tests ask of it.
  subroutine q65_scaled_count(which,n)
    integer, intent(in) :: which,n
    if(which.lt.1 .or. which.gt.2 .or. n.le.0) return
    !$omp atomic
    scaled_by_level(which)=scaled_by_level(which)+n
  end subroutine q65_scaled_count

  subroutine q65_scaled_counts(counts)
    integer, intent(out) :: counts(2)
    counts=scaled_by_level
  end subroutine q65_scaled_counts

end module q65_additions

! WHAT C PRINTS WITH A QSO IN PROGRESS (found 2026-12-04; Q65_PLAN.md section 9, decision 24). On 600 periods of
! noise, with my call known, no DX call given and the QSO progress 1, C printed one phantom decode:
! "AA1AAA W2BAS R QE89" - WSJT-X's a priori pass with both calls, made in the drift search, the grid read from
! noise. It is WSJT-X's own line: its decoder prints the same on that period with the DX call W2BAS entered, Max
! Drift 50 and a QSO in progress, and nothing at Max Drift 0. C's part is that it takes the look with Max Drift
! 50 at every period, unasked, and that a repeat with no DX call entered tries the station last heard at the Rx
! frequency. The other three states of knowledge, and every state without a QSO in progress, printed nothing.
! The operator's decision (2026-12-04): C stays as it is, off unless it is asked for, and is held to this - no
! line that WSJT-X's decoder at Max Drift 50 would not print. Nothing in the decoder refuses a Q65 line; in the
! running program the window marks one whose grid lies outside the sender's country (phantomdecodes.h), and
! this line is such a one.
