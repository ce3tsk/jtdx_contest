//-------------------------------------------------------- MainWindow

#include "mainwindow.h"
#include "priorities.h"   /* CE3TSK 2026-10-03 */
#include <cinttypes>
#include <limits>
#include <fftw3.h>
#include <thread>

#include <QMessageBox>   // CE3TSK 2026-11-13 (3.-253): the contest log session's question
#include <QProcessEnvironment>
#include <iostream>
#include <QLineEdit>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QDesktopServices>
#include <QToolButton>   // CE3TSK: the Ko-fi button in the menu bar corner
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QStandardPaths>
#include <QDir>
#include <QDebug>
#include <QtConcurrent/QtConcurrentRun>
#include <QProgressDialog>
#include <QHostInfo>
#include <QVector>
#include <QCursor>
#include <QToolTip>
#include <QTextDocument>   /* CE3TSK: measuring the header line */
#include <QButtonGroup>
#include <QUdpSocket>
#include <QtMath>
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
#include <QRandomGenerator>
#endif

#include "revision_utils.hpp"
#include "qt_helpers.hpp"
#include "tooltip_wrap.hpp"   /* CE3TSK */
#include "soundout.h"
#include "soundin.h"
#include "Modulator.hpp"
#include "Detector.hpp"
#include "jttytxstream.h"   // CE3TSK 2026-12-07 (JTTY step 2a): JTTY's transmit audio device
#include "jttylog.h"        // CE3TSK 2026-12-08 (JTTY step 2c): the exchange on its way into the log
#include "plotter.h"
#include "about.h"
#include "widegraph.h"
#include "fastgraph.h"   // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): WSJT-X's Fast Graph, MSK144's picture
#include "sleep.h"
#include "logqso.h"
#include "exportcabrillo.h"   // CE3TSK 2026-11-05
#include "wav16to32.h"
#include "decoderange.h"
#include "contestreport.h"
#include "contestpoints.h"  // CE3TSK 2026-11-04
#include "contestscore.h"  // CE3TSK 2026-11-03: multipliers x points
#include "contestreply.h"
#include "gridchange.h"
#include "wsprmessage.h"   // CE3TSK 2026-10-14: the WSPR message of a transmission
#include "logfields.h"   // CE3TSK: what a log entry takes when the QSO skipped a step   /* CE3TSK: contest-mode rejection of signal-report messages */
#include "decodelabel.h"   // CE3TSK
#include "modetiming.h"   // CE3TSK: the per-mode timing constants
#include "msk144feed.h"   // CE3TSK 2026-11-17: MSK144's windows (MSK144_PLAN.md step 1a)
#include "autoseqstep.h"  // CE3TSK 2026-10-17: the auto sequencer's decisions
#include "txstep.h"    // CE3TSK 2026-10-19: guiUpdate ()'s Tx decisions
#include "txstart.h"   // CE3TSK 2026-10-23: our transmission's start, for a station sync's safe moment
#include "rxstep.h"    // CE3TSK 2026-10-19: readFromStdout ()'s sequencer decisions
#include "pickstep.h"  // CE3TSK 2026-10-19: processMessage ()'s - what a double click sets up
#include "waitreply.h" // CE3TSK 2026-10-21: Wait and Reply
#include "txcheck.h"      // CE3TSK 2026-10-18: does a Tx message go out as it is written
#include "contestmode.h"   // CE3TSK 2026-09-26: the modes a contest allows
#include "savedmode.h"     // CE3TSK 2026-09-26: the saved Mode/ModeTx made safe
#include "bandschedule.h"  // CE3TSK 2026-09-26: which scheduler entry fires
#include "actiongate.h"    // CE3TSK 2026-09-26: trigger () that obeys the enabled state
#include "bandchannels.h"  // CE3TSK 2026-09-26: the band buttons, and the other frequencies on a right click
#include "modepresets.h"   // CE3TSK 2026-11-07: and a mode button's decoding presets on a right click
#include "dialtuning.h"    // CE3TSK: the dial's wheel and clicks, the step under the pointer
#include "uilimits.h"      // CE3TSK: the .ui size limits against the current font
#include "geometryrestore.h"  // CE3TSK 2026-09-26: one restore rule for the main window, Wide Graph, Log QSO
#include "altlayout.h"        // CE3TSK 2026-10-20: View > Alternative layout
#include "receptionmap.h"     // CE3TSK 2026-11-16: View > Reception map (TODO.md 3.-260)
#include "q65callerswindow.h" // CE3TSK 2026-12-14: View > Q65 Pileup callers (Q65_PLAN.md 8h, P3)
#include "worldmapview.h"     // (stage 4) its map is handed the DXCC entities (dxccplaces.h)
#include "deletedlog.h"    // CE3TSK 2026-10-12: the decodes the prefix-to-grid table deleted, into a file
#include "stdcall.h"      // CE3TSK 2026-11-13: a standard callsign (stdCall ())
#include "contestsession.h"   // CE3TSK 2026-11-13: the contest log's session (TODO.md 3.-253)
#include "cqdirection.h"   // CE3TSK 2026-10-12: the word after CQ - a region or an activity - and the box it is typed into
#include <QPainter>
#include <functional>   // CE3TSK P13: the recursive menu hook
#include <QThread>                  /* CE3TSK: 16 bit wav expansion */
#include "decodedtext.h"
#include "Radio.hpp"
#include "Bands.hpp"
#include "TransceiverFactory.hpp"
#include "FrequencyList.hpp"
#include "StationList.hpp"
#include "LiveFrequencyValidator.hpp"
#include "MessageClient.hpp"
#include "wsprnet.h"
#include "eqsl.h"
#include "signalmeter.h"
#include "HelpTextWindow.hpp"
#include "Audio/BWFFile.hpp"
#include "FoxVerifier.hpp"   // CE3TSK
#include "UpdateChecker.hpp"   // CE3TSK: Help > Check for updates, and the update icon
#include "savepurge.h"   // CE3TSK 2026-10-23: Save > Remove saved files after 30 days
#include "logbackup.h"   // CE3TSK 2026-12-13: File > Back up the logs at start and exit
#include "atutune.h"   // CE3TSK 2026-10-23: a right click on Tune, the radio's own antenna tuner
#include "pwrmemory.h"   // CE3TSK 2026-12-03 (TODO.md 3.-346): the per-band levels, without the ones the slider cannot hold
#include "swrguard.h"   // CE3TSK 2026-10-23: Halt Tx when SWR > 2.5
#include "reservedlabel.h"   // CE3TSK 2026-10-26: the Pwr column keeps its size (3.-211)
#include "call3file.h"   // CE3TSK 2026-10-23: CALL3.TXT's Lookup line and the old bundled list (3.-200)
#include "clublog.h"   // CE3TSK 2026-11-21: the confirmations Club Log has (3.-280)
#include "qrzlogbook.h"   // CE3TSK 2026-11-22: QRZ.com's LoTW confirmations, added to Club Log's (3.-280)
#include <QPainter>
#include <QPainterPath>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QGridLayout>
#include <QStandardItemModel>
#include <QDialog>
#include <QDialogButtonBox>
#include <QPlainTextEdit>
#include <QLabel>
#include <QPushButton>

#include "ui_mainwindow.h"
#include "moc_mainwindow.cpp"



extern "C" {
  //----------------------------------------------------- C and Fortran routines
  void symspec_(struct dec_data *, int* k, int* ntrperiod, int* nsps,
                float* px, float s[], float* df3, int* nhsym, int* npts8);

  void four2a_(_Complex float *, int * nfft, int * ndim, int * isign, int * iform);
				
  void genft8_(char* msg, int* i3, int* n3, int* ntxhash, char* msgsent, char ft8msgbits[], int itone[], fortran_charlen_t, fortran_charlen_t);

  void genft4_(char* msg, int* ichk, int* ntxhash, char* msgsent, char ft4msgbits[], int itone[], fortran_charlen_t, fortran_charlen_t);

  // CE3TSK 2026-12-01 (Q65_PLAN.md step 2): lib/q65/genq65.f90, WSJT-X 3.3.0-beta11's - a message's 85 tones; iflag is
  // the spare 78th bit (Q65 Pileup's, nought here)
  void genq65_(char* msg, int* ichk, char* msgsent, int itone[], int* i3, int* n3, int* iflag, fortran_charlen_t, fortran_charlen_t);
  /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): WSJT-X 3.3.0-beta11's lib/get_q3list.f90 - the callers of tsil.3q as rows (q65pileup.h),
     a caller taken off, and the JPL ephemeris file the Moon's elevation is read from (its name ended by a nought, in 256 characters) */
  void get_q3list_(char* fname, bool* bDiskData, int* capacity, int* nlist, char* list, fortran_charlen_t, fortran_charlen_t);
  void rm_q3list_(char* fname, char* dxcall, fortran_charlen_t, fortran_charlen_t);
  void jpl_setup_(char* fname, fortran_charlen_t);

  // CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): lib/msk144/genmsk_128_90.f90 - the frame's tones, the transmit pair
  void genmsk_128_90_(char* msg, int* ichk, char* msgsent, int itone[], int* itype, fortran_charlen_t, fortran_charlen_t);

  void gen_ft8wave_(int itone[], int* nsym, int* nsps, float* bt, float* fsample, float* f0, float xjunk[], float wave[], int* icmplx, int* nwave);

  void gen_ft4wave_(int itone[], int* nsym, int* nsps, float* fsample, float* f0, float xjunk[], float wave[], int* icmplx, int* nwave);

  void gen9_(char* msg, int* ichk, char* msgsent, int itone[],
               int* itext, fortran_charlen_t, fortran_charlen_t);

  void gen10_(char* msg, int* ichk, char* msgsent, int itone[],
               int* itext, fortran_charlen_t, fortran_charlen_t);

  void gen65_(char* msg, int* ichk, char* msgsent, int itone[],
              int* itext, fortran_charlen_t, fortran_charlen_t);


  void genwspr_(char* msg, char* msgsent, int itone[], fortran_charlen_t, fortran_charlen_t);


  void azdist_(char* MyGrid, char* HisGrid, double* utch, int* nAz, int* nEl,
               int* nDmiles, int* nDkm, int* nHotAz, int* nHotABetter,
               fortran_charlen_t, fortran_charlen_t);

  void morse_(char* msg, int* icw, int* ncw, fortran_charlen_t);

  void wspr_downsample_(short int d2[], int* k);
  int savec2_(char* fname, int* TR_seconds, double* dial_freq, fortran_charlen_t);

  void wav12_(short d2[], short d1[], int* nbytes, short* nbitsam2);

  // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): WSJT-X's lib/hspec.f90, byte for byte - asked for the Fast Graph's
  // spectra alone (bmsk144 false: the decoding it would also do is the decoder thread's here)
  void hspec_(short int d2[], int* k, int* nutc0, int* ntrperiod, int* nrxfreq, int* ntol,
              bool* bmsk144, bool* btrain, double const pcoeffs[], int* ingain,
              char const * mycall, char const * hiscall, bool* bshmsg, bool* bswl,
              char const * ddir, float green[], float s[], int* jh, float * pxmax, float * rmsNoGain, char line[],
              fortran_charlen_t, fortran_charlen_t, fortran_charlen_t, fortran_charlen_t);

  void foxgen_();
}

int volatile itone[NUM_WSPR_SYMBOLS];	//Audio tones for all Tx symbols
int volatile icw[NUM_CW_SYMBOLS];	    //Dits for CW ID
dec_data_t dec_data;             // for sharing with Fortran

int rc;
qint32  g_iptt {0};
wchar_t buffer[256];
int   old_row {-1};
QVector<QColor> g_ColorTbl;
/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): the Fast Graph's picture, kept as WSJT-X keeps it - the period being
   received (hspec fills it, block by block) and the period before it, which the plot draws below */
float fast_green[703];
float fast_green2[703];
float fast_s[44992];                                    //44992=64*703
float fast_s2[44992];
int   fast_jh {0};
int   fast_jhpeak {0};
int   fast_jh2 {0};

namespace
{
  Radio::Frequency constexpr default_frequency {14076000};
  QRegularExpression message_alphabet {"[- @A-Za-z0-9+./?#<>]*"};
  QRegularExpression messagespec_alphabet {"[- @A-Za-z0-9+./?#<>;]*"};
  QRegularExpression wcall_alphabet {"[A-Za-z0-9/,]*"};
  QRegularExpression wcountry_alphabet {"[A-Za-z0-9/,*]*"};
  QRegularExpression wgrid_alphabet {"([a-r]{2,2}[0-9]{2,2}[,]{1,1})*",QRegularExpression::CaseInsensitiveOption};
  QRegularExpression cqdir_alphabet {cq_direction::typed ()};   /* CE3TSK 2026-10-12: four letters, it was two (cqdirection.h) */
  QRegularExpression dxCall_alphabet {"[A-Za-z0-9/]*"};
  QRegularExpression dxGrid_alphabet {"[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}"};
  QRegularExpression words_re {R"(^(?:(?<word1>(?:CQ|DE|QRZ)(?:\s?DX|\s(?:[A-Z]{2}|\d{3}))|[A-Z0-9/]+)\s)(?:(?<word2>[A-Z0-9/]+)(?:\s(?<word3>[-+A-Z0-9]+)(?:\s(?<word4>(?:OOO|(?!RR73)[A-R]{2}[0-9]{2})))?)?)?)"};
  constexpr int default_rx_audio_buffer_frames {-1}; // lets Qt decide
  constexpr int default_tx_audio_buffer_frames {-1}; // lets Qt decide

  int ms_minute_error (JTDXDateTime * jtdxtime)
  {
    auto const& now = jtdxtime->currentDateTime2 ();
    auto const& time = now.time ();
    auto second = time.second ();
    return now.msecsTo (now.addSecs (second > 30 ? 60 - second : -second)) - time.msec ();
  }

  /* CE3TSK 2026-10-21 (TODO.md 3.-180, the review 3.-179 4): JTDX_TEST_REPLAY_AS_LIVE - a TEST HOOK: a replay's lines
     (File > Open) count as lines of the air for Wait and Reply and Wait and Call, which otherwise never fire on a
     recording - that would key the rig on its lines. tools/ui-check/waitreply.sh and waitcall.sh drive them with replayed
     periods. Said on stderr when set, as JTDX_NO_DECODER_CHECK is: a silent switch is how it would stay on unseen */
  bool replayAsLive ()
  {
    static bool const on = [] {
      bool const set = qEnvironmentVariableIsSet ("JTDX_TEST_REPLAY_AS_LIVE");
      if (set) std::cerr << "JTDX_TEST_REPLAY_AS_LIVE is set: a replay's lines fire Wait and Reply and Wait and Call\n";
      return set;
    } ();
    return on;
  }
}

//--------------------------------------------------- MainWindow constructor
MainWindow::MainWindow(bool multiple, QSettings * settings, QSharedMemory *shdmem,
                       unsigned downSampleFactor, QNetworkAccessManager * network_manager,
                       QProcessEnvironment const& env, QWidget *parent) :
  QMainWindow(parent),
  m_jtdxtime {new JTDXDateTime()},

  m_env {env},
  m_dataDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)},
  m_valid {true},
  m_revision {revision ()},
  m_multiple {multiple},
  m_settings {settings},
  ui(new Ui::MainWindow),
//  m_olek {false},
//  m_olek2 {false},
  m_config {network_manager, settings, this},

  m_WSPR_band_hopping {settings, &m_config, this},
  m_WSPR_tx_next {false},
  m_wideGraph (new WideGraph(settings, m_jtdxtime)),
  m_fastGraph (new FastGraph (settings)),   // CE3TSK 2026-11-17
  m_logDlg (new LogQSO (settings, &m_config, m_jtdxtime, this)),
  m_lastDialFreq {145000000},
  //m_dialFreq {std::numeric_limits<Radio::Frequency>::max ()},
  m_dialFreqRxWSPR {0},
  m_detector {new Detector {RX_SAMPLE_RATE, double(NTMAX), m_jtdxtime , downSampleFactor}},
  m_FFTSize {6912 / 2},         // conservative value to avoid buffer overruns
  m_soundInput {new SoundInput},
  m_modulator {new Modulator {TX_SAMPLE_RATE, NTMAX, m_jtdxtime}},
  m_soundOutput {new SoundOutput},
  m_rx_audio_buffer_frames {0},
  m_tx_audio_buffer_frames {0},
  m_TRperiod {60.0},
  m_msErase {0},
  m_secBandChanged {0},
  m_secTxStopped {0},
  m_msDecStarted {0},
  m_freqNominal {0},
  m_freqTxNominal {0},
  m_lastDisplayFreq {0},
  m_mslastTX {0},
  m_mslastMon {0},
  m_msDecoderStarted {0},
  m_waterfallAvg {1},
  m_ntx {1},
  m_addtx {0},
  m_nlasttx {0},
  m_lapmyc {0},
  m_delay {0},
  m_XIT {0},
  m_ndepth {3},
  m_ncandthin {100},
  m_nFT8Cycles {3},
  m_nFT8SWLCycles {3},
  m_nFT8RXfSens {1},
  m_nFT4depth {3},
  m_sec0 {-1},
  m_RxLog {1},			//Write Date and Time to RxLog
  m_nutc0 {999999},
  m_ntr {0},
  m_tx {0},
  m_secID {0},
  m_pctx {0},
  m_nseq {0},
  m_nWSPRdecodes {0},
  m_used_freq {0},
  m_nguardfreq {51},
  m_idleMinutes {0},
  m_oldTx5Index {0},
  m_oldFreeMsgIndex {0},
  m_ft8threads {0},
  m_acceptUDP {1},
  m_lastCallingFreq {1500},
  m_saveWav {0},
  m_callMode {2},
  m_ft8Sensitivity {0},
  m_position {0},
  m_nsecBandChanged {0},
  m_nDecodes {0},
  m_ncand {0},
  m_btxok {false},
  m_diskData {false},
  m_loopall {false},
  m_txFirst {false},
  m_txGenerated {false},
  m_enableTx {false},
  m_restart {false},
  m_startAnother {false},
  m_showHarmonics {false},
  m_showMyCallMsgRxWindow {true},
  m_showWantedCallRxWindow {true},
  m_bypassRxfFilters {false},
  m_bypassAllFilters {false},
  m_windowPopup {false},
  m_autoErase {false},
  m_autoEraseBC {false},
  m_rprtPriority {false},
  m_dataAvailable {false},
  m_blankLine {false},
  m_notified {false}, 
  m_start {true},
  m_start2 {true},
  m_decodedText2 {false},
  m_freeText {false},
  m_sentFirst73 {false},
  m_reply_me {false},
  m_reply_other {false},
  m_reply_CQ73 {false},
  m_tci_mod_active {false},
  m_tci {false},
  m_counter {0},
  m_currentMessageType {-1},
  m_currentMessage {""},
  m_curMsgTx {""},
  m_lastMessageType {-1},
  m_lockTxFreq {false},
  m_skipTx1 {false},
  m_swl {false},
  m_filter {false},
  m_agcc {false},
  m_hint {true},
  m_disable_TX_on_73 {false},
  m_showTooltips {true},
  m_autoTx {false},
  m_autoseq {false},
  m_wasAutoSeq {false},
  m_Tx5setAutoSeqOff {false},
  m_FTsetAutoSeqOff {false},
  m_uploadSpots {false},
  m_uploading {false},
  m_txNext {false},
  m_grid6 {false},
  m_tuneup {false},
  m_bTxTime {false},
  m_rxDone {false},
  m_bSimplex {false},
  m_logqso73 {false},
  m_processAuto_done {false},
  m_haltTrans {false},
  m_crossbandHLOptionEnabled {true},
  m_repliedCQ {""},
  m_dxbcallTxHalted {""},
  m_currentQSOcallsign {""},
  m_callPrioCQ {false},
  m_callFirst73 {false},
  m_maxDistance {false},
  m_answerWorkedB4 {false},
  m_singleshot {false},
  m_autofilter {false},
  m_houndMode {false},
  m_commonFT8b {true},
  m_houndTXfreqJumps {false},
  m_spotDXsummit {false},
  m_FilterState {0},
  m_manualDecode {false},
  m_haltTxWritten {false},
  m_strictdirCQ {false},
  m_colorTxMsgButtons {false},
  m_txbColorSet {false},
  m_bMyCallStd {true},
  m_bHisCallStd {true},
  m_callNotif {false},
  m_gridNotif {false},
  m_countryNameTranslated {false},
  m_qsoLogged {false},
  m_logInitNeeded {false},
  m_dataFilesChanged {false},
  m_logBookLoaded {false},
  m_dxCallHidden {false},
  m_wantedchkd {false},
  m_menus {true},
  m_wasSkipTx1 {false},
  m_modeChanged {false},
  m_FT8WideDxCallSearch {false},
  m_multInst {false},
  m_myCallCompound {false},
  m_hisCallCompound {false},
  m_callToClipboard {true},
  m_rigOk {false},
  m_bandChanged {false},
  m_useDarkStyle {false},
  m_lostaudio {false},
  m_lasthint {false},
  m_monitoroff {false},
  m_savedRRR {false},
  m_lang {"en_US"},
  m_lastloggedcall {""},
  m_finishedCall {""},
  m_finishedTime {0},
  m_cqdir {""},
  m_cqWordBox {nullptr},
  m_cqWordBusy {false},
  m_cqWordMode77 {false},
  m_cqWordSent {},
  m_cqGenerated {false},
  m_lastMode {""},
  m_callsign {""},
  m_grid {""},
  m_name {""},
  m_timeFrom {""},
  m_m_prefix {""},
  m_m_continent {""},
  m_spotText {""},
  m_QSOProgress {CALLING},
  m_transmittedQSOProgress {CALLING},
  tx_status_label {new QLabel {"Receiving"}},
  mode_label {new QLabel {""}},
  last_tx_label {new QLabel {""}},
  txwatchdog_label {new QLabel {""}},
  progressBar {new QProgressBar},
  date_label {new QLabel {""}},
  lastlogged_label {new QLabel {""}},
  qso_count_label {new QLabel {""}},
  contest_score_label {new QLabel {""}},   /* CE3TSK */
  wsprNet {new WSPRNet {network_manager, this}},
  Eqsl {new EQSL {network_manager, this}},
  m_hisCall {""},
  m_hisGrid {""},
  m_hisGridFromCall3 {false},
  m_wantedCall {""}, m_wantedCountry {""}, m_wantedPrefix {""}, m_wantedGrid {""},
  m_wantedCallList {}, m_wantedCountryList {}, m_wantedPrefixList {}, m_wantedGridList {},
  m_appDir {QApplication::applicationDirPath ()},
  m_palette {"Linrad"},
  m_mode {"FT8"},
  m_oldmode {""},
  m_modeTx {"FT8"},
  m_rpt {"-15"},
  m_rptSent {"-15"},
  m_rptRcvd {"-15"},
  m_pfx {
      "1A", "1S",
      "3A", "3B6", "3B8", "3B9", "3C", "3C0", "3D2", "3D2C",
      "3D2R", "3DA", "3V", "3W", "3X", "3Y", "3YB", "3YP",
      "4J", "4L", "4S", "4U1I", "4U1U", "4W", "4X",
      "5A", "5B", "5H", "5N", "5R", "5T", "5U", "5V", "5W", "5X", "5Z",
      "6W", "6Y",
      "7O", "7P", "7Q", "7X",
      "8P", "8Q", "8R",
      "9A", "9G", "9H", "9J", "9K", "9L", "9M2", "9M6", "9N",
      "9Q", "9U", "9V", "9X", "9Y",
      "A2", "A3", "A4", "A5", "A6", "A7", "A9", "AP",
      "BS7", "BV", "BV9", "BY",
      "C2", "C3", "C5", "C6", "C9", "CE", "CE0X", "CE0Y",
      "CE0Z", "CE9", "CM", "CN", "CP", "CT", "CT3", "CU",
      "CX", "CY0", "CY9",
      "D2", "D4", "D6", "DL", "DU",
      "E3", "E4", "E5", "EA", "EA6", "EA8", "EA9", "EI", "EK",
      "EL", "EP", "ER", "ES", "ET", "EU", "EX", "EY", "EZ",
      "F", "FG", "FH", "FJ", "FK", "FKC", "FM", "FO", "FOA",
      "FOC", "FOM", "FP", "FR", "FRG", "FRJ", "FRT", "FT5W",
      "FT5X", "FT5Z", "FW", "FY",
      "M", "MD", "MI", "MJ", "MM", "MU", "MW",
      "H4", "H40", "HA", "HB", "HB0", "HC", "HC8", "HH",
      "HI", "HK", "HK0", "HK0M", "HL", "HM", "HP", "HR",
      "HS", "HV", "HZ",
      "I", "IS", "IS0",
      "J2", "J3", "J5", "J6", "J7", "J8", "JA", "JDM",
      "JDO", "JT", "JW", "JX", "JY",
      "K", "KC4", "KG4", "KH0", "KH1", "KH2", "KH3", "KH4", "KH5",
      "KH5K", "KH6", "KH7", "KH8", "KH9", "KL", "KP1", "KP2",
      "KP4", "KP5",
      "LA", "LU", "LX", "LY", "LZ",
      "OA", "OD", "OE", "OH", "OH0", "OJ0", "OK", "OM", "ON",
      "OX", "OY", "OZ",
      "P2", "P4", "PA", "PJ2", "PJ7", "PY", "PY0F", "PT0S", "PY0T", "PZ",
      "R1F", "R1M",
      "S0", "S2", "S5", "S7", "S9", "SM", "SP", "ST", "SU",
      "SV", "SVA", "SV5", "SV9",
      "T2", "T30", "T31", "T32", "T33", "T5", "T7", "T8", "T9", "TA",
      "TF", "TG", "TI", "TI9", "TJ", "TK", "TL", "TN", "TR", "TT",
      "TU", "TY", "TZ",
      "UA", "UA2", "UA9", "UK", "UN", "UR",
      "V2", "V3", "V4", "V5", "V6", "V7", "V8", "VE", "VK", "VK0H",
      "VK0M", "VK9C", "VK9L", "VK9M", "VK9N", "VK9W", "VK9X", "VP2E",
      "VP2M", "VP2V", "VP5", "VP6", "VP6D", "VP8", "VP8G", "VP8H",
      "VP8O", "VP8S", "VP9", "VQ9", "VR", "VU", "VU4", "VU7",
      "XE", "XF4", "XT", "XU", "XW", "XX9", "XZ",
      "YA", "YB", "YI", "YJ", "YK", "YL", "YN", "YO", "YS", "YU", "YV", "YV0",
      "Z2", "Z3", "ZA", "ZB", "ZC4", "ZD7", "ZD8", "ZD9", "ZF", "ZK1N",
      "ZK1S", "ZK2", "ZK3", "ZL", "ZL7", "ZL8", "ZL9", "ZP", "ZS", "ZS8"
      },
  m_sfx {"P",  "0",  "1",  "2",  "3",  "4",  "5",  "6",  "7",  "8",  "9",  "A"},
  m_dateTimeQSOOn {m_jtdxtime->currentDateTimeUtc2()},
  m_status {QsoHistory::NONE},
  mem_jtdxjt9 {shdmem},
  m_downSampleFactor (downSampleFactor),
  m_audioThreadPriority (QThread::HighPriority),
//  m_audioThreadPriority (QThread::HighestPriority),
//  m_audioThreadPriority (QThread::TimeCriticalPriority),
  m_bandEdited {false},
  m_splitMode {false},
  m_monitoring {false},
  m_tx_when_ready {false},
  m_transmitting {false},
  m_tune {false},
  m_txwatchdog {false},
  m_block_pwr_tooltip {false},
  m_PwrBandSetOK {true},
  m_okToPost {false},
  m_lastMonitoredFrequency {default_frequency},
  m_toneSpacing {0.},
  m_geometry_restored {2},
  m_firstDecode {0},
  m_optimizingProgress {"Optimizing decoder FFTs for your CPU.\n"
      "Please be patient,\n"
      "this may take a few minutes", QString {}, 0, 1, this},
  m_messageClient {new MessageClient {QApplication::applicationName (), QCoreApplication::applicationVersion (),
                   m_config.udp_server_name (), m_config.udp_server_port (),
                   this}},
  psk_Reporter {new PSK_Reporter {m_messageClient, this}}
{
  ui->setupUi(this);
  m_bandButtonsTimer.setSingleShot (true);   // CE3TSK: View > Band buttons, see scheduleBandButtons ()
  m_bandButtonsTimer.setInterval (0);
  connect (&m_bandButtonsTimer, &QTimer::timeout, this, &MainWindow::rebuildBandButtons);
  connect (&m_bandButtonsTimer, &QTimer::timeout, this, &MainWindow::rebuildHopList);   // CE3TSK 2026-10-20: Tab 3 follows the list too
  m_hopTimer.setInterval (250);   // CE3TSK 2026-10-20: band hopping, see hopTick ()
  connect (&m_hopTimer, &QTimer::timeout, this, &MainWindow::hopTick);
  buildHopTab ();
  /* CE3TSK 2026-10-20: the Tx tab picks the messages sent - Tab 1's or Tab 2's. Tab 3 (band hopping) has none, so the
     tab whose messages are sent is the last of the two that was shown (messageTab ()) */
  connect (ui->tabWidget, &QTabWidget::currentChanged, this, [this] (int index) { if (0 == index || 1 == index) m_messageTab = index; });
  m_dialWheelTimer.setSingleShot (true);   // CE3TSK: dial wheel tuning, see dialFrequencyWheel ()
  m_dialWheelTimer.setInterval (200);
  connect (&m_dialWheelTimer, &QTimer::timeout, this, &MainWindow::applyDialWheel);
  wrap_tooltips (this);   /* CE3TSK: Qt does not word-wrap a plain tooltip, see tooltip_wrap.hpp */
  /* CE3TSK: a QAction's tooltip never appears in a menu unless that menu asks for it. Asked
     here for View, Mode, DXpedition and Misc (2026-10-23: Hide clear phantom messages, its only one), and by the three preset menus for themselves (see
     markRecommendedPresets). Every other menu still says no, so the tooltip authored on
     actionConvert_bit_depth (File) is folded by wrap_tooltips and shown nowhere.
     Mode holds two, FT2's and (2026-11-17) MSK144's, and has_own_tooltip keeps the other seven entries
     silent rather than echoing their own labels back. */
  ui->menuView->setToolTipsVisible (true);
  ui->menuMode->setToolTipsVisible (true);
  ui->menuDXpedition->setToolTipsVisible (true);   // CE3TSK: two tooltips, SuperFox mode's and the Fox verifier's
  ui->menuMisc->setToolTipsVisible (true);   // CE3TSK 2026-10-23: Hide clear phantom messages says which ones
  ui->menuSave->setToolTipsVisible (true);   // CE3TSK 2026-10-23: and Remove saved files after 30 days what it removes
  /* CE3TSK 2026-12-13 (TODO.md 3.-385, the operator: "Switch the Q65 menu's tooltips on"): Decode > Q65 decoding shows
     the tips its entries have had in the form since the mode's step 1 - averaging, Auto Clear Avg, Clear Avg, Single
     decode, the EME delay - and Repeat 73's. They are folded above (wrap_tooltips); an entry without a tip of its
     own (the depths, the submenus) stays silent, as in the other menus. */
  ui->menuQ65_decoding->setToolTipsVisible (true);
  /* CE3TSK 2026-12-18 (TODO.md 3.-397, asked by Yoshi JP1LRT): AutoSeq > Report message priority says what it does - among
     stations of the same priority one that sent us a report goes first, and Max distance overrules it (qsohistory.cpp,
     algo 16 and 32; test_reportpriority shows each). Its only tip there: the other entries have none and stay silent. */
  ui->menuAutoSeq->setToolTipsVisible (true);
  m_config.set_jtdxtime (m_jtdxtime);
  /* CE3TSK 2026-10-04: Settings checks the operator's own call and grid against cty.dat (ownstation.h) - the
     logbook the windows use, and nothing while cty.dat is not read */
  m_config.set_country_lookup ([this] (QString const& call) -> QString {
      return (m_contest.running ? m_contestLog : m_logBook).countryData ()->loaded () ? dxccOf (call) : QString {};
    });
  ui->decodedTextBrowser->setConfiguration (&m_config);
  ui->decodedTextBrowser2->setConfiguration (&m_config);
  ui->decodedTextBrowser->setDistanceField (true);   // CE3TSK 2026-10-20: Band Activity shows the distance and azimuth (distancefield.h)
  refreshSpecialOp (true); /* CE3TSK: initial, must not clear DX or halt TX */
  m_qsoHistory.jtdxtime = m_jtdxtime;
  m_qsoHistory2.jtdxtime = m_jtdxtime; 
  m_baseCall = Radio::base_callsign (m_config.my_callsign ());
 
  m_optimizingProgress.setWindowModality (Qt::WindowModal);
  m_optimizingProgress.setAutoReset (false);
  m_optimizingProgress.setMinimumDuration (15000); // only show after 15s delay

  m_tci = m_config.tci_audio() && m_config.is_tci();
  // Closedown.
  connect (ui->actionExit, &QAction::triggered, this, &QMainWindow::close);

  // parts of the rig error message box that are fixed

  m_rigErrorMessageBox.setInformativeText (tr ("Do you want to reconfigure the radio interface?"));
  m_rigErrorMessageBox.setStandardButtons (JTDXMessageBox::Cancel | JTDXMessageBox::Ok | JTDXMessageBox::Retry);
  m_rigErrorMessageBox.setDefaultButton (JTDXMessageBox::Ok);
  m_rigErrorMessageBox.translate_buttons();
  m_rigErrorMessageBox.setIcon (JTDXMessageBox::Critical);

  // start audio thread and hook up slots & signals for shutdown management
  // these objects need to be in the audio thread so that invoking
  // their slots is done in a thread safe way
  m_soundOutput->moveToThread (m_audioThread.get ());
  m_modulator->moveToThread (m_audioThread.get ());
  m_soundInput->moveToThread (m_audioThread.get ());
  m_detector->moveToThread (m_audioThread.get ());
  bool ok;
  auto buffer_size = env.value ("JTDX_RX_AUDIO_BUFFER_FRAMES", "0").toInt (&ok);
  m_rx_audio_buffer_frames = ok && buffer_size ? buffer_size : default_rx_audio_buffer_frames;
  buffer_size = env.value ("JTDX_TX_AUDIO_BUFFER_FRAMES", "0").toInt (&ok);
  m_tx_audio_buffer_frames = ok && buffer_size ? buffer_size : default_tx_audio_buffer_frames;
  // hook up sound output stream slots & signals and disposal
  connect (this, &MainWindow::initializeAudioOutputStream, m_soundOutput, &SoundOutput::setFormat);
  connect (m_soundOutput, &SoundOutput::error, this, &MainWindow::showSoundOutError);
  connect (m_soundOutput, &SoundOutput::started, this, &MainWindow::audioOutputStarted);   // CE3TSK 2026-12-08: its start's time, for ALL.TXT
  // connect (m_soundOutput, &SoundOutput::status, this, &MainWindow::showStatusMessage);
  connect (this, &MainWindow::outAttenuationChanged, m_soundOutput, &SoundOutput::setAttenuation);
  connect (m_audioThread.get (), &QThread::finished, m_soundOutput, &QObject::deleteLater);

  // hook up Modulator slots and disposal
  connect (this, &MainWindow::transmitFrequency, m_modulator, &Modulator::setFrequency);
  connect (this, &MainWindow::endTransmitMessage, m_modulator, &Modulator::stop);
  connect (this, &MainWindow::tune, m_modulator, &Modulator::tune);
  connect (this, &MainWindow::sendMessage, m_modulator, &Modulator::start);
  connect (m_audioThread.get (), &QThread::finished, m_modulator, &QObject::deleteLater);

  // hook up the audio input stream signals, slots and disposal
  connect (this, &MainWindow::startAudioInputStream, m_soundInput, &SoundInput::start);
  connect (this, &MainWindow::suspendAudioInputStream, m_soundInput, &SoundInput::suspend);
  connect (this, &MainWindow::resumeAudioInputStream, m_soundInput, &SoundInput::resume);
  connect (this, &MainWindow::finished, m_soundInput, &SoundInput::stop);
  connect(m_soundInput, &SoundInput::error, this, &MainWindow::showSoundInError);
  // connect(m_soundInput, &SoundInput::status, this, &MainWindow::showStatusMessage);
  connect (m_audioThread.get (), &QThread::finished, m_soundInput, &QObject::deleteLater);

  connect (this, &MainWindow::finished, this, &MainWindow::close);

  // hook up the detector signals, slots and disposal
  connect (this, &MainWindow::FFTSize, m_detector, &Detector::setBlockSize);
  
  connect(m_detector, &Detector::framesWritten, this, &MainWindow::dataSink,Qt::QueuedConnection);
  connect (m_audioThread.get (), &QThread::finished, m_detector, &QObject::deleteLater);

  // setup the waterfall
  connect(m_wideGraph.data (), SIGNAL(freezeDecode2(int)),this,SLOT(freezeDecode(int)));
  connect(m_wideGraph.data (), SIGNAL(f11f12(int)),this,SLOT(bumpFqso(int)));
  connect(m_wideGraph.data (), SIGNAL(setXIT2(int)),this,SLOT(setXIT(int)));

  connect (this, &MainWindow::finished, m_wideGraph.data (), &WideGraph::close);
  connect (this, &MainWindow::finished, m_fastGraph.data (), &FastGraph::close);   // CE3TSK 2026-11-17: it saves its settings at its close

  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): the MSK144 decoder, in a thread of its own (msk144decoder.h). The
     windows this thread hands over wait in that thread's queue and are decoded in their order; the lines come back
     the same way. It idles in every other mode. */
  qRegisterMetaType<Msk144Window> ("Msk144Window");
  m_fastGraph->setClock (m_jtdxtime);   // CE3TSK 2026-11-18 (the review 3.-270 P13): the picture's time is the program's
  m_mskDecoder = new Msk144Decoder {m_dataDir.absolutePath ()};
  m_mskDecoder->moveToThread (m_mskThread.get ());
  connect (m_mskThread.get (), &QThread::finished, m_mskDecoder, &QObject::deleteLater);
  connect (this, &MainWindow::mskWindow, m_mskDecoder, &Msk144Decoder::decode);
  connect (m_mskDecoder, &Msk144Decoder::decoded, this, &MainWindow::mskDecoded);
  connect (m_mskDecoder, &Msk144Decoder::periodEnd, this, &MainWindow::mskPeriodEnd);
  m_mskThread->start ();
  jttySetup ();   // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY's receiver in its thread, its lines, the Detector's feed

  // setup the log QSO dialog
  connect (m_logDlg.data (), &LogQSO::acceptQSO, this, &MainWindow::acceptQSO2);
  connect (this, &MainWindow::finished, m_logDlg.data (), &LogQSO::close);

  // Network message handlers
  connect (m_messageClient, &MessageClient::reply, this, &MainWindow::replyToUDP);
  connect (m_messageClient, &MessageClient::replay, this, &MainWindow::replayDecodes);
  connect (m_messageClient, &MessageClient::halt_tx, [this] (bool enableTx_only) {
      if (m_config.accept_udp_requests ()) {
        if (enableTx_only) { if (ui->enableTxButton->isChecked ()) ui->enableTxButton->click(); }
//		else { ui->stopTxButton->click(); }
		else { haltTx("UDP request "); waitReplyHold (); }   // CE3TSK 2026-10-21: the operator's, from the client
      }
    });
  connect (m_messageClient, &MessageClient::error, this, &MainWindow::networkError);
  connect (m_messageClient, &MessageClient::free_text, [this] (QString const& text, bool send) {
      if (m_config.accept_udp_requests ()) {
        // send + non-empty text means set and send the free text
        // message, !send + non-empty text means set the current free
        // text message, send + empty text means send the current free
        // text message without change, !send + empty text means clear
        // the current free text messageski
        txwatchdog (false);
        qDebug () << "Free text UDP message - text:" << text << "send:" << send << "text empty:" << text.isEmpty ();
        if (0 == messageTab ()) {
          if (!text.isEmpty ()) {
            ui->tx5->setCurrentText (text);
          }
          if (send) {
            ui->txb5->click ();
          } else if (text.isEmpty ()) {
            ui->tx5->setCurrentText (text);
          }
        } else if (1 == messageTab ()) {
          if (!text.isEmpty ()) {
            ui->freeTextMsg->setCurrentText (text);
          }
          if (send) {
            ui->rbFreeText->click ();
          } else if (text.isEmpty ()) {
            ui->freeTextMsg->setCurrentText (text);
          }
        }
      }
    });

  connect (m_messageClient, &MessageClient::set_tx_deltafreq, [this] (quint32 tx_delta_frequency) {
    if (m_config.accept_udp_requests ()) {
        txwatchdog (false);
        quint32 start_freq=m_wideGraph->nStartFreq();
        quint32 max_freq=m_wideGraph->Fmax();
        if(tx_delta_frequency > start_freq && tx_delta_frequency < max_freq) ui->TxFreqSpinBox->setValue(tx_delta_frequency);
    }
  });

  // CE3TSK 2026-10-15: the TX period as the message gives it - a sender of direction and Send alone leaves it (triggercq.h)
  connect (m_messageClient, &MessageClient::trigger_CQ, [this] (QString const& direction, bool tx_period_given, bool tx_period, bool send) {
    if (m_config.accept_udp_requests ()) {
        txwatchdog (false);
        if (0 == messageTab ()) {
          if (direction != ui->direction1LineEdit->text()) ui->direction1LineEdit->setText(direction);
          if (send) ui->txb6->click ();
          if (tx_period_given && tx_period != m_txFirst) ui->TxMinuteButton->click ();
          if (send && !m_enableTx) ui->enableTxButton->click ();
        }
        if (1 == messageTab ()) {
          if (direction != ui->directionLineEdit->text()) ui->directionLineEdit->setText(direction);
          if (send) ui->pbCallCQ->click ();
          if (tx_period_given && tx_period != m_txFirst) ui->TxMinuteButton->click ();
          if (send && !m_enableTx) ui->enableTxButton->click ();
        }
    }
  });

  // Hook up WSPR band hopping
  connect (ui->band_hopping_schedule_push_button, &QPushButton::clicked
           , &m_WSPR_band_hopping, &WSPRBandHopping::show_dialog);
  connect (ui->sbTxPercent, static_cast<void (QSpinBox::*) (int)> (&QSpinBox::valueChanged)
           , &m_WSPR_band_hopping, &WSPRBandHopping::set_tx_percent);

  on_EraseButton_clicked ();
  clearDX ("");

  m_modeGroup = new QActionGroup(this);   // CE3TSK 2026-09-26: kept, transmitDisplay () greys it
  for (auto const& m : modeTable ()) m.action->setActionGroup(m_modeGroup);
  mskMenuSetup ();   // CE3TSK 2026-11-17: Decode > MSK144 decoding
  q65MenuSetup ();   // CE3TSK 2026-12-01: Decode > Q65 decoding
  m_q65LastTx = QDateTime::currentDateTimeUtc ();   // nothing sent yet: the program's start stands for it
  buildModeButtons ();   // CE3TSK: View > Mode buttons, one per entry just grouped

  QActionGroup* languageGroup = new QActionGroup(this);
  ui->actionEnglish->setActionGroup(languageGroup);
  ui->actionEstonian->setActionGroup(languageGroup);
  ui->actionRussian->setActionGroup(languageGroup);
  ui->actionCatalan->setActionGroup(languageGroup);
  ui->actionCroatian->setActionGroup(languageGroup);
  ui->actionDanish->setActionGroup(languageGroup);
  ui->actionDutch->setActionGroup(languageGroup);
  ui->actionHungarian->setActionGroup(languageGroup);
  ui->actionSpanish->setActionGroup(languageGroup);
  ui->actionSwedish->setActionGroup(languageGroup);
  ui->actionFrench->setActionGroup(languageGroup);
  ui->actionItalian->setActionGroup(languageGroup);
  ui->actionGerman->setActionGroup(languageGroup);   // CE3TSK
  ui->actionLatvian->setActionGroup(languageGroup);
  ui->actionPolish->setActionGroup(languageGroup);
  ui->actionPortuguese->setActionGroup(languageGroup);
  ui->actionPortuguese_BR->setActionGroup(languageGroup);
  ui->actionChinese_simplified->setActionGroup(languageGroup);
  ui->actionChinese_traditional->setActionGroup(languageGroup);
  ui->actionJapanese->setActionGroup(languageGroup);
  ui->actionKorean->setActionGroup(languageGroup);   // CE3TSK

  QActionGroup* saveGroup = new QActionGroup(this);
  ui->actionNone->setActionGroup(saveGroup);
  ui->actionSave_decoded->setActionGroup(saveGroup);
  ui->actionSave_all->setActionGroup(saveGroup);

  QActionGroup* DepthGroup = new QActionGroup(this);
  ui->actionQuickDecode->setActionGroup(DepthGroup);
  ui->actionMediumDecode->setActionGroup(DepthGroup);
  ui->actionDeepestDecode->setActionGroup(DepthGroup);

  QActionGroup* FT8CyclesGroup = new QActionGroup(this);
  ui->actionDecFT8cycles3->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles4->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles5->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles6->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles7->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles8->setActionGroup(FT8CyclesGroup);
  ui->actionDecFT8cycles9->setActionGroup(FT8CyclesGroup);

  QActionGroup* FT8SWLCyclesGroup = new QActionGroup(this);
  ui->actionDecFT8SWLcycles3->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles4->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles5->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles6->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles7->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles8->setActionGroup(FT8SWLCyclesGroup);
  ui->actionDecFT8SWLcycles9->setActionGroup(FT8SWLCyclesGroup);


  QActionGroup* FT8RXfreqSensitivityGroup = new QActionGroup(this);
  ui->actionRXfLow->setActionGroup(FT8RXfreqSensitivityGroup);
  ui->actionRXfMedium->setActionGroup(FT8RXfreqSensitivityGroup);
  ui->actionRXfHigh->setActionGroup(FT8RXfreqSensitivityGroup);
  
  // CE3TSK: decoding presets - radio actions, none checked while the controls match no preset
  QActionGroup* FT8PresetGroup = new QActionGroup(this);
#if QT_VERSION >= QT_VERSION_CHECK(5,14,0)
  FT8PresetGroup->setExclusionPolicy(QActionGroup::ExclusionPolicy::ExclusiveOptional);
#else
  // older Qt: a plain group; refreshDecodePreset() sets all three states explicitly whenever
  // the menu opens, and after a preset is applied, so the radio behaviour is kept by hand
  FT8PresetGroup->setExclusive(false);
#endif
  ui->actionFT8PresetDefault->setActionGroup(FT8PresetGroup);
  ui->actionFT8PresetMaxEfficiency->setActionGroup(FT8PresetGroup);
  ui->actionFT8PresetMaxDecodes->setActionGroup(FT8PresetGroup);
  ui->actionFT8PresetPipelineLight->setActionGroup(FT8PresetGroup);
  markRecommendedPresets();   // CE3TSK
  markFT4Presets();   // CE3TSK item 67
  markFT2Presets();   // CE3TSK step 5: the same marks on FT2's tiers
  markMSK144Presets();   // CE3TSK 2026-12-18 (MSK144_PLAN.md section 24): and on MSK144's presets
  markQ65Presets();   // CE3TSK 2026-12-27 (Q65_PLAN.md 8x): and on Q65's
  q65PageSetup ();   // CE3TSK 2026-12-28: page "Q", from the menu's entries as they read now
  mskPageSetup ();   // CE3TSK 2026-12-29: and page "M", MSK144's
  ui->actionFT8PresetPipeline->setActionGroup(FT8PresetGroup);
  ui->actionFT8PresetPipelineFull->setActionGroup(FT8PresetGroup);
  ui->actionFT8PresetPipelineRun->setActionGroup(FT8PresetGroup);
  // CE3TSK: decode bandwidth radio entries (decoderange.h), the index kept in each action's data
  QActionGroup* BWGroup = new QActionGroup(this);
  {
    QAction* bw[] = {ui->actionBW0, ui->actionBW1, ui->actionBW2, ui->actionBW3, ui->actionBW4, ui->actionBW5,
                     ui->actionBW6, ui->actionBW7, ui->actionBW8, ui->actionBW9, ui->actionBW10, ui->actionBW11, ui->actionBW12, ui->actionBW13};
    for (int i = 0; i < DECODE_BW_COUNT; ++i) { bw[i]->setData(i); bw[i]->setActionGroup(BWGroup); }
    connect(BWGroup, &QActionGroup::triggered, this, [this](QAction* a) { m_decodeBandwidth=a->data().toInt(); });
  }
  // CE3TSK: the TX background's radio entries
  QActionGroup* FT8BgGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT8BgOff, ui->actionFT8BgAuto, ui->actionFT8Bg1, ui->actionFT8Bg2, ui->actionFT8Bg3, ui->actionFT8Bg4, ui->actionFT8Bg5}) a->setActionGroup(FT8BgGroup);
  QActionGroup* BgCyclesGroup = new QActionGroup(this);
  for (auto a : {ui->actionBgCycles3, ui->actionBgCycles4, ui->actionBgCycles5, ui->actionBgCycles6, ui->actionBgCycles7, ui->actionBgCycles8, ui->actionBgCycles9}) a->setActionGroup(BgCyclesGroup);
  QActionGroup* BgSWLCyclesGroup = new QActionGroup(this);
  for (auto a : {ui->actionBgSWLcycles3, ui->actionBgSWLcycles4, ui->actionBgSWLcycles5, ui->actionBgSWLcycles6, ui->actionBgSWLcycles7, ui->actionBgSWLcycles8, ui->actionBgSWLcycles9}) a->setActionGroup(BgSWLCyclesGroup);
  QActionGroup* BgRXfGroup = new QActionGroup(this);
  for (auto a : {ui->actionBgRXfLow, ui->actionBgRXfMedium, ui->actionBgRXfHigh}) a->setActionGroup(BgRXfGroup);
  QActionGroup* BgSensGroup = new QActionGroup(this);
  for (auto a : {ui->actionBgSensMin, ui->actionBgSensLow, ui->actionBgSensSubpass}) a->setActionGroup(BgSensGroup);
  QActionGroup* FT4EnsembleGroup = new QActionGroup(this);   // CE3TSK: FT4 ensemble members, same shape
  for (auto a : {ui->actionFT4EnsembleOff, ui->actionFT4EnsembleAuto, ui->actionFT4EnsembleBudget, ui->actionFT4Ensemble1, ui->actionFT4Ensemble2, ui->actionFT4Ensemble3,
                 ui->actionFT4Ensemble4, ui->actionFT4Ensemble5, ui->actionFT4Ensemble6}) a->setActionGroup(FT4EnsembleGroup);
  QActionGroup* FT4BgEnsembleGroup = new QActionGroup(this);   // CE3TSK item 59: the TX background's ladder
  for (auto a : {ui->actionFT4BgEnsembleOff, ui->actionFT4BgEnsembleAuto, ui->actionFT4BgEnsemble1, ui->actionFT4BgEnsemble2, ui->actionFT4BgEnsemble3,
                 ui->actionFT4BgEnsemble4, ui->actionFT4BgEnsemble5, ui->actionFT4BgEnsemble6}) a->setActionGroup(FT4BgEnsembleGroup);
  QActionGroup* FT4BgEffortGroup = new QActionGroup(this);   // CE3TSK item 69
  for (auto a : {ui->actionFT4BgFast, ui->actionFT4BgMedium, ui->actionFT4BgDeep}) a->setActionGroup(FT4BgEffortGroup);
  QActionGroup* FT4SensGroup = new QActionGroup(this);   // CE3TSK item 72
  for (auto a : {ui->actionFT4SensStd, ui->actionFT4SensLow}) a->setActionGroup(FT4SensGroup);
  QActionGroup* FT4BgSensGroup = new QActionGroup(this);   // CE3TSK item 73
  for (auto a : {ui->actionFT4BgSensStd, ui->actionFT4BgSensLow}) a->setActionGroup(FT4BgSensGroup);
  QActionGroup* FT4RXfGroup = new QActionGroup(this);   // CE3TSK item 75
  for (auto a : {ui->actionFT4RXfLow, ui->actionFT4RXfMedium, ui->actionFT4RXfHigh}) a->setActionGroup(FT4RXfGroup);
  QActionGroup* FT4BgRXfGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT4BgRXfLow, ui->actionFT4BgRXfMedium, ui->actionFT4BgRXfHigh}) a->setActionGroup(FT4BgRXfGroup);
  QActionGroup* FT8EnsembleGroup = new QActionGroup(this);   // CE3TSK: ensemble effort radio entries
  for (auto a : {ui->actionFT8EnsembleOff, ui->actionFT8EnsembleAuto, ui->actionFT8EnsembleBudget, ui->actionFT8Ensemble1, ui->actionFT8Ensemble2,
                 ui->actionFT8Ensemble3, ui->actionFT8Ensemble4, ui->actionFT8Ensemble5}) a->setActionGroup(FT8EnsembleGroup);
  connect(ui->menuFT8_decoding, &QMenu::aboutToShow, this, &MainWindow::refreshDecodePreset);
  /* CE3TSK: the Ko-fi button, in the menu bar's right corner. The title bar itself belongs to
     the window manager, so this is the closest a Qt application can put it - and it sits on the
     line directly below, which is what the slides do with their fixed top-left button. Same
     cup as the About dialog uses, on its own and large - a wordmark that small would not be
     readable (contrib/support_cup_*.png, drawn by tools/make_support_button.py). Flat: no
     frame until hovered, and the tooltip carries the words. */
  {
    auto * kofi = new QToolButton {this};
    kofi->setAutoRaise (true);
    kofi->setCursor (Qt::PointingHandCursor);
    kofi->setObjectName ("kofiButton");
    kofi->setIcon (QIcon {m_useDarkStyle ? ":/support_cup_dark.png" : ":/support_cup_light.png"});
    kofi->setIconSize (QSize {28, 28});   // the cup alone - the wordmark would be unreadable here
    kofi->setToolTip (tr ("Support JTDX_contest on Ko-fi"));
    connect (kofi, &QToolButton::clicked, this,
             [] { QDesktopServices::openUrl (QUrl {"https://ko-fi.com/ce3tsk"}); });
    /* CE3TSK 2026-09-22: and the UPDATE icon to its left - hidden until the background check finds a newer
       version (UpdateChecker.hpp). Two arrows in a circle, drawn here in the Ko-fi cup's own colours, slowly
       pulsing between the full colour and a mid tone (paintUpdateIcon); a click runs Help > Check for updates. */
    m_updateButton = new QToolButton {this};
    m_updateButton->setAutoRaise (true);
    m_updateButton->setCursor (Qt::PointingHandCursor);
    m_updateButton->setObjectName ("updateButton");
    m_updateButton->setIconSize (QSize {28, 28});
    m_updateButton->setFixedWidth (28);   // no padding either side: it sits right against the cup (the operator: closer)
    m_updateButton->setToolTip (tr ("New update available"));
    /* its place is kept while it is hidden, and a gap stands between it and the cup: the operator saw the two
       collide, and the cup moved when the icon appeared */
    { auto sp = m_updateButton->sizePolicy (); sp.setRetainSizeWhenHidden (true); m_updateButton->setSizePolicy (sp); }
    m_updateButton->hide ();
    connect (m_updateButton, &QToolButton::clicked, this, &MainWindow::on_actionCheck_for_updates_triggered);
    m_updatePulse.setInterval (80);   // 12 Hz is smooth for a change this slow
    connect (&m_updatePulse, &QTimer::timeout, this, [this] { paintUpdateIcon (updatePulsePhase ()); });
    paintUpdateIcon (0.0);
    auto * corner = new QWidget {this};
    corner->setObjectName ("menuCorner");
    corner->setStyleSheet ("#menuCorner {background: transparent;}");   // the menu bar's own colour shows through, not the window's
    auto * row = new QHBoxLayout {corner};
    row->setContentsMargins (0, 0, 0, 0);
    row->setSpacing (0);
    row->addWidget (m_updateButton);
    row->addWidget (kofi);
    ui->menuBar->setCornerWidget (corner, Qt::TopRightCorner);
  }
  connect(ui->menuFT4_decoding, &QMenu::aboutToShow, this, &MainWindow::refreshFT4Preset);   // CE3TSK: same for FT4
  connect(ui->menuFT2_decoding, &QMenu::aboutToShow, this, &MainWindow::refreshFT2Preset);   // CE3TSK step 5: and for FT2
  connect(ui->menuMSK144_decoding, &QMenu::aboutToShow, this, &MainWindow::refreshMSK144Preset);   // CE3TSK 2026-12-18: and for MSK144
  QActionGroup* MSK144PresetGroup = new QActionGroup(this);
  for (auto a : {ui->actionMSK144PresetDefault, ui->actionMSK144PresetBestValue, ui->actionMSK144PresetRecommended,
                 ui->actionMSK144PresetHigh, ui->actionMSK144PresetHigher, ui->actionMSK144PresetMost}) a->setActionGroup(MSK144PresetGroup);
  connect(ui->menuQ65_decoding, &QMenu::aboutToShow, this, &MainWindow::refreshQ65Preset);   // CE3TSK 2026-12-27: and for Q65
  QActionGroup* Q65PresetGroup = new QActionGroup(this);
  for (auto a : {ui->actionQ65PresetDefault, ui->actionQ65PresetBestValue, ui->actionQ65PresetRecommended,
                 ui->actionQ65PresetHigh, ui->actionQ65PresetMost}) a->setActionGroup(Q65PresetGroup);
  QActionGroup* FT2PresetGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT2PresetFast, ui->actionFT2PresetDefault,
                 ui->actionFT2PresetRecommended, ui->actionFT2PresetMaxEffort}) a->setActionGroup(FT2PresetGroup);
  QActionGroup* FT2EnsembleGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT2EnsembleOff, ui->actionFT2EnsembleAuto, ui->actionFT2EnsembleBudget}) a->setActionGroup(FT2EnsembleGroup);
  QActionGroup* FT2BgEnsembleGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT2BgEnsembleOff, ui->actionFT2BgEnsemble3, ui->actionFT2BgEnsemble6,
                 ui->actionFT2BgEnsembleAuto}) a->setActionGroup(FT2BgEnsembleGroup);
  QActionGroup* FT4PresetGroup = new QActionGroup(this);
  for (auto a : {ui->actionFT4PresetFast, ui->actionFT4PresetDefault, ui->actionFT4PresetBestPower,
                 ui->actionFT4PresetRecommended, ui->actionFT4PresetMaxDecodes, ui->actionFT4PresetMaxEffort}) a->setActionGroup(FT4PresetGroup);
  // P13: the preset lamp under the Contest lamp follows every recipe control (the RX and TX
  // background submenus, the SWL button) and the thread count; the auto-connected slots of
  // those actions run first (setupUi connected them), so the members are current here
  {
    std::function<void(QMenu*)> hook = [this, &hook](QMenu* m) {
      for (auto a : m->actions()) { if (a->menu()) hook(a->menu()); else if (!a->isSeparator()) connect(a, &QAction::triggered, this, &MainWindow::refreshDecodePreset); }
    };
    hook(ui->menuFT8_RX); hook(ui->menuFT8_TX); hook(ui->menuFT8_threads);
    hook(ui->menuFT4_RX); hook(ui->menuFT4_TX);   // item 73: the lamp reads the FT4 preset in FT4 mode
    /* CE3TSK step 5: and FT2's, or the lamp never notices a control changing under it - the tier
       would still read "Preset R" after the operator moved an RX member off it, and would not come
       back when they moved it back. Every action in these two submenus feeds the same refresh. */
    hook(ui->menuFT2_RX); hook(ui->menuFT2_TX);
    connect(ui->swlButton, &QPushButton::clicked, this, &MainWindow::refreshDecodePreset);
  // CE3TSK: dragging the bar is the one thing that changes the share the panes keep
  /* CE3TSK: the drag is read AFTER Qt has applied it. Reading sizes() inside splitterMoved gives the
     positions from before the move, so the share was set back to the old one and the next layout
     snapped the bar home - the handle could not be dragged at all, which is how this was found. */
  connect(ui->splitter, &QSplitter::splitterMoved, this,
          [this] (int, int) { if (!m_splitApplying) QTimer::singleShot (0, this, [this] { rememberSplitRatio (); }); });
  }
  QActionGroup* FT8DecoderSensitivityGroup = new QActionGroup(this);
  ui->actionFT8SensMin->setActionGroup(FT8DecoderSensitivityGroup);
  ui->actionlowFT8thresholds->setActionGroup(FT8DecoderSensitivityGroup);
  ui->actionFT8subpass->setActionGroup(FT8DecoderSensitivityGroup);

  QActionGroup* FT4DepthGroup = new QActionGroup(this);
  ui->actionFT4fast->setActionGroup(FT4DepthGroup);
  ui->actionFT4medium->setActionGroup(FT4DepthGroup);
  ui->actionFT4deep->setActionGroup(FT4DepthGroup);

  QActionGroup* AutoseqGroup = new QActionGroup(this);
  ui->actionCallNone->setActionGroup(AutoseqGroup);
  ui->actionCallFirst->setActionGroup(AutoseqGroup);
  ui->actionCallMid->setActionGroup(AutoseqGroup);
  ui->actionCallEnd->setActionGroup(AutoseqGroup);

  QActionGroup* FT8threadsGroup = new QActionGroup(this);
  ui->actionMTAuto->setActionGroup(FT8threadsGroup);
  ui->actionMT1->setActionGroup(FT8threadsGroup);
  ui->actionMT2->setActionGroup(FT8threadsGroup);
  ui->actionMT3->setActionGroup(FT8threadsGroup);
  ui->actionMT4->setActionGroup(FT8threadsGroup);
  ui->actionMT5->setActionGroup(FT8threadsGroup);
  ui->actionMT6->setActionGroup(FT8threadsGroup);
  ui->actionMT7->setActionGroup(FT8threadsGroup);
  ui->actionMT8->setActionGroup(FT8threadsGroup);
  ui->actionMT9->setActionGroup(FT8threadsGroup);
  ui->actionMT10->setActionGroup(FT8threadsGroup);
  ui->actionMT11->setActionGroup(FT8threadsGroup);
  ui->actionMT12->setActionGroup(FT8threadsGroup);
  ui->actionMT13->setActionGroup(FT8threadsGroup);
  ui->actionMT14->setActionGroup(FT8threadsGroup);
  ui->actionMT15->setActionGroup(FT8threadsGroup);
  ui->actionMT16->setActionGroup(FT8threadsGroup);
  ui->actionMT17->setActionGroup(FT8threadsGroup);
  ui->actionMT18->setActionGroup(FT8threadsGroup);
  ui->actionMT19->setActionGroup(FT8threadsGroup);
  ui->actionMT20->setActionGroup(FT8threadsGroup);
  ui->actionMT21->setActionGroup(FT8threadsGroup);
  ui->actionMT22->setActionGroup(FT8threadsGroup);
  ui->actionMT23->setActionGroup(FT8threadsGroup);
  ui->actionMT24->setActionGroup(FT8threadsGroup);

  QActionGroup* AcceptUDPGroup = new QActionGroup(this);
  ui->actionAcceptUDPCQ->setActionGroup(AcceptUDPGroup);
  ui->actionAcceptUDPCQ73->setActionGroup(AcceptUDPGroup);
  ui->actionAcceptUDPAny->setActionGroup(AcceptUDPGroup);

  QButtonGroup* txMsgButtonGroup = new QButtonGroup {this};
  txMsgButtonGroup->addButton(ui->txrb1,1);
  txMsgButtonGroup->addButton(ui->txrb2,2);
  txMsgButtonGroup->addButton(ui->txrb3,3);
  txMsgButtonGroup->addButton(ui->txrb4,4);
  txMsgButtonGroup->addButton(ui->txrb5,5);
  txMsgButtonGroup->addButton(ui->txrb6,6);
  connect(txMsgButtonGroup,SIGNAL(buttonClicked(int)),SLOT(set_ntx(int)));
  connect(ui->decodedTextBrowser2,SIGNAL(selectCallsign(bool,bool)),this,SLOT(doubleClickOnCall(bool,bool)));
  connect(ui->decodedTextBrowser,SIGNAL(selectCallsign(bool,bool)),this,SLOT(doubleClickOnCall2(bool,bool)));
  connect(ui->decodedTextBrowser->horizontalScrollBar(),SIGNAL(sliderMoved(int)),SLOT(ScrollBarPosition(int)));

  // initialise decoded text font and hook up change signal
  setDecodedTextFont (m_config.decoded_text_font ());
  connect (&m_config, &Configuration::decoded_text_font_changed, [this] (QFont const& font) {
      setDecodedTextFont (font);
    });

//  setWindowTitle (program_title ());
  setWindowTitle (program_title ()); /* CE3TSK */

  createStatusBar();

  connect(&proc_jtdxjt9, &QProcess::readyReadStandardOutput,this, &MainWindow::readFromStdout);
#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect(&proc_jtdxjt9, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
          [this] (QProcess::ProcessError error) {
            subProcessError (&proc_jtdxjt9, error);
          });
#else
  connect(&proc_jtdxjt9, &QProcess::errorOccurred, [this] (QProcess::ProcessError error) {
                                                 subProcessError (&proc_jtdxjt9, error);
                                               });
#endif
  connect(&proc_jtdxjt9, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
          [this] (int exitCode, QProcess::ExitStatus status) {
            if (subProcessFailed (&proc_jtdxjt9, exitCode, status))
              {
                m_valid = false;          // ensures exit if still
                                          // constructing
                QTimer::singleShot (0, this, SLOT (close ()));
              }
          });

  connect(&p1, &QProcess::readyReadStandardOutput,this, &MainWindow::p1ReadFromStdout);
#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect(&p1, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
          [this] (QProcess::ProcessError error) {
            subProcessError (&p1, error);
          });
#else
  connect(&p1, &QProcess::errorOccurred, [this] (QProcess::ProcessError error) {
                                           subProcessError (&p1, error);
                                         });
#endif
  connect(&p1, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
          [this] (int exitCode, QProcess::ExitStatus status) {
            if (subProcessFailed (&p1, exitCode, status))
              {
                m_valid = false;          // ensures exit if still
                                          // constructing
                QTimer::singleShot (0, this, SLOT (close ()));
              }
          });

#if QT_VERSION < QT_VERSION_CHECK (5, 6, 0)
  connect(&p3, static_cast<void (QProcess::*) (QProcess::ProcessError)> (&QProcess::error),
          [this] (QProcess::ProcessError error) {
#else
  connect(&p3, &QProcess::errorOccurred, [this] (QProcess::ProcessError error) {
#endif
#if !defined(Q_OS_WIN)
                                           if (QProcess::FailedToStart != error)
#else
                                           if (QProcess::Crashed != error)
#endif
                                             {
                                               subProcessError (&p3, error);
                                             }
                                         });
  connect(&p3, &QProcess::started, [this] () {
                                     showStatusMessage (QString {"Started: %1 \"%2\""}.arg (p3.program ()).arg (p3.arguments ().join ("\" \"")));
                                   });
  connect(&p3, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished),
          [this] (int exitCode, QProcess::ExitStatus status) {
#if defined(Q_OS_WIN)
            // We forgo detecting user_hardware failures with exit
            // code 1 on Windows. This is because we use CMD.EXE to
            // run the executable. CMD.EXE returns exit code 1 when it
            // can't find the target executable.
            if (exitCode != 1)  // CMD.EXE couldn't find file to execute
#else
            // We forgo detecting user_hardware failures with exit
            // code 127 non-Windows. This is because we use /bin/sh to
            // run the executable. /bin/sh returns exit code 127 when it
            // can't find the target executable.
            if (exitCode != 127)  // /bin/sh couldn't find file to execute
#endif
              {
                subProcessFailed (&p3, exitCode, status);
              }
          });

  // hook up save WAV file exit handling
  connect (&m_saveWAVWatcher, &QFutureWatcher<QString>::finished, [this] {
      // extract the promise from the future
      auto const& result = m_saveWAVWatcher.future ().result ();
      if (!result.isEmpty ())   // error
        {
          JTDXMessageBox::critical_message (this, "", tr("Error Writing WAV File"), result);
        }
    });

  bindBandCombo ();   /* CE3TSK: also called on a contest transition, see below */
  /* CE3TSK: SuperFox receive - a right click on the Hound button switches SuperFox mode, as in
     WSJT-X. The action is greyed wherever Hound is unreachable (enableHoundAccess), and a
     disabled button gets no context menu event at all. */
  ui->HoundButton->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (ui->HoundButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) {
      if (ui->actionSuperFox_mode->isEnabled ()) ui->actionSuperFox_mode->toggle ();
    });
  /* CE3TSK 2026-10-21: Wait and Call (waitcall.h) - a right click on Enable Tx switches it, as DXpedition > Wait and
     Call (Ctrl+W) does */
  ui->enableTxButton->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (ui->enableTxButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) {
      ui->actionWait_and_Call->toggle ();
    });
  enableTxTip ();   // CE3TSK 2026-10-23: and its tooltip says so, with the colours the Wait features give it
  /* CE3TSK 2026-10-23 (TODO.md 3.-194, atutune.h): a right click on Tune starts the radio's own antenna tuner - taken as the
     button's own context menu request, as Enable Tx's and Sync's, not by mousePressEvent (), which only sees it while the
     button has the focus (WSJT-X's way). Its tooltip says so: a paragraph after the .ui's, which keeps its translations */
  ui->tuneButton->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (ui->tuneButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) {atuTune ();});
  {
    QString tip {ui->tuneButton->toolTip ()};
    int const e {tip.lastIndexOf ("</body>")};
    QString const p {"<p>" + tr ("Right click: the radio starts its own antenna tuner (ATU), if it has one - a rig controlled through Hamlib, flrig included. The radio keys itself for it; not while transmitting.").toHtmlEscaped () + "</p>"};
    if (e >= 0) tip.insert (e, p); else tip += p;
    ui->tuneButton->setToolTip (tip);
  }
  /* CE3TSK 2026-10-23: sync to one station (stationsync.h) - a right click on Sync ends a station sync, the next one sets
     the clock back to the system's, as before; taken as the button's own context menu request now, not by
     mousePressEvent (), which only saw it when the button had the focus. A left click checks it for the average Sync,
     refused while a station sync lasts; Ctrl + click is eventFilter ()'s */
  ui->syncButton->setContextMenuPolicy (Qt::CustomContextMenu);
  connect (ui->syncButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) { stationSyncRightClick (); });
  connect (ui->syncButton, &QPushButton::toggled, this, [this] (bool checked) { stationSyncAverageArmed (checked); });
  /* CE3TSK: the Fox verifier (SUPERFOX_PLAN.md milestone 2) on the application's one network
     manager. It is created whether or not the operator wants it used: verify () is simply not
     called while "Verify Fox online" is off. The outcome travels as an int so that mainwindow.h
     needs no more than a forward declaration. */
  m_foxVerifier = new FoxVerifier {network_manager, "JTDX_contest/" + QCoreApplication::applicationVersion (), this};
  /* CE3TSK 2026-09-22: Check for updates (UpdateChecker.hpp). The menu's check says every outcome; the background
     check - 15 s after the start, then every 12 hours, off with ini UpdateCheck=false - says nothing at all and
     only shows the update icon when a newer version is published. */
  m_updateChecker = new UpdateChecker {network_manager, "JTDX_contest/" + QCoreApplication::applicationVersion (), this};
  connect (m_updateChecker, &UpdateChecker::newer, this, [this] (UpdateChecker::Latest const& latest, bool silent) {
      m_updateButton->show ();
      if (!m_updatePulse.isActive ()) {m_updatePulseClock.start (); m_updatePulse.start ();}
      if (!silent) showUpdateNewer (latest.version, latest.changelog, latest.url);
    });
  connect (m_updateChecker, &UpdateChecker::current, this, [this] (UpdateChecker::Latest const& latest, bool silent) {
      m_updatePulse.stop (); m_updateButton->hide ();
      if (!silent)
        JTDXMessageBox::information_message (this, tr ("Check for updates"),
                                             tr ("You are running the latest version of JTDX_contest (%1).").arg (version (true)),
                                             latest.version != version (true) ? tr ("Published: %1").arg (latest.version) : QString {});
    });
  connect (m_updateChecker, &UpdateChecker::failed, this, [this] (UpdateChecker::Trouble trouble, QString const& detail, bool silent) {
      if (silent) return;   // the background check never complains
      QString why;
      switch (trouble)
        {
        case UpdateChecker::Trouble::Network: why = tr ("no connection to the server"); break;
        case UpdateChecker::Trouble::NoSsl: why = tr ("no SSL/TLS support on this system"); break;
        case UpdateChecker::Trouble::Timeout: why = tr ("the server did not answer in time"); break;
        case UpdateChecker::Trouble::TooLarge: why = tr ("the answer was larger than expected"); break;
        case UpdateChecker::Trouble::HttpStatus: why = tr ("the server answered with HTTP status %1").arg (detail); break;
        case UpdateChecker::Trouble::Unreadable: why = tr ("the version information on the server could not be read"); break;
        }
      JTDXMessageBox::warning_message (this, tr ("Check for updates"), tr ("Could not check for updates: %1.").arg (why),
                                       UpdateChecker::url (),
                                       (trouble == UpdateChecker::Trouble::HttpStatus || trouble == UpdateChecker::Trouble::Unreadable) ? QString {} : detail);
    });
  m_updateTimer.setInterval (12 * 3600 * 1000);
  connect (&m_updateTimer, &QTimer::timeout, this, [this] { if (m_updateCheckAuto) m_updateChecker->check (true); });
  m_updateTimer.start ();
  QTimer::singleShot (15000, this, [this] { if (m_updateCheckAuto) m_updateChecker->check (true); });
  connect (m_foxVerifier, &FoxVerifier::result, this,
           [this] (QString const& call, QDateTime const& slotUtc, int hz, FoxVerifier::Outcome outcome, FoxVerifier::Trouble trouble, QString const& detail, QString const& server) {
             foxVerification (call, slotUtc, hz, static_cast<int> (outcome), static_cast<int> (trouble), detail, server);
           });
  connect (ui->bandComboBox->lineEdit (), &QLineEdit::textEdited, [this] (QString const&) {m_bandEdited = true; if(m_config.write_decoded_debug()) writeToALLTXT("bandComboBox line edited to " + ui->bandComboBox->lineEdit()->text());});

  // hook up configuration signals
  connect (&m_config, &Configuration::transceiver_update, this, &MainWindow::handle_transceiver_update);
  connect (&m_config, &Configuration::transceiver_TCIframesWritten, this, &MainWindow::dataSink);
  connect (&m_config, &Configuration::transceiver_TCImodActive, this, &MainWindow::tci_mod_active);
  connect (&m_config, &Configuration::transceiver_failure, this, &MainWindow::handle_transceiver_failure);
  connect (&m_config, &Configuration::udp_server_changed, m_messageClient, &MessageClient::set_server);
  connect (&m_config, &Configuration::udp_server_port_changed, m_messageClient, &MessageClient::set_server_port);
  connect (&m_config, &Configuration::data_files_updated, this, &MainWindow::dataFilesUpdated);   // CE3TSK
  // CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3): QRZ.com's answer for a call - kept for its QSO's log, the run long
  connect (&m_config, &Configuration::clublog_users_updated, this, &MainWindow::readClublogUsers);   // (3.-283, stage 4)
  connect (&m_config, &Configuration::eqsl_members_updated, this, &MainWindow::eqslMembersUpdated);   // (3.-293)
  connect (&m_config, &Configuration::qrz_grid, this, [this] (QString const& call, QString const& grid) {
      m_qrzGrids.insert (call.trimmed ().toUpper (), grid);
      if (m_config.write_decoded_debug ()) writeToALLTXT ("QRZ.com XML: " + call + (grid.isEmpty () ? QString {" - no grid to take"} : " - " + grid));
    });
  /* CE3TSK 2026-11-21 (TODO.md 3.-280): new confirmations downloaded - read at once when no period is to be protected, else at
     the period's end, as a changed log is */
  connect (&m_config, &Configuration::confirmations_updated, this, [this] {
      m_confirmedInitNeeded = true;
      if (!m_monitoring && !m_transmitting) initLogIfNeeded ();
    });
  /* CE3TSK 2026-11-23 (TODO.md 3.-282, U3): a QSO Club Log or QRZ.com could not take, or a refusal, in the status bar - never a
     message box during operation. (review 1) For 10 s, as every other note here: a message hides the status bar's own
     items (Tx status, mode, the period's bar, the QSO count, the contest score) while it stands, and one without an end
     hid them for as long as a site was not taking QSOs. Configuration sends it again with each QSO logged meanwhile;
     the whole story is on the site's line in Settings > Logbooks (3.-297) */
  connect (&m_config, &Configuration::upload_note, this, [this] (QString const&, QString const& text) {
      if (!text.isEmpty ()) statusBar ()->showMessage (text, 10000);
    });
  /* CE3TSK 2026-11-24 (TODO.md 3.-284, the operator: "keep eQSL's answer and show it like the others"): eQSL's answer for
     each QSO to Settings > Logbooks' eQSL line (3.-297), which words it and sends the note above when there is one */
  connect (Eqsl, &EQSL::answered, this, [this] (QString const& call, eqsl::Answer const& answer) {m_config.eqsl_answered (call, answer, Eqsl->waiting (), Eqsl->next_try ());});
  /* CE3TSK 2026-11-24 (TODO.md 3.-294, the operator: "yes, give eQSL the same queue and retries"): eQSL's queue - its file in
     the data directory, the login and the box read from the Settings at each request; what waits goes 75 s after the start
     (as Club Log's and QRZ.com's) and at OK; a QSO kept told in the status bar */
  Eqsl->configure (m_dataDir.absoluteFilePath (eqsl::queue_file),
                   [this] {return eqsl::Login {m_config.eqsl_username (), m_config.eqsl_passwd (), m_config.eqsl_nickname ()};},
                   [this] {return m_config.send_to_eqsl ();});
  connect (Eqsl, &EQSL::kept, this, [this] (bool refused, QString const& call, int waiting) {m_config.eqsl_kept (refused, call, waiting);});
  QTimer::singleShot (75 * 1000, this, [this] {Eqsl->send_now ();});
  // (3.-295, the review 6, 7) the Settings' line follows the queue: what an earlier run left counted now, after each answer
  m_config.eqsl_waiting (Eqsl->waiting (), Eqsl->unsaved ());
  connect (Eqsl, &EQSL::answered, this, [this] {m_config.eqsl_waiting (Eqsl->waiting (), Eqsl->unsaved ());});
  connect (Eqsl, &EQSL::kept, this, [this] {m_config.eqsl_waiting (Eqsl->waiting (), Eqsl->unsaved ());});


  // set up message text validators
  ui->tx1->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->tx2->setValidator (new QRegularExpressionValidator {messagespec_alphabet, this});
  ui->tx3->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->tx4->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->tx5->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->tx6->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->freeTextMsg->setValidator (new QRegularExpressionValidator {message_alphabet, this});
  ui->wantedCall->setValidator (new QRegularExpressionValidator {wcall_alphabet, this});
  ui->wantedCountry->setValidator (new QRegularExpressionValidator {wcountry_alphabet, this});
  ui->wantedPrefix->setValidator (new QRegularExpressionValidator {wcall_alphabet, this});
  ui->wantedGrid->setValidator (new QRegularExpressionValidator {wgrid_alphabet, this});
  ui->dxCallEntry->setValidator (new QRegularExpressionValidator {dxCall_alphabet, this});
  ui->dxGridEntry->setValidator (new QRegularExpressionValidator {dxGrid_alphabet, this});
  ui->directionLineEdit->setValidator (new QRegularExpressionValidator {cqdir_alphabet, this});
  ui->direction1LineEdit->setValidator (new QRegularExpressionValidator {cqdir_alphabet, this});
  /* CE3TSK 2026-10-12: a word typed there is taken when the typing stops (cqdirection.h) */
  m_cqWordTimer.setSingleShot (true);
  m_cqWordTimer.setInterval (cq_direction::typingPauseMs);
  connect (&m_cqWordTimer, &QTimer::timeout, this, [this] {takeCqWord (true);});

  // Free text macros model to widget hook up.
  ui->tx5->setModel (m_config.macros ());
  connect (ui->tx5->lineEdit ()
           , &QLineEdit::editingFinished
           , [this] () {on_tx5_currentTextChanged (ui->tx5->lineEdit ()->text ());});
  ui->freeTextMsg->setModel (m_config.macros ());
  connect (ui->freeTextMsg->lineEdit ()
           , &QLineEdit::editingFinished
           , [this] () {on_freeTextMsg_currentTextChanged (ui->freeTextMsg->lineEdit ()->text ());});

  connect(&m_guiTimer, &QTimer::timeout, this, &MainWindow::guiUpdate);
  m_guiTimer.start(100);   //### Don't change the 100 ms! ###

  ptt0Timer.setSingleShot(true); connect(&ptt0Timer, &QTimer::timeout, this, &MainWindow::stopTx2);
  ptt1Timer.setSingleShot(true); connect(&ptt1Timer, &QTimer::timeout, this, &MainWindow::startTx2);
  logQSOTimer.setSingleShot(true); connect(&logQSOTimer, &QTimer::timeout, this, &MainWindow::on_logQSOButton_clicked);
  tuneButtonTimer.setSingleShot(true); connect(&tuneButtonTimer, &QTimer::timeout, this, &MainWindow::haltTxTuneTimer);
  cqButtonTimer.setSingleShot(true); connect(&cqButtonTimer, &QTimer::timeout, this, &MainWindow::on_pbCallCQ_clicked);
  enableTxButtonTimer.setSingleShot(true); connect(&enableTxButtonTimer, &QTimer::timeout, this, &MainWindow::enableTxButton_off);
  tx73ButtonTimer.setSingleShot(true); connect(&tx73ButtonTimer, &QTimer::timeout, this, &MainWindow::on_pbSend73_clicked);
  logClearDXTimer.setSingleShot(true); connect(&logClearDXTimer, &QTimer::timeout, this, &MainWindow::logClearDX);
  dxbcallTxHaltedClearTimer.setSingleShot(true); connect(&dxbcallTxHaltedClearTimer, &QTimer::timeout, this, &MainWindow::dxbcallTxHaltedClear);
  tuneATU_Timer.setSingleShot(true); connect(&tuneATU_Timer, &QTimer::timeout, this, &MainWindow::stopTuneATU);
  killFileTimer.setSingleShot(true); connect(&killFileTimer, &QTimer::timeout, this, &MainWindow::killFile);
  uploadTimer.setSingleShot(true); connect(&uploadTimer, SIGNAL(timeout()), this, SLOT(uploadSpots()));
  TxAgainTimer.setSingleShot(true); connect(&TxAgainTimer, SIGNAL(timeout()), this, SLOT(TxAgain()));
  /* CE3TSK 2026-10-21: Wait and Reply (waitreply.h) - its eight periods, and the hold of the operator's own Halt Tx and
     Stop: their buttons' clicks only, since haltTx () and the program's other stops come through on_stopTxButton_clicked ()
     too and leave it armed (Alt+H, Esc and a UDP client's halt call waitReplyHold () where they are handled) */
  m_waitReplyTimer.setSingleShot (true);
  connect (&m_waitReplyTimer, &QTimer::timeout, this, &MainWindow::waitReplyTimeout);
  connect (ui->stopTxButton, &QAbstractButton::clicked, this, &MainWindow::waitReplyHold);
  connect (ui->stopButton, &QAbstractButton::clicked, this, &MainWindow::waitReplyHold);
  /* CE3TSK 2026-10-21 (TODO.md 3.-180, the review 3.-179 2 B): Wait and Call listening for his answer to the sixth call,
     to the end of the period after the next one (wait_call::listen_ms ()); and the replay test hook said at once */
  m_waitCallTimer.setSingleShot (true);
  connect (&m_waitCallTimer, &QTimer::timeout, this, [this] {
      waitCallDo (wait_call::step (m_waitCall, wait_call::Event {wait_call::Kind::Listened}));
    });
  replayAsLive ();
  StopTuneTimer.setSingleShot(true); connect(&StopTuneTimer, SIGNAL(timeout()), this, SLOT(stop_tuning()));
  RxQSYTimer.setSingleShot(true); connect(&RxQSYTimer, SIGNAL(timeout()), this, SLOT(RxQSY()));
  minuteTimer.setSingleShot(true); connect (&minuteTimer, &QTimer::timeout, this, &MainWindow::on_the_minute);

  connect(m_wideGraph.data (), SIGNAL(setFreq3(int,int)), this, SLOT(setFreq4(int,int)));
  connect(m_wideGraph.data (), SIGNAL(setRxFreq3(int)), this, SLOT(setRxFreq4(int)));
  connect(m_wideGraph.data (), SIGNAL(filter_on3()), this, SLOT(filter_on()));
  connect(m_wideGraph.data (), SIGNAL(toggle_filter3()), this, SLOT(toggle_filter()));
  connect(m_wideGraph.data (), SIGNAL(esc_key()), this, SLOT(escapeHalt()));

  fsWatcher = new QFileSystemWatcher(this);
  fsWatcher->addPath(m_dataDir.absoluteFilePath ("wsjtx_log.adi"));
  connect(fsWatcher, SIGNAL(fileChanged(QString)), this, SLOT(logChanged()));
  
  m_rrr=false;
  m_killAll=false;
  m_sentFirst73=false;
  m_skipTx1=false;
  m_QSOText.clear();
  decodeBusy(false);
  m_callingFrequency=0;
  QString t1[28]={"1 uW","2 uW","5 uW","10 uW","20 uW","50 uW","100 uW","200 uW","500 uW",
                  "1 mW","2 mW","5 mW","10 mW","20 mW","50 mW","100 mW","200 mW","500 mW",
                  "1 W","2 W","5 W","10 W","20 W","50 W","100 W","200 W","500 W","1 kW"};

  for(int i=0; i<28; i++)  {                      //Initialize dBm values
    float dbm=(10.0*i)/3.0 - 30.0;
    int ndbm=0;
    if(dbm<0) ndbm=int(dbm-0.5);
    if(dbm>=0) ndbm=int(dbm+0.5);
    QString t;
    t = QString::asprintf("%d dBm  ",ndbm);
    t+=t1[i];
    ui->TxPowerComboBox->addItem(t);
  }


  ui->labAz->setStyleSheet("border: 0px;");
  ui->labDist->setStyleSheet("border: 0px;");

  m_useDarkStyle = m_config.useDarkStyle(); setDecodeMenuColours();
  ui->actionUse_dark_style->setChecked (m_useDarkStyle);   // CE3TSK
  readSettings();		         //Restore user's setup params
  restoreTxLevel ();   // CE3TSK 2026-12-01 (TODO.md 3.-329): the stored Tx level, whatever band and mode the program starts on
  if (ui->actionRemove_after_30days->isChecked ()) removeOldSavedFiles ();   // CE3TSK 2026-10-23: at each start, as WSJT-X
  backUpLogs (true);   // CE3TSK 2026-12-13: the logs as the last run left them, before this one writes to them
  refreshDecodePreset();   // P13: the preset lamp from the restored controls

  QString t;
  if (m_mode.startsWith("FT") || m_mode=="Q65") t = "UTC     dB   DT "+tr("Freq   Message");   // CE3TSK 2026-12-01
  else t = "UTC   dB   DT "+tr("Freq   Message");
  ui->decodedTextLabel->setTextFormat(Qt::PlainText); ui->decodedTextLabel->setText(t);
  ui->decodedTextLabel2->setText(t);

  /* CE3TSK: these six used to be pinned to 80 px wide here, which is narrower than the
     lamps above them and, in a language whose word does not fit, narrower than the
     button's own text - "Одиноч. QSO" burst out of its cap and stood proud of the
     column while its neighbours stayed short. The .ui now caps only the height, so all
     six take the column's width, as the lamps do. The width is still bounded: the
     column is only ever as wide as its widest item asks to be. */
  dynamicButtonsInit();

  /* CE3TSK 2026-09-25: is the decoder beside us ours, and of this build? Before the audio thread
     starts, because the answer can be no: check_decoder_identity throws, and unwinding past a
     RUNNING QThread makes Qt's ~QThread call qFatal ("Destroyed while thread is still running"),
     which aborts the process - no handler in main, no message, a core file and a leaked shared
     memory segment. Here the throw unwinds cleanly into main.cpp's catch (review 2026-09-25). */
  check_decoder_identity (QDir::toNativeSeparators (m_appDir) + QDir::separator () + "jtdxjt9");

  m_audioThread->start (m_audioThreadPriority);

#ifdef WIN32
  if (!m_multiple)
    {
      while(true)
        {
          int iret=killbyname("jtdxjt9.exe");
          if(iret == 603) break;
            JTDXMessageBox::warning_message (this, "", tr ("Error Killing jtdxjt9.exe Process")
                                         , tr ("KillByName return code: %1")
                                         .arg (iret));
        }
    }
#endif

//  auto_tx_label->setText (m_autoTx ? "AutoTx Armed" : "AutoTx Disarmed");

  {
    //delete any .quit file that might have been left lying around
    //since its presence will cause jtdxjt9 to exit a soon as we start it
    //and decodes will hang
    QFile quitFile {m_config.temp_dir ().absoluteFilePath (".quit")};
    while (quitFile.exists ())
      {
        if (!quitFile.remove ())
          {
            JTDXMessageBox::query_message (this, "", tr ("Error removing \"%1\"").arg (quitFile.fileName ())
                                       , tr ("Click OK to retry"));
          }
      }
  }

  //Create .lock so jtdxjt9 will wait
  QFile {m_config.temp_dir ().absoluteFilePath (".lock")}.open(QIODevice::ReadWrite);

  QStringList jt9_args {
    "-s", QApplication::applicationName () // shared memory key,
                                           // includes rig
#ifdef NDEBUG
      , "-w", "1"               //FFTW patience - release
#else
      , "-w", "1"               //FFTW patience - debug builds for speed
#endif
      // The number  of threads for  FFTW specified here is  chosen as
      // three because  that gives  the best  throughput of  the large
      // FFTs used  in jt9.  The count  is the minimum of  (the number
      // available CPU threads less one) and 12 (was three).  This ensures that
      // there is always at least one free CPU thread to run the other
      // mode decoder in parallel.
      , "-m", QString::number (qMin (qMax (QThread::idealThreadCount () - 1, 1), 24)) //FFTW threads
//      , "-m", QString::number (qMin (qMax (QThread::idealThreadCount (), 1), 24)) //FFTW threads
      , "-e", QDir::toNativeSeparators (m_appDir)
      , "-a", QDir::toNativeSeparators (m_dataDir.absolutePath ())
      , "-t", QDir::toNativeSeparators (m_config.temp_dir ().absolutePath ())
      , "-r", QDir::toNativeSeparators (m_config.data_dir ().absolutePath ())
      };
  QProcessEnvironment new_env {m_env};
  /* CE3TSK: 24M, not the 10M this carried while only FT8 threaded. The FT4 slice loop gives every
     thread its own copy of the period's work space - the downsampler's FFT buffer and subtractft4's
     /heap8/ scratch above all - and measured on the 240-period hour the threaded FT4 decoder
     segfaults at 8M and only just survives at 10M. Sitting on the edge of a hard crash is no place
     to be, and the stacks are reserved rather than committed, so the margin costs nothing real.
     To be plain about what 24M rests on: the measurements are the two above, 8M fatal and 10M
     surviving on this machine at twelve threads. 24M is not a third measurement - it is a margin
     over the observed edge, chosen because more threads than twelve, or an FT4 preset adding
     per-thread work space, move that edge and the cost of being wrong is a mid-period crash.
     params_layout.sh pins TLS separately, under 5 MB, which is a different budget: TLS shares the
     thread's mapping with the stack but does not size it. */
  new_env.insert  ("OMP_STACKSIZE", "24M");
  /* CE3TSK 2026-10-12: the decoder says which decodes its prefix-to-grid table deleted - a <DecodeDeleted>
     line each, read in readFromStdout and kept in <month>_DELETED.TXT (deletedlog.h). An environment
     variable and not an argument or a field of the shared block: a decoder that does not know it ignores
     it, and one that is started by a program that does not set it stays silent, so a jtdx and a jtdxjt9 of
     either side of this change still run together. */
  new_env.insert  (deleted_log::environmentVariable (), "1");
  proc_jtdxjt9.setProcessEnvironment (new_env);
  proc_jtdxjt9.start(QDir::toNativeSeparators (m_appDir) + QDir::separator () + "jtdxjt9",
                     jt9_args, QIODevice::ReadWrite | QIODevice::Unbuffered);

  QString fname {QDir::toNativeSeparators(m_dataDir.absoluteFilePath ("wsjtx_wisdom.dat"))};
  QByteArray cfname=fname.toLocal8Bit();
  fftwf_import_wisdom_from_filename(cfname);

//  QThread::currentThread()->setPriority(QThread::HighPriority);

  connect (&m_wav_future_watcher, &QFutureWatcher<void>::finished, this, &MainWindow::diskDat);

#if JTDX_DEBUG_TO_FILE
  FILE * pFile = fopen (QDir(QStandardPaths::writableLocation (QStandardPaths::DataLocation)).absoluteFilePath ("jtdx_debug.txt").toStdString().c_str(),"a");  
  fprintf (pFile,"%s(%0.1f) JTDX v%s start, performance %d threads\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),
      (version() + (m_tci ? " tci " : " ") + revision()).toStdString().c_str(),QThread::idealThreadCount ());
  fclose (pFile);
#endif
//  printf ("is_tci: %d downsampleFactor %d\n",m_tci,m_downSampleFactor);
  if (m_tci) {
    Q_EMIT m_config.transceiver_period(double(NTMAX));
  } else {
    if (!m_config.audio_input_device ().isNull ()) {
      Q_EMIT startAudioInputStream (m_config.audio_input_device (), m_rx_audio_buffer_frames, m_detector, m_downSampleFactor, m_config.audio_input_channel ());
    }
    if (!m_config.audio_output_device ().isNull ()) {
      Q_EMIT initializeAudioOutputStream (m_config.audio_output_device (), AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2, m_tx_audio_buffer_frames);
    }
  }
//  if (m_tci) Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_XIT); 
//  else Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_XIT);

  enable_DXCC_entity ();  // sets text window proportions and (re)inits the logbook
  if(m_config.monitor_off_at_startup()) m_monitoroff=true;

  // this must be done before initializing the mode as some modes need
  // to turn off split on the rig e.g. WSPR
  m_config.transceiver_online ();

  ui->TxMinuteButton->setChecked(m_txFirst);
  setMinButton();
  morse_(const_cast<char *> (m_config.my_callsign ().toLatin1().constData()),
         const_cast<int *> (icw), &m_ncw, m_config.my_callsign ().length());
  on_actionWide_Waterfall_triggered();
  /* CE3TSK 2026-11-16 (TODO.md 3.-260): the Reception map comes back when it was open at the last exit */
  if (ReceptionMap::wasOpen (m_settings)) on_actionReception_map_triggered ();
  { /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): the JPL ephemeris the Moon of the Q65 Pileup callers is read from, installed beside
       the program's other data (CMakeLists.txt) - as WSJT-X tells its reader at its start, the name ended by a nought */
    QByteArray path {QDir::toNativeSeparators (m_config.data_dir ().absoluteFilePath ("JPLEPH")).toLocal8Bit ()};
    path.append ('\0');
    path = path.leftJustified (256, ' ', true);
    jpl_setup_ (path.data (), 256);
  }
  m_wideGraph->setTol(500);
  syncTxLock ();   // CE3TSK: the wide graph's copy of the lock, out of effect under a SuperFox
  m_wideGraph->setMode(m_mode);
  m_wideGraph->setTopJT65(m_config.ntopfreq65());
  m_wideGraph->setModeTx(m_modeTx);
  
  minuteTimer.start (ms_minute_error (m_jtdxtime) + 60 * 1000);
  
  runModeSlot (m_mode);   // CE3TSK 2026-09-26: modeTable (); readSettings accepts no other name

  if(m_mode!="FT8") { ui->actionEnable_hound_mode->setChecked(false); ui->actionEnable_hound_mode->setEnabled(false); }

  if (m_tci) Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_XIT);
  else Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_XIT);
  ui->actionCallPriorityAndSearchCQ->setEnabled((m_callMode==2 || m_callMode==3) && !m_contest.humanChoosesPartner);   // CE3TSK 2026-11-03: applyContestLock ()
  m_callPrioCQ=ui->actionCallPriorityAndSearchCQ->isChecked() && (m_callMode==2 || m_callMode==3);
  m_maxDistance=ui->actionMaxDistance->isChecked();
  m_answerWorkedB4=ui->actionAnswerWorkedB4->isChecked();
  m_callWorkedB4=ui->actionCallWorkedB4->isChecked();
  m_callHigherNewCall=ui->actionCallHigherNewCall->isChecked();
  m_singleshot=ui->actionSingleShot->isChecked();
  m_autofilter=ui->actionAutoFilter->isChecked();
  if(ui->actionEnable_hound_mode->isChecked()) on_actionEnable_hound_mode_toggled(true);
  m_wideGraph->setFilter(m_filter);
  ui->actionUse_TX_frequency_jumps->setEnabled(false);
  m_showHarmonics=ui->actionShow_messages_decoded_from_harmonics->isChecked();
  m_showMyCallMsgRxWindow=ui->actionMyCallRXFwindow->isChecked();
  m_showWantedCallRxWindow=ui->actionWantedCallRXFwindow->isChecked();
  m_FT8EarlyStart=ui->actionFT8EarlyStart->isChecked();
  m_bypassRxfFilters=ui->actionBypass_text_filters_on_RX_frequency->isChecked();
  m_bypassAllFilters=ui->actionBypass_all_text_filters->isChecked();
  m_windowPopup=ui->actionEnable_main_window_popup->isChecked();
  m_autoErase=ui->actionAutoErase->isChecked();
  m_autoEraseBC=ui->actionEraseWindowsAtBandChange->isChecked();

  m_rprtPriority=ui->actionReport_message_priority->isChecked();
  if(m_rprtPriority && m_maxDistance) { ui->actionMaxDistance->setChecked(false); m_maxDistance=false; }

  ui->sbTxPercent->setValue(m_pctx);
  ui->TxPowerComboBox->setCurrentIndex(int(0.3*(m_dBm + 30.0)+0.2));
  ui->cbUploadWSPR_Spots->setChecked(m_uploadSpots);
  
//  ui->pbTxLock->setChecked(m_lockTxFreq);
//  on_pbTxLock_clicked(m_lockTxFreq);

  if(m_mode.left(4)=="WSPR" and m_pctx>0)  {
    QPalette palette {ui->sbTxPercent->palette ()};
    palette.setColor(QPalette::Base,Qt::yellow);
    ui->sbTxPercent->setPalette(palette);
  }

  setStopHSym();
  
  progressBar->setMaximum(int(m_TRperiod));
  if (m_tci) Q_EMIT m_config.transceiver_period(m_TRperiod);
  else { m_modulator->setPeriod(m_TRperiod); m_detector->setPeriod(m_TRperiod); }// TODO - not thread safe
  connect( wsprNet, SIGNAL(uploadStatus(QString)), this, SLOT(uploadResponse(QString)));

//  setting up CQ message on init
  m_myCallCompound=(!m_config.my_callsign().isEmpty() && m_config.my_callsign().contains("/")); // && !m_config.my_callsign().endsWith("/P") && !m_config.my_callsign().endsWith("/R"));
  genStdMsgs(m_rpt);
  ui->txrb6->setChecked(true); ui->genMsg->setText(ui->tx6->text());
  if (0 == messageTab ()) { m_ntx=6; }
  else if (1 == messageTab ()) { m_ntx=7; }
  m_nlasttx = 6; m_QSOProgress = CALLING;
  ui->rbGenMsg->setChecked(true);
//
  if (!m_mode.startsWith ("WSPR")) countQSOs ();
  if(!ui->cbMenus->isChecked()) { ui->cbMenus->setChecked(true); ui->cbMenus->setChecked(false); }
  if(!ui->cbShowWanted->isChecked()) { ui->cbShowWanted->setChecked(true); ui->cbShowWanted->setChecked(false); }
  m_oldmode=m_mode;
  mode_label->setText(m_mode);
  m_lastloggedtime=m_jtdxtime->currentDateTimeUtc2().addSecs(-7*int(m_TRperiod));
  QFile f0 {m_dataDir.absoluteFilePath ("CALL3.TXT")};
  /* CE3TSK 2026-10-23 (TODO.md 3.-200, call3file.h): a copy that is the bundled list of 2016-2017 byte for byte - nothing
     added with Add, nothing downloaded - gives way to the bundled one; any other copy is left as it is */
  if (f0.open (QIODevice::ReadOnly))
    {
      bool const old {call3_file::is_old_bundled (f0.readAll ())};
      f0.close ();
      if (old) f0.remove ();
    }
  if(!f0.exists()) { 
  QFile f1 {m_config.data_dir ().absoluteFilePath ("CALL3.TXT")};
  f1.copy(m_dataDir.absoluteFilePath ("CALL3.TXT"));
  }
  m_lastDisplayFreq=m_lastMonitoredFrequency;
  m_bMyCallStd=stdCall(m_config.my_callsign ());
  if(!m_config.my_callsign().isEmpty()) toggle_skipTx1();
  ui->spotMsgLabel->setVisible(false); ui->spotEditLabel->setVisible(false);  ui->spotLineEdit->setVisible(false); ui->propEditLabel->setVisible(false); ui->propLineEdit->setVisible(false);
  ui->genStdMsgsPushButton->click ();
  ui->spotMsgLabel->setTextFormat(Qt::PlainText);
  m_mslastTX = m_jtdxtime->currentMSecsSinceEpoch2();
  m_multInst=QApplication::applicationName ().length()>4;
  foxgen_();

// make sure TX hash tables are filled in at first message transmission
  char message[38]="CQ QQ1QQQ KO85                       ";char msgsent[38]; char ft8msgbits[77];
  int i3=0; int n3=0; int ntxhash=1;
  genft8_(message,&i3,&n3,&ntxhash,msgsent,const_cast<char *> (ft8msgbits),const_cast<int *> (itone),37,37);

  m_bHisCallStd=stdCall(m_hisCall); styleChanged();
  m_config.fit_widget_size_limits ();   // CE3TSK: the pass the font setting ran before these widgets existed
  // this must be the last statement of constructor
  if (!m_valid) throw std::runtime_error {"Fatal initialization exception"};
}

//--------------------------------------------------- MainWindow destructor
MainWindow::~MainWindow()
{
  // CE3TSK 2026-11-17: the MSK144 decoder's thread first - it uses the FFT plans that are freed below
  // (the review 3.-270 P12) the windows still waiting for it are passed over, each at once: the thread's quit is
  // queued behind them, and a recording just opened kept it past the five seconds it is given
  mskNewRun ();
  m_mskThread.reset ();
  // CE3TSK 2026-12-07 (JTTY step 1a): and JTTY's receiver, for the same reason - a recording being walked stops at its next block
  if (m_jttyReceiver) { m_jttyReceiver->setFileRun (++m_jttyFileRun); m_jttyReceiver->stop (); }   // and what waits is not worked through
  m_jttyThread.reset ();
  QString fname {QDir::toNativeSeparators(m_dataDir.absoluteFilePath ("wsjtx_wisdom.dat"))};
  QByteArray cfname=fname.toLocal8Bit();
  fftwf_export_wisdom_to_filename(cfname);
  {
    int nfft {-1};
    int ndim {1};
    int isign {1};
    int iform {1};
    // free FFT plan resources
    four2a_ (nullptr, &nfft, &ndim, &isign, &iform);
  }
  fftwf_forget_wisdom ();
  fftwf_cleanup ();
  // CE3TSK 2026-09-26: bounded, through m_audioThread's deleter (thread_shutdown.hpp), and here
  // rather than with the members so that audio still stops before the rest is torn down.
  // SoundInput::start can sit in CoreAudio waiting on the audio server - a microphone permission
  // prompt did it - and the unbounded wait here kept the program from quitting. The audio
  // objects are deleted when the thread finishes, so a thread left running keeps them.
  m_audioThread.reset ();
  remove_child_from_event_filter (this);
}

//-------------------------------------------------------- writeSettings()
void MainWindow::writeSettings()
{
  parkDecodePreset (false);   // CE3TSK 2026-09-22: S-Hound's parked recipe, not its Default, is what the ini keeps (runs at close only)
  m_settings->beginGroup("MainWindow");
  bool const altShown {altLayoutShown ()};   // CE3TSK 2026-10-20: each layout its own window, see saveLayoutWindow ()
  m_settings->setValue(altShown ? "JTDX_contest/AltGeometry" : "geometry",saveGeometry ());
  m_settings->setValue(altShown ? "JTDX_contest/AltGeometryMinHint" : "geometryMinHint",minimumSizeHint ());   // CE3TSK: see restoreMainGeometry ()
  m_settings->setValue("state",saveState ());
  m_settings->setValue(altShown ? "JTDX_contest/AltSplitter" : "vertSplitter",ui->splitter->saveState());
  m_settings->setValue("MRUdir",m_path);
  m_settings->setValue("ConvertMRUdir",m_convertPath);   /* CE3TSK */
  m_settings->setValue("ConvertOutMRUdir",m_convertOutPath);   /* CE3TSK */
  m_settings->setValue("TxFirst",m_txFirstParkedValid ? m_txFirstParked : m_txFirst);   // CE3TSK: S-Hound forces the period, the operator's own choice is what is kept
  m_settings->setValue("RRR/RR73",m_rrr);
  m_settings->setValue("CQdirection",cq_direction::toKeep (m_cqdir, ui->directionLineEdit->text (), m_cqWordTimer.isActive ()));   /* CE3TSK 2026-10-14: a word still waiting too */
  m_settings->setValue("DXcall",ui->dxCallEntry->text());
  m_settings->setValue("DXgrid",ui->dxGridEntry->text());
  m_settings->setValue("WantedCallCommaList",ui->wantedCall->text());
  m_settings->setValue("WantedCountryCommaList",ui->wantedCountry->text());
  m_settings->setValue("WantedPrefixCommaList",ui->wantedPrefix->text());
  m_settings->setValue("WantedGridCommaList",ui->wantedGrid->text());
  m_settings->setValue("FreeText",ui->freeTextMsg->currentText ());
  m_settings->setValue("ShowMenus",ui->cbMenus->isChecked());
  m_settings->setValue("ShowWanted",ui->cbShowWanted->isChecked());
  m_settings->endGroup();

  m_settings->beginGroup("Common");
  m_settings->setValue("FT8threads",m_ft8threads);
  m_settings->setValue("AcceptUDPReplyMessages",m_acceptUDP);
  m_settings->setValue("Mode",m_mode);
  m_settings->setValue("ModeTx",m_modeTx);
  m_settings->setValue("SaveWav",m_saveWav);
  m_settings->setValue ("RemoveAudioFiles", ui->actionRemove_after_30days->isChecked ());   // CE3TSK 2026-10-23: WSJT-X's key
  m_settings->setValue ("LogBackup", ui->actionBack_up_logs->isChecked ());   // CE3TSK 2026-12-13: on unless stored off
  m_settings->setValue("Language",m_lang);
  m_settings->setValue("CallMode",m_callMode);
  m_settings->setValue("CallPriorityCQ",ui->actionCallPriorityAndSearchCQ->isChecked());
  m_settings->setValue("MaxDistance",ui->actionMaxDistance->isChecked());
  m_settings->setValue("AnswerWorkedB4",ui->actionAnswerWorkedB4->isChecked());
  m_settings->setValue("CallWorkedB4",ui->actionCallWorkedB4->isChecked());
  m_settings->setValue("CallHigherNewCall",ui->actionCallHigherNewCall->isChecked());
  m_settings->setValue("SingleShotQSO",ui->actionSingleShot->isChecked());
  /* CE3TSK: the parked main window controls, so a restart mid contest still knows what to
     hand back. Written unconditionally; m_uiParkedValid says whether they mean anything. */
  m_settings->setValue("ContestUiParked",m_uiParkedValid);
  m_settings->setValue("ContestUiAutoTx",m_uiParked.autoTx);
  m_settings->setValue("ContestUiSkipTx1",m_uiParked.skipTx1);
  m_settings->setValue("ContestUiRRR",m_uiParked.rrr);
  m_settings->setValue("ContestUiMaxDistance",m_uiParked.maxDistance);
  m_settings->setValue("ContestUiRprtPriority",m_uiParked.rprtPriority);
  m_settings->setValue("ContestUiHideFTContest",m_uiParked.hideFTContest);
  m_settings->setValue("ContestUiAnswerWorkedB4",m_uiParked.answerWorkedB4);
  m_settings->setValue("ContestUiMode",m_uiParked.mode);
  m_settings->setValue("AutoFilter",ui->actionAutoFilter->isChecked());
  m_settings->setValue("EnableHoundMode",ui->actionEnable_hound_mode->isChecked());  
  m_settings->setValue("SuperFoxMode",ui->actionSuperFox_mode->isChecked());   // CE3TSK
  m_settings->setValue("FoxVerify",ui->actionVerify_Fox_online->isChecked());   // CE3TSK
  /* CE3TSK: the four keys with no control in the GUI (PRESET_INI_SETTINGS.md) are written only when
     they differ from the built-in default, and removed when they do not. Written always, the
     default of the day would be frozen into every profile at its first exit - and a later change
     of the verification server's address could never reach an existing installation. */
  auto const iniOnly = [this] (char const * key, QVariant const& value, QVariant const& builtIn) {
    if (value == builtIn) m_settings->remove (key); else m_settings->setValue (key, value);
  };
  iniOnly ("SuperFoxTol", m_superFoxTol, 50);
  iniOnly ("SuperFoxFreq", m_superFoxBase, 750);
  iniOnly ("ShowOTP", m_showOTP, false);
  iniOnly ("MSK144Enabled", m_mskEnabled, true);    // CE3TSK 2026-11-19 (TODO.md 3.-277); 2026-12-17: on by default - kept where it is off, never written on
  iniOnly ("Q65Enabled", m_q65Enabled, true);       // CE3TSK 2026-12-01 (Q65_PLAN.md step 1, decision 10): the same; 2026-12-27: on by default, as MSK144's
  iniOnly ("Q65Fast", m_q65Fast, true);             // CE3TSK 2026-12-27 (Q65_PLAN.md 8u): the Q65 decoder's fast routines - kept where they are off, never written on
  iniOnly ("Q65Additions", m_q65Add, q65_preset_additions (q65_start_preset ()));   // CE3TSK 2026-12-27 (Q65_PLAN.md 8x): kept where they are not the start preset's - none is kept as 0
  iniOnly ("JTTYEnabled", m_jttyEnabled, false);    // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, decision 13): the same
  m_settings->setValue("JTTYFTol",m_jttyFTol);      // Decode > JTTY decoding
  m_settings->setValue("JTTYLowerCase",m_jttyLowerCase);
  if (m_jttyMacros)   // (step 2b) the macros' two options, kept where they are not as they begin; the sets where the mode is offered - nobody else's file gets either
    {
      iniOnly ("JTTYEnterSends", m_jttyMacros->enterSends (), true);
      iniOnly ("JTTYMyCallPrefix", m_jttyMacros->myCallPrefix (), true);
      if (m_jttySerial) iniOnly ("JTTYSerialNumber", m_jttySerial->value (), 1);   // (step 2c) WSJT-X's SerialNumberJTTY
      if (m_jttyEnabled) m_jttyMacros->save (*m_settings);
    }
  iniOnly ("MSK144Additions", msk144::additions_key (m_mskAdd, m_mskAddText), msk144_start_letters ());   // CE3TSK 2026-11-29 (MSK144_PLAN.md step 3): kept where they are not the start preset's (2026-12-18, section 24: best medium effort, B D) - none written as an empty key - and as it was written where it could not be read
  iniOnly ("UpdateCheck", m_updateCheckAuto, true);   // CE3TSK 2026-09-22: false = no background update check
  // a list, best server first (FoxVerifier.hpp); QSettings writes it "a, b" and one server as plain text
  iniOnly ("OTPUrl", m_foxVerifier ? m_foxVerifier->base_urls () : QStringList {FoxVerifier::default_base_url ()}, QStringList {FoxVerifier::default_base_url ()});
  m_settings->setValue("ShowHarmonics",ui->actionShow_messages_decoded_from_harmonics->isChecked());
  m_settings->setValue("HideFTContestMessages",ui->actionHide_FT_contest_messages->isChecked());
  m_settings->setValue("HideTelemetryMessages",ui->actionHide_telemetry_messages->isChecked());
  m_settings->setValue("HideFT8Dupes",ui->actionHide_FT8_dupe_messages->isChecked());
  m_settings->setValue ("HideClearPhantoms", ui->actionHide_clear_phantom_messages->isChecked ());   // CE3TSK 2026-10-23
  m_settings->setValue("ShowMyCallMessagesRxWindow",ui->actionMyCallRXFwindow->isChecked());
  m_settings->setValue("ShowWantedCallMessagesRxWindow",ui->actionWantedCallRXFwindow->isChecked());
  m_settings->setValue("FT8Sensitivity",m_ft8Sensitivity);
  m_settings->setValue("FT8DecodeBandwidth",m_decodeBandwidth);   // CE3TSK
  m_settings->setValue("FT8TwoSlicings",m_ft8TwoSlicings);
  m_settings->setValue("FT8AltPass",m_ft8AltPass);
  m_settings->setValue("FT8NeuralNetwork",m_ft8Neural);   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network
  m_settings->setValue("FT4NeuralNetwork",m_ft4Neural);   // CE3TSK 2026-12-31 (TODO.md 3.-448): FT4's and FT2's, a switch each
  m_settings->setValue("FT2NeuralNetwork",m_ft2Neural);
  m_settings->setValue("FT4AltPass",m_ft4AltPass);   // CE3TSK
  m_settings->setValue("FT4DeepOSD",m_ft4DeepOSD);   // CE3TSK item 58
  m_settings->setValue("FT4BgEnsemble",m_ft4BgEnsemble);   // CE3TSK item 59
  m_settings->setValue("FT4BgDepth",m_ft4BgDepth);   // CE3TSK item 69
  m_settings->setValue("FT4BgDeepOSD",m_ft4BgDeepOSD);
  m_settings->setValue("FT4BgAltPass",m_ft4BgAltPass);
  m_settings->setValue("FT4BgTwoSlicings",m_ft4BgTwoSlicings);
  m_settings->setValue("FT4BgResidual",m_ft4BgResidual);   // CE3TSK item 72
  m_settings->setValue("FT4Sensitivity",m_ft4Sens);
  m_settings->setValue("FT4BgSensitivity",m_ft4BgSens);   // CE3TSK item 73
  m_settings->setValue("FT4BgEnabled",m_ft4BgEnabled);   // CE3TSK item 74
  m_settings->setValue("FT4QSORXfreqSensitivity",m_ft4RXfSens);   // CE3TSK item 75
  m_settings->setValue("FT4BgQSORXfreqSensitivity",m_ft4BgRXfSens);
  m_settings->setValue("FT4EnsembleEffort",m_ft4Ensemble);
  m_settings->setValue("FT4RXBudget",m_ft4RXBudget);   // CE3TSK item 80: tenths
  // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): Decode > MSK144 decoding
  m_settings->setValue("MSK144TRperiod",m_mskTRs[msk144::tr_other]);   // (step 1b) by band, as WSJT-X: the other bands,
  m_settings->setValue("MSK144TRperiod2m",m_mskTRs[msk144::tr_2m]);      // 2 m,
  m_settings->setValue("MSK144TRperiod6m",m_mskTRs[msk144::tr_6m]);      // 6 m and 4 m
  m_settings->setValue("MSK144FTol",m_mskFtol);
  m_settings->setValue("MSK144Depth",m_mskDepth);
  m_settings->setValue("MSK144ShMsgs",m_mskSh);   // (2026-11-18) short messages
  m_settings->setValue("MSK144threads",m_mskThreads);   // (2026-11-30) the threads of the decoder's searches, 0 Auto
  // CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Decode > Q65 decoding
  m_settings->setValue("Q65TRperiod",m_q65TR);
  m_settings->setValue("Q65Submode",m_q65Submode);
  m_settings->setValue("Q65BandModes",q65::band_memory_text (m_q65BandModes));   // (2026-12-04) the two by band, as last picked on each
  m_settings->setValue("Q65FTol",m_q65FTol);
  m_settings->setValue("Q65Depth",m_q65Depth);
  m_settings->setValue("Q65MaxDrift",m_q65MaxDrift);
  m_settings->setValue("Q65Averaging",m_q65Averaging);
  m_settings->setValue("Q65AutoClearAvg",m_q65AutoClear);
  m_settings->setValue("Q65SingleDecode",m_q65Single);
  m_settings->setValue("Q65EmeDelay",m_q65Eme);
  m_settings->setValue("Q65Repeat73",m_q65Repeat73);   // (2026-12-13) the closing 73 sent again, to the Settings' count
  m_settings->setValue("Q65Pileup",m_q65Pileup);       // (2026-12-14, Q65_PLAN.md 8h) Q65 Pileup
  m_settings->setValue("Q65PileupParked",m_q65PileupParked.valid);     //   the operator's Skip Tx1 while Pileup holds it on
  m_settings->setValue("Q65PileupSkipTx1",m_q65PileupParked.skipTx1);
  m_settings->setValue("Q65PileupMoonDown",m_q65PileupMoonDown);   //   (P3, decision 35) the callers window's switch
  m_settings->setValue("Q65threads",m_q65Threads);   // (2026-12-03) the threads of the decoder's fine search, 0 Auto
  /* CE3TSK step 5: FT2's own values, one key per field of the recipe. They are written under
     their own names rather than shared with FT4 because the two modes want different answers:
     FT2 decodes a 3.75 s period against a 0.58 s deadline. */
  m_settings->setValue("FT2Depth",m_ft2Recipe.depth);
  m_settings->setValue("FT2AltPass",m_ft2Recipe.alt);
  m_settings->setValue("FT2Ensemble",m_ft2Recipe.members);
  m_settings->setValue("FT2DeepOSD",m_ft2Recipe.deeposd);
  m_settings->setValue("FT2BgEnsemble",m_ft2Recipe.bg);
  m_settings->setValue("FT2BgDepth",m_ft2Recipe.bgdepth);
  m_settings->setValue("FT2BgDeepOSD",m_ft2Recipe.bgdeeposd);
  m_settings->setValue("FT2BgAltPass",m_ft2Recipe.bgalt);
  m_settings->setValue("FT2BgTwoSlicings",m_ft2Recipe.bgtwopass);
  m_settings->setValue("FT2Sensitivity",m_ft2Recipe.sens);
  m_settings->setValue("FT2BgResidual",m_ft2Recipe.bgresidual);
  m_settings->setValue("FT2BgSensitivity",m_ft2Recipe.bgsens);
  m_settings->setValue("FT2TwoSlicings",m_ft2Recipe.twopass);
  m_settings->setValue("FT2BgEnabled",m_ft2Recipe.bgon);
  m_settings->setValue("FT2RXfSens",m_ft2Recipe.rxf);
  m_settings->setValue("FT2BgRXfSens",m_ft2Recipe.bgrxf);
  m_settings->setValue("FT2RXBudget",m_ft2RXBudget);
  m_settings->setValue("FT2BgMargin",m_ft2BgMargin);
  m_settings->setValue("FT4BgMargin",m_ft4BgMargin);
  m_settings->setValue("FT4TwoSlicings",m_ft4TwoSlicings);
  m_settings->setValue("FT8EnsembleEffort",m_ft8EnsembleEffort);
  m_settings->setValue("FT8BackgroundEnabled",m_bgEnabled);   // CE3TSK: the TX background recipe
  m_settings->setValue("FT8BgSWLMode",m_bgSWL);
  m_settings->setValue("NFT8BgCycles",m_nBgCycles);
  m_settings->setValue("NFT8BgSWLCycles",m_nBgSWLCycles);
  m_settings->setValue("FT8BgSensitivity",m_bgSensitivity);
  m_settings->setValue("NFT8BgQSORXfreqSensitivity",m_bgRXfSens);
  m_settings->setValue("FT8BgDeepOSD",m_bgDeepOSD);
  m_settings->setValue("FT8BgTwoSlicings",m_bgTwoSlicings);
  m_settings->setValue("FT8BgAltPass",m_bgAltPass);
  m_settings->setValue("FT8BgClassicCycles",m_bgClassic);
  m_settings->setValue("FT8BgEnsembleEffort",m_bgEnsembleEffort);
  m_settings->setValue("FT8BackgroundMargin",m_ft8BackgroundMargin);
  m_settings->setValue("FT8RXBudget",m_ft8RXBudget);   // CE3TSK P8
  m_settings->setValue("FT8DeepOSD",m_ft8DeepOSD);
  m_settings->setValue("FT8DecoderEarlyStart",ui->actionFT8EarlyStart->isChecked());
  m_settings->setValue("FT8WideDXCallSearch",m_FT8WideDxCallSearch);
  m_settings->setValue("BypassRXFreqTextFilters",ui->actionBypass_text_filters_on_RX_frequency->isChecked());
  m_settings->setValue("BypassAllTextFilters",ui->actionBypass_all_text_filters->isChecked());
  m_settings->setValue("EnableMainwindowPopup",ui->actionEnable_main_window_popup->isChecked());
  m_settings->setValue("AutoErase",ui->actionAutoErase->isChecked());
  m_settings->setValue("EraseWindowsAtBandChange",ui->actionEraseWindowsAtBandChange->isChecked());
  m_settings->setValue("ReportMessagePriority",ui->actionReport_message_priority->isChecked());
  m_settings->setValue("NDepth",m_ndepth);
  m_settings->setValue("NCandidateListThinning",m_ncandthin);
  qint32 nDTcenter=100 * ui->DTCenterSpinBox->value();
  m_settings->setValue("DTCenterInt",nDTcenter);
  m_settings->setValue("NFT8Cycles",m_nFT8Cycles);
  m_settings->setValue("NFT8SWLCycles",m_nFT8SWLCycles);
  m_settings->setValue("NFT8QSORXfreqSensitivity",m_nFT8RXfSens);
  m_settings->setValue("NFT4Depth",m_nFT4depth);
  m_settings->setValue("SwitchFilterOff",m_FilterState);
  // CE3TSK 2026-11-17: nor is MSK144's 1500 Hz in both boxes - the other modes' values are kept (mskModeState ())
  m_settings->setValue("RxFreq",m_mskBoxRx >= 0 ? m_mskBoxRx : m_rxParkedValid ? m_rxParked : ui->RxFreqSpinBox->value());   // CE3TSK: S-Hound's Fox frequency is not the operator's
  m_settings->setValue("TxFreq",m_mskBoxTx >= 0 ? m_mskBoxTx : ui->TxFreqSpinBox->value());
  m_settings->setValue("WSPRfreq",ui->WSPRfreqSpinBox->value());
  m_settings->setValue("DialFreq",QVariant::fromValue(m_lastMonitoredFrequency));
  m_settings->setValue("OutAttenuation",m_outAttenuationRestored ? ui->outAttenuation->value ()
                                                                 : m_outAttenuation);   // CE3TSK
  m_settings->setValue("GUItab",m_messageTab);   // CE3TSK 2026-10-20: the message tab - Tab 3 (band hopping) is not one
  m_settings->setValue("LockTxFreq",m_lockTxFreq);
  m_settings->setValue("SkipTx1", m_skipTx1);
  m_settings->setValue("PctTx",m_pctx);
  m_settings->setValue("dBm",m_dBm);
  m_settings->setValue("UploadSpots",m_uploadSpots);
  m_settings->setValue("BandHopping",ui->band_hopping_group_box->isChecked ());
  m_settings->setValue("pwrBandTxMemory",m_pwrBandTxMemory);
  m_settings->setValue("pwrBandTuneMemory",m_pwrBandTuneMemory);
  m_settings->setValue("SWLMode",m_swl);
  m_settings->setValue("Filter",m_filter);
  m_settings->setValue("AGCcompensation",m_agcc);
  m_settings->setValue("Hint",m_hint);
  m_settings->setValue("73TxDisable",m_disable_TX_on_73);
  m_settings->setValue("ShowMainWindowTooltips",m_showTooltips);
  m_settings->setValue("ColorTxMessageButtons",m_colorTxMsgButtons);
  m_settings->setValue("ModeButtons",ui->actionMode_buttons->isChecked ());   // CE3TSK
  m_settings->setValue("BandButtons",ui->actionBand_buttons->isChecked ());   // CE3TSK
  m_settings->setValue("BandModeButtons",ui->actionBand_mode_buttons->isChecked ());   // CE3TSK 2026-09-28
  m_settings->setValue("JTDX_contest/BandHoppingTicked", m_hopTicked);   // CE3TSK 2026-10-20: band hopping, our own keys
  m_settings->setValue("JTDX_contest/BandHoppingInterval", m_hopInterval->currentData ().toInt ());
  m_settings->setValue("JTDX_contest/BandHoppingTabShown", ui->tabWidget->currentWidget () == m_hopTab);   // the tab shown, Tab 3 or not
  m_settings->setValue("NarrowControls",ui->actionNarrow_controls->isChecked ());   // CE3TSK
  m_settings->setValue("JTDX_contest/AlternativeLayout", altLayoutShown ());   // CE3TSK 2026-10-20
  m_settings->setValue("CallsignToClipboard",m_callToClipboard);
  m_settings->setValue("Crossband160mHL",m_crossbandHLOptionEnabled);
  m_settings->setValue("QuickCall",m_autoTx);
  m_settings->setValue("AutoSequence",m_autoseq);
  m_settings->setValue("SpotText",m_spotText);
  m_settings->setValue("ClearWCallAtLog",ui->cbClearCallsign->isChecked ());
  m_settings->setValue("ClearWGridAtLog",ui->cbClearGrid->isChecked ());
  m_settings->setValue("NoOwnCallWSPR",ui->cbNoOwnCall->isChecked());
  m_settings->setValue("SMeterUnits",ui->S_meter_button->isChecked());
  m_settings->endGroup();
}

/* CE3TSK: restore the saved main window geometry. A saved size can be below what the layout
   needs for one of two reasons. The operator narrowed the window on purpose: Qt lets it be
   dragged down to the .ui's 733x422, although the controls start to clip below 829 px at 11 pt.
   That is the operator's choice, so it reopens exactly as saved. Or it was saved under a smaller
   font, and then Qt would crush the children further than the operator ever saw: only this grows
   the window, by as much as the layout's minimum has risen since the save and never past that
   minimum, so a large window is left alone. Clamping to sizeHint () (971 px wide), and then to
   minimumSizeHint (), both threw a narrowed width away. See UI_DARK_STYLE.md. */
void MainWindow::restoreMainGeometry ()
{
  /* CE3TSK 2026-09-26: the rule lives in geometryrestore.h, shared with the Wide Graph and the Log
     QSO dialog. A geometry Qt refuses (either screen more than 25 % wider than the other) leaves
     the window as it is - the .ui's 814x514, measured, which fits every control - so the result is
     not needed here: the start-up path around this call keeps its own floors and clamps. */
  JTDX::restore_grown_geometry (this, m_geometry, m_geometryMinHint);
}

//---------------------------------------------------------- readSettings()
void MainWindow::readSettings()
{
  /* CE3TSK: View -> Narrow controls, read BEFORE the MainWindow group is opened, because the
     key lives in [Common] beside BandButtons - read from inside the group it resolved to
     MainWindow/NarrowControls, a key that never exists, so the allowance was silently always
     off for this first fit.  Same trap the FT2 settings recorded: a group mismatch does not
     fail, it just quietly reads the default. */
  JTDX::narrow_allowance () = m_settings->value ("Common/NarrowControls", false).toBool ()
                            ? JTDX::NARROW_ALLOWANCE : 0;
  /* CE3TSK: and the window's OWN floor.  mainwindow.ui pins MainWindow at minimumSize 733x422,
     which no amount of squeezing inside can get under - measured in the sandbox, where the window
     advertised minimum 733 to the window manager whether the allowance was on or off and whether
     the band button row was shown or not.  Relaxing it lets the layout's computed minimum take
     over; turning the option off puts the .ui's number back. */
  m_uiMinWidth = minimumWidth ();
  setMinimumWidth (JTDX::narrowed_window_minimum (m_uiMinWidth));
  /* CE3TSK 2026-09-18, review finding 5: and the REST of the narrow state, here, before the
     geometry is restored below.

     restoreMainGeometry () compares minimumSizeHint () against the m_geometryMinHint saved at
     exit. That hint was saved with the widget limits fitted AND the pane floor in force, so if
     they are not in force yet the hint is larger, the growth comes out positive and a narrow
     saved window is opened about one allowance too wide - visibly, until the delayed re-restore
     puts it back a tick later. Setting the action here fires on_actionNarrow_controls_toggled,
     which applies the allowance, the window minimum, the widget limits and applyPaneFloor (),
     so the comparison is like with like. readSettings () sets the same value again later and
     that is then a no-op; the delayed re-restore stays as the safety net it was. */
  ui->actionNarrow_controls->setChecked (JTDX::narrow_allowance () > 0);
  /* CE3TSK 2026-09-26, review: the Mode buttons row for the same reason. Unlike the band row,
     which is empty until it is shown, it holds its eight buttons from the constructor on, so while
     still visible it adds its height to minimumSizeHint () - against a hint saved with the row off
     (the default), a compact window opened a row taller and snapped back a tick later. Read here
     and only here; the visibility is set explicitly because setChecked (false) on the unchecked
     action fires nothing. */
  ui->actionMode_buttons->setChecked (m_settings->value ("Common/ModeButtons", false).toBool ());
  /* CE3TSK 2026-09-28: and the one-row option for the same reason - it decides whether the mode
     buttons sit on a row of their own or share it with the band buttons, i.e. the height of the
     rows. BandButtons is read further down, where it always was; the band row is empty until then. */
  ui->actionBand_mode_buttons->setChecked (m_settings->value ("Common/BandModeButtons", false).toBool ());
  applyButtonRows ();
  /* CE3TSK 2026-10-20: View > Alternative layout, here for the same reason: the geometry below is grown against the
     minimum size hint saved at exit, which is the hint of the layout shown then - so that layout is swapped in first,
     and its own keys are read. The action is set without its signal: the toggle handler is the run-time switch, which
     saves the window it leaves, and there is no window to save yet. */
  {
    bool const alt {m_settings->value ("Common/JTDX_contest/AlternativeLayout", false).toBool ()};
    QSignalBlocker const blocker {ui->actionAlternative_layout};
    ui->actionAlternative_layout->setChecked (alt && applyAlternativeLayout (true));
  }
  bool const altShown {altLayoutShown ()};

  m_settings->beginGroup("MainWindow");
  
  m_geometry = m_settings->value (altShown ? "JTDX_contest/AltGeometry" : "geometry",
                                  altShown ? m_settings->value ("geometry", saveGeometry ()) : saveGeometry ()).toByteArray();
  m_geometryMinHint = m_settings->value (altShown ? "JTDX_contest/AltGeometryMinHint" : "geometryMinHint",
                                         altShown ? m_settings->value ("geometryMinHint") : QVariant {}).toSize ();   // CE3TSK
  /* CE3TSK: the .ui's hard size limits are reconciled with the font in use - see uilimits.h for
     what is raised and why a button is measured by its label rather than by its sizeHint.
     Configuration::set_application_font does the same for a font changed at run time; this
     covers start-up, when the font is applied before this window exists. */
  JTDX::fit_size_limits (this);
  /* CE3TSK: and from here on a button that is too narrow for its label draws it left-aligned, so
     what it loses is the tail rather than both ends.  Only the buttons that are actually short
     are touched, and only while they are short - see uilimits.h. */
  JTDX::watch_narrow_labels (this);
  /* CE3TSK 2026-09-17: a QStackedWidget lays its pages out with the default 9 px margin on every
     side, and the tab widget inside adds its own frame - 64 px of chrome around a 268 px row, all
     of it inside the splitter's right-hand column, where it becomes floor the operator cannot drag
     away. The pages have their own 2 px margins, which is what actually separates the controls. */
  if (auto* stack_layout = ui->controls_stack_widget->layout ())
    {
      stack_layout->setContentsMargins (0, 0, 0, 0);
    }
  /* CE3TSK 2026-09-18, review finding 3: and only NOW the geometry, because restoreMainGeometry
     compares minimumSizeHint () against the m_geometryMinHint saved at exit - and everything
     that lowers that hint has to have run first, or the comparison is not like for like and a
     saved window opens wider than it was left. The narrow state moved above this earlier the
     same day for the same reason; fit_size_limits and the stack's margin reset are the other two
     contributors, and they run just above. */
  restoreMainGeometry ();   // CE3TSK
  restoreState (m_settings->value ("state",saveState ()).toByteArray ());
  /* CE3TSK 2026-10-20: the alternative's split, or while it has none yet the standard's - a first start in it then
     divides the window as the operator had it */
  ui->splitter->restoreState(m_settings->value(altShown ? "JTDX_contest/AltSplitter" : "vertSplitter",
                                               altShown ? m_settings->value ("vertSplitter") : QVariant {}).toByteArray());
  m_path = m_settings->value("MRUdir",m_config.save_directory ().absolutePath ()).toString ();
  m_convertPath = m_settings->value("ConvertMRUdir",m_config.save_directory ().absolutePath ()).toString ();   /* CE3TSK */
  /* CE3TSK: empty until the operator saves a converted copy somewhere; while it is empty the
     copy is offered beside its source, which is where it belonged before this was remembered */
  m_convertOutPath = m_settings->value("ConvertOutMRUdir","").toString ();   /* CE3TSK */

  m_txFirst = m_settings->value("TxFirst",true).toBool();

  m_rrr = m_settings->value("RRR/RR73",false).toBool();
  ui->rrrCheckBox->setChecked(m_rrr);
  ui->rrr1CheckBox->setChecked(m_rrr);
  if(m_rrr) { ui->pbSendRRR->setText("RRR"); } 
  else { ui->pbSendRRR->setText("RR73"); }
  
  m_cqdir = m_settings->value("CQdirection","").toString();
  if(!cq_direction::kept (m_cqdir)) m_cqdir="";   /* CE3TSK 2026-10-12: two to four letters, it was two */
  ui->directionLineEdit->setText(m_cqdir);
  if(!m_cqdir.isEmpty ()) { ui->pbCallCQ->setText("CQ " + m_cqdir); }
  else { ui->pbCallCQ->setText("CQ"); }

  ui->dxCallEntry->setText(m_settings->value("DXcall","").toString());
  ui->dxGridEntry->setText(m_settings->value("DXgrid","").toString());
  ui->wantedCall->setText(m_settings->value("WantedCallCommaList","").toString());
  ui->wantedCountry->setText(m_settings->value("WantedCountryCommaList","").toString());
  ui->wantedPrefix->setText(m_settings->value("WantedPrefixCommaList","").toString());
  ui->wantedGrid->setText(m_settings->value("WantedGridCommaList","").toString());

  if(m_settings->contains ("FreeText")) ui->freeTextMsg->setCurrentText (m_settings->value ("FreeText").toString ());

  /* CE3TSK: the menus show unless the key says otherwise - the default is now written down here
     rather than implied by cbMenus being checked in the .ui, and a stored 0/1 counts as well as
     the literal "false" the old string comparison demanded. */
  if(!m_settings->value("ShowMenus",true).toBool()) { ui->cbMenus->setChecked(false); on_cbMenus_toggled(false); }
  else { ui->cbMenus->setChecked(true); on_cbMenus_toggled(true); }

  bool wanted=m_settings->value("ShowWanted",false).toBool(); m_wantedchkd=wanted; ui->cbShowWanted->setChecked(wanted);

  m_settings->endGroup();

  // do this outside of settings group because it uses groups internally
  m_settings->beginGroup("Common");

  m_ft8threads=m_settings->value("FT8threads",0).toInt();
  if(!(m_ft8threads>=0 && m_ft8threads<25)) m_ft8threads=0;
  if(m_ft8threads==0) ui->actionMTAuto->setChecked(true);
  else if(m_ft8threads==1) ui->actionMT1->setChecked(true);
  else if(m_ft8threads==2) ui->actionMT2->setChecked(true);
  else if(m_ft8threads==3) ui->actionMT3->setChecked(true);
  else if(m_ft8threads==4) ui->actionMT4->setChecked(true);
  else if(m_ft8threads==5) ui->actionMT5->setChecked(true);
  else if(m_ft8threads==6) ui->actionMT6->setChecked(true);
  else if(m_ft8threads==7) ui->actionMT7->setChecked(true);
  else if(m_ft8threads==8) ui->actionMT8->setChecked(true);
  else if(m_ft8threads==9) ui->actionMT9->setChecked(true);
  else if(m_ft8threads==10) ui->actionMT10->setChecked(true);
  else if(m_ft8threads==11) ui->actionMT11->setChecked(true);
  else if(m_ft8threads==12) ui->actionMT12->setChecked(true);
  else if(m_ft8threads==13) ui->actionMT13->setChecked(true);
  else if(m_ft8threads==14) ui->actionMT14->setChecked(true);
  else if(m_ft8threads==15) ui->actionMT15->setChecked(true);
  else if(m_ft8threads==16) ui->actionMT16->setChecked(true);
  else if(m_ft8threads==17) ui->actionMT17->setChecked(true);
  else if(m_ft8threads==18) ui->actionMT18->setChecked(true);
  else if(m_ft8threads==19) ui->actionMT19->setChecked(true);
  else if(m_ft8threads==20) ui->actionMT20->setChecked(true);
  else if(m_ft8threads==21) ui->actionMT21->setChecked(true);
  else if(m_ft8threads==22) ui->actionMT22->setChecked(true);
  else if(m_ft8threads==23) ui->actionMT23->setChecked(true);
  else if(m_ft8threads==24) ui->actionMT24->setChecked(true);

  m_acceptUDP=m_settings->value("AcceptUDPReplyMessages",3).toInt(); if(!(m_acceptUDP>=1 && m_acceptUDP<=3)) m_acceptUDP=3;
  if(m_acceptUDP==1) ui->actionAcceptUDPCQ->setChecked(true);
  else if(m_acceptUDP==2) ui->actionAcceptUDPCQ73->setChecked(true);
  else if(m_acceptUDP==3) ui->actionAcceptUDPAny->setChecked(true);

  /* CE3TSK 2026-11-19 (TODO.md 3.-277): MSK144 switched on in this profile? Read HERE, before the stored mode is
     judged: not offered, "MSK144" is a name the program does not have. The Mode menu's entries were set by
     applyContestLock () in the constructor, before the key was known - set again now. (2026-12-17, the operator:
     "let's enable MSK144 by default, i.e. remove the grey out so that it can run without any ini setting") On when
     the ini does not say: only a profile whose ini says MSK144Enabled=false has the mode greyed. */
  m_mskEnabled=m_settings->value("MSK144Enabled",true).toBool();
  m_q65Enabled=m_settings->value("Q65Enabled",true).toBool();   // CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Q65's key, the same way; 2026-12-27 (the operator: "let's enable Q65 mode by default"): on when the ini does not say
  m_q65Fast=m_settings->value("Q65Fast",true).toBool();   // CE3TSK 2026-12-27 (Q65_PLAN.md 8u): no control in the GUI
  m_jttyEnabled=m_settings->value("JTTYEnabled",false).toBool();   // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1): JTTY's key, the same way
  modeEntriesEnable (m_contest.running);
  m_mode=m_settings->value("Mode","FT8").toString();
  m_modeTx=m_settings->value("ModeTx","FT8").toString();

  /* CE3TSK 2026-09-26, review: exactly the eight modes of modeTable (), and the TX mode made to
     agree - savedmode.h has what a prefix test let through (test_savedmode). And, with a contest
     running (refreshSpecialOp (true) ran in the constructor, before this), only a mode the contest
     allows: the lock greys the others, but the start-up dispatch runs the saved mode's slot
     ungated, so an ini left in FT2 or JT65 mid-contest (possible before FT2 was locked) came back
     in it, greyed and unparked. It starts in FT8 instead, as entering the contest would have. */
  auto const known = [this] (QString const& mode) { return modeAction (mode) != nullptr && modeOffered (mode); };   // (3.-277) and offered
  auto const allowed = [this] (QString const& mode) { return !m_contest.running || contest_allows_mode (mode, m_contest.ft8Only, m_contest.ft4Only); };
  QString const saved_mode {saved_mode_name (m_mode, known)};   // for a park at the end, below
  normalise_saved_mode (m_mode, m_modeTx, known, allowed);
  if(m_modeTx.startsWith("JT9")) ui->pbTxMode->setText("Tx JT9  @");
  if(m_modeTx=="JT65") ui->pbTxMode->setText("Tx JT65  #");

  m_saveWav=m_settings->value("SaveWav",0).toInt();
  if(!(m_saveWav>=0 && m_saveWav<=2)) m_saveWav=0;  
  if(m_saveWav==0) ui->actionNone->setChecked(true);
  else if(m_saveWav==1) ui->actionSave_decoded->setChecked(true);
  else if(m_saveWav==2) ui->actionSave_all->setChecked(true);
  ui->actionRemove_after_30days->setChecked (m_settings->value ("RemoveAudioFiles", false).toBool ());   // CE3TSK 2026-10-23
  ui->actionBack_up_logs->setChecked (m_settings->value ("LogBackup", true).toBool ());   // CE3TSK 2026-12-13: on unless stored off

  m_lang=m_settings->value("Language","en_US").toString();
  ui->actionEnglish->setText("English");
  ui->actionEstonian->setText("Eesti");
  ui->actionRussian->setText("Русский");
  ui->actionCatalan->setText("Català");
  ui->actionCroatian->setText("Hrvatski");
  ui->actionDanish->setText("Dansk");
  ui->actionDutch->setText("Nederlands");
  ui->actionSpanish->setText("Español");
  ui->actionSwedish->setText("Svenska");
  ui->actionFrench->setText("Français");
  ui->actionItalian->setText("Italiano");
  ui->actionGerman->setText("Deutsch");   // CE3TSK: each language names itself
  ui->actionLatvian->setText("Latviski");
  ui->actionHungarian->setText("Magyar");
  ui->actionPolish->setText("Polski");
  ui->actionPortuguese->setText("Português");
  ui->actionPortuguese_BR->setText("Português BR");
  ui->actionChinese_simplified->setText("简体中文");
  ui->actionChinese_traditional->setText("繁體中文");
  ui->actionJapanese->setText("日本語");
  ui->actionKorean->setText("한국어");   // CE3TSK: each language names itself
  set_language (m_lang);
  
  m_callMode=m_settings->value("CallMode",3).toInt();
  if(!(m_callMode>=0 && m_callMode<=3)) m_callMode=2; 
  if(m_callMode==0) ui->actionCallNone->setChecked(true);
  else if(m_callMode==1) ui->actionCallFirst->setChecked(true);
  else if(m_callMode==2) ui->actionCallMid->setChecked(true);
  else if(m_callMode==3) ui->actionCallEnd->setChecked(true);

  if(m_settings->value("CallPriorityCQ").toString()!="false" && m_settings->value("CallPriorityCQ").toString()!="true") 
    ui->actionCallPriorityAndSearchCQ->setChecked(false);
  else ui->actionCallPriorityAndSearchCQ->setChecked(m_settings->value("CallPriorityCQ",false).toBool());

  ui->actionMaxDistance->setChecked(m_settings->value("MaxDistance",false).toBool());
  ui->actionAnswerWorkedB4->setChecked(m_settings->value("AnswerWorkedB4",true).toBool());
  /* CE3TSK 2026-11-04: an ini from before this was parked holds the operator's own value in the key itself */
  m_uiParked.answerWorkedB4 = m_settings->value("ContestUiAnswerWorkedB4",ui->actionAnswerWorkedB4->isChecked()).toBool();
  ui->actionCallWorkedB4->setChecked(m_settings->value("CallWorkedB4",true).toBool());
  ui->actionCallHigherNewCall->setChecked(m_settings->value("CallHigherNewCall",false).toBool());
  ui->actionSingleShot->setChecked(m_settings->value("SingleShotQSO",false).toBool());
  /* CE3TSK */
  m_uiParkedValid = m_settings->value("ContestUiParked",false).toBool();
  m_settings->remove("ContestUiHound");   /* CE3TSK: no longer parked */
  m_uiParked.autoTx = m_settings->value("ContestUiAutoTx",true).toBool();
  m_uiParked.skipTx1 = m_settings->value("ContestUiSkipTx1",true).toBool();
  m_uiParked.rrr = m_settings->value("ContestUiRRR",false).toBool();
  m_uiParked.maxDistance = m_settings->value("ContestUiMaxDistance",false).toBool();
  m_uiParked.rprtPriority = m_settings->value("ContestUiRprtPriority",false).toBool();
  /* CE3TSK: AutoSeq, call mode and priority CQ are no longer parked; drop the keys an
     earlier build may have written rather than leave them in the file for good. */
  m_settings->remove("ContestUiAutoSeq");
  m_settings->remove("ContestUiCallMode");
  m_settings->remove("ContestUiCallPrioCQ");
  m_settings->remove("ContestUiSingleShot");   /* CE3TSK: no longer parked */
  m_uiParked.mode = m_settings->value("ContestUiMode","").toString();
  /* CE3TSK 2026-09-26, review: parked from an m_mode that an older build took by prefix - the same
     rule as the saved Mode (savedmode.h): "WSPR..." is WSPR-2, any other unknown name FT8 */
  if (!m_uiParked.mode.isEmpty ()) m_uiParked.mode = saved_mode_name (m_uiParked.mode, known);
  ui->actionAutoFilter->setChecked(m_settings->value("AutoFilter",false).toBool());
  /* CE3TSK: SuperFox mode is restored BEFORE Hound mode, because switching Hound on asks whether
     SuperFox is on (it lifts the split requirement and sets the RX frequency). */
  m_superFoxTol = qBound (1, m_settings->value("SuperFoxTol",50).toInt(), 100);
  m_superFoxBase = qBound (200, m_settings->value("SuperFoxFreq",750).toInt(), 3000); m_superFoxFreq = m_superFoxBase;
  ui->actionSuperFox_mode->setChecked(m_settings->value("SuperFoxMode",false).toBool());
  ui->actionVerify_Fox_online->setChecked(m_settings->value("FoxVerify",true).toBool());   // CE3TSK: WSJT-X's key names for the two below
  m_foxVerify = ui->actionVerify_Fox_online->isChecked ();
  m_showOTP = m_settings->value("ShowOTP",false).toBool();
  m_updateCheckAuto = m_settings->value("UpdateCheck",true).toBool();   // CE3TSK: the background update check
  if (m_foxVerifier) m_foxVerifier->set_base_urls (m_settings->value("OTPUrl",FoxVerifier::default_base_url ()).toStringList ());   // one URL or "a, b": toStringList reads both
  ui->actionEnable_hound_mode->setChecked(m_settings->value("EnableHoundMode",false).toBool());

  ui->actionShow_messages_decoded_from_harmonics->setChecked(m_settings->value("ShowHarmonics",false).toBool());

  if(m_settings->value("HideFTContestMessages").toString()!="false" && m_settings->value("HideFTContestMessages").toString()!="true") 
    ui->actionHide_FT_contest_messages->setChecked(false);
  else ui->actionHide_FT_contest_messages->setChecked(m_settings->value("HideFTContestMessages").toBool());
  /* CE3TSK 2026-11-04: an ini from before this was parked holds the operator's own value in the key itself */
  m_uiParked.hideFTContest = m_settings->value("ContestUiHideFTContest",ui->actionHide_FT_contest_messages->isChecked()).toBool();

  if(m_settings->value("HideTelemetryMessages").toString()!="false" && m_settings->value("HideTelemetryMessages").toString()!="true") 
    ui->actionHide_telemetry_messages->setChecked(false);
  else ui->actionHide_telemetry_messages->setChecked(m_settings->value("HideTelemetryMessages").toBool());

  ui->actionHide_FT8_dupe_messages->setChecked(m_settings->value("HideFT8Dupes",true).toBool());
  /* CE3TSK 2026-10-23; on when the ini does not keep it (2026-10-31, TODO.md 3.-212, the operator: "if it was not saved to
     the ini, then assume that hiding is enabled") */
  ui->actionHide_clear_phantom_messages->setChecked (m_settings->value ("HideClearPhantoms", true).toBool ());
  ui->actionMyCallRXFwindow->setChecked(m_settings->value("ShowMyCallMessagesRxWindow",true).toBool());
  ui->actionWantedCallRXFwindow->setChecked(m_settings->value("ShowWantedCallMessagesRxWindow",true).toBool());

  m_ft8Sensitivity=m_settings->value("FT8Sensitivity",1).toInt();
  m_ft8DeepOSD=m_settings->value("FT8DeepOSD",false).toBool();   // CE3TSK: weak-signal OSD depth, off by default
  // CE3TSK: the decode bandwidth choice; the earlier boolean FT8FullBandDecode migrates once
  // a fresh configuration starts at 100-3100 Hz; a stored choice stays; the earlier boolean migrates to what it meant
  m_decodeBandwidth=m_settings->value("FT8DecodeBandwidth",
      m_settings->contains("FT8FullBandDecode") ? decode_bandwidth_from_full_band(m_settings->value("FT8FullBandDecode",true).toBool())
                                                : DECODE_BW_DEFAULT).toInt();
  m_decodeBandwidth=decode_bandwidth_stored(m_decodeBandwidth);   // CE3TSK: the rule lives in decoderange.h, pinned by test_range
  setDecodeBandwidthAction();
  ui->actionFT8DeepOSD->setChecked(m_ft8DeepOSD);   // CE3TSK
  m_ft8TwoSlicings=m_settings->value("FT8TwoSlicings",false).toBool();   // CE3TSK
  m_ft8AltPass=m_settings->value("FT8AltPass",false).toBool();
  m_ft8Neural=m_settings->value("FT8NeuralNetwork",false).toBool();   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network, off by default
  m_ft4Neural=m_settings->value("FT4NeuralNetwork",false).toBool();   // CE3TSK 2026-12-31 (TODO.md 3.-448): FT4's and FT2's, off by default too
  m_ft2Neural=m_settings->value("FT2NeuralNetwork",false).toBool();
  m_ft4AltPass=m_settings->value("FT4AltPass",false).toBool(); ui->actionFT4AltPass->setChecked(m_ft4AltPass);   // CE3TSK
  m_ft4DeepOSD=m_settings->value("FT4DeepOSD",false).toBool(); ui->actionFT4DeepOSD->setChecked(m_ft4DeepOSD);   // CE3TSK item 58
  // CE3TSK items 59/73: -1 = auto. The bound is decodepreset.h's predicate, not a hand-written
  // 6: with the maximum in one place, raising it for a seventh member kind cannot leave the
  // receive setting accepting a value that this line silently resets to off at startup.
  m_ft4BgEnsemble=m_settings->value("FT4BgEnsemble",0).toInt(); if(m_ft4BgEnsemble!=FT4_ENSEMBLE_AUTO && !valid_ft4_ensemble(m_ft4BgEnsemble)) m_ft4BgEnsemble=0;
  // CE3TSK item 69: the TX background's own settings, defaulting to the RX phase's defaults
  m_ft4BgDepth=m_settings->value("FT4BgDepth",3).toInt(); if(m_ft4BgDepth<1||m_ft4BgDepth>3) m_ft4BgDepth=3;
  m_ft4BgDeepOSD=m_settings->value("FT4BgDeepOSD",false).toBool(); ui->actionFT4BgDeepOSD->setChecked(m_ft4BgDeepOSD);
  m_ft4BgAltPass=m_settings->value("FT4BgAltPass",false).toBool(); ui->actionFT4BgAltPass->setChecked(m_ft4BgAltPass);
  m_ft4BgTwoSlicings=m_settings->value("FT4BgTwoSlicings",true).toBool(); ui->actionFT4BgTwoSlicings->setChecked(m_ft4BgTwoSlicings);
  m_ft4BgResidual=m_settings->value("FT4BgResidual",false).toBool(); ui->actionFT4BgResidual->setChecked(m_ft4BgResidual);   // CE3TSK item 72
  m_ft4Sens=m_settings->value("FT4Sensitivity",0).toInt(); if(m_ft4Sens<0||m_ft4Sens>1) m_ft4Sens=0; setFT4SensAction();
  m_ft4BgSens=m_settings->value("FT4BgSensitivity",0).toInt(); if(m_ft4BgSens<0||m_ft4BgSens>1) m_ft4BgSens=0; setFT4BgSensAction();   // CE3TSK item 73
  // CE3TSK item 74: the explicit switch, as FT8BackgroundEnabled; no key yet = on when a member target was stored (item 59's rule)
  m_ft4BgEnabled=m_settings->value("FT4BgEnabled",m_ft4BgEnsemble!=0).toBool(); ui->actionFT4BgEnabled->setChecked(m_ft4BgEnabled);
  m_ft4RXfSens=m_settings->value("FT4QSORXfreqSensitivity",RXF_MEDIUM).toInt(); if(m_ft4RXfSens<0||m_ft4RXfSens>3) m_ft4RXfSens=RXF_MEDIUM;   // CE3TSK item 75
  m_ft4BgRXfSens=m_settings->value("FT4BgQSORXfreqSensitivity",RXF_MEDIUM).toInt(); if(m_ft4BgRXfSens<0||m_ft4BgRXfSens>3) m_ft4BgRXfSens=RXF_MEDIUM;
  setFT4RXfActions();
  setFT4BgEffortAction();
  /* CE3TSK: FT4 ensemble members, migrating the FT4Dither boolean of the single-member days
     the way FT8EnsembleEffort migrates FT8Ensemble (decodepreset.h) */
  m_ft4Ensemble=ft4_ensemble_from_settings(m_settings->value("FT4EnsembleEffort",FT4_ENSEMBLE_NO_KEY).toInt(),   // item 73: -1 is auto now
                                           m_settings->value("FT4Dither",false).toBool());
  setFT4EnsembleAction();
  setFT4BgEnsembleAction();
  // CE3TSK item 80: FT8's P8 budget and P7 margin, FT4's own values - the RX budget against the 1.36 s reply
  // deadline, the margin the background leaves before the next decode (the max effort preset sets 0.5 s)
  m_ft4RXBudget=m_settings->value("FT4RXBudget",13).toInt(); if(!(m_ft4RXBudget>=5 && m_ft4RXBudget<=600)) m_ft4RXBudget=13;
  // CE3TSK 2026-11-17 (MSK144_PLAN.md steps 1a, 1b): WSJT-X's values and its defaults - the T/R period remembered for
  // 2 m (30 s), for 6 m and 4 m (15 s) and for every other band (30 s); F Tol 50 Hz; Deep
  {
    char const * const keys[3] = {"MSK144TRperiod", "MSK144TRperiod2m", "MSK144TRperiod6m"};
    for (int i = 0; i < 3; ++i)
      {
        auto const slot = static_cast<msk144::TrSlot> (i);
        m_mskTRs[i] = m_settings->value (keys[i], msk144::tr_default (slot)).toInt ();
        if (!msk144::tr_valid (m_mskTRs[i])) m_mskTRs[i] = msk144::tr_default (slot);
      }
  }
  m_mskFtol=m_settings->value("MSK144FTol",50).toInt(); if(!(m_mskFtol>=20 && m_mskFtol<=500)) m_mskFtol=50;
  m_mskDepth=m_settings->value("MSK144Depth",3).toInt(); if(!(m_mskDepth>=1 && m_mskDepth<=3)) m_mskDepth=3;
  m_mskSh=m_settings->value("MSK144ShMsgs",false).toBool();   // (2026-11-18) short messages: off, as WSJT-X starts
  m_mskThreads=msk144::threads_setting(m_settings->value("MSK144threads",0).toInt());   // (2026-11-30) Auto; a number that is none is Auto
  // CE3TSK 2026-12-01 (Q65_PLAN.md step 1): WSJT-X's values and its defaults - 30 s, sub-mode A, F Tol 50 Hz, Deep,
  // Max Drift 0, the switches off. A value that is none of the mode's is the default; a sub-mode the period has not
  // is the period's widest (q65mode.h).
  m_q65TR=m_settings->value("Q65TRperiod",q65::default_period ()).toInt(); if(!q65::valid_period (m_q65TR)) m_q65TR=q65::default_period ();
  m_q65Submode=q65::valid_submode (m_settings->value("Q65Submode",0).toInt(), m_q65TR);
  /* (2026-12-04) the two by band: the pair last picked on each band; a band not in it has what it begins with - 30A
     on 6 m, 60C from 2 m to 23 cm, 60D from 13 cm up (q65mode.h). The mode's entry and a band change take the
     band's pair; the two keys above are what was in force at the last close, and decide nothing any more. */
  m_q65BandModes=q65::band_memory (m_settings->value("Q65BandModes").toString());
  m_q65FTol=q65::valid_ftol (m_settings->value("Q65FTol",q65::default_ftol ()).toInt());
  m_q65Depth=q65::valid_depth (m_settings->value("Q65Depth",3).toInt());
  m_q65MaxDrift=q65::valid_max_drift (m_settings->value("Q65MaxDrift",0).toInt());
  m_q65Averaging=m_settings->value("Q65Averaging",true).toBool();      // (2026-12-04) on to begin with, and Auto Clear Avg with it:
  m_q65AutoClear=m_settings->value("Q65AutoClearAvg",true).toBool();   //   the operator's settings on 6 m are the defaults
  m_q65Single=m_settings->value("Q65SingleDecode",false).toBool();
  m_q65Eme=m_settings->value("Q65EmeDelay",false).toBool();
  m_q65Repeat73=m_settings->value("Q65Repeat73",false).toBool();   // (2026-12-13) off unless stored
  m_q65Pileup=m_settings->value("Q65Pileup",false).toBool();       // (2026-12-14) off unless stored (decision 33)
  m_q65PileupParked.valid=m_settings->value("Q65PileupParked",false).toBool();
  m_q65PileupParked.skipTx1=m_settings->value("Q65PileupSkipTx1",false).toBool();
  m_q65PileupMoonDown=m_settings->value("Q65PileupMoonDown",false).toBool();   // (P3) off unless stored
  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1): Decode > JTTY decoding - WSJT-X's values of F Tol and its default, 20 Hz (jttymode.h)
  m_jttyFTol=jtty::valid_ftol (m_settings->value("JTTYFTol",jtty::default_ftol).toInt());
  m_jttyLowerCase=m_settings->value("JTTYLowerCase",false).toBool();
  if (m_jttyMacros)   // (step 2b) the macros: WSJT-X's two options, on to begin with as there, and the sets
    {
      m_jttyMacros->setEnterSends (m_settings->value("JTTYEnterSends",true).toBool());
      m_jttyMacros->setMyCallPrefix (m_settings->value("JTTYMyCallPrefix",true).toBool());
      if (m_jttySerial) m_jttySerial->setValue (m_settings->value("JTTYSerialNumber",1).toInt());   // (step 2c)
      m_jttyMacros->load (*m_settings);
    }
  jttyMenuMark ();
  m_q65Threads=q65::threads_setting(m_settings->value("Q65threads",0).toInt());   // (2026-12-03) Auto; a number that is none is Auto
  m_q65Add=q65::additions_setting(m_settings->value("Q65Additions",q65_preset_additions(q65_start_preset())).toInt());   // (2026-12-27, Q65_PLAN.md 8x) the preset's; a value that is no sum of additions is none
  q65MenuMark ();   // (2026-12-04, the review of a3a1a69) the menu was marked before these were read: its marks are the settings' from here on
  /* (2026-11-29, step 3) the decoder's additions - (2026-12-18, MSK144_PLAN.md section 24; the operator: "For 2. The preset a
     station starts with use best medium effort") where the key is not there, the start preset's, best medium effort
     (msk144preset.h msk144_start_preset); an EMPTY key is none, and is how none is kept. (The review of step 3) Read as a LIST and joined: QSettings
     takes an unquoted value with commas - MSK144Additions=F,A,C - for a list of strings, and a list's toString () is
     empty: the letters never arrived, nothing was switched on, and the key was taken out of the ini at the close. */
  m_mskAddText=m_settings->value("MSK144Additions",msk144_start_letters()).toStringList().join(',');
  m_mskAdd=msk144::additions_mask(m_mskAddText);
  mskMenuMark ();
  {   // CE3TSK step 5: FT2's own settings, defaulting to its recommended preset on a profile without them
    FT4Recipe const d = ft2_preset_recipe (FT2Preset::Recommended);
    m_ft2Recipe.depth=m_settings->value("FT2Depth",d.depth).toInt();
    if(!(m_ft2Recipe.depth>=1 && m_ft2Recipe.depth<=3)) m_ft2Recipe.depth=d.depth;
    m_ft2Recipe.alt=m_settings->value("FT2AltPass",d.alt).toBool();
    m_ft2Recipe.members=m_settings->value("FT2Ensemble",d.members).toInt();
    if(!valid_ft4_ensemble(m_ft2Recipe.members) && m_ft2Recipe.members!=FT4_ENSEMBLE_AUTO
       && m_ft2Recipe.members!=FT4_ENSEMBLE_BUDGET) m_ft2Recipe.members=d.members;
    m_ft2Recipe.deeposd=m_settings->value("FT2DeepOSD",d.deeposd).toBool();
    m_ft2Recipe.bg=m_settings->value("FT2BgEnsemble",d.bg).toInt();
    if(!valid_ft4_ensemble(m_ft2Recipe.bg) && m_ft2Recipe.bg!=FT4_ENSEMBLE_AUTO) m_ft2Recipe.bg=d.bg;
    m_ft2Recipe.bgdepth=m_settings->value("FT2BgDepth",d.bgdepth).toInt();
    if(!(m_ft2Recipe.bgdepth>=0 && m_ft2Recipe.bgdepth<=3)) m_ft2Recipe.bgdepth=d.bgdepth;
    m_ft2Recipe.bgdeeposd=m_settings->value("FT2BgDeepOSD",d.bgdeeposd).toBool();
    m_ft2Recipe.bgalt=m_settings->value("FT2BgAltPass",d.bgalt).toBool();
    m_ft2Recipe.bgtwopass=m_settings->value("FT2BgTwoSlicings",d.bgtwopass).toBool();
    m_ft2Recipe.sens=m_settings->value("FT2Sensitivity",d.sens).toInt();
    if(!(m_ft2Recipe.sens>=0 && m_ft2Recipe.sens<=1)) m_ft2Recipe.sens=d.sens;
    m_ft2Recipe.bgresidual=m_settings->value("FT2BgResidual",d.bgresidual).toBool();
    m_ft2Recipe.bgsens=m_settings->value("FT2BgSensitivity",d.bgsens).toInt();
    if(!(m_ft2Recipe.bgsens>=0 && m_ft2Recipe.bgsens<=1)) m_ft2Recipe.bgsens=d.bgsens;
    m_ft2Recipe.twopass=m_settings->value("FT2TwoSlicings",d.twopass).toBool();
    m_ft2Recipe.bgon=m_settings->value("FT2BgEnabled",d.bgon).toBool();
    m_ft2Recipe.rxf=m_settings->value("FT2RXfSens",d.rxf).toInt();
    if(!(m_ft2Recipe.rxf>=0 && m_ft2Recipe.rxf<=3)) m_ft2Recipe.rxf=d.rxf;
    m_ft2Recipe.bgrxf=m_settings->value("FT2BgRXfSens",d.bgrxf).toInt();
    if(!(m_ft2Recipe.bgrxf>=0 && m_ft2Recipe.bgrxf<=3)) m_ft2Recipe.bgrxf=d.bgrxf;
    m_ft2RXBudget=m_settings->value("FT2RXBudget",FT2_RX_BUDGET_DEFAULT).toInt();
    if(!(m_ft2RXBudget>=3 && m_ft2RXBudget<=600)) m_ft2RXBudget=FT2_RX_BUDGET_DEFAULT;
    m_ft2BgMargin=m_settings->value("FT2BgMargin",FT2_BG_MARGIN_DEFAULT).toInt();
    if(!(m_ft2BgMargin>=1 && m_ft2BgMargin<=100)) m_ft2BgMargin=FT2_BG_MARGIN_DEFAULT;
  }
  m_ft4BgMargin=m_settings->value("FT4BgMargin",10).toInt(); if(m_ft4BgMargin<0 || m_ft4BgMargin>100) m_ft4BgMargin=10;
  /* CE3TSK: FT4's second slicing pass defaults ON, where FT8's FT8TwoSlicings defaults off.
     FT4's signals are wide against a slice, so without the offset pass a threaded run loses
     75-118 messages of 1716; with it, 21-24 (FT4_THREADING_PLAN.md). */
  m_ft4TwoSlicings=m_settings->value("FT4TwoSlicings",true).toBool();
  ui->actionFT4TwoSlicings->setChecked(m_ft4TwoSlicings);
  ui->actionFT8TwoSlicings->setChecked(m_ft8TwoSlicings);
  ui->actionFT8AltPass->setChecked(m_ft8AltPass);
  ui->actionFT8Neural->setChecked(m_ft8Neural);
  ui->actionFT4Neural->setChecked(m_ft4Neural);
  ui->actionFT2Neural->setChecked(m_ft2Neural);
  // CE3TSK: ensemble effort: -1 auto (by thread count), 0 off, 1-5 members; the earlier boolean
  // FT8Ensemble key, if present, becomes auto
  m_ft8EnsembleEffort=m_settings->value("FT8EnsembleEffort",m_settings->value("FT8Ensemble",false).toBool() ? -1 : 0).toInt();
  if(!valid_ensemble_effort(m_ft8EnsembleEffort)) m_ft8EnsembleEffort=0;   // CE3TSK P8: the rule (with budget auto) lives in decodepreset.h, pinned by test_preset
  setEnsembleEffortAction();
  // CE3TSK: pipeline ensemble - the TX background phase and its own recipe (defaults: the
  // pipeline presets' background); an earlier FT8BackgroundEffort key other than 0 means enabled
  m_bgEnabled=m_settings->value("FT8BackgroundEnabled",m_settings->value("FT8BackgroundEffort",0).toInt()!=0).toBool();
  m_bgSWL=m_settings->value("FT8BgSWLMode",true).toBool();
  m_nBgCycles=m_settings->value("NFT8BgCycles",3).toInt(); if(!(m_nBgCycles>=3 && m_nBgCycles<=9)) m_nBgCycles=3;
  m_nBgSWLCycles=m_settings->value("NFT8BgSWLCycles",5).toInt(); if(!(m_nBgSWLCycles>=3 && m_nBgSWLCycles<=9)) m_nBgSWLCycles=5;
  m_bgSensitivity=m_settings->value("FT8BgSensitivity",1).toInt(); if(!(m_bgSensitivity>=0 && m_bgSensitivity<=2)) m_bgSensitivity=1;
  m_bgRXfSens=m_settings->value("NFT8BgQSORXfreqSensitivity",2).toInt(); if(!(m_bgRXfSens>=1 && m_bgRXfSens<=3)) m_bgRXfSens=2;
  m_bgDeepOSD=m_settings->value("FT8BgDeepOSD",false).toBool();
  m_bgTwoSlicings=m_settings->value("FT8BgTwoSlicings",false).toBool();
  m_bgAltPass=m_settings->value("FT8BgAltPass",true).toBool();
  m_bgClassic=m_settings->value("FT8BgClassicCycles",CLASSIC_CYCLES).toInt();   // P9: 0 off, else 3-9 cycles
  if(!valid_classic_cycles(m_bgClassic)) m_bgClassic=CLASSIC_CYCLES;
  m_bgEnsembleEffort=m_settings->value("FT8BgEnsembleEffort",ENSEMBLE_AUTO).toInt();
  if(m_bgEnsembleEffort<-1 || m_bgEnsembleEffort>ENSEMBLE_MAX_MEMBERS) m_bgEnsembleEffort=ENSEMBLE_AUTO;
  m_ft8BackgroundMargin=m_settings->value("FT8BackgroundMargin",10).toInt();
  m_ft8RXBudget=m_settings->value("FT8RXBudget",27).toInt(); if(!(m_ft8RXBudget>=5 && m_ft8RXBudget<=600)) m_ft8RXBudget=27;   // CE3TSK P8: tenths
  if(m_ft8BackgroundMargin<0 || m_ft8BackgroundMargin>100) m_ft8BackgroundMargin=10;
  m_rxLag=0.0; m_rxLagKnown=false; m_bgLastCut=false; m_bgLastKnown=false;   // CE3TSK: nothing decoded yet
  m_rxPhase=false; m_bgPhase=false; m_bgRan=false; m_bgCut=false; m_bgAbortAsked=false; m_nDecodesRx=0; m_txPeriod=-1;
  setBackgroundActions();
  setDecodeMenuColours();
  if(!(m_ft8Sensitivity>=0 && m_ft8Sensitivity<=2)) m_ft8Sensitivity=0;
  if(m_ft8Sensitivity==0) ui->actionFT8SensMin->setChecked(true);
  else if(m_ft8Sensitivity==1) ui->actionlowFT8thresholds->setChecked(true);
  else if(m_ft8Sensitivity==2) ui->actionFT8subpass->setChecked(true);

  if(m_settings->value("FT8DecoderEarlyStart").toString()!="false" && m_settings->value("FT8DecoderEarlyStart").toString()!="true") 
    ui->actionFT8EarlyStart->setChecked(true);
  else ui->actionFT8EarlyStart->setChecked(m_settings->value("FT8DecoderEarlyStart",false).toBool());

  m_FT8WideDxCallSearch=m_settings->value("FT8WideDXCallSearch",true).toBool();
  ui->actionFT8WidebandDXCallSearch->setChecked(m_FT8WideDxCallSearch);

  ui->actionBypass_text_filters_on_RX_frequency->setChecked(m_settings->value("BypassRXFreqTextFilters",true).toBool());
  ui->actionBypass_all_text_filters->setChecked(m_settings->value("BypassAllTextFilters",true).toBool());
  ui->actionEnable_main_window_popup->setChecked(m_settings->value("EnableMainwindowPopup",false).toBool());
  ui->actionAutoErase->setChecked(m_settings->value("AutoErase",false).toBool());
  ui->actionEraseWindowsAtBandChange->setChecked(m_settings->value("EraseWindowsAtBandChange",true).toBool());
  ui->actionReport_message_priority->setChecked(m_settings->value("ReportMessagePriority",false).toBool());
  /* CE3TSK: a restart already in contest mode forces nothing (the values were forced before the
     restart and persisted) - except a control that a newer build forces than the one that parked:
     Max distance / report priority came later, and Hide FT contest messages and AnsB4 later still, so they are forced here, after they are read. */
  if (m_contest.running && m_uiParkedValid) {
    if (ui->actionMaxDistance->isChecked()) ui->actionMaxDistance->setChecked(false);
    if (ui->actionReport_message_priority->isChecked()) ui->actionReport_message_priority->setChecked(false);
    if (ui->actionHide_FT_contest_messages->isChecked()) ui->actionHide_FT_contest_messages->setChecked(false);
    if (!ui->actionAnswerWorkedB4->isChecked()) ui->actionAnswerWorkedB4->setChecked(true);
  }

  m_ndepth=m_settings->value("NDepth",3).toInt(); if(!(m_ndepth>=1 && m_ndepth<=3)) m_ndepth=3;
  if(m_ndepth==3) ui->actionDeepestDecode->setChecked(true);
  else if(m_ndepth==2) ui->actionMediumDecode->setChecked(true);
  else if(m_ndepth==1) ui->actionQuickDecode->setChecked(true);

  ui->candListSpinBox->setValue(5); // ensure a change is signaled
  if(m_settings->value("NCandidateListThinning").toInt()>=5 && m_settings->value("NCandidateListThinning").toInt()<=100)
    ui->candListSpinBox->setValue(m_settings->value("NCandidateListThinning",100).toInt());
  else ui->candListSpinBox->setValue(100);

  ui->DTCenterSpinBox->setValue(0.1); // ensure a change is signaled
  qint32 nDTcenter=m_settings->value("DTCenterInt",0).toInt();
  if(nDTcenter>-201 && nDTcenter<251) ui->DTCenterSpinBox->setValue(static_cast<double>(nDTcenter/100.));
  else ui->DTCenterSpinBox->setValue(0.0);

  m_nFT8Cycles=m_settings->value("NFT8Cycles",3).toInt(); if(!(m_nFT8Cycles>=3 && m_nFT8Cycles<=9)) m_nFT8Cycles=3;
  switch (m_nFT8Cycles) {
    case 3:
        ui->actionDecFT8cycles3->setChecked(true);
        break;
    case 4:
        ui->actionDecFT8cycles4->setChecked(true);
        break;
    case 5:
        ui->actionDecFT8cycles5->setChecked(true);
        break;
    case 6:
        ui->actionDecFT8cycles6->setChecked(true);
        break;
    case 7:
        ui->actionDecFT8cycles7->setChecked(true);
        break;
    case 8:
        ui->actionDecFT8cycles8->setChecked(true);
        break;
    case 9:
        ui->actionDecFT8cycles9->setChecked(true);
        break;
    default:
       ui->actionDecFT8cycles3->setChecked(true);
  }

  m_nFT8SWLCycles=m_settings->value("NFT8SWLCycles",3).toInt(); if(!(m_nFT8SWLCycles>=3 && m_nFT8SWLCycles<=9)) m_nFT8SWLCycles=3;
  switch (m_nFT8SWLCycles) {
    case 3:
        ui->actionDecFT8SWLcycles3->setChecked(true);
        break;
    case 4:
        ui->actionDecFT8SWLcycles4->setChecked(true);
        break;
    case 5:
        ui->actionDecFT8SWLcycles5->setChecked(true);
        break;
    case 6:
        ui->actionDecFT8SWLcycles6->setChecked(true);
        break;
    case 7:
        ui->actionDecFT8SWLcycles7->setChecked(true);
        break;
    case 8:
        ui->actionDecFT8SWLcycles8->setChecked(true);
        break;
    case 9:
        ui->actionDecFT8SWLcycles9->setChecked(true);
        break;
    default:
       ui->actionDecFT8SWLcycles3->setChecked(true);
  }

  m_nFT8RXfSens=m_settings->value("NFT8QSORXfreqSensitivity",2).toInt(); if(!(m_nFT8RXfSens>=1 && m_nFT8RXfSens<=3)) m_nFT8RXfSens=1;
  if(m_nFT8RXfSens==1) ui->actionRXfLow->setChecked(true);
  else if(m_nFT8RXfSens==2) ui->actionRXfMedium->setChecked(true);
  else if(m_nFT8RXfSens==3) ui->actionRXfHigh->setChecked(true);
  
  m_nFT4depth=m_settings->value("NFT4Depth",3).toInt(); if(!(m_nFT4depth>=1 && m_nFT4depth<=3)) m_nFT4depth=3;
  if(m_nFT4depth==3) ui->actionFT4deep->setChecked(true);
  else if(m_nFT4depth==2) ui->actionFT4medium->setChecked(true);
  else if(m_nFT4depth==1) ui->actionFT4fast->setChecked(true);
  
  m_FilterState=m_settings->value("SwitchFilterOff",0).toInt(); if(!(m_FilterState>=0 && m_FilterState<=2)) m_FilterState=0;
  if(m_FilterState==0) on_actionAutoFilter_toggled(false);
  else if(m_FilterState==1) { ui->actionSwitch_Filter_OFF_at_sending_73->setChecked(true); on_actionSwitch_Filter_OFF_at_sending_73_triggered(true); }
  else if(m_FilterState==2) { ui->actionSwitch_Filter_OFF_at_getting_73->setChecked(true); on_actionSwitch_Filter_OFF_at_getting_73_triggered(true); }

  { int const rxf = (m_settings->value("RxFreq").toInt()>=0 && m_settings->value("RxFreq").toInt()<=5000) ? m_settings->value("RxFreq",1500).toInt() : 1500;
    /* CE3TSK 2026-09-21: S-Hound may already be in effect here (the mode is read above) - the box then follows
       the Fox, and the operator's saved value is what it parks and hands back on the way out */
    if (m_rxParkedValid) m_rxParked = rxf;
    else {
      ui->RxFreqSpinBox->setValue(100); // ensure a change is signaled
      ui->RxFreqSpinBox->setValue(rxf);
    }
  }

  ui->WSPRfreqSpinBox->setValue(1400); // ensure a change is signaled
  if(m_settings->value("WSPRfreq").toInt()>=1400 && m_settings->value("WSPRfreq").toInt()<=1600)
    ui->WSPRfreqSpinBox->setValue(m_settings->value("WSPRfreq",1500).toInt());
  else ui->WSPRfreqSpinBox->setValue(1500);

  ui->TxFreqSpinBox->setValue(100); // ensure a change is signaled
  if(m_settings->value("TxFreq").toInt()>=100 && m_settings->value("TxFreq").toInt()<=5000)
    ui->TxFreqSpinBox->setValue(m_settings->value("TxFreq",1500).toInt());
  else ui->TxFreqSpinBox->setValue(1500);

  m_lastMonitoredFrequency = m_settings->value ("DialFreq",
     QVariant::fromValue<Frequency> (default_frequency)).value<Frequency> ();
  // setup initial value of tx attenuator, range 0...450 (0...45dB attenuation)
  if(m_settings->value("OutAttenuation").toInt()>=0 && m_settings->value("OutAttenuation").toInt()<=450)
    m_outAttenuation = m_settings->value ("OutAttenuation", 225).toInt ();

  int n=m_settings->value("GUItab",0).toInt(); if(!(n>=0 && n<=1)) n=0; ui->tabWidget->setCurrentIndex(n);
  m_messageTab = n;   // CE3TSK 2026-10-20: messageTab ()

  m_lockTxFreq=m_settings->value("LockTxFreq",false).toBool();

  m_skipTx1=m_settings->value("SkipTx1",true).toBool();
  ui->skipTx1->setChecked(m_skipTx1);
  ui->skipGrid->setChecked(m_skipTx1);
  /* CE3TSK 2026-11-07 (TODO.md 3.-231 review): a restart in a contest that forbids Skip Tx1 with it on in the ini - stock JTDX writes this key
     too - would leave it on and greyed for the whole contest. Off through the slot, as entering does; the operator's own value is parked
     already (m_uiParkedValid), and with nothing parked forceContestControls () at the end of readSettings () parks it first */
  if (m_contest.running && m_uiParkedValid && m_contest.forbidsSkipTx1 && m_skipTx1)
    { ui->skipTx1->setChecked (false); on_skipTx1_clicked (false); }

  m_pctx=m_settings->value("PctTx",20).toInt(); if(!(m_pctx>=0 && m_pctx<=100)) m_pctx=20;
  m_dBm=m_settings->value("dBm",37).toInt(); if(!(m_dBm>=-30 && m_dBm<=60)) m_dBm=37;

  m_uploadSpots=m_settings->value("UploadSpots",false).toBool();
  
  ui->band_hopping_group_box->setChecked (m_settings->value ("BandHopping", false).toBool());
  /* CE3TSK 2026-12-03 (TODO.md 3.-346), 2026-12-20 (3.-401, the operator: "let's be compatible to how it behaved
     earlier"): an entry outside the slider's range held to it, as the slider held it - above it the full level on that
     band, below it or no number the lowest (pwrmemory.h) */
  m_pwrBandTxMemory=pwrmemory::held (m_settings->value("pwrBandTxMemory").toHash());
  m_pwrBandTuneMemory=pwrmemory::held (m_settings->value("pwrBandTuneMemory").toHash());

  m_swl=m_settings->value("SWLMode",false).toBool();
  ui->swlButton->setChecked(m_swl);
  
  m_filter=m_settings->value("Filter",false).toBool();
  ui->filterButton->setChecked(m_filter);

  m_agcc=m_settings->value("AGCcompensation",false).toBool();
  ui->AGCcButton->setChecked(m_agcc);
  
  m_hint=m_settings->value("Hint",true).toBool();
  ui->hintButton->setChecked(m_hint);
  
  m_disable_TX_on_73=m_settings->value("73TxDisable",false).toBool();
  ui->actionDisableTx73->setChecked(m_disable_TX_on_73);

  readSequencerSettings ();   /* CE3TSK: whatever the sequencer policy keeps in the ini */


  /* CE3TSK: tooltips on by default - a fresh install shows them, an existing profile keeps
     whatever it saved because the key is then present in the ini. Seeded on the first run so
     the state is written down rather than implied by a default no one can see. */
  if (!m_settings->contains ("ShowMainWindowTooltips")) m_settings->setValue ("ShowMainWindowTooltips", true);
  m_showTooltips=m_settings->value("ShowMainWindowTooltips",true).toBool();
  ui->actionShow_tooltips_main_window->setChecked(m_showTooltips);

  m_colorTxMsgButtons=m_settings->value("ColorTxMessageButtons",true).toBool();
  ui->actionColor_Tx_message_buttons->setChecked(m_colorTxMsgButtons);

  // CE3TSK: ModeButtons is read at the top, before the geometry is restored - see there
  ui->actionBand_buttons->setChecked (m_settings->value ("BandButtons", false).toBool ());   // CE3TSK
  /* CE3TSK 2026-10-20: band hopping - what was ticked (an entry the table does not show now keeps its tick) and how
     often; hopping itself starts off */
  m_hopTicked = m_settings->value ("JTDX_contest/BandHoppingTicked").toStringList ();
  m_hopInterval->setCurrentIndex (1 == m_settings->value ("JTDX_contest/BandHoppingInterval", 2).toInt () ? 0 : 1);
  // Tab 3 shown again when it was at the close; the messages stay those of GUItab's tab (messageTab ())
  if (m_settings->value ("JTDX_contest/BandHoppingTabShown", false).toBool ()) ui->tabWidget->setCurrentWidget (m_hopTab);
  /* CE3TSK: this setChecked is also what applies the narrow floors at start-up - it fires
     on_actionNarrow_controls_toggled, which sets the window minimum, refits the widget limits
     and calls applyPaneFloor (); there is deliberately no second call in the constructor. */
  ui->actionNarrow_controls->setChecked (m_settings->value ("NarrowControls", false).toBool ());
  /* CE3TSK 2026-09-18, review: the splitter position needs no second restore here any more.
     It used to: the constructor restored it while the right pane still carried its natural
     minimum, so a position dragged past that minimum under Narrow controls was clamped on the
     way in and the clamped value was saved again at exit (measured 456/440 in, 441/455 out).
     The narrow state is now applied before that restore, above, so the first one is already
     correct - and restoring again from the toggle would throw away a position the operator is
     looking at. */
  applyButtonRows ();   // CE3TSK: the band row, as read just above

  m_callToClipboard=m_settings->value("CallsignToClipboard",true).toBool();
  ui->actionCallsign_to_clipboard->setChecked(m_callToClipboard);

  m_crossbandHLOptionEnabled=m_settings->value("Crossband160mHL",true).toBool();
  ui->actionCrossband_160m_HL->setChecked(m_crossbandHLOptionEnabled);

  m_autoTx=m_settings->value("QuickCall",true).toBool();
  ui->AutoTxButton->setChecked(m_autoTx);

  m_autoseq=m_settings->value("AutoSequence",true).toBool();
  if (m_autoseq) { clearDXfields(""); enableTab1TXRB(false); }
  ui->AutoSeqButton->setChecked(m_autoseq);
  setAutoSeqButtonStyle(m_autoseq);

  m_spotText=m_settings->value("SpotText","").toString();
  ui->spotLineEdit->setText(m_spotText);

  ui->cbClearCallsign->setChecked (m_settings->value ("ClearWCallAtLog",true).toBool());
  ui->cbClearGrid->setChecked (m_settings->value ("ClearWGridAtLog",true).toBool());
  ui->cbNoOwnCall->setChecked(m_settings->value("NoOwnCallWSPR",false).toBool());

  ui->S_meter_button->setChecked (m_settings->value ("SMeterUnits",true).toBool());

  m_settings->endGroup();
  
  if(m_config.do_snr()) {
    if(ui->S_meter_button->isChecked()) ui->S_meter_button->setText("S0");
    else ui->S_meter_button->setText("dBm");
  }
  else ui->S_meter_button->setText(tr("S meter"));
  ui->S_meter_button->setEnabled(m_config.do_snr());
  reservePowerColumn ();   // CE3TSK 2026-10-26 (3.-211)
  dec_data.params.nstophint=1;
  m_nlasttx=0;
  m_delay=0;
  /* CE3TSK 2026-09-22: S-Hound came into effect above, before the decoding controls were read - so what it parked
     was the controls' defaults and what it applied was overwritten. Park again from what was just read. */
  if (m_decodeParked) {m_decodeParked = false; parkDecodePreset (true);}
  /* CE3TSK 2026-09-26, review: a contest selected with nothing parked (ContestUiParked false) - the
     settings were accepted and the program ended before writing its own, or the ini predates the
     park. Entering the contest parks the operator's controls and a mode it does not allow, then
     forces its own; do that now, with every control read. normalise_saved_mode has already put the
     station in FT8, and without the park the saved mode would be lost for good. */
  if (m_contest.running && !m_uiParkedValid)
    {
      parkContestState (saved_mode);
      forceContestControls ();
    }
}

void MainWindow::setDecodedTextFont (QFont const& font)
{
  ui->decodedTextBrowser->setContentFont (font);
  ui->decodedTextBrowser2->setContentFont (font);
  QFontMetrics fm(font);
  auto style_sheet = "QLabel {" + font_as_stylesheet (font) + '}';
  
  ui->decodedTextLabel->setStyleSheet (ui->decodedTextLabel->styleSheet () + style_sheet);
  ui->decodedTextLabel->setMinimumHeight (fm.height());
  ui->decodedTextLabel->setMaximumHeight (fm.height());
  ui->decodedTextLabel2->setStyleSheet (ui->decodedTextLabel2->styleSheet () + style_sheet);
  ui->decodedTextLabel2->setMinimumHeight (fm.height());
  ui->decodedTextLabel2->setMaximumHeight (fm.height());
  fitDecodeLabels ();   // CE3TSK: rich text in a CJK language needs more than the metric
  updateGeometry ();
}

void MainWindow::setStopHSym()
{
  m_hsymStop=179;
  if(m_mode=="FT8") {
    if(m_swl) m_hsymStop = 51;
    /* CE3TSK: a SuperFox ends 13.4 s into the slot plus its DT. The early start's 48 blocks stop
       at 13.8 s, 49 at 14.1 s, which keeps a Fox that is 0.7 s late whole. A transmission that
       DECODES takes the receiver 0.02-0.07 s, so the later start costs that reply nothing. It is
       not the whole truth about timing: a slot with nothing to decode takes 0.2-0.6 s, and one in
       which FT8 energy near the sync tone sends it through all its dither steps takes about 2 s
       (measured, SUPERFOX_PLAN.md A8 and A8g) - a Fox found only late in that search is reported
       after 15.0 s, and the reply then starts late, as after any late decode. */
    else if(ft8EarlyStartInEffect ()) m_hsymStop = 48;
    else m_hsymStop=49;
  }
  else if(m_mode=="FT4") m_hsymStop=21;
  else if(m_mode=="FT2") m_hsymStop=22;   // CE3TSK: 22*1728 = 38016 samples of a 45000-sample period
  else if(m_mode=="Q65") m_hsymStop=q65::hsym_stop (m_q65TR, m_q65Eme);   // CE3TSK 2026-12-01: by the period (q65mode.h, WSJT-X's fixStop ())
  else if(m_mode=="JTTY") m_hsymStop=jtty::hsym_stop;   // CE3TSK 2026-12-07: WSJT-X's - and before the line below, which asks by "JT"
  else if(m_mode.startsWith("JT") or m_mode=="T10") { m_hsymStop=173; if(m_config.decode_at_52s()) m_hsymStop=179; }
  else if(m_mode.startsWith ("WSPR")) m_hsymStop=396;
}

// init labUTC clock stylesheet at SW start and operation
void MainWindow::setClockStyle(bool reset)
{
  QDateTime t = m_jtdxtime->currentDateTimeUtc2();
  QString minute = t.time().toString("mm");
  QString second = t.time().toString("ss");
  QString secms = t.time().toString("ss.zzz");
  secms.remove(2,1); int ft4int = secms.toInt()/7500;
  int ft2int = secms.toInt()/3750;   // CE3TSK: FT2's period index inside the minute, 0..15

  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144's period is the operator's - 5, 10, 15 or 30 s - and the clock
     takes one colour for the first period of each pair and the other for the second, at the start and at every
     refresh alike (modetiming.h's clock_refresh_due asks every five seconds) */
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65's period is the operator's too - 15 to 300 s, so its number is
     counted in the day, not in the minute - and the clock's colour is the period's the same way */
  if(m_mode=="Q65") {
    int const period = (t.time().msecsSinceStartOfDay()/1000)/qMax(1,m_q65TR);
    if(period%2==0) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
    else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
    m_start=false;
    return;
  }
  if(m_mode=="MSK144") {
    int const period = secms.toInt()/(1000*qMax(1,m_mskTR));
    if(period%2==0) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
    else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
    m_start=false;
    return;
  }

  if(m_start || reset) {
    if(m_mode.startsWith("FT")) {
      if(m_mode=="FT8") {
		int isecond = second.toInt();
		if((isecond >= 0 &&  isecond < 15) || (isecond >= 30 &&  isecond < 45)) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
        else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
      }
      else if(m_mode=="FT2") {   // CE3TSK: the same alternation, at FT2's rate
        if(ft2int%2==0) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
        else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
      }
      else if(m_mode=="FT4") {
        if(ft4int==0 || ft4int==2 || ft4int==4 || ft4int==6) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
        else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
      }
    }
    else if(!m_mode.startsWith ("WSPR")) {
      if((minute.toInt())%2==0)	ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
      else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
    }

    if(m_mode.startsWith ("WSPR")) {
      ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
      ui->TxMinuteButton->setText("N/A");
      ui->TxMinuteButton->setStyleSheet(QString("background: %1").arg(Radio::convert_dark("#d2d2d2",m_useDarkStyle))); 
    }
    m_start=false;
  }
  else {
    if(m_mode=="FT8") {
      if(second=="00" || second=="30") ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
	  else if(second=="15" || second=="45") ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
	}
    else if(m_mode=="FT4") {
        if(ft4int==0 || ft4int==2 || ft4int==4 || ft4int==6) ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
        else ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
    }
	else if((m_mode.startsWith("JT") || m_mode=="T10") && second=="00") {
		if((minute.toInt())%2==0) {
			ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color : %2").arg(Radio::convert_dark("#96ffff",m_useDarkStyle),Radio::convert_dark("#1400b1",m_useDarkStyle)));
        } else {
			ui->labUTC->setStyleSheet(QString("font-size: 18pt;background: %1;color: %2").arg(Radio::convert_dark("#ffff96",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
        }
    }
  }
}

void MainWindow::setAutoSeqButtonStyle(bool checked) {
  if(checked) {
    if(m_singleshot) { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#0000ff",m_useDarkStyle),Radio::convert_dark("#00ff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle))); }
    else { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#00ff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle))); }
  } else {
    if(m_singleshot) {
      if(messages_77bit (m_mode)) { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#0000ff",m_useDarkStyle),Radio::convert_dark("#ffbbbb",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
      else { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#0000ff",m_useDarkStyle),Radio::convert_dark("#e0e0e0",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }}
    else { 
      if(messages_77bit (m_mode)) { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffbbbb",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
	  else { ui->AutoSeqButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#e0e0e0",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
    }
  }
}

// set text on TX even/odd minute button
void MainWindow::setMinButton()
{
  if(!m_mode.startsWith ("WSPR")) {
	if(m_txFirst) {
	  if(m_mode.startsWith("FT")) {
		if(m_mode=="FT8") ui->TxMinuteButton->setText("TX 00/30");
		else if(m_mode=="FT2") ui->TxMinuteButton->setText("TX 0.0");   // CE3TSK: FT2's periods start every 3.75 s
		else ui->TxMinuteButton->setText("TX 00");
      }
      else if(m_mode=="MSK144") ui->TxMinuteButton->setText("TX 1st");   // CE3TSK 2026-11-17: the first period of each pair, whatever its length
      else if(m_mode=="Q65") ui->TxMinuteButton->setText("TX 1st");      // CE3TSK 2026-12-01: the same - its period is 15 to 300 s
      else ui->TxMinuteButton->setText(tr("TX Even"));
      ui->TxMinuteButton->setStyleSheet(QString("QPushButton {background: %1}").arg(Radio::convert_dark("#96ffff",m_useDarkStyle)));
    } else {
	  if(m_mode.startsWith("FT")) {
		if(m_mode=="FT8") ui->TxMinuteButton->setText("TX 15/45");
        else if(m_mode=="FT2") ui->TxMinuteButton->setText("TX 3.75");   // CE3TSK
        else ui->TxMinuteButton->setText("TX 7.5");
      } 
      else if(m_mode=="MSK144") ui->TxMinuteButton->setText("TX 2nd");   // CE3TSK 2026-11-17
      else if(m_mode=="Q65") ui->TxMinuteButton->setText("TX 2nd");      // CE3TSK 2026-12-01
      else ui->TxMinuteButton->setText(tr("TX Odd"));
      ui->TxMinuteButton->setStyleSheet(QString("QPushButton {background: %1}").arg(Radio::convert_dark("#ffff96",m_useDarkStyle)));
    }
  } 
  else {
	ui->TxMinuteButton->setText("N/A");
	ui->TxMinuteButton->setStyleSheet(QString("QPushButton {background: %1}").arg(Radio::convert_dark("#bebebe",m_useDarkStyle)));
  }
}

void MainWindow::autoStopTx(QString reason)
{
//prevent AF RX frequency jumps since QSO is finished and prevent unexpected Halt Tx in autologging mode
//  if(m_config.clear_DX () || m_config.autolog()) clearDX ();
  if(m_enableTx || m_transmitting || m_btxok || g_iptt==1) haltTx(reason);
//prevent any possible sequence breaking with this callsign at the next QSO attempt
  if(m_skipTx1 && reason.endsWith ("counter triggered ") && (m_ntx==2 || m_QSOProgress==REPORT)) m_qsoHistory.remove(m_hisCall);
//prevent AF RX frequency jumps since QSO is finished and prevent unexpected Halt Tx in autologging mode
  if((m_config.clear_DX () || m_config.autolog()) && !m_hisCall.isEmpty() && !m_houndMode) clearDX (" cleared from autoStopTx()");
}

void MainWindow::writeHaltTxEvent(QString reason)
{
  bool haltTrans=false;
  if(!m_transmitting && g_iptt==1) haltTrans=true;
  if(m_config.write_decoded_debug()) {
    QFile f;
    if (openAllTxt (f)) {
       QTextStream out(&f);
       if(m_transmitting) {
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
              << "  Halt Tx triggered at TX: " << reason << qSetRealNumberPrecision (12) << (m_freqNominal / 1.e6)
              << " MHz  " << m_modeTx
              << ":  " << txShown () <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

       } else {
          if(!haltTrans) {
             out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
                 << "  Halt Tx triggered at RX: " << reason <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          } else {			  
             out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
                 << "  Halt Tx triggered at transition from RX to TX: " << reason <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          }
       }
       f.close();
    }
  }
}

//-------------------------------------------------------------- dataSink()
void MainWindow::dataSink(qint64 frames)
{
  static float s[NSMAX];
  static int ihsym=0;
  static int ihsymlast=52;
  static int nlostaudio=0;
  static int trmin;
  static int npts8;
  static float px=0.0;
  static float df3;
  static QDateTime last {m_jtdxtime->currentDateTimeUtc2().addSecs(-300)};
  static bool lastdelayed {false};

  if(m_diskData) dec_data.params.ndiskdat=1; else dec_data.params.ndiskdat=0;

  // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144 is decoded window by window as the audio arrives - no symbol
  // spectra, no decode at the period's end, no jtdxjt9
  if(m_mode=="MSK144") { m_delay=0; mskSink (frames); return; }   // (step 1b) and no start delay of another mode's is kept
  if(m_mode=="JTTY") jttyTick ();   // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the dial, and where the receiver looks

// Get power, spectrum, and ihsym
  trmin=m_TRperiod/60.0;
  int k (frames);
  decode_range (m_mode.startsWith ("FT"), m_decodeBandwidth, m_wideGraph->nStartFreq (), m_wideGraph->Fmax (),   // CE3TSK
               dec_data.params.nfa, dec_data.params.nfb);
  int nsps=m_nsps;
  symspec_(&dec_data,&k,&trmin,&nsps,&px,s,&df3,&ihsym,&npts8);
  if(m_mode=="WSPR-2") wspr_downsample_(dec_data.d2,&k);
  if(ihsym <=0) return;
//  printf("%s(%0.1f) dataSink %s %d %d\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),last.toString("hh:mm:ss.zzz").toStdString().c_str(),ihsym,k);
  QString t;
  t = QString::asprintf(" Rx noise: %5.1f ",px);
  ui->signal_meter_widget->setValue(px); // Update thermometer
  if(m_monitoring || m_diskData) {
    m_wideGraph->dataSink2(s,df3,ihsym,m_diskData);
  }
  setStopHSym();
  if(ihsym==3*m_hsymStop/4) m_dialFreqRxWSPR=m_freqNominal;
  int nhsymEStopFT8 = m_hsymStop;
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65 has no decode moved by a late start - a period Monitor came on in
     does not reach its last block and is not decoded, as in WSJT-X; what a delay left standing does is 14d 1 of
     MSK144_PLAN.md */
  if(m_diskData || m_mode.startsWith("WSPR") || m_mode=="Q65") m_delay=0;

// let Win users to decode some intervals if some frames were dropped in system audio
//#if defined(Q_OS_WIN)
  if(!m_diskData && m_mode=="FT8") {
    if(ihsym==1) nlostaudio=52-ihsymlast;
    ihsymlast=ihsym;
    if(nlostaudio > 0) {
//printf("%s lost audio blocks %d \n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss").toStdString().c_str(),nlostaudio);
      quint64 timedelta = m_jtdxtime->currentMSecsSinceEpoch2() - m_mslastMon;
      if(timedelta > 14990) {
        if(nlostaudio < 3) setBandLabelColour ("#ffff00");
        else setBandLabelColour ("#ff8000");
        ui->label_6->setText(tr("lost audio ")+QString::number(nlostaudio));
        if(m_config.write_decoded_debug()) writeToALLTXT("Lost audio blocks: " + QString::number(nlostaudio));
      }
      else setBandLabelColour ("#fdedc5");
      nlostaudio=0; m_lostaudio=true;
    }
    if(!m_diskData && m_mode=="FT8" && ihsym>45 && ihsym<nhsymEStopFT8 && m_delay==0) {
      QDateTime now1 {m_jtdxtime->currentDateTimeUtc2 ()};
      quint64 n1=now1.toMSecsSinceEpoch()%15000;
      if(n1>14735) {
        /* CE3TSK: the stop block itself, not a second copy of setStopHSym ()'s table. The copy said
           48 for early start while SuperFox mode stops at 49 whatever that option says, so after lost
           audio the forced 48 never equalled the stop value and the Fox's slot went undecoded. */
        ihsym=nhsymEStopFT8;
      } 
    }
  }
//#endif

  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY has no period to decode at its end - its receiver reads the audio
     as it arrives, in a thread of its own (jttyreceiver.h). The waterfall above is all this function does in the
     mode. It ends here because the mode's name begins with the "JT" the 60 s modes are asked by below. */
  if(m_mode=="JTTY") { m_delay=0; return; }

  int ihsymdelay=0;
  if(m_delay > 0) ihsymdelay=delay_blocks(m_delay,m_nsps)+ihsym;   // CE3TSK: modetiming.h
//cycling approximately once per 269..301 milliseconds
  if((m_mode=="FT8" && m_delay==0 && ihsym == nhsymEStopFT8)
     || (m_mode=="FT8" && m_delay > 0 && ihsymdelay >= nhsymEStopFT8)
     || (m_mode=="FT4" && m_delay==0 && ihsym == m_hsymStop)
     || (m_mode=="FT4" && m_delay > 0 && ihsymdelay >= m_hsymStop)
     || (m_mode=="FT2" && m_delay==0 && ihsym == m_hsymStop)          // CE3TSK
     || (m_mode=="FT2" && m_delay > 0 && ihsymdelay >= m_hsymStop)
     || ((m_mode.startsWith("JT") || m_mode=="T10") && m_delay==0 && ihsym == m_hsymStop)
     || ((m_mode.startsWith("JT") || m_mode=="T10") && m_delay > 0 && ihsymdelay >= m_hsymStop)
     || (m_mode=="Q65" && ihsym == m_hsymStop)          // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a)
     || (m_mode.startsWith("WSPR") && ihsym == m_hsymStop)) {
    QDateTime now = m_jtdxtime->currentDateTimeUtc2 ();
//prevent dupe decoding
    if(lastdelayed && !m_modeChanged) {
      if(m_mode=="FT8" && last.secsTo(now)<12) { lastdelayed=false; return; }
      else if(m_mode=="FT4" && last.secsTo(now)<6) { lastdelayed=false; return; }
      /* CE3TSK: FT2's guard is half a period, 1.9 s, and it has to be counted in milliseconds -
         secsTo () truncates, so a 3.75 s period cannot be guarded with whole seconds. */
      else if(m_mode=="FT2" && last.msecsTo(now)<1900) { lastdelayed=false; return; }
      else if(m_mode=="Q65") { }   // CE3TSK 2026-12-01: no delayed decode in this mode, and its periods begin at 15 s
      else if(!m_mode.startsWith("FT") && !m_mode.startsWith("WSPR") && last.secsTo(now)<46) { lastdelayed=false; return; }
      lastdelayed=false;
    }
    if(m_delay>0) lastdelayed=true;

    if( m_dialFreqRxWSPR==0) m_dialFreqRxWSPR=m_freqNominal;
    m_dataAvailable=true;
    dec_data.params.npts8=(ihsym*m_nsps)/16;
    dec_data.params.newdat=1;
    dec_data.params.nagain=0;
    dec_data.params.nagainfil=0;	
    dec_data.params.nzhsym=m_hsymStop;
//    m_dateTime = now.toString ("yyyy-MMM-dd hh:mm");

    if(!m_decoderBusy && m_mode.left(4)!="WSPR") { //Start decoder
      // CE3TSK P7: the decode of a period in which we transmitted is skipped while the TX
      // background is enabled, so the background runs on through our TX period (decodebudget.h)
      int const thisPeriod = period_index_of_trigger (0.001 * (m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000), m_TRperiod);
      if(skip_own_tx_decode (m_diskData, (m_mode=="FT8" && m_bgEnabled) || (m_mode=="FT4" && m_ft4BgEnabled)
                             || (m_mode=="FT2" && m_ft2Recipe.bgon), m_txPeriod, thisPeriod)) {   // item 80: FT4 too; step 5: FT2 too
        last=now;
        if(m_config.write_decoded_debug()) writeToALLTXT("Decode skipped: own TX period, TX background running");
        // what the empty decode's <DecodeFinished> used to do for this period: the sequencer's
        // pass (it runs after every period, transmitted or not) and the wav-kill timer (in
        // "save decoded" mode the period's file goes, nothing was decoded)
        m_bDecoded=false; killFileTimer.start (750.0*m_TRperiod);
        if (m_autoseq && !m_manualDecode) process_Auto();
      } else {
      last=now; decode(); 
      if(!m_lostaudio) { setBandLabelColour ("#fdedc5"); ui->label_6->setText(tr("Band")); }
      }
    }
    m_delay=0;

    if(!m_diskData && (m_saveWav!=0 || m_mode.mid (0,4) == "WSPR")) { //Save unless "Save None"
      if(m_mode.startsWith("FT")) {
        int n=fmod(double(now.time().second()),m_TRperiod);
        if(n<(m_TRperiod/2)) n=n+m_TRperiod;
        auto const& period_start=now.addSecs(-n);
        m_fnameWE=m_config.save_directory().absoluteFilePath (period_start.toString("yyMMdd_hhmmss"));
      } else if(m_mode=="Q65") {
        // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): the period's start, with seconds below a minute (q65mode.h) - the
        // rule below divides by the period's minutes, which a period of 15 or 30 s has none of
        m_fnameWE=m_config.save_directory().absoluteFilePath (q65::recording_name (now, m_q65TR));
      } else {
        auto const& period_start = now.addSecs (-(now.time ().minute () % (int(m_TRperiod) / 60)) * 60);
        m_fnameWE=m_config.save_directory ().absoluteFilePath (period_start.toString ("yyMMdd_hhmm"));
      }
      m_fileToSave.clear ();
      int samples=m_TRperiod*12000;
      if(m_mode=="FT4") samples=21*3456;
      if(m_mode=="FT2") samples=22*1728;   // CE3TSK: what the decoder is given, as FT4's line does
      // the following is potential a threading hazard - not a good
      // idea to pass pointer to be processed in another thread
      if (m_mode=="Q65") { if ((m_saveWav==2 || m_saveWav==1) && !m_fnameWE.isEmpty ()) q65SaveRecording (now); }   // CE3TSK 2026-12-01: from a copy
      else if ((m_saveWav==2 || m_saveWav==1 || m_mode.mid (0,4) == "WSPR") && !m_fnameWE.isEmpty ())
         m_saveWAVWatcher.setFuture (QtConcurrent::run (std::bind (&MainWindow::save_wave_file,
             this, m_fnameWE, &dec_data.d2[0], samples, m_config.my_callsign(),
             m_config.my_grid(), m_mode, m_freqNominal, m_hisCall, m_hisGrid,m_jtdxtime)));

      if (m_mode.mid (0,4) == "WSPR") {
        QString c2name_string {m_fnameWE + ".c2"};
        int len1=c2name_string.length();
        char c2name[80];
        strcpy(c2name,c2name_string.toLatin1 ().constData ());
        int nsec=120;
        int nbfo=1500;
        double f0m1500=m_freqNominal/1000000.0 + nbfo - 1500;
        int err = savec2_(c2name,&nsec,&f0m1500,len1);
        if (err!=0) JTDXMessageBox::warning_message (this, "", tr ("Error saving c2 file"), c2name);
      }
    }

    if(m_mode.left(4)=="WSPR" && !m_decoderBusy) {
      m_decoderBusy = true;
      QString t2,cmnd,depth_string;
      double f0m1500=m_dialFreqRxWSPR/1000000.0;   // + 0.000001*(m_BFO - 1500);
      t2 = QString::asprintf(" -f %.6f ",f0m1500);
      if(m_ndepth==1) depth_string=" -qB "; //2 pass w subtract, no Block detection, no shift jittering
      if(m_ndepth==2) depth_string=" -B ";  //2 pass w subtract, no Block detection
      if(m_ndepth==3) depth_string=" -C 5000 -o 4";   //2 pass w subtract, Block detection and OSD.

      if(m_diskData) {
        cmnd='"' + m_appDir + '"' + "/wsprd_jtdx " + depth_string + " -a \"" +
            QDir::toNativeSeparators(m_dataDir.absolutePath()) + "\" \"" + m_path + "\"";
      } else {
        cmnd='"' + m_appDir + '"' + "/wsprd_jtdx " + depth_string + " -a \"" +
            QDir::toNativeSeparators(m_dataDir.absolutePath()) + "\" " +
            t2 + '"' + m_fnameWE + ".wav\"";
      }
      QString t3=cmnd;
      int i1=cmnd.indexOf("/wsprd_jtdx ");
//      cmnd=t3.left(i1+7) + t3.mid(i1+7);
      cmnd=t3.mid(0,i1+7) + t3.mid(i1+7);
      if(ui) ui->DecodeButton->setChecked (true);
      p1.start(QDir::toNativeSeparators(cmnd));
      statusUpdate ();
    }
    m_rxDone=true;
  }
}

QString MainWindow::save_wave_file (QString const& name, short const * data, int samples,
        QString const& my_callsign, QString const& my_grid, QString const& mode,
        Frequency frequency, QString const& his_call, QString const& his_grid,JTDXDateTime * jtdxtime) const
{
  //
  // This member function runs in a thread and should not access
  // members that may be changed in the GUI thread or any other thread
  // without suitable synchronization.
  //
  QAudioFormat format;
  format.setCodec ("audio/pcm");
  format.setSampleRate (12000);
  format.setChannelCount (1);
  format.setSampleSize (16);   /* the native depth again since 2026-09-03, AUDIO_DEPTH_PLAN.md */
  format.setSampleType (QAudioFormat::SignedInt);
  auto source = QString {"%1, %2"}.arg (my_callsign).arg (my_grid);
  auto comment = QString {"Mode=%1%2, Freq=%3%4"}
     .arg (mode)
     .arg (QString {mode.contains ('J') && !mode.contains ('+')
           ? QString {", Sub Mode="} + QChar {'A' + 0}
         : QString {}})
        .arg (Radio::frequency_MHz_string (frequency))
     .arg (QString {!mode.startsWith ("WSPR") ? QString {", DXCall=%1, DXGrid=%2"}
         .arg (his_call)
         .arg (his_grid).toLocal8Bit () : ""});

  BWFFile::InfoDictionary list_info {
      {{{'I','S','R','C'}}, source.toLocal8Bit ()},
      {{{'I','S','F','T'}}, program_title (revision ()).simplified ().toLocal8Bit ()},
      {{{'I','C','R','D'}}, jtdxtime->currentDateTime2 ()
                          .toString ("yyyy-MM-ddTHH:mm:ss.zzzZ").toLocal8Bit ()},
      {{{'I','C','M','T'}}, comment.toLocal8Bit ()},
  };
  BWFFile wav {format, name + ".wav", list_info};
  if (!wav.open (BWFFile::WriteOnly)
      || 0 > wav.write (reinterpret_cast<char const *> (data)
                        , sizeof (short) * samples))
    {
      return wav.errorString ();
    }
  return QString {};
}

void MainWindow::showSoundInError(const QString& errorMsg) { JTDXMessageBox::critical_message(this, "", tr("Error in SoundInput"), errorMsg); }
void MainWindow::showSoundOutError(const QString& errorMsg) { JTDXMessageBox::critical_message(this, "", tr("Error in SoundOutput"), errorMsg); }

/* CE3TSK 2026-12-08 (the operator: "do 1 and 2 as recommended"; JTTY_PLAN.md 8h): how long the sound output's own
   start took - for every transmission of every mode, and for Tune - as a debug line in ALL.TXT. In the test
   sandbox a start sometimes takes one to two seconds: the PTT is up, the sequencer on time, and nothing is on the
   output yet. Whether the station's own audio does the same nobody knows - no test may use its codec. This line
   tells, in ordinary operation, with "Write debug to ALL.TXT" on. (The line is filed when the start has ended:
   its own time of day is the start's end.) */
void MainWindow::audioOutputStarted (qint64 ms)
{
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Audio output started in %1 ms"}.arg (ms));
}
void MainWindow::showStatusMessage(const QString& statusMsg) { statusBar()->showMessage(statusMsg); }


void MainWindow::on_actionSettings_triggered()               //Setup Dialog
{
  // things that might change that we need know about
  m_strictdirCQ = m_config.strictdirCQ ();
  m_callsign = m_config.my_callsign ();
  m_useDarkStyle = m_config.useDarkStyle(); setDecodeMenuColours();
  m_grid = m_config.my_grid();
  m_callNotif = m_config.callNotif();
  m_gridNotif = m_config.gridNotif();
  m_countryNameTranslated = m_config.countryNameTranslated();
  m_timeFrom = m_config.timeFrom();
  bool spot_to_dxsummit = m_config.spot_to_dxsummit();

  if (QDialog::Accepted == m_config.exec ()) {
      /* CE3TSK 2026-10-20 (review 3.-155 2, 10): what Settings OK does - the mode put back (runModeSlot () below), its
         QSY, a TCI restart's Monitor off and on - is the program's, not the operator taking over: hopping goes on, and
         its next due minute asks whether it still may (a scheduler switched on, the rig gone) */
      band_hopping::OwnChange const own {m_ownChange};
      if(m_config.write_decoded_debug()) writeToALLTXT("Configuration settings change accepted");
      Eqsl->resume (); Eqsl->send_now ();   // (3.-294) a login corrected, the box ticked: what waits for eQSL goes
      ui->decodedTextBrowser->setConfiguration (&m_config);
      ui->decodedTextBrowser2->setConfiguration (&m_config);
      refreshSpecialOp (); /* CE3TSK: before anything below reads m_contest */
      if (m_receptionMap) m_receptionMap->setOwnLocator (m_config.my_grid_full ());   // CE3TSK 2026-11-16 (TODO.md 3.-260): our place on the map
      if (m_config.useDarkStyle() != m_useDarkStyle) {
        darkStyleChanged ();
        if(m_config.write_decoded_debug()) writeToALLTXT("Both windows cleared, triggered by dark style change");
      }
      if(m_config.my_callsign () != m_callsign) {
        m_bMyCallStd=stdCall(m_config.my_callsign ());
        if(!m_config.my_callsign().isEmpty()) toggle_skipTx1();
        m_myCallCompound=(!m_config.my_callsign().isEmpty() && m_config.my_callsign().contains("/")); // && !m_config.my_callsign().endsWith("/P") && !m_config.my_callsign().endsWith("/R"));
        if(!m_config.my_callsign().isEmpty()) {
          if(m_bMyCallStd) {
            if(!ui->skipTx1->isEnabled() && !contestHoldsSkipTx1 ()) { ui->skipTx1->setEnabled(true); ui->skipGrid->setEnabled(true); }   /* CE3TSK */
          } else {
            if(m_skipTx1) { m_skipTx1=false; ui->skipTx1->setChecked(false); ui->skipGrid->setChecked(false); }
            ui->skipTx1->setEnabled(false); ui->skipGrid->setEnabled(false);
          }
        }
        m_baseCall = Radio::base_callsign (m_config.my_callsign ());
        ui->genStdMsgsPushButton->click ();
        m_lastloggedtime=m_jtdxtime->currentDateTimeUtc2().addSecs(-7*int(m_TRperiod));
        m_lastloggedcall.clear(); setLastLogdLabel();
        morse_(const_cast<char *> (m_config.my_callsign ().toLatin1().constData())
               , const_cast<int *> (icw)
               , &m_ncw
               , m_config.my_callsign ().length());
      }

      /* CE3TSK: WW Digi contest - the station grid is the exchange, so a grid change must
         rebuild the messages. The callsign branch above is the only other place that does
         it, so without this, blanking the grid would leave valid looking messages in place
         until something else happened to regenerate them.
         CE3TSK 2026-10-14 (review 3.-79): in every activity - outside WW Digi a grid changed here regenerated nothing
         either (stock): "CQ K1ABC FN42" stayed in Tx6 after FN43 was given, and a grid given at last left Tx6 empty
         until the CQ button or the like. (Review 3.-81: through regenerateForGrid (), which keeps the rest as it was,
         and only when the four characters the messages carry changed.) */
      if(m_config.my_grid ().left (4) != m_grid.left (4)) regenerateForGrid ();

      on_dxGridEntry_textChanged (m_hisGrid); // recalculate distances in case of units change
      enable_DXCC_entity ();  // sets text window proportions and (re)inits the logbook
      /* CE3TSK 2026-11-22 (TODO.md 3.-280): a token, key or My Call saved that did not fetch a confirmations file, or did: the
         windows read the files anew, as after a download (enable_DXCC_entity () has when My Call changed) */
      if (m_config.confirmations_files () != m_confirmedFiles) {
        m_confirmedInitNeeded = true;
        if (!m_monitoring && !m_transmitting) initLogIfNeeded ();
      }

      if(m_config.spot_to_psk_reporter ()) {
        pskSetLocal (ui->bandComboBox->currentText ());
      }
      bool was_monitoring = m_monitoring;
      if (m_monitoring && (m_config.restart_tci () || m_tci != (m_config.tci_audio() && m_config.is_tci()))) on_monitorButton_clicked (false);
      if (!(m_config.tci_audio() && m_config.is_tci())) {
        //here computer soundcard
        if((m_config.restart_audio_input () || m_tci) && !m_config.audio_input_device ().isNull ()) {
          Q_EMIT startAudioInputStream (m_config.audio_input_device (), m_rx_audio_buffer_frames, m_detector,
                                        m_downSampleFactor, m_config.audio_input_channel ());
        }

        if((m_config.restart_audio_output () || m_tci) && !m_config.audio_output_device ().isNull ()) {
          Q_EMIT initializeAudioOutputStream (m_config.audio_output_device (),
             AudioDevice::Mono == m_config.audio_output_channel () ? 1 : 2, m_tx_audio_buffer_frames);
          if(m_transmitting || g_iptt==1) {
  //           ui->stopTxButton->click (); // halt any transmission
             settingsOkPause (true);       // halt Tx and switch off EnableTx button (CE3TSK: Wait and Reply's eight periods run on)
             ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffff76",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
             TxAgainTimer.start(2000);
           }
        }
        if (m_tci) {
          Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_XIT);
          m_modulator->setPeriod(m_TRperiod);
          m_detector->setPeriod(m_TRperiod);
        }
      } else {
        if(m_transmitting || g_iptt==1) {
//           ui->stopTxButton->click (); // halt any transmission
           settingsOkPause (true);       // halt Tx and switch off EnableTx button (CE3TSK: Wait and Reply's eight periods run on)
           ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffff76",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
           TxAgainTimer.start(2000);
         }
        
        Q_EMIT m_config.transceiver_period(double(NTMAX));
        Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_XIT);
        Q_EMIT m_config.transceiver_period(m_TRperiod);
      }

      if (was_monitoring && (m_config.restart_tci () || m_tci != (m_config.tci_audio() && m_config.is_tci())) && !m_monitoring && !m_transmitting && g_iptt!=1 ) {
        m_tci = m_config.tci_audio() && m_config.is_tci();
        on_monitorButton_clicked (true);
      } else m_tci = m_config.tci_audio() && m_config.is_tci();
 
      displayDialFrequency ();

      runModeSlot (m_mode);   // CE3TSK 2026-09-26: modeTable ()
      /* CE3TSK 2026-10-20 (review 3.-155 8): Tab 3 offers the rows of the station's region, every mode - a region changed
         here re-filters the band selector, whose signals bring the rebuild only when the rows of the mode shown change
         (in FT2, whose rows are all regions', none do) */
      rebuildHopList ();

	  m_config.transceiver_online ();
	  m_wideGraph->setTopJT65(m_config.ntopfreq65());
	  setXIT (ui->TxFreqSpinBox->value ());
      update_watchdog_label ();
      waitReplyRepaint ();   // CE3TSK 2026-10-21: Wait and Reply switched on or off - Enable Tx yellow or not
      waitCallCheck ();      // a contest activity chosen ends Wait and Call
      if(m_mode != "WSPR-2" && spot_to_dxsummit != m_config.spot_to_dxsummit()) {
         m_dxCallHidden=false;   // CE3TSK
         if(m_config.spot_to_dxsummit() ) { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#c4c4ff",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
         else { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#aabec8",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
      }
      if(!m_config.do_snr()) ui->S_meter_button->setText(tr("S meter"));
      ui->S_meter_button->setEnabled(m_config.do_snr());
      if(!m_config.do_pwr()) {ui->PWRlabel->setText(tr("Pwr")); ui->SWRlabel->setText(""); ui->SWRlabel->setStyleSheet (""); m_swrTripped = false; m_swrShown = 0;}
      reservePowerColumn ();   // CE3TSK 2026-10-26 (3.-211)
      on_spotLineEdit_textChanged(ui->spotLineEdit->text());
      ui->bandComboBox->setCurrentText (m_config.bands ()->find (m_freqNominal));
  }
}

void MainWindow::on_filterButton_clicked (bool checked)
{
  if(checked) { m_filter=true; m_wideGraph->setFilter(m_filter); }
  else { dec_data.params.nagainfil=0; m_filter=false; m_wideGraph->setFilter(m_filter); }
  if(m_config.write_decoded_debug()) {
    QString filter = m_filter ? "  Filter button is switched on" : "  Filter button is switched off";
    writeToALLTXT(filter);
  }
}

void MainWindow::toggle_filter() { ui->filterButton->click(); }
void MainWindow::escapeHalt() { haltTx("TX halted via Escape button from widegraph "); waitReplyHold (); }   // CE3TSK: hold
void MainWindow::filter_on() { if(!m_filter) ui->filterButton->click(); }
void MainWindow::on_swlButton_clicked (bool checked) { if(checked) m_swl=true; else m_swl=false; }
void MainWindow::on_AGCcButton_clicked(bool checked) { if(checked) m_agcc=true; else m_agcc=false; }
void MainWindow::on_hintButton_clicked (bool checked) { m_hint=checked; }
void MainWindow::on_HoundButton_clicked (bool checked) { ui->actionEnable_hound_mode->setChecked(checked);}

void MainWindow::on_AutoTxButton_clicked (bool checked)
{
  m_autoTx = checked;
  if(checked) ui->AutoTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#00ff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
  else if(m_autoseq) ui->AutoTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffbbbb",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
  else ui->AutoTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#e0e0e0",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
}

void MainWindow::on_AutoSeqButton_clicked (bool checked)
{
  m_autoseq = checked;
  waitReplyRepaint ();   // CE3TSK 2026-10-21: Wait and Reply needs AutoSeq - Enable Tx yellow or not
  waitCallCheck ();      // and Wait and Call ends without it
  if (checked) {
    m_wasAutoSeq=false; //in case of toggling AutoSeq button by user
//txrb button selection by user can brake AutoSeq, disable all txrb buttons
    enableTab1TXRB(false);
    if(messageTab ()==1) {
      on_rbGenMsg_clicked(true);
      ui->rbGenMsg->setChecked(true);
    }
    if(!m_autoTx) ui->AutoTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffbbbb",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
  } else {
    enableTab1TXRB(true);
	if(!m_autoTx) ui->AutoTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#e0e0e0",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
  }
  setAutoSeqButtonStyle(m_autoseq);
}

void MainWindow::on_monitorButton_clicked (bool checked)
{
  if (!checked && hopping () && !m_ownChange) stopHopping (hopRefusalText (band_hopping::Refusal::MonitorOff));   // CE3TSK 2026-10-20
  if (!m_transmitting)
    {
      auto prior = m_monitoring;
      m_monitoroff = !checked;
      monitor (checked);
      if (!checked) initLogIfNeeded ();   // CE3TSK

      if (checked && !prior)
        {
          if (m_config.monitor_last_used ())
            {
              // put rig back where it was when last in control
              m_freqNominal = m_lastMonitoredFrequency;
              m_freqTxNominal = m_freqNominal;
              highlightBandButton ();   // CE3TSK
              setRig ();
              setXIT (ui->TxFreqSpinBox->value ());
            }
        }

      //Get Configuration in/out of strict split and mode checking
      Q_EMIT m_config.sync_transceiver (true, checked);
    }
  else
    {
      ui->monitorButton->setChecked (false); // disallow
    }
}

void MainWindow::monitorForTx (bool state)
{
  m_mskOwnTx = true;
  monitor (state);
  m_mskOwnTx = false;
}

void MainWindow::monitor (bool state)
{
  ui->monitorButton->setChecked (state);
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): Monitor off - the operator's, a recording's, or our own transmission's
     (monitorForTx ()): JTTY's reception ends here, and the messages still growing are closed as "reception ended".
     The next audio after Monitor is on again begins another (Detector.hpp). */
  if (!state && m_jttyOn) Q_EMIT jttyEnd (m_mskOwnTx ? jtty::reason_transmission : jtty::reason_monitor_stopped);
  if (m_jttyTx) m_jttyTx->setMonitoring (state);   // (step 2a) for the lamp
  /* CE3TSK 2026-11-17: MSK144's windows still waiting are of what was received before - a new run.
     2026-11-18 (the review 3.-270 P1): not for our own transmission (monitorForTx ()). The period that was being
     received ends where the transmission begins, and what the decoder has not yet returned of it - its last lines,
     its end with the sequencer's pass - is still to come and is taken, late if need be, as jtdxjt9's lines and its
     <DecodeFinished> are in the other modes. A new run passed all of it over: no pass, the flags of the period left
     set, and the partner's next message was not acted on. Nothing at the transmission's end: the period was closed
     at its start. */
  if (m_mskOwnTx && m_mskActive)
    {
      /* (2026-12-16, MSK144_PLAN.md 23m) no second look of addition D any more: D looks in the period itself, its
         windows between the first look's (Msk144Decoder::secondWindow ()) */
      if (!state) mskClosePeriod ();
    }
  else mskNewRun ();
  if (state) {
    m_diskData = false;	// no longer reading WAV files
    m_wideGraph->setCqOrigin (static_cast<qint64> (m_freqNominal), m_mode, false);   // (3.-250's review) a recording's CQ calls hidden
    if (!m_monitoring) {
      m_mslastMon=m_jtdxtime->currentMSecsSinceEpoch2();
      if (m_tci) Q_EMIT m_config.transceiver_audio(true);
      else Q_EMIT resumeAudioInputStream ();
      QDateTime  currentTime = m_jtdxtime->currentDateTimeUtc2 (); // decode part of interval
      QString curtime=currentTime.toString("ss.zzz");
      curtime.remove(2,1); curtime.remove(3,2);
      int curdsec = curtime.toInt();
      if(m_addtx==-1) m_addtx=2; else if(m_addtx==-2) m_addtx=4; else m_addtx=0; // no delay for manual triggering Monitor button
      /* CE3TSK: one implementation for every mode (modetiming.h). The remainder has to be taken
         in milliseconds: FT2's period is 37.5 tenths, so tenths cannot express it. */
      qint64 const msmin=currentTime.time().second()*1000 + currentTime.time().msec();
      if(m_mode == "FT8") {
         curdsec=period_position_tenths(msmin,tr_period_of(m_mode)); if(curdsec > 0 && curdsec < 90) m_delay=curdsec+m_addtx; else m_delay = 0;
      }
      else if(m_mode == "FT4") {
         curdsec=period_position_tenths(msmin,tr_period_of(m_mode)); if(curdsec > 0 && curdsec < 40) m_delay=curdsec+m_addtx; else m_delay = 0;
      }
      else if(m_mode == "FT2") {
         curdsec=period_position_tenths(msmin,tr_period_of(m_mode)); if(curdsec > 0 && curdsec < 20) m_delay=curdsec+m_addtx; else m_delay = 0;
      }
      /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): MSK144 has no decode at a period's end to move - its windows are
         decoded as they come, and how late the audio began is msk144::late_start_s ()'s. Left to the rule below, a
         delay of up to 35 s stood until the mode was left, and FT8 then decoded at its first block (reproduced:
         tools/ui-check/msk144rx.sh types the band at second 16-28 of the minute) */
      else if(m_mode == "MSK144") m_delay = 0;
      else if(m_mode == "Q65") m_delay = 0;   // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): no decode moved by a late start (dataSink)
      else if(m_mode == "JTTY") m_delay = 0;  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1): nor in JTTY, which has no decode at a period's end
	  else if(!m_mode.startsWith("WSPR")) {
         if(curdsec > 0 && curdsec < 350) m_delay=curdsec+m_addtx; else m_delay = 0; // 2 second processing delay
      }
      m_addtx=0;
    }
  } else {
    if (m_tci) Q_EMIT m_config.transceiver_audio(false);
    else Q_EMIT suspendAudioInputStream ();
  }
  m_monitoring = state;
  if(m_monitoring && m_txbColorSet) { resetTxMsgBtnColor(); m_txbColorSet=false; }
}

void MainWindow::on_actionAbout_triggered() { CAboutDlg {this, m_useDarkStyle}.exec (); } //Display "About"

void MainWindow::on_enableTxButton_clicked (bool checked)
{
  /* CE3TSK 2026-10-23 (TODO.md 3.-195, atutune.h): not on for 6 s after a right click on Tune asked the radio to tune its
     antenna tuner (WSJT-X: not while its Tune button shows "Tuning"). The operator's ways come through the button's clicked
     signal - its click and key, a double click's QuickCall, a UDP client's Reply - and are held; the Wait features call
     here directly and are not: their state follows their own change */
  if (checked && sender () == ui->enableTxButton
      && atu_tune::holdsEnableTx (m_atuTuneClock.isValid (), m_atuTuneClock.isValid () ? m_atuTuneClock.elapsed () : -1))
    {
      ui->enableTxButton->setChecked (false);
      statusBar ()->showMessage (tr ("Enable Tx stays off for %1 s after a right click on Tune, while the radio's antenna tuner works")
                                 .arg (atu_tune::enableTxHoldMs / 1000), 10000);
      if (m_config.write_decoded_debug ()) writeToALLTXT ("Enable Tx held: a right click on Tune asked the radio's antenna tuner");
      return;
    }
  // CE3TSK 2026-10-20: every way to Enable Tx comes here - hopping stops (bandhopping.h)
  if (checked && hopping ()) stopHopping (hopRefusalText (band_hopping::Refusal::EnableTx));
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md steps 1 and 2a): Enable Tx is the period modes' switch - it lets the sequencer
     transmit in its periods. JTTY has none: its transmitter is turned on and off by hand, with F9. Every way to
     Enable Tx comes here; the operator's hand on it has stopped the hopping, as in every mode. */
  if (checked && m_mode == "JTTY")
    {
      ui->enableTxButton->setChecked (false);
      statusBar ()->showMessage (tr ("In JTTY the transmitter is turned on and off with F9"), 10000);
      return;
    }
  // CE3TSK 2026-10-21: and Wait and Reply's eight periods end (WSJT-X: stopWRTimer), and Enable Tx on ends a hold
  m_waitReplyTimer.stop ();
  if (checked) m_waitReplyHeld.clear ();
  // CE3TSK 2026-10-21: Wait and Call (waitcall.h) ends with any change of Enable Tx not its own - which Enable Tx follows
  {
    wait_call::Event e {wait_call::Kind::EnableTx};
    e.own = m_waitCallOwn;
    e.checked = checked;
    e.enableTx = m_enableTx;
    waitCallDo (wait_call::step (m_waitCall, e));
  }
  if(m_enableTx && !checked && m_curMsgTx.startsWith(m_hisCall+" ")) m_lasthint=true;
  if(checked && m_lasthint) m_lasthint=false;
  m_enableTx = checked;
  statusUpdate ();
  if(m_mode.left(4)=="WSPR")  {
    QPalette palette {ui->sbTxPercent->palette ()};
    if(m_enableTx or m_pctx==0) { palette.setColor(QPalette::Base,Qt::white); }
    else { palette.setColor(QPalette::Base,Qt::yellow); }
    ui->sbTxPercent->setPalette(palette);
  }
  if(m_enableTx) {
	 setEnableTxButtonStyle ();
  } else {
// sync TX variables 
     if(!m_transmitting) { m_bTxTime=false; m_tx_when_ready=false; m_restart=false; m_txNext=false; }
	 setEnableTxButtonStyle ();
  }
}

/* CE3TSK 2026-09-22: Help > Check for updates - and a click on the update icon (UpdateChecker.hpp) */
void MainWindow::on_actionCheck_for_updates_triggered ()
{
  m_updateChecker->check (false);
}

/* CE3TSK 2026-09-22: the update icon - two arrows chasing each other round a circle, in the Ko-fi cup's colours
   (contrib/support_cup_*.png: #3a4658 on the light style, #e8eaee on the dark one), phase 0 the full colour and 1 a
   mid tone towards the menu bar's background */
// one slow breath: 0 (the full colour) to 1 (the mid tone) and back in 2.4 s
qreal MainWindow::updatePulsePhase () const
{
  return 0.5 - 0.5 * qCos (2.0 * M_PI * (m_updatePulseClock.elapsed () % 2400) / 2400.0);
}

void MainWindow::paintUpdateIcon (qreal phase)
{
  if (!m_updateButton) return;
  QColor const full {m_useDarkStyle ? "#e8eaee" : "#3a4658"};
  QColor const faint {m_useDarkStyle ? "#6b7585" : "#aab2bd"};
  QColor const c {int (full.red () + (faint.red () - full.red ()) * phase),
                  int (full.green () + (faint.green () - full.green ()) * phase),
                  int (full.blue () + (faint.blue () - full.blue ()) * phase)};
  qreal const dpr = devicePixelRatioF ();
  QPixmap pm {QSize {28, 28} * dpr};
  pm.setDevicePixelRatio (dpr);
  pm.fill (Qt::transparent);
  QPainter p {&pm};
  p.setRenderHint (QPainter::Antialiasing);
  QPen pen {c, 2.6, Qt::SolidLine, Qt::RoundCap};
  p.setPen (pen);
  QRectF const r {9.5, 5.5, 17.0, 17.0};   // drawn towards the cup's side of its square
  // two arcs of about 130 degrees each, with a gap before each arrow head
  p.drawArc (r, 30 * 16, 125 * 16);
  p.drawArc (r, 210 * 16, 125 * 16);
  p.setPen (Qt::NoPen);
  p.setBrush (c);
  auto head = [&p, &r] (qreal deg) {
      qreal const a = qDegreesToRadians (deg);
      QPointF const centre = r.center ();
      qreal const rad = r.width () / 2.0;
      QPointF const tip {centre.x () + rad * qCos (a), centre.y () - rad * qSin (a)};
      QPointF const tangent {qSin (a), qCos (a)};          // the direction of travel (clockwise on screen)
      QPointF const normal {qCos (a), -qSin (a)};
      QPainterPath path;
      path.moveTo (tip + tangent * 4.2);
      path.lineTo (tip - tangent * 1.6 + normal * 3.6);
      path.lineTo (tip - tangent * 1.6 - normal * 3.6);
      path.closeSubpath ();
      p.drawPath (path);
    };
  head (30);    // the end of each arc, pointing on round the circle
  head (210);
  p.end ();
  m_updateButton->setIcon (QIcon {pm});
}

void MainWindow::showUpdateNewer (QString const& latest, QString const& changelog, QString const& page)
{
  QDialog dialog {this};
  dialog.setWindowTitle (tr ("Check for updates"));
  auto * layout = new QVBoxLayout {&dialog};
  auto * headline = new QLabel {tr ("A new version of JTDX_contest is available: %1").arg (latest), &dialog};
  QFont bold = headline->font (); bold.setBold (true); headline->setFont (bold);
  layout->addWidget (headline);
  layout->addWidget (new QLabel {tr ("You are running %1.").arg (version (true)), &dialog});
  if (!changelog.isEmpty ())
    {
      layout->addWidget (new QLabel {tr ("What is new:"), &dialog});
      auto * text = new QPlainTextEdit {changelog, &dialog};
      text->setReadOnly (true);
      text->setMinimumSize (480, 220);
      layout->addWidget (text);
    }
  auto * buttons = new QDialogButtonBox {&dialog};
  auto * open = buttons->addButton (tr ("Open download page"), QDialogButtonBox::AcceptRole);
  buttons->addButton (QDialogButtonBox::Close);
  open->setDefault (true);
  connect (buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  connect (buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
  layout->addWidget (buttons);
  if (QDialog::Accepted == dialog.exec ()) QDesktopServices::openUrl (QUrl {page});   // UpdateChecker: https:// only
}

void MainWindow::enableTx_mode (bool state) { ui->enableTxButton->setChecked (state); on_enableTxButton_clicked (state); }
void MainWindow::enableTxButton_off () { enableTx_mode (false); }

void MainWindow::keyPressEvent( QKeyEvent *e )                //keyPressEvent
{
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): Esc in JTTY cancels what is being sent and clears the Tx box - and
     then is the operator's Halt Tx as in every mode, below */
  if (Qt::Key_Escape == e->key () && m_mode == "JTTY" && m_jttyTx) m_jttyTx->escape ();
  int n;
  switch(e->key())
    {
    case Qt::Key_D:
      if(!m_decoderBusy && m_mode != "WSPR-2") {
         if(e->modifiers() & Qt::ShiftModifier) {
            dec_data.params.newdat=0;
            dec_data.params.nagain=0;
            decode();
            return;
         }
         if(e->modifiers() & Qt::AltModifier) {
            dec_data.params.newdat=0;
            dec_data.params.nagainfil=1;
            decode();
            return;
         }
      }
      break;
    case Qt::Key_A:
      if((e->modifiers() & Qt::AltModifier) && (e->modifiers() & Qt::ControlModifier)) {
        ui->wantedCall->clear();
        return;
      }
      break;
    case Qt::Key_F2:	  
      if(!m_menus) QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));
      return;
    case Qt::Key_F4:
      clearDX (" F4 key pressed");
      ui->dxCallEntry->setFocus();
      return;
    case Qt::Key_F6:
      if(e->modifiers() & Qt::ShiftModifier) { on_actionDecode_remaining_files_in_directory_triggered(); return; }
      else { if(!m_menus) on_actionOpen_next_in_directory_triggered(); }
      return;
    case Qt::Key_F7:	  
      if(!m_menus) on_actionOpen_wsjtx_log_adi_triggered();
      return;
      break;
    case Qt::Key_F11:
      n=11;
      if(e->modifiers() & Qt::ControlModifier) n+=100;
      bumpFqso(n);
      return;
    case Qt::Key_F12:
      n=12;
      if(e->modifiers() & Qt::ControlModifier) n+=100;
      bumpFqso(n);
      return;
    case Qt::Key_E:
      if(e->modifiers() & Qt::ShiftModifier) {
        if(setTxFirst (false, true)) setMinButton();   // CE3TSK: refused in S-Hound
        return;
      }
      if(e->modifiers() & Qt::ControlModifier) {
        if(setTxFirst (true, true)) setMinButton();
        return;
      }
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        ui->EraseButton->click();
        return;
      }
      break;
    case Qt::Key_F:
      if(e->modifiers() & Qt::ControlModifier) {
        // CE3TSK 2026-10-20 (review 3.-155 7): the message tab shown first - with Tab 3 in front the field was cleared out
        // of sight and could not take the focus
        if (ui->tabWidget->currentWidget () == m_hopTab) ui->tabWidget->setCurrentIndex (messageTab ());
        if (ui->tabWidget->currentWidget () == m_q65Page || ui->tabWidget->currentWidget () == m_mskPage) ui->tabWidget->setCurrentIndex (messageTab ());   // CE3TSK 2026-12-28: nor page "Q" or "M"
        if(messageTab ()==0) { ui->tx5->clearEditText(); ui->tx5->setFocus(); }
        else { ui->freeTextMsg->clearEditText(); ui->freeTextMsg->setFocus(); }
        return;
      }
      if(e->modifiers() & Qt::AltModifier) {
        if(m_bypassAllFilters) { ui->actionBypass_all_text_filters->setChecked(false); m_bypassAllFilters=false; } 
        else { ui->actionBypass_all_text_filters->setChecked(true); m_bypassAllFilters=true; }
      }
      break;
    case Qt::Key_G:
      if(e->modifiers() & Qt::AltModifier) {
        genStdMsgs(m_rpt);
        return;
      }
      break;
    case Qt::Key_H:
      if(e->modifiers() & Qt::AltModifier) {
        on_stopTxButton_clicked();
        waitReplyHold ();   // CE3TSK 2026-10-21: the operator's Halt Tx
        return;
      }
      break;
    case Qt::Key_L:
      if(e->modifiers() & Qt::ControlModifier) {
        lookup();
        genStdMsgs(m_rpt);
        return;
      }
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        lookup();
        return;
      }
      break;
    case Qt::Key_O:
      if(!m_menus && e->modifiers() & Qt::ControlModifier) {
        QTimer::singleShot (0, this, SLOT (on_actionOpen_triggered()));
        return;
      }
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        ui->DecodeButton->click();
        return;
      }
      break;
    case Qt::Key_W:   // CE3TSK 2026-10-21: Wait and Call's Ctrl+W - the action's shortcut is dead while the menus are hidden
      if(!m_menus && e->modifiers() & Qt::ControlModifier) {
        ui->actionWait_and_Call->toggle ();
        return;
      }
      break;
    case Qt::Key_V:
      if(e->modifiers() & Qt::AltModifier) {
        m_fileToSave=m_fnameWE;
        return;
      }
      break;
    case Qt::Key_Z:
      if(e->modifiers() & Qt::AltModifier) {
        ui->filterButton->click();
        return;
      }
      break;
    /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): F9 is JTTY's PTT, on and off */
    case Qt::Key_F9:
      // (the review) once for a key held down: the keyboard's repeat would turn it off and on thirty times a second
      if (m_mode == "JTTY" && m_jttyTx) { if (!e->isAutoRepeat ()) jttyKey (!m_jttyTx->armed ()); return; }
      break;
    case Qt::Key_Escape:
      haltTx("TX halted via Escape button ");
      waitReplyHold ();   // CE3TSK 2026-10-21: the operator's Halt Tx
      break;
    /* CE3TSK 2026-09-26, review: through the actions and their gates, so the keys obey the Mode
       menu's transmit gate - calling the slots switched FT8/FT4 under a running transmission */
    case Qt::Key_B:
      if(e->modifiers() & Qt::AltModifier) {
        trigger_if_enabled (ui->actionFT8);
        return;
      }
      break;
    case Qt::Key_C:
      if(e->modifiers() & Qt::AltModifier) {
        trigger_if_enabled (ui->actionFT4);
        return;
      }
      break;
    case Qt::Key_M:
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        ui->monitorButton->click();
        return;
      }
      break;
    case Qt::Key_N:
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        ui->enableTxButton->click();
        return;
      }
      break;
    case Qt::Key_S:
      if(e->modifiers() & Qt::AltModifier && m_lang=="ru_RU") {
        ui->stopButton->click();
        return;
      }
      break;
    }

  QMainWindow::keyPressEvent (e);
}

void MainWindow::bumpFqso(int n)                                 //bumpFqso()
{
  int i;
  bool ctrl = (n>=100);
  n=n%100;
  i=ui->RxFreqSpinBox->value ();
  if(n==11) i--;
  if(n==12) i++;
  if (ui->RxFreqSpinBox->isEnabled ())
    {
      ui->RxFreqSpinBox->setValue (i);
    }
  if(ctrl and m_mode.left(4)=="WSPR") {
    ui->WSPRfreqSpinBox->setValue(i);
  } else {
    if(ctrl && ui->TxFreqSpinBox->isEnabled ()) {
      ui->TxFreqSpinBox->setValue (i);
    }
  }
}

void MainWindow::displayDialFrequency ()
{
  static bool startup=true;
  Frequency dial_frequency {m_rigState.ptt () && m_rigState.split () ?
      m_rigState.tx_frequency () : m_rigState.frequency ()};
  if(m_monitoroff && m_config.rig_name()=="None") dial_frequency=m_freqNominal;
  if (dialWheelHolding ()) dial_frequency = m_dialWheelTarget;   // CE3TSK: the wheel's target, not the rig's older report
  /* CE3TSK 2026-10-16 (TODO 3.-115): during a split transmission a band changed at the rig shows on one dial - "Fake It"'s
     one VFO, reported as the Tx dial, or "Rig" split's receive VFO - while the other stays on the old band; the dial that
     left the last band is judged (rigreport.h (d)) */
  bool const splitTx {m_rigState.ptt () && m_rigState.split () && !dialWheelHolding ()};
  auto const rxBand = m_config.bands ()->find (m_rigState.frequency ());
  if (rig_report::receiveDialJudged (splitTx, m_config.bands ()->find (dial_frequency), rxBand, m_lastBand))
    dial_frequency = m_rigState.frequency ();
  // lookup band
  auto const& band_name = m_config.bands ()->find (dial_frequency);
//  printf("last band %s curband %s band %s freq %lld\n",m_lastBand.toStdString().c_str(),ui->bandComboBox->currentText().toStdString().c_str(),band_name.toStdString().c_str(),dial_frequency);
  /* CE3TSK 2026-10-15 (TODO 3.-107, item 9 (a) of the review 3.-104): what the report means is rigreport.h's decision - a
     report of another band within 3 s of the program's own band change is that change's echo (two quick band clicks
     made two band changes "at the rig" of the late reports), and nothing at all is done with it, the last band
     included: a rig that stays on another band is taken as changed once the 3 s are over. */
  auto const report = rig_report::decide (band_name, m_lastBand, ui->bandComboBox->currentText (),
                                          m_ownBandClock.isValid () ? m_ownBandClock.elapsed () : -1);
  if(report == rig_report::Action::Show || report == rig_report::Action::Changed) {
    // only change this when necessary as we get called a lot and it
    // would trash any user input to the band combo box line edit
    if(report == rig_report::Action::Changed) { // handle loss of the poll response from transceiver where dial_frequency==0
      // CE3TSK 2026-10-20: a band changed at the rig - the operator's, a hop's own QSY reports back as its echo
      if (hopping ()) stopHopping (tr ("the band or mode was changed"));
      if(m_autoEraseBC && !startup) { // option: erase both windows if band is changed
        ui->decodedTextBrowser->clear(); ui->decodedTextBrowser2->clear();
        clearDX (" cleared, triggered by erase both windows option upon band change from transceiver");
      }
      m_qsoHistory.init();
      /* CE3TSK 2026-10-15 (TODO 3.-93): a band changed AT THE RIG is taken as one changed here (band_changed ()): Enable
         Tx off and a transmission halted - the QSO under way was on the other band, and stock JTDX 2.2.160 switches it
         off too; the spots queued sent now, and the decodes of the period the change fell into not spotted - their
         audio is partly the old band's, and they would go out under the new band's frequency; and the decoder told,
         as it is for a band chosen here: it empties its hash and hint memories (the old band's messages would be
         offered as hints for minutes) and blanks the audio from before the change. (Not tied to `startup` below: that
         stays true until the first band change of the session, whenever it comes - the rig's first report never gets
         here, m_lastBand is still empty then - and at a real start each step is idle anyway.) */
      /* CE3TSK 2026-10-16 (TODO 3.-113, the review 3.-111 G4): the band changed at the rig is the latest word - a QSY held
         back for the PTT (rigreport.h (c)) is dropped, or stopTx2 () sent it once the halt below lowered the PTT and
         undid the change at the rig (a hold outlives the 3 s echo window in WSPR, which a band click does not halt) */
      m_pendingQsy.drop ();
      /* CE3TSK 2026-10-16 (TODO 3.-115): seen on the Tx dial of a "Fake It" transmission, the receive dial the program
         holds is still the old band's - the moved dial is taken now, before the halt, or the PTT's drop and the return
         to receive put the rig back there; nothing goes to the rig while keyed (rigreport.h (d)). "Fake It" alone
         (3.-117): under "Rig" split it is the Tx VFO moved, and taking it retuned the receive VFO while keyed */
      if (rig_report::adoptMovedDial (splitTx, m_config.split_emulated (), rxBand, band_name)) {
        m_freqNominal = dial_frequency;
        Q_EMIT m_config.transceiver_frequency (m_freqNominal);
      }
      /* CE3TSK 2026-10-20 (review 3.-155 1): this band is now the one the program knows it is on - band_changed ()'s 1 MHz
         test reads it. Kept from the program's own last QSY, a QSY back to that band (a hop, a band button) was no band
         change to it: the band selector stayed on the band of the rig, and 3 s later the program took its own QSY for
         one made at the rig - hopping stopped, Enable Tx off, the decoder blanked the period. Reproduced on ef13c002 */
      m_lastDisplayFreq = dial_frequency;
      if(m_transmitting || g_iptt==1) haltTx("band changed at the rig ");
      enableTx_mode (false);
      waitCallCheck (band_name);   // CE3TSK 2026-10-21 (3.-180, the review 3.-179 7): Wait and Call waiting ends too
      stationSyncCheck (band_name);   // CE3TSK 2026-10-23: and a station sync (stationsync.h)
      psk_Reporter->sendReport ();
      m_okToPost = false;
      // CE3TSK 2026-10-15 (3.-107, item 9 (b)): not on m_rigOk - the first report after a reconnect comes before the rig
      // is marked online (handle_transceiver_update ()), and that one is the band change
      if(rig_report::tellDecoder (m_transmitting, m_config.rig_name ())) {
        m_bandChanged=true;
        int const nsec=(m_jtdxtime->currentMSecsSinceEpoch2() % 86400000)/1000;
        // CE3TSK 2026-12-01: the period of MSK144 and of Q65 is the operator's (band_changed () asks the same way)
        m_nsecBandChanged=fmod(double(nsec),m_mode=="MSK144" ? double(m_mskTR) : m_mode=="Q65" ? double(m_q65TR) : tr_period_of(m_mode));
      }
      if(m_config.write_decoded_debug()) {
        QString text = startup ? "program startup, m_lastBand: " : "QSO history initialized by band change from transceiver, m_lastBand: ";
        writeToALLTXT(text + m_lastBand + ", current band: " + band_name + ", dial_frequency: " + QString::number(dial_frequency) + ", TX VFO frequency: " + 
        QString::number(m_rigState.tx_frequency ()) + ", RX VFO frequency: " + QString::number(m_rigState.frequency ()));
      }
      // Set the attenuation value if options are checked
      QString curBand;
      if (m_config.pwrBandTxMemory() && !m_tune) {
          if (m_mode == "JT9+JT65" && m_modeTx == "JT65") { curBand = band_name+m_modeTx; }
          else { curBand = band_name+m_mode; }
          if (m_pwrBandTxMemory.contains(curBand)) { m_PwrBandSetOK = false; ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt()); m_PwrBandSetOK = true;/* printf("set power from freq %s %s %d\n",m_lastBand.toStdString().c_str(),curBand.toStdString().c_str(),m_pwrBandTxMemory[curBand].toInt());*/}
          else if (m_outAttenuationRestored) { m_pwrBandTxMemory[curBand] = ui->outAttenuation->value(); }   /* CE3TSK: only record a band once the slider holds a real value, never the .ui default */
      }
      startup=false;
    }
    ui->bandComboBox->setCurrentText (band_name);
    m_wideGraph->setRxBand (band_name);
    /* CE3TSK 2026-11-18 (the review 3.-270 P4): MSK144's T/R period is the band's - of a band changed at the rig too,
       which does not come through band_changed (): the old band's period stayed */
    if (!band_name.isEmpty ()) mskBandPeriod (band_name);
    q65BandMode (band_name);   // CE3TSK 2026-12-04: and Q65's period and sub-mode are the band's
  }
  if(report != rig_report::Action::Echo) m_lastBand = band_name;
  // search working frequencies for one we are within 10kHz of (1 Mhz of on VHF and up)
  bool valid {false};
  quint64 min_offset {99999999};
  for (auto const& item : *m_config.frequencies ())
    {
      // we need to do specific checks for above and below here to
      // ensure that we can use unsigned Radio::Frequency since we
      // potentially use the full 64-bit unsigned range.
      auto const& working_frequency = item.frequency_;
      auto const& offset = dial_frequency > working_frequency ?
        dial_frequency - working_frequency :
        working_frequency - dial_frequency;
      if (offset < min_offset) {
        min_offset = offset;
      }
    }
  if (min_offset < 10000u) {
    valid = true;
  }
  if (valid) ui->labDialFreq->setStyleSheet(QString("QLabel {font-family: MS Shell Dlg 2;font-size: 18pt;background: %1;color: %2;}").arg(Radio::convert_dark("#e1e1e1",m_useDarkStyle),Radio::convert_dark("#0000ff",m_useDarkStyle)));
  else ui->labDialFreq->setStyleSheet(QString("QLabel {font-family: MS Shell Dlg 2;font-size: 18pt;background: %1;color: %2;}").arg(Radio::convert_dark("#ff0000",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));   // CE3TSK: blue on the red alarm ground measured 2.15:1, black is 5.25:1
  ui->labDialFreq->setText (Radio::pretty_frequency_MHz_string (dial_frequency));

  static bool first_freq {true};
  static Frequency first_value {145000000};
  if(((first_freq && dial_frequency!=0 && dial_frequency!=145000000) || (first_value != m_lastDialFreq)) && m_mode=="FT8") {
    first_value = m_lastDialFreq;
    if(first_freq) dial_frequency = m_freqNominal;
    bool commonFT8b=false;
    for(long unsigned int i=0; i < sizeof (m_ft8Freq) / sizeof (m_ft8Freq[0]); i++) {
      int kHzdiff=dial_frequency/1000 - m_ft8Freq[i];
      if(kHzdiff > -2 && kHzdiff < 3) { commonFT8b=true; break; }
    }
    m_commonFT8b=commonFT8b; first_freq=false;
    if (m_houndMode) {
    houndTxControl (true, true);   // CE3TSK: warns and switches Hound off, or derives the TX frequency control
      applySuperFoxMode ();   // CE3TSK: a SuperFox keeps the frequency control off
    }
  }
}

/* CE3TSK: widgets coloured by what they show as well as by the style - the rig lamp by the last rig
   event, the "Band" label by lost audio or clock drift, the mode label by the mode, the DX call
   field after a logged QSO, the Enable Tx, Hound and DX Call buttons by their state. Their colour is
   set through these, which remember it, so styleChanged () can paint the same state again after a
   style switch; before, they kept the old style's colours until their state next changed. */
void MainWindow::setRigLamp (QString const& colour)
{
  m_rigLampColour = colour;
  ui->readFreq->setStyleSheet(ui->readFreq->styleSheet().left(230)+QString("background: %1;\n color: %2;\n}").arg(Radio::convert_dark(colour,m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
}

void MainWindow::setBandLabelColour (QString const& colour)
{
  m_bandLabelColour = colour;
  // CE3TSK 2026-10-23 (stationsync.h, decision 5): light blue while a station sync lasts - its text stays the average DT's
  QString const shown {station_sync::on (m_stationSync) ? QString {"#66ccff"} : colour};
  ui->label_6->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark(shown,m_useDarkStyle)));
}

void MainWindow::setModeLabelStyle (QString const& mode)
{
  QString colour {"#6699ff"};   // FT8
  if (mode == "JT9") colour = "#ff99cc";
  else if (mode == "T10") colour = "#aaffff";
  else if (mode == "FT4") colour = "#a99ee2";
  else if (mode == "FT2") colour = "#ffacda";   // CE3TSK
  else if (mode == "MSK144") colour = "#ff6666";   // CE3TSK 2026-11-17: WSJT-X's
  else if (mode == "Q65") colour = "#99ff33";      // CE3TSK 2026-12-01: WSJT-X's
  else if (mode == "JTTY") colour = "#ffcc99";     // CE3TSK 2026-12-07: this program's - WSJT-X gives the mode's label none
  else if (mode == "JT65") colour = "#66ff66";
  else if (mode == "JT9+JT65") colour = "#ffff66";
  else if (mode == "WSPR-2") colour = "#ff66ff";
  mode_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark(colour,m_useDarkStyle)));
}

void MainWindow::setDxCallEntryColour (QString const& background)
{
  m_dxCallEntryColour = background;
  ui->dxCallEntry->setStyleSheet(QString("QLineEdit {color: %1; background: %2}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark(background,m_useDarkStyle)));
}

void MainWindow::setEnableTxButtonStyle ()
{
  /* CE3TSK 2026-10-21: yellow while Wait and Reply may switch it on (waitReplyArmed ()), as WSJT-X's; the dark style's
     yellow is Radio.cpp's table's */
  if(!m_enableTx && waitReplyArmed ()) ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffff00",m_useDarkStyle),Radio::convert_dark("#adadad",m_useDarkStyle)));
  else if(m_enableTx) ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ff3c3c",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
  else ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#dcdcdc",m_useDarkStyle),Radio::convert_dark("#adadad",m_useDarkStyle)));
  /* CE3TSK 2026-10-21: orange while Wait and Call waits, or listens for his answer to the sixth call (3.-180) - over Wait
     and Reply's yellow, which it leaves armed; the dark style's orange is Radio.cpp's table's */
  if(!m_enableTx && wait_call::may_switch_on (m_waitCall.state)) ui->enableTxButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 63px;padding: 0px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffa500",m_useDarkStyle),Radio::convert_dark("#adadad",m_useDarkStyle)));
}

/* CE3TSK 2026-10-21: Wait and Reply (waitreply.h, WAIT_AND_REPLY_PLAN.md) - whether it may switch Enable Tx on now */
bool MainWindow::waitReplyArmed () const
{
  wait_reply::State s;
  s.setting = m_config.wait_and_reply ();
  /* (TODO.md 3.-175, the review 3.-174 2) Settings OK's pause - TxAgain () switches Enable Tx on again 2 s after it cut a
     transmission - is the program's, not the operator's Enable Tx off: a line from him inside it fired, and TxAgain ()
     then ended the eight periods it had started */
  s.enableTx = m_enableTx || TxAgainTimer.isActive ();
  s.autoseq = m_autoseq;
  s.mode = m_mode;
  s.hisCall = m_hisCall;
  s.held = m_waitReplyHeld;
  return wait_reply::armed (s);
}

// Enable Tx painted again after a change armed () reads - but not in the two seconds after Settings OK cut a transmission
// short (TxAgainTimer): its #ffff76 stays until TxAgain () switches Enable Tx on again, as before Wait and Reply (review
// 3.-171, 1: the mode slot Settings OK runs repainted it grey)
void MainWindow::waitReplyRepaint ()
{
  if (!TxAgainTimer.isActive ()) setEnableTxButtonStyle ();
}

// a decoded line (readFromStdout ()): the DX call's message to us switches Enable Tx on, in the period after his line's -
// as a double click on the line sets it - with the Tx watchdog started afresh, for eight periods
void MainWindow::waitReplyLine (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late)
{
  bool const lineTxFirst = pick_step::tx_first_for_line (lineSeconds, m_TRperiod);
  wait_reply::Line l;
  l.toUs = toUs;
  l.fromHim = fromHim;
  l.manualDecode = m_manualDecode;
  l.late = late;
  l.replay = m_diskData && !replayAsLive ();   // (3.-180) a recording's line keys nothing
  l.msg = msg;
  l.hound = m_houndMode;
  l.secondPeriod = lineTxFirst;
  if (!wait_reply::fires (waitReplyArmed (), l)) return;
  if (pick_step::period_change (m_txFirst, lineTxFirst, false) && setTxFirst (lineTxFirst, true)) setMinButton ();   // refused in S-Hound
  txwatchdog (false);
  enableTx_mode (true);
  m_waitReplyTimer.start (wait_reply::cap_ms (m_TRperiod));   // after enableTx_mode (), which stops it
  if (m_config.write_decoded_debug ()) writeToALLTXT ("Wait and Reply: " + m_hisCall + " called us, Enable Tx on for 8 periods");
}

// the operator's Halt Tx or Stop: no Wait and Reply for this DX call until it changes or Enable Tx is switched on (WSJT-X
// holds nothing - there the DX's next message switches Enable Tx on again)
void MainWindow::waitReplyHold ()
{
  waitCallEnd ("Halt Tx or Stop");   // CE3TSK 2026-10-21: and Wait and Call ends (waitcall.h)
  m_waitReplyTimer.stop ();
  m_waitReplyHeld = m_hisCall;
  waitReplyRepaint ();
}

// eight periods after Wait and Reply switched Enable Tx on (WSJT-X: stopWRTimeout): off, as the button does it - a
// transmission under way ends normally. His next message to us switches it on again.
void MainWindow::waitReplyTimeout ()
{
  /* (TODO.md 3.-176) they ran on through Settings OK's pause (settingsOkPause ()) and ended in it: Enable Tx stays off
     - TxAgain () does not come */
  bool const paused = TxAgainTimer.isActive ();
  if (!m_enableTx && !paused) return;
  if (m_config.write_decoded_debug ()) writeToALLTXT ("Wait and Reply: 8 periods over, Enable Tx off");
  TxAgainTimer.stop ();
  enableTx_mode (false);
}

/* CE3TSK 2026-10-21 (TODO.md 3.-176, the operator's decision 1 B): Settings OK's pause (TxAgainTimer) begins - the
   transmission halted, Enable Tx off - or ends, Enable Tx on again (TxAgain ()). Wait and Reply's eight periods, when
   they run, run on through it and end when they would have; before, the halt ended them, and TxAgain () left Enable Tx
   on with no end */
void MainWindow::settingsOkPause (bool begins)
{
  {
    wait_call::Event e {wait_call::Kind::Pause};   // (3.-178) Wait and Call's burst runs on through it too; (3.-180) the
    e.begins = begins;                             // call it cuts is none of its six - the one sent again is
    m_waitCallOwn = waitCallDo (wait_call::step (m_waitCall, e)).own;
  }
  int const left = m_waitReplyTimer.remainingTime ();   // -1: not running
  if (begins) haltTx("settings change is accepted ");   // Halt Tx's slot switches Enable Tx off - and so stops them
  /* (3.-180, the review 3.-179 6) not on again while Wait and Call waits or listens - armed in the pause or during the
     transmission it cut, or its sixth call cut: its Enable Tx off stands, and Settings OK's colour goes */
  if (begins || !wait_call::may_switch_on (m_waitCall.state)) enableTx_mode (!begins);   // which stops them
  else waitReplyRepaint ();
  if (left >= 0) m_waitReplyTimer.start (left);
  m_waitCallOwn = false;
}

/* CE3TSK 2026-10-21: Wait and Call (waitcall.h, WAIT_AND_CALL_PLAN.md) - what arming asks of the window now; the band is
   band_changed ()'s, whose frequency the dial has not taken yet */
wait_call::Arm MainWindow::waitCallNow (QString const& band) const
{
  wait_call::Arm a;
  a.autoseq = m_autoseq;
  a.hisCall = m_hisCall;
  a.mode = m_mode;
  a.band = band.isEmpty () ? m_config.bands ()->find (m_freqNominal) : band;
  a.contest = m_config.special_op_id () != Configuration::SpecialOperatingActivity::NONE;
  a.hopping = hopping ();
  a.superFox = superFoxActive ();
  return a;
}

// DXpedition > Wait and Call (Ctrl+W), a right click on Enable Tx: armed for the station in DX Call, or ended
void MainWindow::on_actionWait_and_Call_toggled (bool checked)
{
  if (checked) waitCallArm ();
  else waitCallEnd ("switched off");
}

// armed for the station in DX Call - Enable Tx off, waiting is not transmitting - or refused (wait_call::step ())
void MainWindow::waitCallArm ()
{
  wait_call::Event e {wait_call::Kind::Arm};
  e.now = waitCallNow ();
  waitCallDo (wait_call::step (m_waitCall, e));
}

// a decoded line as Wait and Call sees it: from him, to us, from the Decode button, late, of a recording played, and its
// period (the first of the pair or the second: the Hounds' in Hound, and his answer's for ours)
wait_call::Line MainWindow::waitCallLineOf (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late) const
{
  wait_call::Line l;
  l.fromHim = fromHim;
  l.toUs = toUs;
  l.manualDecode = m_manualDecode;
  l.late = late;
  l.replay = m_diskData && !replayAsLive ();   // (3.-180) a recording's line keys nothing
  l.msg = msg;
  l.hound = m_houndMode;
  l.secondPeriod = pick_step::tx_first_for_line (lineSeconds, m_TRperiod);
  return l;
}

// a decoded line, before the sequencer's pass on it (readFromStdout ()): his answer to us ends it - while it waits, or
// listens after the sixth call, with Enable Tx switched on first, in the period after his line's, so that the pass
// answers him as with Enable Tx on (as Wait and Reply does; when that is on it has done so already, and its Enable Tx on
// has ended this). His 73 or RR73 is no answer (3.-180)
void MainWindow::waitCallAnswer (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late)
{
  wait_call::Event e {wait_call::Kind::Answer};
  e.line = waitCallLineOf (msg, lineSeconds, toUs, fromHim, late);
  waitCallDo (wait_call::step (m_waitCall, e));
}

// a decoded line, after the sequencer's pass on it: while it waits, his line to anyone else calls him - as a double
// click on the line (the calling message, Tx1 or with Skip Tx1 Tx2, the report from it, our period opposite his), the
// Tx watchdog started afresh, Enable Tx on; the burst's six calls start
void MainWindow::waitCallLine (QString const& line, unsigned lineSeconds, bool toUs, bool fromHim, bool late)
{
  wait_call::Event e {wait_call::Kind::Line};
  e.line = waitCallLineOf ({}, lineSeconds, toUs, fromHim, late);
  if (!waitCallDo (wait_call::step (m_waitCall, e)).doubleClick) return;
  m_waitCallOwn = true;
  m_decodedText2 = true;   // as from Band Activity: the line is put in the Rx Frequency window
  processMessage (line, line.size (), false, false);
  m_decodedText2 = false;
  m_waitCallOwn = false;
  /* (3.-180, the review 3.-179 8) checked before Enable Tx goes on: the message it would send calls him - or the double
     click did not take his line, and what is selected (a CQ, another QSO's report) would go out six times */
  e = wait_call::Event {wait_call::Kind::Taken};
  e.txMsg = tx_step::tx_message (m_ntx, {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (),
                                         ui->tx5->currentText (), ui->tx6->text (), ui->genMsg->text (),
                                         ui->freeTextMsg->currentText ()});
  e.hisCall = m_hisCall;
  waitCallDo (wait_call::step (m_waitCall, e));
  e = wait_call::Event {wait_call::Kind::Switched};
  e.enableTx = m_enableTx;
  e.transmitting = m_transmitting;
  e.restart = m_restart;
  e.decoded = line;
  waitCallDo (wait_call::step (m_waitCall, e));
}

// a transmission ended (stopTx ()): while calling it is one of the six - after the sixth Enable Tx goes off (W1), and
// his answer to it is still taken to the end of the period after the next one (3.-180, the review 3.-179 2 B)
void MainWindow::waitCallCounted ()
{
  waitCallDo (wait_call::step (m_waitCall, wait_call::Event {wait_call::Kind::Counted}));
}

// where what it was armed with can change - AutoSeq, DX Call, the mode, Settings OK, the band: it ends if that no longer
// holds (waitcall.h)
void MainWindow::waitCallCheck (QString const& band)
{
  wait_call::Event e {wait_call::Kind::Check};
  e.now = waitCallNow (band);
  waitCallDo (wait_call::step (m_waitCall, e));
}

/* (TODO.md 3.-180, the review 3.-179 5) the sequencer gives up on him while it calls (process_Auto (), the release: the
   answer counters, in the public tree his answer to another station) - before its clearDX () and the CQ that would
   follow with Enable Tx on (3.-178): ended, Enable Tx off, and the transmission under way or keyed halted. The
   operator's own clears (ClearDX, Tx6, the Tx period button, a call typed over his) end it as the other manual
   interventions do, a transmission under way ending normally */
void MainWindow::waitCallGivenUp (QString const& why)
{
  wait_call::Event e {wait_call::Kind::GivenUp};
  e.why = why;
  waitCallDo (wait_call::step (m_waitCall, e));
}

// leaveTx: Enable Tx left as it is - at his answer, with another station in DX Call, and when Enable Tx itself is being
// switched; otherwise an end while it calls stops the calls (wait_call::stops_calls ())
void MainWindow::waitCallEnd (QString const& why, bool leaveTx)
{
  wait_call::Event e {wait_call::Kind::End};
  e.why = why;
  e.leaveTx = leaveTx;
  waitCallDo (wait_call::step (m_waitCall, e));
}

/* CE3TSK 2026-10-23: sync to one station (stationsync.h, STATION_SYNC_PLAN.md, TODO.md 3.-186). MainWindow gathers the
   events, station_sync::step () decides, stationSyncDo () carries it out - and is the one place the clock's offsets are
   set (test/station_sync_wiring.sh) */
// Ctrl + click on Sync: the station in DX Call, from his newest line of the last 2 minutes
void MainWindow::stationSyncRequest ()
{
  station_sync::Event e {station_sync::Kind::Request};
  e.hisCall = m_hisCall;
  e.band = m_config.bands ()->find (m_freqNominal);
  e.mode = m_mode;
  if (!m_hisCall.isEmpty ()) e.heard = m_stationHeard.newest (m_hisCall, QDateTime::currentMSecsSinceEpoch ());
  stationSyncDo (station_sync::step (m_stationSync, e));
  stationSyncMoment ();   // made at once when no transmission can be touched by it
}

// a left click checked or unchecked Sync: the average Sync is refused while a station sync lasts (decision 4)
void MainWindow::stationSyncAverageArmed (bool checked)
{
  if (checked) stationSyncDo (station_sync::step (m_stationSync, station_sync::Event {station_sync::Kind::AverageArmed}));
}

void MainWindow::stationSyncRightClick ()
{
  stationSyncDo (station_sync::step (m_stationSync, station_sync::Event {station_sync::Kind::RightClick}));
  stationSyncMoment ();
}

// where DX Call, the band or the mode can change: another one ends a station sync
void MainWindow::stationSyncCheck (QString const& band)
{
  if (!station_sync::on (m_stationSync)) return;
  station_sync::Event e {station_sync::Kind::Check};
  e.hisCall = m_hisCall;
  e.band = band.isEmpty () ? m_config.bands ()->find (m_freqNominal) : band;
  e.mode = m_mode;
  stationSyncDo (station_sync::step (m_stationSync, e));
}

// (the review 2026-10-23, 1) his QSO only: the Log QSO window does not hold the program, an earlier QSO's may be
// accepted while a sync to the next station lasts
void MainWindow::stationSyncLogged (QString const& call)
{
  station_sync::Event e {station_sync::Kind::Logged};
  e.hisCall = call;
  stationSyncDo (station_sync::step (m_stationSync, e));
}

// DecodeFinished with Sync checked: the band's average DT moves the base (decision 9: at a safe moment)
void MainWindow::stationSyncAverageResult (double avexdt)
{
  station_sync::Event e {station_sync::Kind::AverageResult};
  e.avexdt = avexdt;
  stationSyncDo (station_sync::step (m_stationSync, e));
}

// a moment a pending jump may be made at - a decode's start, DecodeFinished, a request or a right click, and every second
// while no decode is coming (Monitor off, WSPR): where the clock stands in its period and against our transmit period,
// and whether a transmission is under way or may be keyed. (Not the end of our transmission: a jump back there keys a
// second one, a jump forward is made at a decode's start alone.)
void MainWindow::stationSyncMoment ()
{
  if (!m_stationSync.pending) return;
  station_sync::Event e {station_sync::Kind::Moment};
  e.moment.transmitting = m_transmitting || g_iptt == 1;
  e.moment.txEnabled = m_enableTx || m_tune;
  qint64 const period = qRound64 (m_TRperiod * 1000.0);
  qint64 const clock = m_jtdxtime->currentMSecsSinceEpoch2 ();
  e.moment.msIntoPeriod = clock % period;
  e.moment.handedOver = station_sync::period_now (clock, m_TRperiod) == m_handedPeriod;   // this period's audio taken by a decode already
  e.moment.receiving = station_sync::decodes_come (m_monitoring, m_mode);   // (the review 2026-10-23, 4)
  qint64 const t2p = clock % (2 * period);
  qint64 at = t2p - (m_txFirst ? 0 : period);   // from the start of our transmit period, within a period either side
  if (at >= period) at -= 2 * period;
  if (at < -period) at += 2 * period;
  e.moment.fromTxStartMs = at;
  e.moment.periodMs = period;
  e.moment.windowMs = qRound64 (tx_step::tx_window (tx_duration_s (m_modeTx, m_mode, m_TRperiod), 0, m_TRperiod, true, m_mode).tx2 * 1000.0);
  unsigned const nsps = m_modeTx == "FT4" ? 576 : m_modeTx == "FT2" ? 288 : m_modeTx == "FT8" ? 1920 : 0;
  e.moment.startMs = tx_start::delay_ms (nsps);
  stationSyncDo (station_sync::step (m_stationSync, e));
}

void MainWindow::stationSyncDo (station_sync::Do const& d)
{
  if (d.apply) { m_jtdxtime->SetOffsets (d.offsets.base, d.offsets.station); m_clockMovedMs += d.moved; }
  if (d.uncheck && ui->syncButton->isChecked ())
    {
      QSignalBlocker const blocker {ui->syncButton};
      ui->syncButton->setChecked (false);
    }
  if (d.grey) ui->syncButton->setEnabled (false);   // as before: until the next decode
  if (m_config.write_decoded_debug ()) for (auto const& line : d.debug) writeToALLTXT (line);
  QString why;
  switch (d.why)
    {
    case station_sync::Why::RightClick: why = tr ("right click"); break;
    case station_sync::Why::DxCall: why = tr ("another DX call"); break;
    case station_sync::Why::Logged: why = tr ("QSO logged"); break;
    case station_sync::Why::Band: why = tr ("another band"); break;
    case station_sync::Why::Mode: why = tr ("another mode"); break;
    }
  switch (d.say)
    {
    case station_sync::Say::Nothing: break;
    case station_sync::Say::Started:
      statusBar ()->showMessage (tr ("Syncing to %1: %2 s").arg (d.call, station_sync::secs (d.station)), 10000); break;
    case station_sync::Say::NoCall:
      statusBar ()->showMessage (tr ("Station sync: put the station in DX Call first"), 10000); break;
    case station_sync::Say::NoDecode:
      statusBar ()->showMessage (tr ("No recent decode of %1").arg (d.call), 10000); break;
    case station_sync::Say::NotHere:
      statusBar ()->showMessage (tr ("Station sync is for FT8"), 10000); break;
    case station_sync::Say::AverageRefused:
      statusBar ()->showMessage (tr ("Station sync active - right click on Sync to end it"), 10000); break;
    case station_sync::Say::Ended:
      statusBar ()->showMessage (tr ("Station sync to %1 ended: %2").arg (d.call, why), 10000); break;
    }
  if (d.repaint) stationSyncPaint ();
}

// the Sync button (green when checked; light blue while a station sync lasts), its tooltip's first line, and the band
// label's colour (decisions 2, 5)
void MainWindow::stationSyncPaint ()
{
  bool const on {station_sync::on (m_stationSync)};
  // the full style of the .ui's checked state, light blue: with the background alone the native style blends its bevel
  // over it (#a0dbfa measured for #66ccff in the light style, tools/ui-check/stationsync.sh)
  if (on) ui->syncButton->setStyleSheet (QString ("QPushButton{background-color: %1; border-style: outset; border-width: 1px; border-radius: 5px; border-color: %2; min-width: 5em; padding: 3px}")
                                         .arg (Radio::convert_dark ("#66ccff", m_useDarkStyle), Radio::convert_dark ("#000000", m_useDarkStyle)));
  else ui->syncButton->setStyleSheet (QString ("QPushButton:checked{background: %1}").arg (Radio::convert_dark ("#00ff00", m_useDarkStyle)));
  if (!m_bandLabelColour.isEmpty ()) setBandLabelColour (m_bandLabelColour);
  // the tooltip: the .ui's text (translated) between a line of the state and one on Ctrl + click; the lines added
  // before are taken out first, so the text is the .ui's again whatever was shown
  QString tip {ui->syncButton->toolTip ()};
  static QRegularExpression const added {"<!--ss-->.*<!--/ss-->", QRegularExpression::DotMatchesEverythingOption | QRegularExpression::InvertedGreedinessOption};
  tip.remove (added);
  QString state;
  if (on)
    {
      auto const t = station_sync::target (m_stationSync);
      state = m_stationSync.pending
        ? tr ("Syncing to %1: %2 s, at the next safe moment").arg (m_stationSync.call, station_sync::secs (t.station))
        : tr ("Synced to %1: %2 s (average offset %3 s)").arg (m_stationSync.call, station_sync::secs (t.station), station_sync::secs (t.base));
      state = "<!--ss--><b>" + state.toHtmlEscaped () + "</b><br/><!--/ss-->";
    }
  QString const ctrl {"<!--ss--><br/><br/>" + tr ("Ctrl + click: sync JTDX internal time to the station in DX Call, from its newest decode of the last 2 minutes (FT8).").toHtmlEscaped () + "<!--/ss-->"};
  int const p {tip.indexOf ("<p>")};
  if (p >= 0) tip.insert (p + 3, state); else tip.prepend (state);
  int const e {tip.lastIndexOf ("</p>")};
  if (e >= 0) tip.insert (e, ctrl); else tip.append (ctrl);
  ui->syncButton->setToolTip (tip);
}

/* CE3TSK 2026-10-22 (TODO.md 3.-184): what a step of Wait and Call says the window must do (wait_call::Do), in its order.
   Its own Enable Tx changes are marked its own (m_waitCallOwn), so that Enable Tx's slot does not take them for an end;
   the calls stopped at an end are not - by then it is Off */
wait_call::Do MainWindow::waitCallDo (wait_call::Do const& d)
{
  if (d.refuse)
    {
      QSignalBlocker const blocker {ui->actionWait_and_Call};
      ui->actionWait_and_Call->setChecked (false);
      statusBar ()->showMessage (tr ("Wait and Call needs AutoSeq, a callsign in DX Call and FT8, FT4 or FT2 - not in a contest activity or SuperFox mode, not while band hopping"), 10000);
    }
  if (d.periodFromLine && pick_step::period_change (m_txFirst, d.lineTxFirst, false) && setTxFirst (d.lineTxFirst, true)) setMinButton ();   // as Wait and Reply
  if (m_config.write_decoded_debug ()) for (auto const& line : d.debugFirst) writeToALLTXT (line);
  if (d.watchdog) txwatchdog (false);
  if (d.enableTx != wait_call::Tx::Leave)
    {
      m_waitCallOwn = true;
      switch (d.enableTx)
        {
        case wait_call::Tx::On: enableTx_mode (true); break;
        case wait_call::Tx::OnIfOff: if (!m_enableTx) enableTx_mode (true); break;
        case wait_call::Tx::Off: enableTx_mode (false); break;
        case wait_call::Tx::OffIfOn: if (m_enableTx) enableTx_mode (false); break;
        case wait_call::Tx::Leave: break;
        }
      m_waitCallOwn = false;
    }
  if (d.listen) m_waitCallTimer.start (wait_call::listen_ms (m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000, m_TRperiod));
  if (d.ended)
    {
      m_waitCallTimer.stop ();
      QSignalBlocker const blocker {ui->actionWait_and_Call};
      ui->actionWait_and_Call->setChecked (false);
    }
  if (m_config.write_decoded_debug ()) for (auto const& line : d.debug) writeToALLTXT (line);
  /* (3.-180, the review 3.-179 3, 6) ended while it called: the calls stop with it ("stopped by any manual
     intervention") - Enable Tx off, a transmission under way ends normally; and Settings OK's pause does not switch it on
     again 2 s later (it is Off by now: no second end) */
  if (d.stopCalls)
    {
      TxAgainTimer.stop ();
      if (m_enableTx) enableTx_mode (false);
    }
  if (d.show) waitCallShow ();
  if (d.halt && (m_transmitting || g_iptt == 1)) haltTx ("the sequencer gave up on him while Wait and Call called ");
  return d;
}

// the status bar's line, and Enable Tx painted (orange while it waits)
void MainWindow::waitCallShow ()
{
  switch (wait_call::text (m_waitCall))
    {
    case wait_call::Text::Hidden: waitcall_label->setVisible (false); break;
    case wait_call::Text::Waiting: waitcall_label->setText (tr ("Wait and Call %1: waiting").arg (m_waitCall.at.hisCall)); break;
    case wait_call::Text::Calling: waitcall_label->setText (tr ("Wait and Call %1: calling %2/%3").arg (m_waitCall.at.hisCall)
                                                            .arg (wait_call::call_shown (m_waitCall)).arg (wait_call::calls)); break;
    }
  if (wait_call::text (m_waitCall) != wait_call::Text::Hidden)
    {
      waitcall_label->setToolTip (ui->actionWait_and_Call->toolTip ());
      waitcall_label->setVisible (true);
    }
  enableTxTip (wait_call::text (m_waitCall) != wait_call::Text::Hidden ? waitcall_label->text () : QString {});   // (2026-10-23)
  waitReplyRepaint ();
}

/* CE3TSK 2026-10-23 (the operator: "the wait and call feature uses the Enable Tx button, but its tooltip is not
   updated"): Enable Tx's tooltip - the .ui's line, then what the Wait features do with the button: a right click switches
   Wait and Call (orange while it waits), Wait and Reply's yellow; while Wait and Call is on, its state on top in bold,
   the status bar's line (tools/ui-check/waitcall.sh start 14) */
void MainWindow::enableTxTip (QString const& waitCallState)
{
  if (m_enableTxTip.isEmpty ()) m_enableTxTip = ui->enableTxButton->toolTip ();   // the .ui's, before it is replaced
  QString tip {"<html><head/><body>"};
  if (!waitCallState.isEmpty ()) tip += "<p><b>" + waitCallState.toHtmlEscaped () + "</b></p>";
  tip += "<p>" + m_enableTxTip.toHtmlEscaped () + "</p><p>"
    + tr ("Right click: Wait and Call on or off (also DXpedition > Wait and Call, Ctrl+W) - Enable Tx goes off and turns orange, and the station in DX Call is called as soon as it is heard.").toHtmlEscaped ()
    + "</p><p>" + tr ("Yellow: Wait and Reply (Settings > Sequencing) may switch Enable Tx on when the station in DX Call calls you.").toHtmlEscaped ()
    + "</p></body></html>";
  ui->enableTxButton->setToolTip (tip);
}

void MainWindow::setHoundButtonStyle ()
{
  // CE3TSK: red for a minute after the verification server called the Fox's code INVALID (foxVerification)
  if(m_houndMode) ui->HoundButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark(2 == m_foxVerdict ? "#ff3c3c" : "#00ff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
  else ui->HoundButton->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#e1e1e1",m_useDarkStyle),Radio::convert_dark("#adadad",m_useDarkStyle)));
}

void MainWindow::setSpotButtonStyle ()
{
  QString const background {m_dxCallHidden ? "#00ff00" : m_spotDXsummit ? "#c4ffc4" : (m_config.spot_to_dxsummit() ? "#c4c4ff" : "#aabec8")};
  ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark(background,m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
}

void MainWindow::setTxStatusColour (QString const& colour)
{
  m_txStatusColour = colour;
  if (colour.isEmpty ()) tx_status_label->setStyleSheet ("");
  else tx_status_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark(colour,m_useDarkStyle)));
}

// the progress bar is restyled every second only while monitoring, transmitting or idle - not in file mode
void MainWindow::setProgressBarStyle ()
{
  QString cssSafe = QString("QProgressBar { border: 2px solid %1; border-radius: 5px; background: %2; text-align: center; } QProgressBar::chunk { background: %3; width: 1px; }").arg(Radio::convert_dark("#808080",m_useDarkStyle),Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#00ff00",m_useDarkStyle));
  QString cssTransmit = QString("QProgressBar { border: 2px solid %1; border-radius: 5px; background: %2; text-align: center; } QProgressBar::chunk { background: %3; width: 1px; }").arg(Radio::convert_dark("#808080",m_useDarkStyle),Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#ff0000",m_useDarkStyle));
  progressBar->setStyleSheet (m_transmitting ? cssTransmit : cssSafe);
}

/* CE3TSK: View > Mode buttons - a row above the band buttons with one button per entry of the Mode
   menu, in the menu's order, styled as the band buttons are. Each button is a face of its menu
   entry rather than a copy: label, checked, enabled and visible state are read back from the entry
   whenever it changes (the tooltip once), so the contest lock that greys FT2, JT65 and the rest, the
   transmit gate on the mode group, and a mode set from anywhere else - the saved mode at start-up,
   a contest restoring its own - show on the row with no code of their own. Built once, in the
   constructor, since the menu's entries are fixed; readSettings () runs the narrow rules and the
   label watcher over the whole window afterwards, so the buttons need no fitting of their own
   (the band buttons do, being rebuilt after it). */
void MainWindow::on_actionMode_buttons_toggled (bool /* checked */)
{
  applyButtonRows ();
}

/* CE3TSK 2026-09-28: View > Band and mode buttons in one row - the operator: "an alternative option in the View
   menu ... mutually exclusive to the other 2 settings, if unified is not enabled then it looks like now, else ...
   the single rows are replaced and their menu entries are greyed out". The two entries keep their ticks while
   greyed, and those decide the rows again once the option is off.

   The one row carries the band buttons and the first four modes of the Mode menu - FT8, FT4, FT2 and JT65. The
   menu is in order of use, and the operator chose those four, always, over the rest stepping aside as the window
   narrows. A mode outside them has no button on the one row, lit or not; the Mode menu still shows it.

   The two rows are one box (buttonRowsLayout) turned on its side: stacked, 3 px apart as the grid had them and
   the modes on top, or side by side - band buttons first, then the modes, the operator's order - with a wider gap
   between the groups. It is a layout, not a widget, so with both rows off it is empty and the grid leaves no
   spacing for it - as it left none for two hidden rows.

   CE3TSK 2026-12-04, the operator: "Let's add the Q65 mode button inbetween FT2 and JT65 buttons to 'Band and mode
   buttons in a row'": where Q65 is offered the row has five modes - FT8, FT4, FT2, Q65 and JT65. Which modes, and
   in which order, is q65mode.h's one_row_modes (); the buttons are told by the mode table's names. Q65 stands ninth
   in the menu, so on the one row its button is moved in front of JT65's - and back behind MSK144's when the rows
   are the two of before, which stay in the menu's order. */
QString MainWindow::modeName (QAction const * action) const
{
  for (auto const& m : modeTable ()) if (m.action == action) return QString::fromLatin1 (m.name);
  return QString {};
}

QStringList MainWindow::oneRowModes () const
{
  QStringList menu;
  for (auto const& b : m_modeButtons) menu << modeName (b.second);
  return q65::one_row_modes (menu, modeOffered ("Q65"));
}

void MainWindow::on_actionBand_mode_buttons_toggled (bool /* checked */)
{
  applyButtonRows ();
  /* the band buttons follow through the list's timer, a pass of the event loop later, not here (review 2026-09-28):
     at start-up this runs from the top of readSettings, before the saved geometry is restored, and buttons built
     there would count in the minimum the restore compares with the one saved at exit - built from the list as it
     is before the saved mode is back, so a window could open wider and snap back. The band row on its own has
     always been built after the restore. */
  m_bandButtonsTimer.start ();
}

bool MainWindow::bandButtonsShown () const
{
  return ui->actionBand_mode_buttons->isChecked () || ui->actionBand_buttons->isChecked ();
}

void MainWindow::applyButtonRows ()
{
  bool const one_row {ui->actionBand_mode_buttons->isChecked ()};
  ui->actionMode_buttons->setEnabled (!one_row);
  ui->actionBand_buttons->setEnabled (!one_row);
  // the one row runs right to left - the box holds the modes first - so the band buttons lead: the operator's order
  ui->buttonRowsLayout->setDirection (one_row ? QBoxLayout::RightToLeft : QBoxLayout::TopToBottom);
  ui->buttonRowsLayout->setSpacing (one_row ? 12 : 3);
  ui->modeButtonsWidget->setVisible (one_row || ui->actionMode_buttons->isChecked ());
  ui->bandButtonsWidget->setVisible (bandButtonsShown ());
  QStringList const row = oneRowModes ();
  QVector<QPushButton *> order;   // the buttons as they are to stand: the one row's first, in its order - else the menu's order
  if (one_row)
    for (auto const& name : row)
      for (auto const& b : m_modeButtons) if (modeName (b.second) == name && !order.contains (b.first)) order << b.first;
  for (int i = 0; i < m_modeButtons.size (); ++i)
    {
      auto * const button = m_modeButtons[i].first;
      bool const off_row {one_row && !row.contains (modeName (m_modeButtons[i].second))};
      button->setProperty ("jtdxOffRow", off_row);   // read by the button's own follow () too
      button->setVisible (m_modeButtons[i].second->isVisible () && !off_row);
      if (!order.contains (button)) order << button;
    }
  for (int i = 0; i < order.size (); ++i)   // only a button out of its place is moved
    if (ui->modeButtonsLayout->indexOf (order[i]) != i)
      {
        ui->modeButtonsLayout->removeWidget (order[i]);
        ui->modeButtonsLayout->insertWidget (i, order[i]);
      }
  shareButtonRow ();
}

/* CE3TSK 2026-09-28: each group's share of the one row follows its button count, so a mode button comes out as
   wide as a band button on a window wide enough to spare room - left to itself the box gave each group half.
   Stacked, a stretch would act on the height, so there is none. */
void MainWindow::shareButtonRow ()
{
  bool const one_row {ui->actionBand_mode_buttons->isChecked ()};
  ui->buttonRowsLayout->setStretch (0, one_row ? oneRowModes ().size () : 0);   // CE3TSK 2026-12-04: four, or five with Q65
  ui->buttonRowsLayout->setStretch (1, one_row ? m_bandButtons.size () : 0);
}

/* CE3TSK 2026-09-26, review: the eight modes of the Mode menu, by the name m_mode carries, with
   the action and the slot of each - the one list everything that turns a name into a mode reads:
   readSettings' check, the dispatches at start-up, on accepting Settings and when the rig comes
   online, the contest lock and restore, and the band scheduler. There used to be a chain of ifs in
   each, to be kept in step by hand, which is how FT2 was missed by the contest lock.
   test/mode_table.sh holds it to the Mode menu and to what each slot sets m_mode to. The slot is for the
   callers that must set a mode whatever the menu allows (restoring state); the action for those
   that must obey it (the scheduler, the keys, the Mode buttons - through actiongate.h). */
/* CE3TSK 2026-09-26, review: the modes run on FT4's frame - FT4, and FT2 at twice its rate. They
   share FT4's message set (no RRR: commonActions () parks and greys it, and the contest lock and its
   exit must agree - the exit named FT4 alone and ticked RRR in FT2), its decoder chain (the TX
   background switch) and its sequencer timing. One test for all of them, so the next member of
   the family is added once. */
static bool ft4_family (QString const& mode)
{
  return mode == "FT4" || mode == "FT2";
}

QVector<MainWindow::ModeEntry> const& MainWindow::modeTable () const
{
  // built on first use (after setupUi) and kept - review 2026-09-26: it was rebuilt on every call
  if (m_modeTable.isEmpty ())
    m_modeTable = {{"FT8", ui->actionFT8, &MainWindow::on_actionFT8_triggered},
          {"FT4", ui->actionFT4, &MainWindow::on_actionFT4_triggered},
          {"FT2", ui->actionFT2, &MainWindow::on_actionFT2_triggered},
          {"JT65", ui->actionJT65, &MainWindow::on_actionJT65_triggered},
          {"JT9+JT65", ui->actionJT9_JT65, &MainWindow::on_actionJT9_JT65_triggered},
          {"JT9", ui->actionJT9, &MainWindow::on_actionJT9_triggered},
          {"T10", ui->actionT10, &MainWindow::on_actionT10_triggered},
          /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): the eighth, not the fourth - "Band and mode buttons in one
             row" shows the menu's first four, FT8, FT4, FT2 and JT65, and they stay those */
          {"MSK144", ui->actionMSK144, &MainWindow::on_actionMSK144_triggered},
          // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): the ninth, behind MSK144; on the one row it stands before JT65 (q65mode.h one_row_modes ())
          {"Q65", ui->actionQ65, &MainWindow::on_actionQ65_triggered},
          // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the tenth, behind Q65
          {"JTTY", ui->actionJTTY, &MainWindow::on_actionJTTY_triggered},
          {"WSPR-2", ui->actionWSPR_2, &MainWindow::on_actionWSPR_2_triggered}};
  return m_modeTable;
}

QAction * MainWindow::modeAction (QString const& mode) const
{
  for (auto const& m : modeTable ()) if (mode == m.name) return m.action;
  return nullptr;
}

bool MainWindow::runModeSlot (QString const& mode)
{
  if (!modeOffered (mode)) return false;   // CE3TSK 2026-11-19 (TODO.md 3.-277): a mode not offered is no mode here
  for (auto const& m : modeTable ())
    if (mode == m.name)
      {
        (this->*m.slot) ();
        return true;
      }
  return false;
}

// CE3TSK 2026-11-19 (TODO.md 3.-277): can this mode be entered at all - modetiming.h mode_offered (), MSK144's switch
bool MainWindow::modeOffered (QString const& mode) const
{
  return mode_offered (mode, m_mskEnabled, m_q65Enabled, m_jttyEnabled);
}

/* which entries of the Mode menu can be picked (contestmode.h mode_entry_enabled ()): a mode that is offered and,
   with a contest running, one it allows. From applyContestLock (), and from readSettings once MSK144's key is known.
   The mode row's buttons follow their entries (buildModeButtons ()). An entry greyed here stays greyed when a
   transmission's end enables the mode group again: QActionGroup::setEnabled passes over what was greyed by itself. */
void MainWindow::modeEntriesEnable (bool contestLocked)
{
  for (auto const& m : modeTable ()) m.action->setEnabled (mode_entry_enabled (m.name, contestLocked, m_contest.ft8Only, modeOffered (m.name), m_contest.ft4Only));
}

void MainWindow::buildModeButtons ()
{
  for (auto * const action : ui->menuMode->actions ())
    {
      if (action->isSeparator () || action->menu ()) continue;
      auto * const button = new QPushButton {ui->modeButtonsWidget};
      button->setCheckable (true);
      button->setFocusPolicy (Qt::NoFocus);
      /* the tooltip is decided once: it is FT2's alone, and like every text here it changes only
         with the language, which takes a restart - has_own_tooltip () builds a probe QAction, and
         follow () runs for all eight at every start and end of a transmission */
      /* CE3TSK 2026-11-07, the operator: "add also a tool tip to the mode buttons" - what a click does, and for a mode with presets what
         the right click does; FT2's own words after it */
      QString const mode {action->iconText ()};
      QString tip {modePresets (action).presets ? tr ("Switch to %1. Right click: the %1 decoding presets.").arg (mode) : tr ("Switch to %1.").arg (mode)};
      if (has_own_tooltip (action)) tip += '\n' + action->toolTip ();
      button->setToolTip (tip);
      auto const follow = [button, action]
        {
          button->setText (action->iconText ());   // the entry's text without its & mnemonic, as Qt strips it
          button->setEnabled (action->isEnabled ());
          button->setChecked (action->isChecked ());
          button->setVisible (action->isVisible () && !button->property ("jtdxOffRow").toBool ());   // applyButtonRows ()
        };
      follow ();
      // one signal is enough: QAction emits changed () for a check change too, before toggled ()
      connect (action, &QAction::changed, button, follow);
      connect (button, &QPushButton::clicked, this, [action, follow]
        {
          /* the lit mode is left alone: picking the checked entry of the menu runs the whole mode
             switch again, and switch_mode () then retunes the dial to the band's working frequency -
             not what a click on the button already lit should do. The checked entry is always the
             current mode (m_mode is only ever set by the eight mode slots, and readSettings accepts
             no other). The click has unchecked the button, so the entry's state is read back either
             way. */
          if (!action->isChecked ()) trigger_if_enabled (action);   // a greyed button is not clicked, but ask anyway
          follow ();
        });
      button->setContextMenuPolicy (Qt::CustomContextMenu);   // CE3TSK 2026-11-07: the mode's decoding presets
      connect (button, &QWidget::customContextMenuRequested, this, [this, button, action] (QPoint const& at) {
          showModePresets (button, action, at);
        });
      ui->modeButtonsLayout->addWidget (button);
      m_modeButtons << qMakePair (button, action);   // CE3TSK 2026-09-28: for the one row
    }
}

/* CE3TSK: View > Band buttons - one button per frequency the band selector offers for the mode:
   the default working frequency of each band for the current mode and IARU region, or, while a
   contest is selected, every entry of that contest's own set. The list is re-filtered on each
   mode change and swapped on each contest change, so the buttons are rebuilt from its change
   signals, coalesced to one rebuild per pass of the event loop. */
void MainWindow::on_actionBand_buttons_toggled (bool /* checked */)
{
  applyButtonRows ();
  rebuildBandButtons ();
}

/* CE3TSK 2026-09-18: the right-hand pane's floor for a splitter DRAG, made equal to what
   narrowing the WINDOW already allows - the operator found the two disagreeing, the drag being
   the stricter of the two (uilimits.h, set_pane_floor, has the measurements).

   Derived from the live layout rather than pinned: the window's narrow floor, less what the left
   pane needs, less the splitter handle and the margins the central layout keeps around it. So a
   different font, a different translation or a changed allowance all carry through, and the 300 px
   clamp is only there so an absurd .ui minimum could never leave the column unusable. */
/* CE3TSK 2026-09-18, review: a font or style change re-runs fit_size_limits (Configuration's
   set_application_font reaches every top-level widget), but it cannot reach applyPaneFloor () -
   so the pane kept a floor computed for the old font. At 9 pt the floor is ~435; at 14 pt the
   contents need far more and dragging to that floor clipped whole controls, which uilimits.h's
   own measurements call broken. FontChange and StyleChange arrive on this window for both
   cases, so the floor is recomputed here. */
void MainWindow::changeEvent (QEvent * event)
{
  QMainWindow::changeEvent (event);
  /* CE3TSK 2026-09-18, review: QUEUED, not immediate. Configuration::impl::set_application_font
     calls qApp->setStyleSheet () and only THEN fit_size_limits (), and Qt delivers FontChange and
     StyleChange synchronously from inside that setStyleSheet - so recomputing here would measure
     the pane before a single widget limit had been refitted for the new font. Probed at 28 pt:
     the pane's minimumSizeHint read 93 during the event and 167 after the refit, and nothing
     re-ran the floor afterwards, so it stayed sized for the old font until the next toggle. */
  if (QEvent::FontChange == event->type () || QEvent::StyleChange == event->type ())
    QTimer::singleShot (0, this, [this] {
      applyPaneFloor ();
      if (m_altLayout) m_altLayout->fitRows ();   // CE3TSK 2026-10-20: the alternative's row heights follow the font
    });
}

/* CE3TSK 2026-09-18: has this window been built yet?

   It has to be asked of QMainWindow's own state, never of `ui`. Qt delivers StyleChange to this
   window while the Configuration MEMBER is still being constructed - read_settings () ->
   set_application_font () -> QApplication::setStyle () - and members are constructed before the
   constructor body, so ui->setupUi () has not run.

   What is inside `ui` at that point is not defined. `ui` ITSELF is valid - it is initialised
   ahead of m_config, both in the initialiser list and in the declaration order - but the
   generated Ui_MainWindow holds raw pointers that only setupUi assigns, so reading one before
   that is undefined behaviour. It is not reliably null either way: a probe that default
   constructs the struct reads every member as 0, while the process that produced the core dump
   went through the null test and died inside QSplitter::widget, which is what a non-zero garbage
   pointer does. Do not reason about which; do not read them at all.

   setupUi installs the central widget, so centralWidget () is null until the window really
   exists, and QMainWindow's own state is valid from the base class's construction. */
bool MainWindow::uiBuilt () const
{
  return centralWidget () != nullptr;
}


void MainWindow::applyPaneFloor ()
{
  /* CE3TSK 2026-09-18: nothing here may touch `ui` before the window is built - see uiBuilt (),
     which is the only safe test, and the core dump it came from. Note m_uiMinWidth is no use as
     that test: it is declared after m_config, so it is not even zero-initialised yet while the
     Configuration member is constructing. */
  if (!uiBuilt () || m_uiMinWidth <= 0) return;
  if (!ui->splitter || !ui->actionNarrow_controls) return;
  int floor {0};
  if (ui->actionNarrow_controls->isChecked () && m_uiMinWidth > 0)
    {
      auto * const left = ui->splitter->widget (0);
      int chrome {ui->splitter->handleWidth ()};
      if (auto const * const central = centralWidget ())
        if (auto const * const layout = central->layout ())
          chrome += layout->contentsMargins ().left () + layout->contentsMargins ().right ();
      floor = JTDX::narrowed_window_minimum (m_uiMinWidth)
            - (left ? left->minimumSizeHint ().width () : 0) - chrome;
      /* CE3TSK 2026-09-18, review finding 2: and never below what the pane's OWN contents need,
         less the allowance the operator agreed to.

         The term above is font-blind - narrowed_window_minimum () works from the .ui's fixed 733
         and m_uiMinWidth is captured once - while the left pane's minimum GROWS with the font.
         So recomputing on a font change moved the floor the wrong way: ~435 at 9 pt but ~385 at
         14 pt, exactly when the contents need more. The pane's own minimumSizeHint is font-relative by
         construction, so the bound below is measured against it. */
      auto const * const pane = ui->splitter->widget (1);
      /* What the pane's contents need AS ALREADY NARROWED: minimumSizeHint () is the layout's sum
         over its children's effective minimums, and fit_one has written the 25 % allowance onto
         each of those children - qSmartMinSize prefers an explicit minimum over the hint, so the
         reduction is in this number already. Taking the allowance off it again, which the first
         version did, put the bound ~44 % under the contents instead of 25 % (probed: 118 with the
         allowance off, 93 with it on, and 69 after the second reduction). */
      /* -1 for a widget with no layout, which is why it is guarded before use */
      int const needed {pane ? pane->minimumSizeHint ().width () : 0};
      /* CE3TSK 2026-09-19, review: the window term is CLAMPED to that figure, never raised by
         it. This helper exists to let a drag go BELOW what the contents demand, so it must never
         end up stricter than plain Qt, which refuses to pass `needed` on its own - and the qMax
         that was here did exactly that: the window term is font-blind while `needed` shrinks with
         the font, so one step below the design font the window term won, the pane was pinned
         ABOVE its own minimum, and the operator lost ~70 px of drag that Qt would have allowed
         with this code absent.

         The "unsqueeze" that made the previous version raise this bound is fixed at its root -
         fit_one no longer lets an intermediate minimum escape - so squeezing under `needed`
         clips cleanly again, as narrowing the window always did.

         The old text below is kept for the history of what the bound was for.

         It used to allow another 12 % under it, to match what narrowing the WINDOW can force.
         Those last few pixels were worth nothing and cost the layout: below the grid's own
         minimum Qt stops squeezing and lays the grid out at that minimum instead, so everything
         "unsqueezes" and the widest labels are drawn past their column - Log QSO at 76 px and
         Clear DX at 74 in a 59 px column, overlapping their neighbours. Reported from the
         running application ("a bit before it squeezes but at the end it unsqueezes") and
         measured with the splitter hard right. */
      if (needed > 0) floor = qMin (floor, needed);
      /* and a positive floor whatever the .ui or the font say, so set_pane_floor can never be
         handed a negative number and silently clear the floor instead of setting one - the flat
         300 px clamp that used to make that unreachable was removed earlier the same day */
      floor = qMax (floor, 200);
    }
  JTDX::set_pane_floor (ui->splitter, 1, floor);
}

/* CE3TSK 2026-09-17: let the operator drag the splitter further left than the controls need.
   fit_size_limits always recomputes from the limits the .ui asked for, so turning this off
   restores the old floor exactly - it is not a one-way squeeze. */
void MainWindow::on_actionNarrow_controls_toggled (bool checked)
{
  JTDX::narrow_allowance () = checked ? JTDX::NARROW_ALLOWANCE : 0;
  setMinimumWidth (JTDX::narrowed_window_minimum (m_uiMinWidth));
  JTDX::fit_size_limits (this);
  /* CE3TSK 2026-09-18, review: and every other top-level window, because the allowance is
     global. Configuration's font change already refits them all, so with this option on a style
     or font change pulled the Wide Graph's capped widgets down too - and turning the option off
     refitted only this window, leaving them narrowed until the next font change. Whatever the
     allowance does, it has to be undone in the same places. */
  for (auto * const top : QApplication::topLevelWidgets ())
    if (top != this) JTDX::fit_size_limits (top);
  applyPaneFloor ();
  updateGeometry ();
  /* and re-align the labels once the layout has settled - queued, because right here the buttons
     still have their old widths, and a button that does not change width never gets the resize
     event the filter would otherwise rely on.

     CE3TSK 2026-09-18, review: the pane floor is recomputed in the same queued pass, and for the
     same reason. It is measured against the LEFT pane's minimumSizeHint, which Qt caches: read
     during construction it still says 259 and the floor came out 378 - 59 px lower than the
     window path allows, i.e. more clipping than was asked for. Once the layout has run it reads
     200 and the floor lands on 437. */
  QTimer::singleShot (0, this, [this] { JTDX::refresh_narrow_labels (this); applyPaneFloor (); });
}

/* CE3TSK 2026-10-20: View > Alternative layout (altlayout.h, ALT_LAYOUT_PLAN.md) */
bool MainWindow::altLayoutShown () const
{
  return m_altLayout && m_altLayout->active ();
}

/* The swap, and everything that measures the controls after it: the traded controls are refitted by AltLayout itself
   (Narrow controls included) - not the whole window, whose refit wrote over the style sheets' minimums (review
   3.-166) -, the right pane gets its floor, the alternative its row heights, the four buttons dynamicButtonsInit ()
   hides by height are shown or not by the layout's rule, and the splitter keeps its share.
   false when the alternative cannot be shown - a control without a placeholder would vanish - and then nothing has
   changed. */
bool MainWindow::applyAlternativeLayout (bool on)
{
  if (!uiBuilt ()) return false;
  if (on == altLayoutShown ()) return true;
  if (!m_altLayout) m_altLayout.reset (new AltLayout {ui->splitter});
  if (!m_altLayout->problems ().isEmpty ())
    {
      // loud: a release build compiles qWarning () out, and a refused layout is a defect test_altlayout should have caught
      std::cerr << "View > Alternative layout refused: "
                << m_altLayout->problems ().join (QStringLiteral ("; ")).toStdString () << std::endl;
      return false;
    }
  /* the floor's kept policy and minimum are on the right pane itself, and that pane leaves the splitter now: they go
     back onto it first (Narrow controls off restores them the same way), and the arriving pane gets the floor below */
  JTDX::set_pane_floor (ui->splitter, 1, 0);
  m_altLayout->setActive (on);
  applyPaneFloor ();
  m_altLayout->fitRows ();
  dynamicButtonsInit ();
  keepSplitRatio ();
  return true;
}

/* Each layout keeps its own window - where it is, its size, the minimum size hint it was saved with and the split -
   so switching never squeezes one into the other's: the two minimums differ by about 70 px each way. The standard's
   go under the stock keys, which stock JTDX reads from the shared ini and which know only the standard layout. */
void MainWindow::saveLayoutWindow (bool alt)
{
  m_settings->beginGroup ("MainWindow");
  m_settings->setValue (alt ? "JTDX_contest/AltGeometry" : "geometry", saveGeometry ());
  m_settings->setValue (alt ? "JTDX_contest/AltGeometryMinHint" : "geometryMinHint", minimumSizeHint ());
  m_settings->setValue (alt ? "JTDX_contest/AltSplitter" : "vertSplitter", ui->splitter->saveState ());
  m_settings->endGroup ();
}

/* The window the arriving layout was left with, by restoreMainGeometry ()'s rule. A layout shown for the first time
   keeps the window it is shown in, grown by as much as its minimum is above the one it replaces - the same rule, with
   the window as it is for the saved one and the leaving layout's minimum for the saved hint. */
void MainWindow::restoreLayoutWindow (bool alt, QSize const& leavingMinHint)
{
  m_settings->beginGroup ("MainWindow");
  auto const geometry = m_settings->value (alt ? "JTDX_contest/AltGeometry" : "geometry").toByteArray ();
  auto const minHint = m_settings->value (alt ? "JTDX_contest/AltGeometryMinHint" : "geometryMinHint").toSize ();
  auto const split = m_settings->value (alt ? "JTDX_contest/AltSplitter" : "vertSplitter").toByteArray ();
  m_settings->endGroup ();
  m_geometry = geometry.isEmpty () ? saveGeometry () : geometry;
  m_geometryMinHint = geometry.isEmpty () ? leavingMinHint : minHint;
  restoreMainGeometry ();
  if (!split.isEmpty ()) ui->splitter->restoreState (split);
  // the share as the operator left it in this layout, learnt once the splitter has its sizes (as at start-up)
  QTimer::singleShot (0, this, [this] { rememberSplitRatio (); });
}

void MainWindow::on_actionAlternative_layout_toggled (bool checked)
{
  if (!uiBuilt () || checked == altLayoutShown ()) return;
  bool const was {altLayoutShown ()};
  QSize const leavingMinHint {minimumSizeHint ()};
  saveLayoutWindow (was);
  if (!applyAlternativeLayout (checked))
    {
      QSignalBlocker const blocker {ui->actionAlternative_layout};
      ui->actionAlternative_layout->setChecked (was);
      return;
    }
  /* queued: the arriving layout's minimum is what the window is grown against, and it is known once the layouts have
     run. A second toggle before then leaves this one with nothing to restore. */
  QTimer::singleShot (0, this, [this, checked, leavingMinHint] {
    if (checked == altLayoutShown ()) restoreLayoutWindow (checked, leavingMinHint);
  });
}

namespace
{
  // CE3TSK 2026-09-26: the rows the band selector offers now, in its own order - the mode's and
  // region's, or the contest's set while one runs
  QList<BandRow> band_selector_rows (FrequencyList_v2 const * frequencies)
  {
    QList<BandRow> rows;
    for (int row = 0; row < frequencies->rowCount (); ++row)
      {
        auto const source = frequencies->mapToSource (frequencies->index (row, FrequencyList_v2::frequency_column));
        if (!source.isValid ()) continue;
        auto const& item = frequencies->frequency_list ()[source.row ()];
        rows << BandRow {item.frequency_, item.default_};
      }
    return rows;
  }

  // a frequency as the band buttons write it: Radio's MHz string in the dial's locale, without its
  // trailing zeros - "14,074 MHz" and "7,0475 MHz". keep leaves at least that many decimals, so that a
  // menu's column reads 7,056 7,071 7,080 rather than ending in "7,08"
  QString band_button_mhz (Radio::Frequency f, int keep = 0)
  {
    QLocale const locale;
    QString mhz {Radio::frequency_MHz_string (f, locale)};
    int const point = mhz.lastIndexOf (locale.decimalPoint ());
    if (point >= 0)
      {
        while (mhz.size () - point - 1 > keep && mhz.endsWith (locale.zeroDigit ())) mhz.chop (1);
        if (mhz.endsWith (locale.decimalPoint ())) mhz.chop (1);
      }
    return mhz + " MHz";
  }
}

void MainWindow::scheduleBandButtons ()
{
  auto * const frequencies = m_config.frequencies ();
  if (m_bandButtonsModel != frequencies)
    {
      for (auto const& connection : m_bandButtonsConnections) disconnect (connection);
      m_bandButtonsConnections.clear ();
      m_bandButtonsModel = frequencies;
      auto const later = [this] { m_bandButtonsTimer.start (); };
      m_bandButtonsConnections
        << connect (frequencies, &QAbstractItemModel::modelReset, this, later)
        << connect (frequencies, &QAbstractItemModel::layoutChanged, this, later)
        << connect (frequencies, &QAbstractItemModel::rowsInserted, this, later)
        << connect (frequencies, &QAbstractItemModel::rowsRemoved, this, later)
        << connect (frequencies, &QAbstractItemModel::dataChanged, this, later);
    }
  m_bandButtonsTimer.start ();
}

void MainWindow::rebuildBandButtons ()
{
  /* CE3TSK 2026-09-26, review: a right-click menu open over the old row goes with it - the band
     scheduler can switch the mode under an open menu, and its entries were the old list's: picked,
     one did nothing, or tuned a row the new list's menu would not have offered */
  if (m_bandChannelsMenu) m_bandChannelsMenu->close ();
  qDeleteAll (m_bandButtons);
  m_bandButtons.clear ();
  if (!bandButtonsShown ()) return;   // built when shown - on their own row or on the one row
  /* CE3TSK 2026-09-22: the rows marked default ("*"), in the everyday list AND in a contest's - both tables can
     mark and unmark them now (right click); a contest showed every row before. A list with no default row for the
     mode at all shows every row, so the row never comes up empty. 2026-09-26: the rule moved to bandchannels.h,
     beside the right click's, which offers the rows left without a button. */
  auto const wanted = band_button_frequencies (band_selector_rows (m_config.frequencies ()));
  QHash<QString, int> per_band;
  for (auto const f : wanted) ++per_band[m_config.bands ()->find (f)];
  static QRegularExpression const metre_band {R"(^\d+m$)"};
  for (auto const f : wanted)
    {
      auto const band = m_config.bands ()->find (f);
      bool const by_frequency {band.isEmpty () || per_band.value (band) > 1};
      QString label {band};
      if (by_frequency)
        {
          // two buttons on one band: name them by frequency, 50.313 and 50.323
          label = QString::number (f / 1e6, 'f', 6);
          while (label.endsWith ('0')) label.chop (1);
          if (label.endsWith ('.')) label.chop (1);
        }
      else if (metre_band.match (band).hasMatch ()) label.chop (1);   // 20m -> 20; 70cm stays as it is
      auto * const button = new QPushButton {label, ui->bandButtonsWidget};
      // the tooltip says what the label does not: the frequency of a band button, the band of a
      // frequency button
      if (by_frequency && !band.isEmpty ()) button->setToolTip (band);
      else button->setToolTip (band_button_mhz (f));
      button->setCheckable (true);
      button->setFocusPolicy (Qt::NoFocus);
      button->setProperty ("frequency", QVariant::fromValue<qulonglong> (f));
      connect (button, &QPushButton::clicked, this, [this, f] { selectBandButton (f); });
      button->setContextMenuPolicy (Qt::CustomContextMenu);   // CE3TSK 2026-09-26: the band's other frequencies
      connect (button, &QWidget::customContextMenuRequested, this, [this, button] (QPoint const& at) {
          showBandChannels (button, at);
        });
      ui->bandButtonsLayout->addWidget (button);
      m_bandButtons << button;
      /* CE3TSK 2026-09-18, review: these are made long after readSettings ran the narrow rules
         over the window, so each one is fitted as it is built and the filter is installed for
         it - otherwise they kept their full minimums under Narrow controls, and since the pane
         floor lets the column be dragged below its contents the row was clipped at the window
         edge instead of the drag stopping. fit_one is what the extraction made possible. */
      JTDX::fit_one (button);
    }
  JTDX::watch_narrow_labels (ui->bandButtonsWidget);
  shareButtonRow ();   // CE3TSK 2026-09-28: the band group's share of the one row
  highlightBandButton ();
}

/* CE3TSK 2026-09-26: a right click on a band button offers the band's other frequencies - the operator:
   "right click on 10m would present the 10m non default frequencies". They are the rows of the button's band
   that have no button of their own (bandchannels.h), written as the tooltips write a frequency, the one the
   dial is on ticked; picking one does what a left click does, i.e. what picking that row in the band
   selector does. A band with no other frequency says so in one greyed entry (the operator, same day: it
   opened nothing at first, which looked like a right click that had not worked).

   popup (), not exec (): the buttons are deleted and rebuilt from the list's signals - the band scheduler
   can switch the mode while the menu is open - and exec () would run that inside this button's own event
   handler. The rebuild closes the menu (m_bandChannelsMenu), so no entry of an old list can be picked. */
void MainWindow::showBandChannels (QPushButton * button, QPoint const& at)
{
  auto const bands = m_config.bands ();
  auto const channels = band_channel_frequencies (band_selector_rows (m_config.frequencies ()),
                                                  bands->find (button->property ("frequency").toULongLong ()),
                                                  [bands] (Radio::Frequency f) { return bands->find (f); });
  auto * const menu = new QMenu {this};
  menu->setAttribute (Qt::WA_DeleteOnClose);
  m_bandChannelsMenu = menu;
  if (channels.isEmpty ()) menu->addAction (tr ("No other frequencies"))->setEnabled (false);
  for (auto const f : channels)
    {
      auto * const action = menu->addAction (band_button_mhz (f, 3));
      action->setCheckable (true);
      action->setChecked (f == m_freqNominal);
      connect (action, &QAction::triggered, this, [this, f] { selectBandButton (f); });
    }
  /* the menu takes the pointer while it is over the button, so the button never hears it leave: it stayed
     drawn hovered - over the lit colour, and after the dial had moved to another band - until the pointer
     next crossed it (measured, tools/ui-check/bandchannels.sh). A popup covers what is under it, so the
     button is left now; the pointer coming back over it is an ordinary enter. */
  button->setAttribute (Qt::WA_UnderMouse, false);
  button->update ();
  menu->popup (button->mapToGlobal (at));
}

/* CE3TSK 2026-11-07: the modes with decoding presets, their Presets submenu and the refresh their Decode menu runs as it opens (the tick
   follows the settings, set by hand as well) - one table for the tooltip and the right click */
MainWindow::ModePresets MainWindow::modePresets (QAction const * mode) const
{
  for (auto const& e : {ModePresets {ui->actionFT8, ui->menuFT8_preset, &MainWindow::refreshDecodePreset},
                        ModePresets {ui->actionFT4, ui->menuFT4_preset, &MainWindow::refreshFT4Preset},
                        ModePresets {ui->actionFT2, ui->menuFT2_preset, &MainWindow::refreshFT2Preset},
                        ModePresets {ui->actionMSK144, ui->menuMSK144_preset, &MainWindow::refreshMSK144Preset},   // CE3TSK 2026-12-18
                        ModePresets {ui->actionQ65, ui->menuQ65_preset, &MainWindow::refreshQ65Preset}})   // CE3TSK 2026-12-27
    if (e.mode == mode) return e;
  return {nullptr, nullptr, nullptr};
}

/* CE3TSK 2026-11-07: a right click on a mode button: the mode's own presets, the Presets submenu's entries themselves (modepresets.h), their
   ticks refreshed first as the Decode menu does; picking one is picking it there. Any other mode: "No presets", greyed. The mode is not
   switched: the presets of FT4 can be set while FT8 runs, as from the Decode menu. popup () and the hover cleared, as showBandChannels ().
   CE3TSK 2026-11-08: the owner is the preset lamp too, with the mode in use (eventFilter ()). */
void MainWindow::showModePresets (QWidget * owner, QAction * mode, QPoint const& at)
{
  if (m_modePresetsMenu) m_modePresetsMenu->close ();
  auto const entry = modePresets (mode);
  if (entry.refresh) (this->*entry.refresh) ();
  auto * const menu = new QMenu {this};
  menu->setAttribute (Qt::WA_DeleteOnClose);
  m_modePresetsMenu = menu;
  mode_presets::fill (menu, entry.presets, tr ("No presets"));
  owner->setAttribute (Qt::WA_UnderMouse, false);
  owner->update ();
  menu->popup (owner->mapToGlobal (at));
}

void MainWindow::selectBandButton (Radio::Frequency frequency)
{
  auto const * const frequencies = m_config.frequencies ();
  for (int row = 0; row < frequencies->rowCount (); ++row)
    {
      auto const source = frequencies->mapToSource (frequencies->index (row, FrequencyList_v2::frequency_column));
      if (source.isValid () && frequencies->frequency_list ()[source.row ()].frequency_ == frequency)
        {
          // exactly what picking the row in the band selector does, as switch_mode () does it
          ui->bandComboBox->setCurrentIndex (row);
          on_bandComboBox_activated (row);
          break;
        }
    }
  highlightBandButton ();
}

void MainWindow::highlightBandButton ()
{
  if (m_bandButtons.isEmpty ()) return;
  QPushButton * exact {nullptr};
  QPushButton * same_band {nullptr};
  auto const band = m_config.bands ()->find (m_freqNominal);
  for (auto * const button : m_bandButtons)
    {
      auto const f = button->property ("frequency").toULongLong ();
      if (f == m_freqNominal) exact = button;
      else if (!same_band && !band.isEmpty () && m_config.bands ()->find (f) == band) same_band = button;   // out of band matches nothing
    }
  auto * const lit = exact ? exact : same_band;
  for (auto * const button : m_bandButtons) button->setChecked (button == lit);
}

/* CE3TSK 2026-10-20: band hopping - Tab 3 of the Tx tabs. The rules, and what WS's and JTDX_improved's versions taught,
   are in bandhopping.h; the plan is IMPROVED_FEATURES_PLAN.md, stage 1. The tab is built here rather than in
   mainwindow.ui: its check boxes are the FT8, FT4 and FT2 rows of the frequency table (the station's region) and are
   rebuilt with it, as the band buttons are. A hop is the scheduler's QSY (qsyTo ()), at the top of the minute. Tab 3 is
   no message tab: the messages sent stay Tab 1's or Tab 2's (messageTab ()). */
void MainWindow::buildHopTab ()
{
  m_hopTab = new QWidget;
  auto * const layout = new QVBoxLayout {m_hopTab};
  layout->setContentsMargins (2, 2, 2, 2);
  layout->setSpacing (2);
  auto * const scroll = new QScrollArea {m_hopTab};   // as many rows as the table has, in the tab's height
  /* the list takes the height the tab has; it does not ask for its rows (it scrolls). Asked, the scroll area answers
     with the list's height - Qt caps that at 24 lines, 408 px here - once it has recomputed the size hint it caches,
     and QTabWidget takes every page's hint as it is: the Tx tabs then asked for that height. The standard layout
     shares its height by stretch and showed nothing, but the alternative gives its Tx row what that row asks, and
     after a switch at run time the Rx Frequency window was squeezed (TODO.md 3.-165, the operator saw it). With the
     height ignored here - the page's own layout honours it, QTabWidget would not - the Tx tabs ask for Tab 1's height,
     as at every start before. */
  scroll->setSizePolicy (scroll->sizePolicy ().horizontalPolicy (), QSizePolicy::Ignored);   // the width as it was (3.-166 4)
  scroll->setWidgetResizable (true);
  scroll->setFrameShape (QFrame::NoFrame);
  scroll->setHorizontalScrollBarPolicy (Qt::ScrollBarAlwaysOff);
  m_hopList = new QWidget;
  scroll->setWidget (m_hopList);
  layout->addWidget (scroll, 1);
  auto * const row = new QHBoxLayout;
  row->setSpacing (4);
  m_hopInterval = new QComboBox {m_hopTab};
  m_hopInterval->addItem (tr ("Every minute"), 1);
  m_hopInterval->addItem (tr ("Every 2 minutes"), 2);
  m_hopInterval->setCurrentIndex (1);
  m_hopButton = new QPushButton {tr ("Band Hopping"), m_hopTab};
  m_hopButton->setCheckable (true);
  m_hopButton->setContextMenuPolicy (Qt::CustomContextMenu);   // a right click: the next one now, as in WS
  m_hopButton->setToolTip (wrap_tooltip (tr ("Moves the station through the frequencies ticked above - mode and dial - at "
                                             "the top of every minute or of every even minute (UTC), and listens there: "
                                             "with PSK Reporter, a look at the bands. A right click goes to the next one at "
                                             "once. Enable Tx, Tune, Halt Tx, Monitor off, opening a file or a band or mode "
                                             "changed by hand stops it. It needs rig control (CAT), and does not run in "
                                             "Hound mode, in a contest or with the band scheduler on.")));
  connect (m_hopButton, &QPushButton::clicked, this, &MainWindow::hopButtonClicked);
  connect (m_hopButton, &QWidget::customContextMenuRequested, this, [this] (QPoint const&) { hopRightClick (); });
  row->addWidget (m_hopInterval);
  row->addWidget (m_hopButton, 1);
  layout->addLayout (row);
  ui->tabWidget->addTab (m_hopTab, "3");
}

void MainWindow::rebuildHopList ()
{
  if (!m_hopList) return;
  // the table's rows of the station's region - the band selector's rule (FrequencyList_v2::filterAcceptsRow), every mode
  QList<band_hopping::Row> rows;
  auto const region = m_config.region ();
  for (auto const& item : m_config.frequencies ()->frequency_list ())
    if (IARURegions::ALL == region || IARURegions::ALL == item.region_ || region == item.region_)
      rows << band_hopping::Row {item.frequency_, Modes::name (item.mode_), item.default_, m_config.bands ()->find (item.frequency_)};
  /* the timer that brings this follows every change of the band selector's list - and a hop that changes the mode
     re-filters it: the boxes are made again only when what they offer has changed, so the tab keeps its scroll position */
  QStringList offer;
  for (auto const& mode : band_hopping::modes ())
    for (auto const& o : band_hopping::offered (rows, mode))
      offer << band_hopping::key (o.entry) + (o.byFrequency ? "f" : "b") + m_config.bands ()->find (o.entry.frequency);
  if (m_hopList->layout () && offer == m_hopOffer) return;
  m_hopOffer = offer;
  delete m_hopList->layout ();
  qDeleteAll (m_hopList->findChildren<QWidget *> (QString {}, Qt::FindDirectChildrenOnly));
  m_hopBoxes.clear ();
  auto * const grid = new QGridLayout {m_hopList};
  grid->setContentsMargins (2, 0, 2, 0);
  grid->setHorizontalSpacing (6);
  grid->setVerticalSpacing (0);
  int column {0};
  for (auto const& mode : band_hopping::modes ())
    {
      auto const offered = band_hopping::offered (rows, mode);
      if (offered.isEmpty ()) continue;
      grid->addWidget (new QLabel {mode, m_hopList}, 0, column);
      int line {1};
      for (auto const& o : offered)
        {
          QString const mhz {band_button_mhz (o.entry.frequency, 3)};   // "7,0475 MHz", the dial's locale
          QString label {m_config.bands ()->find (o.entry.frequency)};
          if (o.byFrequency) { label = mhz; label.chop (4); }
          auto * const box = new QCheckBox {label, m_hopList};
          QString const key {band_hopping::key (o.entry)};
          box->setToolTip (mhz + ' ' + mode);
          box->setProperty ("hopKey", key);
          box->setChecked (m_hopTicked.contains (key));
          box->setFocusPolicy (Qt::NoFocus);
          connect (box, &QCheckBox::toggled, this, &MainWindow::hopTicksChanged);
          grid->addWidget (box, line++, column);
          m_hopBoxes << box;
          JTDX::fit_one (box);   // made after readSettings ran the narrow rules over the window, as the band buttons are
        }
      ++column;
    }
  if (!column)
    {
      auto * const none = new QLabel {tr ("No FT8, FT4 or FT2 frequencies in Settings > Frequencies"), m_hopList};
      none->setWordWrap (true);
      grid->addWidget (none, 0, 0);
      column = 1;
    }
  grid->setRowStretch (grid->rowCount (), 1);
  grid->setColumnStretch (column, 1);
  JTDX::watch_narrow_labels (m_hopList);
}

void MainWindow::hopTicksChanged ()
{
  // each box speaks for its own entry: one the table does not show now (a contest's list, another region) keeps its tick
  for (auto const * const box : m_hopBoxes)
    {
      auto const key = box->property ("hopKey").toString ();
      if (box->isChecked ()) { if (!m_hopTicked.contains (key)) m_hopTicked << key; }
      else m_hopTicked.removeAll (key);
    }
}

bool MainWindow::hopping () const { return m_hopButton && m_hopButton->isChecked (); }

int MainWindow::messageTab () const { return m_messageTab; }

band_hopping::Gates MainWindow::hopGates () const
{
  band_hopping::Gates g;
  g.ticked = std::any_of (m_hopBoxes.begin (), m_hopBoxes.end (), [] (QCheckBox const * b) { return b->isChecked (); });
  g.rig = m_rigOk && !m_config.rig_name ().startsWith ("None");
  g.enableTx = m_enableTx;
  g.transmitting = m_transmitting || 1 == g_iptt;
  g.tuning = m_tune;
  g.monitoring = m_monitoring;
  g.filePlayback = m_diskData;
  g.hound = m_houndMode;
  g.contest = m_contest.running;
  g.scheduler = m_config.usesched ();
  return g;
}

QString MainWindow::hopRefusalText (band_hopping::Refusal refusal) const
{
  switch (refusal)
    {
    case band_hopping::Refusal::NothingTicked: return tr ("no frequency is ticked");
    case band_hopping::Refusal::NoRig: return tr ("it needs rig control (CAT)");
    case band_hopping::Refusal::EnableTx: return tr ("Enable Tx is on");
    case band_hopping::Refusal::Transmitting: return tr ("the station is transmitting");
    case band_hopping::Refusal::Tuning: return tr ("Tune is on");
    case band_hopping::Refusal::MonitorOff: return tr ("Monitor is off");
    case band_hopping::Refusal::FilePlayback: return tr ("a file is being decoded");
    case band_hopping::Refusal::Hound: return tr ("Hound mode is on");
    case band_hopping::Refusal::Contest: return tr ("a contest is running");
    case band_hopping::Refusal::Scheduler: return tr ("the band scheduler is on");
    case band_hopping::Refusal::None: break;
    }
  return {};
}

void MainWindow::hopButtonClicked (bool checked)
{
  if (!checked)
    {
      stopHopping ({});
      return;
    }
  auto const refusal = band_hopping::refusal (hopGates ());
  if (band_hopping::Refusal::None != refusal)
    {
      m_hopButton->setChecked (false);
      statusBar ()->showMessage (tr ("Band hopping not started: %1").arg (hopRefusalText (refusal)), 10000);
      if(m_config.write_decoded_debug()) writeToALLTXT("Band hopping not started: " + hopRefusalText (refusal));
      return;
    }
  m_hopLastMinute = -1;
  m_hopTimer.start ();
  if(m_config.write_decoded_debug()) writeToALLTXT("Band hopping started");
  waitCallCheck ();   // CE3TSK 2026-10-21 (3.-180, the review 3.-179 7): and Wait and Call ends
}

void MainWindow::stopHopping (QString const& why)
{
  m_hopTimer.stop ();
  if (m_hopButton) m_hopButton->setChecked (false);
  if (!why.isEmpty ()) statusBar ()->showMessage (tr ("Band hopping stopped: %1").arg (why), 10000);
  if(m_config.write_decoded_debug()) writeToALLTXT("Band hopping stopped" + (why.isEmpty () ? QString {} : ": " + why));
}

// m_hopTimer, four times a second while hopping: at the top of the minute it is due (bandhopping.h), the station's state
// is asked once more, and the hop is made - or hopping stops, saying why
void MainWindow::hopTick ()
{
  if (!hopping ())
    {
      m_hopTimer.stop ();
      return;
    }
  auto const now = m_jtdxtime->currentDateTimeUtc2 ().time ();
  int const minute {now.hour () * 60 + now.minute ()};
  if (!band_hopping::due (minute, now.second (), m_hopInterval->currentData ().toInt (), m_hopLastMinute)) return;
  m_hopLastMinute = minute;
  auto const refusal = band_hopping::refusal (hopGates ());
  if (band_hopping::Refusal::None != refusal)
    {
      stopHopping (hopRefusalText (refusal));
      return;
    }
  hopNow ();
}

// the button's right click: a hop now - asking the station's state first, as the timer does (a change of state that has
// no stop of its own - Hound, a contest, the scheduler, the rig lost - is found at the next due minute, and the right
// click must not hop past it), and standing for the minute it falls in, or the next (review 3.-155 5)
void MainWindow::hopRightClick ()
{
  if (!hopping ()) return;
  auto const refusal = band_hopping::refusal (hopGates ());
  if (band_hopping::Refusal::None != refusal)
    {
      stopHopping (hopRefusalText (refusal));
      return;
    }
  auto const now = m_jtdxtime->currentDateTimeUtc2 ().time ();
  int const minute {band_hopping::minute_of_manual_hop (now.hour () * 60 + now.minute (), now.second ())};
  if (minute >= 0) m_hopLastMinute = minute;
  hopNow ();
}

void MainWindow::hopNow ()
{
  QList<band_hopping::Entry> ticked;
  for (auto const * const box : m_hopBoxes)
    if (box->isChecked ()) ticked << band_hopping::from_key (box->property ("hopKey").toString ());
  ticked = band_hopping::in_order (ticked);
  /* from where the station is now. An entry whose mode is refused (the contest lock, the transmit gate) is skipped, as the
     scheduler skips one, and the one after it tried - each at most once. The hop's own band change is not the operator's
     (m_ownChange, band_changed ()); its mode is triggered only when it differs, so a hop within the mode is a plain QSY. */
  band_hopping::Entry here {m_freqNominal, m_mode};
  for (int tries = 0; tries < ticked.size (); ++tries)
    {
      int const i {band_hopping::next (ticked, here)};
      if (i < 0) break;
      auto const entry = ticked[i];
      bool done;
      {
        band_hopping::OwnChange const own {m_ownChange};
        done = qsyTo (entry.mode == m_mode ? QString {} : entry.mode, entry.frequency,
                      "Band hopping entry skipped, mode not available now: " + band_hopping::key (entry), "band hopping");
      }
      if (done) return;
      here = entry;
    }
  stopHopping (ticked.isEmpty () ? hopRefusalText (band_hopping::Refusal::NothingTicked)
                                 : tr ("the mode of no ticked frequency is available now"));
}

/* CE3TSK: tuning from the dial frequency's label, with the mouse wheel (2026-09-15) and with clicks
   (2026-09-28). Over one of the three kHz digits after the decimal point - in "7.074 000" the 0,
   the 7 and the 4 - a notch or a click moves the dial by 100, 10 or 1 kHz; anywhere else on the
   label by 1 kHz, as the 1 kHz digit does. The wheel up and a right click step up, the wheel down
   and a left click down. The steps carry the way a sum does (7.079 + 1 kHz = 7.080) and a step
   that would take the dial out of the band it is in is refused; dialtuning.h has the rules and
   test_dialtuning pins them. Steps in a burst show on the display at once and reach the rig as one
   QSY 200 ms after the last, through band_changed () like the band selector; until the rig reports
   the new frequency the display holds the target. Nothing happens while transmitting or tuning -
   but the label keeps its clicks even then: a right click that went on to the main window would
   clear the DX call there whenever the Clear DX button has the focus (mousePressEvent). */
bool MainWindow::dialFrequencyWheel (QWheelEvent * event)
{
  if (m_transmitting || m_tune) return false;
  m_dialWheelDelta += event->angleDelta ().y ();
  int const notches {m_dialWheelDelta / 120};
  if (!notches) return true;   // part of a notch, from a touchpad
  m_dialWheelDelta -= notches * 120;
  dialStep (notches * dialStepAt (event->position ().toPoint ().x ()));
  return true;
}

// a press, or the second press of a double click: two quick clicks are two steps
bool MainWindow::dialFrequencyClick (QMouseEvent * event)
{
  int const direction {dial_click_direction (event->button ())};
  if (!direction) return false;
  if (!m_transmitting && !m_tune) dialStep (direction * dialStepAt (event->pos ().x ()));
  return true;
}

qint64 MainWindow::dialStepAt (int x) const
{
  auto const * const label = ui->labDialFreq;
  auto const text = label->text ();
  QFontMetrics const metrics {label->font ()};
  int const margin {label->margin ()};
  auto const area = label->contentsRect ().adjusted (margin, margin, -margin, -margin);
  int const left {area.left () + (area.width () - metrics.horizontalAdvance (text)) / 2};   // the .ui centres the text
  return dial_step_at (text, metrics, left, x);
}

void MainWindow::dialStep (qint64 hz)
{
  Frequency const from {dialWheelHolding () ? m_dialWheelTarget : m_freqNominal};
  auto const * const bands = m_config.bands ();
  auto const to = dial_step_target (from, hz, [bands] (Frequency f) { return bands->find (f); });
  if (!to) return;   // no frequency yet, or the step leaves the band
  m_dialWheelTarget = to;
  m_dialWheelClock.start ();
  m_dialWheelTimer.start ();
  displayDialFrequency ();
}

void MainWindow::applyDialWheel ()
{
  auto const target = m_dialWheelTarget;
  if (m_transmitting || m_tune || target == m_freqNominal) return;
  m_bandEdited = true;
  band_changed (target); if(m_config.write_decoded_debug()) writeToALLTXT("Band changed from the dial (wheel or click), frequency: " + QString::number(target));
  m_dialWheelClock.start ();   // hold the target on the display while the rig catches up
  displayDialFrequency ();
}

/* CE3TSK: a double click on the DX Call button, or on the callsign box beside it, opens the call's
   qrz.com page - https://www.qrz.com/db/CE3TSK. A compound call keeps its slash exactly as it is:
   qrz.com answers /db/VP2E/CE3TSK but returns 404 for the percent-encoded %2F, and the box's
   validator allows only letters, digits and '/', so nothing here needs encoding. An empty box does
   nothing. The button's other actions are untouched: a double click delivers a single clicked (),
   which spots to dxsummit as before when that is enabled, and m_spotDXsummit stops a second spot. */
void MainWindow::lookupDxCallOnQrz ()
{
  auto const call = ui->dxCallEntry->text ().trimmed ().toUpper ();
  if (call.isEmpty ()) return;
  QDesktopServices::openUrl (QUrl {"https://www.qrz.com/db/" + call});
}

bool MainWindow::dialWheelHolding () const
{
  return m_dialWheelClock.isValid () && m_dialWheelClock.elapsed () < 1500 && !m_transmitting;
}

/* CE3TSK: the dark style was switched - from Settings, the first-run colour offer or View > Use
   dark style. The decoded lines already on screen carry the colors of the style they were
   written under, baked into their HTML - after the switch they are the wrong ones (a dark
   country column on a white background, and worse the other way). DisplayText keeps no source
   rows, and Radio::convert_dark clamps at 0 so it cannot be inverted, so the only honest option
   is to start both windows again. */
void MainWindow::darkStyleChanged ()
{
  m_useDarkStyle = m_config.useDarkStyle(); setDecodeMenuColours();
  // the windows colour each new line from the style flag they copied in setConfiguration ()
  ui->decodedTextBrowser->setConfiguration (&m_config);
  ui->decodedTextBrowser2->setConfiguration (&m_config);
  ui->decodedTextBrowser->setContest (m_contest);    // (2026-12-14) and the rules in force, Q65 Pileup's (refreshSpecialOp ())
  ui->decodedTextBrowser2->setContest (m_contest);
  ui->actionUse_dark_style->setChecked (m_useDarkStyle);
  ui->decodedTextBrowser->clear(); ui->decodedTextBrowser2->clear();
  styleChanged();
}

/* CE3TSK: View > Use dark style, the same switch as the check box in Settings, General */
void MainWindow::on_actionUse_dark_style_triggered (bool checked)
{
  m_config.set_dark_style (checked);
  if (m_config.useDarkStyle () != m_useDarkStyle)
    {
      darkStyleChanged ();
      if(m_config.write_decoded_debug()) writeToALLTXT("Both windows cleared, triggered by dark style change");
    }
  else ui->actionUse_dark_style->setChecked (m_useDarkStyle);   // the style could not be switched
}

void MainWindow::styleChanged()
{
  updateTimingLamps();   // CE3TSK: the lamps carry their own palette, light and dark

  ui->pbTxLock->setChecked(m_lockTxFreq);
  on_pbTxLock_clicked(m_lockTxFreq);
  ui->tx5->setStyleSheet(QString("QComboBox {selection-background-color: %1;background: %1}").arg(Radio::convert_dark("#ffffff",m_useDarkStyle)));
  /* CE3TSK 2026-10-12: the boxes' colours for the style - and the CQ selected again, as the boxes' slots,
     called here for the colours, always did: the second tab first (selectCqAgain ()) */
  showCqWord ();
  if (1 != m_cqdir.length ()) selectCqAgain (true);
  if(!m_uploadSpots) ui->cbUploadWSPR_Spots->setStyleSheet(QString("QCheckBox{background: %1}").arg(Radio::convert_dark("#ffff00",m_useDarkStyle)));
  ui->label_4->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#aabec8",m_useDarkStyle)));
  ui->label_9->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#aabec8",m_useDarkStyle)));
  ui->label_10->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#aabec8",m_useDarkStyle)));
  if (!m_mode.startsWith ("WSPR")) {
	if (m_config.prompt_to_log ()) { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#99ff99",m_useDarkStyle))); }
	else if (m_config.autolog ()) { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#9999ff",m_useDarkStyle))); }
	else { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#ffffff",m_useDarkStyle))); }
  }
setDxCallEntryColour (m_dxCallEntryColour.isEmpty () ? QString {"#ffffff"} : m_dxCallEntryColour);
setEnableTxButtonStyle ();
  /* CE3TSK: the Ko-fi artwork has a light and a dark variant, swap with the style */
  if (auto * kofi = ui->menuBar->findChild<QToolButton *> ("kofiButton"))   // in the corner's container since 2026-09-22
    kofi->setIcon (QIcon {m_useDarkStyle ? ":/support_cup_dark.png" : ":/support_cup_light.png"});
  if (m_updateButton) paintUpdateIcon (m_updatePulse.isActive () ? updatePulsePhase () : 0.0);
  setLastLogdLabel();
  setAutoSeqButtonStyle(m_autoseq);
  setSpotButtonStyle ();
//  ui->txrb1->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
//  ui->txrb2->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
//  ui->txrb3->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
//  ui->txrb4->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
//  ui->txrb5->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
//  ui->txrb6->setStyleSheet(QString("QRadioButton::indicator:checked:disabled{background: %1;width: 6px;height: 6px;border-radius: 3px;margin-left: 3px}").arg(Radio::convert_dark("#222222",m_useDarkStyle)));
  if(m_autoseq && !m_autoTx) ui->AutoTxButton->setStyleSheet(QString("QPushButton{color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffbbbb",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
  else ui->AutoTxButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->tuneButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#ff0000",m_useDarkStyle)));
  ui->monitorButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  if (m_hopButton) m_hopButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));   // CE3TSK 2026-10-20
  ui->bypassButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->singleQSOButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->AnsB4Button->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->swlButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->filterButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->AGCcButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  ui->hintButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ff00",m_useDarkStyle)));
  stationSyncPaint ();   // CE3TSK 2026-10-23: Sync green when checked, light blue while a station sync lasts
  if (m_swrShown) swrLabel (m_swrShown);   // CE3TSK 2026-10-23 (3.-197): the SWR label's yellow or red in the new style
  /* CE3TSK 2026-09-28: the band and mode buttons light up in the green of AnsB4 and the other toggles above, not
     the style's grey - the operator: "all 3 should use the green highlight that is used elsewhere e.g. AnsB4 instead
     of the grey one". Set on the two rows rather than on each button: it reaches every button they hold, the band
     buttons that are rebuilt with the list included, in both layouts (two rows or one), and it stays clear of the
     buttons' own sheets, which the narrow-label rules write (uilimits.h). The nearer sheet wins over the
     application's, as each toggle's own does. */
  auto const lit = QString ("QPushButton:checked{background: %1}").arg (Radio::convert_dark ("#00ff00", m_useDarkStyle));
  ui->modeButtonsWidget->setStyleSheet (lit);
  ui->bandButtonsWidget->setStyleSheet (lit);
  ui->DecodeButton->setStyleSheet(QString("QPushButton:checked{background: %1}").arg(Radio::convert_dark("#00ffff",m_useDarkStyle)));
  /* CE3TSK: the colours that follow a state rather than the style alone, painted again so a switch
     looks the way a fresh start in the new style would (see setRigLamp) */
  if (!m_rigLampColour.isEmpty ()) setRigLamp (m_rigLampColour);
  if (!m_bandLabelColour.isEmpty ()) setBandLabelColour (m_bandLabelColour);
  if (!m_mode.isEmpty ()) setModeLabelStyle (m_mode);
  setClockStyle (true);   // the clock, and in WSPR the TX minute button
  if (!m_mode.startsWith ("WSPR")) setMinButton ();
  setProgressBarStyle ();
  setTxStatusColour (m_txStatusColour);
  if (!ui->HoundButton->styleSheet ().isEmpty ()) setHoundButtonStyle ();
  if (m_txbColorSet) setTxMsgBtnColor ();
  on_tx5_currentTextChanged (ui->tx5->currentText ());
  on_freeTextMsg_currentTextChanged (ui->freeTextMsg->currentText ());
  if (!ui->bandComboBox->lineEdit ()->styleSheet ().isEmpty ())   // out of band
    ui->bandComboBox->lineEdit ()->setStyleSheet (QString("QLineEdit {color: %1; background-color : %2}").arg(Radio::convert_dark("#ffff00",m_useDarkStyle),Radio::convert_dark("#ff0000",m_useDarkStyle)));
  if (Qt::RichText == ui->decodedTextLabel->textFormat ()) updateDecodeLabel ();   // Avg= and Lag= carry colours
  m_wideGraph->setDarkStyle(m_useDarkStyle);
  if (m_receptionMap) m_receptionMap->setDarkStyle (m_useDarkStyle);   // CE3TSK 2026-11-16 (TODO.md 3.-260)
  statusUpdate ();
}

void MainWindow::statusChanged()
{
  statusUpdate ();
  QFile f {m_config.temp_dir ().absoluteFilePath ("wsjtx_status.txt")};
  if(f.open(QFile::WriteOnly | QIODevice::Text)) {
    QTextStream out(&f);
    out << qSetRealNumberPrecision (12) << (m_freqNominal / 1.e6)
        << ";" << m_mode << ";" << m_hisCall << ";"
        << ui->rptSpinBox->value() << ";" << m_modeTx <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

    f.close();
  } else {
    JTDXMessageBox::warning_message (this, "", tr ("File Open Error")
                                 , tr ("Cannot open \"%1\" for append: %2")
                                 .arg (f.fileName ()).arg (f.errorString ()));
  }
}

bool MainWindow::eventFilter(QObject *object, QEvent *event)  //eventFilter()
{
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): the keys JTTY's Tx box may not take for text. (Step 2b: Enter and
     Ctrl+Up / Ctrl+Down, which stood here, are taken before the box sees them, with the mode's other keys -
     jttymacros.h; with "Enter sends message" off Enter comes through, and is the box's own: a line's end. F9 and
     Esc the box does not take: they reach keyPressEvent ().) */
  if (object == m_jttyBox && m_jttyTx && QEvent::KeyPress == event->type ())
    {
      auto const * const key = static_cast<QKeyEvent const *> (event);
      /* (the review of step 2a; WSJT-X keeps them out the same way) no Undo or Redo while a part of the box is
         locked: the lock's own guard takes a wrong edit back with undo (), and the operator's undo goes the other
         way - through the sent text's colours and, the stack quiet, into the sent text itself */
      if (m_jttyTx->committedLength () > 0 && (key->matches (QKeySequence::Undo) || key->matches (QKeySequence::Redo))) return true;
    }
  switch (event->type())
    {
    case QEvent::WindowActivate:
      txwatchdog (false);
      break;
    case QEvent::KeyPress:
      // fall through
    case QEvent::MouseButtonPress:
      txwatchdog (false);
      // CE3TSK 2026-09-28: a click on the dial frequency steps it (the key press falls through to here)
      if (event->type () == QEvent::MouseButtonPress && object == ui->labDialFreq
          && dialFrequencyClick (static_cast<QMouseEvent *> (event))) return true;
      // CE3TSK 2026-10-23: Ctrl + click on Sync syncs to the station in DX Call (stationsync.h) - taken here, so that the
      // button is not checked for the average Sync
      if (event->type () == QEvent::MouseButtonPress && object == ui->syncButton
          && static_cast<QMouseEvent *> (event)->button () == Qt::LeftButton
          && (static_cast<QMouseEvent *> (event)->modifiers () & Qt::ControlModifier))
        {
          stationSyncRequest ();
          return true;
        }
      break;

    case QEvent::ChildAdded:
      // ensure our child widgets get added to our event filter
      add_child_to_event_filter (static_cast<QChildEvent *> (event)->child ());
      break;

    case QEvent::ChildRemoved:
      // ensure our child widgets get d=removed from our event filter
      remove_child_from_event_filter (static_cast<QChildEvent *> (event)->child ());
      break;

    case QEvent::ToolTip:
      if(!m_showTooltips) return true;
      break;

    case QEvent::ContextMenu:
      /* CE3TSK 2026-11-08, the operator: "add the right click preset feature to the preset lamp, i.e. it will show the preset menu of the
         currently chosen mode" - the mode buttons' popup, for m_mode. Taken here: outside FT8, FT4, FT2 and MSK144 the lamp is greyed, and a disabled
         widget's own event () drops the right click, while its event filter still sees it - so there it says No presets, greyed, as a mode
         button without presets does. */
      if (object == ui->labelPreset)
        {
          showModePresets (ui->labelPreset, modeAction (m_mode), static_cast<QContextMenuEvent *> (event)->pos ());
          return true;   // taken: nothing under the lamp gets it too
        }
      break;

    case QEvent::Wheel:
      // CE3TSK 2026-12-28: the wheel over page "Q" or "M" picks nothing - a T/R period or a sub-mode changed ends a transmission
      if (object->parent () && (object->parent () == m_q65Page || object->parent () == m_mskPage)) return true;
      // CE3TSK: the wheel over the dial frequency tunes it
      if (object == ui->labDialFreq && dialFrequencyWheel (static_cast<QWheelEvent *> (event))) return true;
      break;

    case QEvent::MouseButtonDblClick:
      // CE3TSK 2026-09-28: Qt makes the second of two quick presses a double click - still a step
      if (object == ui->labDialFreq && dialFrequencyClick (static_cast<QMouseEvent *> (event))) return true;
      // CE3TSK 2026-10-23: a second quick Ctrl + click on Sync is one more request, never a check of the button
      if (object == ui->syncButton && (static_cast<QMouseEvent *> (event)->modifiers () & Qt::ControlModifier))
        {
          if (static_cast<QMouseEvent *> (event)->button () == Qt::LeftButton) stationSyncRequest ();
          return true;
        }
      // CE3TSK: the DX Call button or the callsign box looks the call up on qrz.com
      if (object == ui->pbSpotDXCall || object == ui->dxCallEntry)
        {
          lookupDxCallOnQrz ();
          if (object == ui->pbSpotDXCall) return true;   // the box keeps its own word selection
        }
      break;

    default: break;
    }

  return QObject::eventFilter(object, event);
}

void MainWindow::createStatusBar()                           //createStatusBar
{
  statusBar()->setMinimumHeight (30);
  statusBar()->setContentsMargins(2,1,2,2);

  tx_status_label->setAlignment(Qt::AlignHCenter);
  tx_status_label->setAlignment(Qt::AlignVCenter);
  tx_status_label->setContentsMargins(1,1,1,1); //(int left, int top, int right, int bottom)
  tx_status_label->setMinimumSize(QSize(150,20));
  setTxStatusColour ("#00ff00");
  tx_status_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(tx_status_label);

  mode_label->setAlignment(Qt::AlignHCenter);
  mode_label->setAlignment(Qt::AlignVCenter);
  mode_label->setContentsMargins(1,1,1,1);
  mode_label->setMinimumSize(QSize(63,20));
  mode_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(mode_label);

  last_tx_label->setAlignment(Qt::AlignHCenter);
  last_tx_label->setAlignment(Qt::AlignVCenter);
  last_tx_label->setContentsMargins(1,1,1,1);
  last_tx_label->setMinimumSize(QSize(140,20));
  last_tx_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(last_tx_label);

  txwatchdog_label->setAlignment(Qt::AlignHCenter);
  txwatchdog_label->setAlignment(Qt::AlignVCenter);
  txwatchdog_label->setContentsMargins(1,1,1,1);
  txwatchdog_label->setMinimumSize(QSize(52,20));
  txwatchdog_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(txwatchdog_label);
  update_watchdog_label ();

  /* CE3TSK 2026-10-21: Wait and Call (waitcall.h) - "Wait and Call K1ABC: waiting" or "calling 3/6" while it is on; its
     text's width where there is room, cut short where there is not: a minimum of its own, not its text's, so it never
     widens the window (an Ignored width policy gave it none at all) */
  waitcall_label = new QLabel {""};
  waitcall_label->setAlignment(Qt::AlignCenter);
  waitcall_label->setContentsMargins(1,1,1,1);
  waitcall_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  waitcall_label->setMinimumWidth(1);
  waitcall_label->setVisible(false);
  statusBar()->addWidget(waitcall_label);

  /* CE3TSK 2026-12-13 (TODO.md 3.-390, the review of the change): ALL.TXT cannot be written - the lasting sign. The
     box that says so comes once and may be answered unread; this stands for as long as the file cannot be opened
     (openAllTxt () shows and hides it). The file's own name, in no language's words; a permanent field, so that a
     passing message of the status bar does not cover it. */
  alltxt_label = new QLabel {"ALL.TXT"};
  alltxt_label->setAlignment (Qt::AlignCenter);
  alltxt_label->setContentsMargins (4, 1, 4, 1);
  alltxt_label->setFrameStyle (QFrame::Panel | QFrame::Sunken);
  alltxt_label->setStyleSheet ("QLabel{background-color: #d00000; color: #ffffff; font-weight: bold}");
  alltxt_label->setVisible (false);
  statusBar ()->addPermanentWidget (alltxt_label);



  statusBar()->addWidget(progressBar,1);
  progressBar->setMinimumWidth(40);
  progressBar->setFormat("%v/"+QString::number(m_TRperiod));

  lastlogged_label->setAlignment(Qt::AlignHCenter);
  lastlogged_label->setAlignment(Qt::AlignVCenter);
  lastlogged_label->setContentsMargins(1,1,1,1);
  lastlogged_label->setMinimumSize(QSize(76,20));
  lastlogged_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(lastlogged_label);

  date_label->setAlignment(Qt::AlignHCenter);
  date_label->setAlignment(Qt::AlignVCenter);
  date_label->setContentsMargins(1,1,1,1);
  date_label->setMinimumSize(QSize(76,20));
  date_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(date_label);


  qso_count_label->setAlignment(Qt::AlignHCenter);
  qso_count_label->setAlignment(Qt::AlignVCenter);
  qso_count_label->setContentsMargins(1,1,1,1);
  qso_count_label->setMinimumSize(QSize(100,20));
  qso_count_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  statusBar()->addWidget(qso_count_label);

  /* CE3TSK: contest score, rightmost and hidden unless a contest is running */
  contest_score_label->setAlignment(Qt::AlignHCenter);
  contest_score_label->setAlignment(Qt::AlignVCenter);
  contest_score_label->setContentsMargins(1,1,1,1);
  contest_score_label->setMinimumSize(QSize(150,20));
  contest_score_label->setFrameStyle(QFrame::Panel | QFrame::Sunken);
  contest_score_label->setVisible(false);
  statusBar()->addWidget(contest_score_label);
 }

bool MainWindow::subProcessFailed (QProcess * process, int exit_code, QProcess::ExitStatus status)
{
  if (m_valid && (exit_code || QProcess::NormalExit != status))
    {
      QStringList arguments;
      for (auto argument: process->arguments ())
        {
          if (argument.contains (' ')) argument = '"' + argument + '"';
          arguments << argument;
        }
      JTDXMessageBox::critical_message (this, "", tr ("Subprocess Error")
                                    , tr ("Subprocess failed with exit code %1")
                                    .arg (exit_code)
                                    , tr ("Running: %1\n%2")
                                    .arg (process->program () + ' ' + arguments.join (' '))
                                    .arg (QString {process->readAllStandardError()}));
      return true;          // ensures exit if still constructing
    }
  return false;  
}

/* CE3TSK 2026-09-25: is the decoder beside us OUR decoder, of this build? jtdx writes commons.h's
   dec_data into the shared segment and jtdxjt9 reads jt9com.f90's copy of it; the two are separate
   files that must agree, and this fork has changed that block six times. A stale jtdxjt9 from an
   older build - or stock JTDX's, or WSJT-X's, found first in the install directory - reads the
   audio at the wrong offsets and decodes rubbish, silently. So the decoder is asked who it is
   before any decoding starts: `jtdxjt9 -v` prints name, version, the fingerprint of the interface
   declarations (CMake/InterfaceFingerprint.cmake) and sizeof(dec_data). Anything but an exact
   match is fatal - with the numbers on screen, because "it decodes nothing" is what the operator
   would otherwise have to diagnose. A decoder that does not know -v at all is not ours. */
void MainWindow::check_decoder_identity (QString const& program)
{
  /* CE3TSK: the one way out, for the author's own experiments - deploying a decoder built from a
     different tree on purpose. Off by default, and it says so on stderr when it is used, because a
     silent escape hatch is how a mismatched pair ends up on the air. */
  if (qEnvironmentVariableIsSet ("JTDX_NO_DECODER_CHECK"))
    {
      // std::cerr, not qDebug: QT_NO_DEBUG_OUTPUT compiles qDebug out of a release build, which
      // would make the one escape hatch completely silent (review 2026-09-25)
      std::cerr << "JTDX_NO_DECODER_CHECK is set: the decoder's identity is NOT checked\n";
      return;
    }
  QString const expected {QString {"%1 jtdxjt9 %2 iface=%3 dec_data=%4"}
      .arg (PROJECT_NAME).arg (version (true)).arg (JTDX_IFACE_HASH)
      .arg (static_cast<qulonglong> (sizeof (struct dec_data)))};
  QProcess ask;
  /* CE3TSK: probe from the temp directory. An older decoder - exactly the case this check exists
     for - answers an unknown option by exporting FFTW wisdom to an uninitialised file name, and
     it would drop that junk file wherever this program was started, usually the operator's home
     (review 2026-09-25). */
  /* ... but only into a directory that is really there. QProcess reports "failed to start" when
     it cannot change into the working directory, and a probe that cannot run would refuse a pair
     that is perfectly good. Measured with Qt 5.15: TMPDIR naming nothing usable makes
     QDir::tempPath () return an EMPTY string - not the bad path - and an empty working directory
     means "do not change", so the probe still runs. QDir {""}.exists () is true (it is the
     current directory), which is why this asks QFileInfo instead (review 2026-09-26). */
  auto const probe_dir = QDir::tempPath ();
  if (!probe_dir.isEmpty () && QFileInfo {probe_dir}.isDir ()) ask.setWorkingDirectory (probe_dir);
  ask.start (program, QStringList {"-v"}, QIODevice::ReadOnly);
  QString answer;
  QString trouble;
  bool could_not_run {false};
  QString why;            // what Qt says when the process never starts - the only fact we have
  if (!ask.waitForStarted (5000))
    {
      could_not_run = true;
      why = ask.errorString ();
      trouble = tr ("It could not be started at all.");
    }
  else if (!ask.waitForFinished (10000))
    {
      ask.kill ();
      ask.waitForFinished (1000);
      // a decoder stalled on a hung mount cannot be diagnosed as the wrong build either
      // (review 2026-09-25)
      could_not_run = true;
      trouble = tr ("It did not answer.");
    }
  else
    {
      answer = QString::fromLocal8Bit (ask.readAllStandardOutput ()).split ('\n').value (0).trimmed ();
      if (answer.isEmpty ())   // stock JTDX and WSJT-X put "unrecognised option" on stderr
        {
          answer = QString::fromLocal8Bit (ask.readAllStandardError ()).split ('\n').value (0).trimmed ();
        }
      if (answer == expected) return;                  // the ordinary case: nothing to say
      /* Ours answers "<name> jtdxjt9 <version> iface=... dec_data=...". Anything that does not
         begin that way is a different program - stock JTDX's decoder, WSJT-X's jt9 (both print
         " error: unrecognised option: -v" and still exit 0), or one of ours from before this
         check existed. If it does begin that way, it is ours and the rest of the line says what
         differs, which the details below show side by side. */
      if (ask.exitStatus () != QProcess::NormalExit)
        {
          could_not_run = true;
          trouble = tr ("It was killed before it could answer.");
        }
      else if (ask.exitCode () != 0)
        {
          could_not_run = true;
          // a correct decoder that cannot start - a missing libgfortran, say - must not be
          // diagnosed as somebody else's program (review 2026-09-25)
          trouble = tr ("It failed to run; it ended with code %1.").arg (ask.exitCode ());
        }
      else if (answer.startsWith (QString {"%1 jtdxjt9 "}.arg (PROJECT_NAME)))
        {
          trouble = tr ("It is a %1 decoder, but not this build's.").arg (PROJECT_NAME);
        }
      else
        {
          trouble = tr ("It does not identify itself as this program's decoder, so it is another "
                        "program - a stock JTDX or WSJT-X decoder, or one older than this check.");
        }
    }
  /* CE3TSK: the advice has to match the fault. Redeploying the pair fixes a mismatch; it does
     nothing for a decoder that cannot start because a library is missing (review 2026-09-25). */
  // a non-executable file, a missing file, an empty file and a directory all answer nothing: what
  // tells them apart is Qt's own reason, so show that instead of "(no answer)" (review 2026-09-25)
  auto const shown = !answer.isEmpty () ? answer : (why.isEmpty () ? tr ("(no answer)") : why);
  QString details;
  if (could_not_run)
    {
      details = tr ("Expected: %1\nFound:    %2\n\nDecoder: %3\n\nThat is the decoder's own "
                    "error. Put right whatever stops it starting - a missing library, a broken "
                    "install, no permission to run it - and start again.")
        .arg (expected).arg (shown).arg (program);
    }
  else
    {
      details = tr ("Expected: %1\nFound:    %2\n\nDecoder: %3\n\nDeploy jtdx and jtdxjt9 from "
                    "the same build, and make sure no other JTDX or WSJT-X decoder is in that "
                    "directory.")
        .arg (expected).arg (shown).arg (program);
    }
  /* CE3TSK: the opening sentence has to match the fault too - telling an operator whose decoder
     died on a missing library that it "is not the one it was built with" sends them to redeploy a
     pair that is already right (review 2026-09-25). */
  auto const headline = could_not_run
      ? tr ("The decoder beside this program could not be run, so this program cannot decode "
            "anything.")
      : tr ("The decoder beside this program is not the one it was built with, so decoding would "
            "be wrong or silent.");
  JTDXMessageBox::critical_message (this, tr ("Wrong decoder"), headline + "\n\n" + trouble,
                                    details);
  // the same fact the dialog shows, so a run from a terminal - where main.cpp prints this and
  // nothing else - is as diagnosable as the dialog is (review 2026-09-26)
  auto const logged = answer.isEmpty () ? why : answer;
  throw std::runtime_error {"wrong decoder: expected [" + expected.toStdString ()
      + "] found [" + logged.toStdString () + "] at " + program.toStdString ()};
}

void MainWindow::subProcessError (QProcess * process, QProcess::ProcessError)
{
  if (m_valid)
    {
      QStringList arguments;
      for (auto argument: process->arguments ())
        {
          if (argument.contains (' ')) argument = '"' + argument + '"';
          arguments << argument;
        }
      JTDXMessageBox::critical_message (this, "", tr ("Subprocess error")
                                    , tr ("Running: %1\n%2")
                                    .arg (process->program () + ' ' + arguments.join (' '))
                                    .arg (process->errorString ()));
      QTimer::singleShot (0, this, SLOT (close ()));
      m_valid = false;              // ensures exit if still constructing
    }
}

void MainWindow::closeEvent(QCloseEvent * e)
{
  m_valid = false;              // suppresses subprocess errors
  if (m_jttyTx) m_jttyTx->closing ();   // CE3TSK 2026-12-07 (JTTY step 2a): nothing more is taken for transmission
  /* CE3TSK 2026-10-16 (TODO 3.-113, the review 3.-111 G9): a QSY held back for the PTT (rigreport.h (c)) is not sent after
     the rig is closed below - setRig () opens a closed rig again (Configuration::transceiver_online ()) */
  m_pendingQsy.drop ();
  if(m_config.clear_DX_exit())
    {
      clearDX ("");
    }
  /* CE3TSK 2026-10-21 (TODO.md 3.-175, the review 3.-174 1): closed while transmitting - the Tx audio stopped at once,
     before the rig, as a transmission's end does it (stopTx ()): the rig's stop brings a "Fake It" rig back to the
     receive dial (EmulateSplitTransceiver::stop ()), and a rig keyed by VOX - its PTT "None" to Hamlib - went on
     transmitting the audio still playing there, ~1 kHz off its frequency, until the audio ended with the program */
  ptt1Timer.stop ();   // CE3TSK 2026-12-05 (TODO.md 3.-363): nor is an audio's start left waiting behind the program's close
  if (m_transmitting || m_tune || g_iptt == 1)
    {
      if (m_tci) Q_EMIT m_config.transceiver_modulator_stop (true);   // quick: the audio not played out
      else Q_EMIT endTransmitMessage (true);
    }
  /* CE3TSK 2026-12-07 (JTTY step 2a, its review): and JTTY's own audio device, which the Modulator's stop does
     not reach - before the rig goes, for the same two rigs (a "Fake It" rig back on its receive dial, a rig keyed
     by VOX) */
  if (jttyTransmitting ()) Q_EMIT jttyEndStream ();
  m_config.transceiver_offline ();
  writeSettings ();
  m_guiTimer.stop ();
  backUpLogs (false);   // CE3TSK 2026-12-13: and as this run leaves them - nothing is logged from here on
  m_prefixes.reset ();
  m_shortcuts.reset ();
  m_mouseCmnds.reset ();

  killFile ();
  m_killAll=true;
  mem_jtdxjt9->detach();
  QFile quitFile {m_config.temp_dir ().absoluteFilePath (".quit")};
  quitFile.open(QIODevice::ReadWrite);
  QFile {m_config.temp_dir ().absoluteFilePath (".lock")}.remove(); // Allow jtdxjt9 to terminate
  bool b=proc_jtdxjt9.waitForFinished(1000);
  if(!b) proc_jtdxjt9.close();
  quitFile.remove();
  Q_EMIT finished ();
  QMainWindow::closeEvent (e);
}

void MainWindow::on_stopButton_clicked()
{
  if (hopping ()) stopHopping (hopRefusalText (band_hopping::Refusal::MonitorOff));   // CE3TSK 2026-10-20
  m_waitReplyTimer.stop ();   // CE3TSK 2026-10-21: Wait and Reply's eight periods (WSJT-X: stopWRTimer)
  monitor (false); m_loopall=false; if (!m_transmitting) initLogIfNeeded ();
}
void MainWindow::on_AnsB4Button_clicked (bool checked) { ui->actionAnswerWorkedB4->setChecked(checked); }
void MainWindow::on_singleQSOButton_clicked (bool checked) { ui->actionSingleShot->setChecked(checked); }
void MainWindow::on_bypassButton_clicked (bool checked) { ui->actionBypass_all_text_filters->setChecked(checked); }

void MainWindow::on_pbSpotDXCall_clicked ()
{
  if(m_config.spot_to_dxsummit() && !m_spotDXsummit && !m_hisCall.isEmpty() && !m_config.my_callsign().isEmpty ()) {
//http://www.dxsummit.fi/SendSpot.aspx?callSign=CE3TSK&dxCallSign=8P6PD&frequency=28074&info=FT8
    QUrl url("http://www.dxsummit.fi/SendSpot.aspx");
    double frequency=(m_freqNominal + ui->RxFreqSpinBox->value())/1000.0;
    QUrlQuery query;
    query.addQueryItem("callSign", m_config.my_callsign());
    query.addQueryItem("dxCallSign", m_hisCall);
    query.addQueryItem("frequency", QString::number(frequency,'f',1));
    QString spotInfoText=ui->spotMsgLabel->text(); spotInfoText.remove(0,6);
    query.addQueryItem("info", spotInfoText);
    url.setQuery(query.query());
    QEventLoop eventLoop;
    QTimer timer;
    timer.setSingleShot(true);
    QNetworkAccessManager mgr;
    QNetworkRequest req( url );
    QNetworkReply *reply = mgr.get(req);
    QObject::connect(&timer, SIGNAL(timeout()), &eventLoop, SLOT(quit()));
    QObject::connect( reply, SIGNAL(finished()), &eventLoop, SLOT(quit()) );
    timer.start(10*1000);
    eventLoop.exec( QEventLoop::ExcludeUserInputEvents );
    if(timer.isActive()) {
      timer.stop();
//    if (reply->error() == QNetworkReply::NoError) {
//      printf("Success : %s\n",reply->readAll().toStdString().c_str());
//    } else {
//      printf("Failure : %s\n",reply->errorString().toStdString().c_str());
//    }
      m_dxCallHidden=false;   // CE3TSK
      ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#c4ffc4",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
      ui->pbSpotDXCall->setText(tr("Spotted"));
      m_spotDXsummit=true;
    } else {
   // timeout
     QObject::disconnect(reply, SIGNAL(finished()), &eventLoop, SLOT(quit()));

     reply->abort();
     JTDXMessageBox::critical_message(0, "", "Critical", tr("Can not establish/complete connection to dxsummit server"));
    }
    delete reply;
  }
}

void MainWindow::msgBox(QString t) { msgBox0.setText(t); msgBox0.translate_buttons(); msgBox0.exec(); }
/* CE3TSK 2026-09-25: F1 opens the fork's site in the browser, and asks the network nothing first.
   It used to go through DisplayManual, JTDX's online-manual finder (removed with this fix, it had
   no other user): that HEADs the manual's URL, on failure HEADs a language-stripped variant
   ("_en_US" -> "_en"), and when that fails too gives up by opening "<manual name>-<version>.html"
   instead - with the empty manual name this fork passes, https://ce3tsk.com/-3.0.0-rc08.html, a
   404 page. It shows only where those requests fail, which is why Linux and macOS never saw it
   and a Windows user did: Qt 5.15 on Windows can do TLS only through OpenSSL 1.1, which neither
   Qt nor Windows ships, so an https request made through QNetworkAccessManager fails there at
   once. That is why FileDownload and HttpFetch go through WinHTTP on Windows (CMakeLists.txt) and
   still work; DisplayManual was the one place left asking Qt itself. The browser has its own TLS
   and needs none of ours. */
void MainWindow::on_actionJTDX_Web_Site_triggered() { QDesktopServices::openUrl (QUrl {"https://ce3tsk.com/"}); }

void MainWindow::on_actionWide_Waterfall_triggered() { m_wideGraph->show(); } //Display Waterfalls
// CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): View > Fast Graph - MSK144's window, back when it was closed (the entry
// is greyed in every other mode)
void MainWindow::on_actionFast_Graph_triggered() { m_fastGraph->showNormal (); m_fastGraph->raise (); }

/* CE3TSK 2026-11-16 (TODO.md 3.-260, RECEPTION_MAP_PLAN.md stage 1): View > Reception map. The window is made when it
   is first asked for; from then on it follows the style and our locator - my_grid_full (), all ten characters (the
   operator, 2026-11-16: "This is psk reporter based so please use all available grid precision for the reception
   map"; until then the ten were PSK Reporter's alone, 3.-65) - and it closes with the program - its
   closeForExit () notes whether it was open, so that it comes back at the next start. */
void MainWindow::on_actionReception_map_triggered ()
{
  if (!m_receptionMap)
    {
      m_receptionMap.reset (new ReceptionMap {m_settings, m_jtdxtime});
      m_receptionMap->setDarkStyle (m_useDarkStyle);
      m_receptionMap->setOwnLocator (m_config.my_grid_full ());   // all ten characters, as PSK Reporter gets them
      // (stage 3) what we hear is the program's own log; where a call is, its DXCC entity and how far it is, as the
      // decode windows have them
      m_receptionMap->setHeardLog (&m_heardLog);
      m_receptionMap->setLookups ([this] (QString const& call) {return localGridOf (call);},
                                  [this] (QString const& call) {
                                    QString entity;
                                    m_logBook.getDXCC (call, entity);   // "continent,prefix,name,cq zone,itu zone"; the prefix "?" when unknown
                                    QStringList const parts {entity.split (QLatin1Char (','))};
                                    return parts.size () > 2 && parts.at (1) != QLatin1String ("?") ? parts.at (2) : QString {};
                                  },
                                  [this] (QString const& locator) {
                                    int km, mi, azimuth;
                                    if (!grid_distance_azimuth (m_config.my_grid (), locator, false, km, mi, azimuth)) return QString {};
                                    return (m_config.miles () ? QString::number (mi) + QStringLiteral (" mi") : QString::number (km) + QStringLiteral (" km"))
                                           + QStringLiteral ("   ") + QString::number (((azimuth % 360) + 360) % 360) + QChar {0x00B0};
                                  });
      // (stage 4) the DXCC entities for the prefixes on the map and for what a resting mouse is told: cty.dat as the log
      // book reads it - the data directory's copy unless the bundled one is newer - each named as the decode windows
      // name it
      QFile cty {CountryDat::fileToUse (QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}, "cty.dat", &CountryDat::ctyVersion)};
      std::vector<dxcc_places::Entity> entities;
      if (cty.open (QIODevice::ReadOnly)) entities = dxcc_places::entities (cty.readAll ().toStdString ());
      for (auto& e : entities) e.name = m_logBook.countryData ()->displayName (QString::fromStdString (e.name)).toStdString ();
      m_receptionMap->map ()->setEntities (entities);
      // (2026-11-16, TODO.md 3.-263) the feed's compound calls go where the decoder looks for them: its data directory
      m_receptionMap->setFeedCallsFile (m_dataDir.absoluteFilePath (feed_calls::fileName));
      m_receptionMap->setStation (m_config.my_callsign (), m_config.bands ()->find (m_freqNominal), m_mode);
      connect (this, &MainWindow::finished, m_receptionMap.data (), &ReceptionMap::closeForExit);
    }
  if (m_receptionMap->isMinimized ()) m_receptionMap->showNormal (); else m_receptionMap->show ();
  m_receptionMap->raise ();
  m_receptionMap->activateWindow ();
}

/* CE3TSK 2026-11-16 (TODO.md 3.-260, stage 3): where a call is, as the program itself knows it - for a station we hear
   whose messages gave no grid (receptionspots.h). Its log first, a grid heard on the air once; then CALL3.TXT, spot
   data (as the DX Call's Lookup: fine for a place, never for the log). No portable or mobile call: it is not at
   home. CALL3.TXT is read once, when the map first asks - and (the review of 2026-11-16, TODO.md 3.-261) into an index
   by call (call3file.h): the list was read through for every call, 1.5 ms each on the station's 3.3 MB. */
QString MainWindow::localGridOf (QString const& call)
{
  if (call.isEmpty () || call.endsWith ("/P") || call.endsWith ("/MM") || call.endsWith ("/A") || call.endsWith ("/M")) return {};
  QString grid, name;
  if (m_logBook.getData (call, grid, name) && reception_spots::placed (grid.toStdString ())) return grid;
  if (!m_call3Read)
    {
      m_call3Read = true;
      QFile f {m_dataDir.absoluteFilePath ("CALL3.TXT")};
      if (f.open (QIODevice::ReadOnly)) m_call3Index.read (f.readAll ());
    }
  QString const found {QString::fromLatin1 (m_call3Index.grid (call.toLatin1 ()))};
  return reception_spots::placed (found.toStdString ()) ? found : QString {};
}

void MainWindow::on_actionCopyright_Notice_triggered()
{
  JTDXMessageBox::information_message(this, "", tr("The algorithms, source code, look-and-feel of WSJT-X and related "
                           "programs, and protocol specifications for the modes FSK441, FT8, JT4, "
                           "JT6M, JT9, JT65, JTMS, QRA64, ISCAT, MSK144 are Copyright (C) "
                           "2001-2018 by one or more of the following authors: Joseph Taylor, "
                           "K1JT; Bill Somerville, G4WJS; Steven Franke, K9AN; Nico Palermo, "
                           "IV3NWV; Greg Beam, KI7MT; Michael Black, W9MDB; Edson Pereira, PY2SDR; "
                           "Philip Karn, KA9Q; and other members of the WSJT Development Group."));

}

void MainWindow::hideMenus(bool checked)
{
  ui->menuBar->setVisible(!checked);
  ui->label_6->setVisible(!checked);
  if(!m_mode.startsWith ("WSPR")) {
     ui->label_7->setVisible(!checked);
     ui->decodedTextLabel2->setVisible(!checked);
  }
//  ui->decodedTextLabel->setVisible(!checked);
  ui->gridLayout_14->layout()->setSpacing(0);
  ui->gridLayout_14->layout()->setContentsMargins(0,0,0,0);
  ui->horizontalLayout_10->layout()->setSpacing(0);
  ui->horizontalLayout_10->layout()->setContentsMargins(0,0,0,0);
  ui->verticalLayout->layout()->setSpacing(1);
  ui->verticalLayout->layout()->setContentsMargins(0,0,0,0);
  ui->verticalLayout_7->layout()->setSpacing(1);
  ui->verticalLayout_7->layout()->setContentsMargins(0,0,0,0);
}

void MainWindow::on_actionOpen_triggered()                     //Open File
{
  if (hopping ()) stopHopping (hopRefusalText (band_hopping::Refusal::FilePlayback));   // CE3TSK 2026-10-20
  m_superFoxFreqDisk = m_superFoxBase;   // CE3TSK: a new replay looks for its Fox at the nominal tone
  monitor (false);

  QString fname;
  fname=QFileDialog::getOpenFileName(this, "Open File", m_path,
                                     "WSJT Files (*.wav)");
  if(!fname.isEmpty ()) {
    m_path=fname;
    int i1=fname.lastIndexOf("/");
    QString baseName=fname.mid(i1+1);
    setTxStatusColour ("#99ffff");
    tx_status_label->setText(" " + baseName + " ");
    on_stopButton_clicked();
    m_diskData=true;
    read_wav_file (fname);
  }
}

/* CE3TSK: File -> Convert bit depth (32/16). Detects the bit depth of a chosen wav file and
   offers a converted copy under the original name with a _16 or _32 suffix. Both directions
   go through BWFFile, which parses the bext chunk and the LIST-INFO dictionary on read and
   writes them back on write, so everything JTDX stores in a saved file - callsign and grid
   in ISRC, program title in ISFT, creation time in ICRD, mode/frequency/DX in ICMT - is
   carried over. The one thing the suffix costs is the filename timestamp: replaying the
   converted copy parses no time from the name, which only matters for QsoHistory ordering. */
/* CE3TSK: one file's conversion, lifted out of the menu handler so a batch can use it too.
   `oname` empty means "name it yourself": beside the source, with the depth appended, and
   refuse rather than overwrite. Returns false with `err` set on any failure; err == EXISTS is
   the one case a batch reports as skipped rather than failed. Nothing is written on failure. */
/* the sentinel that separates "already converted" from a real failure; not a message, so it is
   never shown to the operator */
static QString const EXISTS {QStringLiteral ("__exists__")};

bool MainWindow::convert_wav_depth (QString const& fname, QString& oname, int& out_bits, QString& err)
{
  BWFFile in {QAudioFormat {}, fname};
  if (!in.open (BWFFile::ReadOnly))
    {
      err = tr ("cannot be opened");
      return false;
    }
  auto const& fmt = in.format ();
  int const bits = fmt.sampleSize ();
  if ((16 != bits && 32 != bits) || QAudioFormat::SignedInt != fmt.sampleType ()
      || 1 != fmt.channelCount ())
    {
      err = tr ("is not a mono 16 or 32 bit signed integer wav (%1 bit, %2 channel(s))")
              .arg (bits).arg (fmt.channelCount ());
      return false;
    }
  out_bits = 32 == bits ? 16 : 32;

  QFileInfo fi {fname};
  /* the suffix is appended, never substituted, so a converted file's name keeps its full
     conversion history: A_16.wav becomes A_16_32.wav, and so on. Deliberate - replacing a
     trailing depth suffix was tried and rejected, since the chain shows provenance. */
  if (oname.isEmpty ())
    {
      /* a batch names its own output: beside the source, with the depth appended */
      oname = fi.path () + '/' + fi.completeBaseName ()
              + (16 == out_bits ? "_16" : "_32") + ".wav";
      if (QFile::exists (oname)) { err = EXISTS; return false; }
    }

  QByteArray data;
  data.resize (int (in.size ()));
  auto const n = in.read (data.data (), data.size ());
  data.truncate (int (std::max (qint64 {0}, n)));

  QByteArray converted;
  if (16 == out_bits)
    {
      auto const* src = reinterpret_cast<qint32 const*> (data.constData ());
      int const frames = data.size () / 4;
      converted.resize (frames * 2);
      wav32to16 (src, reinterpret_cast<qint16*> (converted.data ()), frames);
    }
  else
    {
      auto const* src = reinterpret_cast<qint16 const*> (data.constData ());
      int const frames = data.size () / 2;
      converted.resize (frames * 4);
      wav16to32 (src, reinterpret_cast<qint32*> (converted.data ()), frames);
    }

  QAudioFormat ofmt = fmt;
  ofmt.setSampleSize (out_bits);
  /* CE3TSK: BWFFile's read keeps each LIST-INFO value's terminating NUL and its write
     appends another - a pre-existing round trip asymmetry that grows every value by one NUL
     per pass. Nothing in JTDX read-then-wrote metadata before this converter, so it never
     showed. Trimming here and letting the writer add its single terminator makes the
     conversion byte-identical on the metadata. */
  auto info = in.list_info ();
  for (auto& v : info) while (v.endsWith ('\0')) v.chop (1);
  BWFFile out {ofmt, oname, info};
  /* bext, if the source carried one. The public API exposes it field by field; copying only
     when the source description or originator is non-empty avoids stamping an empty bext
     chunk onto files that never had one - JTDX itself writes only LIST-INFO. */
  /* the const view matters: bext_version's setter has a defaulted parameter, so on a
     non const object the no-argument call resolves to the setter and returns void */
  BWFFile const& cin = in;
  if (!cin.bext_description ().isEmpty () || !cin.bext_originator ().isEmpty ())
    {
      out.bext_version (cin.bext_version ());
      out.bext_description (cin.bext_description ());
      out.bext_originator (cin.bext_originator ());
      out.bext_originator_reference (cin.bext_originator_reference ());
      out.bext_origination_date_time (cin.bext_origination_date_time ());
      out.bext_time_reference (cin.bext_time_reference ());
      out.bext_coding_history (cin.bext_coding_history ());
    }
  if (!out.open (BWFFile::WriteOnly) || out.write (converted) != converted.size ())
    {
      err = tr ("could not be written to %1").arg (QFileInfo {oname}.fileName ());
      return false;
    }
  if(m_config.write_decoded() || m_config.write_decoded_debug())
    writeToALLTXT (QString {"Converted %1 to %2 bit: %3"}.arg (fname.mid (fname.lastIndexOf ('/') + 1)).arg (out_bits).arg (oname.mid (oname.lastIndexOf ('/') + 1)));
  return true;
}

void MainWindow::on_actionConvert_bit_depth_triggered()
{
  /* the dialog reopens where the last conversion was picked, the same MRU pattern File ->
     Open uses with m_path; falls back to the save directory on first use. Several files may
     be chosen at once: one is asked where to save, a batch names its own outputs beside the
     sources so the operator is not asked once per file. */
  QStringList fnames = QFileDialog::getOpenFileNames (this, tr ("Convert bit depth"),
                                                      m_convertPath,
                                                      tr ("WSJT Files (*.wav)"));
  if (fnames.isEmpty ()) return;
  m_convertPath = fnames.first ();
  /* written immediately, not only in writeSettings(): that runs on a clean close, and a
     killed or crashed session would otherwise forget the directory */
  m_settings->setValue ("ConvertMRUdir", m_convertPath);

  if (1 == fnames.size ())
    {
      QString const& fname = fnames.first ();
      QFileInfo fi {fname};
      /* the suffix is appended, never substituted, so a converted file's name keeps its full
         conversion history: A_16.wav becomes A_16_32.wav, and so on. Deliberate - replacing a
         trailing depth suffix was tried and rejected, since the chain shows provenance. The
         depth is not known before the file is opened, so the suggestion offers both and the
         helper corrects it. */
      BWFFile probe {QAudioFormat {}, fname};
      int probe_bits = 0;
      if (probe.open (BWFFile::ReadOnly)) { probe_bits = probe.format ().sampleSize (); probe.close (); }
      /* the name is always derived from the source; only the directory follows the operator -
         the last place a converted copy was saved, or beside the source until there is one */
      QString const outdir = m_convertOutPath.isEmpty () ? fi.path () : m_convertOutPath;
      QString const suggested = outdir + '/' + fi.completeBaseName ()
                                + (32 == probe_bits ? "_16" : "_32") + ".wav";
      QString oname = QFileDialog::getSaveFileName (this, tr ("Save converted file"), suggested,
                                                    tr ("WSJT Files (*.wav)"));
      if (oname.isEmpty ()) return;
      if (!oname.endsWith (".wav", Qt::CaseInsensitive)) oname += ".wav";
      int out_bits = 0; QString err;
      if (!convert_wav_depth (fname, oname, out_bits, err))
        {
          JTDXMessageBox::warning_message (this, "", tr ("Cannot convert"),
                                           QFileInfo {fname}.fileName () + ' ' + err);
          return;
        }
      m_convertOutPath = QFileInfo {oname}.path ();
      /* written at once, as the input directory is: a killed session would otherwise forget it */
      m_settings->setValue ("ConvertOutMRUdir", m_convertOutPath);
      JTDXMessageBox::information_message (this, "",
        tr ("Saved %1 bit copy as %2").arg (out_bits).arg (oname.mid (oname.lastIndexOf ('/') + 1)));
      return;
    }

  /* the batch: every file converted beside itself, an existing target skipped rather than
     overwritten, and one summary at the end instead of a dialog per file */
  int done = 0, skipped = 0;
  QStringList failures;
  for (auto const& fname : fnames)
    {
      QString oname; int out_bits = 0; QString err;
      if (convert_wav_depth (fname, oname, out_bits, err)) ++done;
      else if (EXISTS == err) ++skipped;
      else failures << QFileInfo {fname}.fileName () + ' ' + err;
    }
  QString msg = tr ("%1 of %2 files converted").arg (done).arg (fnames.size ());
  if (skipped) msg += '\n' + tr ("%1 skipped, the converted file already exists").arg (skipped);
  if (!failures.isEmpty ()) msg += '\n' + tr ("%1 failed:").arg (failures.size ()) + '\n' + failures.join ('\n');
  if (failures.isEmpty ()) JTDXMessageBox::information_message (this, "", msg);
  else JTDXMessageBox::warning_message (this, "", tr ("Convert bit depth"), msg);
}

void MainWindow::read_wav_file (QString const& fname)
{
  // call diskDat() when done
  m_wav_future_watcher.setFuture (QtConcurrent::run ([this, fname] {
    if(m_config.write_decoded() || m_config.write_decoded_debug()) { QString basename = fname.mid (fname.lastIndexOf ('/') + 1); writeToALLTXT("Reading wav file " + basename); }
    auto pos = fname.indexOf (".wav", 0, Qt::CaseInsensitive);
    // global variables and threads do not mix well, this needs changing
    dec_data.params.nutc = 0;
    if (pos > 0) {
      if (pos == fname.indexOf ('_', -11) + 7) dec_data.params.nutc = fname.mid (pos - 6, 6).toInt ();
      else dec_data.params.nutc = 100 * fname.mid (pos - 4, 4).toInt ();
    }
    BWFFile file {QAudioFormat {}, fname};
    file.open (BWFFile::ReadOnly);
    auto const& format = file.format ();
    auto bytes_per_frame = format.bytesPerFrame ();
    int nsamples=m_TRperiod * RX_SAMPLE_RATE;
    std::size_t const capacity = std::min (std::size_t (nsamples), sizeof (dec_data.d2) / sizeof (dec_data.d2[0]));
    int frames_read = 0;
    if (11025 == format.sampleRate ()) {
      /* the legacy resampling path, deliberately untouched: wav12_ receives the sample size
         and has always dealt with these files itself */
      qint64 max_bytes = qint64 (capacity) * bytes_per_frame;
      auto n = file.read (reinterpret_cast<char *> (dec_data.d2), std::min (max_bytes, file.size ()));
      frames_read = n / bytes_per_frame;
      short sample_size = format.sampleSize ();
      wav12_ (dec_data.d2, dec_data.d2, &frames_read, &sample_size);
    } else if (16 == format.sampleSize () && QAudioFormat::SignedInt == format.sampleType ()
               && 1 == format.channelCount ()) {   /* stereo would interleave-mangle */
      /* the native depth again since 2026-09-03 (AUDIO_DEPTH_PLAN.md): WSJT-X, JTDX and
         this fork all write these - a plain read into d2. BWFFile has parsed the real chunk
         layout to find the data, so a LIST-INFO chunk ahead of it is no problem. */
      qint64 max_bytes = qint64 (capacity) * bytes_per_frame;
      auto n = file.read (reinterpret_cast<char *> (dec_data.d2), std::min (max_bytes, file.size ()));
      frames_read = n / bytes_per_frame;
    } else if (32 == format.sampleSize () && QAudioFormat::SignedInt == format.sampleType ()
               && 1 == format.channelCount ()) {
      /* CE3TSK: a 32 bit file - every recording this fork saved before 2026-09-03 and all of
         its archived benchmark sets - contracted to 16 bit on the fly, the top 16 bits kept
         (wav16to32.h). The file on disk is never touched. Chunked through a scratch buffer
         rather than parked in place: d2 cannot hold four bytes of source plus two of result
         per sample for the 60 s modes, and a plain loop has nothing to get wrong. */
      qint32 scratch[16384];
      std::size_t const chunk = sizeof (scratch) / sizeof (scratch[0]);
      while (std::size_t (frames_read) < capacity) {
        std::size_t const want = std::min (chunk, capacity - std::size_t (frames_read));
        auto n = file.read (reinterpret_cast<char *> (scratch), qint64 (want) * sizeof (scratch[0]));
        if (n <= 0) break;
        int const got = int (n / sizeof (scratch[0]));
        wav32to16 (scratch, dec_data.d2 + frames_read, got);
        frames_read += got;
        if (std::size_t (got) < want) break;
      }
      if(m_config.write_decoded() || m_config.write_decoded_debug()) writeToALLTXT("32-bit wav file contracted to 16-bit on the fly");
    } else {
      /* float or 8 bit: reading it raw would decode as noise and look like a JTDX fault */
      writeToALLTXT (QString {"Unsupported wav format: %1 bit, sample type %2, %3 channel(s) - file not read"}
                     .arg (format.sampleSize ()).arg (int (format.sampleType ())).arg (format.channelCount ()));
    }
    /* CE3TSK: zero the unfilled remainder, in elements. The old code added the BYTE count n
       to the sample pointer d2, advancing twice (four times, while d2 was int) too far -
       harmless on a full length file where nothing remained, but a short file zeroed far
       past the intended region into the globals behind d2. */
    if (std::size_t (frames_read) < capacity)
      std::memset (dec_data.d2 + frames_read, 0, (capacity - std::size_t (frames_read)) * sizeof (dec_data.d2[0]));
    dec_data.params.kin = frames_read;
    dec_data.params.newdat = 1;
  }));
}

void MainWindow::on_actionOpen_next_in_directory_triggered()   //Open Next
{
  if (hopping ()) stopHopping (hopRefusalText (band_hopping::Refusal::FilePlayback));   // CE3TSK 2026-10-20
  monitor (false);

  int i,len;
  QFileInfo fi(m_path);
  QStringList list;
  list= fi.dir().entryList().filter(".wav",Qt::CaseInsensitive);
  for (i = 0; i < list.size()-1; ++i) {
    if(i==list.size()-2) m_loopall=false;
    len=list.at(i).length();
    if(list.at(i)==m_path.right(len)) {
      int n=m_path.length();
      QString fname=m_path.replace(n-len,len,list.at(i+1));
      m_path=fname;
      int i1=fname.lastIndexOf("/");
      QString baseName=fname.mid(i1+1);
      setTxStatusColour ("#99ffff");
      tx_status_label->setText(" " + baseName + " ");
      m_diskData=true;
      read_wav_file (fname);
      return;
    }
  }
}
//Open all remaining files
void MainWindow::on_actionDecode_remaining_files_in_directory_triggered() { m_loopall=true; on_actionOpen_next_in_directory_triggered(); }

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144's audio on its way to the decoder. The Detector announces the
   end of every 3584-sample block (frames = the samples of the period so far); at each one from the second on, the
   newest 7168 samples are copied and handed to the decoder's thread - msk144feed.h has the rule, which is WSJT-X's.
   Nothing is read later from the audio buffer: the copy is the window, so what the audio thread writes next (the
   next period begins at the buffer's start) cannot reach a window already handed over. */
void MainWindow::mskSink (qint64 frames)
{
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P6): a block that was on its way when the audio was
     switched off - our transmission's start, Monitor off - is of nothing that is being received. Taken, it opened
     the period again that the transmission's start had just closed: a window after that period's end, a second end
     with a second pass of the sequencer, and a count left standing, against which the first block after the
     transmission looked like the Detector's boundary (the period of 3.-272's defect again). */
  if (!m_monitoring) return;
  int const kd {static_cast<int> (frames)};   // the Detector's count: the samples of ITS period so far
  if (kd == m_mskLastK) return;                // nothing new
  /* the Detector has begun a new period (it counts from 0 again): the one before is over. Its end is also handed
     over at its last window, below - but the Detector begins a period with the first block of audio after the
     clock's boundary, so a period can be a fraction of a second short and its last window never come. */
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the operator's "as recommended"; found in the feed's pass): only when the count
     that fell was the feed's OWN - one it has followed by a block (the first after a new run or a period's close
     counts: it is a block on from nothing). A block of the mode before, still on its way when MSK144 is entered,
     is not, unless the Detector had only just begun: when the Detector, given the mode's T/R period, then
     began anew at once, the fall from that block's count looked like the Detector's boundary - a period closed that
     had none (a pass of the sequencer at the mode's entry) and the new count taken for one from the boundary, which
     in a period's last second is the period of 3.-272's defect again. One block of the mode told before a REAL
     boundary is not followed either: that fraction of a period gets no end and no pass (FT8 entered after its last
     symbol decodes nothing), and the count behind it is timed as audio that came on - the same period, as long as
     its first blocks are not half a second late. */
  if (kd < m_mskLastK && m_mskOwn) { mskClosePeriod (); m_mskFromBoundary = true; }   // (2026-11-19) and this count began at a boundary
  bool const inStep {kd - m_mskLastK == msk144::block};
  m_mskOwn = inStep;
  m_mskLastK = kd;
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P4): the dial has moved since the block before - a band
     change with the T/R period kept starts no new run, and one with another period starts it BEFORE the audio of the
     new dial is there. A window is stamped with the dial of the moment it is handed over (mskPost ()), so the one or
     two after the move held up to 0.6 s of the old dial's audio under the new one: a line of it went to Band
     Activity, ALL.TXT, the UDP clients and the Reception map as heard on the new band. The block the move is seen
     at and the one after it are passed over - the old dial's audio still on its way, the rig's change - and the
     feed's count begins anew behind them.
     (The operator's "as recommended": only for a move of MORE than the F Tol in use. Audio from before a smaller
     one is still good under the new dial - the decoder would have found the signal there too, a line of it is real
     and its frequency off by less than the move - and a rig whose reported frequency flickers by a hertz, or tuning
     by hand, no longer keeps the mode passing blocks over. Each step is judged alone, against the dial of the block
     before: many small ones that add up to more pass nothing over.) */
  qint64 const dial {static_cast<qint64> (m_freqNominal)};
  if (dial != m_mskDial)
    {
      if (0 != m_mskDial && qAbs (dial - m_mskDial) > qint64 (m_mskFtol)) m_mskSkip = 2;
      m_mskDial = dial;
    }
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P3): where the feed's own count begins in the Detector's.
     At the Detector's start - its boundary, the audio coming on - the two are one. But the Detector does not begin
     anew when the mode is entered: it goes on from the blocks of the mode before (FT8's 3456 samples), no count of
     it was a multiple of 3584 again before its next period, window_ends_at () refused every block, and nothing was
     decoded for up to a whole T/R period while the Fast Graph showed the signals. The feed's count begins with the
     first block it is told of - and anew whenever the Detector's does not go on by a block (one of the other mode's
     size still on its way) - as it does when the audio comes on in the middle of a period: late_start_s () says how
     far into the period that was. */
  if (m_mskSkip > 0) { --m_mskSkip; m_mskK0 = -1; }
  else if (m_mskK0 < 0 || !inStep) m_mskK0 = kd >= msk144::block ? kd - msk144::block : -1;
  if (0 != m_mskK0) m_mskFromBoundary = false;   // counted from elsewhere than the Detector's own start
  if (kd < msk144::block) return;
  mskSpectra (kd);
  // the level of the newest block for the meter, as symspec gives it in the other modes: the peak, in dB
  int peak {0};
  for (int i = kd - msk144::block; i < kd; ++i) peak = qMax (peak, qAbs (int (dec_data.d2[i])));
  ui->signal_meter_widget->setValue (peak > 0 ? qMin (90.0, 20.0 * std::log10 (double (peak))) : 0.0);
  if (m_mskK0 < 0) { m_mskAudio.clear (); return; }   // a block passed over: of no window, of no recording
  int const k {kd - m_mskK0};                  // the feed's count: the samples received since it began
  /* (step 1b) the period's audio for its recording, block by block as it arrives: at the period's end the Detector
     has begun to write the next one over it. Only while Save asks for recordings, and only whole from the feed's
     first block - switched on in the middle of a period, Save begins with the next. */
  if (!m_diskData && m_saveWav != 0 && 0 == k % msk144::block)
    {
      if (k == msk144::block) m_mskAudio.clear ();
      if (m_mskAudio.size () == k - msk144::block)
        {
          m_mskAudio.resize (k);
          std::copy (dec_data.d2 + kd - msk144::block, dec_data.d2 + kd, m_mskAudio.begin () + k - msk144::block);
        }
    }
  else m_mskAudio.clear ();
  if (!msk144::window_ends_at (k)) return;
  int const periodSamples {int (m_TRperiod * RX_SAMPLE_RATE + 0.5)};
  if (k > periodSamples) return;
  mskPost (k);
  if (k + msk144::block > periodSamples) mskEndPeriod ();   // the period's last window: the next would end beyond it
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): the Fast Graph's picture of the period, up to sample k - WSJT-X's
   hspec (lib/msk144/hspec.f90, its file byte for byte), called at every block's end as WSJT-X's fastSink calls it.
   It is asked for the spectra alone: the decoding it would also do is the decoder thread's here. When the samples
   count from the start again a new period has begun, and the picture of the one before moves to the plot's lower
   half. Here, in the thread that paints: 7 or 14 transforms of 512 points a block. */
void MainWindow::mskSpectra (int k)
{
  if (k < m_mskSpecK)
    {
      memcpy (fast_green2, fast_green, sizeof fast_green);
      memcpy (fast_s2, fast_s, sizeof fast_s);
      fast_jh2 = fast_jh;
    }
  m_mskSpecK = k;
  int nutc0 {0};
  int nTRpDepth {int (m_TRperiod) + 1000 * m_mskDepth};
  int rxFreq {1500};
  int ftol {m_mskFtol};
  int ingain {0};                      // WSJT-X's input gain slider, which this program does not have
  bool bmsk144 {false}, btrain {false}, bshmsg {false}, bswl {false};
  double const pcoeffs[5] = {0., 0., 0., 0., 0.};
  float pxmax {0}, rmsNoGain {0};
  char line[80];
  line[0] = 0;
  QByteArray const blank (12, ' ');
  QByteArray const dir {m_dataDir.absolutePath ().toLocal8Bit ()};
  hspec_ (dec_data.d2, &k, &nutc0, &nTRpDepth, &rxFreq, &ftol, &bmsk144, &btrain, pcoeffs, &ingain,
          blank.constData (), blank.constData (), &bshmsg, &bswl, dir.constData (), fast_green, fast_s, &fast_jh,
          &pxmax, &rmsNoGain, line, static_cast<fortran_charlen_t> (12), static_cast<fortran_charlen_t> (12),
          static_cast<fortran_charlen_t> (dir.size ()), static_cast<fortran_charlen_t> (sizeof line));
  m_fastGraph->plotSpec (m_diskData, dec_data.params.nutc);
}

// the window that ends at sample k of the period, to the decoder's thread
void MainWindow::mskPost (int k)
{
  Msk144Window w;
  w.k = k;
  w.ftol = m_mskFtol;
  w.rxFreq = 1500;                     // the decoder's band is fixed around 1500 Hz (WSJT-X: the Rx box is set to it)
  w.depth = msk144_depth_in_force (m_mskAdd, m_mskDepth);   // (2026-12-29) Deep but for the default preset
  w.myCall = m_config.my_callsign ();
  w.hisCall = m_hisCall;
  w.shMsgs = mskShInEffect ();          // (2026-11-18) the decoder looks for his short messages too
  w.additions = m_mskAdd;               // (2026-11-29, step 3) this program's additions that are switched on,
  w.qso = static_cast<int> (m_QSOProgress);   // and what we are sending: which bits and messages are known beforehand
  w.threads = m_mskThreads;             // (2026-11-30) and the threads of its frequency searches, 0 Auto
  w.run = m_mskRun;
  w.dial = static_cast<qint64> (m_freqNominal);
  w.replay = m_diskData;
  if (m_diskData) w.utc = dec_data.params.nutc;   // from the recording's name (read_wav_file)
  else
    {
      qint64 const now {m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000};
      w.utc = msk144::live_period_utc (now, k, m_TRperiod, m_mskFromBoundary);
      w.lateStart = msk144::late_start_s (now, k, m_TRperiod, m_mskFromBoundary);   // Monitor came on inside the period
    }
  /* (2026-11-19, TODO.md 3.-275 P3) k is the feed's count; its samples lie in the buffer from where that count began
     in the Detector's (m_mskK0: 0 at the Detector's own start; none for a recording, which lies at the buffer's start) */
  qint16 const * const newest {dec_data.d2 + qMax (0, m_mskK0) + k};
  if (k < msk144::window || msk144::silent (newest - msk144::window)) return;
  m_mskOf = w;                         // without the samples
  m_mskOpen = true;
  w.samples.resize (msk144::window);
  std::copy (newest - msk144::window, newest, w.samples.begin ());
  Q_EMIT mskWindow (w);
}

/* the period whose windows have been handed over is over: its end follows them to the decoder's thread, and comes
   back (mskPeriodEnd ()) when every one of them has been decoded. Once a period; a period that gave no window - no
   audio, or Monitor off - has no end to tell of. */
void MainWindow::mskEndPeriod ()
{
  if (!m_mskOpen) return;
  m_mskOpen = false;
  m_mskEndPosted = true;
  /* (step 1b) its recording, made ready: the period's length, the audio where it belongs in it (a period Monitor
     came on in begins with nothing), named by the period's start. Whether it is written is decided when the decoder
     has gone through the period (mskPeriodEnd ()): Save decoded keeps a period that gave a line. */
  if (!m_mskOf.replay && !m_mskAudio.isEmpty ())
    {
      m_mskSaveAudio = msk144::period_recording (m_mskAudio, m_mskOf.lateStart, m_TRperiod);
      m_mskSaveUtc = m_mskOf.utc;
      m_mskSaveName = msk144::recording_name (m_jtdxtime->currentDateTimeUtc2 (), m_mskOf.utc);
    }
  m_mskAudio.clear ();
  Q_EMIT mskWindow (m_mskOf);          // no samples: the period's end
}

/* (2026-11-18, the review 3.-270 P1) the period being received is over - the Detector has begun the next one, or our
   own transmission begins (monitor ()): msk144feed.h's period_close () says what that asks for. A period that gave
   the decoder nothing - no audio - tells it of no end, and the sequencer has its pass after it all the same. */
void MainWindow::mskClosePeriod ()
{
  switch (msk144::period_close (m_mskLastK, m_mskOpen, m_mskEndPosted))
    {
    case msk144::PeriodClose::End: mskEndPeriod (); break;
    case msk144::PeriodClose::Pass:
      mskSequencerPeriodEnd (msk144::live_period_utc (m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000, m_mskLastK, m_TRperiod,
                                                      m_mskFromBoundary));
      break;
    case msk144::PeriodClose::Nothing: break;
    }
  m_mskEndPosted = false;
  m_mskLastK = 0;
  m_mskOwn = false;                    // (2026-11-19, 3.-275) nor is there a count the feed is following
  m_mskFromBoundary = false;           // (2026-11-19) what is counted next begins when the audio does - mskSink () says otherwise
  m_mskK0 = -1;                        // (2026-11-19, 3.-275 P3) nor is where the feed's count begins in the Detector's
  m_mskAudio.clear ();
}

/* what is received has changed - the mode, the band, monitoring switched, a recording opened: the windows still
   waiting for the decoder and the lines still on their way are of what was received before, and are passed over */
void MainWindow::mskNewRun ()
{
  ++m_mskRun;
  if (m_mskDecoder) m_mskDecoder->setRun (m_mskRun);
  m_mskLines.clear ();
  m_mskOpen = false;                   // the period that was being received is of the run that has ended
  m_mskEndPosted = false;
  m_mskLastK = 0;
  m_mskOwn = false;                    // (2026-11-19, 3.-275) a block still on its way is of no count the feed follows
  m_mskFromBoundary = false;           // (2026-11-19) the audio comes on anew: its count is not the Detector's period
  m_mskK0 = -1;                        // (2026-11-19, 3.-275 P3) the feed's count begins with the next block it is told of
  m_mskSeqOver = true;                 // (2026-11-19, 3.-275 P2) and the sequencer's flags are of what was received before
  m_mskAudio.clear ();                 // (step 1b) and so is its recording
  m_mskSaveAudio.clear (); m_mskSaveUtc = -1;
}

// a recording that File > Open has read, through the decoder as if it were being received: every window it holds
void MainWindow::mskPlayRecording ()
{
  m_diskData = true;
  mskNewRun ();
  int const last {msk144::last_window_end (dec_data.params.kin, m_TRperiod)};
  // (step 1b) its picture, every block of it; the picture before it moves down, whatever it was of
  m_mskSpecK = std::numeric_limits<int>::max ();
  int const blocks {qMin (dec_data.params.kin, int (m_TRperiod * RX_SAMPLE_RATE + 0.5)) / msk144::block};
  for (int b = 1; b <= blocks; ++b) mskSpectra (b * msk144::block);
  for (int k = msk144::window; k <= last; k += msk144::block) mskPost (k);
  if (!m_mskOpen)                      // not one window: shorter than a window, or silent - its end all the same
    {
      m_mskOf = Msk144Window {};
      m_mskOf.utc = dec_data.params.nutc; m_mskOf.run = m_mskRun; m_mskOf.replay = true;
      m_mskOf.dial = static_cast<qint64> (m_freqNominal);
      m_mskOpen = true;
    }
  mskEndPeriod ();
}

/* a line of the MSK144 decoder: through readFromStdout (), as a line of jtdxjt9 goes - ALL.TXT, the phantom-decode
   judgement, both windows and their filters, the UDP clients, PSK Reporter. The line is of its window's dial, and
   of a recording when its window was.
   A decode of the mode before may still be writing - FT8's passes and its background run on after the mode is
   changed - and its lines are of the dial and mode it began on (m_decodeOrigin, set by decode ()). So: its lines
   that are waiting first, as what they are; then this line as MSK144's; and what jtdxjt9's lines are of put back,
   for those still to come (test_rxstep, the tree's own text of this function). */
void MainWindow::mskDecoded (QString const& line, Msk144Window const& of)
{
  if (of.run != m_mskRun) return;
  /* (the review 3.-270 P11) every one of them: readFromStdout () returns at a <DecodeFinished>, and a line behind it
     was then read below as MSK144's */
  while (proc_jtdxjt9.canReadLine ()) readFromStdout ();
  auto const jt9Origin = m_decodeOrigin;
  bool const jt9Replay {m_decodeReplay};
  m_decodeOrigin = decode_origin::Origin {of.dial, QStringLiteral ("MSK144")};
  m_decodeReplay = of.replay;
  /* (2026-12-16, MSK144_PLAN.md 23m; the operator: D's lines "like the period's lines") every line is of the period
     it was received in - since D looks in the period itself (Msk144Decoder::secondWindow ()), its line with D's mark
     '|' too: the first line of a period lets the flags of the one before go, and every line may ask the sequencer.
     Until 2026-12-16 a line of D's second look came while we transmitted, after the period's pass, and stood apart
     from that (the review 3.-274's P2, finding 10). */
  mskSequencerPeriodBegin ();          // (2026-11-19) the first line of a period: the flags of the one before are let go
  m_mskLines << (msk144::display_line (line) + '\n').toUtf8 ();   // UTF-8, as readFromStdout () reads: the cross of a known message D found
  mskDecodeMoment (of.utc, of.replay);   // the sequencer may be asked on this line
  readFromStdout ();
  m_decodeOrigin = jt9Origin;
  m_decodeReplay = jt9Replay;
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): a period of MSK144 is over - what jtdxjt9's <DecodeFinished> and the next
   decode's start do for the sequencer in the other modes: the guard band of the mode, the sequencer's pass unless a
   line of the period asked for it already (rxstep.h), and the flags of the period that begins. After every period
   RECEIVED, whole or cut short by our own transmission's start: from mskPeriodEnd () when the decoder has gone
   through its windows, from mskClosePeriod () when it gave the decoder none. None after a period we transmitted in,
   as in the other modes - nothing was received, and the flags are those the period before it left.
   (2026-11-18, the review 3.-270 P8: this said "received or transmitted", which it never did.)
   (2026-11-19, TODO.md 3.-275, the review 3.-274's P2: the flags are no longer let go here - mskSequencerPeriodBegin ().) */
void MainWindow::mskSequencerPeriodEnd (int periodUtc, bool replay)
{
  mskDecodeMoment (periodUtc, replay);
  m_nguardfreq = guard_freq_hz (m_modeTx, m_nguardfreq);
  mskSequencerPeriodBegin ();          // a period that gave no line begins, for the sequencer, with its end
  if (rx_step::auto_at_decode_end (m_autoseq, m_processAuto_done, m_manualDecode)) { m_processAuto_done = true; process_Auto (); }
  m_mskSeqOver = true;
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P5): the log initialisation a changed wsjtx_log.adi or a
     downloaded cty.dat / LoTW list left pending (initLogIfNeeded ()) - three quarters of a period after every period
     received, with audio in it or none, where the other modes' timer has it after a decode's end (killFile ()).
     Nothing started it in this mode: while monitoring the log was never read again. Not for a recording played
     back, as there. */
  if (!replay) QTimer::singleShot (int (750.0 * m_TRperiod), this, [this] { initLogIfNeeded (); });
}

/* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P2): the first word the decoder says of a period - a line of
   it, or its end when it gave none - lets go the sequencer's flags of the period BEFORE: asked already, his 73 first,
   whom he answers, the frequency in use. What decode () does at a decode's start in the other modes. They were let
   go right after the pass at a period's end, so the transmission that began a moment later found "not asked yet" and
   guiUpdate () asked the sequencer a second time for the same period (tx_step::auto_at_tx_start (): call mode 2, and
   modes 0 and 1 from RRR73 on). Counted by the decoder's own words, in their order - not by the clock: a decoder
   that is late says the end of a period after the next one has begun. */
void MainWindow::mskSequencerPeriodBegin ()
{
  if (!m_mskSeqOver) return;
  m_mskSeqOver = false;
  m_processAuto_done = false; m_callFirst73 = false;
  m_reply_me = false; m_reply_other = false; m_reply_CQ73 = false;
  m_used_freq = 0;
}

/* (2026-11-18, the review 3.-270 P6) the moment the decode of the period that began at periodUtc is counted from:
   Call priority's search through the CQ messages asks whether the period decoded is the one the other side transmits
   in (autoseqstep.h). decode () notes it for the other modes and returns at once in this one - the search judged every
   period by the last decode of another mode, or by 0. A recording played back: the clock's, as in the other modes. */
void MainWindow::mskDecodeMoment (int periodUtc, bool replay)
{
  qint64 const now {m_jtdxtime->currentMSecsSinceEpoch2 ()};
  m_msDecStarted = replay ? now : now - now % 86400000 + msk144::decode_moment_ms (periodUtc, m_TRperiod);
}

/* every window of a period has been decoded and its lines shown: what jtdxjt9's <DecodeFinished> does for the other
   modes - the next line begins a new period (the separator), a first complete period has been received (spots may
   go out), the sequencer has its pass (step 2: mskSequencerPeriodEnd ()), and the next recording may be opened. */
void MainWindow::mskPeriodEnd (Msk144Window const& of, int lines)
{
  if (of.run != m_mskRun) return;
  /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P9): m_bDecoded is not written here. It is the other modes'
     note for killFile (), which judges THEIR last recording three quarters of a period after their decode's end - a
     timer that may still be waiting when this mode's first period ends - and this mode asks its own count (below). */
  m_okToPost = true;
  m_blankLine = true;
  m_notified = false;
  m_nDecodes = 0;
  mskSequencerPeriodEnd (of.utc, of.replay);
  if (of.replay) m_startAnother = m_loopall;
  if (m_config.write_decoded_debug ())
    writeToALLTXT (QString {"MSK144 period %1 decoded: %2 line(s)"}.arg (of.utc, 6, 10, QChar {'0'}).arg (lines));
  /* (step 1b) the period's recording: Save all keeps every period received, Save decoded one that gave a line. It is
     written from the copy made at the period's end, in a thread of its own as the other modes' recordings are - and
     unlike theirs not from the audio buffer, which the next period is already filling. */
  if (!of.replay && of.utc == m_mskSaveUtc && !m_mskSaveAudio.isEmpty ())
    {
      /* (2026-12-16) D's lines are among the period's (lines counts them): no second look to wait for any more */
      if (m_saveWav == 2 || (m_saveWav == 1 && lines > 0)) mskSaveRecording (of);
      m_mskSaveAudio.clear (); m_mskSaveUtc = -1;
    }
}

/* the period's recording, made ready at its end (mskEndPeriod ()), written - in a thread of its own, as the other
   modes' recordings are, and unlike theirs not from the audio buffer, which the next period is already filling */
void MainWindow::mskSaveRecording (Msk144Window const& of)
{
  QVector<qint16> const audio {m_mskSaveAudio};
  QString const name {m_config.save_directory ().absoluteFilePath (m_mskSaveName)};
  QString const call {m_config.my_callsign ()}, grid {m_config.my_grid ()}, hisCall {m_hisCall}, hisGrid {m_hisGrid};
  Frequency const dial {static_cast<Frequency> (of.dial)};
  auto * const clock = m_jtdxtime;
  m_saveWAVWatcher.setFuture (QtConcurrent::run ([this, name, audio, call, grid, dial, hisCall, hisGrid, clock] {
      return save_wave_file (name, audio.constData (), audio.size (), call, grid, "MSK144", dial, hisCall, hisGrid, clock);
    }));
  if (m_config.write_decoded_debug ()) writeToALLTXT ("MSK144 period saved: " + m_mskSaveName + ".wav");
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): MSK144 entered or left - every mode's slot comes here (commonActions (),
   and WSPR-2's own). The Fast Graph is the mode's alone, as in WSJT-X. And so is the audio frequency: an MSK144
   signal is 2.4 kHz wide around 1500 Hz, sent there and looked for there, so both frequency boxes are held at 1500 Hz
   while the mode is on (their range is that one value: whatever sets them - a double click, the sequencer, Tx/Rx
   lock - leaves them there) and get the other modes' values back when it is left; the settings keep those.
   (WSJT-X lets the Rx box move between 1400 and 1600 Hz: not here - the sequencer moves that box to his frequency
   and to the Tx box's in eight places, and F Tol reaches 500 Hz either side.) */
void MainWindow::mskModeState ()
{
  bool const on {m_mode == "MSK144"};
  m_mskActive = on;
  /* (2026-11-18) short messages: what Tx4 says is the mode's, and so is the messages' form - a short message left in
     Tx3 would be the next mode's to send, and the mode entered with a DX call wants its own */
  mskShLabel ();
  if (!m_mode.startsWith ("WSPR") && !ui->tx3->text ().isEmpty () && msk144::sh_form (ui->tx3->text ()) != mskShInEffect ())
    mskShMessages ();
  if (!on) m_fastGraph->hide ();
  ui->actionFast_Graph->setEnabled (on);
  if (on && m_mskBoxRx < 0)
    {
      m_mskBoxRx = ui->RxFreqSpinBox->value ();
      m_mskBoxTx = ui->TxFreqSpinBox->value ();
      ui->TxFreqSpinBox->setRange (1500, 1500);
      ui->RxFreqSpinBox->setRange (1500, 1500);
    }
  else if (!on && m_mskBoxRx >= 0)
    {
      int const rx {m_mskBoxRx}, tx {m_mskBoxTx};
      m_mskBoxRx = m_mskBoxTx = -1;
      ui->TxFreqSpinBox->setRange (100, 5000);   // the form's
      ui->RxFreqSpinBox->setRange (1, 5000);
      ui->TxFreqSpinBox->setValue (tx);
      ui->RxFreqSpinBox->setValue (rx);
    }
}

// Decode > MSK144 decoding: the T/R period, F Tol and the depth - WSJT-X's values; short messages; the threads
void MainWindow::mskMenuSetup ()
{
  m_mskTRGroup = new QActionGroup {this};
  int const periods[] = {5, 10, 15, 30};
  for (int period : periods)
    {
      auto a = ui->menuMSK144_TR->addAction (QString {"%1 s"}.arg (period));
      a->setCheckable (true); a->setData (period); a->setActionGroup (m_mskTRGroup);
    }
  connect (m_mskTRGroup, &QActionGroup::triggered, this, [this] (QAction * a) {
      if (a->data ().toInt () == m_mskTR) return;
      m_mskTR = a->data ().toInt ();
      // (step 1b) the pick is remembered for the band the dial is on, as WSJT-X does
      m_mskTRs[msk144::tr_slot (m_config.bands ()->find (m_freqNominal))] = m_mskTR;
      if (m_mskActive) mskApplyPeriod ();
    });
  m_mskFtolGroup = new QActionGroup {this};
  int const tols[] = {20, 50, 100, 150, 200, 250, 300, 350, 400, 450, 500};
  for (int tol : tols)
    {
      auto a = ui->menuMSK144_FTol->addAction (QString {"%1 Hz"}.arg (tol));
      a->setCheckable (true); a->setData (tol); a->setActionGroup (m_mskFtolGroup);
    }
  connect (m_mskFtolGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_mskFtol = a->data ().toInt ();});
  m_mskDepthGroup = new QActionGroup {this};
  ui->actionMSK144_Fast->setData (1); ui->actionMSK144_Normal->setData (2); ui->actionMSK144_Deep->setData (3);
  for (auto a : {ui->actionMSK144_Fast, ui->actionMSK144_Normal, ui->actionMSK144_Deep}) a->setActionGroup (m_mskDepthGroup);
  connect (m_mskDepthGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_mskDepth = a->data ().toInt ();});
  connect (ui->actionMSK144_Sh, &QAction::triggered, this, [this] (bool on) {mskShSet (on);});   // the operator's click
  /* (2026-11-30, MSK144_PLAN.md 5f) Threads - how many threads the decoder's frequency searches run on: Auto (the
     form's entry) and one to eight. The count changes the time a window takes, never what it gives. */
  m_mskThreadsGroup = new QActionGroup {this};
  ui->actionMSK144_ThreadsAuto->setData (0); ui->actionMSK144_ThreadsAuto->setActionGroup (m_mskThreadsGroup);
  for (int n = 1; n <= msk144::max_threads; ++n)
    {
      auto a = ui->menuMSK144_Threads->addAction (QString::number (n));
      a->setCheckable (true); a->setData (n); a->setActionGroup (m_mskThreadsGroup);
    }
  connect (m_mskThreadsGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_mskThreads = a->data ().toInt ();});
}

/* CE3TSK 2026-11-18 (MSK144_PLAN.md section 17): short messages - WSJT-X's "Sh" box, here an entry of Decode > MSK144
   decoding. "<K1ABC CE3TSK> R+03": 20 ms instead of 72, for the short pings of 2 m and up. With it on, in MSK144,
   Tx3, Tx4 and Tx5 are short messages (a roger and report, RRR, 73), the report is one of the seven a short message
   can carry, RRR answers his roger whatever the RRR/RR73 box says (there is no short RR73), and the decoder looks
   for his short messages - those of my call and the DX call alone (msk144feed.h). */
bool MainWindow::mskShInEffect () const
{
  return m_mskSh && m_mode == "MSK144" && msk144::sh_fits (m_config.my_callsign (), m_hisCall);
}

bool MainWindow::rrrInEffect () const
{
  return m_rrr || mskShInEffect ();
}

void MainWindow::mskShSet (bool on)
{
  if (on == m_mskSh) return;
  m_mskSh = on;
  mskShLabel ();
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"MSK144 short messages: %1"}.arg (on ? "on" : "off"));
  if (m_mode == "MSK144") mskShMessages ();
}

/* the second tab's button says what Tx4 will say.
   CE3TSK 2026-11-19 (TODO.md 3.-275, the review 3.-274's P8): by the rule the messages are made by - short messages IN
   EFFECT (mskShInEffect (): a pair of calls a short message has room for), not the entry and the mode alone. For a
   pair too long Tx4 holds RR73 with the box so, and the button said RRR. With no DX call there is no pair to ask
   about yet: the button says what Tx4 will say for one that fits. Asked again when the DX call changes. */
void MainWindow::mskShLabel ()
{
  bool const sh {m_mskSh && m_mode == "MSK144" && (m_hisCall.isEmpty () || mskShInEffect ())};
  ui->pbSendRRR->setText ((m_rrr || sh) ? "RRR" : "RR73");
}

/* the Tx messages again, in the form that holds now - after the entry's click, and on the way into and out of the mode
   (mskModeState ()). And nothing else, as regenerateForGrid ():
   genStdMsgs alone also resets the Tx selection and the QSO's progress and turns AutoSeq on again. Tx5 is written
   again, as in WSJT-X. A transmission under way goes on with the message it began. */
void MainWindow::mskShMessages ()
{
  if (m_hisCall.isEmpty () || ui->tx1->text ().isEmpty ()) return;   // nothing generated: nothing to put in another form
  QStringList const before {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (), ui->tx5->currentText (), ui->tx6->text ()};
  QString const gen0 {ui->genMsg->text ()};
  int const held = gen0.isEmpty () ? -1 : before.indexOf (gen0);
  QList<QRadioButton*> const txrb {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  int checked0 {-1};
  for (int i = 0; i < txrb.size (); ++i) if (txrb.at (i)->isChecked ()) checked0 = i;
  int const ntx0 {m_ntx};
  int const nlasttx0 {m_nlasttx};
  auto const progress0 = m_QSOProgress;
  bool const wasAutoSeq0 {m_wasAutoSeq};
  bool const txGenerated0 {m_txGenerated};
  QString const colour0 {m_dxCallEntryColour};
  m_wasAutoSeq = false;                // genStdMsgs would turn AutoSeq on again
  genStdMsgs (m_rpt);
  m_wasAutoSeq = wasAutoSeq0;
  m_txGenerated = txGenerated0;
  if (!colour0.isEmpty ()) setDxCallEntryColour (colour0);
  m_QSOProgress = progress0;
  m_ntx = ntx0;
  m_nlasttx = nlasttx0;
  if (checked0 >= 0) txrb.at (checked0)->setChecked (true);
  QStringList const after {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (), ui->tx5->currentText (), ui->tx6->text ()};
  ui->genMsg->setText (held >= 0 ? after.at (held) : gen0);
  statusChanged ();
}

/* a T/R period picked while MSK144 is on: what commonActions () does with the period, and no more - the mode's whole
   switch would also take the dial back to the band's working frequency */
void MainWindow::mskApplyPeriod ()
{
  /* (step 2) a transmission under way was started for the period that ends here - where it stops and where our
     period lies are the new period's from now on: it is halted, Enable Tx with it (WSJT-X lets it run on) */
  if ((m_transmitting || g_iptt == 1) && int (m_TRperiod) != m_mskTR) haltTx ("MSK144 T/R period changed ");
  m_TRperiod = m_mskTR;
  m_logDlg->setMsk144Period (m_TRperiod);   // (step 2) the Log QSO window's step beside End
  if (m_config.write_decoded_debug ())
    writeToALLTXT (QString {"MSK144 T/R period: %1 s (%2)"}.arg (m_mskTR).arg (m_config.bands ()->find (m_freqNominal)));
  if (m_tci) Q_EMIT m_config.transceiver_period (m_TRperiod);
  else { m_modulator->setPeriod (m_TRperiod); m_detector->setPeriod (m_TRperiod); }
  m_wideGraph->setPeriod (m_TRperiod, m_nsps);
  progressBar->setMaximum (int (m_TRperiod));
  progressBar->setFormat ("%v/" + QString::number (m_TRperiod));
  setClockStyle (true);
  m_fastGraph->setTRPeriod (m_TRperiod);   // (step 1b) its time scale: a block a pixel under 30 s, two blocks at 30 s
  mskNewRun ();                        // what is waiting was received in periods of the other length
}

/* (step 1b) the T/R period of the band the dial is on - WSJT-X remembers one for 2 m, one for 6 m and 4 m, one for
   the rest. After every band change, the program's own (band_changed ()) or one made at the rig
   (displayDialFrequency (), which also shows the band at the start), and in every mode: m_mskTR is the dial's band's
   at all times, so the Decode menu marks it and stores a pick for it whether MSK144 is on or not (2026-11-18, the
   review 3.-270 P4 and P9). */
void MainWindow::mskBandPeriod (QString const& band)
{
  int const period {m_mskTRs[msk144::tr_slot (band)]};
  if (period == m_mskTR) return;
  m_mskTR = period;
  mskMenuMark ();
  if (m_mskActive) mskApplyPeriod ();   // not on the way into the mode (its slot applies the period itself), nor at
}                                       // the program's start before the slot has run

// CE3TSK 2026-12-29 (the operator): Q65's rule, q65DepthMark () - the depth in force, to be picked with the default preset alone
void MainWindow::mskDepthMark ()
{
  if (!m_mskDepthGroup) return;
  for (auto a : m_mskDepthGroup->actions ())
    {
      a->setChecked (a->data ().toInt () == msk144_depth_in_force (m_mskAdd, m_mskDepth));
      a->setEnabled (msk144_depth_is_free (m_mskAdd));
    }
}

void MainWindow::mskMenuMark ()
{
  for (auto a : m_mskTRGroup->actions ()) a->setChecked (a->data ().toInt () == m_mskTR);
  for (auto a : m_mskFtolGroup->actions ()) a->setChecked (a->data ().toInt () == m_mskFtol);
  mskDepthMark ();
  ui->actionMSK144_Sh->setChecked (m_mskSh);
  for (auto a : m_mskThreadsGroup->actions ()) a->setChecked (a->data ().toInt () == m_mskThreads);
}

/* CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Decode > Q65 decoding. The periods, the sub-modes, F Tol's values and Max
   Drift's are built here from q65mode.h's lists; the depth and the switches are the form's entries. A pick is the
   setting from the next period on (q65Apply ()). */
void MainWindow::q65MenuSetup ()
{
  m_q65TRGroup = new QActionGroup {this};
  for (int period : q65::periods ())
    {
      auto a = ui->menuQ65_TR->addAction (QString {"%1 s"}.arg (period));
      a->setCheckable (true); a->setData (period); a->setActionGroup (m_q65TRGroup);
    }
  connect (m_q65TRGroup, &QActionGroup::triggered, this, [this] (QAction * a) {
      if (a->data ().toInt () == m_q65TR) return;
      m_q65TR = a->data ().toInt ();
      q65Apply ();
      q65BandRemember ();   // (2026-12-04) the pick is the band's from now on
    });
  m_q65SubmodeGroup = new QActionGroup {this};
  for (int submode = 0; submode <= 5; ++submode)
    {
      auto a = ui->menuQ65_Submode->addAction (q65::submode_letter (submode));
      a->setCheckable (true); a->setData (submode); a->setActionGroup (m_q65SubmodeGroup);
    }
  connect (m_q65SubmodeGroup, &QActionGroup::triggered, this, [this] (QAction * a) {
      if (a->data ().toInt () == m_q65Submode) return;
      m_q65Submode = a->data ().toInt ();
      q65Apply ();
      q65BandRemember ();   // (2026-12-04)
    });
  m_q65FtolGroup = new QActionGroup {this};
  for (int tol : q65::ftols ())
    {
      auto a = ui->menuQ65_FTol->addAction (QString {"%1 Hz"}.arg (tol));
      a->setCheckable (true); a->setData (tol); a->setActionGroup (m_q65FtolGroup);
    }
  connect (m_q65FtolGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_q65FTol = a->data ().toInt (); q65Apply ();});
  m_q65DriftGroup = new QActionGroup {this};
  for (int drift : q65::max_drifts ())
    {
      auto a = ui->menuQ65_MaxDrift->addAction (QString::number (drift));
      a->setCheckable (true); a->setData (drift); a->setActionGroup (m_q65DriftGroup);
    }
  connect (m_q65DriftGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_q65MaxDrift = a->data ().toInt ();});
  m_q65DepthGroup = new QActionGroup {this};
  ui->actionQ65_Fast->setData (1); ui->actionQ65_Normal->setData (2); ui->actionQ65_Deep->setData (3);
  for (auto a : {ui->actionQ65_Fast, ui->actionQ65_Normal, ui->actionQ65_Deep}) a->setActionGroup (m_q65DepthGroup);
  connect (m_q65DepthGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_q65Depth = a->data ().toInt ();});
  connect (ui->actionQ65_Averaging, &QAction::triggered, this, [this] (bool on) {m_q65Averaging = on;});
  connect (ui->actionQ65_AutoClearAvg, &QAction::triggered, this, [this] (bool on) {m_q65AutoClear = on;});
  connect (ui->actionQ65_Single, &QAction::triggered, this, [this] (bool on) {m_q65Single = on;});
  connect (ui->actionQ65_Eme, &QAction::triggered, this, [this] (bool on) {m_q65Eme = on; q65Apply ();});
  /* (2026-12-13, Q65_PLAN.md 8g) Repeat 73: the sequencer's, not the decoder's - asked at its next pass (process_Auto ()) */
  connect (ui->actionQ65_Repeat73, &QAction::triggered, this, [this] (bool on) {m_q65Repeat73 = on;});
  /* (2026-12-14, Q65_PLAN.md 8h) Pileup. In Q65 the switch changes the messages' shape - a report or the grid - so, as a change
     of the special operating activity (refreshSpecialOp ()), nothing generated is safe to send and a QSO under way cannot go on:
     the DX call and the messages are cleared and a transmission is halted. In another mode it waits for Q65. */
  connect (ui->actionQ65_Pileup, &QAction::triggered, this, [this] (bool on) {
      if (on == m_q65Pileup) return;
      m_q65Pileup = on;
      q65PileupApply ();
      if (m_mode != "Q65") return;
      if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Q65 Pileup switched %1, TX halted and messages cleared"}.arg (on ? "on" : "off"));
      onQsoAbandoned ();
      clearDX (" cleared, Q65 Pileup switched");
      if (m_enableTx || m_transmitting || m_btxok || g_iptt==1) haltTx ("Q65 Pileup switched ");
    });
  /* Clear Avg: the next decode empties the decoder's averages before it begins (WSJT-X's nclearave), and the two
     counts read nought from now. */
  connect (ui->actionQ65_ClearAvg, &QAction::triggered, this, [this] () {m_q65ClearAvg = true; m_q65Averages = 0; q65MenuMark ();});
  /* (2026-12-03) Threads - how many threads the decoder's fine search runs on: Auto (the form's entry) and one to
     twenty-four, as FT8's. The count changes the time a period takes, never what it gives (lib/q65/q65_side.f90). */
  m_q65ThreadsGroup = new QActionGroup {this};
  ui->actionQ65_ThreadsAuto->setData (0); ui->actionQ65_ThreadsAuto->setActionGroup (m_q65ThreadsGroup);
  for (int n = 1; n <= q65::max_threads; ++n)
    {
      auto a = ui->menuQ65_Threads->addAction (QString::number (n));
      a->setCheckable (true); a->setData (n); a->setActionGroup (m_q65ThreadsGroup);
    }
  connect (m_q65ThreadsGroup, &QActionGroup::triggered, this, [this] (QAction * a) {m_q65Threads = a->data ().toInt ();});
  q65MenuMark ();
}

/* CE3TSK 2026-12-28: a page of the message tabs with the most used settings of one mode - "Q" for Q65, "M" for MSK144
   (2026-12-29). No setting is kept or judged on it: a control shows entries of the Decode menu - their words, their marks,
   which of them are greyed - and a pick presses the entry. Whatever changes an entry (the menu, a band's own period)
   is seen here through QAction::changed. No control takes the keyboard, and none asks for
   width: the main window's minimum stays, a label may be cut and stands whole in its tip. */
namespace
{
  // the pages that are among the tabs in their mode alone - J, M and Q - carry this property: their tabs are coloured
  char const * const mode_page {"modePage"};
  char const * const tab_tip {"tabTip"};   // (2026-12-29) and what a page's tab says under the pointer

  /* (2026-12-29, the operator: "highlighted and make it easier to select it") the colour of those tabs, laid over the tab bar:
     the light style draws the tabs itself and the dark style's sheet draws them, and a tab has no background to set in
     either. The layer takes no click, and is as large as the bar. */
  class ModeTabColour final
    : public QWidget
  {
  public:
    ModeTabColour (QTabWidget * tabs, bool const& dark, bool const& tips)
      : QWidget {tabs->tabBar ()}
      , tabs_ {tabs}
      , dark_ (dark)
      , tips_ (tips)
    {
      setAttribute (Qt::WA_TransparentForMouseEvents);
      tabs->tabBar ()->installEventFilter (this);
      setGeometry (tabs->tabBar ()->rect ());
    }

  protected:
    bool eventFilter (QObject * object, QEvent * event) override
    {
      if (event->type () == QEvent::Resize) setGeometry (tabs_->tabBar ()->rect ());
      /* the tabs' tips: from the pages, not setTabToolTip () - J, M and Q are taken out of the tabs and put back, and a tab's
         own tip goes with it */
      if (event->type () == QEvent::ToolTip)
        {
          auto const * const help = static_cast<QHelpEvent *> (event);
          int const tab {tabs_->tabBar ()->tabAt (help->pos ())};
          auto const text = tab < 0 ? QString {} : tabs_->widget (tab)->property (tab_tip).toString ();
          if (!tips_ || text.isEmpty ()) QToolTip::hideText ();
          else QToolTip::showText (help->globalPos (), wrap_tooltip (text), tabs_->tabBar (), tabs_->tabBar ()->tabRect (tab));
          return true;
        }
      return QWidget::eventFilter (object, event);
    }

    void paintEvent (QPaintEvent *) override
    {
      QPainter painter {this};
      painter.setRenderHint (QPainter::Antialiasing);
      auto * const bar = tabs_->tabBar ();
      for (int i = 0; i < tabs_->count (); ++i)
        {
          if (!tabs_->widget (i)->property (mode_page).toBool ()) continue;
          // the triangular tab at the left side: its slopes run over a third of the height each
          QRectF const r {bar->tabRect (i)};
          qreal const slope {r.height () / 3.};
          auto const shape = QPolygonF {} << r.topRight () << QPointF {r.left () + 2., r.top () + slope}
                                          << QPointF {r.left () + 2., r.bottom () - slope} << r.bottomRight ();
          if (!dark_)
            {
              // blended: the letter and the outline stay black
              painter.setPen (Qt::NoPen);
              painter.setBrush (QColor {255, 200, 80});
              painter.setCompositionMode (QPainter::CompositionMode_Multiply);
              painter.drawPolygon (shape);
              continue;
            }
          // (2026-12-29) the dark style: a blend with the lighter ground of the tab in front came out pale, its letter hard to read
          painter.setPen (QColor {224, 225, 227});   // the sheet's text
          painter.setBrush (i == tabs_->currentIndex () ? QColor {176, 108, 0} : QColor {128, 78, 0});
          // a little larger than the light one's: over the outline the style has drawn
          qreal const cover {r.height () / 4.};
          painter.drawPolygon (QPolygonF {} << r.topRight () << QPointF {r.left () + 1., r.top () + cover}
                               << QPointF {r.left () + 1., r.bottom () - cover} << r.bottomRight ());
          painter.save ();
          painter.setFont (bar->font ());
          painter.translate (r.center ());
          painter.rotate (-90.);
          painter.drawText (QRectF {-r.height () / 2., -r.width () / 2., r.height (), r.width ()}, Qt::AlignCenter, tabs_->tabText (i));
          painter.restore ();
        }
    }

  private:
    QTabWidget * tabs_;
    bool const& dark_;       // the main window's, as it is at the moment of painting
    bool const& tips_;       // View > the main window's tooltips: this filter is asked before the window's own (its eventFilter ())
  };

  QString menu_words (QString text) { return text.remove ('&'); }

  struct ModePage
  {
    QWidget * page;
    QObject * wheel;       // swallows the wheel over the lists (eventFilter ())
    QVBoxLayout * lines;

    ModePage (QWidget * page, QObject * wheel)
      : page {page}
      , wheel {wheel}
      , lines {new QVBoxLayout {page}}
    {
      page->setProperty (mode_page, true);
      lines->setContentsMargins (4, 2, 4, 2);   // no higher than page 1: the window stays as it is when the page comes and goes
      lines->setSpacing (2);
    }

    static void prepare (QWidget * w, QString const& name)
    {
      w->setObjectName (name);
      w->setFocusPolicy (Qt::NoFocus);
      w->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
    }

    QHBoxLayout * line ()
    {
      auto * const row = new QHBoxLayout;
      row->setSpacing (4);
      lines->addLayout (row);
      return row;
    }

    // a menu of entries of which one is in force: its title and a list
    void pick (QHBoxLayout * row, char const * name, QMenu * menu)
    {
      auto const label = menu_words (menu->title ());
      auto const entries = menu->actions ();
      row->addWidget (new QLabel {label, page});
      auto * const box = new QComboBox {page};
      prepare (box, name);
      box->installEventFilter (wheel);
      for (int i = 0; i < entries.size (); ++i) box->addItem (QString {});
      auto const show = [box, entries, label] {
          int marked {-1};              // no entry marked: the box is empty
          auto * const model = qobject_cast<QStandardItemModel *> (box->model ());
          for (int i = 0; i < entries.size (); ++i)
            {
              box->setItemText (i, menu_words (entries.at (i)->text ()));
              if (model) model->item (i)->setEnabled (entries.at (i)->isEnabled ());
              if (entries.at (i)->isChecked ()) marked = i;
            }
          box->setCurrentIndex (marked);
          box->setToolTip (wrap_tooltip (label + ": " + box->currentText ()));
        };
      for (auto * const entry : entries) QObject::connect (entry, &QAction::changed, box, show);
      QObject::connect (box, QOverload<int>::of (&QComboBox::activated), box, [entries, show] (int i) {
          if (!entries.at (i)->isChecked ()) entries.at (i)->trigger ();
          show ();
        });
      show ();
      row->addWidget (box, 1);
    }

    // one entry: a check box, or a button where it is none
    QAbstractButton * button (QAction * entry)
    {
      QAbstractButton * button;
      if (entry->isCheckable ()) button = new QCheckBox {page};
      else button = new QPushButton {page};
      prepare (button, "page_" + entry->objectName ());
      auto const show = [button, entry] {
          button->setText (menu_words (entry->text ()));
          button->setEnabled (entry->isEnabled ());
          if (entry->isCheckable ()) button->setChecked (entry->isChecked ());
          button->setToolTip (wrap_tooltip (menu_words (entry->text ()) + "\n" + entry->toolTip ()));
        };
      QObject::connect (entry, &QAction::changed, button, show);
      QObject::connect (button, &QAbstractButton::clicked, button, [entry, show] { entry->trigger (); show (); });
      show ();
      return button;
    }
  };
}

/* CE3TSK 2026-12-28 (the operator: the most important Q65 settings on "a Q tab for Q65", as WSJT-X has them on its main
   window): page "Q" of the message tabs, entries of Decode > Q65 decoding. The depth and the
   presets are not on it (2026-12-29, the operator): they stay in the menu, the presets on the lamp's right click too. */
void MainWindow::q65PageSetup ()
{
  m_q65Page = new QWidget {ui->tabWidget};
  m_q65Page->hide ();   // no page of the message tabs until the mode is on (modePages ())
  ModePage page {m_q65Page, this};
  auto * row = page.line ();
  page.pick (row, "q65PagePeriod", ui->menuQ65_TR);
  page.pick (row, "q65PageSubmode", ui->menuQ65_Submode);
  row = page.line ();
  page.pick (row, "q65PageFTol", ui->menuQ65_FTol);
  page.pick (row, "q65PageMaxDrift", ui->menuQ65_MaxDrift);

  auto * const grid = new QGridLayout;
  grid->setHorizontalSpacing (4);
  grid->setVerticalSpacing (2);
  grid->setColumnStretch (0, 3);
  grid->setColumnStretch (1, 2);
  // the long labels stand in the left column, the wide one; the longest, in most languages, has its row to itself
  struct { QAction * entry; int row; int column; int columns; } const places[] = {
    {ui->actionQ65_Averaging, 0, 0, 1}, {ui->actionQ65_Repeat73, 0, 1, 1},
    {ui->actionQ65_AutoClearAvg, 1, 0, 2},
    {ui->actionQ65_Single, 2, 0, 1}, {ui->actionQ65_Pileup, 2, 1, 1},
    {ui->actionQ65_Eme, 3, 0, 1}, {ui->actionQ65_ClearAvg, 3, 1, 1}};
  for (auto const& place : places) grid->addWidget (page.button (place.entry), place.row, place.column, 1, place.columns);
  page.lines->addLayout (grid);
  page.lines->addStretch (1);
}

/* CE3TSK 2026-12-29 (the operator: "a M tab ... when MSK144 mode is selected and put there T/R period and F Tol and Short
   messages (Sh)"): page "M" of the message tabs, entries of Decode > MSK144 decoding */
void MainWindow::mskPageSetup ()
{
  m_mskPage = new QWidget {ui->tabWidget};
  m_mskPage->hide ();
  ModePage page {m_mskPage, this};
  auto * row = page.line ();
  page.pick (row, "mskPagePeriod", ui->menuMSK144_TR);
  page.pick (row, "mskPageFTol", ui->menuMSK144_FTol);
  page.lines->addWidget (page.button (ui->actionMSK144_Sh));
  page.lines->addStretch (1);
  ui->tabWidget->widget (0)->setProperty (tab_tip, tr ("Standard messages: Tx 1 to Tx 6"));
  ui->tabWidget->widget (1)->setProperty (tab_tip, tr ("Messages by button, one for each step of a QSO, and free text"));
  m_hopTab->setProperty (tab_tip, m_hopButton->text ());
  m_q65Page->setProperty (tab_tip, menu_words (ui->menuQ65_decoding->title ()));
  m_mskPage->setProperty (tab_tip, menu_words (ui->menuMSK144_decoding->title ()));
  new ModeTabColour {ui->tabWidget, m_useDarkStyle, m_showTooltips};   // the tab bar's child: over the tabs of J, M and Q, whichever is there
}

/* into a mode or out of it. Page "Q" is among the message tabs in Q65 and page "M" in MSK144, and in no other mode (the
   operator, 2026-12-28: "instead of being disabled it is hidden") - taken out and put back, since QTabWidget hides a tab only
   from Qt 5.15 on. Left with the page in front, tab "1" is shown (the
   operator, 2026-12-29), and its messages are the ones sent: Qt by itself would show the page beside it. Coming
   into the mode the page in front stays: the messages are what is worked with. */
void MainWindow::modePages ()
{
  struct { QWidget * page; char const * mode; char const * letter; } const pages[] = {{m_q65Page, "Q65", "Q"}, {m_mskPage, "MSK144", "M"}};
  for (auto const& p : pages)
    {
      int const tab {ui->tabWidget->indexOf (p.page)};
      if (m_mode == p.mode)
        {
          if (tab < 0) ui->tabWidget->addTab (p.page, p.letter);
          continue;
        }
      if (tab < 0) continue;
      if (ui->tabWidget->currentWidget () == p.page) ui->tabWidget->setCurrentIndex (0);
      ui->tabWidget->removeTab (tab);
    }
}

/* CE3TSK 2026-12-29 (the operator): Fast, Normal and Deep show the depth in force and can be picked with the default preset
   alone; with any other they are greyed and Deep is marked (q65preset.h, q65_depth_in_force ()) */
void MainWindow::q65DepthMark ()
{
  if (!m_q65DepthGroup) return;
  for (auto a : m_q65DepthGroup->actions ())
    {
      a->setChecked (a->data ().toInt () == q65_depth_in_force (m_q65Add, m_q65Depth));
      a->setEnabled (q65_depth_is_free (m_q65Add));
    }
}

// the marks of Decode > Q65 decoding; the sub-modes the period has not are greyed; Clear Avg carries the two counts
void MainWindow::q65MenuMark ()
{
  if (!m_q65TRGroup) return;
  for (auto a : m_q65TRGroup->actions ()) a->setChecked (a->data ().toInt () == m_q65TR);
  for (auto a : m_q65SubmodeGroup->actions ())
    {
      a->setChecked (a->data ().toInt () == m_q65Submode);
      a->setEnabled (a->data ().toInt () <= q65::max_submode (m_q65TR));
    }
  for (auto a : m_q65FtolGroup->actions ()) a->setChecked (a->data ().toInt () == m_q65FTol);
  for (auto a : m_q65DriftGroup->actions ()) a->setChecked (a->data ().toInt () == m_q65MaxDrift);
  q65DepthMark ();
  ui->actionQ65_Averaging->setChecked (m_q65Averaging);
  ui->actionQ65_AutoClearAvg->setChecked (m_q65AutoClear);
  ui->actionQ65_Single->setChecked (m_q65Single);
  ui->actionQ65_Eme->setChecked (m_q65Eme);
  ui->actionQ65_Repeat73->setChecked (m_q65Repeat73);
  ui->actionQ65_Pileup->setChecked (m_q65Pileup);
  for (auto a : m_q65ThreadsGroup->actions ()) a->setChecked (a->data ().toInt () == m_q65Threads);
  ui->actionQ65_ClearAvg->setText (tr ("Clear Avg") + QString {"   %1  %2"}.arg (m_q65Averages / 1000).arg (m_q65Averages % 1000));
}

/* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, decisions 33 and 34): Pileup in force (q65pileup.h) or not, as the mode and the switch are now -
   asked by every mode change (switch_mode ()), the switch, and the Settings' accept (refreshSpecialOp () asks the rules alone).
   The rules in force are Pileup's row of contestrules.h - the grid exchange and Skip Tx1 - while no contest runs. Coming into force
   the operator's Skip Tx1 is parked ([Common] Q65PileupParked, Q65PileupSkipTx1: kept over a restart in force) and Skip Tx1 put on;
   applyContestLock () greys it and the Tx1 row. Going out of force the two are free again and Skip Tx1 is the operator's - unless a
   contest that holds it has come in, which has parked it (parkContestState ()). The flag of our next transmission is forgotten. */
void MainWindow::q65PileupApply ()
{
  bool const now {q65Pileup ()};
  m_contest = contest_rules::in_force (m_config.contest (), now);
  m_qsoHistory.contest (m_contest);
  m_qsoHistory2.contest (m_contest);
  ui->decodedTextBrowser->setContest (m_contest);    // the windows classify a line by them (refreshSpecialOp () says why)
  ui->decodedTextBrowser2->setContest (m_contest);
  if (m_mode == "Q65") mode_label->setText (q65_pileup::label (q65::label (m_q65TR, m_q65Submode), now));
  bool const changed {now != m_q65PileupInForce};
  m_q65PileupInForce = now;
  if (changed) { m_q65PileupFlag.forget (); m_q65PileupCopied.forget (); }
  if (now)
    {
      if (!m_q65PileupParked.valid) { m_q65PileupParked.skipTx1 = m_skipTx1; m_q65PileupParked.valid = true; }
      if (!ui->skipTx1->isChecked ()) { ui->skipTx1->setChecked (true); on_skipTx1_clicked (true); }
    }
  if (changed) applyContestLock (m_contest.running);
  if (!now && m_q65PileupParked.valid)
    {
      if (!m_contest.running && m_skipTx1 != m_q65PileupParked.skipTx1 && ui->skipTx1->isEnabled ())
        { ui->skipTx1->setChecked (m_q65PileupParked.skipTx1); on_skipTx1_clicked (m_q65PileupParked.skipTx1); }
      m_q65PileupParked.valid = false;
    }
  if (changed && m_config.write_decoded_debug ()) writeToALLTXT (QString {"Q65 Pileup %1"}.arg (now ? "in force" : "not in force"));
  if (changed) q65CallersRefresh ();
}

/* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): the callers window (q65callerswindow.h). The list is the decoder's file, read by WSJT-X's
   get_q3list; the window shows it in Q65 Pileup and says so otherwise. */
QString MainWindow::q65CallersFile () const
{
  return QDir::toNativeSeparators (m_dataDir.absoluteFilePath ("tsil.3q"));
}

void MainWindow::on_actionQ65_Pileup_callers_triggered ()
{
  if (!m_q65CallersWindow)
    {
      m_q65CallersWindow = new Q65CallersWindow {m_settings, this};
      m_q65CallersWindow->setMoonDown (m_q65PileupMoonDown);
      connect (m_q65CallersWindow, &Q65CallersWindow::work, this, &MainWindow::q65CallerWork);
      connect (m_q65CallersWindow, &Q65CallersWindow::remove, this, &MainWindow::q65CallerRemove);
      connect (m_q65CallersWindow, &Q65CallersWindow::refreshWanted, this, &MainWindow::q65CallersRefresh);
      connect (m_q65CallersWindow, &Q65CallersWindow::moonDownChanged, this, [this] (bool show) {m_q65PileupMoonDown = show; q65CallersRefresh ();});
      connect (this, &MainWindow::finished, m_q65CallersWindow.data (), &QWidget::close);
    }
  if (m_q65CallersWindow->isMinimized ()) m_q65CallersWindow->showNormal (); else m_q65CallersWindow->show ();
  m_q65CallersWindow->raise ();
  m_q65CallersWindow->activateWindow ();
}

/* WSJT-X's refreshPileupList (): get_q3list with the Moon's rule - not for a recording played (bDiskData), and not with "Show callers
   whose Moon is down" (decision 35) - and "#" behind each caller whose last line carried the flag */
void MainWindow::q65CallersRefresh ()
{
  if (!m_q65CallersWindow || !m_q65CallersWindow->isVisible ()) return;
  QStringList rows;
  if (q65Pileup ())
    {
      QByteArray fname {q65CallersFile ().toLocal8Bit ()};
      bool noMoonRule {m_diskData || m_q65PileupMoonDown};
      int capacity {q65_pileup::max_callers};
      int nlist {0};
      QByteArray list (capacity * q65_pileup::row_width, '\0');
      get_q3list_ (fname.data (), &noMoonRule, &capacity, &nlist, list.data (), fname.size (), q65_pileup::row_width);
      for (int i = 0; i < qMin (nlist, capacity); ++i)
        {
          QString const row {QString::fromLatin1 (list.constData () + i * q65_pileup::row_width, q65_pileup::row_width)};
          rows << q65_pileup::shown_row (row, m_q65PileupCopied.contains (q65_pileup::row_call (row)));
        }
    }
  m_q65CallersWindow->setRows (rows, q65Pileup ());
}

/* WSJT-X's callSandP2 () in Pileup: his call and grid into the DX boxes, Tx first, the messages made, Tx3 ("R" and my grid - his grid
   is in hand), Enable Tx; a transmission under way begun anew (on_txb3_clicked ()) */
void MainWindow::q65CallerWork (QString const& call, QString const& grid)
{
  if (!q65Pileup () || call.isEmpty ()) return;
  if (m_config.write_decoded_debug ()) writeToALLTXT ("Q65 Pileup: " + call + " " + grid + " worked from the callers window");
  /* (the review of 8h, finding 1) Tx 1st set as WSJT-X sets it - the value and the button, not through the button's click: its
     handler clears the DX call when Enable Tx and AutoSeq are on and the messages were made for the other period, and wiped
     the call put in here */
  if (!m_txFirst && setTxFirst (true, true)) setMinButton ();
  ui->dxCallEntry->setText (call);
  ui->dxGridEntry->setText (grid);
  /* CE3TSK 2026-12-15 (8h, case 28's repeat): the messages made with the report the QSO history holds for him - the one the
     sequencer holds against ours at the next decode (process_Auto (), autoseq_step::new_report ()); WSJT-X's "-22" only when it
     holds none. With the -22 that decode took his measured report for a new one and made the messages again, Tx2 chosen (Skip
     Tx1 is on in Pileup), and a period in which he was not heard sent "HIS MY GRID" instead of R and our grid again. In Pileup
     no message carries the report: what goes out is the same */
  unsigned qsoBegin {0};
  QString hisRpt, ourRpt;
  m_qsoHistory.log_data (call, qsoBegin, hisRpt, ourRpt);
  genStdMsgs (ourRpt.isEmpty () ? QString {"-22"} : ourRpt);
  on_txb3_clicked ();
  if (!m_enableTx) ui->enableTxButton->click ();
}

void MainWindow::q65CallerRemove (QString const& call)
{
  if (call.isEmpty ()) return;
  QByteArray fname {q65CallersFile ().toLocal8Bit ()};
  QByteArray dxcall {call.toLatin1 ()};
  rm_q3list_ (fname.data (), dxcall.data (), fname.size (), dxcall.size ());
  m_q65CallersEdits.removed (call, m_decoderBusy);   // (the review of 8h, finding 2) during a decode: again at its end
  if (m_config.write_decoded_debug ()) writeToALLTXT ("Q65 Pileup: " + call + " taken off the callers' list");
  q65CallersRefresh ();
}

/* (the review of 8h, finding 2) a decode has ended - the decoder wrote tsil.3q as it had read it at the decode's beginning, with the
   callers it heard: an erase or a removal made meanwhile is made again (q65pileup.h CallersEdits), the decoder's own routine directly */
void MainWindow::q65CallersRedo ()
{
  QByteArray fname {q65CallersFile ().toLocal8Bit ()};
  if (m_q65CallersEdits.takeErased ())
    {
      QFile::remove (q65CallersFile ());
      if (m_config.write_decoded_debug ()) writeToALLTXT ("Q65 Pileup: the list of callers erased again - a decode was under way");
    }
  for (auto const& call : m_q65CallersEdits.takeRemoved ())
    {
      QByteArray dxcall {call.toLatin1 ()};
      rm_q3list_ (fname.data (), dxcall.data (), fname.size (), dxcall.size ());
      if (m_config.write_decoded_debug ()) writeToALLTXT ("Q65 Pileup: " + call + " taken off the callers' list again - a decode was under way");
    }
}

void MainWindow::on_actionErase_list_of_Q65_callers_triggered ()
{
  int const ret {JTDXMessageBox::warning_message (this, "", tr ("Confirm Erase"), tr ("Are you sure you want to erase the list of Q65 callers?"),
                                                  "", JTDXMessageBox::Yes | JTDXMessageBox::No, JTDXMessageBox::Yes)};
  if (ret != JTDXMessageBox::Yes) return;
  QFile::remove (q65CallersFile ());
  m_q65CallersEdits.erased (m_decoderBusy);   // (the review of 8h, finding 2) during a decode: again at its end
  q65CallersRefresh ();
}

/* a period, a sub-mode, F Tol or the EME delay picked: what commonActions () does with the period and no more - the
   mode's whole switch would also take the dial back to the band's working frequency. A sub-mode the new period has
   not becomes its widest. Outside the mode the pick is kept and nothing else is done. */
void MainWindow::q65Apply ()
{
  m_q65Submode = q65::valid_submode (m_q65Submode, m_q65TR);
  q65MenuMark ();
  if (m_mode != "Q65") return;
  bool const period_changed {int (m_TRperiod) != m_q65TR};
  /* (2026-12-13) and a run of 73s ends with the period and the sub-mode it began in: what went out before is not what
     the other station adds up now (autoseqstep.h run_of_73 (); process_Auto () takes the mark off again) */
  if (period_changed || m_q65SubmodeInUse != m_q65Submode) m_q65RunBroken = true;
  /* (step 2) a transmission under way was started with the symbols and the spacing that end here: it is halted,
     Enable Tx with it - a period, and a sub-mode too, since the tones in the air are the old one's */
  if ((m_transmitting || g_iptt == 1) && (period_changed || m_q65SubmodeInUse != m_q65Submode)) haltTx ("Q65 T/R period or sub-mode changed ");
  m_q65SubmodeInUse = m_q65Submode;
  m_TRperiod = m_q65TR;
  m_logDlg->setQ65Period (m_TRperiod);
  m_hsymStop = q65::hsym_stop (m_q65TR, m_q65Eme);
  mode_label->setText (q65_pileup::label (q65::label (m_q65TR, m_q65Submode), q65Pileup ()));
  m_wideGraph->setSubMode (m_q65Submode);   // (step 1b) the marks' width and F Tol's bar
  m_wideGraph->setTol (m_q65FTol);
  if (!period_changed) return;
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Q65 T/R period: %1 s"}.arg (m_q65TR));
  if (m_tci) Q_EMIT m_config.transceiver_period (m_TRperiod);
  else { m_modulator->setPeriod (m_TRperiod); m_detector->setPeriod (m_TRperiod); }
  m_wideGraph->setPeriod (m_TRperiod, m_nsps);
  progressBar->setMaximum (int (m_TRperiod));
  progressBar->setFormat ("%v/" + QString::number (m_TRperiod));
  setMinButton ();
  setClockStyle (true);
}

/* the period's recording (Save): what the decoder was given - the samples received, and nothing behind them. The
   buffer behind them still holds an earlier period, and the audio thread goes on writing there; so the file is
   written from a copy, the period long (WSJT-X's own decoder ends its run at a file that is shorter). */
/* CE3TSK 2026-12-04: the period and the sub-mode are the band's - what was last picked on it, else what it begins
   with (q65mode.h: 30A on 6 m, 60C from 2 m to 23 cm, 60D from 13 cm up). Asked at a band change, in every mode -
   the Decode menu's marks are the band's; in Q65 the new pair is in force at once, as a pick is (q65Apply ()). */
void MainWindow::q65BandMode (QString const& band)
{
  if (band.isEmpty ()) return;
  q65::BandMode const pair {q65::band_mode (m_q65BandModes, band)};
  if (pair.period == m_q65TR && pair.submode == m_q65Submode) return;
  m_q65TR = pair.period;
  m_q65Submode = pair.submode;
  q65Apply ();
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Q65 on %1: %2"}.arg (band, q65::label (m_q65TR, m_q65Submode)));
}

// a period or a sub-mode picked: remembered for the band the dial is on
void MainWindow::q65BandRemember ()
{
  QString const band {m_config.bands ()->find (m_freqNominal)};
  QString const word {q65::band_mode_word (m_q65TR, m_q65Submode)};
  if (!band.isEmpty () && !word.isEmpty ()) m_q65BandModes.insert (band, word);
}

void MainWindow::q65SaveRecording (QDateTime const& now)
{
  int const n {int (m_TRperiod) * RX_SAMPLE_RATE};
  int const got {qBound (0, dec_data.params.kin, n)};
  QVector<qint16> audio (n, 0);
  std::copy (dec_data.d2, dec_data.d2 + got, audio.begin ());
  QString const name {m_fnameWE};
  QString const call {m_config.my_callsign ()}, grid {m_config.my_grid ()}, hisCall {m_hisCall}, hisGrid {m_hisGrid};
  QString const mode {q65::label (m_q65TR, m_q65Submode)};
  Frequency const dial {m_freqNominal};
  auto * const clock = m_jtdxtime;
  m_saveWAVWatcher.setFuture (QtConcurrent::run ([this, name, audio, call, grid, mode, dial, hisCall, hisGrid, clock] {
      return save_wave_file (name, audio.constData (), audio.size (), call, grid, mode, dial, hisCall, hisGrid, clock);
    }));
  if (m_config.write_decoded_debug ()) writeToALLTXT ("Q65 period saved: " + q65::recording_name (now, m_q65TR) + ".wav");
}

void MainWindow::diskDat()                                   //diskDat()
{
  if(dec_data.params.kin>0) {
    if(m_mode=="MSK144") { mskPlayRecording (); return; }   // CE3TSK 2026-11-17: its own windows, see mskSink ()
    int k;
    int kstep=m_FFTSize;
    m_diskData=true;
    m_wideGraph->setCqOrigin (static_cast<qint64> (m_freqNominal), m_mode, true);   // (3.-250's review) the live CQ calls hidden
    // (2026-11-15) its rows one period of their own: its decoded lines go to it (tracespots.h)
    m_wideGraph->beginReplay ();
    /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): a recording opened in JTTY goes to the receiver's thread, and the
       waterfall is drawn here as ever - as far as the recording goes: the mode's period is 180 s, and a recording
       of ten seconds has nothing behind it to draw. The next recording of "Decode remaining files in directory" is
       opened when the walk AND these rows are done (the review of step 1: the walk of a short recording ended
       first, and the next one's diskDat () ran inside this loop). */
    bool const jtty {m_mode=="JTTY"};
    if(jtty) { m_jttyDrawing=true; m_jttyFileEnded=false; jttyPlayRecording (); }
    for(int n=1; n<=m_hsymStop; n++) {                      // Do the waterfall spectra
      k=(n+1)*kstep;
      if(jtty && k > dec_data.params.kin + kstep) break;
//      if(k > dec_data.params.kin) break;
      dec_data.params.npts8=k/8;
      dataSink(k);
      qApp->processEvents();                                //Update the waterfall
    }
    if(jtty) {
      m_jttyDrawing=false;
      if(m_jttyFileEnded) { m_jttyFileEnded=false; if(m_diskData) m_startAnother=m_loopall; }
    }
  } else {
    JTDXMessageBox::information_message(this, "", tr("No data read from disk. Wrong file format?"));
  }
}

//Delete ../save/*.wav
void MainWindow::on_actionDelete_all_wav_files_in_SaveDir_triggered()
{
  if (JTDXMessageBox::Yes == JTDXMessageBox::warning_message(this, "", tr("Confirm Delete"),
                                              tr("Are you sure you want to delete all *.wav and *.c2 files in\n") +
                                              QDir::toNativeSeparators(m_config.save_directory ().absolutePath ()) + " ?",
                                              "", JTDXMessageBox::Yes | JTDXMessageBox::No, JTDXMessageBox::Yes)) {
    Q_FOREACH (auto const& file
               , m_config.save_directory ().entryList ({"*.wav", "*.c2"}, QDir::Files | QDir::Writable)) {
      m_config.save_directory ().remove (file);
    }
  }
}

/* CE3TSK 2026-10-23 (TODO.md 3.-192): Save > Remove saved files after 30 days, as WSJT-X 3.0 has it - at each start the
   recordings in the save directory last changed more than 30 days ago are deleted: the program's own alone, by the names it
   gives them (the review of 3.-192, 1), never a subdirectory or what is in one (savepurge.h). The computer's clock, not
   the program's, which a time sync moves. */
/* CE3TSK 2026-12-13 (TODO.md 3.-388, LOG_BACKUP_PLAN.md; the idea is Yoshi JP1LRT's): File > Back up the logs at start
   and exit - wsjtx_log.adi and every contest log, each as a ZIP in the data folder's log_backup, ten versions of the
   main log and three of the others; none when a log is what its newest backup holds. A log is only read (logbackup.h
   has the rules). With debug on, a line a log in ALL.TXT (logBackupNote ()); a backup that FAILED is a line there whatever the setting,
   and at the start a word in the status bar - the program starts and closes all the same, and nothing is removed.
   A log another program was writing is left for the next time, and is no failure. */
void MainWindow::backUpLogs (bool atStart)
{
  if (!ui->actionBack_up_logs->isChecked ()) return;
  qint64 const began {QDateTime::currentMSecsSinceEpoch ()};
  QStringList failed, lines;
  int logs {0};
  for (auto const& r : log_backup::run (m_dataDir, QDateTime::currentDateTimeUtc ()))
    {
      ++logs;
      if (log_backup::failed (r.outcome))
        {
          lines << log_backup::debug_line (r);
          failed << r.log + ": " + logBackupWhy (r);
        }
      else if (m_config.write_decoded_debug ()) lines << log_backup::debug_line (r);
    }
  if (m_config.write_decoded_debug ())
    lines << QString {"Log backup at the %1: %2 log(s) in %3 ms"}.arg (atStart ? "start" : "close").arg (logs)
             .arg (QDateTime::currentMSecsSinceEpoch () - began);
  logBackupNote (lines);
  if (atStart && !failed.isEmpty ())
    {
      // once the start is over: a message shown from here, in the constructor, is painted over by the status bar's own
      // fields, which the start still shows one by one - a few letters of it were left to read (seen on screen)
      QString const text {tr ("Log backup failed: %1").arg (failed.join ("; "))};
      QTimer::singleShot (1500, this, [this, text] {statusBar ()->showMessage (text, 20000);});
    }
}

/* The backup's lines in ALL.TXT - in one write, and without writeToALLTXT ()'s box when the file cannot be opened:
   they are written from the constructor and from closeEvent (), where a box runs an event loop of its own on a
   window half built or half closed (the second review of the change, reproduced on screen: with a data folder
   that could not be written, a box stood where the main window should have come). A line that cannot be written
   is not written; the status bar has the failure's word. */
void MainWindow::logBackupNote (QStringList const& lines)
{
  if (lines.isEmpty ()) return;
  QFile f {m_dataDir.absoluteFilePath (m_jtdxtime->currentDateTimeUtc2 ().toString ("yyyyMM_") + "ALL.TXT")};
  if (!f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) return;
  QTextStream out {&f};
  for (auto const& line : lines)
    out << m_jtdxtime->currentDateTimeUtc2 ().toString ("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset () << ")" << "  " << line << '\n';
}

QString MainWindow::logBackupWhy (log_backup::Result const& result) const
{
  if (log_backup::Outcome::Changing == result.outcome) return tr ("the log is being written by another program");
  QString what;
  switch (result.why)
    {
    case log_backup::Why::LogNotRead: what = tr ("the log could not be read"); break;
    case log_backup::Why::FolderNotWritten: what = tr ("the folder %1 could not be written").arg (log_backup::folder); break;
    default: what = tr ("the backup did not read back as written"); break;
    }
  return result.detail.isEmpty () ? what : what + " (" + result.detail + ")";
}

void MainWindow::removeOldSavedFiles ()
{
  int const removed {save_purge::purge (m_config.save_directory (), QDateTime::currentDateTimeUtc ())};
  if (removed > 0) printf ("Save: removed %d saved files older than %d days from %s\n", removed, save_purge::days,
                           m_config.save_directory ().absolutePath ().toLocal8Bit ().constData ());
  fflush (stdout);
}

/* CE3TSK 2026-10-23 (TODO.md 3.-194, atutune.h, ATU_TUNE_PLAN.md): a right click on Tune - the radio starts its own
   antenna tuner, as WSJT-X 3.0 has it: through Hamlib, flrig included. Not while anything is transmitted - a message or
   the program's Tune carrier. The request goes out on and at once off: an "off" does nothing on a rig
   (HamlibTransceiver::do_tune ()), and Configuration sends only a change - the next right click needs it off - while a
   request left on in the rig state would reach a TCI rig chosen later as its Tune carrier. TCI, OmniRig, DX Lab and HRD
   report no tuner: refused. (3.-195, the review of 3.-194, 1) Transmitting is also the PTT asked (g_iptt), and the rig's
   own PTT: stopTx () clears both flags 200 ms before the PTT drops (ptt0Timer) - a right click then reached a keyed rig.
   Enable Tx is held 6 s after it (on_enableTxButton_clicked ()) */
void MainWindow::atuTune ()
{
  switch (atu_tune::refusal (m_rigOk && m_rigState.online (), m_rigState.tuner (),
                             m_transmitting || m_tune || g_iptt == 1 || m_rigState.ptt ()))
    {
    case atu_tune::Refusal::NoTuner:
      statusBar ()->showMessage (tr ("The rig control in use cannot start the radio's antenna tuner - a rig controlled through Hamlib that has one, or flrig, can"), 10000);
      return;
    case atu_tune::Refusal::Transmitting:
      statusBar ()->showMessage (tr ("The antenna tuner is not started while transmitting or tuning"), 10000);
      return;
    case atu_tune::Refusal::None:
      break;
    }
  m_config.transceiver_tune (true);
  m_config.transceiver_tune (false);
  m_atuTuneClock.start ();
  statusBar ()->showMessage (tr ("The radio was asked to start its antenna tuner"), 10000);
}

/* CE3TSK 2026-10-23 (TODO.md 3.-196, swrguard.h): the SWR label - the reading, yellow above 1.5 and red above 2.0
   (WSJT-X's), the text the program's dark-style table gives each; no reading clears it, but the one that halted stays,
   red, until the next transmission (handle_transceiver_update () arms the halt again at the PTT's rise); the reading
   shown kept for styleChanged (), which paints it again in a switched style */
void MainWindow::swrLabel (unsigned swr)
{
  if (!swr && m_swrTripped) return;
  m_swrShown = swr;
  if (!swr)
    {
      ui->SWRlabel->setText ("");
      ui->SWRlabel->setStyleSheet ("");
      return;
    }
  ui->SWRlabel->setText (pwr_column::swrText (swr));
  auto const shade = swr_guard::shade (swr);
  if (swr_guard::Shade::Plain == shade) ui->SWRlabel->setStyleSheet ("");
  else ui->SWRlabel->setStyleSheet (QString {"QLabel{color: %1; background-color: %2}"}
                                    .arg (Radio::convert_dark ("#000000", m_useDarkStyle),
                                          Radio::convert_dark (swr_guard::Shade::Red == shade ? "#ff0000" : "#ffff00", m_useDarkStyle)));
}

/* CE3TSK 2026-10-26 (TODO.md 3.-211, reservedlabel.h): with Output power the Pwr column keeps the size its widest
   readings need - the power label "Pwr" over up to 999 W, the SWR label up to 99.99 - receiving as transmitting; without
   it, the labels as before. At the start and after Settings (a language change restarts the program) */
void MainWindow::reservePowerColumn ()
{
  bool const on {m_config.do_pwr ()};
  ui->PWRlabel->setReserve (on ? pwr_column::wattsWidest (tr ("Pwr<br>%1 W")) : QStringList {});
  ui->SWRlabel->setReserve (on ? pwr_column::swrWidest () : QStringList {});
}

/* CE3TSK 2026-10-23 (TODO.md 3.-196, swrguard.h): an SWR above 2.5 while the program transmits - Halt Tx as if pressed:
   the transmission or Tune, Enable Tx off, the Wait features held (they would key again into the bad antenna), hopping
   stopped - and a warning, after the update that brought the reading (a box's own event loop must not run inside it),
   one at a time */
void MainWindow::swrHalt (unsigned swr)
{
  m_swrTripped = true;
  QString const value {QString::number (swr / 100., 'f', 2)};
  m_haltTxWritten = true;   // the debug record names the reason, as haltTx () does - not "Halt Tx button clicked"
  writeHaltTxEvent ("SWR " + value + " above 2.5 ");
  ui->stopTxButton->click ();
  if (m_swrBoxOpen) return;
  m_swrBoxOpen = true;
  QTimer::singleShot (0, this, [this, value] {
      JTDXMessageBox::warning_message (this, "", tr ("SWR %1 - above 2.5").arg (value),
                                       tr ("The transmission was stopped, as by Halt Tx. Check the antenna."));
      m_swrBoxOpen = false;
    });
}

void MainWindow::on_actionNone_triggered() { m_saveWav=0; ui->actionNone->setChecked(true); }
void MainWindow::on_actionSave_decoded_triggered() { m_saveWav=1; ui->actionSave_decoded->setChecked(true); }
void MainWindow::on_actionSave_all_triggered() { m_saveWav=2; ui->actionSave_all->setChecked(true); }

void MainWindow::on_actionEnglish_triggered() { ui->actionEnglish->setChecked(true); set_language("en_US"); }
void MainWindow::on_actionEstonian_triggered() { ui->actionEstonian->setChecked(true); set_language("et_EE"); }
void MainWindow::on_actionRussian_triggered() { ui->actionRussian->setChecked(true); set_language("ru_RU"); }
void MainWindow::on_actionCatalan_triggered() { ui->actionCatalan->setChecked(true); set_language("ca_ES"); }
void MainWindow::on_actionCroatian_triggered() { ui->actionCroatian->setChecked(true); set_language("hr_HR"); }
void MainWindow::on_actionDanish_triggered() { ui->actionDanish->setChecked(true); set_language("da_DK"); }
void MainWindow::on_actionDutch_triggered() { ui->actionDutch->setChecked(true); set_language("nl_NL"); }
void MainWindow::on_actionHungarian_triggered() { ui->actionHungarian->setChecked(true); set_language("hu_HU"); }
void MainWindow::on_actionSpanish_triggered() { ui->actionSpanish->setChecked(true); set_language("es_ES"); }
void MainWindow::on_actionSwedish_triggered() { ui->actionSwedish->setChecked(true); set_language("sv_SE"); }
void MainWindow::on_actionFrench_triggered() { ui->actionFrench->setChecked(true); set_language("fr_FR"); }
void MainWindow::on_actionItalian_triggered() { ui->actionItalian->setChecked(true); set_language("it_IT"); }
void MainWindow::on_actionGerman_triggered() { ui->actionGerman->setChecked(true); set_language("de_DE"); }   // CE3TSK
void MainWindow::on_actionLatvian_triggered() { ui->actionLatvian->setChecked(true); set_language("lv_LV"); }
void MainWindow::on_actionPolish_triggered() { ui->actionPolish->setChecked(true); set_language("pl_PL"); }
void MainWindow::on_actionPortuguese_triggered() { ui->actionPortuguese->setChecked(true); set_language("pt_PT"); }
void MainWindow::on_actionPortuguese_BR_triggered() { ui->actionPortuguese_BR->setChecked(true); set_language("pt_BR"); }
void MainWindow::on_actionChinese_simplified_triggered() { ui->actionChinese_simplified->setChecked(true); set_language("zh_CN"); }
void MainWindow::on_actionChinese_traditional_triggered() { ui->actionChinese_traditional->setChecked(true); set_language("zh_HK"); }
void MainWindow::on_actionJapanese_triggered() { ui->actionJapanese->setChecked(true); set_language("ja_JP"); }
void MainWindow::on_actionKorean_triggered() { ui->actionKorean->setChecked(true); set_language("ko_KR"); }   // CE3TSK

/* CE3TSK 2026-11-03 (TODO.md 3.-224): one place for the button's text */
void MainWindow::setAutoSeqLabel ()
{
  switch (autoseq_step::label_number (m_callMode, m_callPrioCQ, m_contest.humanChoosesPartner))
    {
    case 0: ui->AutoSeqButton->setText (tr ("AutoSeq0")); break;
    case 1: ui->AutoSeqButton->setText (tr ("AutoSeq1")); break;
    case 2: ui->AutoSeqButton->setText (tr ("AutoSeq2")); break;
    case 3: ui->AutoSeqButton->setText (tr ("AutoSeq3")); break;
    case 6: ui->AutoSeqButton->setText (tr ("AutoSeq6")); break;
    case 7: ui->AutoSeqButton->setText (tr ("AutoSeq7")); break;
    default: break;
    }
}

void MainWindow::on_actionCallNone_toggled(bool checked)
{
  m_callMode=0;
  if (checked) {
    if (m_callPrioCQ && !m_contest.humanChoosesPartner) {   // CE3TSK 2026-11-03: in a contest its setting stays as it is, applyContestLock ()
      ui->actionCallPriorityAndSearchCQ->setChecked(false);
      m_callPrioCQ=false;
    }
    ui->actionCallPriorityAndSearchCQ->setEnabled(false);
    setAutoSeqLabel ();
  }
}

void MainWindow::on_actionCallFirst_toggled(bool checked)
{
  m_callMode=1;
  if (checked) {
    if (m_callPrioCQ && !m_contest.humanChoosesPartner) {   // CE3TSK 2026-11-03: in a contest its setting stays as it is, applyContestLock ()
      ui->actionCallPriorityAndSearchCQ->setChecked(false);
      m_callPrioCQ=false;
    }
    ui->actionCallPriorityAndSearchCQ->setEnabled(false);
    setAutoSeqLabel ();
  }
}

void MainWindow::on_actionCallMid_toggled(bool checked)
{
  m_callMode=2;
  if (checked) {
    ui->actionCallPriorityAndSearchCQ->setEnabled(!m_contest.humanChoosesPartner);   // CE3TSK 2026-11-03: applyContestLock ()
    setAutoSeqLabel ();
  }  
}

void MainWindow::on_actionCallEnd_toggled(bool checked)
{
  m_callMode=3;
  if (checked) {
    ui->actionCallPriorityAndSearchCQ->setEnabled(!m_contest.humanChoosesPartner);   // CE3TSK 2026-11-03: applyContestLock ()
    setAutoSeqLabel ();
  }
}

 void MainWindow::on_actionCallPriorityAndSearchCQ_toggled(bool checked)
 {
   m_callPrioCQ=checked;
   if (checked) {
     ui->actionAutoFilter->setChecked(false);
     ui->actionAutoFilter->setEnabled(false);
     m_autofilter=false;
     setAutoSeqLabel ();   /* CE3TSK 2026-11-03: readSettings () ticks it after a stored contest was applied */
   } else {
      /* CE3TSK: give AutoFilter back unless a contest is holding it down. */
      if (!m_contest.running) ui->actionAutoFilter->setEnabled(true);
      setAutoSeqLabel ();
   }
 }

void MainWindow::on_actionMaxDistance_toggled(bool checked)
{
  if(checked && m_rprtPriority) { ui->actionReport_message_priority->setChecked(false); m_rprtPriority=false; }
  m_maxDistance=checked;
}

void MainWindow::on_actionAnswerWorkedB4_toggled(bool checked) { m_answerWorkedB4=checked; ui->AnsB4Button->setChecked(checked); }
void MainWindow::on_actionCallWorkedB4_toggled(bool checked) { m_callWorkedB4=checked; }
void MainWindow::on_actionCallHigherNewCall_toggled(bool checked) { m_callHigherNewCall=checked; }

void MainWindow::on_actionSingleShot_toggled(bool checked)
{
  m_singleshot=checked;
  setAutoSeqButtonStyle(m_autoseq);
  ui->singleQSOButton->setChecked(checked);
}

void MainWindow::on_actionAutoFilter_toggled(bool checked)
{
  m_autofilter=checked;
  if(m_autofilter && !ui->actionSwitch_Filter_OFF_at_sending_73->isChecked() && !ui->actionSwitch_Filter_OFF_at_getting_73->isChecked()) {
     ui->actionSwitch_Filter_OFF_at_sending_73->setChecked(true); m_FilterState=1;
  }
}

void MainWindow::on_actionEnable_hound_mode_toggled(bool checked)
{
  if(!houndTxControl (checked, false)) return;   // CE3TSK: refused - Hound is being switched off again
  m_houndMode=checked;
  m_wideGraph->setHoundFilter(m_houndMode);
  ui->HoundButton->setChecked(m_houndMode);
  if(m_houndMode) {
    setHoundButtonStyle ();
    if(m_skipTx1) { m_skipTx1=false; ui->skipTx1->setChecked(false); ui->skipGrid->setChecked(false); on_txb1_clicked(); m_wasSkipTx1=true; }
    ui->skipTx1->setEnabled(false); ui->skipGrid->setEnabled(false);
    if(!m_commonFT8b && m_config.rig_name() != "None") ui->actionUse_TX_frequency_jumps->setEnabled(true); }
  else {
    setHoundButtonStyle ();
    if(!contestHoldsSkipTx1 ()) { ui->skipTx1->setEnabled(true); ui->skipGrid->setEnabled(true); }   /* CE3TSK */
    if(m_wasSkipTx1) { 
      m_skipTx1=true; ui->skipTx1->setChecked(true); ui->skipGrid->setChecked(true);
      if(ui->txrb1->isChecked()) on_txb2_clicked();
      if(ui->genMsg->text() == ui->tx1->text()) ui->genMsg->setText(ui->tx2->text());
      m_wasSkipTx1=false;
	}
    ui->actionUse_TX_frequency_jumps->setEnabled(false);
  }
  setHoundAppearance(m_houndMode); if(!ui->spotLineEdit->text().isEmpty() && ui->spotLineEdit->text().contains("#H")) on_spotLineEdit_textChanged(ui->spotLineEdit->text());
  applySuperFoxMode ();   // CE3TSK
}

void MainWindow::on_actionUse_TX_frequency_jumps_triggered (bool checked) { m_houndTXfreqJumps=checked; }

/* CE3TSK: SuperFox receive (SuperHound), SUPERFOX_PLAN.md. The DXpedition menu entry and a right
   click on the Hound button both end here. */
void MainWindow::on_actionSuperFox_mode_toggled (bool checked)
{
  m_superFox = checked;
  applySuperFoxMode ();
}

void MainWindow::on_actionVerify_Fox_online_toggled (bool checked) { m_foxVerify = checked; }

/* CE3TSK: a line carrying a Fox's one-time code was decoded - SuperFox's "$VERIFY$ <call> <code>"
   or an old-style Fox's free text "<call>.<code>" (SUPERFOX_PLAN.md milestone 2). Asks the
   verifier, in Hound mode and unless the operator switched it off; the verifier itself refuses an
   unsigned code, a hashed call and a repeat. The slot's TIME is the line's own hhmmss. Its DATE is
   the replayed file's when one is open and its name carries one (yymmdd_hhmmss.wav, built from the
   digits - never a format parse, see the QDate DST trap), else the clock's, stepped back a day when
   the decode straddled UTC midnight. Whether the line is SHOWN is the caller's business (ini
   ShowOTP): this was a bool "show it?" once, called inside && chains, where re-ordering a
   condition would have stopped the verification without a word. */
void MainWindow::askFoxCode (QByteArray const& line, QString const& call, QString const& code)
{
  if (m_houndMode && m_foxVerify && m_foxVerifier) {
    QTime const hhmmss {line.mid (0, 2).toInt (), line.mid (2, 2).toInt (), line.mid (4, 2).toInt ()};
    if (hhmmss.isValid ()) {
      QDateTime slotUtc {FoxVerifier::slot_from_time (hhmmss, m_jtdxtime->currentDateTimeUtc2 ())};
      if (m_diskData) {
        QString const base {m_path.mid (m_path.lastIndexOf ('/') + 1)};
        static QRegularExpression const stamped {"^([0-9]{2})([0-9]{2})([0-9]{2})_[0-9]{6}"};
        auto const m = stamped.match (base);
        QDate const d {2000 + m.captured (1).toInt (), m.captured (2).toInt (), m.captured (3).toInt ()};
        if (!m.hasMatch () || !d.isValid ()) {
          /* a replayed recording that does not say WHEN it was made. Asked with today's date, a
             genuine DXpedition's old code comes back INVALID - a red line, a red button and a false
             accusation in ALL.TXT. No date, no question. */
          if (m_config.write_decoded_debug ()) writeToALLTXT ("Fox verification not asked: the replayed file's name carries no date (yymmdd_hhmmss)");
          return;
        }
        slotUtc = QDateTime {d, hhmmss, Qt::UTC};
      }
      auto const asked = m_foxVerifier->verify (call, slotUtc, code, line.mid (15, 5).trimmed ().toInt ());
      // a REPLAYED line's verdict is drawn like any other, but it says nothing about the band now:
      // it must not colour the live Hound button (foxVerification)
      if (FoxVerifier::Asked::Yes == asked && m_diskData) m_foxReplayAsked << FoxVerifier::bare_call (call) + '|' + slotUtc.toString ("yyyyMMddHHmmss");
      if (m_config.write_decoded_debug ()) {
        if (FoxVerifier::Asked::Yes == asked)
          writeToALLTXT ("Fox verification asked: " + FoxVerifier::bare_call (call) + " " + slotUtc.toString ("yyyy-MM-ddTHH:mm:ss") + " " + code);
        else if (FoxVerifier::Asked::QueueFull == asked)   // the others are the ordinary refusals: unsigned, hashed, a repeat
          writeToALLTXT ("Fox verification NOT asked, the queue is full: " + FoxVerifier::bare_call (call) + " " + code);
      }
    }
  }
}

/* CE3TSK: the verifier's answer. Verified and invalid become a line in the decodes' own columns,
   at the time and frequency of the transmission they are about - green or red - in Band Activity,
   and in Rx Frequency too when it is the station being worked; the Hound button turns red for a
   minute on "invalid". A callsign the server does not know, and a failure to ask at all, are said
   once each (per ten minutes) in the status bar: they are not verdicts, and a pile-up is no place for a line every
   thirty seconds saying that nothing is known. */
void MainWindow::foxVerification (QString const& call, QDateTime const& slotUtc, int hz, int outcome, int trouble, QString const& detail, QString const& server)
{
  auto const o = static_cast<FoxVerifier::Outcome> (outcome);
  if (FoxVerifier::Outcome::Verified == o || FoxVerifier::Outcome::Invalid == o) {
    bool const ok = FoxVerifier::Outcome::Verified == o;
    /* WHO vouched. From the first server on the list - the NCDXF's keys, unless the operator put
       another there - the line reads as WSJT-X's and MSHV's does, "CALL verified". From a later
       one, asked because the servers before it do not know the callsign, its host is named: a
       verdict is worth what its server's checks are worth, and the operator should see whose
       it is ("CALL verified (hamdx.org)"). */
    QString who;
    if (m_foxVerifier && !server.isEmpty () && server != m_foxVerifier->base_urls ().value (0)) {
      QString const host {QUrl {server}.host ()};
      who = " (" + (host.isEmpty () ? server : host) + ")";
    }
    QString const line = QString {"%1   0  0.0%2 ~ %3 %4%5"}.arg (slotUtc.toString ("HHmmss")).arg (hz, 5).arg (call, ok ? "verified" : "invalid", who);
    ui->decodedTextBrowser->displayFoxVerification (line, ok ? 1 : 2);
    /* the station being worked? An old-style Fox signs with a SHORTENED call - WSJT-X sends the first
       six characters up to a "/", "4U1IAR.123456" for 4U1IARU and "W1AW.123456" for W1AW/7 - so the
       DX call is compared in that form as well as by base call. */
    QString const dxShort {m_hisCall.left (6).section ('/', 0, 0)};
    if (!m_hisCall.isEmpty () && (Radio::base_callsign (m_hisCall) == Radio::base_callsign (call) || dxShort == call))
      ui->decodedTextBrowser2->displayFoxVerification (line, ok ? 1 : 2);
    // to ALL.TXT under the setting that put the code-carrying line there: the verdict is part of that record
    if (m_config.write_decoded () || m_config.write_decoded_debug ()) writeToALLTXT ("Fox verification: " + line.mid (23) + " (" + detail + ") from " + server);
    /* an answer has come, so whatever kept answers from coming is over: the next failure is news
       again. The same for "not known" once this callsign has a verdict. */
    for (auto it = m_foxTold.begin (); it != m_foxTold.end ();)
      if (it.key ().startsWith ("failed:") || it.key () == "unknown:" + call) it = m_foxTold.erase (it); else ++it;
    /* the button changes colour only for "invalid" (setHoundButtonStyle), so it is restyled only when
       that changes: a signed SuperFox is verified every 30 s, and replacing the stylesheet each
       time would wipe the Narrow controls bookkeeping on the button for nothing (uilimits.h). */
    if (m_foxReplayAsked.remove (call + '|' + slotUtc.toString ("yyyyMMddHHmmss"))) return;   // a replay: the line, not the button
    bool const wasRed = 2 == m_foxVerdict;
    m_foxVerdict = ok ? 1 : 2; int const gen = ++m_foxVerdictGen;
    if (wasRed != (2 == m_foxVerdict)) setHoundButtonStyle ();
    QTimer::singleShot (60000, this, [this, gen] {
        if (gen != m_foxVerdictGen) return;
        bool const red = 2 == m_foxVerdict; m_foxVerdict = 0;
        if (red) setHoundButtonStyle ();
      });
    return;
  }
  QString const note = FoxVerifier::Outcome::Unknown == o
    ? tr ("Fox verification: %1 is not known to the verification server").arg (call)
    : tr ("Fox verification failed: %1").arg (detail);
  if (m_config.write_decoded_debug ()) writeToALLTXT (note + " [" + (FoxVerifier::Outcome::Unknown == o && m_foxVerifier ? m_foxVerifier->base_urls ().join (", ") : server) + "]");
  /* once per KIND of failure, not per wording (the detail can differ from request to request) -
     and once per ten minutes, not once per program run: an operator who saw "no answer in time"
     on Monday must still be told on Thursday, or an unsigned Fox and a dead verifier look alike. */
  QString const kind = FoxVerifier::Outcome::Unknown == o ? "unknown:" + call : "failed:" + QString::number (trouble);
  qint64 const now = m_jtdxtime->currentMSecsSinceEpoch2 ();
  if (m_foxTold.contains (kind) && now - m_foxTold.value (kind) < 10 * 60 * 1000) return;
  m_foxTold.insert (kind, now);
  statusBar ()->showMessage (note, 10000);
}

void MainWindow::syncTxLock () {m_wideGraph->setLockTxFreq (txLockInEffect ());}

bool MainWindow::superFoxHeardRecently (QString const& call, bool dialReadable) const
{
  /* on THIS dial frequency: decode () notices a QSY only when the Fox's next slot is decoded, and
     until then - up to half a minute - a Hound who moved and called at once would be calling a
     Fox decoded somewhere else. The dial is read here, at the start of a transmission, while the
     rig is still receiving. */
  /* dialReadable: NOT while transmitting. This check is evaluated again whenever a transmission
     is restarted (a late decode changed the message), and some CAT backends report the TRANSMIT
     VFO while in split - the Hound would be halted in the middle of its R+report. */
  if (dialReadable && qAbs (static_cast<qint64> (m_freqNominal) - m_superFoxDial) > superFoxDialTolHz) return false;
  auto const it = m_superFoxHeard.constFind (Radio::base_callsign (call));
  return it != m_superFoxHeard.constEnd () && m_jtdxtime->currentMSecsSinceEpoch2 () - it.value () <= superFoxHeardValidMs;
}

// a new Fox is to be found: nobody decoded yet, the search back on the nominal lowest tone
void MainWindow::superFoxSearchReset ()
{
  m_superFoxHeard.clear ();
  m_superFoxFreq = m_superFoxBase;
  m_superFoxSince = 0;
  m_superFoxDial = static_cast<qint64> (m_freqNominal);
  m_superFoxFreqDisk = m_superFoxBase;
  superFoxRxFollow (m_superFoxBase);   // the RX box back on the nominal tone too (a no-op outside S-Hound)
}

/* CE3TSK 2026-09-21: S-Hound mode - the RX box shows where the Fox is (m_rxFoxShown), and nothing else may move
   it (on_RxFreqSpinBox_valueChanged puts it back); outside the mode this only remembers the value */
void MainWindow::superFoxRxFollow (int hz)
{
  m_rxFoxShown = hz;
  if (!m_superFoxApplied) return;
  m_rxFoxForcing = true;
  ui->RxFreqSpinBox->setValue (hz);
  m_rxFoxForcing = false;
}

// an ordinary Hound off the common FT8 frequencies needs a split rig; a SuperFox Hound does not
bool MainWindow::houndSplitMissing () const
{
  return !m_config.split_mode () && !m_commonFT8b && m_config.rig_name () != "None";
}

/* CE3TSK: the ONE place that enforces it - there were four copies of the warning and of the
   derivation below (the dial frequency display, the Hound switch, a band change, the way out of
   S-Hound). hound: Hound mode is (being switched) on. Returns false when it had to refuse: the
   warning has been shown and Hound is being switched off. Otherwise derives whether the TX
   frequency jumps are used - and, with enableToo, whether the operator may change that. */
bool MainWindow::houndTxControl (bool hound, bool enableToo)
{
  if (hound && !m_superFox && houndSplitMissing ()) {
    JTDXMessageBox::warning_message (this, "", tr ("Hound TX frequency control warning"),
                                     tr ("Hound mode TX frequency control requires"
                                         " *Split* rig control (either *Rig* or *Fake It* set"
                                         " in the *Settings | Radio* tab.)"));
    ui->actionEnable_hound_mode->setChecked (false);
    return false;
  }
  m_houndTXfreqJumps = hound && !m_commonFT8b && m_config.split_mode () && m_config.rig_name () != "None";
  ui->actionUse_TX_frequency_jumps->setChecked (m_houndTXfreqJumps);
  if (enableToo) ui->actionUse_TX_frequency_jumps->setEnabled (!m_commonFT8b && m_config.rig_name () != "None");
  return true;
}

/* CE3TSK: everything that follows from SuperFox mode being in effect or not - which is the
   switch AND Hound mode AND FT8 (superFoxActive). Called whenever one of the three changes, and
   after every place that re-derives the Hound TX frequency control, so that a band or settings
   change cannot switch the frequency jumps back on under a SuperFox.

   In effect: the Fox's slot goes to the SuperFox receiver (decode() sets nsftol); the Hound TX
   frequency control is off and greyed, because a SuperFox Hound stays on its calling frequency
   for the whole QSO (SuperFox User Guide); the decode never starts early (setStopHSym); the
   button reads S-Hound; the TX minute button is greyed on the odd period, the only one a Hound
   of a SuperFox has (m_txFirstParked keeps what the operator had). On every transition the list of Foxes decoded is emptied and the
   receiver's search frequency goes back to the Fox's nominal lowest tone (m_superFoxFreq, which
   decode() sends instead of the RX box). The RX box follows the Fox while the mode is in effect - greyed,
   where the receiver last decoded it, the operator's value parked and handed back on the way out
   (m_rxParked, 2026-09-21: the Rx Frequency pane and the odd slot's Filter read it). */
void MainWindow::applySuperFoxMode ()
{
  bool const on = superFoxActive ();
  bool const was = m_superFoxApplied;
  m_superFoxApplied = on;               // first: the Hound switch-off below comes back in here
  waitCallCheck ();   // CE3TSK 2026-10-21 (3.-180, the review 3.-179 7): SuperFox switched on ends Wait and Call
  ui->HoundButton->setText (on ? tr ("S-Hound") : tr ("Hound"));
  if (on != was) {
    // the operator's RX value parked FIRST: the search reset below already puts the box on the Fox
    if (on) { m_rxParked = ui->RxFreqSpinBox->value (); m_rxParkedValid = true; }
    superFoxSearchReset ();
    /* the TX period: the Fox has the even one, so the Hound's is the odd one and not a choice.
       Through the button's own slot, so that it does what a press does (a DX call whose messages
       were made for the other period is cleared) - and BEFORE the marker below, because that
       clearDX puts RX on TX in Hound mode. */
    if (on) {
      m_txFirstParked = m_txFirst; m_txFirstParkedValid = true;
      if (m_txFirst) { m_txPeriodForcing = true; ui->TxMinuteButton->setChecked (false); on_TxMinuteButton_clicked (false); m_txPeriodForcing = false; }
    } else if (m_txFirstParkedValid) {
      m_txFirstParkedValid = false;
      ui->TxMinuteButton->setEnabled (true);   // a mode slot that greys it (WSPR) does so after this
      if (m_txFirst != m_txFirstParked) { ui->TxMinuteButton->setChecked (m_txFirstParked); on_TxMinuteButton_clicked (m_txFirstParked); }
    }
    /* the RX box: the operator's value parked, the box on the Fox and greyed (m_rxParked has the story); handed
       back on the way out */
    parkDecodePreset (on);   // CE3TSK 2026-09-22: the Default preset in S-Hound, the operator's back on the way out
    if (on) {
      superFoxRxFollow (m_superFoxBase);
      ui->RxFreqSpinBox->setEnabled (false);
    } else if (m_rxParkedValid) {
      m_rxParkedValid = false;
      /* enabled as the transmit path would have it (review: leaving the mode during a transmission, lock on and no
         TX QSY, enabled the box until the next transmission started) */
      ui->RxFreqSpinBox->setEnabled (!(m_transmitting && ui->pbTxLock->isChecked ()
                                       && !(m_config.tx_QSY_allowed () || !m_config.split_mode ())));
      /* review 2026-09-22: with Tx=Rx locked the operator's RX value is NOT handed back - the lock would drag TX to
         it (on_RxFreqSpinBox_valueChanged), and TX is where the operator called the Fox from; on_pbT2R_clicked below
         puts RX on TX instead, as the lock promises */
      if (!txLockInEffect ()) ui->RxFreqSpinBox->setValue (m_rxParked);
    }
    setStopHSym ();
    if (m_config.write_decoded_debug ()) writeToALLTXT (on ? "SuperFox mode on: the Fox's slot is decoded by the SuperFox receiver" : "SuperFox mode off");
  }
  syncTxLock ();   // every time: the lock's effect follows the mode
  /* the lock is back in effect on the way out, so what it promises must hold again. RX follows TX,
     not the other way round as on a press of the lock: RX was parked on the Fox for the eye only,
     TX is where the operator chose to be. */
  if (!on && was && txLockInEffect ()) on_pbT2R_clicked ();
  if (on) {
    ui->TxMinuteButton->setEnabled (false);   // every time, not only on the way in: commonActions () enables it in each mode slot
    ui->RxFreqSpinBox->setEnabled (false);    // likewise: the RX box follows the Fox (m_rxParked)
    m_houndTXfreqJumps = false;
    ui->actionUse_TX_frequency_jumps->setChecked (false);
    ui->actionUse_TX_frequency_jumps->setEnabled (false);
  } else if (m_houndMode && was) {
    /* back to an ordinary Hound. SuperFox mode let Hound be switched on without a split rig; an
       ordinary Hound off the common FT8 frequencies may not be, so what on_actionEnable_hound_mode_
       toggled refuses at the door is refused here as well: same warning, Hound off. */
    if (!houndTxControl (true, true)) return;
  }
}
void MainWindow::on_actionMTAuto_triggered() { m_ft8threads=0; }
void MainWindow::on_actionMT1_triggered() { m_ft8threads=1; }
void MainWindow::on_actionMT2_triggered() { m_ft8threads=2; }
void MainWindow::on_actionMT3_triggered() { m_ft8threads=3; }
void MainWindow::on_actionMT4_triggered() { m_ft8threads=4; }
void MainWindow::on_actionMT5_triggered() { m_ft8threads=5; }
void MainWindow::on_actionMT6_triggered() { m_ft8threads=6; }
void MainWindow::on_actionMT7_triggered() { m_ft8threads=7; }
void MainWindow::on_actionMT8_triggered() { m_ft8threads=8; }
void MainWindow::on_actionMT9_triggered() { m_ft8threads=9; }
void MainWindow::on_actionMT10_triggered() { m_ft8threads=10; }
void MainWindow::on_actionMT11_triggered() { m_ft8threads=11; }
void MainWindow::on_actionMT12_triggered() { m_ft8threads=12; }
void MainWindow::on_actionMT13_triggered() { m_ft8threads=13; }
void MainWindow::on_actionMT14_triggered() { m_ft8threads=14; }
void MainWindow::on_actionMT15_triggered() { m_ft8threads=15; }
void MainWindow::on_actionMT16_triggered() { m_ft8threads=16; }
void MainWindow::on_actionMT17_triggered() { m_ft8threads=17; }
void MainWindow::on_actionMT18_triggered() { m_ft8threads=18; }
void MainWindow::on_actionMT19_triggered() { m_ft8threads=19; }
void MainWindow::on_actionMT20_triggered() { m_ft8threads=20; }
void MainWindow::on_actionMT21_triggered() { m_ft8threads=21; }
void MainWindow::on_actionMT22_triggered() { m_ft8threads=22; }
void MainWindow::on_actionMT23_triggered() { m_ft8threads=23; }
void MainWindow::on_actionMT24_triggered() { m_ft8threads=24; }
void MainWindow::on_actionAcceptUDPCQ_triggered() { m_acceptUDP=1; }
void MainWindow::on_actionAcceptUDPCQ73_triggered() { m_acceptUDP=2; }
void MainWindow::on_actionAcceptUDPAny_triggered() { m_acceptUDP=3; }
void MainWindow::on_actionDisableTx73_toggled(bool checked) { m_disable_TX_on_73 = checked; }
/* CE3TSK: at the end of a QSO answer a station that called us while we were busy, CQ only if nobody is waiting */
/* CE3TSK: the special operating activity is chosen on the Special operating tab of the
   settings dialog. Cache it and hand it to the parts that hold no Configuration pointer.
   Call after construction and after the settings dialog is accepted. The DisplayText
   widgets pick it up themselves in setConfiguration(). */
/* CE3TSK: the main window controls a contest takes over - Hound off, AutoTx on, single
   shot off, and the mode restricted to FT8 and FT4. AutoSeq, the call mode and priority
   CQ are deliberately left alone; the operator keeps whatever AutoSeq setting they run.

   Hound and single shot are switched off on the way in and left off: neither is parked
   and neither is handed back. Hound is a DXpedition mode and single shot stops the
   sequencer after one QSO; turning either back on silently after a contest is not a
   favour to the operator. Both are two widgets - a menu item and a button - kept in sync
   by their slots, so both have to be locked or the button stays live.

   Everything is driven through the slots rather than by poking the widgets, because the
   button colours and labels are derived state those slots maintain.

   Hound is the exception that proves the rule. It is an FT8 only feature, so every mode
   slot already drives its enabled flag through enableHoundAccess(), and a mode change
   does not run this function - selecting FT8 during a contest therefore re-enabled a
   control the contest had locked. Rather than lock it again from here, the contest rule
   was folded into enableHoundAccess(), which now owns that flag outright. */
/* CE3TSK: set the controls to what a contest requires. Deliberately separate from the
   greying: applyContestLock() runs on every refreshSpecialOp(), including the one that
   precedes the parking, so forcing from there would capture the forced values as the
   operator's own and make the restore a no-op - the same harvest-before-force trap that
   clear_DX_ fell into in the settings dialog. This is called only after parking. */
/* CE3TSK 2026-09-26, review: the park itself, shared by entering a contest (refreshSpecialOp) and
   by a start-up that finds a contest selected with nothing parked (readSettings). The operator's
   own values of the controls the contest forces, and the mode - parked only when it is not one the
   contest allows; the empty string then means "nothing to restore", and leaving the contest keeps
   whichever of FT8 or FT4 is current. */
void MainWindow::parkContestState (QString const& mode)
{
  m_uiParked.autoTx = ui->AutoTxButton->isChecked ();
  m_uiParked.skipTx1 = m_q65PileupParked.valid ? m_q65PileupParked.skipTx1 : m_skipTx1;   // (2026-12-14) not the value Q65 Pileup holds
  m_uiParked.rrr = m_rrr;
  m_uiParked.maxDistance = m_maxDistance;
  m_uiParked.rprtPriority = m_rprtPriority;
  m_uiParked.hideFTContest = ui->actionHide_FT_contest_messages->isChecked ();
  m_uiParked.answerWorkedB4 = ui->actionAnswerWorkedB4->isChecked ();
  m_uiParked.mode = contest_parked_mode (mode, m_contest.ft8Only, m_contest.ft4Only);   // contestmode.h
  m_uiParkedValid = true;
}

void MainWindow::forceContestControls ()
{
  if (ui->actionEnable_hound_mode->isChecked ()) ui->actionEnable_hound_mode->setChecked (false);
  if (!ui->AutoTxButton->isChecked ()) { ui->AutoTxButton->setChecked (true); on_AutoTxButton_clicked (true); }
  if (ui->actionSingleShot->isChecked ()) ui->actionSingleShot->setChecked (false);
  /* through the slot: it syncs skipGrid, sets m_skipTx1 and moves the Tx selection off
     Tx1. Forced unconditionally - testing ui->skipTx1->isEnabled() here looked like a
     guard against the protocol cases that forbid skipping Tx1, but applyContestLock()
     has already greyed the widget by this point, so it only ever read false and the
     force never ran. The real protocol case, two compound callsigns, still wins:
     on_dxCallEntry_textChanged() unchecks and disables it when one is entered, and that
     branch is deliberately not contest guarded. A non standard callsign cannot enter
     the contest at all. */
  if (m_contest.forcesSkipTx1 && !ui->skipTx1->isChecked ())
    { ui->skipTx1->setChecked (true); on_skipTx1_clicked (true); }
  /* CE3TSK 2026-11-07 (TODO.md 3.-231): the FT Challenge the other way: its FAQ, "you should always call other stations with your Grid
     Square message", and Tx1 carries the grid. The same slot moves the Tx selection back to Tx1. */
  if (m_contest.forbidsSkipTx1 && ui->skipTx1->isChecked ())
    { ui->skipTx1->setChecked (false); on_skipTx1_clicked (false); }
  /* RRR off: the contest wants RR73, which ends the QSO a cycle earlier. setChecked()
     is enough - these are stateChanged slots, not clicked, so they fire either way and
     keep rrr1CheckBox and m_rrr in step. */
  if (m_rrr) ui->rrrCheckBox->setChecked (false);
  /* CE3TSK: Max distance instead of best SNR OFF, and report priority off with it: the points
     tiers already rank callers by distance bracket, so among callers of equal value the only
     thing left to optimise is that the QSO completes - the strongest one. Both through
     setChecked(): the toggled slots own m_maxDistance / m_rprtPriority. */
  if (ui->actionMaxDistance->isChecked ()) ui->actionMaxDistance->setChecked (false);
  if (ui->actionReport_message_priority->isChecked ()) ui->actionReport_message_priority->setChecked (false);
  /* CE3TSK 2026-11-04, the operator: "needs to be disabled and parked during contest mode". It hides CQ TEST, which is how
     ARRL Digi is called and how some call in WW Digi: decode () reads the tick, so off is all it takes. */
  if (ui->actionHide_FT_contest_messages->isChecked ()) ui->actionHide_FT_contest_messages->setChecked (false);
  /* CE3TSK 2026-11-04, the operator: "enable AnsB4 during contest and park its value". A station already worked ranks below every new
     call; with this on he is still answered when no new call is calling, so one who missed our RR73 gets it again. Through setChecked ():
     the toggled slot owns m_answerWorkedB4 and the button. */
  if (!ui->actionAnswerWorkedB4->isChecked ()) ui->actionAnswerWorkedB4->setChecked (true);
  /* AutoFilter off and left off, not parked: it clamps decoding to +-60Hz of the RX
     frequency, which hides the stations calling us elsewhere in the passband - the ones
     a contest most wants. Through the slot, which owns m_autofilter and drops any
     filter already applied. */
  if (ui->actionAutoFilter->isChecked ()) ui->actionAutoFilter->setChecked (false);
}

void MainWindow::applyContestLock (bool locked)
{
  /* Hound through enableHoundAccess(), which owns both widgets and already folds in the
     contest rule, so this cannot re-enable it in a mode where it does not belong. */
  enableHoundAccess (m_mode == "FT8");
  ui->AutoTxButton->setEnabled (!locked);
  /* CE3TSK: AutoSeq and the call mode are deliberately NOT touched - the operator keeps
     whatever AutoSeq setting they run with, including its colour. */
  /* CE3TSK 2026-11-03 (TODO.md 3.-222): the search through CQ messages is another matter: rule XI.12 wants a human operator to
     initiate calling each QSO partner, and this option has the program choose one. While a contest runs it is ignored
     (autoseq_step::pick_flags ()); the setting is kept, greyed, and works again afterwards. The button says what runs. */
  {
    bool const searchMode {2 == m_callMode || 3 == m_callMode};
    bool const humanChooses {locked && m_contest.humanChoosesPartner};
    /* leaving a contest in call mode 0 or 1, the setting kept through it: the option has no place there, as ever */
    if (!humanChooses && !searchMode && m_callPrioCQ)
      {
        ui->actionCallPriorityAndSearchCQ->setChecked (false);
        m_callPrioCQ = false;
      }
    ui->actionCallPriorityAndSearchCQ->setEnabled (!humanChooses && searchMode);
    if (searchMode && m_callPrioCQ) setAutoSeqLabel ();
  }
  ui->actionHide_FT_contest_messages->setEnabled (!locked);   /* CE3TSK 2026-11-04: see forceContestControls () */
  ui->actionAnswerWorkedB4->setEnabled (!locked);             /* the same */
  ui->AnsB4Button->setEnabled (!locked);
  /* single shot is two widgets kept in sync by on_singleQSOButton_clicked() and
     on_actionSingleShot_toggled(); locking only the menu item leaves the button live. */
  ui->actionSingleShot->setEnabled (!locked);
  ui->singleQSOButton->setEnabled (!locked);

  /* skipTx1 and skipGrid are one setting in two widgets. Unlocking hands them to
     toggle_skipTx1(), which re-tests what legitimately forbids them - a non standard
     callsign, hound mode - rather than enabling them blindly.
     CE3TSK 2026-11-07: greyed in a contest that holds them either way, on (forced) or off (forbidden, the FT Challenge) */
  /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h): and Q65 Pileup, no contest, holds Skip Tx1 on and greys the Tx1 row as WW Digi (q65PileupApply ()) */
  bool const holds {locked || q65Pileup ()};
  bool const skipTx1Forced {holds && m_contest.forcesSkipTx1};
  if (holds && contestHoldsSkipTx1 ()) { ui->skipTx1->setEnabled (false); ui->skipGrid->setEnabled (false); }
  else toggle_skipTx1 ();

  /* CE3TSK: in WW Digi the grid is the exchange, so Tx1 (HISCALL MYCALL GRID) says exactly
     what Tx2 says and skip Tx1 is forced by forceContestControls() - the whole Tx1 row
     (button, text box, radio) is greyed so it cannot be picked by hand either. The radio
     is also owned by enableTab1TXRB() (AutoSeq greys all six), which folds this rule in. */
  ui->txb1->setEnabled (!skipTx1Forced);
  ui->tx1->setEnabled (!skipTx1Forced);
  ui->txrb1->setEnabled (!skipTx1Forced && !m_autoseq);

  /* RRR is two widgets as well, and FT4 has no RRR at all - commonActions() parks and
     disables it there through m_savedRRR. Unlocking must not override that.
     CE3TSK 2026-09-26, review: nor in FT2, which commonActions() treats as FT4 here. */
  bool const rrr_mode {!ft4_family (m_mode)};
  ui->rrrCheckBox->setEnabled (!locked && rrr_mode);
  ui->rrr1CheckBox->setEnabled (!locked && rrr_mode);

  /* CE3TSK: Max distance and report priority are both forced off and greyed - either one
     would change the SNR tie-break the contest wants. */
  ui->actionMaxDistance->setEnabled (!locked);
  ui->actionReport_message_priority->setEnabled (!locked);

  /* AutoFilter: greyed while a contest runs. Priority CQ holds it down as well, so on
     unlock only give it back if that is not also asking for it. */
  ui->actionAutoFilter->setEnabled (!locked && !m_callPrioCQ);

  /* CE3TSK: the Contest lamp above the Tune button - greyed in normal operation, green with
     black text while a contest is selected. autoFillBackground is needed for a QLabel to
     paint a stylesheet background at all. */
  ui->labelContest->setAutoFillBackground (true);
  ui->labelContest->setEnabled (locked);
  if (locked)
    /* the pale green the status bar uses for its highlight lamps */
    ui->labelContest->setStyleSheet (QString ("QLabel{color: %1; background: %2; border: 1px solid %3; border-radius: 3px; padding: 1px 4px}")
                                     .arg (Radio::convert_dark ("#000000", m_useDarkStyle),
                                           Radio::convert_dark ("#99ff99", m_useDarkStyle),
                                           Radio::convert_dark ("#005400", m_useDarkStyle)));
  else
    /* at rest: the same grey box the preset lamp below it uses for its uncoloured cases */
    ui->labelContest->setStyleSheet ("QLabel{border: 1px solid #808080; border-radius: 3px; padding: 1px 4px}");
  /* CE3TSK 2026-11-06, the operator: "add the name of the contest also to the tooltip of the contest lamp when it is lit" -
     the name on top of the .ui's own line, which is this literal in this context, so its translation */
  QString const lampTip {tr ("Lit while a contest is selected on the Contest tab of the settings")};
  QString const contestName {m_config.special_op_name ()};
  ui->labelContest->setToolTip (locked && !contestName.isEmpty () ? contestName + '\n' + lampTip : lampTip);

  /* FT8 and FT4 stay selectable; every other member of the mode group is greyed.
     CE3TSK 2026-09-26, review: asked of contestmode.h for every mode of the table - the modes
     used to be listed here by hand, and FT2, which came later, was missed: entering a contest
     parks FT2 and forces FT8 like the rest, so leaving it live let one click (menu, or the Mode
     buttons row) put the station in FT2 mid-contest, with nothing parked to undo it. */
  modeEntriesEnable (locked);   // (2026-11-19, TODO.md 3.-277) and MSK144 only where it is switched on
}

/* CE3TSK: (re)open the contest's own log, or drop it when no contest is running. The
   filename carries the contest and its period, so enabling and disabling contest mode during
   a contest reopens the same file rather than moving any boundary. Country data is borrowed
   from m_logBook so cty.dat is not parsed twice. */
/* CE3TSK: bind the band selector and its validator to whichever frequency list is
   current. Configuration::frequencies() returns the contest list while a contest is
   selected; these are the only two consumers that capture the pointer rather than
   asking each time, so they are the only two that have to be redone on a change. */
void MainWindow::bindBandCombo ()
{
  /* CE3TSK: refreshSpecialOp() calls this on every settings accept, but setModel() resets
     the combo to its first row - so do nothing while the bound list is already the active
     one, and preserve the shown band across a genuine rebind. */
  if (m_bandValidator && ui->bandComboBox->model () == m_config.frequencies ()) return;
  QString const shown = ui->bandComboBox->currentText ();

  // Hook up working frequencies.
  ui->bandComboBox->setModel (m_config.frequencies ());
  ui->bandComboBox->setModelColumn (FrequencyList_v2::frequency_mhz_column);

  // combo box drop down width defaults to the line edit + decorator width,
  // here we change that to the column width size hint of the model column
  ui->bandComboBox->view ()->setMinimumWidth (ui->bandComboBox->view ()->sizeHintForColumn (FrequencyList_v2::frequency_mhz_column));

  /* the previous one is parented to this window, so without deleting it every contest
     toggle would leave another validator alive and still connected */
  if (m_bandValidator) { ui->bandComboBox->setValidator (nullptr); delete m_bandValidator; }

  // Enable live band combo box entry validation and action.
  /* the concrete type is needed for connect(); m_bandValidator keeps the base pointer purely
     so the previous one can be deleted, which avoids pulling the header into mainwindow.h */
  auto band_validator = new LiveFrequencyValidator {ui->bandComboBox
                                                    , m_config.bands ()
                                                    , m_config.frequencies ()
                                                    , &m_freqNominal
                                                    , this};
  ui->bandComboBox->setValidator (band_validator);
  m_bandValidator = band_validator;

  // Hook up signals.
  connect (band_validator, &LiveFrequencyValidator::valid, this, &MainWindow::band_changed);

  /* the list swapped in still carries whatever region and mode filter it last had -
     for a fresh contest list that is no filter at all, which would offer rows for every
     region. Re-apply the current filter the way switch_mode() does. */
  m_config.frequencies ()->filter (m_config.region (), Modes::value (m_mode));

  /* put the previous band text back; if it is not in the new list the validator will deal
     with it exactly as it deals with any typed frequency */
  if (!shown.isEmpty ()) ui->bandComboBox->setCurrentText (shown);
  scheduleBandButtons ();   // CE3TSK: the band buttons follow the list just bound
}

void MainWindow::refreshContestLog (bool reload)
{
  /* (2026-11-13, TODO.md 3.-253) the contest log is a session's file (contestsession.h): chosen when a contest is switched on,
     back on or changed - asking whether to continue a log of that profile begun this week -, then kept, in the settings too,
     so the clock and a QSO's date never choose it again (a month's end inside a contest moved the open log away from the
     file the QSOs went to, 3.-252's review). The program's first call is its start: the stored session, asked about only
     when it is older than a week and holds QSOs. Settings accepted with the same contest: the same session. */
  QString const slug {contest_log_slug (m_config.special_op_id ())};
  bool const same {slug == m_contestLogSlug && !m_contestLogFile.isEmpty ()};
  if (!same)
    {
      /* (3.-253's review 1) another contest, or none: a question about the session of the one before is void - closed if it is
         open, its answer dropped (a choice is made, and asked about, from inside another window's event loop too) */
      ++m_contestSessionAsked;
      if (m_contestSessionBox) m_contestSessionBox->done (QDialog::Rejected);
    }
  QString const want {slug.isEmpty () ? QString {} : same ? m_contestLogFile : chooseContestSession (slug, !m_contestSessionChosen)};
  m_contestLogSlug = slug;
  m_contestSessionChosen = true;
  openContestLog (want, reload);
}

/* the session's file open as the contest log: Log QSO writes to it, the Cabrillo export lists it first */
void MainWindow::openContestLog (QString const& want, bool reload)
{
  m_logDlg->setContestLogFile (want);
  if (m_exportCabrillo) m_exportCabrillo->setRunningLog (want);   // (3.-253's review 5) an open export lists it again, first
  /* reload is not optional and not defaulted. It must be true after m_logBook.init(), where
     the shared country data has only just been read: ADIF::load() resolves each QSO's country
     as it parses, so a contest log parsed earlier - at startup m_logBook has not been
     initialised at all - holds empty country hashes until it is parsed again. Everywhere else
     it is false, so pressing OK in the settings dialog does not re-read the file for nothing;
     refreshSpecialOp() runs on every accept. */
  bool const changed = (want != m_contestLogFile);
  m_contestLogFile = want;
  if (!want.isEmpty () && (reload || changed))
    {
      m_contestLog.validQsosOnly (m_contest.validQsosOnly);   // CE3TSK 2026-12-29 (TODO.md 3.-445): which QSOs mark a multiplier as worked
      m_contestLog.init (m_config.callNotif () ? m_config.my_callsign () : "",
                         m_config.gridNotif () ? m_config.my_grid () : "",
                         m_config.timeFrom (), want, m_logBook.countryData ());
      if (m_config.write_decoded_debug ()) writeToALLTXT ("Contest log: " + want);
    }
  /* always, even when nothing was re-read: the station grid may have changed, and every
     QSO's points are measured from it */
  updateContestScore ();
}

/* (TODO.md 3.-253) the session of the profile slug: contest_session::decide () on the settings' session and the profile's logs in the
   data directory, today by the program's clock. The offered session is opened and written to the settings at once; the question,
   when there is one, comes once the change is complete (review 1) - at the program's start once the window is up, at a contest
   switched on or changed once refreshSpecialOp () has applied all of it: asked from inside it, the timers ran against a contest
   half applied (a QSO logged meanwhile went to the old contest's file). A later choice makes it void (refreshContestLog ()). */
QString MainWindow::chooseContestSession (QString const& slug, bool atStart)
{
  QString const key {"Common/JTDX_contest/ContestLogs/" + slug};
  auto const store = [this, key] (QString const& name) {
    m_settings->setValue (key, name);
    if (m_config.write_decoded_debug ()) writeToALLTXT ("Contest log session: " + name);
  };
  QMap<QString, int> files;
  QStringList unread;   // (review 4) a log that cannot be read is said, and offered as one with QSOs - never passed over unseen
  for (auto const& name : m_dataDir.entryList (QStringList {contest_session::prefix (slug) + '*' + contest_session::suffix ()}, QDir::Files))
    {
      QFile f {m_dataDir.absoluteFilePath (name)};
      if (f.open (QIODevice::ReadOnly)) files[name] = contest_session::qso_count (f.readAll ());
      else
        {
          files[name] = contest_session::unreadable;
          unread << ExportCabrillo::tr ("Cannot read \"%1\": %2").arg (f.fileName (), f.errorString ());   // the export's words for the same
        }
    }
  auto const d = contest_session::decide (slug, m_jtdxtime->currentDateTimeUtc2 ().date (), m_settings->value (key).toString (), files, atStart);
  if (d.choice == contest_session::Choice::Ask || !unread.isEmpty ())
    {
      int const asked {m_contestSessionAsked}, qsos {files.value (d.name)};
      QTimer::singleShot (0, this, [this, store, slug, d, qsos, unread, asked] {
          if (asked != m_contestSessionAsked) return;   // chosen again since
          if (!unread.isEmpty ()) JTDXMessageBox::warning_message (this, tr ("Contest log"), unread.join ('\n'));
          if (d.choice != contest_session::Choice::Ask || asked != m_contestSessionAsked) return;
          QString const chosen {askContestSession (slug, d.name, d.fresh, qsos, d.newFirst)};
          if (asked != m_contestSessionAsked || chosen == d.name) return;   // the answer to a question made void while it was open: dropped
          store (chosen);
          openContestLog (chosen, true);
        });
    }
  store (d.name);
  return d.name;
}

/* (3.-253) continue the offered session, or begin the fresh one: Continue is the default - a misclick in the middle of a contest must not
   open an empty log -, but for a session begun a week or more ago (newFirst, review 3) a new log is: that question is there to catch
   contest mode left on since. Escape keeps the log either way: dismissing the question changes nothing. */
QString MainWindow::askContestSession (QString const& slug, QString const& offered, QString const& fresh, int qsos, bool newFirst)
{
  QDate begun; int n {0};
  contest_session::parse (offered, slug, &begun, &n);
  QMessageBox box {QMessageBox::Question, tr ("Contest log"),
                   tr ("Log begun %1: %2\nQSOs in it: %3\n\nContinue this log, or start a new one?")
                   .arg (begun.toString ("yyyy-MM-dd")).arg (offered)
                   .arg (qsos == contest_session::unreadable ? QString {"?"} : QString::number (qsos)), QMessageBox::NoButton, this};
  auto * const keep = box.addButton (tr ("Continue this log"), QMessageBox::AcceptRole);
  auto * const another = box.addButton (tr ("Start a new log"), QMessageBox::RejectRole);
  box.setDefaultButton (newFirst ? another : keep);
  box.setEscapeButton (keep);
  m_contestSessionBox = &box;   // closed when the choice is made void while it is open (review 1)
  box.exec ();
  return box.clickedButton () == another ? fresh : offered;
}

/* CE3TSK: multipliers x points = score, as WW Digi computes it - the sum of QSO points
   across all bands multiplied by the sum of 2 character grid fields across all bands
   (contestscore.h), over the QSOs that count: a station once per band. */
void MainWindow::updateContestScore ()
{
  contest_score_label->setVisible (m_contest.running);
  if (!m_mode.startsWith ("WSPR")) countQSOs ();   /* CE3TSK: the counter follows the same log as the score */
  if (!m_contest.running) { contest_score_label->setText (""); return; }
  /* CE3TSK: the same pale green the status bar already uses to highlight a label, through
     convert_dark so it follows the dark theme. Re-applied here rather than set once at
     construction so a theme change is picked up. */
  contest_score_label->setStyleSheet (QString ("QLabel{background: %1}")
                                      .arg (Radio::convert_dark ("#99ff99", m_useDarkStyle)));
  auto const score = contest_log_score (m_contest, m_config.special_op_id (), m_contestLog.contestQsos (), *m_contestLog.countryData (), m_config.my_callsign (), m_config.my_grid ());
  contest_score_label->setText (contest_score::text (score));
  /* (TODO.md 3.-232) with the text: ARRL Digi has no multipliers */
  contest_score_label->setToolTip (score.multiplied ? tr ("Contest multipliers x QSO points = score") : tr ("Sum of the QSO points = score"));
}

void MainWindow::refreshSpecialOp (bool initial)
{
  auto const was = m_contestActivity;
  m_contestActivity = m_config.special_op_id ();
  m_contest = contest_rules::in_force (m_config.contest (), q65Pileup ());   // CE3TSK 2026-12-14: Pileup's rules while it is in force
  m_qsoHistory.contest (m_contest);
  m_qsoHistory2.contest (m_contest);
  /* (2026-12-14) and the two decode windows: setConfiguration () gave them the settings' rules, and they classify a line by
     them - Pileup's grid exchange takes "MYCALL HIS R GRID" for his roger, the settings' without it for a fresh call */
  ui->decodedTextBrowser->setContest (m_contest);
  ui->decodedTextBrowser2->setContest (m_contest);
  refreshContestLog (false);   /* CE3TSK: follow the activity */
  /* CE3TSK: rebuilt whenever this runs rather than only on a transition - cheap. It names no contest since 2026-09-09: JTAlert
     reads it (test_title). */
  setWindowTitle (program_title ());
  /* CE3TSK: the greying runs on every call, not only on a transition, because a restart
     already in contest mode never sees one - the constructor's call is guarded by initial.
     It only enables and disables; the values themselves are not touched here, and must not
     be: this runs before the parking below, so forcing from here would capture the forced
     values as the operator's own. On the restart path nothing needs forcing anyway, the
     values were forced before the restart and persisted that way. */
  applyContestLock (m_contest.running);
  /* CE3TSK: the band selector and its validator capture the frequency list pointer, and
     Configuration::frequencies() now hands out a different list once a contest is selected.
     Rebind on every call for the same reason the greying is done here: a restart already in
     contest mode never sees a transition. */
  bindBandCombo ();

  /* CE3TSK: act only on a real change of activity. This runs on every settings accept, and
     halting TX because an unrelated setting was edited would be worse than useless.
     initial guards the call from the constructor, where the activity starts NONE and a stored
     contest setting would look like a transition: clearDX() also forces RxFreq to TxFreq,
     which would override the RX frequency just restored from settings. */
  if (initial || was == m_contestActivity) return;

  /* The message set changes shape between a signal report and a grid exchange, so nothing
     already generated is safe to send, and a QSO in progress cannot continue across the
     change. clearDX() drops the DX call, clears Tx1..Tx5 and rebuilds Tx6 in the new
     format; blanking the fields by hand would leave the sequencer free to resume the QSO
     with messages of the other kind. */
  if(m_config.write_decoded_debug()) writeToALLTXT("Special operating activity changed, TX halted and messages cleared");
  onQsoAbandoned ();   /* CE3TSK: the QSO the sequencer hooks refer to is being abandoned */
  m_contestIgnore.clear (); /* CE3TSK: the contest's report-message skip list goes with it */
  /* CE3TSK: the directional CQ the contest calls with - "WW" for WW Digi, empty on the way
     back out. Set before clearDX() so the Tx6 it rebuilds already carries the new direction.
     Deliberately just the line edit: the textChanged slot syncs the second copy and m_cqdir,
     and nothing forces or greys it afterwards, so it can still be typed over. */
  ui->directionLineEdit->setText (m_config.special_op_cq_direction ());

  /* CE3TSK: park the main window controls on the way in and hand them back on the way out.
     Parked only on a real off to on transition - m_uiParkedValid guards a second enable from
     capturing the forced values and turning the restore into a no-op, exactly as
     specialOpSaved_ does for the settings dialog. */
  if (m_contest.running)
    {
      if (!m_uiParkedValid) parkContestState (m_mode);
      else m_uiParked.mode = contest_parked_on_switch (m_uiParked.mode, m_mode, m_contest.ft8Only, m_contest.ft4Only);
      /* (2026-11-04) the second: from WW Digi in FT4 directly to a contest in FT8 alone, with nothing parked the first time.
         (2026-12-15, TODO.md 3.-392) FT4 for a contest in FT4 alone, the FT4 Field Day - from the 160m FT8 directly too, and back */
      if (!m_uiParked.mode.isEmpty () || !contest_allows_mode (m_mode, m_contest.ft8Only, m_contest.ft4Only)) runModeSlot (contest_entry_mode (m_contest.ft4Only));
      forceContestControls ();      /* only now, with the operator's own values safely parked */
      applyContestLock (true);
    }
  else if (m_uiParkedValid)
    {
      applyContestLock (false);     // settable again before we set them
      /* CE3TSK: the mode goes back FIRST, before any of the buttons. setAutoSeqButtonStyle()
         reads m_mode - AutoSeq off is grey in a non FT mode but light red in an FT one - and
         on_actionJT65_triggered() and its siblings do not refresh that style. Restoring the
         mode afterwards would leave the button coloured for the mode we were leaving. */
      /* contestmode.h: the parked mode, or - nothing parked - the one the contest ended in, which
         is then left as it is. A parked name is one of modeTable ()'s (readSettings normalises an
         old one); anything else would be FT8. */
      QString const back {contest_mode_on_leaving (m_uiParked.mode, m_mode)};
      if (back != m_mode && !runModeSlot (back)) on_actionFT8_triggered ();
      if (ui->AutoTxButton->isChecked () != m_uiParked.autoTx)
        { ui->AutoTxButton->setChecked (m_uiParked.autoTx); on_AutoTxButton_clicked (m_uiParked.autoTx); }
      /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h; found by tools/ui-check/q65qso.sh case 26): the mode put back may be Q65 with Pileup in force,
         which holds Skip Tx1 on - and came into force with the contest's forced value in the box, which it took for the operator's.
         Then the operator's own goes to Pileup's park, given back when Pileup goes out of force (q65PileupApply ()); not into the box */
      if (q65Pileup ()) { m_q65PileupParked.valid = true; m_q65PileupParked.skipTx1 = m_uiParked.skipTx1; }
      else if (m_skipTx1 != m_uiParked.skipTx1)
        { ui->skipTx1->setChecked (m_uiParked.skipTx1); on_skipTx1_clicked (m_uiParked.skipTx1); }
      /* CE3TSK: the two are mutually exclusive and never both parked true; report priority
         first (it clears max distance if it goes on), then max distance to its parked value. */
      if (m_rprtPriority != m_uiParked.rprtPriority) ui->actionReport_message_priority->setChecked (m_uiParked.rprtPriority);
      if (m_maxDistance != m_uiParked.maxDistance) ui->actionMaxDistance->setChecked (m_uiParked.maxDistance);
      if (ui->actionHide_FT_contest_messages->isChecked () != m_uiParked.hideFTContest) ui->actionHide_FT_contest_messages->setChecked (m_uiParked.hideFTContest);
      if (ui->actionAnswerWorkedB4->isChecked () != m_uiParked.answerWorkedB4) ui->actionAnswerWorkedB4->setChecked (m_uiParked.answerWorkedB4);
      /* RRR: in FT4 the widget is legitimately unavailable, so hand the value to the stock
         m_savedRRR instead and let commonActions() give it back on leaving FT4. */
      /* Additive, never clearing. m_savedRRR means "owed a restore", and JTDX sets it true
         on entering FT4 with RRR on but never resets it. Assigning our parked value here
         would overwrite that with false in the sequence FT8 with RRR on, switch to FT4,
         enter the contest - where our park sees m_rrr already false because FT4 turned it
         off - then leave: the operator's RRR setting would be lost on returning to FT8. */
      if (ft4_family (m_mode)) { if (m_uiParked.rrr) m_savedRRR = true; }   // review: FT2 too
      else if (m_rrr != m_uiParked.rrr) ui->rrrCheckBox->setChecked (m_uiParked.rrr);
      m_uiParkedValid = false;
    }

  clearDX (" cleared, special operating activity changed");
  if (m_enableTx || m_transmitting || m_btxok || g_iptt==1) haltTx("special operating activity changed ");
}
void MainWindow::on_actionShow_tooltips_main_window_toggled(bool checked) { m_showTooltips = checked; }
void MainWindow::on_actionColor_Tx_message_buttons_toggled(bool checked) { m_colorTxMsgButtons = checked; }
void MainWindow::on_actionCallsign_to_clipboard_toggled(bool checked) { m_callToClipboard = checked; }
void MainWindow::on_actionCrossband_160m_HL_toggled(bool checked) { m_crossbandHLOptionEnabled = checked; }

void MainWindow::on_actionShow_messages_decoded_from_harmonics_toggled(bool checked)
{
  if(checked) { dec_data.params.showharmonics=1; m_showHarmonics=true; }
  else { dec_data.params.showharmonics=0; m_showHarmonics=false; }
}

void MainWindow::on_actionMyCallRXFwindow_toggled(bool checked) { m_showMyCallMsgRxWindow=checked; }
void MainWindow::on_actionWantedCallRXFwindow_toggled(bool checked) { m_showWantedCallRxWindow=checked; }
void MainWindow::on_actionFT8SensMin_toggled(bool checked) { if(checked) m_ft8Sensitivity=0; }
void MainWindow::on_actionlowFT8thresholds_toggled(bool checked) { if(checked) m_ft8Sensitivity=1; }
// CE3TSK: the Presets (green), RX (blue) and TX background (red) submenus in their own
// colours (nested submenus inherit them), so it is visible which one is open, and the same
// colour as a swatch on each one's entry in the FT8 decoding menu - a menu cannot colour
// one item differently from the next, an icon can; redone whenever the dark style changes
// CE3TSK: the presets DECODE_RECIPE_PLAN.md section 13 recommends, marked in the submenu - bold, a
// coloured dot and the tier in front of the name (measured on one hour of air against the classical
// 9-cycle recipe: +3 % for 0.4 s, +8 % for 1.1 s, +16 % for 5.1 s, +18 % for 12.2-13.4 s per period;
// the three full pipelines end within 20 messages of each other: pipeline ensemble "best results"
// (blue), run "most results" (purple), full "max effort" (red: every member sample, the longest
// background); Max decodes "best value" orange, the light preset
// "best medium effort" green, Max efficiency the least CPU and power - "best power", grey)
// CE3TSK: a 16 x 16 coloured dot icon - the presets submenu's own entry and the marked presets
static QIcon menu_dot(QColor const& colour)
{
  QPixmap dot(16, 16); dot.fill(Qt::transparent);
  QPainter q(&dot); q.setRenderHint(QPainter::Antialiasing); q.setBrush(colour); q.setPen(Qt::NoPen);
  q.drawEllipse(3, 3, 10, 10);
  return QIcon(dot);
}
/* CE3TSK 2026-09-26: the chosen preset's dot, larger and with a tick in it. The operator: the tick
   that marks the chosen preset shows on macOS, not on Linux. Qt draws the menus itself on Linux and
   Windows, and there an entry that has an icon shows the icon IN PLACE of the check mark - the
   chosen preset looked exactly like the others (the sandbox: the lamp said "Preset R", the menu showed
   seven plain dots, not even a frame round the checked one). A native menu - macOS, or a desktop's
   global menu bar - draws its own tick beside the icon, so there the dot is left as it is. The tick
   is white over a dark outline, which reads on every colour of the table, the grey one included. */
static QIcon menu_dot_ticked(QColor const& colour)
{
  QPixmap dot(16, 16); dot.fill(Qt::transparent);
  QPainter q(&dot); q.setRenderHint(QPainter::Antialiasing); q.setBrush(colour); q.setPen(Qt::NoPen);
  q.drawEllipse(1, 1, 14, 14);
  QPolygonF tick; tick << QPointF(4.3, 8.2) << QPointF(6.9, 10.8) << QPointF(11.7, 5.4);
  QPen pen(QColor(0, 0, 0, 150), 3.4, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
  q.setBrush(Qt::NoBrush); q.setPen(pen); q.drawPolyline(tick);
  pen.setColor(Qt::white); pen.setWidthF(1.8); q.setPen(pen); q.drawPolyline(tick);
  return QIcon(dot);
}
// a marked preset's dot, which carries the tick while the preset is the chosen one (menu_dot_ticked)
static void preset_dot(QAction* action, QColor const& colour, bool native_menus)
{
  action->setIcon(menu_dot(colour));
  if (native_menus) return;   // the platform draws its own tick
  auto const follow = [action, colour](bool on) { action->setIcon(on ? menu_dot_ticked(colour) : menu_dot(colour)); };
  QObject::connect(action, &QAction::toggled, action, follow);
  follow(action->isChecked());
}
/* CE3TSK: a preset entry's name for the menu, its whole description for the tooltip.

   Each preset action carries its full recipe as its label - "pipeline max decodes light:
   maximum decodes at reply time, then a ~6 s TX background - the plain 6-cycle pass, 2
   members, the residual pass" - and with the tier prefix in front the widest FT8 entry
   measured 1534 px, wider than a 1366 px laptop screen. Breaking it over several lines is not
   possible: Qt paints a menu entry with Qt::TextSingleLine, and a QProxyStyle that paints the
   lines itself is bypassed entirely as soon as a stylesheet rule matches QMenu - which the
   dark style always does (darkstyle.qss has QMenu::item rules) and setDecodeMenuColours does
   even in the light one. Measured: 0 of 6 draw calls reach such a style under either sheet.

   So the entry keeps the name and hands the detail to the tooltip, which wrap_tooltip folds
   over several lines and QMenu shows because the two preset menus set setToolTipsVisible.
   Widest entry: 625 px.

   The split is on the TRANSLATED text, so no source string changes and no catalogue entry is
   orphaned. Most of these descriptions are written "name: detail", so the colon is the cut;
   FT4's recommended preset is the one with no colon in it ("background 6 with deep OSD, the
   alternate pass and ...") and is cut at its first comma instead, which reads as the parallel
   of "background 3" above it. Whichever separator comes first wins.

   The full-width forms are in the list because zh_CN, zh_HK and ja_JP punctuate with them and
   with nothing else: without them all ten Chinese entries kept their whole text and the widest
   measured 1769 px, worse than the English it was meant to fix. The ASCII pair needs its
   trailing space so that a number written 1,024 is not mistaken for the end of a name; the
   full-width characters carry their own spacing and take none. A translation with no separator
   at all simply keeps its whole text as the label, exactly as before this change. */
static QString preset_menu_entry (QAction* action, QString const& tier)
{
  QString const description = action->text ();
  action->setToolTip (wrap_tooltip (description));
  int cut = -1;
  for (auto const* separator : {u8": ", u8", ", u8"\uFF1A", u8"\uFF0C", u8"\u3001"})
    {
      int const at = description.indexOf (QString::fromUtf8 (separator));
      if (at > 0 && (cut < 0 || at < cut)) cut = at;
    }
  QString const name = cut > 0 ? description.left (cut) : description;
  /* two of the FT4 tiers ARE the preset's name - "most at reply time (+7.9 %, 0.55 s) - most at
     reply time" says it twice, so there the tier alone is the entry. Both halves are translated,
     so this holds in every language whose catalogue words them the same - and where a translator
     chose different words the two do belong side by side, which is what happens. */
  return tier.startsWith (name, Qt::CaseInsensitive) ? tier : QString ("%1 - %2").arg (tier, name);
}
void MainWindow::markRecommendedPresets()
{
  /* CE3TSK: the tier NAME is translated, the measurement beside it is not - "+11.3 %, 0.4 s" is
     data, it reads the same in every language, and a translator who edits it introduces a
     mistake rather than a translation. QT_TR_NOOP marks the names for the catalogue; the lookup
     is the tr() in the loop, in the MainWindow context. */
  struct { QAction* action; char const* tier; char const* cost; DecodePreset preset; } const picks[] = {
    {ui->actionFT8PresetMaxEfficiency, QT_TR_NOOP("best power"), "+11.3 %, 0.4 s", DecodePreset::MaxEfficiency},
    {ui->actionFT8PresetMaxDecodes, QT_TR_NOOP("best value"), "+16.6 %, 1.1 s", DecodePreset::MaxDecodes},
    {ui->actionFT8PresetPipelineLight, QT_TR_NOOP("best medium effort"), "+25.1 %, 5.3 s", DecodePreset::PipelineMaxDecodesLight},
    {ui->actionFT8PresetPipeline, QT_TR_NOOP("best results"), "+27.2 %, 12.7 s", DecodePreset::PipelineEnsemble},
    {ui->actionFT8PresetPipelineFull, QT_TR_NOOP("max effort"), "+27.5 %, 14.0 s", DecodePreset::PipelineEnsembleFull},
    {ui->actionFT8PresetPipelineRun, QT_TR_NOOP("most results"), "+28.0 %, 13.3 s", DecodePreset::PipelineRun}};
  for (auto const& p : picks) {
    QFont f = p.action->font(); f.setBold(true); p.action->setFont(f);
    preset_dot(p.action, QColor(preset_colour(p.preset)), ui->menuBar->isNativeMenuBar());   // P13: the lamp's colour table
    p.action->setText(preset_menu_entry(p.action, QString("%1 (%2)").arg(tr(p.tier), p.cost)));
  }
  // the recommended one: underlined as well, and named so; the best-results pipeline underlined too
  for (auto a : {ui->actionFT8PresetPipelineLight, ui->actionFT8PresetPipeline}) { QFont f = a->font(); f.setUnderline(true); a->setFont(f); }
  ui->actionFT8PresetPipelineLight->setText(tr("recommended: %1").arg(ui->actionFT8PresetPipelineLight->text()));
  ui->menuFT8_preset->setToolTipsVisible(true);   // the recipe preset_menu_entry moved off the entry
}
void MainWindow::setDecodeMenuColours()
{
  struct { QMenu* menu; char const* light; char const* dark; } const menus[] = {
    {ui->menuFT8_preset, "#dff3df", "#1e3a1e"}, {ui->menuFT8_RX, "#e4eeff", "#1b2a44"}, {ui->menuFT8_TX, "#ffe6dc", "#44221b"},
    {ui->menuFT4_preset, "#dff3df", "#1e3a1e"}, {ui->menuFT4_RX, "#e4eeff", "#1b2a44"}, {ui->menuFT4_TX, "#ffe6dc", "#44221b"},   // CE3TSK item 69: FT4's three the same
    {ui->menuFT2_preset, "#dff3df", "#1e3a1e"}, {ui->menuFT2_RX, "#e4eeff", "#1b2a44"}, {ui->menuFT2_TX, "#ffe6dc", "#44221b"}};   // CE3TSK step 5: and FT2's, the same three colours
  for (auto const& m : menus) {
    QColor const colour {m_useDarkStyle ? m.dark : m.light};
    m.menu->setStyleSheet(QString("QMenu { background-color: %1; }").arg(colour.name()));
    QPixmap swatch(40, 16); swatch.fill(colour);
    QPainter p(&swatch); p.setPen(m_useDarkStyle ? Qt::lightGray : Qt::darkGray); p.drawRect(0, 0, 39, 15);
    m.menu->menuAction()->setIcon(QIcon(swatch));
  }
  // the presets submenu's entry carries a green dot instead of its swatch - the green of the
  // recommended preset's mark, so the entry says "presets" the way the marks do
  ui->menuFT8_preset->menuAction()->setIcon(menu_dot(QColor(preset_colour(DecodePreset::PipelineMaxDecodesLight))));
  ui->menuFT4_preset->menuAction()->setIcon(menu_dot(QColor(ft4_preset_colour(FT4Preset::Recommended))));   // item 69
  ui->menuFT2_preset->menuAction()->setIcon(menu_dot(QColor(ft2_preset_colour(FT2Preset::Recommended))));   // CE3TSK step 5
}
// CE3TSK: decode bandwidth - the radio entries carry the table index in their data
void MainWindow::setDecodeBandwidthAction()
{
  for (auto a : ui->menuFT8_bandwidth->actions()) if(a->data().toInt()==m_decodeBandwidth) a->setChecked(true);
}
void MainWindow::on_actionFT8DeepOSD_toggled(bool checked) { m_ft8DeepOSD=checked; }   // CE3TSK
void MainWindow::on_actionFT8TwoSlicings_toggled(bool checked) { m_ft8TwoSlicings=checked; }   // CE3TSK
void MainWindow::on_actionFT8AltPass_toggled(bool checked) { m_ft8AltPass=checked; }   // CE3TSK
void MainWindow::on_actionFT8Neural_toggled(bool checked) { m_ft8Neural=checked; }   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network
void MainWindow::on_actionFT4Neural_toggled(bool checked) { m_ft4Neural=checked; }   // CE3TSK 2026-12-31 (TODO.md 3.-448)
void MainWindow::on_actionFT2Neural_toggled(bool checked) { m_ft2Neural=checked; }
void MainWindow::on_actionFT4AltPass_toggled(bool checked) { m_ft4AltPass=checked; }   // CE3TSK: FT4 expert
void MainWindow::on_actionFT4DeepOSD_toggled(bool checked) { m_ft4DeepOSD=checked; }   // CE3TSK item 58

/* CE3TSK step 5: FT2's tiers. The shape is FT4's - a preset only sets the ordinary controls, and
   the menu derives the active tier back from them when it opens - but the values are FT2's own
   (ft2preset.h), because a 3.75 s period answers on a 0.58 s deadline. */
void MainWindow::applyFT2Preset (FT2Preset p)
{
  m_ft2Recipe = ft2_preset_recipe (p);
  m_ft2BgMargin = (p == FT2Preset::MaxEffort) ? 3 : FT2_BG_MARGIN_DEFAULT;   // as FT4's max effort narrows its margin
  ui->actionFT2BgEnabled->setChecked(m_ft2Recipe.bgon);
  setFT2EnsembleActions();
  refreshFT2Preset();
}

void MainWindow::setFT2EnsembleActions()
{
  QAction* const rx[] = {ui->actionFT2EnsembleOff, ui->actionFT2EnsembleAuto, ui->actionFT2EnsembleBudget};
  int const rxwant = m_ft2Recipe.members==FT4_ENSEMBLE_AUTO ? 1 : m_ft2Recipe.members==FT4_ENSEMBLE_BUDGET ? 2 : 0;
  for (int i=0; i<3; ++i) rx[i]->setChecked(i==rxwant);
  QAction* const bg[] = {ui->actionFT2BgEnsembleOff, ui->actionFT2BgEnsemble3, ui->actionFT2BgEnsemble6, ui->actionFT2BgEnsembleAuto};
  int const bgwant = m_ft2Recipe.bg==FT4_ENSEMBLE_AUTO ? 3 : m_ft2Recipe.bg==6 ? 2 : m_ft2Recipe.bg==3 ? 1 : 0;
  for (int i=0; i<4; ++i) bg[i]->setChecked(i==bgwant);
}

void MainWindow::refreshFT2Preset()
{
  QAction* const a[] = {ui->actionFT2PresetFast, ui->actionFT2PresetDefault,
                        ui->actionFT2PresetRecommended, ui->actionFT2PresetMaxEffort};
  auto const p = ft2_preset_of (m_ft2Recipe, ft4Threads());
  for (int i=0; i<4; ++i) a[i]->setChecked(false);
  if (p != FT2Preset::Custom) a[static_cast<int>(p)]->setChecked(true);
  setFT2EnsembleActions();
  refreshDecodePreset();   // CE3TSK: the lamp, exactly as refreshFT4Preset ends - without this the
                           // tier changed and the lamp went on showing the last one
}

/* CE3TSK 2026-12-18 (MSK144_PLAN.md section 24; the operator: "let's add presets for MSK144 similar to FT8 for the
   meaningful rungs"): a preset is a set of the additions and nothing else (msk144preset.h) - kept where the additions
   always were, [Common] MSK144Additions, written at the close; the next window the decoder object is handed carries
   them (MainWindow::mskSink, w.additions). The key's text is the preset's letters from now on, so a key that could not
   be read (msk144::additions_readable) is replaced by it - the operator chose. Which preset is ticked is read back from
   the additions when the Decode menu opens, as FT2's tier is from its recipe: a key that is none of the six ticks
   nothing, and the lamp says Custom. */
void MainWindow::applyMSK144Preset (MSK144Preset p)
{
  m_mskAdd = msk144_preset_additions (p);
  m_mskAddText = msk144::additions_letters (m_mskAdd);
  refreshMSK144Preset ();
}

void MainWindow::refreshMSK144Preset()
{
  QAction* const a[] = {ui->actionMSK144PresetDefault, ui->actionMSK144PresetBestValue, ui->actionMSK144PresetRecommended,
                        ui->actionMSK144PresetHigh, ui->actionMSK144PresetHigher, ui->actionMSK144PresetMost};
  auto const p = msk144_preset_of (m_mskAdd);
  for (auto * x : a) x->setChecked(false);
  if (p != MSK144Preset::Custom) a[static_cast<int>(p)]->setChecked(true);
  mskDepthMark ();         // CE3TSK 2026-12-29
  refreshDecodePreset();   // the lamp, as refreshFT2Preset ends
}

void MainWindow::on_actionMSK144PresetDefault_triggered() { applyMSK144Preset (MSK144Preset::Default); }
void MainWindow::on_actionMSK144PresetBestValue_triggered() { applyMSK144Preset (MSK144Preset::BestValue); }
void MainWindow::on_actionMSK144PresetRecommended_triggered() { applyMSK144Preset (MSK144Preset::Recommended); }
void MainWindow::on_actionMSK144PresetHigh_triggered() { applyMSK144Preset (MSK144Preset::High); }
void MainWindow::on_actionMSK144PresetHigher_triggered() { applyMSK144Preset (MSK144Preset::Higher); }
void MainWindow::on_actionMSK144PresetMost_triggered() { applyMSK144Preset (MSK144Preset::Most); }

/* CE3TSK 2026-12-27 (Q65_PLAN.md 8x; the operator: "let's create presets for it"): Q65's presets, MSK144's way - a preset
   is a set of the decoder's additions and nothing else (q65preset.h); the period, the sub-mode, F Tol, the drift,
   averaging and the threads stay the operator's, the depth with the default preset alone (2026-12-29). The next decode carries them (dec_data.params.nq65add). */
void MainWindow::applyQ65Preset (Q65Preset p)
{
  m_q65Add = q65_preset_additions (p);
  refreshQ65Preset ();
}

void MainWindow::refreshQ65Preset()
{
  QAction* const a[] = {ui->actionQ65PresetDefault, ui->actionQ65PresetBestValue, ui->actionQ65PresetRecommended,
                        ui->actionQ65PresetHigh, ui->actionQ65PresetMost};
  auto const p = q65_preset_of (m_q65Add);
  for (auto * x : a) x->setChecked(false);
  if (p != Q65Preset::Custom) a[static_cast<int>(p)]->setChecked(true);
  q65DepthMark ();         // CE3TSK 2026-12-29
  refreshDecodePreset();   // the lamp, as refreshMSK144Preset ends
}

void MainWindow::on_actionQ65PresetDefault_triggered() { applyQ65Preset (Q65Preset::Default); }
void MainWindow::on_actionQ65PresetBestValue_triggered() { applyQ65Preset (Q65Preset::BestValue); }
void MainWindow::on_actionQ65PresetRecommended_triggered() { applyQ65Preset (Q65Preset::Recommended); }
void MainWindow::on_actionQ65PresetHigh_triggered() { applyQ65Preset (Q65Preset::High); }
void MainWindow::on_actionQ65PresetMost_triggered() { applyQ65Preset (Q65Preset::Most); }

void MainWindow::on_actionFT2PresetFast_triggered() { applyFT2Preset (FT2Preset::Fast); }
void MainWindow::on_actionFT2PresetDefault_triggered() { applyFT2Preset (FT2Preset::Default); }
void MainWindow::on_actionFT2PresetRecommended_triggered() { applyFT2Preset (FT2Preset::Recommended); }
void MainWindow::on_actionFT2PresetMaxEffort_triggered() { applyFT2Preset (FT2Preset::MaxEffort); }
void MainWindow::on_actionFT2BgEnabled_toggled(bool checked) { m_ft2Recipe.bgon=checked; }
void MainWindow::on_actionFT2EnsembleOff_triggered() { m_ft2Recipe.members=0; }
void MainWindow::on_actionFT2EnsembleAuto_triggered() { m_ft2Recipe.members=FT4_ENSEMBLE_AUTO; }
void MainWindow::on_actionFT2EnsembleBudget_triggered() { m_ft2Recipe.members=FT4_ENSEMBLE_BUDGET; }
void MainWindow::on_actionFT2BgEnsembleOff_triggered() { m_ft2Recipe.bg=0; }
void MainWindow::on_actionFT2BgEnsemble3_triggered() { m_ft2Recipe.bg=3; }
void MainWindow::on_actionFT2BgEnsemble6_triggered() { m_ft2Recipe.bg=6; }
void MainWindow::on_actionFT2BgEnsembleAuto_triggered() { m_ft2Recipe.bg=FT4_ENSEMBLE_AUTO; }

// CE3TSK: FT4 presets. A preset only sets the ordinary controls - effort, alternate pass, the
// RX member count, deep OSD and the TX background members (decodepreset.h has the recipes) -
// and the radio state is derived back from those controls when the menu opens, exactly as the
// FT8 preset menu behaves.
void MainWindow::applyFT4Preset (FT4Preset p)
{
  auto const r = ft4_preset_recipe (p);
  m_nFT4depth = r.depth;
  m_ft4AltPass = r.alt;
  m_ft4Ensemble = r.members;
  m_ft4DeepOSD = r.deeposd;      // item 67
  m_ft4BgEnsemble = r.bg;
  m_ft4BgDepth = r.bgdepth; m_ft4BgDeepOSD = r.bgdeeposd; m_ft4BgAltPass = r.bgalt; m_ft4BgTwoSlicings = r.bgtwopass;   // item 69
  ui->actionFT4BgDeepOSD->setChecked(m_ft4BgDeepOSD); ui->actionFT4BgAltPass->setChecked(m_ft4BgAltPass); ui->actionFT4BgTwoSlicings->setChecked(m_ft4BgTwoSlicings);
  setFT4BgEffortAction();
  if(m_nFT4depth==3) ui->actionFT4deep->setChecked(true);
  else if(m_nFT4depth==2) ui->actionFT4medium->setChecked(true);
  else ui->actionFT4fast->setChecked(true);
  ui->actionFT4AltPass->setChecked(m_ft4AltPass);
  ui->actionFT4DeepOSD->setChecked(m_ft4DeepOSD);
  setFT4EnsembleAction();
  setFT4BgEnsembleAction();
  m_ft4BgResidual = r.bgresidual; ui->actionFT4BgResidual->setChecked(m_ft4BgResidual);   // item 72
  m_ft4Sens = r.sens; setFT4SensAction();
  m_ft4BgSens = r.bgsens; setFT4BgSensAction();   // item 73
  m_ft4TwoSlicings = r.twopass; ui->actionFT4TwoSlicings->setChecked(m_ft4TwoSlicings);   // item 74: every control the recipe names, as FT8's applyDecodePreset does
  m_ft4BgEnabled = r.bgon; ui->actionFT4BgEnabled->setChecked(m_ft4BgEnabled);
  m_ft4BgMargin = (p == FT4Preset::MaxEffort) ? 5 : 10;   // item 80: max effort's background runs until 0.5 s before the window ends; not a recipe field - it changes when the phase stops, not what it decodes
  m_ft4RXfSens = r.rxf; m_ft4BgRXfSens = r.bgrxf; setFT4RXfActions();   // item 75
  refreshFT4Preset();
}

/* CE3TSK: the FT4 controls as a recipe, in one place. The same sixteen-field positional
   initialiser stood here and in refreshDecodePreset's lamp block, and every knob added by
   items 69, 72, 73, 74 and 75 had to be appended to both in the same position - two
   same-typed fields swapped in one copy compiles cleanly and leaves the menu radio and the
   preset lamp disagreeing about which preset is active. */
FT4Recipe MainWindow::currentFT4Recipe () const
{
  return FT4Recipe {m_nFT4depth, m_ft4AltPass, m_ft4Ensemble, m_ft4DeepOSD, m_ft4BgEnsemble,
                    m_ft4BgDepth, m_ft4BgDeepOSD, m_ft4BgAltPass, m_ft4BgTwoSlicings, m_ft4Sens,
                    m_ft4BgResidual, m_ft4BgSens, m_ft4TwoSlicings, m_ft4BgEnabled, m_ft4RXfSens,
                    m_ft4BgRXfSens};
}

void MainWindow::refreshFT4Preset()
{
  QAction* a[] = {ui->actionFT4PresetFast, ui->actionFT4PresetDefault, ui->actionFT4PresetBestPower,
                  ui->actionFT4PresetRecommended, ui->actionFT4PresetMaxDecodes, ui->actionFT4PresetMaxEffort};
  auto const p = ft4_preset_of (currentFT4Recipe (), ft4Threads());
  for (auto x : a) x->setChecked(false);
  switch (p)
    {
    case FT4Preset::Fast:        a[0]->setChecked(true); break;
    case FT4Preset::Default:     a[1]->setChecked(true); break;
    case FT4Preset::BestPower:   a[2]->setChecked(true); break;
    case FT4Preset::Recommended: a[3]->setChecked(true); break;
    case FT4Preset::MaxDecodes:  a[4]->setChecked(true); break;
    case FT4Preset::MaxEffort:   a[5]->setChecked(true); break;
    default: break;   // custom: no entry checked, as the FT8 menu shows it
    }
  refreshDecodePreset();   // item 73: the lamp
}
// CE3TSK item 67: the FT4 tiers marked as FT8's are (markRecommendedPresets): bold, the tier's dot
// and its measured gain and reply-time cost in front of the name; the recommended one underlined
void MainWindow::markFT4Presets()
{
  struct { QAction* action; char const* tier; char const* cost; FT4Preset preset; } const picks[] = {
    {ui->actionFT4PresetBestPower, QT_TR_NOOP("best power"), "+4.5 %, 0.12 s", FT4Preset::BestPower},
    {ui->actionFT4PresetRecommended, QT_TR_NOOP("best value"), "+8.0 %, 0.12 s", FT4Preset::Recommended},
    {ui->actionFT4PresetMaxDecodes, QT_TR_NOOP("most at reply time"), "+7.9 %, 0.55 s", FT4Preset::MaxDecodes},
    {ui->actionFT4PresetMaxEffort, QT_TR_NOOP("max effort"), "+8.4 %, 0.69 s", FT4Preset::MaxEffort}};
  for (auto const& p : picks) {
    QFont f = p.action->font(); f.setBold(true); p.action->setFont(f);
    preset_dot(p.action, QColor(ft4_preset_colour(p.preset)), ui->menuBar->isNativeMenuBar());
    p.action->setText(preset_menu_entry(p.action, QString("%1 (%2)").arg(tr(p.tier), p.cost)));
  }
  QFont f = ui->actionFT4PresetRecommended->font(); f.setUnderline(true); ui->actionFT4PresetRecommended->setFont(f);
  ui->actionFT4PresetRecommended->setText(tr("recommended: %1").arg(ui->actionFT4PresetRecommended->text()));
  ui->menuFT4_preset->setToolTipsVisible(true);   // as FT8's
  ui->menuFT4_preset->menuAction()->setIcon(menu_dot(QColor(ft4_preset_colour(FT4Preset::Recommended))));
}

/* CE3TSK step 5: FT2's preset menu marked as FT4's is (markFT4Presets) - the same bold text, the
   same coloured dot from the mode's own colour table, the same "tier (cost)" entry with the recipe
   moved into the tooltip, the same underlined "recommended:" on the tier that carries the mark, and
   the same dot on the submenu itself. The costs are FT2's own measurements (ft2preset.h), and they
   are quoted on the CROWDED band because that is where FT2's tiers differ: on a sparse band every
   tier is within half a percent of the default. */
void MainWindow::markFT2Presets()
{
  struct { QAction* action; char const* tier; char const* cost; FT2Preset preset; } const picks[] = {
    {ui->actionFT2PresetRecommended, QT_TR_NOOP("best value"), "+7.4 % crowded, 0.10 s", FT2Preset::Recommended},
    {ui->actionFT2PresetMaxEffort, QT_TR_NOOP("max effort"), "+12.5 % crowded, 0.56 s", FT2Preset::MaxEffort}};
  for (auto const& p : picks) {
    QFont f = p.action->font(); f.setBold(true); p.action->setFont(f);
    preset_dot(p.action, QColor(ft2_preset_colour(p.preset)), ui->menuBar->isNativeMenuBar());
    p.action->setText(preset_menu_entry(p.action, QString("%1 (%2)").arg(tr(p.tier), p.cost)));
  }
  QFont f = ui->actionFT2PresetRecommended->font(); f.setUnderline(true); ui->actionFT2PresetRecommended->setFont(f);
  ui->actionFT2PresetRecommended->setText(tr("recommended: %1").arg(ui->actionFT2PresetRecommended->text()));
  ui->menuFT2_preset->setToolTipsVisible(true);
  ui->menuFT2_preset->menuAction()->setIcon(menu_dot(QColor(ft2_preset_colour(FT2Preset::Recommended))));
}

/* CE3TSK 2026-12-18 (MSK144_PLAN.md section 24): MSK144's presets marked as FT2's are - the coloured ones bold with
   their dot, the green one underlined and "recommended:", the dot on the submenu - but every entry is the preset's
   NAME alone, translated, no measurement beside it, and the form's whole "name: additions" is its tooltip. The
   additions there by their short names, never by the ini key's letters (the operator: "the tooltips can have the
   representative addition names in short form, but not the internal letters"). Not preset_menu_entry's cut of the
   form's text: French writes "par défaut : ..." and the cut's name would keep the space before the colon. Default is
   set the same way - plain, its name alone. */
void MainWindow::markMSK144Presets()
{
  struct { QAction* action; char const* name; MSK144Preset preset; } const picks[] = {
    {ui->actionMSK144PresetDefault, QT_TR_NOOP("default"), MSK144Preset::Default},
    {ui->actionMSK144PresetBestValue, QT_TR_NOOP("best value"), MSK144Preset::BestValue},
    {ui->actionMSK144PresetRecommended, QT_TR_NOOP("best medium effort"), MSK144Preset::Recommended},
    {ui->actionMSK144PresetHigh, QT_TR_NOOP("high results"), MSK144Preset::High},
    {ui->actionMSK144PresetHigher, QT_TR_NOOP("higher results"), MSK144Preset::Higher},
    {ui->actionMSK144PresetMost, QT_TR_NOOP("most results"), MSK144Preset::Most}};
  for (auto const& p : picks) {
    if (auto const c = msk144_preset_colour (p.preset)) {
      QFont f = p.action->font(); f.setBold(true); p.action->setFont(f);
      preset_dot(p.action, QColor(c), ui->menuBar->isNativeMenuBar());
    }
    p.action->setToolTip(wrap_tooltip(p.action->text()));
    p.action->setText(tr(p.name));
  }
  QFont f = ui->actionMSK144PresetRecommended->font(); f.setUnderline(true); ui->actionMSK144PresetRecommended->setFont(f);
  ui->actionMSK144PresetRecommended->setText(tr("recommended: %1").arg(ui->actionMSK144PresetRecommended->text()));
  ui->menuMSK144_preset->setToolTipsVisible(true);
  ui->menuMSK144_preset->menuAction()->setIcon(menu_dot(QColor(msk144_preset_colour(MSK144Preset::Recommended))));
}

// CE3TSK 2026-12-27 (Q65_PLAN.md 8x): the same marks on Q65's presets - the name the entry, "name: additions" its tooltip
void MainWindow::markQ65Presets()
{
  struct { QAction* action; char const* name; Q65Preset preset; } const picks[] = {
    {ui->actionQ65PresetDefault, QT_TR_NOOP("default"), Q65Preset::Default},
    {ui->actionQ65PresetBestValue, QT_TR_NOOP("best value"), Q65Preset::BestValue},
    {ui->actionQ65PresetRecommended, QT_TR_NOOP("best medium effort"), Q65Preset::Recommended},
    {ui->actionQ65PresetHigh, QT_TR_NOOP("high results"), Q65Preset::High},
    {ui->actionQ65PresetMost, QT_TR_NOOP("most results"), Q65Preset::Most}};
  for (auto const& p : picks) {
    if (auto const c = q65_preset_colour (p.preset)) {
      QFont f = p.action->font(); f.setBold(true); p.action->setFont(f);
      preset_dot(p.action, QColor(c), ui->menuBar->isNativeMenuBar());
    }
    p.action->setToolTip(wrap_tooltip(p.action->text()));
    p.action->setText(tr(p.name));
  }
  QFont f = ui->actionQ65PresetRecommended->font(); f.setUnderline(true); ui->actionQ65PresetRecommended->setFont(f);
  ui->actionQ65PresetRecommended->setText(tr("recommended: %1").arg(ui->actionQ65PresetRecommended->text()));
  ui->menuQ65_preset->setToolTipsVisible(true);
  ui->menuQ65_preset->menuAction()->setIcon(menu_dot(QColor(q65_preset_colour(Q65Preset::Recommended))));
}

void MainWindow::on_actionFT4PresetFast_triggered() { applyFT4Preset (FT4Preset::Fast); }
void MainWindow::on_actionFT4PresetDefault_triggered() { applyFT4Preset (FT4Preset::Default); }
void MainWindow::on_actionFT4PresetBestPower_triggered() { applyFT4Preset (FT4Preset::BestPower); }
void MainWindow::on_actionFT4PresetRecommended_triggered() { applyFT4Preset (FT4Preset::Recommended); }
void MainWindow::on_actionFT4PresetMaxDecodes_triggered() { applyFT4Preset (FT4Preset::MaxDecodes); }
void MainWindow::on_actionFT4PresetMaxEffort_triggered() { applyFT4Preset (FT4Preset::MaxEffort); }

// CE3TSK: FT4 ensemble members - the same radio shape as the FT8 ensemble effort menu
void MainWindow::on_actionFT4TwoSlicings_toggled(bool checked) { m_ft4TwoSlicings=checked; }
// CE3TSK item 69: the TX background submenu's own controls
void MainWindow::on_actionFT4BgAltPass_toggled(bool checked) { m_ft4BgAltPass=checked; }
void MainWindow::on_actionFT4BgDeepOSD_toggled(bool checked) { m_ft4BgDeepOSD=checked; }
void MainWindow::on_actionFT4BgTwoSlicings_toggled(bool checked) { m_ft4BgTwoSlicings=checked; }
void MainWindow::on_actionFT4BgFast_triggered() { m_ft4BgDepth=1; ui->actionFT4BgFast->setChecked(true); }
void MainWindow::on_actionFT4BgMedium_triggered() { m_ft4BgDepth=2; ui->actionFT4BgMedium->setChecked(true); }
void MainWindow::on_actionFT4BgDeep_triggered() { m_ft4BgDepth=3; ui->actionFT4BgDeep->setChecked(true); }
void MainWindow::on_actionFT4BgResidual_toggled(bool checked) { m_ft4BgResidual=checked; }   // CE3TSK item 72
void MainWindow::on_actionFT4BgEnabled_toggled(bool checked) { m_ft4BgEnabled=checked; }   // CE3TSK item 74
// CE3TSK item 75: QSO RX frequency sensitivity, FT8's three levels, per phase
void MainWindow::on_actionFT4RXfLow_triggered() { m_ft4RXfSens=1; setFT4RXfActions(); }
void MainWindow::on_actionFT4RXfMedium_triggered() { m_ft4RXfSens=2; setFT4RXfActions(); }
void MainWindow::on_actionFT4RXfHigh_triggered() { m_ft4RXfSens=3; setFT4RXfActions(); }
void MainWindow::on_actionFT4BgRXfLow_triggered() { m_ft4BgRXfSens=1; setFT4RXfActions(); }
void MainWindow::on_actionFT4BgRXfMedium_triggered() { m_ft4BgRXfSens=2; setFT4RXfActions(); }
void MainWindow::on_actionFT4BgRXfHigh_triggered() { m_ft4BgRXfSens=3; setFT4RXfActions(); }
void MainWindow::setFT4RXfActions()
{
  QAction* rx[] = {ui->actionFT4RXfLow, ui->actionFT4RXfMedium, ui->actionFT4RXfHigh};
  QAction* bg[] = {ui->actionFT4BgRXfLow, ui->actionFT4BgRXfMedium, ui->actionFT4BgRXfHigh};
  if(m_ft4RXfSens>=1 && m_ft4RXfSens<=3) rx[m_ft4RXfSens-1]->setChecked(true);
  if(m_ft4BgRXfSens>=1 && m_ft4BgRXfSens<=3) bg[m_ft4BgRXfSens-1]->setChecked(true);
}
void MainWindow::on_actionFT4SensStd_triggered() { m_ft4Sens=0; ui->actionFT4SensStd->setChecked(true); }
void MainWindow::on_actionFT4SensLow_triggered() { m_ft4Sens=1; ui->actionFT4SensLow->setChecked(true); }
void MainWindow::setFT4SensAction() { if(m_ft4Sens==1) ui->actionFT4SensLow->setChecked(true); else ui->actionFT4SensStd->setChecked(true); }
// CE3TSK item 73: the background's own sensitivity, the auto member entries, the thread count the ladders use
void MainWindow::on_actionFT4BgSensStd_triggered() { m_ft4BgSens=0; ui->actionFT4BgSensStd->setChecked(true); }
void MainWindow::on_actionFT4BgSensLow_triggered() { m_ft4BgSens=1; ui->actionFT4BgSensLow->setChecked(true); }
void MainWindow::setFT4BgSensAction() { if(m_ft4BgSens==1) ui->actionFT4BgSensLow->setChecked(true); else ui->actionFT4BgSensStd->setChecked(true); }
void MainWindow::on_actionFT4EnsembleAuto_triggered() { m_ft4Ensemble=FT4_ENSEMBLE_AUTO; }
void MainWindow::on_actionFT4EnsembleBudget_triggered() { m_ft4Ensemble=FT4_ENSEMBLE_BUDGET; }   // CE3TSK item 80
void MainWindow::on_actionFT4BgEnsembleAuto_triggered() { m_ft4BgEnsemble=FT4_ENSEMBLE_AUTO; }
int MainWindow::ft4Threads() const { return effective_ft8_threads(m_ft8threads, QThread::idealThreadCount()); }
void MainWindow::setFT4BgEffortAction()
{
  if(m_ft4BgDepth==1) ui->actionFT4BgFast->setChecked(true);
  else if(m_ft4BgDepth==2) ui->actionFT4BgMedium->setChecked(true);
  else ui->actionFT4BgDeep->setChecked(true);
}
void MainWindow::on_actionFT4EnsembleOff_triggered() { m_ft4Ensemble=0; }
void MainWindow::on_actionFT4Ensemble1_triggered() { m_ft4Ensemble=1; }
void MainWindow::on_actionFT4Ensemble2_triggered() { m_ft4Ensemble=2; }
void MainWindow::on_actionFT4Ensemble3_triggered() { m_ft4Ensemble=3; }
void MainWindow::on_actionFT4Ensemble4_triggered() { m_ft4Ensemble=4; }
void MainWindow::on_actionFT4Ensemble5_triggered() { m_ft4Ensemble=5; }
void MainWindow::on_actionFT4Ensemble6_triggered() { m_ft4Ensemble=6; }
void MainWindow::on_actionFT4BgEnsembleOff_triggered() { m_ft4BgEnsemble=0; }   // CE3TSK item 59
void MainWindow::on_actionFT4BgEnsemble1_triggered() { m_ft4BgEnsemble=1; }
void MainWindow::on_actionFT4BgEnsemble2_triggered() { m_ft4BgEnsemble=2; }
void MainWindow::on_actionFT4BgEnsemble3_triggered() { m_ft4BgEnsemble=3; }
void MainWindow::on_actionFT4BgEnsemble4_triggered() { m_ft4BgEnsemble=4; }
void MainWindow::on_actionFT4BgEnsemble5_triggered() { m_ft4BgEnsemble=5; }
void MainWindow::on_actionFT4BgEnsemble6_triggered() { m_ft4BgEnsemble=6; }
void MainWindow::setFT4BgEnsembleAction()
{
  QAction* levels[] = {ui->actionFT4BgEnsembleOff, ui->actionFT4BgEnsemble1, ui->actionFT4BgEnsemble2,
                       ui->actionFT4BgEnsemble3, ui->actionFT4BgEnsemble4, ui->actionFT4BgEnsemble5,
                       ui->actionFT4BgEnsemble6};
  if(m_ft4BgEnsemble>=0 && m_ft4BgEnsemble<=6) levels[m_ft4BgEnsemble]->setChecked(true);
  else if(m_ft4BgEnsemble==FT4_ENSEMBLE_AUTO) ui->actionFT4BgEnsembleAuto->setChecked(true);   // item 73
}
void MainWindow::setFT4EnsembleAction()
{
  QAction* levels[] = {ui->actionFT4EnsembleOff, ui->actionFT4Ensemble1, ui->actionFT4Ensemble2,
                       ui->actionFT4Ensemble3, ui->actionFT4Ensemble4, ui->actionFT4Ensemble5,
                       ui->actionFT4Ensemble6};
  if(valid_ft4_ensemble(m_ft4Ensemble)) levels[m_ft4Ensemble]->setChecked(true);
  else if(m_ft4Ensemble==FT4_ENSEMBLE_AUTO) ui->actionFT4EnsembleAuto->setChecked(true);   // item 73
  else if(m_ft4Ensemble==FT4_ENSEMBLE_BUDGET) ui->actionFT4EnsembleBudget->setChecked(true);   // item 80
}
// CE3TSK: ensemble effort - one radio entry per level; the checked entry follows the value
void MainWindow::on_actionFT8EnsembleOff_triggered() { m_ft8EnsembleEffort=0; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8EnsembleAuto_triggered() { m_ft8EnsembleEffort=-1; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8EnsembleBudget_triggered() { m_ft8EnsembleEffort=ENSEMBLE_BUDGET; setEnsembleEffortAction(); }   // CE3TSK P8
void MainWindow::on_actionFT8Ensemble1_triggered() { m_ft8EnsembleEffort=1; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8Ensemble2_triggered() { m_ft8EnsembleEffort=2; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8Ensemble3_triggered() { m_ft8EnsembleEffort=3; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8Ensemble4_triggered() { m_ft8EnsembleEffort=4; setEnsembleEffortAction(); }
void MainWindow::on_actionFT8Ensemble5_triggered() { m_ft8EnsembleEffort=5; setEnsembleEffortAction(); }
// CE3TSK: TX background (pipeline ensemble) - its own recipe, one slot per control; the checked
// entries follow the values
void MainWindow::on_actionFT8BgOff_triggered() { m_bgEnsembleEffort=0; setBackgroundActions(); }
void MainWindow::on_actionFT8BgAuto_triggered() { m_bgEnsembleEffort=ENSEMBLE_AUTO; setBackgroundActions(); }
void MainWindow::on_actionFT8Bg1_triggered() { m_bgEnsembleEffort=1; setBackgroundActions(); }
void MainWindow::on_actionFT8Bg2_triggered() { m_bgEnsembleEffort=2; setBackgroundActions(); }
void MainWindow::on_actionFT8Bg3_triggered() { m_bgEnsembleEffort=3; setBackgroundActions(); }
void MainWindow::on_actionFT8Bg4_triggered() { m_bgEnsembleEffort=4; setBackgroundActions(); }
void MainWindow::on_actionFT8Bg5_triggered() { m_bgEnsembleEffort=5; setBackgroundActions(); }
void MainWindow::on_actionFT8BgEnabled_toggled(bool checked) { m_bgEnabled=checked; }
void MainWindow::on_actionFT8BgSWL_toggled(bool checked) { m_bgSWL=checked; }
void MainWindow::on_actionBgCycles3_triggered() { m_nBgCycles=3; setBackgroundActions(); }
void MainWindow::on_actionBgCycles4_triggered() { m_nBgCycles=4; setBackgroundActions(); }
void MainWindow::on_actionBgCycles5_triggered() { m_nBgCycles=5; setBackgroundActions(); }
void MainWindow::on_actionBgCycles6_triggered() { m_nBgCycles=6; setBackgroundActions(); }
void MainWindow::on_actionBgCycles7_triggered() { m_nBgCycles=7; setBackgroundActions(); }
void MainWindow::on_actionBgCycles8_triggered() { m_nBgCycles=8; setBackgroundActions(); }
void MainWindow::on_actionBgCycles9_triggered() { m_nBgCycles=9; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles3_triggered() { m_nBgSWLCycles=3; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles4_triggered() { m_nBgSWLCycles=4; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles5_triggered() { m_nBgSWLCycles=5; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles6_triggered() { m_nBgSWLCycles=6; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles7_triggered() { m_nBgSWLCycles=7; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles8_triggered() { m_nBgSWLCycles=8; setBackgroundActions(); }
void MainWindow::on_actionBgSWLcycles9_triggered() { m_nBgSWLCycles=9; setBackgroundActions(); }
void MainWindow::on_actionBgRXfLow_triggered() { m_bgRXfSens=1; setBackgroundActions(); }
void MainWindow::on_actionBgRXfMedium_triggered() { m_bgRXfSens=2; setBackgroundActions(); }
void MainWindow::on_actionBgRXfHigh_triggered() { m_bgRXfSens=3; setBackgroundActions(); }
void MainWindow::on_actionBgSensMin_triggered() { m_bgSensitivity=0; setBackgroundActions(); }
void MainWindow::on_actionBgSensLow_triggered() { m_bgSensitivity=1; setBackgroundActions(); }
void MainWindow::on_actionBgSensSubpass_triggered() { m_bgSensitivity=2; setBackgroundActions(); }
void MainWindow::on_actionFT8BgDeepOSD_toggled(bool checked) { m_bgDeepOSD=checked; }
void MainWindow::on_actionFT8BgTwoSlicings_toggled(bool checked) { m_bgTwoSlicings=checked; }
void MainWindow::on_actionFT8BgAltPass_toggled(bool checked) { m_bgAltPass=checked; }
void MainWindow::on_actionFT8BgClassic_toggled(bool checked) { m_bgClassic=checked ? CLASSIC_CYCLES : 0; refreshDecodePreset(); }   // P9
// CE3TSK: a band or mode change must not let the TX background keep decoding the previous
// context's retained audio and print it under the new dial - the .bgabort sentinel stops it
// within a pass (bg_lock_gone); decode() removes the sentinel so every fresh period runs
// CE3TSK 2026-10-20 (review 3.-155 6): also while the period's own decode runs, before its background has begun - the
// change at the top of the minute (a hop, a band click) lands there. The sentinel waits for the background, which stops
// at its first look (the decoder reads it in the background phase only); left alone, the background ran on the old
// band's audio, and a line of it read after the next decode had begun was filed under the new band. Reproduced
// 2026-10-20 (a 20 m period's background lines under the next file's 50.313 MHz header).
void MainWindow::abortTxBackground(QString const& reason, Frequency dial, QString const& mode)
{
  // (2026-10-20) only a background that will come: m_bgAbortAsked waits for its <BackgroundFinished>; and (review 3.-158 4)
  // only when the band or the mode is no longer the decode's - Settings OK, a rig reconnecting (commonActions ()), a
  // dial-wheel step and a click on the band the station is on (band_changed ()) change neither
  bool const changed {m_config.bands ()->find (dial) != m_config.bands ()->find (static_cast<Frequency> (m_decodeOrigin.dial))
                      || mode != m_decodeOrigin.mode};
  bool const toCome {!m_bgPhase && m_rxPhase && backgroundFollows (m_decodeOrigin.mode) && changed};
  if(!m_bgPhase && !toCome) return;
  QFile {m_config.temp_dir ().absoluteFilePath (".bgabort")}.open(QIODevice::ReadWrite);
  m_bgAbortAsked=true;   // item 81: this abort is ours, not the load's
  m_bgPhase=false; updateDecodeLabel();
  if(m_config.write_decoded_debug()) writeToALLTXT("TX background aborted" + QString {toCome ? " before it began" : ""} + ": " + reason);
}

// whether a background phase follows a decode of this mode (item 78: the switch alone decides)
bool MainWindow::backgroundFollows (QString const& mode) const
{
  return (mode=="FT8" && m_bgEnabled) || (mode=="FT4" && m_ft4BgEnabled) || (mode=="FT2" && m_ft2Recipe.bgon);   // CE3TSK step 5
}

void MainWindow::setBackgroundActions()
{
  ui->actionFT8BgEnabled->setChecked(m_bgEnabled); ui->actionFT8BgSWL->setChecked(m_bgSWL);
  QAction* cyc[] = {ui->actionBgCycles3, ui->actionBgCycles4, ui->actionBgCycles5, ui->actionBgCycles6, ui->actionBgCycles7, ui->actionBgCycles8, ui->actionBgCycles9};
  QAction* swl[] = {ui->actionBgSWLcycles3, ui->actionBgSWLcycles4, ui->actionBgSWLcycles5, ui->actionBgSWLcycles6, ui->actionBgSWLcycles7, ui->actionBgSWLcycles8, ui->actionBgSWLcycles9};
  if(m_nBgCycles>=3 && m_nBgCycles<=9) cyc[m_nBgCycles-3]->setChecked(true);
  if(m_nBgSWLCycles>=3 && m_nBgSWLCycles<=9) swl[m_nBgSWLCycles-3]->setChecked(true);
  QAction* rxf[] = {ui->actionBgRXfLow, ui->actionBgRXfMedium, ui->actionBgRXfHigh};
  if(m_bgRXfSens>=1 && m_bgRXfSens<=3) rxf[m_bgRXfSens-1]->setChecked(true);
  QAction* sens[] = {ui->actionBgSensMin, ui->actionBgSensLow, ui->actionBgSensSubpass};
  if(m_bgSensitivity>=0 && m_bgSensitivity<=2) sens[m_bgSensitivity]->setChecked(true);
  ui->actionFT8BgDeepOSD->setChecked(m_bgDeepOSD); ui->actionFT8BgTwoSlicings->setChecked(m_bgTwoSlicings); ui->actionFT8BgAltPass->setChecked(m_bgAltPass);
  ui->actionFT8BgClassic->setChecked(m_bgClassic>0);
  QAction* levels[] = {ui->actionFT8BgOff, ui->actionFT8Bg1, ui->actionFT8Bg2, ui->actionFT8Bg3, ui->actionFT8Bg4, ui->actionFT8Bg5};
  if(m_bgEnsembleEffort<0) ui->actionFT8BgAuto->setChecked(true);
  else if(m_bgEnsembleEffort<=ENSEMBLE_MAX_MEMBERS) levels[m_bgEnsembleEffort]->setChecked(true);
}
void MainWindow::on_actionFT8PresetPipeline_triggered() { applyDecodePreset(DecodePreset::PipelineEnsemble); }
void MainWindow::on_actionFT8PresetPipelineFull_triggered() { applyDecodePreset(DecodePreset::PipelineEnsembleFull); }
void MainWindow::on_actionFT8PresetPipelineRun_triggered() { applyDecodePreset(DecodePreset::PipelineRun); }

void MainWindow::setEnsembleEffortAction()
{
  QAction* levels[] = {ui->actionFT8EnsembleOff, ui->actionFT8Ensemble1, ui->actionFT8Ensemble2, ui->actionFT8Ensemble3,
                       ui->actionFT8Ensemble4, ui->actionFT8Ensemble5};
  if(m_ft8EnsembleEffort==ENSEMBLE_BUDGET) ui->actionFT8EnsembleBudget->setChecked(true);   // CE3TSK P8
  else if(m_ft8EnsembleEffort<0) ui->actionFT8EnsembleAuto->setChecked(true);
  else if(m_ft8EnsembleEffort<=ENSEMBLE_MAX_MEMBERS) levels[m_ft8EnsembleEffort]->setChecked(true);
}

// CE3TSK: a preset only sets the ordinary controls (decodepreset.h has the recipes and the
// numbers behind them); the radio state is derived from the controls when the menu opens
void MainWindow::on_actionFT8PresetDefault_triggered() { applyDecodePreset(DecodePreset::Default); }
void MainWindow::on_actionFT8PresetMaxDecodes_triggered() { applyDecodePreset(DecodePreset::MaxDecodes); }
void MainWindow::on_actionFT8PresetPipelineLight_triggered() { applyDecodePreset(DecodePreset::PipelineMaxDecodesLight); }
void MainWindow::on_actionFT8PresetMaxEfficiency_triggered() { applyDecodePreset(DecodePreset::MaxEfficiency); }

void MainWindow::applyDecodePreset(DecodePreset p)
{
  auto const r = preset_recipe(p, effective_ft8_threads(m_ft8threads, QThread::idealThreadCount()));
  // the ensemble preset means "auto"; the budgeted ones name their member count; P12: the side settings of every preset
  applyDecodeRecipe (r, p==DecodePreset::Ensemble ? ENSEMBLE_AUTO : r.rx.ensemble, PRESET_EARLY_START, PRESET_WIDE_DXCALL_SEARCH);
}

void MainWindow::applyDecodeRecipe(DecodeRecipe const& r, int rxEnsembleEffort, bool earlyStart, bool wideDxSearch)
{
  // the RX phase: the ordinary controls
  m_swl=r.rx.swl; ui->swlButton->setChecked(r.rx.swl);
  QAction* cycles[] = {ui->actionDecFT8cycles3, ui->actionDecFT8cycles4, ui->actionDecFT8cycles5, ui->actionDecFT8cycles6,
                       ui->actionDecFT8cycles7, ui->actionDecFT8cycles8, ui->actionDecFT8cycles9};
  QAction* swlcycles[] = {ui->actionDecFT8SWLcycles3, ui->actionDecFT8SWLcycles4, ui->actionDecFT8SWLcycles5, ui->actionDecFT8SWLcycles6,
                          ui->actionDecFT8SWLcycles7, ui->actionDecFT8SWLcycles8, ui->actionDecFT8SWLcycles9};
  if(r.rx.cycles>=3 && r.rx.cycles<=9) cycles[r.rx.cycles-3]->trigger();
  if(r.rx.swl_cycles>=3 && r.rx.swl_cycles<=9) swlcycles[r.rx.swl_cycles-3]->trigger();
  QAction* sens[] = {ui->actionFT8SensMin, ui->actionlowFT8thresholds, ui->actionFT8subpass};
  if(r.rx.sensitivity>=0 && r.rx.sensitivity<=2) sens[r.rx.sensitivity]->setChecked(true);
  QAction* rxf[] = {ui->actionRXfLow, ui->actionRXfMedium, ui->actionRXfHigh};
  if(r.rx.rxf_sens>=1 && r.rx.rxf_sens<=3) rxf[r.rx.rxf_sens-1]->trigger();
  ui->actionFT8DeepOSD->setChecked(r.rx.deep_osd);
  ui->actionFT8TwoSlicings->setChecked(r.rx.two_pass);
  ui->actionFT8AltPass->setChecked(r.rx.alt_pass);
  m_ft8EnsembleEffort = rxEnsembleEffort; setEnsembleEffortAction();
  // the TX background phase and its recipe
  m_bgEnabled=r.background; m_bgSWL=r.bg.swl; m_nBgCycles=r.bg.cycles; m_nBgSWLCycles=r.bg.swl_cycles;
  m_bgSensitivity=r.bg.sensitivity; m_bgRXfSens=r.bg.rxf_sens; m_bgDeepOSD=r.bg.deep_osd; m_bgTwoSlicings=r.bg.two_pass;
  m_bgAltPass=r.bg.alt_pass; m_bgEnsembleEffort=r.bg.ensemble; m_bgClassic=r.bg_classic; setBackgroundActions();
  // P12: the side settings of every preset - the toggled slots keep the members, the decode
  // trigger follows the early-start value at once
  ui->actionFT8EarlyStart->setChecked(earlyStart);
  ui->actionFT8WidebandDXCallSearch->setChecked(wideDxSearch);
  setStopHSym();
  refreshDecodePreset();
}

/* CE3TSK 2026-09-22: S-Hound mode parks the operator's FT8 recipe and runs the Default preset (3 cycles, no TX
   background); the preset entries are greyed meanwhile. park=false hands the parked recipe back. */
void MainWindow::parkDecodePreset(bool park)
{
  QAction* const presets[] = {ui->actionFT8PresetDefault, ui->actionFT8PresetMaxEfficiency, ui->actionFT8PresetMaxDecodes,
                              ui->actionFT8PresetPipelineLight, ui->actionFT8PresetPipeline, ui->actionFT8PresetPipelineFull,
                              ui->actionFT8PresetPipelineRun};
  if (park && !m_decodeParked)
    {
      m_parkedRecipe = DecodeRecipe {{m_swl, m_nFT8Cycles, m_nFT8SWLCycles, m_ft8Sensitivity, m_nFT8RXfSens, m_ft8DeepOSD, m_ft8TwoSlicings,
                                      m_ft8AltPass, 0 /* the effort is kept raw below */},
                                     m_bgEnabled,
                                     {m_bgSWL, m_nBgCycles, m_nBgSWLCycles, m_bgSensitivity, m_bgRXfSens, m_bgDeepOSD, m_bgTwoSlicings, m_bgAltPass,
                                      m_bgEnsembleEffort},
                                     m_bgClassic};
      m_parkedEnsembleEffort = m_ft8EnsembleEffort;
      m_parkedEarlyStart = ui->actionFT8EarlyStart->isChecked ();
      m_parkedWideDxSearch = ui->actionFT8WidebandDXCallSearch->isChecked ();
      m_decodeParked = true;
      applyDecodePreset (DecodePreset::Default);
    }
  else if (!park && m_decodeParked)
    {
      m_decodeParked = false;
      applyDecodeRecipe (m_parkedRecipe, m_parkedEnsembleEffort, m_parkedEarlyStart, m_parkedWideDxSearch);
    }
  for (auto * a : presets) a->setEnabled (!m_decodeParked);
  ui->actionFT8Neural->setEnabled (!m_decodeParked);   // CE3TSK 2026-12-30: that recipe is without the network (decode ())
}

/* CE3TSK: the RX and TX timing lamps, between the Contest and Preset lamps.

   RX carries the same figure the decode label prints as "Lag=" - how far past the start of the
   next period the receive decode ran - against the moment the reply has to be decided. TX says
   whether the background decoding that keeps working through your own transmission finished or
   was cut short by the next period, which is the "X" the decode count already carries. The
   thresholds and the colours live in decodelabel.h, beside the tints of the line they summarise.

   Both are grey and disabled where they mean nothing: outside FT8 and FT4, before the first
   period has been decoded, and - for TX - whenever no background is enabled. */
void MainWindow::updateTimingLamps()
{
  bool const ft8 = m_mode == "FT8";
  bool const ft4 = m_mode == "FT4";
  bool const ft2 = m_mode == "FT2";   // CE3TSK step 5
  bool const ft = ft8 || ft4 || ft2;
  bool const bg_on = (ft8 && m_bgEnabled) || (ft4 && m_ft4BgEnabled) || (ft2 && m_ft2Recipe.bgon);

  ui->labelRxTiming->setAutoFillBackground (true);
  ui->labelTxTiming->setAutoFillBackground (true);
  ui->labelRxTiming->setEnabled (ft && m_rxLagKnown);
  ui->labelTxTiming->setEnabled (ft && bg_on && m_bgLastKnown);

  auto const rx = (ft && m_rxLagKnown) ? rx_timing_level (m_rxLag, ft4, m_TRperiod) : TimingLevel::Unknown;   // CE3TSK: the period tells FT2 apart
  /* the background either made the period or it did not - two colours, never amber */
  auto const tx = (ft && bg_on && m_bgLastKnown)
                    ? (m_bgLastCut ? TimingLevel::Late : TimingLevel::Good) : TimingLevel::Unknown;
  ui->labelRxTiming->setStyleSheet (timing_lamp_style (rx, m_useDarkStyle));
  ui->labelTxTiming->setStyleSheet (timing_lamp_style (tx, m_useDarkStyle));
}

void MainWindow::refreshDecodePreset()
{
  updateTimingLamps();   // CE3TSK: the mode or the TX background switch may have moved
  int const threads = effective_ft8_threads(m_ft8threads, QThread::idealThreadCount());
  DecodeRecipe const r {{m_swl, m_nFT8Cycles, m_nFT8SWLCycles, m_ft8Sensitivity, m_nFT8RXfSens, m_ft8DeepOSD, m_ft8TwoSlicings, m_ft8AltPass,
                         ensemble_effort_members(m_ft8EnsembleEffort, threads)},
                        m_bgEnabled,
                        {m_bgSWL, m_nBgCycles, m_nBgSWLCycles, m_bgSensitivity, m_bgRXfSens, m_bgDeepOSD, m_bgTwoSlicings, m_bgAltPass, m_bgEnsembleEffort},
                        m_bgClassic};
  auto const p = recipe_preset(r, threads);
  ui->actionFT8PresetDefault->setChecked(p==DecodePreset::Default);
  ui->actionFT8PresetMaxEfficiency->setChecked(p==DecodePreset::MaxEfficiency);
  ui->actionFT8PresetMaxDecodes->setChecked(p==DecodePreset::MaxDecodes);
  ui->actionFT8PresetPipelineLight->setChecked(p==DecodePreset::PipelineMaxDecodesLight);
  ui->actionFT8PresetPipeline->setChecked(p==DecodePreset::PipelineEnsemble);
  ui->actionFT8PresetPipelineFull->setChecked(p==DecodePreset::PipelineEnsembleFull);
  ui->actionFT8PresetPipelineRun->setChecked(p==DecodePreset::PipelineRun);
  // P13: the preset lamp - styled like the Contest lamp, lit in the preset's dot colour
  // (white text on the dark blue/red/purple, black on the light ones); 3, E and Custom have no
  // colour and show as plain text in a grey box, enabled - not greyed. Outside FT8 the presets
  // do not apply: the lamp is greyed (disabled, the neutral box) whatever the controls say
  bool const ft8 = m_mode=="FT8";
  bool const ft4 = m_mode=="FT4";   // item 73: in FT4 the lamp reads the FT4 preset (letters F3PROM, FT8's colour scheme)
  bool const ft2 = m_mode=="FT2";    // CE3TSK step 5: and FT2's own in FT2
  bool const msk = m_mode=="MSK144";   // CE3TSK 2026-12-18 (MSK144_PLAN.md section 24): and MSK144's in MSK144
  bool const q65 = m_mode=="Q65";   // CE3TSK 2026-12-27 (Q65_PLAN.md 8x): and Q65's in Q65
  auto const p4 = ft4_preset_of (currentFT4Recipe (), ft4Threads());
  auto const p2 = ft2_preset_of (m_ft2Recipe, ft4Threads());
  auto const pm = msk144_preset_of (m_mskAdd);
  auto const pq = q65_preset_of (m_q65Add);
  ui->labelPreset->setAutoFillBackground(true);
  ui->labelPreset->setEnabled(ft8 || ft4 || ft2 || msk || q65);
  if (msk) ui->labelPreset->setText(pm==MSK144Preset::Custom ? QString("Custom") : QString("Preset %1").arg(QChar(msk144_preset_letter(pm))));
  else if (q65) ui->labelPreset->setText(pq==Q65Preset::Custom ? QString("Custom") : QString("Preset %1").arg(QChar(q65_preset_letter(pq))));
  else if (ft2) ui->labelPreset->setText(p2==FT2Preset::Custom ? QString("Custom") : QString("Preset %1").arg(QChar(ft2_preset_letter(p2))));
  else if (ft4) ui->labelPreset->setText(p4==FT4Preset::Custom ? QString("Custom") : QString("Preset %1").arg(QChar(ft4_preset_letter(p4))));
  else ui->labelPreset->setText(p==DecodePreset::Custom ? QString("Custom") : QString("Preset %1").arg(QChar(preset_letter(p))));   // the C of the table is never shown
  auto const c = ft8 ? preset_colour(p) : ft4 ? ft4_preset_colour(p4) : ft2 ? ft2_preset_colour(p2) : msk ? msk144_preset_colour(pm) : q65 ? q65_preset_colour(pq) : nullptr;   // CE3TSK step 5: FT2's tier colours its lamp too
  if (c) {
    QColor const bg(c);
    ui->labelPreset->setStyleSheet(QString("QLabel{color: %1; background: %2; border: 1px solid %3; border-radius: 3px; padding: 1px 4px}")
                                   .arg(bg.lightness() < 140 ? "#ffffff" : "#000000", bg.name(), bg.darker(150).name()));
  } else {
    ui->labelPreset->setStyleSheet("QLabel{border: 1px solid #808080; border-radius: 3px; padding: 1px 4px}");
  }
  QAction* const names[] = {ui->actionFT8PresetDefault, ui->actionFT8PresetMaxEfficiency, ui->actionFT8PresetMaxDecodes, ui->actionFT8PresetPipelineLight,
                            nullptr /* Ensemble: recipe kept, menu entry removed 2026-09-05 */, ui->actionFT8PresetPipeline, ui->actionFT8PresetPipelineFull, ui->actionFT8PresetPipelineRun};
  QAction* const names4[] = {ui->actionFT4PresetFast, ui->actionFT4PresetDefault, ui->actionFT4PresetBestPower,
                             ui->actionFT4PresetRecommended, ui->actionFT4PresetMaxDecodes, ui->actionFT4PresetMaxEffort};
  QAction* const names2[] = {ui->actionFT2PresetFast, ui->actionFT2PresetDefault,
                             ui->actionFT2PresetRecommended, ui->actionFT2PresetMaxEffort};   // CE3TSK step 5
  QAction* const namesM[] = {ui->actionMSK144PresetDefault, ui->actionMSK144PresetBestValue, ui->actionMSK144PresetRecommended,
                             ui->actionMSK144PresetHigh, ui->actionMSK144PresetHigher, ui->actionMSK144PresetMost};   // CE3TSK 2026-12-18
  QAction* const namesQ[] = {ui->actionQ65PresetDefault, ui->actionQ65PresetBestValue, ui->actionQ65PresetRecommended,
                             ui->actionQ65PresetHigh, ui->actionQ65PresetMost};   // CE3TSK 2026-12-27
  /* CE3TSK: the four fallbacks are translated too - every other branch hands over an action's
     text, which the catalogues already carry, so these were the last English left on the lamp.
     "Custom" itself stays the English word in every language: it is what the lamp reads, and the
     lamp's own tooltip quotes it verbatim in all 20 catalogues. */
  /* CE3TSK 2026-12-18: in MSK144 the preset's name and, below it, its additions - the entry's own tooltip */
  QString lampTip {msk ? (pm==MSK144Preset::Custom ? tr("Custom - the MSK144 decoding settings match no preset")
                          : namesM[static_cast<int>(pm)]->text() + '\n' + namesM[static_cast<int>(pm)]->toolTip())
                   : q65 ? (pq==Q65Preset::Custom ? tr("Custom - the Q65 decoding settings match no preset")
                          : namesQ[static_cast<int>(pq)]->text() + '\n' + namesQ[static_cast<int>(pq)]->toolTip())
                   : ft2 ? (p2==FT2Preset::Custom ? tr("Custom - the FT2 RX / TX background controls match no preset") : names2[static_cast<int>(p2)]->text())
                   : ft4 ? (p4==FT4Preset::Custom ? tr("Custom - the FT4 RX / TX background controls match no preset") : names4[static_cast<int>(p4)]->text())
                   : !ft8 ? tr("Decoding preset - greyed in a mode without presets")   // (2026-12-18) not "FT*" any more: MSK144 has presets too
                   : p==DecodePreset::Custom ? tr("Custom - the RX / TX background controls match no preset")
                   : !names[static_cast<int>(p)] ? tr("ensemble - the RX-only recipe of the former Ensemble preset (no menu entry)") : names[static_cast<int>(p)]->text()};
  /* CE3TSK 2026-11-08: and what its right click does (eventFilter ()), where the mode has presets - as on the mode buttons; greyed, the
     right click says No presets and the tooltip says nothing of it, as a mode button without presets */
  if (ft8 || ft4 || ft2 || msk || q65) lampTip += '\n' + tr("Right click: the %1 decoding presets.").arg(m_mode);
  ui->labelPreset->setToolTip(wrap_tooltip(lampTip));
}

// CE3TSK: the decoder label's count: "/D-" while the period's decode runs, "/D" when it is
// done, "/D+N=S|" while the TX background runs (D from the decode, N from the background,
// S their sum), "/D+N=S" when it is done - written tight, with no spaces or brackets, so the
// trailing marker survives the clipping the label suffers at the right edge on Windows
/* CE3TSK: the header line above the decodes is pinned to exactly one text line, so that it
   cannot steal room from the messages. The pin was QFontMetrics(decoded text font).height() -
   the metric of the monospace font alone. But the line is RICH text (the tinted Avg, Lag and
   count), which Qt lays out through QTextDocument, and in Japanese, Chinese and Korean the
   translated "Avg=" and "Lag=" are drawn from a CJK fallback font whose ascent and descent are
   taller than the monospace one. The line box then outgrew its pin and was cut off at the top -
   on screen it looked as though the text had slipped downwards, and only once something was
   decoded, because that is when the tinted figures appear.

   So measure what is actually about to be drawn, in the font it will be drawn in, and give the
   label that height - never less than the plain metric, so nothing shrinks in the Latin
   languages where it was always right. */
void MainWindow::fitDecodeLabels()
{
  QFont const font = m_config.decoded_text_font ();
  int const floor_height = QFontMetrics {font}.height ();
  auto fit = [&font, floor_height] (QLabel * label) {
    QTextDocument doc;
    doc.setDefaultFont (font);
    doc.setDocumentMargin (0);
    QString const text = label->text ();
    if (Qt::mightBeRichText (text)) doc.setHtml (text); else doc.setPlainText (text);
    int const wanted = qMax (floor_height, int (doc.size ().height () + 0.5));
    if (label->maximumHeight () != wanted)
      {
        label->setMinimumHeight (wanted);
        label->setMaximumHeight (wanted);
      }
  };
  fit (ui->decodedTextLabel);
  fit (ui->decodedTextLabel2);
}

void MainWindow::updateDecodeLabel()
{
  // the label is Qt::AutoText, which takes a string for rich text only when it starts with a
  // tag - hence the enclosing span; the other setText sites stay plain
  ui->decodedTextLabel->setTextFormat(Qt::RichText);   // the .ui declares it plain; the other sites set it back
  ui->decodedTextLabel->setText("<span>"+decode_label_prefix_html(m_decodeLabelPrefix)+decode_avg_html(m_decodeAvg, m_useDarkStyle)
                                +decode_label_prefix_html(m_decodeLabelMid)+decode_lag_html(m_decodeLag, m_useDarkStyle)
                                +decode_count_label_html(m_rxPhase, m_bgPhase, m_bgRan, m_nDecodes, m_nDecodesRx, m_useDarkStyle, m_bgCut)+"</span>");
  fitDecodeLabels();   // CE3TSK: the tinted figures make the line taller in CJK
}
void MainWindow::on_actionFT8subpass_toggled(bool checked) { if(checked) m_ft8Sensitivity=2; }
void MainWindow::on_actionFT8EarlyStart_toggled(bool checked) { m_FT8EarlyStart=checked; }
void MainWindow::on_actionFT8WidebandDXCallSearch_toggled(bool checked) { m_FT8WideDxCallSearch=checked; }
void MainWindow::on_actionBypass_text_filters_on_RX_frequency_toggled(bool checked) { m_bypassRxfFilters=checked; }
void MainWindow::on_actionBypass_all_text_filters_toggled(bool checked) { m_bypassAllFilters=checked; ui->bypassButton->setChecked(checked); }
/* CE3TSK 2026-10-23 (TODO.md 3.-190): Misc > Hide clear phantom messages - both windows leave such a line out from the next
   decode on (DisplayText, phantom_decodes::Verdict::clearPhantom ()); only the windows (the operator: "hide it only from the
   GUI"): the sequencer, the UDP clients and ALL.TXT get it as before */
void MainWindow::on_actionHide_clear_phantom_messages_toggled (bool checked)
{
  m_hideClearPhantoms = checked;   // (3.-191) for processMessage (), which draws the line picked whatever it says
  ui->decodedTextBrowser->setHideClearPhantoms (checked);
  ui->decodedTextBrowser2->setHideClearPhantoms (checked);
}
void MainWindow::on_actionEnable_main_window_popup_toggled(bool checked) { m_windowPopup=checked; }
void MainWindow::on_actionAutoErase_toggled(bool checked) { m_autoErase=checked; }
void MainWindow::on_actionEraseWindowsAtBandChange_toggled(bool checked) { m_autoEraseBC=checked; }

void MainWindow::on_actionReport_message_priority_toggled(bool checked)
{
  if(checked && m_maxDistance) { ui->actionMaxDistance->setChecked(false); m_maxDistance=false; }
  m_rprtPriority=checked;
}

void MainWindow::on_actionKeyboard_shortcuts_triggered()
{
  if(!m_shortcuts) {
    QFont font;
    font.setPointSize (10);
    m_shortcuts.reset (new HelpTextWindow {tr ("Keyboard Shortcuts"),
                                               //: Keyboard shortcuts help window contents
                                               tr (R"(<table cellspacing=1>
  <tr><td><b>F1       </b></td><td>JTDX_contest web site</td><td><b>Ctrl+F1  </b></td><td>About JTDX_contest</td></tr>
  <tr><td><b>F2       </b></td><td>Open configuration window</td></tr>
  <tr><td><b>F3       </b></td><td>Display keyboard shortcuts</td></tr>
  <tr><td><b>F4       </b></td><td>Clear DX Call/Grid and Tx messages</td><td><b>Alt+F4   </b></td><td>Exit program</td></tr>
  <tr><td><b>F5       </b></td><td>Display special mouse commands</td></tr>
  <tr><td><b>F6       </b></td><td>Open next file in directory</td><td><b>Shift+F6 </b></td><td>Decode all remaining files in directory</td></tr>
  <tr><td><b>F7       </b></td><td>Open log by assigned in the operating system viewer</td></tr>
  <tr><td><b>F11      </b></td><td>Move Rx frequency down 1 Hz</td><td><b>Ctrl+F11 </b></td><td>Move Rx and Tx frequencies down 1 Hz</td></tr>
  <tr><td><b>F12      </b></td><td>Move Rx frequency up 1 Hz</td><td><b>Ctrl+F12 </b></td><td>Move Rx and Tx frequencies up 1 Hz</td></tr>
  <tr><td><b>Alt+1-6  </b></td><td>Set now transmission to this number on Tab 1</td></tr>
  <tr><td><b>Ctl+1-6  </b></td><td>Set next transmission to this number on Tab 1</td></tr>
  <tr><td><b>Alt+Ctrl+A    </b></td><td>Clear wanted callsign list</td></tr>
  <tr><td><b>Alt+B/C  </b></td><td>Switch to FT8/FT4 mode</td></tr>
  <tr><td><b>Alt+D    </b></td><td>Decode again at QSO frequency</td><td><b>Shift+D  </b></td><td>Full decode (both windows)</td></tr>
  <tr><td><b>Alt+E    </b></td><td>Erase</td></tr>
  <tr><td><b>Alt+F    </b></td><td>Toggle bypass all text filters</td><td><b>Ctrl+F   </b></td><td>Edit the free text message box</td></tr>
  <tr><td><b>Alt+G    </b></td><td>Generate standard messages</td></tr>
  <tr><td><b>Alt+H    </b></td><td>Halt Tx</td></tr>
  <tr><td><b>Ctrl+L   </b></td><td>Lookup callsign in database, generate standard messages</td></tr>
  <tr><td><b>Alt+M    </b></td><td>Monitor</td></tr>
  <tr><td><b>Alt+N    </b></td><td>Enable Tx</td></tr>
  <tr><td><b>Alt+Q    </b></td><td>Log QSO</td></tr>
  <tr><td><b>Alt+S    </b></td><td>Stop monitoring</td></tr>
  <tr><td><b>Alt+T    </b></td><td>Tune</td></tr>
  <tr><td><b>Alt+V    </b></td><td>Save the most recently completed *.wav file</td></tr>
  <tr><td><b>Alt+Z    </b></td><td>Filter, this shortcut is being supported in main UI and widegraph UI</td></tr>
  <tr><td><b>Esc    </b></td><td>Halt Tx</td></tr>
</table>)"), font});
  }
  m_shortcuts->showNormal ();
  m_shortcuts->raise ();
}

void MainWindow::on_actionSpecial_mouse_commands_triggered()
{
  if(!m_mouseCmnds) {
    QFont font;
    font.setPointSize (10);
    m_mouseCmnds.reset (new HelpTextWindow {tr ("Special Mouse Commands"),tr(R"(<table cellpadding=5>
  <tr>
    <th align="right">Click on</th>
    <th align="left">Action</th>
  </tr>
  <tr>
    <td align="right">Waterfall:</td>
    <td>Set Rx frequency.<br/>
        Double-click to set Rx frequency and decode there.<br/>
        Ctrl-click to set Rx and Tx frequencies.<br/>
        Unlocked TX=RX:<br/>
        use left button to set RX frequency<br/>
        use ALT+left button to set RX frequency and switch on Filter<br/>
        use right button to set TX frequency
    </td>
  </tr>
  <tr>
    <td align="right">Decoded text:</td>
    <td>Double-click to copy second callsign to Dx Call,<br/>
        locator to Dx Grid; change Rx and Tx frequencies to<br/>
        decoded signal's frequency; generate standard messages.<br/>
        If first callsign is your own, Tx frequency is not<br/>
        changed unless CTRL is held down when double-clicking.<br/><br/>
        ALT+double-click will also halt Tx if Enable Tx button is active.<br/><br/>
        CTRL+ALT+double-click will only add second callsign from decoded<br/>
        message into wanted callsign list.
    </td>
  </tr>
  <tr>
    <td align="right">Erase button:</td>
    <td>Click right button to erase QSO window.<br/>
        Click left button to erase Band Activity window.<br/>
        Double-click left or right button to erase QSO <br/>
        and Band Activity windows.
    </td>
  </tr>
</table>
)"), font});
  }
  m_mouseCmnds->showNormal ();
  m_mouseCmnds->raise ();
}

void MainWindow::on_DecodeButton_clicked (bool /* checked */)	//Decode request
{
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144's lines come while the period is received, so on the air
     there is nothing left to ask for; a recording that File > Open read is decoded once more */
  if(m_mode=="MSK144") {
    ui->DecodeButton->setChecked (false);
    if(m_diskData && dec_data.params.kin>0) mskPlayRecording ();
    return;
  }
  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, its review): JTTY's receiver reads the audio as it arrives - nothing to ask for
  if(m_mode=="JTTY") { ui->DecodeButton->setChecked (false); return; }
  if(!m_rxDone) { ui->DecodeButton->setChecked (false); return; }
  if(!m_decoderBusy && m_mode != "WSPR-2") {
    dec_data.params.newdat=0;
    dec_data.params.nagain=1;
    m_blankLine=false; // don't insert the separator again
	m_manualDecode=true;
    decode();
  }
}

void MainWindow::freezeDecode(int n)                          //freezeDecode()
{
  if(!m_decoderBusy) {
    if((n%100)==2) on_DecodeButton_clicked (true);
    /* CE3TSK 2026-09-21: not in S-Hound mode. The flag narrows the NEXT decode to +-25 Hz around the RX frequency -
       which there stays on the Fox - so a click after the Fox's decode left the following odd period hearing none
       of the Hounds, and the pool pass counted that period as listened to with all of them absent. A double click
       still decodes the last period again, whole. */
    if (!m_superFoxApplied) dec_data.params.nagainfil=1;
  }
}

void MainWindow::decode()                                       //decode()
{
  // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144 is decoded as it is received, in this process (mskSink ()) -
  // jtdxjt9 is never asked, whoever calls: the Decode button, a key, a click on the waterfall
  if(m_mode=="MSK144") { m_manualDecode=false; return; }
  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): nor for JTTY, whose receiver reads the audio as it arrives (jttyreceiver.h)
  if(m_mode=="JTTY") { m_manualDecode=false; return; }
  if(!m_dataAvailable or m_TRperiod==0.0) { m_manualDecode=false; return; }
  decodeBusy(true); // shall be second line
  m_bgPhase=false;   // CE3TSK: a new period's decode ends any background phase
  if(m_autoErase) ui->decodedTextBrowser->clear();
  if(m_hint && !m_hisCall.isEmpty() && (m_enableTx || m_lasthint)) {
    if(m_curMsgTx.startsWith(m_hisCall+" ")) dec_data.params.nstophint = 0; // DxCall matched to last transmitted message
    m_lasthint=false;
  }
//  printf("%s(%0.1f) Timing decode start: %d\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),dec_data.params.nstophint);
  m_nDecodes = 0;
  m_rxPhase=true; m_bgRan=false; m_nDecodesRx=0;   // CE3TSK: the label counts from here: "/0 -"
  if(m_mode=="FT8") { m_decodeLabelPrefix="UTC     dB   DT "+tr("Freq  ")+" "; m_decodeAvg.clear(); m_decodeLabelMid.clear(); m_decodeLag.clear(); updateDecodeLabel(); }
  m_reply_me = false;
  m_reply_other = false;
  m_reply_CQ73 = false;
  ui->DecodeButton->setChecked (true);
  if(!m_manualDecode) { m_processAuto_done = false; m_callFirst73 = false; }
  m_used_freq = 0;
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65's time is hhmmss at every period - a recording's as its name gives
     it (read_wav_file: hhmmss, or hhmm with nought seconds), a period just received as its start (below). The even
     and the odd periods of a sequence are told apart by it. */
  if(m_diskData && !m_mode.startsWith("FT") && m_mode!="Q65") dec_data.params.nutc=dec_data.params.nutc/100;
  if(dec_data.params.newdat==1) {
    m_msDecStarted=m_jtdxtime->currentMSecsSinceEpoch2();
    m_clockMovedMs=0;   // CE3TSK 2026-10-23 (stationsync.h, the review 2026-10-23, 5): the jumps from here on, left out of its lag
    if(!m_mode.startsWith("FT") && m_mode!="Q65") {
      qint64 ms = m_msDecStarted % 86400000;
      int imin=ms/60000;
      int ihr=imin/60;
      imin=imin % 60;
      if(m_TRperiod>=60.0) imin=imin - (imin % (int(m_TRperiod)/60));
      dec_data.params.nutc=100*ihr + imin;
    }
  }
  if(dec_data.params.newdat==1 && (!m_diskData) && m_mode.startsWith("FT")) {
    qint64 ms=1000.0*(2.0-m_TRperiod);
    QDateTime time=m_jtdxtime->currentDateTimeUtc2().addMSecs(ms);
    int ihr=time.toString("hh").toInt();
    int imin=time.toString("mm").toInt();
    int isec=time.toString("ss").toInt();
    isec=isec - fmod(double(isec),m_TRperiod);
    dec_data.params.nutc=10000*ihr + 100*imin + isec;
  }
  if(dec_data.params.newdat==1 && (!m_diskData) && m_mode=="Q65") {
    dec_data.params.nutc=q65::period_utc (m_jtdxtime->currentDateTimeUtc2 (), m_q65TR);
    m_q65PileupFlag.periodBegins ();   // CE3TSK 2026-12-14 (Q65_PLAN.md 8h): a decode of fresh audio begins - the mark goes, what was sent stays (q65pileup.h)
  }
  /* CE3TSK: is this period the Fox's, to be decoded by the SuperFox receiver? The decoder applies
     the same test to the same nutc (decoder.f90). Known here because two parameters depend on it:
     the search frequency below, and a Sync request, which the SuperFox path cannot serve. */
  m_superFoxSlot = superFoxActive () && (dec_data.params.nutc % 100) % 30 < 15;
  /* CE3TSK: where the receiver looks in this Fox slot. Normally where it last decoded the Fox. But
     (1) a dial move beyond the search tolerance is a QSY to somebody else - nobody decoded yet,
     back to the nominal tone (checked HERE, in the Fox's slot, where the rig is certainly receiving:
     a dial reading taken during a transmission may be the transmit VFO's); and (2) once two of the
     Fox's slots have passed without a decode the search alternates between the nominal tone and
     the last known one, so neither a new Fox on this frequency nor the old one coming out of a
     fade is lost for good. A tracked frequency with no way back was the silent deafness this
     search was built to end. */
  int superFoxSearch = m_superFoxBase;
  if (m_superFoxSlot && m_diskData) superFoxSearch = m_superFoxFreqDisk;   // a replay: its own search, none of the live state
  else if (m_superFoxSlot) {
    if (qAbs (static_cast<qint64> (m_freqNominal) - m_superFoxDial) > superFoxDialTolHz) {
      if (m_config.write_decoded_debug ()) writeToALLTXT ("SuperFox: dial moved, the Fox is to be decoded anew");
      superFoxSearchReset ();
    }
    ++m_superFoxSince;
    /* read AFTER the reset above: taken before it, the first slot after a QSY still searched
       around the Fox that had just been left, and a Fox period was lost (review 3, finding 1) */
    superFoxSearch = (m_superFoxSince > 2 && m_superFoxSince % 2 == 1) ? m_superFoxBase : m_superFoxFreq;
  }

//FT8 block of parameters
  dec_data.params.nQSOProgress = m_QSOProgress;
  dec_data.params.nftx = ui->TxFreqSpinBox->value ();
  if(m_freqNominal < 30000000) dec_data.params.napwid=5; // FT8AP decoding bandwidth for 'mycall hiscall ???' and RRR,RR73,73 messages
  else if(m_freqNominal < 100000000) dec_data.params.napwid=15;
  else dec_data.params.napwid=50;
  dec_data.params.nmt=m_ft8threads;
  dec_data.params.ncandthin=m_ncandthin;
  dec_data.params.ndtcenter=100 * ui->DTCenterSpinBox->value();
  dec_data.params.nft8cycles=m_nFT8Cycles;
  dec_data.params.nft8swlcycles=m_nFT8SWLCycles;
  if(m_houndMode) { dec_data.params.nft8rxfsens=1; } else { dec_data.params.nft8rxfsens=m_nFT8RXfSens; }
  dec_data.params.nft4depth=(m_mode=="FT2") ? m_ft2Recipe.depth : m_nFT4depth;   // CE3TSK step 5
  if(m_ft8Sensitivity==0) dec_data.params.lft8lowth=false;
  else  dec_data.params.lft8lowth=true;
  if(m_ft8Sensitivity==2) dec_data.params.lft8subpass=true;
  else dec_data.params.lft8subpass=false;
  dec_data.params.ltxing=(m_enableTx && (m_jtdxtime->currentMSecsSinceEpoch2()-m_mslastTX) < 26000) ? 1 : 0;
  dec_data.params.lhidetest=(ui->actionHide_FT_contest_messages->isChecked() && !m_bypassAllFilters) ? 1 : 0;
  dec_data.params.lhidetelemetry=(ui->actionHide_telemetry_messages->isChecked() && !m_bypassAllFilters) ? 1 : 0;
  dec_data.params.lhideft8dupes=ui->actionHide_FT8_dupe_messages->isChecked() ? 1 : 0;
  dec_data.params.lhound=m_houndMode ? 1 : 0;
  dec_data.params.nsftol=superFoxActive () ? m_superFoxTol : 0;   // CE3TSK: SuperFox receive - the decoder gates on the even slot itself
  dec_data.params.lhidehash=m_config.hide2ndHash() && !m_bypassAllFilters;
  dec_data.params.lcommonft8b=m_commonFT8b;
  dec_data.params.lmycallstd=m_bMyCallStd; dec_data.params.lhiscallstd=m_bHisCallStd;
  dec_data.params.lapmyc=m_lapmyc;
  dec_data.params.lmodechanged=m_modeChanged ? 1 : 0; m_modeChanged=false;
  dec_data.params.lbandchanged=m_bandChanged ? 1 : 0; m_bandChanged=false;
  dec_data.params.lmultinst=m_multInst ? 1 : 0;
  dec_data.params.lskiptx1=m_skipTx1 ? 1 : 0;
  dec_data.params.nlasttx=m_nlasttx;
  /* CE3TSK: not in the Fox's slot - the forced sync search is part of the FT8 decode, which does
     not run there. The request stays pending (the button stays checked, see <DecodeFinished>) and
     is served by the next FT8 period, 15 s later; it used to be consumed with a stale average. */
  dec_data.params.lforcesync=ui->syncButton->isChecked() && m_mode=="FT8" && !m_superFoxSlot;
  dec_data.params.learlystart=ft8EarlyStartInEffect () ? 1 : 0;   // CE3TSK: a replayed file is cut to 48 blocks by this flag (jt9a.f90)
  dec_data.params.lft8deeposd=m_ft8DeepOSD ? 1 : 0;   // CE3TSK: OSD order 2 for every candidate
  dec_data.params.lft8twopass=m_ft8TwoSlicings ? 1 : 0;   // CE3TSK: second slicing pass
  dec_data.params.lft8altpass=m_ft8AltPass ? 1 : 0;   // CE3TSK: alternate-approach pass
  dec_data.params.lft8nn=(m_ft8Neural && !m_decodeParked) ? 1 : 0;   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network
  /* CE3TSK step 5: FT2 shares every one of these fields with FT4 - it is the same decoder - but
     carries its OWN values, so the recipe that fills them is the active mode's. */
  FT4Recipe const fr = (m_mode=="FT2") ? m_ft2Recipe : currentFT4Recipe();
  dec_data.params.lft4altpass=fr.alt ? 1 : 0;   // CE3TSK: FT4 expert
  dec_data.params.lft4deeposd=fr.deeposd ? 1 : 0;   // CE3TSK item 58
  dec_data.params.nft4bgensemble=ft4_bg_effort_members(fr.bg, ft4Threads());   // CE3TSK items 59/73: the target, auto resolved here
  dec_data.params.nft4bgeffort=(ft4_family (m_mode) && fr.bgon) ? 1 : 0;   // CE3TSK item 78: the switch, sent as FT8's nft8bgeffort is - it alone decides whether the phase runs
  dec_data.params.nft4bgdepth=fr.bgdepth;   // CE3TSK item 69
  dec_data.params.lft4bgdeeposd=fr.bgdeeposd ? 1 : 0;
  dec_data.params.lft4bgaltpass=fr.bgalt ? 1 : 0;
  dec_data.params.lft4bgtwopass=fr.bgtwopass ? 1 : 0;
  dec_data.params.lft4bgresidual=fr.bgresidual ? 1 : 0;   // CE3TSK item 72
  dec_data.params.nft4sens=fr.sens;
  dec_data.params.nft4bgsens=fr.bgsens;   // CE3TSK item 73
  dec_data.params.nft4rxfsens=fr.rxf;   // CE3TSK item 75
  dec_data.params.nft4bgrxfsens=fr.bgrxf;
  dec_data.params.nft4ensemble=ft4_effort_members(fr.members, ft4Threads());   // item 73
  dec_data.params.lft4twopass=fr.twopass;
  dec_data.params.lft4nn=((m_mode=="FT2") ? m_ft2Neural : m_ft4Neural) ? 1 : 0;   // CE3TSK 2026-12-31 (TODO.md 3.-448): the neural network, no part of the recipe
  dec_data.params.nft8ensemble=ensemble_effort_members(m_ft8EnsembleEffort, effective_ft8_threads(m_ft8threads, QThread::idealThreadCount()));   // CE3TSK (P8: budget auto passes -2 through)
  /* CE3TSK: FT2 has a 0.58 s reply deadline, so FT8's 2.7 s budget would never bite; until FT2
     gets its own setting (step 5 of the port) it uses the same 5 tenths file mode gives it. */
  dec_data.params.nrxbudget=(m_mode=="FT4") ? m_ft4RXBudget : (m_mode=="FT2") ? m_ft2RXBudget : m_ft8RXBudget;   // CE3TSK P8; item 80: FT4's own budget, step 5: FT2's own
  dec_data.params.nft8bgeffort=(m_mode=="FT8" && m_bgEnabled) ? 1 : 0;   // CE3TSK: the TX background phase (pipeline ensemble)
  dec_data.params.nbgmargin=(m_mode=="FT4") ? m_ft4BgMargin : (m_mode=="FT2") ? m_ft2BgMargin : m_ft8BackgroundMargin;   // item 80: FT4's own margin, step 5: FT2's own
  {   // CE3TSK P7: two periods of background when TX is enabled and the coming period is ours
    int const thisPeriod = period_index_of_trigger (0.001 * (m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000), m_TRperiod);
    bool const bgmode = (m_mode=="FT8" && m_bgEnabled) || (m_mode=="FT4" && m_ft4BgEnabled)
                        || (m_mode=="FT2" && m_ft2Recipe.bgon);   // item 80: the two-period window reaches FT4's background too; step 5: FT2's
    dec_data.params.nbgbudget = background_budget_tenths (m_enableTx && !m_diskData && bgmode, tx_period_next (m_txFirst, thisPeriod), m_TRperiod,
                                                          m_diskData && bgmode);   // a replay gets the full window: the whole unit list, 100 on the benchmark
  }
  dec_data.params.lbgswl=m_bgSWL; dec_data.params.nft8bgcycles=m_nBgCycles; dec_data.params.nft8bgswlcycles=m_nBgSWLCycles;
  dec_data.params.lbglowth=(m_bgSensitivity>=1); dec_data.params.lbgsubpass=(m_bgSensitivity>=2); dec_data.params.nft8bgrxfsens=m_bgRXfSens;
  dec_data.params.lbgdeeposd=m_bgDeepOSD; dec_data.params.lbgtwopass=m_bgTwoSlicings; dec_data.params.lbgaltpass=m_bgAltPass;
  dec_data.params.nft8bgensemble=m_bgEnsembleEffort;
  dec_data.params.nft8bgclassic=m_bgClassic;   // P9

  dec_data.params.nsecbandchanged=m_nsecBandChanged; m_nsecBandChanged=0;
  dec_data.params.nswl=m_swl ? 1 : 0;
  dec_data.params.nfilter=m_filter ? 1 : 0;
  dec_data.params.nagcc=m_agcc ? 1 : 0;
  dec_data.params.nhint=m_hint ? 1 : 0;
  dec_data.params.ndelay=m_delay;
  /* CE3TSK: in the Fox's slot the receiver searches around ITS OWN frequency, not around the RX
     box. RX is moved by a dozen ordinary actions - a double click on any decode, clearing the DX
     call after every logged QSO, the Tx=Rx lock, the bump keys - and each of them would have left
     the Fox undecoded from then on, silently. m_superFoxFreq starts at the Fox's nominal lowest
     tone (ini SuperFoxFreq, 750) and then follows what the receiver reports, so a drifting Fox is
     kept; the odd slots still decode FT8 around the RX box as always. */
  dec_data.params.nfqso=m_superFoxSlot ? superFoxSearch : m_wideGraph->rxFreq();
  dec_data.params.ndepth=m_ndepth;
  dec_data.params.nranera=m_config.ntrials();
  dec_data.params.ntrials10=m_config.ntrials10();
  dec_data.params.ntrialsrxf10=m_config.ntrialsrxf10();
  dec_data.params.nprepass=m_config.npreampass();
  dec_data.params.naggressive=m_config.aggressive();
  dec_data.params.nharmonicsdepth=m_config.harmonicsdepth();
  dec_data.params.ntopfreq65=m_config.ntopfreq65();
  dec_data.params.nsdecatt=m_config.nsingdecatt();
  dec_data.params.fmaskact=m_config.fmaskact();
  dec_data.params.ndiskdat=0;
  if(m_diskData) dec_data.params.ndiskdat=1;
  decode_range (m_mode.startsWith ("FT"), m_decodeBandwidth, m_wideGraph->nStartFreq (), m_wideGraph->Fmax (),   // CE3TSK
               dec_data.params.nfa, dec_data.params.nfb);
  dec_data.params.nfSplit=m_wideGraph->Fmin();
  dec_data.params.ntol=50; // this value is not being used 
  if(m_mode=="JT9+JT65") {
    dec_data.params.ntol=20;
  }
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Q65's settings (lib/q65/q65_program.f90 reads them; commons.h names
     WSJT-X's fields). "A priori for CQ alone" is WSJT-X's rule: nothing was sent for five minutes, so nobody is
     answering us - and never for a recording. Clear Avg is asked once: the decode that carries it has it. */
  if(m_mode=="Q65") {
    dec_data.params.ntol=m_q65FTol;
    dec_data.params.nq65submode=m_q65Submode;
    dec_data.params.nq65maxdrift=m_q65MaxDrift;
    dec_data.params.nq65depth=q65_depth_in_force (m_q65Add, m_q65Depth);   // (2026-12-29) Deep but for the default preset
    dec_data.params.lq65average=m_q65Averaging;
    dec_data.params.lq65autoclear=m_q65AutoClear;
    dec_data.params.lq65single=m_q65Single;
    dec_data.params.lq65eme=m_q65Eme;
    dec_data.params.lq65cqonly=!m_diskData && m_q65LastTx.secsTo (m_jtdxtime->currentDateTimeUtc2 ()) > 300;
    dec_data.params.lq65clearavg=m_q65ClearAvg;
    m_q65ClearAvg=false;
    dec_data.params.nq65threads=m_q65Threads;   // (2026-12-03) Decode > Q65 decoding > Threads
    dec_data.params.lq65pileup=q65Pileup ();    // (2026-12-14, Q65_PLAN.md 8h) Decode > Q65 decoding > Pileup
    dec_data.params.lq65fast=m_q65Fast;         // (2026-12-27) [Common] Q65Fast: the fast routines, on unless the ini says false
    dec_data.params.nq65add=m_q65Add;           // (2026-12-27, Q65_PLAN.md 8x) Decode > Q65 decoding > Presets: the additions
  }
  if(dec_data.params.nutc < m_nutc0) m_RxLog = 1;       //Date and Time to all.txt
  m_nutc0=dec_data.params.nutc;

  if(m_modeTx=="JT65") { dec_data.params.ntxmode=65; }
  else if(m_modeTx=="JT9") { dec_data.params.ntxmode=9; }
  
  if(m_mode=="FT8") dec_data.params.nmode=8;
  else if(m_mode=="FT4") dec_data.params.nmode=4;
  /* CE3TSK: FT2 rides the FT4 decoder - nmode 52 tells decoder.f90 to stretch the period x2 and
     halve the frequency limits. It carries FT2's settings in FT4's own parameter fields, which is
     why the shared block did not have to grow; the two modes never decode at the same time. */
  else if(m_mode=="FT2") dec_data.params.nmode=52;
  else if(m_mode=="Q65") dec_data.params.nmode=66;   // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): lib/q65/q65_program.f90
  else if(m_mode=="JT9+JT65") dec_data.params.nmode=9+65;
  else if(m_mode=="JT9") dec_data.params.nmode=9;
  else if(m_mode=="JT65") dec_data.params.nmode=65;
  else if(m_mode=="T10") {
    dec_data.params.nmode=10;
    dec_data.params.ntxmode=10;
    dec_data.params.ntol=20; }
  
  dec_data.params.ntrperiod=int(m_TRperiod);
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): the Q65 request in ALL.TXT (debug), in the words of the decoder's file
     mode - "jtdxjt9 --q65" with these options and the period's recording prints the lines this decode gives
     (tools/ui-check/q65rx.sh does exactly that) */
  if(m_mode=="Q65" && m_config.write_decoded_debug())
    writeToALLTXT (QString {"Q65 decode: -p %1 -b %2 -d %3 -f %4 -i %5 -L %6 -H %7 -0 qso=%8,drift=%9,eme=%10%11%12%13%14%15 utc=%16 kin=%17"}
                   .arg (int (m_TRperiod)).arg (q65::submode_letter (dec_data.params.nq65submode))
                   .arg (dec_data.params.nq65depth + (dec_data.params.lq65average ? 16 : 0) + (dec_data.params.lq65autoclear ? 128 : 0))
                   .arg (dec_data.params.nfqso).arg (dec_data.params.ntol).arg (dec_data.params.nfa).arg (qMin (dec_data.params.nfb, 5000))
                   .arg (dec_data.params.nQSOProgress).arg (dec_data.params.nq65maxdrift).arg (dec_data.params.lq65eme ? 1 : 0)
                   .arg (dec_data.params.lq65single ? ",single" : "").arg (dec_data.params.lq65cqonly ? ",cqonly" : "")
                   .arg (dec_data.params.lq65pileup ? ",contest=1,pileup" : "")   // (2026-12-14) Pileup: the NA VHF number and the bit
                   .arg (dec_data.params.newdat ? "" : ",again").arg (q65::threads_keys (dec_data.params.nq65threads, dec_data.params.lq65pileup, dec_data.params.lq65fast, dec_data.params.nq65add))
                   .arg (dec_data.params.nutc, 6, 10, QChar {'0'}).arg (dec_data.params.kin));

//  strncpy(dec_data.params.datetime, m_dateTime.toLatin1(), 20);
  strncpy(dec_data.params.mycall, (m_config.my_callsign()+"            ").toLatin1(),12);
  strncpy(dec_data.params.mybcall, (Radio::base_callsign(m_config.my_callsign())+"            ").toLatin1(),12);
//  strncpy(dec_data.params.mygrid, (m_config.my_grid()+"      ").toLatin1(),6);
  QString hisCall=m_hisCall;
  QString hisGrid=m_hisGrid;
  strncpy(dec_data.params.hiscall,(hisCall+"            ").toLatin1(),12);
  if(hisCall.length()<3) { hisCall.clear(); strncpy(dec_data.params.hisbcall,(hisCall+"            ").toLatin1(),12); }
  else strncpy(dec_data.params.hisbcall,(Radio::base_callsign(hisCall)+"            ").toLatin1(),12);
  strncpy(dec_data.params.hisgrid,(hisGrid+"      ").toLatin1(),6);

  if(!hisCall.isEmpty() && !m_enableTx && hisCall != m_lastloggedcall) dec_data.params.lenabledxcsearch=true;
  else dec_data.params.lenabledxcsearch=false;
  dec_data.params.lwidedxcsearch=m_FT8WideDxCallSearch ? 1 : 0; 

  //newdat=1  ==> this is new data, must do the big FFT
  //nagain=1  ==> decode only at fQSO +/- Tol

  char *to = (char*)mem_jtdxjt9->data();
  char *from = (char*) dec_data.ss;
  int size=sizeof(struct dec_data);
  if(dec_data.params.newdat==0) {
    int noffset {offsetof (struct dec_data, params.nutc)};
    to += noffset;
    from += noffset;
    size -= noffset;
  }
  /* CE3TSK: number this request before it is published. The decoder serves by number, so a
     request cannot be lost the way the .lock edge could be (commons.h, ndecreq). Incremented
     here, with the data already staged and the lock still in place, so the value and the audio
     reach the decoder together. */
  ++dec_data.params.ndecreq;
  /* CE3TSK 2026-10-12: what the record of deleted decodes must know of this decode (deletedlog.h) */
  m_deletedRecord.decodeBegins (1 == dec_data.params.newdat, m_diskData, static_cast<qint64> (m_freqNominal));
  /* CE3TSK 2026-10-20: and the dial and mode its lines are of (decodeorigin.h) */
  m_decodeOrigin = decode_origin::at_begin (m_decodeOrigin, 1 == dec_data.params.newdat, static_cast<qint64> (m_freqNominal), m_mode);
  /* (TODO.md 3.-250's review) whether its lines are of a recording, as its dial and mode (a decode of the same data again
     keeps it); and the air the waterfall shows now for the CQ calls on it - the dial of now, also when it was reported
     with the PTT up and the Wide Graph was never told (handle_transceiver_update () tells it only with the PTT down) */
  if (1 == dec_data.params.newdat) m_decodeReplay = m_diskData;
  m_wideGraph->setCqOrigin (static_cast<qint64> (m_freqNominal), m_mode, m_diskData);
  /* CE3TSK 2026-10-23 (stationsync.h): the clock offset this period was received under - its lines' DTs are measured
     against it (a decode of the same data again keeps it) */
  if (1 == dec_data.params.newdat) m_decodeClockOffset = m_jtdxtime->GetOffset ();
  memcpy(to, from, qMin(mem_jtdxjt9->size(), size));
  /* then a decode's start, the safe moment for a pending jump: the period's audio is the decoder's copy now, a jump back
     cannot reach our transmission, and a jump forward up to the period's end leaves the next period's buffer whole */
  if (1 == dec_data.params.newdat && !m_diskData)
    {
      // (the review 2026-10-23, 2, 3) the period this decode was due for, also when it starts late, past the period's
      // end - and the offset that period was received under, for its lines that come after the next decode began
      m_handedPeriod = station_sync::handed_period (m_jtdxtime->currentMSecsSinceEpoch2 (), m_TRperiod);
      m_periodOffsets.set (m_handedPeriod, m_decodeClockOffset);
      stationSyncMoment ();
    }
  QFile {m_config.temp_dir ().absoluteFilePath (".bgabort")}.remove ();   // CE3TSK: a fresh decode clears any context-change abort
  QFile {m_config.temp_dir ().absoluteFilePath (".lock")}.remove (); // Allow jtdxjt9 to start
  if(m_config.write_decoded_debug()) {
    QString swl{""}, cycles{""};
    if(m_mode=="FT8") {
      if(m_swl) cycles = "SWL On, cycles: " + QString::number(m_nFT8SWLCycles);
      else cycles = "SWL Off, cycles: " + QString::number(m_nFT8Cycles);
    }
    else swl = (m_swl ? "SWL On " : "SWL Off ");
    writeToALLTXT("Decoder started " + swl + cycles);
  }
  m_msDecoderStarted = m_jtdxtime->currentMSecsSinceEpoch2();   // CE3TSK: the recovery watchdog's clock
}

void MainWindow::process_Auto()
{
  /* CE3TSK: contest - stations that answer the exchange with a signal report are not in the
     contest (contestReportAbort). Take them out of the QSO history before anything looks at
     it: autoseq() picks one station per pass and is disarmed by that pick, so discarding an
     unwanted choice afterwards would waste the whole period. Keeping them out of the list
     means the caller behind them is answered in this period. */
  if (m_contest.rejectsReports)
    {
      qint64 const nowms = m_jtdxtime->currentMSecsSinceEpoch2 ();
      m_contestIgnore.prune (nowms);
      for (auto const& skipped : m_contestIgnore.calls (nowms)) m_qsoHistory.forget (skipped);
    }
  int count = 0;
  int prio = 0;
  bool counters = true;
  bool counters2 = true;
  bool qsoJustFinished = false; /* CE3TSK: set when the post-QSO hook dealt with this pass */
  autoseq_step::Run73 run73 = autoseq_step::Run73::None;   /* CE3TSK 2026-12-13: Q65's closing 73 sent again, see below */
  m_status = QsoHistory::NONE;
  QString hisCall = m_hisCall;
  QString rpt = m_rpt;
  QString grid = m_hisGrid;
  QString mode = "";
  unsigned time = 0;
  int rx = ui->RxFreqSpinBox->value ();
  int tx = ui->TxFreqSpinBox->value ();
  QStringList StrStatus = {"NONE","RFIN","RCQ","SCQ","RCALL","SCALL","RREPORT","SREPORT","RRREPORT","SRREPORT","RRR","SRR","RRR73","SRR73","R73","S73","FIN"};
  if (!hisCall.isEmpty ()) {
    if (m_houndMode) count = -1; //marker for changing status to FIN when status is RRR73
    m_status = m_qsoHistory.autoseq(hisCall,grid,rpt,rx,tx,time,count,prio,mode);
    if (m_transmitting) count -=1;
    if(m_config.write_decoded_debug()) {
      QString StrDirection = "";
      if(m_status == QsoHistory::FIN) StrDirection = " auto sequence is finished;";
      else if(m_status == QsoHistory::NONE) StrDirection = " auto sequence is not started;";
      writeToALLTXT("hisCall:" + hisCall + " time:" + QString::number(time) + " autoseq: " + StrDirection + " status: " + StrStatus[m_status] + " count: " + QString::number(count)+ " prio: " + QString::number(prio));
    }
    /* CE3TSK 2026-12-13 (Q65_PLAN.md 8g, TODO.md 3.-383): in Q65, with Decode > Q65 decoding > Repeat 73, the 73 that
       answers his RRR or RR73 goes out again in our periods that follow, to the Settings' count - a station that
       averages may read it only from several. The decision is autoseq_step::run_of_73 () (autoseqstep.h,
       test_autoseqstep); a period or sub-mode changed meanwhile (q65Apply ()) ends a run, and the mark of that is
       taken off here once his entry stands below the QSO's end again. */
    if (m_status != QsoHistory::S73 && m_status != QsoHistory::FIN) m_q65RunBroken = false;
    {
      autoseq_step::Run73Inputs run;
      run.on = m_q65Repeat73; run.q65 = m_mode == "Q65"; run.hound = m_houndMode; run.enableTx = m_enableTx; run.broken = m_q65RunBroken;
      run.countOn = m_config.sentRR7373Count (); run.limit = m_config.nSentRR7373Counter ();
      run.status = m_status; run.lastSent = m_qsoHistory.lastSent (hisCall); run.lastHeard = m_qsoHistory.lastHeard (hisCall); run.count = count;
      run73 = autoseq_step::run_of_73 (run);
      if (run73 == autoseq_step::Run73::Again && m_config.write_decoded_debug ())
        writeToALLTXT (QString {"Q65: 73 to %1 again, %2 of %3"}.arg (hisCall).arg (count + 1).arg (run.limit));
    }
    /* CE3TSK 2026-10-17: the decisions of this chain are autoseq_step::hound () and autoseq_step::release ()
       (autoseqstep.h, test_autoseqstep); what is left here carries them out. */
    if (m_houndMode ) { //WSJT-X Fox will drop QSO if R+Report from Hound is not decoded after three attempts 
      auto const step = autoseq_step::hound (m_status, count, m_houndTXfreqJumps, rx);
      if (step.drop) {
          haltTx("DX QSO failed after three TX of R+REPORT message ");
          count = m_qsoHistory.reset_count(hisCall,QsoHistory::RCQ);
          ui->TxFreqSpinBox->setValue (m_lastCallingFreq);
          m_status = QsoHistory::RCQ;
      } else if (step.txFreq >= 0) ui->TxFreqSpinBox->setValue (step.txFreq);
    } else if (run73 == autoseq_step::Run73::Again) {
      /* CE3TSK 2026-12-13: the 73 goes out again - neither the post-QSO hook nor a rule below lets him go while the
         run lasts, and autoseq_step::reply () leaves the message and the transmitter as they are */
    } else if ((qsoJustFinished = afterQsoFinished (hisCall, grid, rpt, prio, count, counters, StrStatus))) {
      /* CE3TSK: the post-QSO hook dealt with this pass. A policy that does nothing returns
         false here and the chain below continues exactly as it would have. */
    } else {
      autoseq_step::Worked w;
      w.status = m_status;
      w.count = count;
      w.prio = prio;
      w.singleshot = m_singleshot;
      w.autolog = m_config.autolog();
      w.loggedHim = m_lastloggedcall == m_hisCall;
      w.lockTxFreq = m_lockTxFreq;
      w.rx = rx;
      w.tx = tx;
      w.txFreq = ui->TxFreqSpinBox->value ();
      w.guardFreq = m_nguardfreq;
      w.skipTx1 = m_skipTx1;
      w.strictdirCQ = m_strictdirCQ;
      w.finishesQsoFirst = m_contest.finishesQsoFirst;
      w.run73Over = run73 == autoseq_step::Run73::Over;   // CE3TSK 2026-12-13: the count is spent - the QSO ends as behind a single 73
      w.replyOther = replyOtherOverridesCounters ();
      w.answerCQCount = m_config.answerCQCount();          w.answerCQCounter = m_config.nAnswerCQCounter();
      w.answerInCallCount = m_config.answerInCallCount();  w.answerInCallCounter = m_config.nAnswerInCallCounter();
      w.sentRReportCount = m_config.sentRReportCount();    w.sentRReportCounter = m_config.nSentRReportCounter();
      w.sentRR7373Count = m_config.sentRR7373Count();      w.sentRR7373Counter = m_config.nSentRR7373Counter();
      auto const r = autoseq_step::release (w);
      if (r.rule != autoseq_step::Rule::None) {
        waitCallGivenUp (r.reason);   // CE3TSK 2026-10-21 (3.-180): Wait and Call calling him stops first - no CQ
        clearDX (r.reason);
        if (r.armCounter) m_counter = m_config.nAnswerCQCounter();
        if (r.callList) m_qsoHistory.calllist(hisCall,rpt.toInt(),time);
        if (r.resetCount) count = m_qsoHistory.reset_count(hisCall);
        hisCall = m_hisCall;
        grid = m_hisGrid;
        m_status = QsoHistory::NONE;
        if (r.counters2Off) counters2 = false;
        if (r.countersOff) counters = false;
        if (autoseq_step::wait_for_decode_end (m_contest.finishesQsoFirst, m_passOnDecodeLine)) { m_processAuto_done = false; return; }
      }
    }
  }
  if (hisCall.isEmpty () && counters && !m_houndMode && m_callMode!=0) {
    /* CE3TSK 2026-10-17: the flag word is autoseq_step::pick_flags () (autoseqstep.h, test_autoseqstep):
       time 1, the highest priority, evaluates the responses to our CQ first, then searches the decoded CQs;
       time 0 evaluates the responses to CQ only. */
    /* CE3TSK: newGridUserChoice() not newGrid(): a contest forces grid highlighting on, and
       reading the forced value here would make autoselect behave as if wanted-criteria had
       been set when the operator set none, quietly refusing worked-before stations. */
    /* CE3TSK 2026-10-03: one answer to "is any new-one tier chosen" (Configuration::anyNewTierChosen) - the new US state
       counts, and so do the zones, which this copy had left out: a zone-only profile answered worked-before stations */
    autoseq_step::PickInputs in;
    in.msDecStarted = m_msDecStarted;
    in.trPeriod = m_TRperiod;
    in.callPrioCQ = m_callPrioCQ;
    in.humanChoosesPartner = m_contest.humanChoosesPartner;   // CE3TSK 2026-11-03 (TODO.md 3.-222): rule XI.12, no search through CQ messages in a contest
    in.lockTxFreq = m_lockTxFreq;
    in.counters2 = counters2;
    in.counter = m_counter;
    in.txFirst = m_txFirst;
    in.anyNewTierChosen = m_config.anyNewTierChosen ();
    in.answerWorkedB4 = m_answerWorkedB4;
    in.callWorkedB4 = m_callWorkedB4;
    in.callHigherNewCall = m_callHigherNewCall;
    in.rprtPriority = m_rprtPriority;
    in.maxDistance = m_maxDistance;
    auto const flags = autoseq_step::pick_flags (in);
    time = flags.time;
    m_counter = flags.counter;
    m_status = m_qsoHistory.autoseq(hisCall,grid,rpt,rx,tx,time,count,prio,mode);
    if(m_config.write_decoded_debug()) {
      QString StrDirection = "";
      if(m_status == QsoHistory::FIN) StrDirection = " auto sequence is finished;";
      else if(m_status == QsoHistory::NONE) StrDirection = " auto sequence is not started;";
      QString StrPriority = "";
      if (!hisCall.isEmpty ()) {
        /* CE3TSK 2026-10-03: by the named levels (priorities.h) */
        namespace dp = decode_priority;
        if (m_contest.prefixCountryMultipliers && prio >= dp::ContestCountry) StrPriority = " New DXCC on band ";   /* (TODO.md 3.-232) */
        else if (m_contest.prefixCountryMultipliers && prio >= dp::ContestPrefix) StrPriority = " New prefix on band ";
        else if (prio >= dp::NewField && m_contest.countryMultipliers) StrPriority = " New multiplier ";   /* (2026-12-29) the DMC WW FT8: a square, a country or a DMC station */
        else if (prio >= dp::NewField && m_contest.squareMultipliers) StrPriority = " New Grid Square ";   /* (2026-12-15) the 160m FT8's multiplier */
        else if (prio >= dp::NewField && (m_contest.fieldMultipliers || !m_contest.running)) StrPriority = " New Grid Field "; /* CE3TSK: WW Digi multiplier; ARRL Digi's points go past it */
        /* (2026-12-15) where a point is a kilometre, the rank's step (contest_rank_points ()), not the points */
        else if (prio > dp::ContestPointsBase + 1) StrPriority = QString {" Contest points %1 "}.arg ((prio - dp::ContestPointsBase) / 2);
        else if (prio >= dp::NewCQZBand) StrPriority = " New CQZ ";
        else if (prio >= dp::NewITUZBand) StrPriority = " New ITUZ ";
        else if (prio >= dp::NewDXCCBand) StrPriority = " New DXCC ";
        else if (prio == dp::WantedCall ||  prio == dp::WantedCallOld) StrPriority = " Wanted Call ";
        else if (prio == dp::WantedPrefix ||  prio == dp::WantedPrefixOld) StrPriority = " Wanted Prefix ";
        else if (prio == dp::WantedCountry ||  prio == dp::WantedCountryOld) StrPriority = " Wanted Country ";
        else if (prio >= dp::NewStateBand) StrPriority = " New US State ";
        if (m_status > QsoHistory::RREPORT) StrPriority += " Resume interrupted QSO ";
      }
      writeToALLTXT("hisCall:" + hisCall + "mode:" + mode + StrPriority + " time:" + QString::number(time) +  " autoselect: " + StrDirection + " status: " + StrStatus[m_status] + " count: " + QString::number(count)+ " prio: " + QString::number(prio));
    }
    beforeAutoselectPick (hisCall);   /* CE3TSK: the policy may reject this candidate */
    /* CE3TSK: contest - and never pick a station that answers the exchange with a signal
       report; he is not in the contest (contestReportAbort), five minute window */
    if (!hisCall.isEmpty () && m_contest.rejectsReports
        && m_contestIgnore.has (Radio::base_callsign (hisCall), m_jtdxtime->currentMSecsSinceEpoch2 ())) {
      if(m_config.write_decoded_debug()) writeToALLTXT("contest: " + hisCall + " skipped, he answers with a signal report");
      hisCall.clear ();
      m_status = QsoHistory::NONE;
    }
    afterAutoselectPick (qsoJustFinished, hisCall, rx, prio, StrStatus);   /* CE3TSK */
    if (!hisCall.isEmpty ()) {
      if (m_callToClipboard) clipboard->setText(hisCall);
      ui->dxCallEntry->setText(hisCall);
      if(m_mode=="JT9+JT65" && m_modeTx != mode) {
      m_modeTx = mode;
      if (m_modeTx == "JT9") ui->pbTxMode->setText("Tx JT9  @");
      else ui->pbTxMode->setText("Tx JT65  #");
      m_wideGraph->setModeTx(m_modeTx);
      ui->TxFreqSpinBox->setValue (rx);
      }
      if (!rpt.isEmpty () && rpt == m_rpt) m_rpt = "-60";
    } else  if (m_transmittedQSOProgress != CALLING){
        on_txb6_clicked();
        if(messageTab ()==1) ui->genMsg->setText(ui->tx6->text());
    }
  }
//  printf("%s(%0.1f) process_Auto: %s,%s,%s,%s,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),m_hisCall.toStdString().c_str(),hisCall.toStdString().c_str(),m_lastloggedcall.toStdString().c_str(),mode.toStdString().c_str(),m_status,prio,ui->TxFreqSpinBox->value (),m_used_freq,m_callMode,m_callPrioCQ,m_reply_other,m_reply_me,counters2);

  if (rx > 0 && rx != ui->RxFreqSpinBox->value ()) ui->RxFreqSpinBox->setValue (rx);
  //if (tx > 0 && tx != ui->TxFreqSpinBox->value ()) ui->TxFreqSpinBox->setValue (tx);
  if (m_status > QsoHistory::NONE){
    if(!grid.isEmpty() && m_hisGrid.left(4) != grid) {
       ui->dxGridEntry->setText(grid);
    }
    if (time < 86400 && m_status < QsoHistory::R73) {
      m_dateTimeQSOOn = m_jtdxtime->currentDateTimeUtc2();
      m_dateTimeQSOOn.setTime(QTime::fromMSecsSinceStartOfDay(time*1000));
      if (m_jtdxtime->currentDateTimeUtc2() < m_dateTimeQSOOn) m_dateTimeQSOOn = m_dateTimeQSOOn.addSecs(-86400);
    }
    /* CE3TSK: WW Digi contest - rpt carries the 4 character grid exchange. Pushing it into
       the report spin box would set the report to 0, toInt() of a grid is 0 (autoseq_step::new_report). */
    if (autoseq_step::new_report (rpt, m_rpt, m_contest.gridExchange)) {
      ui->rptSpinBox->setValue(rpt.toInt());
      m_status = autoseq_step::after_new_report (m_status, m_skipTx1, m_houndMode);
      genStdMsgs(rpt);
    }
    /* CE3TSK 2026-10-17: which message answers the step and when the transmitter stops is autoseq_step::reply ()
       (autoseqstep.h, test_autoseqstep); this carries it out, in the order the cases had. */
    autoseq_step::ReplyInputs in;
    in.status = m_status;
    in.skipTx1 = m_skipTx1;
    in.hound = m_houndMode;
    in.gridExchange = m_contest.gridExchange;
    /* CE3TSK 2026-11-03 (TODO.md 3.-224): his grid heard on the air, or in the box unless that is CALL3.TXT's - a box that reads the
       same as what he has since sent stays marked (on_dxGridEntry_textChanged ()), so what he sent is asked for as well */
    QString heardGrid;
    m_qsoHistory.status (m_hisCall, heardGrid);
    in.hisGridKnown = !heardGrid.isEmpty () || !contest_report::exchange_grid (m_hisGrid, m_hisGridFromCall3, m_contest.running).isEmpty ();
    in.enableTx = m_enableTx;
    in.autoseq = m_autoseq;
    in.callMode = m_callMode;
    in.autofilter = m_autofilter;
    in.filterOn = m_filter;
    in.singleshot = m_singleshot;
    in.autolog = m_config.autolog();
    in.loggedHim = m_lastloggedcall == m_hisCall;
    if (m_status == QsoHistory::RRR73 && m_houndMode) {
      auto curtime=m_jtdxtime->currentDateTimeUtc2();
      in.houndLogDue = autoseq_step::hound_log_due (in.loggedHim, curtime.toMSecsSinceEpoch()-m_lastloggedtime.toMSecsSinceEpoch(), m_TRperiod);
    }
    in.txActive = m_enableTx || m_transmitting || m_btxok || g_iptt==1;
    in.again73 = run73 == autoseq_step::Run73::Again;   // CE3TSK 2026-12-13
    auto const step = autoseq_step::reply (in);
    if (step.watchdogReset) txwatchdog (false);
    if (step.autoFilter && step.filterFirst) autoFilter (true);
    /* CE3TSK 2026-10-18 (3.-135, the review 3.-124 item 6): the button, and on the second tab its message into the
       generated one - one switch (step.tx is 0..5; a Tx button leaves the tab alone, test/autoseq_wiring.sh) */
    bool const tab2 = messageTab ()==1;
    switch (step.tx) {
      case 1: on_txb1_clicked(); if (tab2) ui->genMsg->setText(ui->tx1->text()); break;
      case 2: on_txb2_clicked(); if (tab2) ui->genMsg->setText(ui->tx2->text()); break;
      case 3: on_txb3_clicked(); if (tab2) ui->genMsg->setText(ui->tx3->text()); break;
      case 4: on_txb4_clicked(); if (tab2) ui->genMsg->setText(ui->tx4->text()); break;
      case 5: on_txb5_clicked(); if (tab2) ui->genMsg->setText(ui->tx5->currentText()); break;
      default: break;
    }
    if (step.tx > 0 && tab2 && step.tab2Ntx7) m_ntx=7;
    if (step.autoFilter && !step.filterFirst) autoFilter (true);
    if (step.houndLog) {
      m_logqso73=true;
      logQSOTimer.start (0);
    }
    if (step.houndHalt) haltTx("end of DXpedition QSO ");
    if (!step.stopReason.isEmpty ()) endOfQsoStopTx(step.stopReason);
  } else {
    if (m_enableTx && m_hisCall.isEmpty()) ui->RxFreqSpinBox->setValue (ui->TxFreqSpinBox->value ());
    QString const stop = autoseq_step::counters_stop_reason (counters, m_singleshot, m_houndMode);
    if (!stop.isEmpty ()) endOfQsoStopTx(stop);
  }
}

void MainWindow::readFromStdout()                             //readFromStdout
{
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): a line of the MSK144 decoder (mskDecoded ()) is taken before jtdxjt9's -
     in MSK144 jtdxjt9 has nothing to say */
  while(!m_mskLines.isEmpty () || proc_jtdxjt9.canReadLine()) {
    QByteArray t=m_mskLines.isEmpty () ? proc_jtdxjt9.readLine() : m_mskLines.takeFirst ();
    /* CE3TSK 2026-10-12: a decode the prefix-to-grid table deleted. It is not a decode line and nothing for
       the windows, the sequencer or ALL.TXT: it goes to <month>_DELETED.TXT beside ALL.TXT (deletedlog.h),
       and must be taken here, before anything below reads the line as a decode. The record knows from
       decode () what this decode is of - a file played back writes nothing, the Decode button writes no
       message twice - and the dial it began on: m_freqNominal is the dial of NOW, and the deletions of a
       TX background cut short by a change of band arrive after the change. */
    if(deleted_log::isDeletedLine (t)) {
      m_deletedRecord.take (m_dataDir, m_jtdxtime->currentDateTimeUtc2 (), t);
      continue;
    }
    // CE3TSK: pipeline ensemble - the background phase's closing line: count, time, whether
    // the next decode cut it short. The decodes themselves arrived as ordinary lines.
    if(t.startsWith("<BackgroundFinished>")) {
      int units=t.mid(t.indexOf("<units>")+7,3).trimmed().toInt();
      int msgs=t.mid(t.indexOf("<msgs>")+6,4).trimmed().toInt();
      QString secs=t.mid(t.indexOf("<secs>")+6,6).trimmed();
      bool aborted=t.mid(t.indexOf("<abort>")+7,1)=="1";
      m_bgPhase=false; m_bgRan=true; m_blankLine=true;
      m_bgCut=aborted && !m_bgAbortAsked; m_bgAbortAsked=false;   // item 81: cut short by the next decode (not by our own band/mode abort): the label shows X
      m_bgLastCut=m_bgCut; m_bgLastKnown=true; updateTimingLamps();   // CE3TSK: the TX lamp holds this until the next background finishes
      updateDecodeLabel();
      if(m_config.write_decoded_debug()) writeToALLTXT(QString("Background finished: %1 units, %2 messages, %3 s%4").arg(units).arg(msgs).arg(secs).arg(aborted ? ", cut short by the next decode" : ""));
      continue;
    }
    if(t.startsWith("<DecodeFinished>")) {
      dec_data.params.nstophint=1;
      m_bDecoded = t.mid (20).trimmed ().toInt () > 0;
      /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Q65's last line says how many messages the period gave - "Save
         decoded" keeps its recording by it - and how many periods are in the decoder's averages, the two counts
         beside Clear Avg (q65mode.h) */
      if (q65::decodes_of (QString::fromLatin1 (t)) >= 0) m_bDecoded = q65::decodes_of (QString::fromLatin1 (t)) > 0;
      if (q65::averages_of (QString::fromLatin1 (t)) >= 0) { m_q65Averages = q65::averages_of (QString::fromLatin1 (t)); q65MenuMark (); }
      if (q65::averages_of (QString::fromLatin1 (t)) >= 0) { q65CallersRedo (); q65CallersRefresh (); }   // CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): the decoder has written tsil.3q - (the review's finding 2) over what was edited meanwhile
      // (step 1b) and the decoder's sync curves of this decode are in their file: the Wide Graph's plot "Q65_Sync"
      if (q65::averages_of (QString::fromLatin1 (t)) >= 0)
        {
          m_wideGraph->drawRed ();
          if (m_config.write_decoded_debug ())
            writeToALLTXT (QString {"Q65 sync curves drawn: %1 point(s) of this period, %2 of the average"}
                           .arg (m_wideGraph->q65CurvePoints (false)).arg (m_wideGraph->q65CurvePoints (true)));
        }
      int mswait=750.0*m_TRperiod;
      if(!m_diskData) killFileTimer.start (mswait); //Kill in 3/4 of period
    // autoseq guard frequency band
      m_nguardfreq = guard_freq_hz (m_modeTx, m_nguardfreq);   // CE3TSK 2026-10-17: modetiming.h
      if (m_modeTx == "Q65") m_nguardfreq = q65::guard_hz (m_q65TR, m_q65Submode);   // CE3TSK 2026-12-01 (Q65_PLAN.md step 2): its signal's width, the operator's choice
      int indxncand=t.indexOf("<ncand>")+7; m_ncand=t.mid(indxncand,5).toInt();
      int indxdt=t.indexOf("<avexdt>")+8; QString avexdt = t.mid(indxdt,6).trimmed();
//  printf("%s(%0.1f) Timing decode stop, %d candidates\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),m_ncand);
      if (rx_step::auto_at_decode_end (m_autoseq, m_processAuto_done, m_manualDecode)) { m_processAuto_done = true; process_Auto(); }
      m_okToPost=true;
      m_RxLog=0;
      m_startAnother=m_loopall;
      m_blankLine=true;
      m_notified=false;
      if(m_config.write_decoded_debug()) {
        QString rxm{""};
        if((m_mode=="FT8" && m_ft8EnsembleEffort==ENSEMBLE_BUDGET) || (m_mode=="FT4" && m_ft4Ensemble==FT4_ENSEMBLE_BUDGET)
           || (m_mode=="FT2" && m_ft2Recipe.members==FT4_ENSEMBLE_BUDGET)) {   // CE3TSK step 5: FT2's max effort uses it too
          int i=t.indexOf("<rxm>"); if(i>=0) rxm=" - RX budget auto: "+t.mid(i+5,3).trimmed()+" member(s)"; }   // CE3TSK P8; item 80 FT4
        writeToALLTXT("Decoding finished"+rxm);
      }
      QString slag="";
      qint64 msDecFin=m_jtdxtime->currentMSecsSinceEpoch2();
      if(!m_manualDecode && !m_diskData) {
        qint64 periodms=m_TRperiod*1000;
        qint64 lagms=msDecFin - m_clockMovedMs - periodms*((m_msDecStarted / periodms)+1); // rounding to base int; CE3TSK 2026-10-23: the clock's jumps left out
        float lag=lagms/1000.0; slag.setNum(lag,'f',2); if(lag > 0.0) slag="+"+slag;
      }
      if(m_diskData && m_mode.startsWith("FT")) { // estimated lag for FT4||FT8 wav file
        qint64 lagms=msDecFin-m_clockMovedMs-m_msDecStarted;
        if(m_mode=="FT8") {
          if(m_swl) lagms-=300; 
          else if(ft8EarlyStartInEffect ()) lagms-=1200;
          else lagms-=900;
        } else {
          lagms-=1430;	
        }
        float lag=lagms/1000.0; slag.setNum(lag,'f',2); if(lag > 0.0) slag="+"+slag;
      }
      int navexdt=qAbs(100.*avexdt.toFloat());
      if(m_mode.startsWith("FT")) {
        m_decodeLabelPrefix="UTC     dB   DT "+tr("Freq  ")+" "+tr("Avg="); m_decodeAvg=avexdt; m_decodeLabelMid=tr("Lag="); m_decodeLag=slag;
        if(!slag.isEmpty()) { m_rxLag=slag.toDouble(); m_rxLagKnown=true; }   /* CE3TSK: the RX lamp reads the same figure; a manual decode prints none and leaves the lamp as it was */   // CE3TSK: coloured parts follow
        /* CE3TSK: FT4 has a TX background of its own since item 59, and this line still tested
           for FT8 alone - so m_bgPhase stayed false in FT4 and the two places that consult it
           behaved as if no background existed. The spacer was printed BEFORE FT4's late
           background decodes (the `!m_bgPhase` guard below let it through, and the
           `if(m_bgPhase) m_blankLine=false` under <DecodeFinished> never fired), and again
           before the next period's RX decodes - so the late decodes were separated from the
           period they belong to. FT8 puts them under that period's spacer, which is right:
           they are that period's audio, decoded late. */
        m_rxPhase=false; m_nDecodesRx=m_nDecodes;
        /* item 78: both modes alike - the switch alone decides whether a background phase (and its
           <BackgroundFinished> line, which re-arms the spacer) will come. Until item 78 the FT4
           decoder ran the phase only when the member target exceeded the RX count, and this
           flag had to copy that rule or every later separator was swallowed. */
        m_bgPhase=backgroundFollows (m_decodeOrigin.mode);   // (2026-10-20, review 3.-158 2) the decoder ran in the decode's mode
        updateDecodeLabel();
        updateTimingLamps();   // CE3TSK
        if(m_mode=="FT8") {
          if(!m_lostaudio) {
            if(navexdt<76) setBandLabelColour ("#fdedc5");
            else if(navexdt>75 && navexdt<151) setBandLabelColour ("#ffff00");
            else if(navexdt>150) setBandLabelColour ("#ff8000");
            if(navexdt>75) ui->label_6->setText(tr("check time"));
            else  ui->label_6->setText(tr("Band"));
          }
          else m_lostaudio=false;
          if (ui->syncButton->isChecked() && !m_superFoxSlot) {   // CE3TSK: the Fox's slot ran no sync search, see decode()
            // CE3TSK 2026-10-23 (stationsync.h, decision 9): the base's jump waits for a safe moment, as a station sync's
            if (navexdt > 19) stationSyncAverageResult (avexdt.toDouble ());
            ui->syncButton->setChecked(false);   // its toggled () slot takes only a check
          } else if (!ui->syncButton->isEnabled()) ui->syncButton->setEnabled(true);
        }
        else if (m_mode=="FT4") {
          if(navexdt<41) setBandLabelColour ("#fdedc5");
          else if(navexdt>40 && navexdt<81) setBandLabelColour ("#ffff00");
          else if(navexdt>80) setBandLabelColour ("#ff8000");
          if(navexdt>40) ui->label_6->setText(tr("check time"));
          else  ui->label_6->setText(tr("Band"));
        }
        else if (m_mode=="FT2") {   // CE3TSK: half FT4's thresholds, for half its period
          if(navexdt<21) setBandLabelColour ("#fdedc5");
          else if(navexdt>20 && navexdt<41) setBandLabelColour ("#ffff00");
          else if(navexdt>40) setBandLabelColour ("#ff8000");
          if(navexdt>20) ui->label_6->setText(tr("check time"));
          else  ui->label_6->setText(tr("Band"));
        }
      }
      else { ui->decodedTextLabel->setTextFormat(Qt::PlainText); ui->decodedTextLabel->setText("UTC     dB   DT "+tr("Freq  ")+" "+tr("Lag=")+slag); }
      if (!m_diskData) stationSyncMoment ();   // CE3TSK 2026-10-23: DecodeFinished, a safe moment for a pending jump
      dec_data.params.nagain=0; dec_data.params.nagainfil=0; dec_data.params.ndiskdat=0;
      m_manualDecode=false; ui->DecodeButton->setChecked (false);
      QFile {m_config.temp_dir ().absoluteFilePath (".lock")}.open(QIODevice::ReadWrite);
      // CE3TSK: pipeline ensemble - late lines follow; keep them under this period's spacer
      m_rxPhase=false; if(m_bgPhase) m_blankLine=false;
      decodeBusy(false); // shall be last line
      return;
    } else {
      /* CE3TSK: WW Digi - a message ending in a signal report is not contest traffic (the
         exchange is the grid) and is as likely a phantom decode as not; dropped here, before
         ALL.TXT, both windows, the UDP clients and the sequencer (contestreport.h). */
      if(m_contest.rejectsReports && contest_report_message (QString::fromUtf8 (t))) {   /* UTF-8: the decoder's markers include the multibyte ┼ */
        if(m_config.write_decoded_debug()) writeToALLTXT("contest: report message rejected " + QString::fromUtf8 (t).trimmed());
        /* CE3TSK 2026-11-03 (TODO.md 3.-221): what becomes of it is contest_report::step () (contestreport.h); this carries it out */
        QString const reportToUs = contest_report_to_me (QString::fromUtf8 (t), m_baseCall);
        QString hisKnownGrid;
        if(!reportToUs.isEmpty ()) m_qsoHistory.status (reportToUs, hisKnownGrid);
        auto const reportStep = contest_report::step (reportToUs, m_hisCall, gridOK (hisKnownGrid.left (4)));
        if(contest_report::Step::Drop == reportStep) continue;
        if(contest_report::Step::Abort == reportStep) { contestReportAbort (reportToUs); continue; }
        /* the partner acknowledging: the line is displayed and drives the sequencer; the operator is told once */
        if(!m_contestReportSeen.contains (Radio::base_callsign (reportToUs))) {
          m_contestReportSeen << Radio::base_callsign (reportToUs);
          QString const why = contest_report::goes_on_notice (reportToUs, hisKnownGrid);
          ui->decodedTextBrowser->displayContestNotice (why);
          ui->decodedTextBrowser2->displayContestNotice (why);
          writeToALLTXT ("contest: " + why);
        }
      }
      DecodedText decodedtext {QString::fromUtf8 (t.constData ()).remove (QRegularExpression {"\r|\n"}),this};
      /* CE3TSK 2026-10-20 (decodeorigin.h): the line is of its decode's dial and mode, those the decode began on. After a
         band or mode change since - by hand, or a hop at the top of the minute while the old period is still being
         decoded - it is a late line: it keeps its own band in ALL.TXT, in the phantom-decode judgement, in the windows'
         worked-before status and in its spot, and the UDP clients, who take the band from the last Status, do not get it. */
      bool const late {decode_origin::late (m_decodeOrigin, static_cast<qint64> (m_freqNominal), m_mode)};
      /* CE3TSK 2026-09-30: a likely phantom decode (phantomdecodes.h) is judged once, here, before
         ALL.TXT - the file, both windows, the UDP clients and the sequencer all read this verdict.
         Debug lines and free text (',' and '.', FT8, FT4 and FT2 alike) are never judged. It reads
         the message field as printed, not message () - which drops brackets and cuts long lines. A
         hint or a-priori decode, and any decode of the TX background, is no second hearing. */
      if (!decodedtext.isDebug () && !decodedtext.isNonStd1 () && !decodedtext.isNonStd2 ())
        decodedtext.setVerdict (m_phantomDecodes.judge (phantom_decodes::messageField (decodedtext.string ()), m_decodeOrigin.dial
                                                      , decodedtext.timeInSeconds (), decodedtext.isHint () || decodedtext.isPipeline ()
                                                      , phantomDecodeSettings (), [this] (QString const& call) {return dxccOf (call);}
                                                      , decodedtext.snr ()));
      /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h): Q65 Pileup - a line FROM the station in the DX Call box marks the flag of our next
         transmission, whoever it was sent to (q65pileup.h; WSJT-X's m_q65PileupCopiedLastRxCall) - and not a line the program
         judges a likely phantom (the review of 8h, finding 3): ALL.TXT's spots, the notes and the sequencer pass it over, and
         the flag would tell the DX we copied him when we did not */
      if (q65Pileup () && !decodedtext.isDebug () && !decodedtext.isWrong () && !decodedtext.verdict ().marked ())
        {
          QString sender, senderGrid;
          decodedtext.deCallAndGrid (sender, senderGrid);
          m_q65PileupFlag.decoded (sender, Radio::base_callsign (ui->dxCallEntry->text ()));
          m_q65PileupCopied.decoded (sender, q65_pileup::copied (q65::flags (decodedtext.string ())));   // (P3) "#" in the callers window
        }
      if(t.indexOf(m_baseCall.toLatin1()) >= 0 || m_config.write_decoded() || m_config.write_decoded_debug()) {
        QFile f;
        if (openAllTxt (f)) {
          QTextStream out(&f);
          /* CE3TSK 2026-10-20: also when the line's dial or mode is not the last header's (a late line after a band
             change - and the first line of the new band after it): ALL.TXT files a line under the header above it */
          if (m_RxLog==1 || decode_origin::needs_header (m_decodeOrigin, m_allTxtHeader.dial, m_allTxtHeader.mode)) {
            out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss")
                << "  " << qSetRealNumberPrecision (12) << (m_decodeOrigin.dial / 1.e6) << " MHz  "
                << m_decodeOrigin.mode << 
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

            m_RxLog=0;
            m_allTxtHeader = m_decodeOrigin;
          }
          /* CE3TSK 2026-09-30: a likely phantom decode ends in its tag, "lc:grid CE" (phantomdecodes.h);
             every other line is written exactly as before */
          if (decodedtext.verdict ().marked ())
            out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_")
                << phantom_decodes::tagged (QString::fromUtf8 (t.trimmed ()), decodedtext.verdict ()) <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif
          else
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_") << t.trimmed() << 
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          f.close();
        }
      }

      /* CE3TSK: SuperFox receive (SUPERFOX_PLAN.md). The receiver ends every transmission it decodes
         with "$VERIFY$ <FoxCall> <6-digit code>", the Fox's one-time signature (000000 when it sent
         none). It is not a message: it has just gone to ALL.TXT with the other decodes, under the
         same "write decoded" setting, and it goes nowhere else - not to the windows, the sequencer,
         the UDP clients or PSK Reporter. It does tell us which Fox this receiver has decoded, which
         is what the blind-call rule at the start of a transmission asks for. Checking the code
         online is the plan's milestone 2. */
      if(t.mid(23).startsWith("$VERIFY$ ")) {
        QStringList const parts = QString::fromUtf8 (t.mid(23)).simplified ().split (' ');
        /* a Fox with a compound call is printed as <CALL> once its call is known (it sends a hash of
           it), and as <...> before that - which names nobody and is skipped */
        if(parts.size () >= 2) {
          QString const fox {FoxVerifier::bare_call (parts.at (1))};   // "" for <...>
          /* ON THE AIR only. A replayed recording that counted here made its Fox "decoded just now
             on this dial frequency", and the blind-call rule let the Hound call a Fox it had never
             heard (review 3, finding 2). */
          if(!fox.isEmpty () && !m_diskData) m_superFoxHeard.insert (Radio::base_callsign (fox), m_jtdxtime->currentMSecsSinceEpoch2 ());
        }
        // the receiver found the sync tone here: search around it next time (decode()) - the live
        // search for a live decode, the replay's own for a replayed one
        { int const f = t.mid (15, 5).trimmed ().toInt ();
          if(m_diskData) { if(f > 0) m_superFoxFreqDisk = f; }
          else { if(f > 0) m_superFoxFreq = f; m_superFoxSince = 0; m_superFoxDial = m_decodeOrigin.dial; }   // CE3TSK 2026-10-20: the decode's dial
          if(f > 0) superFoxRxFollow (f); }   // CE3TSK: the RX box follows the Fox (a replay's too: it is what is on screen)
        // milestone 2: ask the verification server; shown only on request, and then as a plain line
        if(parts.size () >= 3) {
          askFoxCode (t, parts.at (1), parts.at (2));
          if(m_showOTP) ui->decodedTextBrowser->displayFoxVerification (QString::fromUtf8 (t).trimmed (), 0);
        }
        continue;
      }
      /* CE3TSK: an old-style (multi-stream) Fox signs by sending the free text "<call>.<code>" now and
         then - WSJT-X 2.7+ and MSHV both do. In Hound mode, while it is being verified, it goes the
         way $VERIFY$ does: asked, in ALL.TXT (above), and hidden unless the operator wants to see it;
         shown, it is an ordinary free-text line, which is what it is. */
      if(m_houndMode) {
        static QRegularExpression const oldStyleOtp {"^([A-Z0-9]{2,6})\\.([0-9]{6})$"};
        auto const m = oldStyleOtp.match (QString::fromUtf8 (t.mid (23, 26)).trimmed ());
        // with verification switched off it stays what it was before: an ordinary free-text line
        if(m.hasMatch () && m_foxVerify) {
          askFoxCode (t, m.captured (1), m.captured (2));
          if(!m_showOTP) continue;
        }
      }

        if (m_config.insert_blank () && m_blankLine && !m_bgPhase)   // CE3TSK: no new spacer for background decodes
          {
            QString band;
            if (m_jtdxtime->currentMSecsSinceEpoch2() / 1000 - m_secBandChanged > band_label_after_s (m_mode))   // CE3TSK 2026-10-17: modetiming.h
              {
                band = ' ' + m_config.bands ()->find (static_cast<Frequency> (m_decodeOrigin.dial)) + ' ';   // CE3TSK 2026-10-20: the decode's band
              }
              
            QString blnklinetime;
            if (lines_have_seconds (m_mode)) {   // CE3TSK 2026-11-17: modetiming.h - MSK144 too
				blnklinetime = m_jtdxtime->currentDateTimeUtc2().toString("dd.MM.yy hh:mm:ss' UTC ----'");
            } else {
				blnklinetime = m_jtdxtime->currentDateTimeUtc2().toString("dd.MM.yy hh:mm' UTC '");
            }
            if (!m_diskData) {
                    ui->decodedTextBrowser->insertLineSpacer ("----- " + blnklinetime + band.rightJustified (13, '-') + "----");
            } else {
                    QString wavfile = " wav file "; 
                    ui->decodedTextBrowser->insertLineSpacer ("----- " + blnklinetime + wavfile.rightJustified (17, '-') + "----");
            }
            m_blankLine = false;
          }
 
       /* CE3TSK 2026-09-30: nor for a likely phantom decode (phantomdecodes.h) - the next one rings instead */
       if (!m_notified && m_config.beepOnFirstMsg () && !m_diskData && !decodedtext.verdict ().marked ()) {
          if (m_windowPopup) {
			 this->showNormal();
			 this->raise();
			 QApplication::setActiveWindow(this);
          }
          QApplication::beep();
          m_notified=true;
       }
	   
//      DecodedText decodedtext {"161545  -4  0.1 1939 & CQ RT9K/4    ",this};
	  QString tcut = t.replace("\n","");
	  if (!lines_have_seconds (m_mode)) {   // CE3TSK 2026-11-17: modetiming.h - MSK144's lines are hhmmss too
		tcut = tcut.remove(0,21);
	  } else {
		tcut = tcut.remove(0,23);
	  }
      if (!decodedtext.isDebug()) m_nDecodes ++;
      if(m_rxPhase) m_nDecodesRx=m_nDecodes;
      if(m_mode=="FT8") updateDecodeLabel();   // CE3TSK: "/D-" while decoding, "/D+N=S|" in the background
      auto decodedtextmsg = decodedtext.message();
      bool mycallinmsg = false;
      if (!m_baseCall.isEmpty () && Radio::base_callsign (decodedtext.call()) == m_baseCall) mycallinmsg = true;

      // extract de
      QString deCall="";
      QString grid="";
      decodedtext.deCallAndGrid(/*out*/deCall,grid);
      /* CE3TSK 2026-10-19 (TODO.md section 7, 1f; 3.-141): the sequencer's decisions on a line are rxstep.h's - his line's
         sender, whom he answers, the Rx frequency window, what the line asks of the sequencer */
      bool const fromHim = !deCall.isEmpty() && Radio::base_callsign (deCall) == Radio::base_callsign (m_hisCall);
      /* CE3TSK 2026-10-23 (stationsync.h): each station's newest line - its DT, the offset its period was received
         under, when - for a station sync to him; FT8 of the air only, not a recording, not a SuperFox slot, not late */
      if (!deCall.isEmpty () && !decodedtext.isDebug () && !late && !m_diskData && !m_superFoxSlot
          && station_sync::mode_has_it (m_decodeOrigin.mode))
        m_stationHeard.hear (deCall, decodedtext.dt (),
                             m_periodOffsets.of (period_index_of_line (decodedtext.timeInSeconds (), m_TRperiod), m_decodeClockOffset),
                             QDateTime::currentMSecsSinceEpoch ());
      if (rx_step::rx_follows (!m_hisCall.isEmpty(), fromHim)) ui->RxFreqSpinBox->setValue (decodedtext.frequencyOffset());
      { auto const f = rx_step::reply_flags ({m_reply_me, m_reply_other, m_reply_CQ73}, fromHim, mycallinmsg, decodedtextmsg);
        m_reply_me = f.me; m_reply_other = f.other; m_reply_CQ73 = f.cq73; }
      //Left (Band activity) window
      bool bypassRxfFilters = false;
      int notified = 2;
      notified = ui->decodedTextBrowser->displayDecodedText (&decodedtext
                                                    , m_baseCall
                                                    , Radio::base_callsign (m_hisCall)
                                                    , contest_report::exchange_grid (m_hisGrid, m_hisGridFromCall3, m_contest.running)   // CE3TSK 2026-11-03 (TODO.md 3.-224)
                                                    , m_notified
                                                    , (m_contest.running ? m_contestLog : m_logBook)
                                                    , m_qsoHistory
                                                    , m_qsoHistory
                                                    , m_decodeOrigin.dial   // CE3TSK 2026-10-20: the decode's band and mode
                                                    , m_decodeOrigin.mode
                                                    , bypassRxfFilters
                                                    , m_bypassAllFilters
                                                    , m_wideGraph->rxFreq()
                                                    , m_wantedCallList
                                                    , m_wantedPrefixList
                                                    , m_wantedGridList
                                                    , m_wantedCountryList
                                                    , m_windowPopup
                                                    , this
                                                    );
      if(m_position != 0) ui->decodedTextBrowser->horizontalScrollBar()->setValue(m_position);
	  if (notified & 1) m_notified = true;
      /* CQ calls on the waterfall (cqspots.h, by Michael DO3BOX; TODO.md 3.-250): the call of a station calling CQ is written
         at the bottom of the waterfall, over the frequency it was decoded on - the CQs the Band Activity window has just
         shown (notified & 2: not one its filters hid - worked before, continents, countries, callsigns, my continent), of
         the air band and mode shown now (not a late line of the one left), and not what is in doubt: a likely phantom
         decode, an error decode ('?'), a debug line. A hint decode ('*') is a CQ like any other here: it stands in the
         window too. Nothing is asked while the Wide Graph's "CQ calls" is off (0 s; 30 by default) (CQersCall () compiles its
         expression at each call). (3.-250's review) Each call goes with the air it was heard on - the decode's dial and
         mode, and whether a recording was decoded - and is drawn only while the waterfall shows that air. */
      if ((notified & 2) && !late && m_wideGraph->cqCallsOn () && !decodedtext.isDebug () && !decodedtext.isWrong ()
          && !decodedtext.verdict ().marked () && decodedtext.message ().startsWith ("CQ ")) {
        QString cqGrid, cqWord;
        QString const cqCall {decodedtext.CQersCall (cqGrid, cqWord)};
        if (!cqCall.isEmpty ())
          m_wideGraph->addCqCall (cqCall, decodedtext.frequencyOffset (), m_decodeOrigin.dial, m_decodeOrigin.mode, m_decodeReplay);
      }
      /* (2026-11-15, the operator: the decoded call signs in the waterfall itself - the mouse over a trace names its signals,
         "K1ABC -12", the call signs of the Band Activity window) every line the window has just shown, CQ or not, goes to
         the waterfall with the period it was decoded of - its time, its air - and the plot finds its sender (tracespots.h)
         in the WHOLE message (message () is cut at 24 characters: a Fox's second call came cut). Not an error decode
         ('?'), a debug line, nor (TODO.md 3.-259's review, the operator 2026-11-16: "let's leave phantom decodes out") a
         likely phantom decode, as for the CQ calls; a late line too, which its own air puts to the rows of its band. */
      if ((notified & 2) && !decodedtext.isDebug () && !decodedtext.isWrong () && !decodedtext.verdict ().marked ())
        m_wideGraph->addDecode (decodedtext.wholeMessage (), decodedtext.snr (), decodedtext.frequencyOffset (),
                                static_cast<int> (decodedtext.timeInSeconds ()), m_decodeOrigin.dial, m_decodeOrigin.mode, m_decodeReplay);
      /* CE3TSK 2026-11-16 (TODO.md 3.-260, RECEPTION_MAP_PLAN.md stage 3): and to the log of what WE hear, which the
         Reception map shows - of the air only (no recording). Kept from the program's start whether the map is open or
         not, so that it opens with the last 15 minutes; nothing of it comes from the feed (the operator, 2026-11-16).
         (The review of the same day, TODO.md 3.-261) EVERY decode, whatever the Band Activity window's filters hide - CQ
         only, worked before, continents, countries, callsigns (the operator: "remove the filters hide heard station
         limitation and show all received"): a station we decode is a station we hear. Still not what is in doubt - an
         error decode, a debug line, a likely phantom decode. Whose line it is and the grid it gives are receptionspots.h's
         line () of the WHOLE message - the waterfall's sender, not the second word of any text; nobody's line (free
         text) is nobody heard. The time is the line's period, the frequency the dial of its decode and its audio. */
      if (!decodedtext.isDebug () && !decodedtext.isWrong () && !decodedtext.verdict ().marked () && !m_decodeReplay)
        {
          auto const heard = reception_spots::line (decodedtext.wholeMessage ().toStdString ());
          long long const utcNow {QDateTime::currentSecsSinceEpoch ()};
          if (!heard.sender.empty ())
            m_heardLog.hear (heard.sender, m_config.bands ()->find (m_decodeOrigin.dial).toStdString (), m_decodeOrigin.mode.toStdString (),
                             heard.grid, reception_spots::periodTime (static_cast<int> (decodedtext.timeInSeconds ()), utcNow), decodedtext.snr (),
                             static_cast<long long> (m_decodeOrigin.dial) + decodedtext.frequencyOffset ());
          if (utcNow / 60 != m_heardPruned)
            {
              m_heardLog.prune (utcNow);
              m_heardPruned = utcNow / 60;
            }
        }

      //Right (Rx Frequency) window
	  
	  // content free messages to (Rx Frequency) window functionality
	  bool const bcontent = rx_step::content_line (m_config.enableContent (), tcut, m_config.content ());
	  
	  // DXCall 73/RR73 message to RX frequency window in scenario where Enable TX is turned off
	  bool const bdxcall73 = rx_step::dx_call_73 (words_re.match (tcut).capturedTexts (), m_enableTx, Radio::base_callsign (m_hisCall));
	  
      if (rx_step::to_rx_window (decodedtext.frequencyOffset(), m_wideGraph->rxFreq(), m_showMyCallMsgRxWindow, mycallinmsg,
                                 bcontent, bdxcall73, m_showWantedCallRxWindow, notified)) {

        if(rx_step::bypass_rx_filters (m_bypassRxfFilters, dec_data.params.nagain, dec_data.params.nagainfil))
			bypassRxfFilters = true;

        // This msg is within 10 hertz of our tuned frequency



        ui->decodedTextBrowser2->displayDecodedText(&decodedtext
                                                    , m_baseCall
                                                    , Radio::base_callsign (m_hisCall)
                                                    , contest_report::exchange_grid (m_hisGrid, m_hisGridFromCall3, m_contest.running)   // CE3TSK 2026-11-03 (TODO.md 3.-224)
                                                    , m_notified
                                                    , (m_contest.running ? m_contestLog : m_logBook)
                                                    , m_qsoHistory2
                                                    , m_qsoHistory
                                                    , m_decodeOrigin.dial   // CE3TSK 2026-10-20: the decode's band and mode
                                                    , m_decodeOrigin.mode
                                                    , bypassRxfFilters
                                                    , m_bypassAllFilters
                                                    , m_wideGraph->rxFreq());


        m_QSOText=decodedtext.string();
      }

      /* CE3TSK 2026-10-21: Wait and Reply (waitreply.h) - before the sequencer's pass on the line below, which then answers
         it as with Enable Tx on (the watchdog reset, the auto filter) */
      waitReplyLine (decodedtextmsg, decodedtext.timeInSeconds (), mycallinmsg, fromHim, late);
      waitCallAnswer (decodedtextmsg, decodedtext.timeInSeconds (), mycallinmsg, fromHim, late);   // CE3TSK 2026-10-21: Wait and Call

      rx_step::DecodeInputs on;
      on.myCallInMsg = mycallinmsg; on.manualDecode = m_manualDecode; on.fromHim = fromHim; on.hisCallEmpty = m_hisCall.isEmpty();
      on.processAutoDone = m_processAuto_done; on.autoseq = m_autoseq; on.rrr = rrrInEffect (); on.singleshot = m_singleshot;
      on.hound = m_houndMode; on.callMode = m_callMode; on.status = m_status; on.msg = decodedtextmsg;
      switch (rx_step::on_decode (on))
        {
        case rx_step::OnDecode::ProcessAuto:
          m_processAuto_done = true;
          m_passOnDecodeLine = true;   // CE3TSK 2026-11-04: see autoseq_step::wait_for_decode_end ()
          process_Auto();
          m_passOnDecodeLine = false;
          break;
        case rx_step::OnDecode::CallFirst73:
          m_callFirst73 = true;
          break;
        case rx_step::OnDecode::HisOtherQso:   // the seam decides (sequencer_hooks.cpp)
          m_used_freq = decodedtext.frequencyOffset();
          if (haltTxWhenFrequencyTaken ()) {
            haltTx("readFromStdout, not owner of the frequency or reply to other ");/* if(m_skipTx1) m_qsoHistory.remove(m_hisCall); */
          }
          break;
        case rx_step::OnDecode::None:
          break;
        }
      /* CE3TSK 2026-10-21: Wait and Call (waitcall.h) - after the pass, which met his line with Enable Tx off: no halt for
         his "reply to other" came of it */
      waitCallLine (decodedtext.string (), decodedtext.timeInSeconds (), mycallinmsg, fromHim, late);

      if((!late || decode_origin::to_udp (m_decodeOrigin, m_config.bands ()->find (m_decodeOrigin.dial), m_config.bands ()->find (m_freqNominal), m_mode))   // CE3TSK 2026-10-20: a line of another band or mode is not sent (decodeorigin.h)
         && (!m_config.prevent_spotting_false () || (m_config.prevent_spotting_false () && !decodedtext.isWrong ()))
         && (!m_config.filterUDP () || (m_config.filterUDP () && notified & 2))) {
         postDecode (true, decodedtext.string (), decodedtext.verdict ().lowConfidence ());   // CE3TSK: see Verdict
      }
      // find and extract any report for myCall
      QString rpt_type;
      bool stdMsg = decodedtext.report(m_baseCall,
          Radio::base_callsign(m_hisCall), m_rptRcvd,rpt_type,m_contest.gridExchange);
      // extract details and send to PSKreporter
      // CE3TSK 2026-10-20: a late line is spotted too, with its own dial and mode (decodeorigin.h)
      if(decode_origin::may_spot (m_okToPost, late) and m_config.spot_to_psk_reporter () and stdMsg and !m_diskData) {
        QString const& lineMode = m_decodeOrigin.mode;
        QString msgmode="FT8";
        if (lineMode=="FT4") msgmode="FT4";
        else if (lineMode=="FT2") msgmode="FT2";   // CE3TSK
        else if (lineMode=="MSK144") msgmode="MSK144";   // CE3TSK 2026-11-17
        else if (lineMode=="Q65") msgmode="Q65";         // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): as WSJT-X spots it
        else if (decodedtext.isJT65()) msgmode="JT65";
        else if (lineMode.startsWith("JT9")) msgmode="JT9";
        else if (lineMode=="T10") msgmode="T10";

        int audioFrequency = decodedtext.frequencyOffset();
        int snr = decodedtext.snr();
        Frequency frequency = static_cast<Frequency> (m_decodeOrigin.dial) + audioFrequency;
        /* CE3TSK 2026-10-20 (review 3.-155 9): the station details - the antenna of Settings > Frequencies > Station details
           - of the spot's own band, a late line's the band left (pskSetLocal () sends the queue first when it changes) */
        QString const spotBand {m_config.bands ()->find (m_decodeOrigin.dial)};
        pskSetLocal (spotBand);
        /* CE3TSK 2026-09-30: a likely phantom decode (phantomdecodes.h) is not spotted, as a hint or an error
           decode is not - the spot would put a call on the map where the message itself is in doubt. After
           the second hearing a grid-only mark is trusted (Verdict::lowConfidence). Nor is a sender whose
           country cty.dat does not know - an unallocated prefix; /MM and /AM by the call before them (unknownCountry). */
        if(gridOK(grid) && !gridRR73(grid) && !decodedtext.isHint() && !decodedtext.isWrong() && !decodedtext.verdict ().lowConfidence ()
           && !countryUnknown (deCall))
          {
            // qDebug() << "To PSKreporter:" << deCall << grid << frequency << msgmode << snr;
            psk_Reporter->addRemoteStation(deCall,grid,QString::number(frequency),msgmode,
                                           QString::number(snr),
                                           QString::number(m_jtdxtime->currentDateTime2().toTime_t()));
          }
      }
    }
  }
}

void MainWindow::killFile ()
{
  if (m_fnameWE.size () &&
      !(m_saveWav==2 || (m_saveWav==1 && m_bDecoded) || m_fnameWE == m_fileToSave)) {
    QFile f1 {m_fnameWE + ".wav"};
    if(f1.exists()) f1.remove();
    if(m_mode.startsWith ("WSPR")) {
      QFile f2 {m_fnameWE + ".c2"};
      if(f2.exists()) f2.remove();
    }
  }
  initLogIfNeeded ();
}

/* CE3TSK: the log initialisation a changed wsjtx_log.adi or a data file download left pending.
   Called at the end of the period and when the operator stops monitoring, which has no period
   left to protect - without that a download made just before Stop waited until the next close. */
void MainWindow::initLogIfNeeded ()
{
  if(m_logInitNeeded) {
    printf("%s(%0.1f) Timing Log_init_needed\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset());
    if(m_config.write_decoded_debug()) writeToALLTXT(m_dataFilesChanged ? "Log initialization is started: cty.dat or the LoTW user list was downloaded" : "Log initialization is started: wsjtx_log.adi file was changed");
    m_logBook.init(m_config.callNotif() ? m_config.my_callsign() : "",m_config.gridNotif() ? m_config.my_grid() : "",m_config.timeFrom(),"wsjtx_log.adi",nullptr,m_config.countryNameTranslated());
    initConfirmedBook ();   /* CE3TSK 2026-11-21: on the country data just read */
    refreshContestLog(true);   /* CE3TSK: country data has just been read */
    countQSOs ();
    if (m_dataFilesChanged || !m_eqslMembersRead) {readEqslMembers (); readClublogUsers ();}   // CE3TSK 2026-11-23 (3.-283, stages 2, 4)
    m_logInitNeeded=false;
    m_dataFilesChanged=false;
  }
  if (m_eqslMembersDue) {m_eqslMembersDue = false; readEqslMembers ();}   // (3.-293) the list alone
  if (m_confirmedInitNeeded) initConfirmedBook ();   // CE3TSK 2026-11-21 (TODO.md 3.-280): confirmations downloaded
}

void MainWindow::set_language (QString const& lang)
{
  if (m_lang != lang) {
    bool olek;
    QString tolge;
    QTranslator translator;
    olek = translator.load (QLocale(lang),"jtdx","_",":/Translations");
    if (!olek) olek = translator.load (QString {"jtdx_"} + lang);
    JTDXMessageBox msgbox;
    msgbox.setWindowTitle(tr("Confirm change Language"));
    msgbox.setIcon(JTDXMessageBox::Question);
    msgbox.setText(tr("Are You sure to change UI Language to English? JTDX will close, please start it again."));
    msgbox.setStandardButtons(JTDXMessageBox::Yes | JTDXMessageBox::No);
    msgbox.setDefaultButton(JTDXMessageBox::No);
    if (olek) {
      tolge = translator.translate("MainWindow","Confirm change Language");
      if (!tolge.isEmpty()) msgbox.setWindowTitle(tolge);
      else msgbox.setWindowTitle("Confirm change Language");
      tolge = translator.translate("MainWindow","Are You sure to change UI Language to English? JTDX will close, please start it again.");
      if (!tolge.isEmpty()) msgbox.setText(tolge);
      else msgbox.setText("Are You sure to change UI Language to English? JTDX will close, please start it again.");
      tolge = translator.translate("JTDXMessageBox","&Yes");
      if (!tolge.isEmpty()) msgbox.button(JTDXMessageBox::Yes)->setText(tolge);
      else msgbox.button(JTDXMessageBox::Yes)->setText("&Yes");
      tolge = translator.translate("JTDXMessageBox","&No");
      if (!tolge.isEmpty()) msgbox.button(JTDXMessageBox::No)->setText(tolge);
      else msgbox.button(JTDXMessageBox::No)->setText("&No");
    }
    if(msgbox.exec() == JTDXMessageBox::Yes) {
            /* CE3TSK: the chosen language is persisted by writeSettings() from closeEvent();
               closing normally is all that is needed - the operator restarts the program. */
            m_lang = lang;
            QMainWindow::close();
    }
  }
  if(m_lang=="et_EE") ui->actionEstonian->setChecked(true);
  else if(m_lang=="ru_RU") ui->actionRussian->setChecked(true);
  else if(m_lang=="ca_ES") ui->actionCatalan->setChecked(true);
  else if(m_lang=="hr_HR") ui->actionCroatian->setChecked(true);
  else if(m_lang=="da_DK") ui->actionDanish->setChecked(true);
  else if(m_lang=="nl_NL") ui->actionDutch->setChecked(true);
  else if(m_lang=="es_ES") ui->actionSpanish->setChecked(true);
  else if(m_lang=="fr_FR") ui->actionFrench->setChecked(true);
  else if(m_lang=="hu_HU") ui->actionHungarian->setChecked(true);
  else if(m_lang=="it_IT") ui->actionItalian->setChecked(true);
  else if(m_lang=="de_DE") ui->actionGerman->setChecked(true);   // CE3TSK
  else if(m_lang=="lv_LV") ui->actionLatvian->setChecked(true);
  else if(m_lang=="pl_PL") ui->actionPolish->setChecked(true);
  else if(m_lang=="pt_PT") ui->actionPortuguese->setChecked(true);
  else if(m_lang=="pt_BR") ui->actionPortuguese_BR->setChecked(true);
  else if(m_lang=="sv_SE") ui->actionSwedish->setChecked(true);
  else if(m_lang=="zh_CN") ui->actionChinese_simplified->setChecked(true);
  else if(m_lang=="zh_HK") ui->actionChinese_traditional->setChecked(true);
  else if(m_lang=="ja_JP") ui->actionJapanese->setChecked(true);
  else if(m_lang=="ko_KR") ui->actionKorean->setChecked(true);   // CE3TSK
  else ui->actionEnglish->setChecked(true);
}

void MainWindow::on_EraseButton_clicked()                          //Erase
{
  qint64 ms=m_jtdxtime->currentMSecsSinceEpoch2();
  ui->decodedTextBrowser->clear();
  if(m_mode.left(4)=="WSPR") {
    ui->decodedTextBrowser->clear();
  } else {
    m_QSOText.clear();
    m_messageClient->clear_decodes ();
//    QFile f(m_config.temp_dir ().absoluteFilePath ("decoded.txt"));
//    if(f.exists()) f.remove();
    if((ms-m_msErase)<500) ui->decodedTextBrowser2->clear();
  }
  m_msErase=ms;
}

void MainWindow::on_ClearDxButton_clicked() { clearDX (" is cleared by ClearDxButton, user action"); } //Erase

void MainWindow::decodeBusy(bool b)                             //decodeBusy()
{
  m_decoderBusy=b; //shall be first line
  if (b && m_firstDecode < 65 && ("JT65" == m_mode || "JT9+JT65" == m_mode)) {
      m_firstDecode += 65;
      if ("JT9+JT65" == m_mode) m_firstDecode = 65 + 9;
  }
  if (b && m_firstDecode != 9 && m_firstDecode != 65 + 9 && ("JT9" == m_mode)) m_firstDecode += 9;
  if (!b)  m_optimizingProgress.reset ();
  ui->DecodeButton->setEnabled(!b);
  ui->actionOpen->setEnabled(!b);
  ui->actionOpen_next_in_directory->setEnabled(!b);
  ui->actionDecode_remaining_files_in_directory->setEnabled(!b);
  statusUpdate ();
}

//------------------------------------------------------------- //guiUpdate()
static tx_check::Result txCheck77 (QString text);   // below, with the Tx fields' check (2026-11-17: asked for MSK144 here)

void MainWindow::guiUpdate()
{
  static int iptt0=0;
  static bool btxok0=false;
  static char message[38];
  static char msgsent[38];
  static double onAirFreq0=0.0;
  double txDuration;

  if(m_TRperiod==0.0) m_TRperiod=60.0;
  txDuration=tx_duration_s (m_modeTx, m_mode, m_TRperiod);   // CE3TSK 2026-10-17: modetiming.h

  if(lines_have_seconds (m_mode)) icw[0]=0;               //No CW ID in FT8 mode; CE3TSK 2026-11-17: nor in MSK144 (modetiming.h)
  /* CE3TSK 2026-10-19 (TODO.md section 7, 1f; 3.-140): the Tx decisions below are txstep.h's - when our transmission is
     due and where it may not go, the sequencer and the PTT at its start, the text sent and the halts, a 73 sent, the
     report recorded, what the start sets; the files, the rig, the widgets and the timers stay here */
  auto const txw = tx_step::tx_window (txDuration, icw[0], m_TRperiod, m_txFirst, m_mode);
  double const tx2 = txw.tx2;

  qint64 ms = m_jtdxtime->currentMSecsSinceEpoch2() % 86400000;
  int nsec=ms/1000;
  double tsec=0.001*ms;
  double t2p=fmod(tsec,2.0*m_TRperiod);
  m_nseq = fmod(double(nsec),m_TRperiod);

  if(m_mode.left(4)=="WSPR") {
    if(m_nseq==0 and m_ntr==0) {                   //Decide whether to Tx or Rx
      m_tuneup=false;                              //This is not an ATU tuneup
      if(m_pctx==0) m_WSPR_tx_next = false; //Don't transmit if m_pctx=0
      bool btx = m_enableTx && m_WSPR_tx_next; // To Tx, we need m_enableTx and
                                // scheduled transmit
      if(m_enableTx and m_txNext) btx=true;            //TxNext button overrides
      if(m_enableTx and m_pctx==100) btx=true;         //Always transmit

      if(btx) {
        m_ntr=-1;                          //This says we will have transmitted
        m_txNext=false;
        ui->pbTxNext->setChecked(false);
        m_bTxTime=true;                      //Start a WSPR Tx sequence
      } else {
// This will be a WSPR Rx sequence.
        m_ntr=1;                           //This says we will have received
        m_bTxTime=false;                     //Start a WSPR Rx sequence
      }
    }

  } else {
 // For all modes other than WSPR
    m_bTxTime = tx_step::in_tx_window (t2p, txw);
  }
  if(m_tune) m_bTxTime=true;                 //"Tune" takes precedence
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): and so does a JTTY transmission, which is not the period's: its Tx
     time is its own - on while it lasts, whatever the mode's 180 s raster says, and off with the Tx watchdog
     expired, which ends it the way a period's end ends a transmission: by Tx time's end, below */
  if(jttyTransmitting ()) m_bTxTime=!m_txwatchdog;

  if(m_transmitting or m_enableTx or m_tune) {
// Check for "txboth" (testing purposes only)
    QFile f(m_appDir + "/txboth");
    if(f.exists() and fmod(tsec,m_TRperiod)<49.96) m_bTxTime=true; //<(1.0 + 85.0*m_nsps/12000.0)

// Don't transmit another mode in the WSPR sub-band
    Frequency onAirFreq = m_freqNominal + ui->TxFreqSpinBox->value();
    auto const guard = tx_step::tx_guard (onAirFreq, tx_step::wspr_sub_band (onAirFreq, m_mode), m_mode, m_houndTXfreqJumps,
                                          ui->TxFreqSpinBox->value(), ui->txrb1->isChecked());
    if (guard.block) {
      m_bTxTime=false;
//      if (m_tune) stop_tuning ();
      if (m_enableTx) enableTx_mode (false);
      if(onAirFreq!=onAirFreq0) {
        onAirFreq0=onAirFreq;
        if (guard.inSubBand) {
          auto const& message1 = tr ("Please choose another Tx frequency."
                                  " JTDX will not knowingly transmit another"
                                  " mode in the WSPR sub-band.");
#if QT_VERSION >= 0x050400
          QTimer::singleShot (0, [=] { // don't block guiUpdate
            JTDXMessageBox::warning_message (this, "", tr ("WSPR Guard Band"), message1);
          });
#else
          JTDXMessageBox::warning_message (this, "", tr ("WSPR Guard Band"), message1);
#endif
        } else {
          auto const& message1 = tr ("Please choose another Tx frequency."
                                  " JTDX will not allow to Call below 1000 Hz"
                                  " in DXped mode.");
#if QT_VERSION >= 0x050400
          QTimer::singleShot (0, [=] { // don't block guiUpdate
            JTDXMessageBox::warning_message (this, "", tr ("FT8 F/H Tx Guard"), message1);
          });
#else
          JTDXMessageBox::warning_message (this, "", tr ("FT8 F/H Tx Guard"), message1);
#endif
        }
      }
    }

    float fTR=float((ms%int(1000.0*m_TRperiod)))/(1000.0*m_TRperiod);

    if (m_mode != "JTTY"   // CE3TSK 2026-12-07 (JTTY step 2a): the sequencer has nothing to say about a JTTY transmission
        && tx_step::auto_at_tx_start (m_bTxTime, iptt0, fTR, m_autoseq, m_processAuto_done, m_callMode, m_callFirst73, m_status)) {
      m_processAuto_done = true;
      process_Auto();
    }
    if(tx_step::assert_ptt (g_iptt, m_bTxTime, fTR, m_tune)) {   //### Allow late starts
      icw[0]=m_ncw;
      g_iptt = 1;
      setRig ();
      setXIT (ui->TxFreqSpinBox->value ());
      Q_EMIT m_config.transceiver_ptt (true);       //Assert the PTT
      m_tx_when_ready = true;
    }
    if(tx_step::period_over (m_bTxTime, m_tune)) m_btxok=false;       //Time to stop transmitting
  }

  if(m_mode.left(4)=="WSPR" and
     ((m_ntr==1 and m_rxDone) or (m_ntr==-1 and m_nseq>tx2))) {
    if(m_monitoring) m_rxDone=false;
    if(m_transmitting) {
      WSPR_history(m_freqNominal,-1);
      m_bTxTime=false;                        //Time to stop a WSPR transmission
      m_btxok=false;
    }
    else if (m_ntr != -1) {
      WSPR_scheduling ();
      m_ntr=0;                                //This WSPR Rx sequence is complete
    }
  }

  bool haltedEmpty=false;
  // Calculate Tx tones when needed
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): not in JTTY - its text is the Tx box's, made into tones as it is
     committed (jttytransmit.h), and this block would halt the transmission for an empty message; Tune in the mode
     comes through as ever */
  if(m_mode=="JTTY" && !m_tune) m_restart=false;   // (and a Tx button pressed meanwhile restarts nothing, now or in the next mode)
  if((m_mode!="JTTY" || m_tune) && ((g_iptt==1 && iptt0==0) || m_restart)) {
//----------------------------------------------------------------------
//    printf("%s(%0.1f) Timing transmission start %d %d\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),g_iptt,iptt0);
    QByteArray ba;
    QByteArray ba0;

    if(m_mode.left(4)=="WSPR") {
      m_tx=1-m_tx;
      /* CE3TSK 2026-10-14: the message is wsprmessage.h's - type 3 with the grid's first six characters, and none
         without six: the whole grid went in - an 8 character one sent 3 dBm for 37, a 4 character one ended the
         program */
      QString const msg2 {wspr_message::of (m_config.my_callsign (), m_config.my_grid (), m_dBm, 1 == m_tx, m_grid6)};
      ba=msg2.toLatin1();
    } else {
      QString const txMsg {tx_step::tx_message (m_ntx, {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (),
                                                        ui->tx5->currentText (), ui->tx6->text (), ui->genMsg->text (),
                                                        ui->freeTextMsg->currentText ()})};
      int msgLength=txMsg.trimmed().length();
      /* CE3TSK: SuperFox - "Hounds can call SuperFox only after they have decoded a signal from
         SuperFox" (SuperFox User Guide): a Hound that has not decoded it has no chance of a QSO and
         only adds QRM to the pile-up. The Foxes decoded are those whose $VERIFY$ line the receiver
         printed (readFromStdout) on this dial frequency within the last five minutes
         (superFoxHeardRecently). With no DX call there is no Fox to ask about: that case belongs to
         the rules below (no CQ in Hound mode), which say what is actually wrong. */
      bool const superFoxBlind = superFoxActive () && !m_tune && msgLength > 0 && !m_hisCall.isEmpty ()
                                 && !superFoxHeardRecently (m_hisCall, !m_transmitting);
      auto const halt = tx_step::start_halt (m_tune, msgLength, m_config.my_callsign().isEmpty(), superFoxBlind, m_houndMode,
                                             m_QSOProgress == CALLING, m_ntx);
      if(tx_step::Halt::None != halt) {
        haltedEmpty=true;
        if(m_houndMode) m_currentMessage=txMsg; else m_currentMessage.clear();
        m_txShown.clear ();   // CE3TSK 2026-11-19 (TODO.md 3.-275, the review's P7): nor is the short message sent before this one
        haltTx(tx_step::halt_reason (halt, m_hisCall));
        if(tx_step::Halt::SuperFoxNotDecoded == halt) {
          // the other halts here explain themselves (an empty message, no callsign); this one needs
          // saying. A moment later, because the halt sequence re-shows the watchdog label
          // (update_watchdog_label), which would otherwise sit on top of the first word.
          QString const why {tr ("SuperFox %1 has not been decoded yet: transmission halted").arg (m_hisCall)};
          QTimer::singleShot (300, this, [this, why] {statusBar ()->showMessage (why, 10000);});
        }
      }
	  else { ba=txMsg.toLocal8Bit(); }
    }

    ba2msg(ba,message);
    int ichk=0;
    if (m_lastMessageSent != m_currentMessage
        || m_lastMessageType != m_currentMessageType)
      {
        m_lastMessageSent = m_currentMessage;
        m_lastMessageType = m_currentMessageType;
      }
    m_currentMessageType = 0;
    if(m_tune) { itone[0]=0; }
    else {
      int len1=22;
      if(m_modeTx=="FT8") {
        int i3=0; int n3=0; char ft8msgbits[77]; int ntxhash=1;
        genft8_(message,&i3,&n3,&ntxhash,msgsent,const_cast<char *> (ft8msgbits),const_cast<int *> (itone),37,37);
        int nsym=79; int nsps=4*1920; float fsample=48000.0; float bt=2.0; float f0=ui->TxFreqSpinBox->value() - m_XIT; int icmplx=0; int nwave=nsym*nsps;
        gen_ft8wave_(const_cast<int *>(itone),&nsym,&nsps,&bt,&fsample,&f0,foxcom_.wave,foxcom_.wave,&icmplx,&nwave);
      }
      else if(m_modeTx=="FT4") {
        int ichk=0; char ft4msgbits[77]; int ntxhash=1;
        genft4_(message, &ichk, &ntxhash, msgsent, const_cast<char *> (ft4msgbits),const_cast<int *>(itone),37,37);
        int nsym=103; int nsps=4*576; float fsample=48000.0; float f0=ui->TxFreqSpinBox->value() - m_XIT; int nwave=(nsym+2)*nsps; int icmplx=0;
        gen_ft4wave_(const_cast<int *>(itone),&nsym,&nsps,&fsample,&f0,foxcom_.wave,foxcom_.wave,&icmplx,&nwave);
      }
      /* CE3TSK step 6: FT2 transmits FT4's frame at twice the rate, so it is the SAME message
         coding and the SAME waveform generator - only the symbol length changes, 288 samples at
         12 kHz and so 4*288 at the 48 kHz transmit rate. 103 symbols plus the two ramp symbols
         gen_ft4wave adds is the 105 of the frame. */
      else if(m_modeTx=="FT2") {
        int ichk=0; char ft4msgbits[77]; int ntxhash=1;
        genft4_(message, &ichk, &ntxhash, msgsent, const_cast<char *> (ft4msgbits),const_cast<int *>(itone),37,37);
        int nsym=103; int nsps=4*288; float fsample=48000.0; float f0=ui->TxFreqSpinBox->value() - m_XIT; int nwave=(nsym+2)*nsps; int icmplx=0;
        gen_ft4wave_(const_cast<int *>(itone),&nsym,&nsps,&fsample,&f0,foxcom_.wave,foxcom_.wave,&icmplx,&nwave);
      }
      /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): MSK144 - the frame's 144 tones, or the 40 of a short message
         ("<K1ABC W9XYZ> R+03", which the generator marks with -40 behind them); the modulator sends the frame over and
         over (txstart.h). The message type stays 0, as in the FT modes. WSJT-X's generator says nothing of a message
         the 77-bit packer cannot send, so the packer is asked (txcheck.h) and the answer said as genft8 says it -
         not of a test tone ("@1000": the first tone is then a frequency, which the modulator sends steadily). */
      else if(m_modeTx=="MSK144") {
        int ichk=0; int itype=0;
        genmsk_128_90_(message, &ichk, msgsent, const_cast<int *> (itone), &itype, 37, 37);
        /* (2026-11-18) and a short message goes out only as it is written (msk144feed.h, sh_sendable): the generator
           takes a text with a doubled blank inside the brackets, or with more behind the report, and sends something
           else than it gives back as sent */
        QString const mskText {QString::fromLatin1 (message, 37).trimmed ()};
        if(message[0] != '@' && (itone[40] >= 0 ? tx_check::Kind::Unencodable == txCheck77 (mskText).kind : !msk144::sh_sendable (mskText))) {
          for (int i = 0; i < NUM_MSK144_SYMBOLS; ++i) itone[i] = 0;
          std::memcpy (msgsent, "*** bad message ***                  ", 37);
        }
      }
      /* CE3TSK 2026-12-01 (Q65_PLAN.md step 2): Q65 - the message's 85 tones, 0 the sync tone and 1 to 64 the data's
         (WSJT-X's genq65, through this program's packer: lib/q65/q65_pack77.f90). A message it cannot pack comes
         back as "*** bad message ***" with every tone nought, and is halted below as FT8's. A text beginning with
         "@" is WSJT-X's single tone - its short messages, not in this program (Q65_PLAN.md, decision 7): the
         generator would put a frequency where the first tone stands, so it is refused here as a message that
         cannot be sent. */
      else if(m_modeTx=="Q65") {
        int ichk=0; int i3=-1; int n3=-1; int iflag=0;
        if(message[0] == '@') {
          for (int i = 0; i < q65::symbols (); ++i) itone[i] = 0;
          std::memcpy (msgsent, "*** bad message ***                  ", 37);
        } else {
          /* (2026-12-14, Q65_PLAN.md 8h) Q65 Pileup: the spare 78th bit says "I copied your last transmission" - set when the
             station in DX Call was decoded in the period just received; one transmission takes it; and (decision 37) a
             repeat of the message sent last to him carries that one's flag, so his average adds up one codeword (q65pileup.h) */
          iflag = m_q65PileupFlag.take (q65Pileup (), Radio::base_callsign (ui->dxCallEntry->text ()), QString::fromLatin1 (message, 37).trimmed ());
          genq65_(message, &ichk, msgsent, const_cast<int *> (itone), &i3, &n3, &iflag, 37, 37);
          if (iflag && m_config.write_decoded_debug ()) writeToALLTXT ("Q65 Pileup: the flag sent to " + ui->dxCallEntry->text ());
        }
      }
      else if(m_modeTx=="JT65") { gen65_(message, &ichk, msgsent, const_cast<int *> (itone), &m_currentMessageType, len1, len1); }
      else if(m_modeTx=="JT9") { gen9_(message, &ichk, msgsent, const_cast<int *> (itone), &m_currentMessageType, len1, len1); }
      else if(m_modeTx=="T10") { gen10_(message, &ichk, msgsent, const_cast<int *> (itone), &m_currentMessageType, len1, len1); }							  
      else if(m_mode.left(4)=="WSPR") { genwspr_(message, msgsent, const_cast<int *> (itone), len1, len1); }

      if(m_colorTxMsgButtons && m_mode.left(4)!="WSPR") { if(m_restart) resetTxMsgBtnColor(); setTxMsgBtnColor(); m_txbColorSet=true; }
      msgsent[37]=0;
    }
    m_curMsgTx = QString::fromLatin1 (msgsent);
    // CE3TSK 2026-11-18: a short message (the generator's mark behind its 40 tones) is recorded as it is sent
    m_txShown = (m_modeTx=="MSK144" && !m_tune && itone[40] < 0) ? m_curMsgTx.trimmed () : QString {};
    if(messages_77bit (m_mode)) { m_curMsgTx.remove (QChar {'<'}); m_curMsgTx.remove (QChar {'>'}); }   // CE3TSK 2026-11-17: MSK144 (modetiming.h)
    m_currentMessage = m_curMsgTx;
    if(m_tune) { m_currentMessage = tr("TUNE"); m_currentMessageType = -1; m_nlasttx=0; }
    last_tx_label->setText(tr("LastTx: ") + txShown ().trimmed());
    /* CE3TSK 2026-10-18 (TODO.md 3.-135): a message the 77-bit packer cannot send - unpack77 refuses its own packing
       ("W6/UT5UF AF0G TNX", an RTTY Roundup or telemetry message, typed or sent over UDP) - does not go on the air.
       genft8 hands back "*** bad message ***" with every tone 0, which went out as one steady tone for the whole slot,
       and genft4 left the last message's tones. Halted where the halts above are, at the start of the transmission
       (or on a change during it), as WSJT-X 3.3.0 refuses it (test: tools/ui-check/badmessage.sh) */
    if(!m_tune && !haltedEmpty && messages_77bit (m_modeTx)
       && QByteArray {msgsent}.startsWith ("*** bad message ***")) {
      haltedEmpty=true;
      haltTx("Transmission halted: the message cannot be encoded ");
      QString const why {tr ("The message cannot be encoded: transmission halted")};
      QTimer::singleShot (300, this, [this, why] {statusBar ()->showMessage (why, 10000);});
    }
	
    if(m_restart && !haltedEmpty) {
      QFile f;
      if (openAllTxt (f))
        {
          QTextStream out(&f);
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
              << "  Retransmitting " << qSetRealNumberPrecision (12) << (m_freqNominal / 1.e6)
              << " MHz +" << ui->TxFreqSpinBox->value () <<"Hz  " << m_modeTx
              << ":  " << txShown () << 
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          if(m_config.write_decoded_debug()) {
            QString autoseqa=ui->AutoSeqButton->text(); int indx=autoseqa.length()-1; QString autoseq="AutoSeq"+autoseqa[indx];
            out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
                << "  AF TX/RX " << ui->TxFreqSpinBox->value () << "/" << ui->RxFreqSpinBox->value ()
                << "Hz " << autoseq << (m_autoseq ? "-On" : "-Off") << " AutoTx" 
                << (m_autoTx ? "-On" : "-Off") << " SShotQSO" << (m_singleshot ? "-On" : "-Off")
                << " Hound mode" << (m_houndMode ? "-On" : "-Off") << " Skip Tx1" << (m_skipTx1 ? "-On" : "-Off") <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          }
          f.close();
        }
      if (m_config.TX_messages () || m_autoseq)
        {
          if (tx_step::autoseq_off_at_tx (messageTab (), ui->txrb5->isChecked (), ui->rbFreeText->isChecked (),
                                          m_autoseq, m_Tx5setAutoSeqOff, m_FTsetAutoSeqOff)) { m_wasAutoSeq=true; on_AutoSeqButton_clicked(false); }
          ui->decodedTextBrowser2->displayTransmittedText(txShown (),m_baseCall,Radio::base_callsign (m_hisCall),(m_skipTx1 && !m_houndMode ? "S" : ""),m_modeTx,
                     ui->TxFreqSpinBox->value(),m_config.color_TxMsg(),m_qsoHistory);
        }
    }

    icw[0] = 0;
    auto msg_parts = m_currentMessage.split (' ', SkipEmptyParts);
/*    if (msg_parts.size () > 2) {
      // clean up short code forms
      msg_parts[0].remove (QChar {'<'});
      msg_parts[1].remove (QChar {'>'});
    } */

// m_currentMessageType m_lastMessageType are always 0 in FT8 mode
    auto const is_73 = tx_step::is_73 (m_QSOProgress >= ROGER_REPORT, m_ntx, m_currentMessageType, msg_parts);
    m_sentFirst73 = tx_step::sent_first_73 (is_73, m_lastloggedcall, m_hisCall,
                                            tx_step::message_is_73 (m_lastMessageType, m_lastMessageSent.split (' ', SkipEmptyParts)),
                                            m_lastMessageSent);

    if (m_sentFirst73) {
      if (!lines_have_seconds (m_mode) && m_config.id_after_73 ()) icw[0] = m_ncw;   // CE3TSK 2026-11-17: no CW ID in MSK144 (modetiming.h)
      // with the guard against logging the same call twice in two periods (modetiming.h), which never decides here
      if (tx_step::log_after_73 (m_config.prompt_to_log (), m_config.autolog (), m_tune, m_lastloggedcall, m_hisCall,
                                 m_jtdxtime->currentDateTimeUtc2 ().toMSecsSinceEpoch () - m_lastloggedtime.toMSecsSinceEpoch (),
                                 m_TRperiod)) {
        m_logqso73=true;
        logQSOTimer.start (0);
      }
    }

    if (tx_step::tx_off_after_73 (is_73, m_disable_TX_on_73, m_autoseq)) {
      if (!enableTxButtonTimer.isActive())
        enableTxButtonTimer.start (100);
    }

    if(!lines_have_seconds (m_mode) && m_config.id_interval () >0) {   // modetiming.h: no CW ID in the modes of periods under a minute
      int nmin=(m_sec0-m_secID)/60;
      if(nmin >= m_config.id_interval ()) {
        icw[0]=m_ncw;
        m_secID=m_sec0;
      }
    }

    m_rptSent = tx_step::report_sent (m_currentMessageType, msg_parts, m_config.my_callsign (), m_baseCall, m_rptSent);
    m_restart=false;
//----------------------------------------------------------------------
  } else {
    if (!m_enableTx && m_sentFirst73)
    {
      m_sentFirst73 = false;
      if (1 == messageTab ())
      {
        ui->genMsg->setText(ui->tx6->text());
        m_ntx=7;
        ui->rbGenMsg->setChecked(true);
      }
    }
  }

  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): nor this in JTTY - the DX call cleared for a CQ under AutoSeq, and the
     transmission filed at its start with the period's message: JTTY's over is filed when it has ended, with what
     went out (jttyOver ()). Found by tools/ui-check/jttytx.sh: a line "Transmitting ... JTTY:" with no text. */
  if ((m_mode!="JTTY" || m_tune) && g_iptt == 1 && iptt0 == 0) {
    if(tx_step::watchdog_reset_at_tx (m_config.watchdog (), m_mode.startsWith ("WSPR"), m_curMsgTx, m_msgSent0)) {
      txwatchdog (false);  // in case we are auto sequencing
      m_msgSent0 = m_curMsgTx;
    }
// DX Call window must be empty if CQ msg being transmitted under AutoSeq
    if (tx_step::clear_dx_for_cq (m_autoseq, m_QSOProgress == CALLING, m_ntx, m_hisCall.isEmpty())) clearDXfields(" field cleared, CQ message triggered by AutoSeq");
    if (tx_step::hound_calling_freq (m_houndMode, m_QSOProgress == REPLYING, m_ntx)) m_lastCallingFreq = ui->TxFreqSpinBox->value ();
    if(m_curMsgTx!=m_msgSent0) m_msgSent0=m_curMsgTx;
    if(!m_tune && !haltedEmpty) {
      QFile f;
      if (openAllTxt (f)) {
        QTextStream out(&f);
        if(m_config.write_decoded_debug()) {
          QString autoseqa=ui->AutoSeqButton->text(); int indx=autoseqa.length()-1; QString autoseq="AutoSeq"+autoseqa[indx];
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
              << "  JTDX v" << QCoreApplication::applicationVersion () << revision () <<" Transmitting " << qSetRealNumberPrecision (12)
              << (m_freqNominal / 1.e6) << " MHz + " << ui->TxFreqSpinBox->value () <<"Hz  " << m_modeTx << ":  " << txShown () <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl
#else
                 Qt::endl
#endif
 << "                   "
              << "  AF TX/RX " << ui->TxFreqSpinBox->value () << "/" << ui->RxFreqSpinBox->value ()
              << "Hz " << autoseq << (m_autoseq ? "-On" : "-Off") << " AutoTx" 
              << (m_autoTx ? "-On" : "-Off") << " SShotQSO" << (m_singleshot ? "-On" : "-Off")
              << " Hound mode" << (m_houndMode ? "-On" : "-Off") <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl
#else
                 Qt::endl
#endif
 << " Skip Tx1" << (m_skipTx1 ? "-On" : "-Off")
              << " HaltTxReplyOther" << (m_config.halttxreplyother () ? "-On" : "-Off") <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif
 }
        else {
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
              << "  Transmitting " << qSetRealNumberPrecision (12)
              << (m_freqNominal / 1.e6) << " MHz + " << ui->TxFreqSpinBox->value () <<"Hz  " << m_modeTx << ":  " << txShown () <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif
 }
        f.close();
      }
    }

    if ((m_config.TX_messages () || m_autoseq) && !m_tune) {
      if (tx_step::autoseq_off_at_tx (messageTab (), ui->txrb5->isChecked (), ui->rbFreeText->isChecked (),
                                      m_autoseq, m_Tx5setAutoSeqOff, m_FTsetAutoSeqOff)) { m_wasAutoSeq=true; on_AutoSeqButton_clicked(false); }
      if(!haltedEmpty) ui->decodedTextBrowser2->displayTransmittedText(m_txShown.isEmpty () ? m_curMsgTx : m_txShown,m_baseCall,Radio::base_callsign (m_hisCall),(m_skipTx1 && !m_houndMode ? "S" : ""),m_modeTx,
            ui->TxFreqSpinBox->value(),m_config.color_TxMsg(),m_qsoHistory);
    }
    static_assert (int (CALLING) == tx_step::CALLING && int (REPLYING) == tx_step::REPLYING && int (REPORT) == tx_step::REPORT
                   && int (ROGER_REPORT) == tx_step::ROGER_REPORT && int (ROGERS) == tx_step::ROGERS
                   && int (SIGNOFF) == tx_step::SIGNOFF, "txstep.h's order of QSOProgress");
    m_QSOProgress = static_cast<QSOProgress> (tx_step::progress_of_tx (m_ntx, m_QSOProgress));

    m_transmitting = true;
    m_txPeriod = period_index (0.001 * (m_jtdxtime->currentMSecsSinceEpoch2 () % 86400000), m_TRperiod);   // CE3TSK P7
    if (!m_config.tx_QSY_allowed ()) ui->TxFreqSpinBox->setDisabled(true);
    m_transmittedQSOProgress = m_QSOProgress;
    transmitDisplay (true);
    if(tx_step::filter_off_at_tx (m_filter, m_FilterState, m_QSOProgress, rrrInEffect ())) autoFilter (false);
    statusUpdate ();
  }

  if(tx_step::stop_tx (m_btxok, btxok0, g_iptt, m_haltTrans)) { stopTx(); if(m_haltTrans) m_haltTrans=false; }

  if(m_startAnother) {
    m_startAnother=false;
    on_actionOpen_next_in_directory_triggered();
  }

//Once per second:
  if(nsec != m_sec0) {
    if (tx_step::watchdog_fires (m_config.watchdog (), m_transmitting, m_mode.startsWith ("WSPR"), m_idleMinutes)) {
      txwatchdog (true);       // switch off Enable Tx button
    }
    if(m_tune && m_config.tunetimer() && !m_tuneup) { //shall not count at WSPR band hopping
      QString remtime;
      remtime = QString::asprintf("%.0f s",StopTuneTimer.remainingTime()/1000.0);
      ui->tuneButton->setText(remtime);
    }
    if(m_monitoring or m_transmitting) {
        int isec=int(fmod(tsec,m_TRperiod));
        progressBar->setValue(isec);
    } else {
        progressBar->setValue(0);
    }


    if(m_transmitting) {
      setTxStatusColour ("#ffff33");
      if(m_tune) tx_status_label->setText(tr("Tx: TUNE"));
      else tx_status_label->setText(tr("Tx: ") + (m_txShown.isEmpty () ? m_curMsgTx : m_txShown).trimmed());
	  setProgressBarStyle ();
    } else if(m_monitoring) {
	  if (!m_txwatchdog) {
		setTxStatusColour ("#00ff00");
		QString t=tr("Receiving ");
		tx_status_label->setText(t);
	  }
      transmitDisplay(false);
      setProgressBarStyle ();
    } else {
      /* CE3TSK 2026-09-26, review: stopTx2 () hands the end of a transmission to the controls; this
         once-a-second pass is the net behind it, and it ran only while monitoring - so an end that
         missed stopTx2 with Monitor off left the Mode menu, the Mode buttons and the Tx/Rx frequency
         controls greyed until Monitor was pressed. Outside a transmission it is idempotent. */
      transmitDisplay (false);
      if (!m_diskData && !m_txwatchdog) {
        setTxStatusColour ("");
        tx_status_label->setText("");
        setProgressBarStyle ();
      }
    }
    if(m_transmitting && !m_tune && (m_nseq==10 || m_nseq==11)) { m_lapmyc=1; m_mslastTX = m_jtdxtime->currentMSecsSinceEpoch2(); } //setting twice: make sure it is not skipped
    QDateTime tme = m_jtdxtime->currentDateTimeUtc2();
    QString currentDate = tme.date().toString("dd.MM.yyyy");
    QString utc = tme.time().toString();
    QString hour = tme.time().toString("hh");
    QString minute = tme.time().toString("mm");
    QString second = tme.time().toString("ss");
    int isecond=second.toInt();
    ui->labUTC->setText(utc);
    date_label->setText(currentDate);
	// setting labUTC clock style at start
	if(m_start) setClockStyle(true);
	// setting labUTC clock style at operation
	if (clock_refresh_due(m_mode,isecond)) setClockStyle(false);   // CE3TSK: modetiming.h
	// setting band scheduler
	if((minute.toInt())%5==0 && second == "01" && m_config.usesched() && !m_enableTx) {
      /* CE3TSK 2026-09-26, review: the entry is chosen by bandschedule.h - the chain of ifs here
         compared the fifth entry against the fourth's time and never fired it */
      QVector<ScheduleEntry> const entries {   // test/mode_table.sh holds these rows to entries 1..5
        {m_config.sched_hh_1 (), m_config.sched_mm_1 (), m_config.sched_band_1 (), m_config.sched_mix_1 ()},
        {m_config.sched_hh_2 (), m_config.sched_mm_2 (), m_config.sched_band_2 (), m_config.sched_mix_2 ()},
        {m_config.sched_hh_3 (), m_config.sched_mm_3 (), m_config.sched_band_3 (), m_config.sched_mix_3 ()},
        {m_config.sched_hh_4 (), m_config.sched_mm_4 (), m_config.sched_band_4 (), m_config.sched_mix_4 ()},
        {m_config.sched_hh_5 (), m_config.sched_mm_5 (), m_config.sched_band_5 (), m_config.sched_mix_5 ()}};
      int const due {scheduled_entry (entries, hour, minute)};
      if (due >= 0) set_scheduler (entries[due].band, entries[due].mixed);
    }
    m_sec0=nsec;
    // CE3TSK 2026-10-23 (stationsync.h, the review 2026-10-23, 4): with no decode to come - Monitor off, WSPR - a pending
    // jump has no decode's start to wait for: every second is a moment, the jump made once it is safe for our transmissions
    if (m_stationSync.pending && !station_sync::decodes_come (m_monitoring, m_mode)) stationSyncMoment ();
    if(!m_monitoring and !m_diskData) ui->signal_meter_widget->setValue(0);
    displayDialFrequency ();
    if (m_geometry_restored > 0) { m_geometry_restored -=1;
      /* CE3TSK: the delayed re-restore would undo the clamp applied at start-up */
      if (m_geometry_restored == 0) restoreMainGeometry (); }
    /* CE3TSK: the safety net behind ndecreq. The request counter should make a lost decode
       impossible; this catches anything that still wedges the pair - the decoder killed, a
       shared-memory mishap - and turns a dead session into one lost period. Recreating .lock
       releases the decoder's wait and decodeBusy(false) gives the operator back File -> Open,
       Open next and the Decode button, which is what "hung" looks like from the outside.
       This was in the tree, commented out, with 10 s for FT4 and 18 s for FT8. Those predate
       the pipeline: the clock runs from decode() to <DecodeFinished>, which is 1-2 s in
       practice, but a slow machine on a heavy preset can take far longer, and a watchdog that
       fires during honest work is worse than the fault. The bounds below are far above any
       real decode and still recover within seconds of a wedge. */
    quint64 timeout=120000;
    if(m_mode=="FT4") timeout=30000;
    else if(m_mode=="FT2") timeout=15000;   // CE3TSK
    else if(m_mode=="FT8") timeout=60000;
    if(m_decoderBusy && m_msDecoderStarted>0 && !m_mode.startsWith("WSPR")
       && (m_jtdxtime->currentMSecsSinceEpoch2()-m_msDecoderStarted)>timeout) {
      m_manualDecode=false; ui->DecodeButton->setChecked (false);
      QFile {m_config.temp_dir ().absoluteFilePath (".lock")}.open(QIODevice::ReadWrite);
      decodeBusy(false);
      m_msDecoderStarted=0;   // one recovery per stall, not one per GUI tick
      writeToALLTXT("Decoding forcibly recovered");
    }
  }
  iptt0=g_iptt;
  btxok0=m_btxok;
}               //End of GUIupdate

void MainWindow::set_scheduler(QString const& setto,bool mixed)
{
  QString newband;
  Frequency frq = 0;

  if (setto.contains(",")) { frq = setto.left(setto.indexOf(" ")).replace("*","").replace(",","").toInt(); }
  else { frq = setto.left(setto.indexOf(" ")).replace("*","").replace(".","").toInt(); }

  if (mixed) newband="JT9+JT65";
  else {
    newband=setto.mid(setto.indexOf(" ")+1,4);
    if (newband == "WSPR") newband = "WSPR-2";   // the schedule names it in four letters
  }
  /* CE3TSK 2026-09-26, review: through the mode's ACTION, not its slot, so the scheduler obeys what
     the Mode menu obeys - the contest lock (a scheduled JT65 or FT2 entry took the station out of
     FT8/FT4 mid-contest, with nothing parked to undo it) and the transmit gate. An entry whose mode
     is refused is skipped whole: its frequency belongs to that mode. A name that is no mode changes
     the band only, as before. */
  qsyTo (newband, frq, "Scheduler entry skipped, mode not available now: " + setto, "scheduler");   // CE3TSK 2026-10-20: shared with band hopping
}

/* CE3TSK 2026-10-20: the scheduler's QSY, taken out of set_scheduler () for band hopping: the mode through its action, so
   the contest lock and the transmit gate are obeyed, then the band. A name that is no mode changes the band alone; a mode
   refused skips the whole entry (its frequency belongs to that mode) and says so in ALL.TXT's debug lines. */
bool MainWindow::qsyTo (QString const& mode, Frequency f, QString const& skipped, QString const& from)
{
  if (auto * const action = modeAction (mode)) {
    if (!trigger_if_enabled (action)) {
      if(m_config.write_decoded_debug()) writeToALLTXT(skipped);
      return false;
    }
  }

  m_bandEdited = true;
  band_changed (f); if(m_config.write_decoded_debug()) writeToALLTXT("Band changed from " + from + ", frequency: " + QString::number(f));
  m_wideGraph->setRxBand (m_config.bands ()->find (f));
  return true;
}

void MainWindow::haltTx(QString reason) { m_haltTxWritten=true; writeHaltTxEvent(reason); on_stopTxButton_clicked(); }

void MainWindow::haltTxTuneTimer()
{
  if(m_config.write_decoded_debug()) { writeToALLTXT("Halt Tx triggered: tuning stopped"); m_haltTxWritten=true; }
  on_stopTxButton_clicked();
}

/* CE3TSK: cty.dat or the LoTW user activity file was replaced from Settings. Reading both again
   holds the GUI for about 2.7 s, so while monitoring or transmitting (a transmission turns
   monitoring off) it waits in initLogIfNeeded(), the path a changed wsjtx_log.adi already takes;
   otherwise there is no period to protect. */
/* CE3TSK 2026-11-21 (TODO.md 3.-280, QSL_CONFIRMATIONS_PLAN.md steps 2 and 3): the confirmations downloaded from Club Log,
   read as the log is - My Call's alone when "Use current callsign" is on (D5), from the same date - and with m_logBook's
   country data, so a confirmation and a QSO are judged by one cty.dat. A Club Log export carries no MY_GRIDSQUARE: never
   filtered by grid. The windows get it only while it holds a confirmation: none means no change at all. */
void MainWindow::initConfirmedBook ()
{
  m_confirmedInitNeeded = false;
  if (!m_logBook.countryData ()->loaded ())   // the log not read yet: its first reading calls this again
    {
      m_confirmedInitNeeded = true;
      return;
    }
  /* 2026-11-22: only the files Configuration names - each source's while it holds what the saved token or key (and My Call)
     fetched; none: an empty book. (The operator: "add up both LotW confirmation sources ... so that we get the best sample in
     case something is missing on one side": QRZ.com's LoTW confirmations, read as Club Log's, added to them) */
  m_confirmedFiles = m_config.confirmations_files ();
  QString const own {m_config.callNotif () ? m_config.my_callsign () : ""};
  m_confirmedBook.init (own, "", m_config.timeFrom (), m_confirmedFiles.value (0), m_logBook.countryData ());
  for (int i = 1; i < m_confirmedFiles.size (); ++i)
    {
      LogBook other;
      other.init (own, "", m_config.timeFrom (), m_confirmedFiles[i], m_logBook.countryData ());
      m_confirmedBook.addAll (other);
    }
  int const confirmed {m_confirmedBook.get_qso_count ()};
  /* 2026-12-19 (TODO.md 3.-399, the operator: "the downloaded lotw confirmed QSOs also get marked as worked in JTDX_contest
     installations that do not have the complete adif file"): the confirmed QSOs the log lacks, in a book of their own that
     m_logBook asks too - every worked question of the windows, the ranking and the sequencer, outside a contest (the contest
     log is asked then). Always, no box (the operator's choice), and from any of My Grids: no download carries
     MY_GRIDSQUARE. Where the log holds the QSO its record counts, so a complete log answers as before */
  m_confirmedOnlyBook.init (own, "", m_config.timeFrom (), QString {}, m_logBook.countryData ());
  int const unlogged {m_confirmedOnlyBook.takeMissing (m_confirmedBook, m_logBook)};
  m_logBook.alsoWorked (&m_confirmedOnlyBook);
  /* 2026-11-22 (the operator): the log's QSOs from the newest confirmed QSO's day on count as confirmed for now - and each
     QSO logged from now on (acceptQSO2): Club Log cannot hold their confirmations yet. In a book of their own (D12): no
     LoTW confirmation - the violet tier asks both books, the LoTW-confirmed colour the confirmations alone */
  m_pendingBook.init (own, "", m_config.timeFrom (), QString {}, m_logBook.countryData ());
  m_confirmedFrom = m_pendingBook.takePending (m_confirmedBook, m_logBook);
  ui->decodedTextBrowser->setConfirmations (&m_confirmedBook, &m_pendingBook);    // taken only while it holds a QSO (the window's rule)
  ui->decodedTextBrowser2->setConfirmations (&m_confirmedBook, &m_pendingBook);
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Confirmations: %1 QSOs from %2, the log's QSOs from %3 on pending (%4), %5 not in the log count as worked"}
                                                      .arg (confirmed).arg (m_confirmedFiles.isEmpty () ? QString {"none"} : m_confirmedFiles.join (" and "), m_confirmedFrom)
                                                      .arg (m_pendingBook.get_qso_count ()).arg (unlogged));
}

/* CE3TSK 2026-11-24 (TODO.md 3.-293, the review): eQSL's member list downloaded - read at the next quiet moment, as the data
   files are, and alone: the log and the contest log are not read again for it (its weekly download read them all,
   three quarters into a period) */
void MainWindow::eqslMembersUpdated ()
{
  m_eqslMembersDue = true;
  if (!m_monitoring && !m_transmitting) initLogIfNeeded ();
}

void MainWindow::dataFilesUpdated ()
{
  m_logInitNeeded = true;
  m_dataFilesChanged = true;
  if (!m_monitoring && !m_transmitting) initLogIfNeeded ();
}

void MainWindow::logChanged()
{
  if(!m_qsoLogged) {
    m_logInitNeeded = true;
//workaround to handle file overwriting scenario under Linux
#ifndef WIN32
    QFileInfo checkFile(m_dataDir.absoluteFilePath ("wsjtx_log.adi"));
        int counter=0;
    while(!checkFile.exists() && counter<15) { std::this_thread::sleep_for(std::chrono::milliseconds(10)); counter++; }
    fsWatcher->addPath(m_dataDir.absoluteFilePath ("wsjtx_log.adi"));
#endif
  }
  else m_qsoLogged=false;
}

void MainWindow::startTx2()
{
//  for(int i=0; i<15; i++) { // workaround to modulator start failure
//    if(i==1) QThread::currentThread()->msleep(5);
//    else if(i>1) QThread::currentThread()->msleep(10);
//    printf("%s(%0.1f) Timing modulator",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset());
    bool modulator_active;
    bool tci_active = m_tci;
    if (tci_active) modulator_active=m_tci_mod_active;
    else modulator_active=m_modulator->isActive ();
    /* CE3TSK 2026-12-05 (TODO.md 3.-362, 3.-363; txstep.h, audio_start): no audio for a transmission halted or ended
       since its PTT went up, and a modulator found active does not end the start - it is started anew */
    auto const audio = tx_step::audio_start (g_iptt, modulator_active);
    if (tx_step::AudioStart::None == audio) {
      if(m_config.write_decoded_debug()) writeToALLTXT("MainWindow::startTx2(): no audio started, the transmission was halted or has ended");
      return;
    }
    if (tx_step::AudioStart::StartAnew == audio) {
      if(m_config.write_decoded_debug()) writeToALLTXT("MainWindow::startTx2(): the modulator was still active, started anew");
      // the sound card's modulator stops itself at a start (Modulator::start ()); TCI's does not: its stop goes first
      if (tci_active) Q_EMIT m_config.transceiver_modulator_stop ();
    }
    { // TODO - not thread safe: setSpread () across threads - since 3.-362 with the modulator possibly active
      double fSpread=0.0;
      double snr=99.0;
      QString t=ui->tx5->currentText();
      if(t.left(1)=="#") fSpread=t.mid(1,5).toDouble();
      if (tci_active) Q_EMIT m_config.transceiver_spread(fSpread);
      else m_modulator->setSpread(fSpread); // TODO - not thread safe
      t=ui->tx6->text();
      if(t.left(1)=="#") snr=t.mid(1,5).toDouble();
      if(snr>0.0 or snr < -50.0) snr=99.0;
      transmit (snr);
      // CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3, G6): a QSO under way that no source here places - QRZ.com asked now
      if (!m_tune && !m_hisCall.isEmpty ()) askQrzGrid (m_hisCall);
//      printf(" started %s\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str());
      if(m_config.write_decoded_debug()) writeToALLTXT("Modulator started");
//      QThread::currentThread()->setPriority(QThread::HighPriority);
      ui->signal_meter_widget->setValue(0);

      if(m_mode.left(4)=="WSPR" and !m_tune) {
        if (m_config.TX_messages ()) {
          t = " Transmitting " + m_mode + " ----------------------- " + m_config.bands ()->find (m_freqNominal);
          t=WSPR_hhmm(0) + ' ' + t.rightJustified (66, '-');
          ui->decodedTextBrowser->appendText(t,Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle),0," ",Radio::convert_dark("#000000",m_useDarkStyle));
        }

        QFile f {m_dataDir.absoluteFilePath ("ALL_WSPR.TXT")};
        if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
          QTextStream out(&f);
          out << m_jtdxtime->currentDateTimeUtc2().toString("yyMMdd hhmm")
              << "  Transmitting " << qSetRealNumberPrecision (12) << (m_freqNominal / 1.e6) << " MHz:  "
              << txShown () << "  " + m_mode <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

          f.close();
        } else {
          JTDXMessageBox::warning_message (this, "", tr ("File Open Error")
                                       , tr ("Cannot open \"%1\" for append: %2")
                                       .arg (f.fileName ()).arg (f.errorString ()));
        }
      }
      return;
    }
}

void MainWindow::stopTx()
{
  ptt1Timer.stop ();   // CE3TSK 2026-12-05 (TODO.md 3.-362): no audio starts behind a transmission's end (txstep.h, audio_start)
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): a JTTY transmission ends here as every transmission does - whoever
     asked: Halt Tx, the Tx watchdog, the SWR halt, the transmit object itself. The object is told (what is queued
     is cancelled, its life cycle ends) and JTTY's audio device is stopped. */
  bool const jttyTx {jttyTransmitting ()};
  if (m_jttyTx) m_jttyTx->stopped ();
  if (jttyTx) Q_EMIT jttyEndStream ();
  if (m_tci) Q_EMIT m_config.transceiver_modulator_stop();
  else Q_EMIT endTransmitMessage ();
  m_btxok = false;
  m_transmitting = false;
  ui->TxFreqSpinBox->setDisabled(false);
  g_iptt=0;
  if (!m_txwatchdog) {
	  setTxStatusColour ("");
	  tx_status_label->setText("");
  }
  if (m_tci) ptt0Timer.start(0); else {
    ptt0Timer.start(200);                //Sequencer delay
    if(!m_monitoroff) monitorForTx (true);
    statusUpdate ();
    m_secTxStopped=m_jtdxtime->currentMSecsSinceEpoch2()/1000;
  }
  waitCallCounted ();   // CE3TSK 2026-10-21: Wait and Call - one of its calls (waitcall.h)
}

void MainWindow::stopTx2()
{
  Q_EMIT m_config.transceiver_ptt (false);      //Lower PTT
  if (m_jttyTx) m_jttyTx->released ();          // CE3TSK 2026-12-07 (JTTY step 2a): the next JTTY transmission may begin
  /* CE3TSK 2026-10-15 (TODO 3.-107, item 9 (c)): a QSY the PTT held back goes now, after the PTT command and once this
     has run (monitoring back for TCI too), as a band click outside a transmission - band_changed () tells the decoder
     and the rig (rigreport.h). 2026-10-16 (TODO 3.-113, the review 3.-111 G3): taken when that call runs, not here -
     WSPR's band hop below sends its own band first, and a QSY taken here then moved the rig back to the band clicked
     during the transmission; a band change since (band_changed (), or one at the rig) has dropped it */
  if (m_pendingQsy.pending ()) QTimer::singleShot (0, this, [this] {
      Radio::Frequency pendingQsy {0};
      if (!m_pendingQsy.take (&pendingQsy)) return;
      m_bandEdited = true; band_changed (pendingQsy);
      if(m_config.write_decoded_debug()) writeToALLTXT("Band changed after the transmission (a QSY the PTT held back), frequency: " + QString::number(pendingQsy));
    });
  if (m_tci) {
    if(!m_monitoroff) monitorForTx (true);
    statusUpdate ();
    m_secTxStopped=m_jtdxtime->currentMSecsSinceEpoch2()/1000;
  }
//  QThread::currentThread()->setPriority(QThread::HighPriority);
  if(m_mode.left(4)=="WSPR" and m_ntr==-1 and !m_tuneup) {
    m_wideGraph->setWSPRtransmitted();
    WSPR_scheduling ();
    m_ntr=0;
  }
  last_tx_label->setText(tr("LastTx: ") + txShown ().trimmed());
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): a JTTY over is as long as the operator made it - shown as far as a
     quarter of the status bar, and whole in the tool tip (as WSJT-X shows it) */
  last_tx_label->setToolTip (m_mode == "JTTY" ? last_tx_label->text () : QString {});
  if (m_mode == "JTTY")
    last_tx_label->setText (last_tx_label->fontMetrics ().elidedText (last_tx_label->text (), Qt::ElideRight, qMax (150, statusBar ()->width () / 4)));
  /* CE3TSK 2026-09-26, review: the controls come back as the PTT drops, not up to a second later
     at guiUpdate's next pass. That pass stays as the net for an end that never comes through here
     (Halt pressed before the PTT rose), and a transmission already begun again makes this a no-op. */
  transmitDisplay (false);
}

void MainWindow::RxQSY()
{
  // this appears to be a null directive
  if (m_config.is_transceiver_online ()) {
    Q_EMIT m_config.transceiver_frequency(m_freqNominal);
  }
}

void MainWindow::ba2msg(QByteArray ba, char message[])             //ba2msg()
{
  int iz=ba.length();
  for(int i=0; i<37; i++) {
    if(i<iz) {
//      if(int(ba[i])>=97 and int(ba[i])<=122) ba[i]=int(ba[i])-32;
      message[i]=ba[i];
    } else {
      message[i]=32;
    }
  }
  message[37]=0;
}

/* CE3TSK: the ONE place m_txFirst changes after start-up. While S-Hound holds the period every
   request is refused - the button's, the shortcuts', a double click's, whatever is added later -
   except S-Hound's own (m_txPeriodForcing). Guarding the writers one by one is the pattern that
   failed twice that day (the RX box, the Tx=Rx lock). syncButton: also set the button's state;
   false for callers that are, or go through, the button's own click. */
bool MainWindow::setTxFirst (bool first, bool syncButton)
{
  if (superFoxActive () && !m_txPeriodForcing) return false;
  m_txFirst = first;
  if (syncButton) ui->TxMinuteButton->setChecked (first);
  return true;
}

void MainWindow::on_TxMinuteButton_clicked(bool checked)        //TxFirst
{
  if (!setTxFirst (checked, false)) { ui->TxMinuteButton->setChecked (m_txFirst); return; }   // CE3TSK: refused: the button shows what holds
  if(m_transmitting && m_config.write_decoded_debug()) writeToALLTXT("Tx halted: period changed via TX period button");
  if (m_txGenerated != checked && m_enableTx && m_autoseq)  clearDX (" cleared, Tx Minute button clicked");
  setMinButton();
}

void MainWindow::on_rrrCheckBox_stateChanged(int nrrr)        //RRR or RR73
{
  m_rrr = (nrrr==2);
  mskShLabel ();   // CE3TSK 2026-11-18: "RRR" or "RR73" - and "RRR" while MSK144 sends short messages
  ui->rrr1CheckBox->setChecked(m_rrr);
  if(ui->genMsg->text().contains (" RRR") || ui->genMsg->text().contains (" RR73")) on_pbSendRRR_clicked();
}

void MainWindow::on_rrr1CheckBox_stateChanged(int nrrr)        //RRR or RR73
{
  m_rrr = (nrrr==2);
  mskShLabel ();   // CE3TSK 2026-11-18: as the other box's slot
  ui->rrrCheckBox->setChecked(m_rrr);
  if(!ui->tx4->text().isEmpty ()) genStdMsgs(m_rpt); // can change message for non tx4 transmission?
}

void MainWindow::set_ntx(int n) { m_ntx=n; m_nlasttx=n; } //set_ntx()

void MainWindow::on_txb1_clicked()                                //txb1
{
  m_ntx=1;
  m_QSOProgress = REPLYING;
  m_nlasttx=1;
  ui->txrb1->setChecked(true);
  if (m_transmitting) m_restart=true;
}

void MainWindow::on_txb2_clicked()                                //txb2
{
  m_ntx=2;
  m_QSOProgress = REPORT;
  m_nlasttx=2;
  ui->txrb2->setChecked(true);
  if (m_transmitting) m_restart=true;
}

void MainWindow::on_txb3_clicked()                                //txb3
{
  m_ntx=3;
  m_QSOProgress = ROGER_REPORT;
  m_nlasttx=3;
  ui->txrb3->setChecked(true);
  if (m_transmitting) m_restart=true;
}

void MainWindow::on_txb4_clicked()                                //txb4
{
  m_ntx=4;
  m_QSOProgress = ROGERS;
  m_nlasttx=4;
  ui->txrb4->setChecked(true);
  if (m_transmitting) m_restart=true;
}

void MainWindow::on_txb5_clicked()                                //txb5
{
  m_ntx=5;
  m_QSOProgress = SIGNOFF;
  m_nlasttx=5;
  ui->txrb5->setChecked(true);
  if (m_transmitting) m_restart=true;
}

void MainWindow::on_txb6_clicked()                                //txb6
{
  if(!m_hisCall.isEmpty()) clearDXfields(" field cleared, SLOT on_txb6_clicked()");
//added on 20180907 step .92_33 needs in testing
  ui->labAz->setText("");
  ui->labDist->setText("");
  ui->tx1->setText("");
  ui->tx2->setText("");
  ui->tx3->setText("");
  ui->tx4->setText("");
  ui->tx5->setCurrentText("");
  ui->genMsg->setText("");
//
  if(!m_autoseq && m_wasAutoSeq) { m_wasAutoSeq=false; on_AutoSeqButton_clicked(true); }
  if (m_spotDXsummit){
     ui->pbSpotDXCall->setText(tr("DX Call"));
     m_dxCallHidden=false;   // CE3TSK
     if(m_config.spot_to_dxsummit()) { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#c4c4ff",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
     else { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#aabec8",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
     m_spotDXsummit=false;
  }
  m_ntx=6;
  m_QSOProgress = CALLING;
  m_nlasttx=6;
  ui->txrb6->setChecked(true);
  ui->genMsg->setText(ui->tx6->text()); // directional CQ tab1/tab2 sync
  if (m_transmitting) m_restart=true;
}

void MainWindow::doubleClickOnCall(bool alt, bool ctrl)
{
  txwatchdog (false);
  QTextCursor cursor;
  QString t;                         //Full contents
  if(m_decodedText2) {
    cursor=ui->decodedTextBrowser->textCursor();
    t= ui->decodedTextBrowser->toPlainText();
  } else {
    cursor=ui->decodedTextBrowser2->textCursor();
    t= ui->decodedTextBrowser2->toPlainText();
  }
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, its review): a JTTY line is no decode line - read as one, a double click
     on it set the Rx frequency to 0 and filled the DX call and the messages from its text, in the mode and after it
     was left. Nothing is done with it here until step 2 gives the click its meaning in the mode. */
  if (JttyLines::isLine (cursor.block ()))
    {
      // (step 2c) in the mode it has WSJT-X's meanings; the window clicked is the one whose cursor was taken above
      jttyLineClicked (m_decodedText2 ? ui->decodedTextBrowser : ui->decodedTextBrowser2);
      return;
    }
  cursor.select(QTextCursor::LineUnderCursor);
  int position {cursor.position()};

  QString messages;
  if(!m_decodedText2) messages = ui->decodedTextBrowser2->toPlainText();
  if(m_decodedText2) messages = ui->decodedTextBrowser->toPlainText();
  processMessage(messages, position, alt, ctrl);
}

void MainWindow::doubleClickOnCall2(bool alt, bool ctrl)
{
  m_decodedText2=true;
  doubleClickOnCall(alt,ctrl);
  m_decodedText2=false;
}

void MainWindow::processMessage(QString const& messages, int position, bool alt, bool ctrl)
{
//QString result;
//QTextStream(&result) << position;
//msgBox (result);
  QString t1 = messages.left(position);              //contents up to \n on selected line
  int i1=t1.lastIndexOf("\n") + 1;       //points to first char of line
  QString t2 = messages.mid(i1,position-i1+2).replace("\n","   ");         //selected line
  QString t2disp;
  bool period_changed = false;
  bool tx_message = false;
  auto tcut = t2;
  
  if (!lines_have_seconds (m_mode)) {   // CE3TSK 2026-11-17: modetiming.h - MSK144's lines too
    t2disp=t2.left(40)+"     "+t2.mid(40,1);
    tcut.remove(0,21);
    tx_message = t2.mid(6,2) == "Tx";
  } else {
    t2disp=t2.left(50);
    tcut.remove(0,23);
    tx_message = t2.mid(8,2) == "Tx";
  }
  
  /* CE3TSK: WW Digi contest - a double click on a message that ends in a signal report does
     nothing at all. The exchange is the grid, so such a station is not in the contest (item 26
     drops the QSO and skips him); starting one by hand would only repeat the deadlock, and the
     click is far more likely to be a slip than a decision. Deliberately the first thing in
     here, before the period logic below touches m_txFirst or the Tx minute button. A click on
     any other line of the same station - his CQ, his grid - still works and still overrules the
     five minute skip, which is the operator's way in. */
  if (m_contest.rejectsReports && contest_report_message (contest_displayed_message (t2, m_mode.startsWith ("FT"))))
    {
      if (m_config.write_decoded_debug ())
        writeToALLTXT ("contest: double click ignored, signal report message " + t2.trimmed ());
      return;
    }

  QString t2a;
  t2a = t2;
  DecodedText decodedtext {t2a,this};

  bool addWanted = (alt && ctrl);
  if(!addWanted) {
//    int nmod=decodedtext.timeInSeconds () % (2*int(m_TRperiod));
    /* CE3TSK 2026-10-19 (TODO.md section 7, 1f; 3.-142): the sequencer's decisions on a clicked line are pickstep.h's -
       our period, the line taken, the Tx frequency, the DX call, the answer, the filter and the restart */
    bool const lineTxFirst = pick_step::tx_first_for_line (decodedtext.timeInSeconds(), m_TRperiod);
//    printf ("periods %d,%f,%d,%s,%d\n",decodedtext.timeInSeconds (),m_TRperiod,nmod,t2.mid(6,4).toStdString().c_str(),tx_message);
    if (pick_step::period_change (m_txFirst, lineTxFirst, tx_message) && setTxFirst (lineTxFirst, false)) {   // CE3TSK: refused in S-Hound - the period is the Fox's to decide, not the clicked line's
//      ui->TxMinuteButton->setChecked(m_txFirst);
//      an attempt to provide stable UDP Reply operation:
      if(m_txFirst && !ui->TxMinuteButton->isChecked()) ui->TxMinuteButton->click();
      else if(!m_txFirst && ui->TxMinuteButton->isChecked()) ui->TxMinuteButton->click();
//      setMinButton();
      period_changed = true;
      if(m_transmitting && m_config.write_decoded_debug()) writeToALLTXT("Tx halted: period changed via message click");
    }
  }

  /* CE3TSK 2026-11-18 (MSK144_PLAN.md section 17): a short message of MSK144, "<CE3TSK K1ABC> R+03", is read here as
     the long one it stands for (msk144feed.h). The line's words are taken as they stand below, and "<CE3TSK" was
     nobody's call: his roger, RRR or 73 was answered as a CQ - with Tx1. (The sequencer's own pass reads a line
     through DecodedText, which drops the brackets.) */
  QString const lineRead {m_mode == "MSK144" ? msk144::sh_line_plain (decodedtext.string ()) : decodedtext.string ()};
  auto t3 = lineRead.left(47);
  auto t4 = t3.replace (QRegularExpression {" CQ ([A-Z]{1,2}|[0-9]{3,3}) "}, " CQ_\\1 ").split (" ", SkipEmptyParts);
  if(t4.size () < 6) return;             //Skip the rest if no decoded text


  QString hiscall;
  QString hisgrid;
  decodedtext.deCallAndGrid(/*out*/hiscall,hisgrid);

  if(addWanted) {
    if(!hiscall.isEmpty() && hiscall != m_hisCall && hiscall != m_config.my_callsign()) {
      QString t5{""}; if(messages_77bit (m_mode)) t5=hiscall; else t5=Radio::base_callsign(hiscall);
      QString t6{""};
      if(m_wantedCall.isEmpty())  ui->wantedCall->setText(t5);
      else if(m_wantedCallList.length()<20 && !m_wantedCall.startsWith(t5+",") && !m_wantedCall.endsWith(","+t5) 
              && !m_wantedCall.contains(","+t5+",")) { t6 = m_wantedCall; ui->wantedCall->setText(t6.append(","+t5)); }
    }
    return;
  }

  if (!pick_step::takes_line (Radio::is_callsign (hiscall), t4, m_baseCall))   // not from a QSO partner, nor "<our-call> 73"
    {
      qDebug () << "Not processing message - hiscall:" << hiscall << "hisgrid:" << hisgrid;
//SNR from free messages to report for operation with special callsigns in the manual mode
	  if (!m_autoseq) {
         QString rpt = decodedtext.report();
         ui->rptSpinBox->setValue(rpt.toInt());
         genStdMsgs(rpt);
      }
      return;
    }
  QString curBand;
  QString prevmodeTx = m_modeTx;
  // only allow automatic mode changes between JT9 and JT65, and when not transmitting
  if (!m_transmitting and m_mode == "JT9+JT65") {
      if (decodedtext.isJT9())
        {
          if (m_modeTx != "JT9" && m_config.pwrBandTxMemory() && !m_tune)
            {
              curBand = ui->bandComboBox->currentText()+m_mode;
              if (m_pwrBandTxMemory.contains(curBand))
                {
                  ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt());
                }
              else if (m_outAttenuationRestored)
                {
                  m_pwrBandTxMemory[curBand] = ui->outAttenuation->value();   /* CE3TSK: never the .ui default */
                }
            }
          m_modeTx="JT9";
          ui->pbTxMode->setText("Tx JT9  @");
          m_wideGraph->setModeTx(m_modeTx);
        } 
      else if (decodedtext.isJT65())
        {
          if (m_modeTx != "JT65" && m_config.pwrBandTxMemory() && !m_tune)
            {
              curBand = ui->bandComboBox->currentText()+"JT65";
              if (m_pwrBandTxMemory.contains(curBand))
                {
//                  printf("auto mode changed %s JT65 %s:%d\n",m_mode.toStdString().c_str(),curBand.toStdString().c_str(),m_pwrBandTxMemory[curBand].toInt());
                  ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt());
                }
              else if (m_outAttenuationRestored)
                {
                  m_pwrBandTxMemory[curBand] = ui->outAttenuation->value();   /* CE3TSK: never the .ui default */
                }
            }
          m_modeTx="JT65";
          ui->pbTxMode->setText("Tx JT65  #");
          m_wideGraph->setModeTx(m_modeTx);
        }
    } else if ((decodedtext.isJT9 () and m_modeTx != "JT9") or
               (decodedtext.isJT65 () and m_modeTx != "JT65")) {
      // if we are not allowing mode change then don't process decode
      return;
    }

  int frequency = decodedtext.frequencyOffset();
  QString firstcall = decodedtext.call();
  bool TxModeChanged = false;
  if (m_mode == "JT9+JT65") {
	if((decodedtext.isJT9 () and prevmodeTx != "JT9") or (decodedtext.isJT65 () and prevmodeTx != "JT65")) {
      TxModeChanged = true; on_spotLineEdit_textChanged(ui->spotLineEdit->text()); 
    }
  }

  // Don't change Tx freq if in a fast mode;
  // unless m_lockTxFreq is true or CTRL is held down
  if (pick_step::tx_freq_follows (txLockInEffect (), ctrl, TxModeChanged)) {   // CE3TSK
     if (ui->TxFreqSpinBox->isEnabled ()) {
        ui->TxFreqSpinBox->setValue(frequency);
     } else {
        return;
     }
  }

  int i9=m_QSOText.indexOf(decodedtext.string());
  if (i9<0 and !decodedtext.isTX() and m_decodedText2) {
    DecodedText decodedtext {t2disp,this};
    /* CE3TSK 2026-09-30: the copy keeps its marks (phantomdecodes.h) - read back as the replay reads it */
    decodedtext.setVerdict (windowVerdict (t2disp));
    decodedtext.setWindowCopy (true);   // CE3TSK 2026-11-22: its mark is the window's (the line's tooltip)
	if (!t2.contains (m_baseCall) || !m_showMyCallMsgRxWindow) {
		/* CE3TSK 2026-10-23 (TODO.md 3.-191): the line the operator picked is drawn whatever Misc > Hide clear phantom
		   messages says - it was in the window when it was picked, the entry switched on since */
		ui->decodedTextBrowser2->setHideClearPhantoms (false);
		ui->decodedTextBrowser2->displayDecodedText(&decodedtext
                                                  ,m_baseCall
                                                  ,Radio::base_callsign (m_hisCall)
                                                  ,contest_report::exchange_grid (m_hisGrid, m_hisGridFromCall3, m_contest.running)   // CE3TSK 2026-11-03 (TODO.md 3.-224)
                                                  ,m_notified
                                                  ,(m_contest.running ? m_contestLog : m_logBook)
                                                  ,m_qsoHistory2
                                                  ,m_qsoHistory
                                                  ,m_freqNominal
                                                  ,m_mode
                                                  ,m_bypassRxfFilters
                                                  ,m_bypassAllFilters
                                                  ,m_wideGraph->rxFreq());
		ui->decodedTextBrowser2->setHideClearPhantoms (m_hideClearPhantoms);
	}
      m_QSOText=decodedtext.string();
  }

  if (ui->RxFreqSpinBox->isEnabled ())
    {
      ui->RxFreqSpinBox->setValue (frequency); //Set Rx freq
    }
  if (decodedtext.isTX())
    {
      if (ctrl && ui->TxFreqSpinBox->isEnabled ())
        {
          ui->TxFreqSpinBox->setValue(frequency); //Set Tx freq
        }
      return;
    }

  // prior DX call (possible QSO partner)
  auto qso_partner_base_call = Radio::base_callsign (m_hisCall);
  bool call_changed = false;
  auto base_call = Radio::base_callsign (hiscall);
  if (pick_step::call_changes (base_call, Radio::base_callsign (m_hisCall), hiscall))
    {
  // his base call different or his call more qualified
  // i.e. compound version of same base call
      if (!m_hisGrid.isEmpty()) ui->dxGridEntry->clear();
      i1=m_qsoHistory.reset_count(hiscall);
      if (m_callToClipboard) clipboard->setText(hiscall);
      ui->dxCallEntry->setText(hiscall); setDxCallEntryColour ("#ffffff");
      call_changed = true;
      onCallPickedByHand (base_call);   /* CE3TSK: the operator's own choice overrides the policy */
      m_contestIgnore.remove (base_call);   /* CE3TSK: ... and the contest's report-message skip */
    }
  if (gridOK(hisgrid)) {
    if(m_hisGrid.left(4) != hisgrid) ui->dxGridEntry->setText(hisgrid);
  }
  /* CE3TSK 2026-10-05: a message without a grid ("9Z4NM KJ6LRN RR73" double-clicked) takes the grid this very call
     sent earlier this session - QsoHistory::gridSentBy, which the decode windows read its US state from - before
     CALL3.TXT. Without it the QSO was logged without a grid, and Worked All States, which places a QSO by its logged
     grid, counted it for no state although its decodes read "USA, CA". */
  if (m_hisGrid.isEmpty ()) {
    QString const sent = m_qsoHistory.gridSentBy (hiscall);
    if (gridOK (sent)) ui->dxGridEntry->setText (sent);
  }
  if (m_hisGrid.isEmpty ())
    lookup();

  QString rpt = decodedtext.report();
  ui->rptSpinBox->setValue(rpt.toInt());
  genStdMsgs(rpt);

// Determine appropriate response to received message
  auto dtext = " " + lineRead + " ";   // (2026-11-18) a short message of MSK144 as the long one it stands for
  auto const kind = pick_step::kind_of (dtext, m_baseCall, firstcall, t4);
  if (pick_step::Kind::ToMe == kind)
    {
      /* CE3TSK: the choice of the answer lives in contestreply.h (unit test test_reply): the
         WW Digi contest answers a caller's grid with Tx3 "R GRID", everything else as JTDX did */
      int const tx = pick_step::tx_to_me (t4, m_contest.gridExchange, t4.size () > 7 && gridOK (t4.at (7)));
      m_ntx = tx; m_nlasttx = tx;
      m_QSOProgress = static_cast<QSOProgress> (pick_step::progress_to_me (tx));
      switch (tx) {
        case 5: ui->txrb5->setChecked(true); break;
        case 4: ui->txrb4->setChecked(true); break;
        case 3: ui->txrb3->setChecked(true); break;
        default: ui->txrb2->setChecked(true); break;
      }
      if(messageTab ()==1) {
        if (tx == 5) ui->genMsg->setText(ui->tx5->currentText());
        else if (tx == 4) ui->genMsg->setText(ui->tx4->text());
        else if (tx == 3) ui->genMsg->setText(ui->tx3->text());
        else ui->genMsg->setText(ui->tx2->text());
        m_ntx=7;
        ui->rbGenMsg->setChecked(true);
      }
    QString rpt_type;
    decodedtext.report(m_baseCall,
      Radio::base_callsign(m_hisCall), m_rptRcvd, rpt_type,m_contest.gridExchange);
    }
  else if (pick_step::Kind::De73 == kind && base_call == qso_partner_base_call) {
      // 73 back to compound call holder
      m_ntx=5;
      m_QSOProgress = SIGNOFF;
      m_nlasttx=5;
      ui->txrb5->setChecked(true);
      if(messageTab ()==1) {
        ui->genMsg->setText(ui->tx5->currentText());
        m_ntx=7;
        ui->rbGenMsg->setChecked(true);
      }
  }
  else // a DE ... 73 of another station, treated like a CQ/QRZ, or myCall not in msg
    {
      int const tx = pick_step::first_tx (m_skipTx1, m_houndMode);
      if(0 == messageTab ()) m_ntx=tx;
      if (pick_step::Kind::Other == kind && 2 == tx && call_changed) m_qsoHistory.remove(hiscall); //prevent braking Auto Sequence by QSO history values 
      m_QSOProgress = static_cast<QSOProgress> (pick_step::progress_of_first (tx));
      m_nlasttx=tx;
      (2 == tx ? ui->txrb2 : ui->txrb1)->setChecked(true);
      if(1 == messageTab ()) {
        ui->genMsg->setText((2 == tx ? ui->tx2 : ui->tx1)->text());
        m_ntx=7;
        ui->rbGenMsg->setChecked(true);
      }
    }
  //RX3ASP request for manually toggling Enable Tx under AutoSeq while AutoTx is switched off
  if(pick_step::auto_filter_on_pick (m_autofilter, m_autoseq, m_filter, m_QSOProgress)) autoFilter (true);
  if(pick_step::restart_on_pick (m_transmitting, period_changed)) m_restart=true;
//  if(m_autoTx && !alt) enableTx_mode(true);
// an attempt to provide stable UDP Reply operation:
  if(m_autoTx && !alt) { if(!ui->enableTxButton->isChecked()) ui->enableTxButton->click(); }
  if(alt && m_enableTx) haltTx("TX halted: ALT modifier is used at double click on message ");
  if(m_config.write_decoded_debug()) {
    QString EnTXstate = m_enableTx ? "On" : "OFF"; QString AuTXstate = m_autoTx ? "On" : "OFF";
    writeToALLTXT("double click on call processed: " + hiscall + "; EnableTx " + EnTXstate + ", AutoTx " + AuTXstate);
  }
  if(!ui->spotLineEdit->text().isEmpty() && ui->spotLineEdit->text().contains("#")) on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

bool MainWindow::stdCall(QString const& w)
{
  return std_call::standard (w);   // CE3TSK 2026-11-13 (TODO.md 3.-251): the expression in stdcall.h, shared with DisplayText
}

void MainWindow::ScrollBarPosition(int n) { m_position=n; }

void MainWindow::on_S_meter_button_clicked(bool checked)
{
  ui->S_meter_button->setText(Radio::convert_Smeter(m_rigState.level(),checked));
}

/* CE3TSK: WW Digi contest - true when the contest is selected but the station grid is
   missing or malformed, so no valid 4 character exchange can be built. A placeholder grid
   is deliberately not substituted: it would reach the other operator's log as a real
   exchange. Refuse to transmit instead. */
bool MainWindow::noGridToExchange ()
{
  /* (2026-11-07, TODO.md 3.-231 review) a grid exchange, and any contest that runs: the FT Challenge's exchange is the grid in Tx1 and
     the CQ, and without it every partner would log us with ZZ00 */
  return (m_contest.gridExchange || m_contest.running) && !gridOK(m_config.my_grid ().left (4));
}

void MainWindow::genCQMsg ()
{
  if(noGridToExchange ()) { ui->tx6->clear (); m_cqWordSent.clear (); m_cqGenerated = false; return; } /* CE3TSK: no exchange, no CQ */
  QString grid{m_config.my_grid()};
  if(m_config.my_callsign().size () && grid.size ()) {
    if(stdCall(m_config.my_callsign())) {
//      msgtype (QString {"%1 %2 %3"}.arg(m_CQtype).arg(m_config.my_callsign())
//               .arg(grid.left(4)),ui->tx6);
      msgtype (QString {"CQ %1 %2"}.arg(m_config.my_callsign())
               .arg(grid.left(4)),ui->tx6);
    } else {
//      msgtype (QString {"%1 %2"}.arg(m_CQtype).arg(m_config.my_callsign()),ui->tx6);
      msgtype (QString {"CQ %1"}.arg(m_config.my_callsign()),ui->tx6);
    }


/*    QString t=ui->tx6->text();
    if(m_mode=="FT8" and SpecOp::NONE != m_config.special_op_id() and
       t.split(" ").at(1)==m_config.my_callsign() and stdCall(m_config.my_callsign())) {
      if(SpecOp::NA_VHF == m_config.special_op_id())    t="CQ TEST" + t.mid(2,-1);
      if(SpecOp::EU_VHF == m_config.special_op_id())    t="CQ TEST" + t.mid(2,-1);
      if(SpecOp::FIELD_DAY == m_config.special_op_id()) t="CQ FD" + t.mid(2,-1);
      if(SpecOp::RTTY == m_config.special_op_id())      t="CQ RU" + t.mid(2,-1);
      ui->tx6->setText(t);
    } */
// code below shall be combined into m_CQtype or CQ CONTEST shall be combined into m_cqdir
    /* CE3TSK 2026-10-12: a word of three or four letters goes into the CQ only in the modes that carry it
       (cqdirection.h); in JT65, JT9 and T10 the CQ stays plain and the box shows the word as not in effect */
    QString const cqword {cq_direction::inMessage (m_cqdir, messages_77bit (m_mode))};
    m_cqWordSent = cq_direction::wordInCq (m_cqdir, messages_77bit (m_mode), stdCall (m_config.my_callsign ()));   /* CE3TSK 2026-10-14: what takeCqWord compares with */
    m_cqGenerated = true;
    if(!cqword.isEmpty () && stdCall(m_config.my_callsign())) { QString t="CQ " + cqword + " " + m_config.my_callsign() + " " + grid.left(4); /* CE3TSK: same local grid as the plain CQ above */
      msgtype(t, ui->tx6);
    }
// end of the code area to be reworked
  } else {
    ui->tx6->clear ();
    m_cqWordSent.clear (); m_cqGenerated = false;   // CE3TSK 2026-10-14
  }
}

void MainWindow::genStdMsgs(QString rpt)                       //genStdMsgs()
{
  if(!m_autoseq && m_wasAutoSeq) { m_wasAutoSeq=false; on_AutoSeqButton_clicked(true); }
  QString myrpt,t;
  m_txGenerated = m_txFirst;

  genCQMsg ();

  /* CE3TSK: a contest with no usable station grid (noGridToExchange ()). There is no valid exchange to
     send, so clear every message and switch Enable Tx off: with nothing to transmit the
     station must not answer anyone. genCQMsg() above has already cleared Tx6. */
  if(noGridToExchange ()) {
    ui->labAz->setText("");
    ui->labDist->setText("");
    ui->tx1->setText("");
    ui->tx2->setText("");
    ui->tx3->setText("");
    ui->tx4->setText("");
    ui->tx5->setCurrentText("");
    ui->genMsg->setText("");
    if(m_enableTx || m_transmitting || m_btxok || g_iptt==1) haltTx(QString {"%1 contest, station grid is not set "}.arg (m_config.special_op_name ().replace ('-', ' ')));
    return;
  }

  QString hisCall=m_hisCall;
  setDxCallEntryColour ("#ffffff");

  if(hisCall.isEmpty ()) {
    ui->labAz->setText("");
    ui->labDist->setText("");
    ui->tx1->setText("");
    ui->tx2->setText("");
    ui->tx3->setText("");
    ui->tx4->setText("");
    ui->tx5->setCurrentText("");
    ui->genMsg->setText("");
    return;
  }

  auto const& my_callsign = m_config.my_callsign ();
//  auto is_compound = my_callsign != m_baseCall;
//  auto is_type_one = is_compound && shortList (my_callsign);
  auto const& my_grid = m_config.my_grid ().left (4);
  auto const& hisBase = Radio::base_callsign (hisCall);
  m_bMyCallStd=stdCall(my_callsign);
  m_bHisCallStd=stdCall(hisCall);
  bool bothCallsP=(my_callsign.endsWith("/P") and hisCall.endsWith("/P")); bool bothCallsR=(my_callsign.endsWith("/R") and hisCall.endsWith("/R"));
  bool mixedPR=((my_callsign.endsWith("/R") and hisCall.endsWith("/P")) or (my_callsign.endsWith("/P") and hisCall.endsWith("/R")));
  bool bothCallsCompound=(m_myCallCompound and m_hisCallCompound);
// longCompoundMix being not supported by message packing on the long callsign side
// an attempt to simplify such QSO from compound callsign side makes confusion with manipulation of the SkipTx1 option
//  bool longCompoundMix=((m_myCallCompound and !m_hisCallCompound and !m_bHisCallStd) or (m_hisCallCompound and !m_myCallCompound and !m_bMyCallStd));
  QString t0=hisBase + " " + m_baseCall + " ";

  if(messages_77bit (m_mode)) {   // CE3TSK 2026-11-17: modetiming.h - MSK144's messages are these
    QString t0a,t0b;
    if(m_bHisCallStd and m_bMyCallStd) t0=hisCall + " " + my_callsign + " ";
    t0a="<"+hisCall + "> " + my_callsign + " ";
    t0b=hisCall + " <" + my_callsign + "> ";
    QString t {t0 + my_grid};
    if(!m_bMyCallStd) t=t0a;
    msgtype(t, ui->tx1);
    int n=rpt.toInt();
    myrpt = QString::asprintf("%+2.2d",n);
    QString t2,t3;
    /* CE3TSK 2026-11-18 (MSK144_PLAN.md section 17): MSK144's short messages. The report that goes out is then one of
       the seven a short message can carry, in Tx2 as in Tx3 (WSJT-X sets its report box to it); m_rpt stays the
       report as it was measured - the sequencer compares that with the next one (autoseq_step::new_report). */
    bool const sh {mskShInEffect ()};
    QString const rptOut {sh ? QString::asprintf("%+2.2d",msk144::sh_report (n)) : myrpt};
    QString sent=rptOut;
    /* CE3TSK: WW Digi contest - the exchange is my 4 character grid, not a signal report.
       Tx2 becomes "HISCALL MYCALL GRID" and the contest branch a few lines below builds
       Tx3 as "HISCALL MYCALL R GRID". */
    if(m_contest.gridExchange) sent=my_grid; /* CE3TSK: the exchange is my grid, validated by noGridToExchange() above */
    QString rs,rst;
    int nn=(n+36)/6;
    if(nn<2) nn=2;
    if(nn>9) nn=9;
    rst = QString::asprintf("5%1d9 ",nn);
    rs=rst.mid(0,2);
    t=t0;
    if(!mixedPR) {
      if(!m_bMyCallStd) { t=t0b; msgtype(t0a, ui->tx1); }
      if(!m_bHisCallStd) { 
        t=t0a; 
        if(m_bMyCallStd && !my_callsign.endsWith("/P")) msgtype(t0a + my_grid, ui->tx1); 
        else msgtype(t0a, ui->tx1);
      }
    }
    else msgtype("<"+hisCall + "> " + my_callsign, ui->tx1);
//    if((bothCallsCompound and !bothCallsP and !bothCallsR) or longCompoundMix) t="<"+hisCall + "> " + Radio::base_callsign(my_callsign) + " ";
    if(bothCallsCompound and !bothCallsP and !bothCallsR) t="<"+hisCall + "> " + Radio::base_callsign(my_callsign) + " ";
    msgtype(t + sent, ui->tx2);
//    if((m_houndMode and !m_bHisCallStd and !m_bMyCallStd) or (!m_houndMode and ((bothCallsCompound and !bothCallsP and !bothCallsR) or longCompoundMix)))
    if((m_houndMode and !m_bHisCallStd and !m_bMyCallStd) or (!m_houndMode and bothCallsCompound and !bothCallsP and !bothCallsR))
      t="<"+hisCall + "> " + Radio::base_callsign(my_callsign) + " ";
    if(sent==rptOut) msgtype(t + "R" + sent, ui->tx3);
    if(sent!=rptOut) msgtype(t + "R " + sent, ui->tx3);
    /* (2026-11-18) Tx3, Tx4 and Tx5 as short messages: the two calls as they are, whatever their kind - what is sent
       is a hash of the text between the brackets, and the other side builds the same text from its own call and DX
       call. RRR: a short message has no RR73. */
    QString const shHead {msk144::sh_head (hisCall, my_callsign)};
    if(sh) msgtype(shHead + "R" + rptOut, ui->tx3);

    t=t0 + (m_rrr ? "RRR" : "RR73");
//    if((!m_bHisCallStd and m_bMyCallStd) or (bothCallsCompound and !bothCallsP and !bothCallsR) or longCompoundMix)
    if((!m_bHisCallStd and m_bMyCallStd) or (bothCallsCompound and !bothCallsP and !bothCallsR))
      t=hisCall + " <" + my_callsign + "> " + (m_rrr ? "RRR" : "RR73");
    else if((m_bHisCallStd and !m_bMyCallStd)) t="<" + hisCall + "> " + my_callsign + " " + (m_rrr ? "RRR" : "RR73");
    if(sh) t=shHead + "RRR";
    msgtype(t, ui->tx4);

    t=t0 + "73";
//    if((!m_bHisCallStd and m_bMyCallStd) or (bothCallsCompound and !bothCallsP and !bothCallsR) or longCompoundMix)
    if((!m_bHisCallStd and m_bMyCallStd) or (bothCallsCompound and !bothCallsP and !bothCallsR))
      t=hisCall + " <" + my_callsign + "> 73";
    else if((m_bHisCallStd and !m_bMyCallStd)) t="<" + hisCall + "> " + my_callsign + " 73";
    if(sh) t=shHead + "73";

/*    if(unconditional || hisBase != m_lastCallsign || !m_lastCallsign.size ()) {
      // only update tx5 when (forced-unconditional or ) callsign changes */
      msgtype(t, ui->tx5->lineEdit());
/*      m_lastCallsign = hisBase;
    } */

    if (m_skipTx1 && !m_houndMode) {
      m_QSOProgress = REPORT;  
      m_nlasttx=2;
      ui->txrb2->setChecked(true);
      if (0 == messageTab ()) { m_ntx=2; } else if (1 == messageTab ()) { m_ntx=7; } }
    else {
      m_QSOProgress = REPLYING;
      m_nlasttx=1;
      ui->txrb1->setChecked(true);
      if (0 == messageTab ()) { m_ntx=1; } else if (1 == messageTab ()) { m_ntx=7; } }
      m_rpt=myrpt;

    return;
  }

  t0=hisBase + " " + m_baseCall + " ";
  t=t0 + m_config.my_grid ().left(4);
  msgtype(t, ui->tx1);
//this part is VHF one and being not supported, shall we delete it? 
  if(rpt.isEmpty ()) {
    t=t+" OOO";
    msgtype(t, ui->tx2);
    msgtype("RO", ui->tx3);
    if(!m_rrr) {
      msgtype("RR73", ui->tx4);
    } else {
      msgtype("RRR", ui->tx4);
    }
    msgtype("73", ui->tx5->lineEdit ());
//end of VHF functionality
  } else {
    int n=rpt.toInt();
    myrpt = QString::asprintf("%+2.2d",n);
    t=t0 + myrpt;
    msgtype(t, ui->tx2);
    t=t0 + "R" + myrpt;
    msgtype(t, ui->tx3);
    if(!m_rrr) {
      t=t0 + "RR73";
    } else {
      t=t0 + "RRR";
    }
    msgtype(t, ui->tx4);
    t=t0 + "73";
    msgtype(t, ui->tx5->lineEdit ());
  }

  if(m_config.my_callsign () != m_baseCall) {
    if(shortList(m_config.my_callsign ())) {
      t=hisBase + " " + m_config.my_callsign ();
      msgtype(t, ui->tx1);
      t="CQ " + m_config.my_callsign ();
      msgtype(t, ui->tx6);
    } else {
      switch (m_config.type_2_msg_gen ())
        {
        case Configuration::type_2_msg_1_full:
          t="DE " + m_config.my_callsign () + " " + m_config.my_grid ().left(4);
          msgtype(t, ui->tx1);
          t=t0 + "R" + myrpt;
          msgtype(t, ui->tx3);
          break;

        case Configuration::type_2_msg_3_full:
          t = t0 + m_config.my_grid ().left(4);
          msgtype(t, ui->tx1);
          t="DE " + m_config.my_callsign () + " R" + myrpt;
          msgtype(t, ui->tx3);
          break;

        case Configuration::type_2_msg_5_only:
          t = t0 + m_config.my_grid ().left(4);
          msgtype(t, ui->tx1);
          t=t0 + "R" + myrpt;
          msgtype(t, ui->tx3);
          break;
        }
      t="DE " + m_config.my_callsign () + " 73";
      msgtype(t, ui->tx5->lineEdit ());
    }
    if (hisCall != hisBase
        && m_config.type_2_msg_gen () != Configuration::type_2_msg_5_only) {
      // cfm we have his full call copied as we could not do this earlier
      t = hisCall + " 73";
      msgtype(t, ui->tx5->lineEdit ());
    }
  } else {
    if(hisCall!=hisBase) {
      if(shortList(hisCall)) {
        // cfm we know his full call with a type 1 tx1 message
        t=hisCall + " " + m_config.my_callsign ();
        msgtype(t, ui->tx1);
      }
      else {
        t=hisCall + " 73";
        msgtype(t, ui->tx5->lineEdit());
      }
    }
  }
  
  if (m_skipTx1 && !m_houndMode) {
	m_QSOProgress = REPORT;  
    m_nlasttx=2;
    ui->txrb2->setChecked(true);
    if (0 == messageTab ()) { m_ntx=2; } else if (1 == messageTab ()) { m_ntx=7; } }
  else {
	m_QSOProgress = REPLYING;
    m_nlasttx=1;
    ui->txrb1->setChecked(true);
    if (0 == messageTab ()) { m_ntx=1; } else if (1 == messageTab ()) { m_ntx=7; } }
  m_rpt=myrpt;
  if(!ui->spotLineEdit->text().isEmpty() && ui->spotLineEdit->text().contains("#")) on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

void MainWindow::TxAgain() { settingsOkPause (false); }   // CE3TSK 2026-10-21 (3.-176): with what is left of them

/* CE3TSK: WW Digi contest - the station answered our exchange with a signal report instead
   of his grid ("CE3TSK DL6FKR R-10"). He is running ordinary FT8/FT4: neither side can send
   what the other waits for, so the QSO is over. Back to CQ if it was the station in the DX
   field, and skipped by the autoselect for five minutes either way - without that he would
   be picked again immediately, calling us being the highest priority there is. A double
   click on him overrules this. */
void MainWindow::contestReportAbort (QString const& call)
{
  /* CE3TSK 2026-11-03 (TODO.md 3.-221): what it does is contest_report::abort_plan () (contestreport.h); this carries it out */
  auto const plan = contest_report::abort_plan (call, m_hisCall, m_contestIgnore, m_jtdxtime->currentMSecsSinceEpoch2 ());
  if (plan.base.isEmpty ()) return;
  m_qsoHistory.forget (call);   /* not remove(): his blacklist entry, if any, is the operator's */
  if (plan.working)
    {
      clearDX (plan.clearReason);
      /* CE3TSK: clearDX() leaves us calling CQ, which is only the fallback. With the DX field
         empty, process_Auto()'s autoselect can answer a station that is already waiting
         instead. It runs at
         <DecodeFinished>, once all of this period's decodes are in; clearing the flag makes it
         run even if an earlier line in this same period had already triggered it, so the
         handover happens in this period and not one period later. */
      m_processAuto_done = false;
    }
  /* CE3TSK: in both windows, and in ALL.TXT unconditionally so it can be reconstructed afterwards */
  if (!plan.notice.isEmpty ())
    {
      ui->decodedTextBrowser->displayContestNotice (plan.notice);
      ui->decodedTextBrowser2->displayContestNotice (plan.notice);
      writeToALLTXT ("contest: " + plan.notice);
    }
}

void MainWindow::clearDX (QString reason)
{
  QString dxcallclr=m_hisCall;
  clearDXfields("");
  genStdMsgs(QString {});
  ui->RxFreqSpinBox->setValue (ui->TxFreqSpinBox->value ());
  if (1 == messageTab ())
    {
      ui->genMsg->setText(ui->tx6->text());
      m_ntx=7;
      ui->rbGenMsg->setChecked(true);
    }
  else if (0 == messageTab ())
    {
      m_ntx=6;
      ui->txrb6->setChecked(true);
    }
  m_QSOProgress = CALLING;
  m_nlasttx=6;
  if (m_spotDXsummit) {
     ui->pbSpotDXCall->setText(tr("DX Call"));
     m_spotDXsummit=false;
  }    
  m_dxCallHidden=false;   // CE3TSK
  if(m_config.spot_to_dxsummit()) { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#c4c4ff",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
  else { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#aabec8",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }

  if(!reason.isEmpty() && m_config.write_decoded_debug()) writeToALLTXT("DX Call " + dxcallclr + reason);
}

void MainWindow::clearDXfields (QString reason)
{
  m_name = "";
  QString dxcallclr=m_hisCall;
  if (!m_hisCall.isEmpty()) ui->dxCallEntry->clear();
  if (!m_hisGrid.isEmpty()) ui->dxGridEntry->clear();
  setDxCallEntryColour ("#ffffff");
  if(!reason.isEmpty() && m_config.write_decoded_debug()) writeToALLTXT("DX Call " + dxcallclr + reason);
}

void MainWindow::logClearDX ()
{
  clearDX (" cleared by logClearDXTimer");
  m_QSOProgress = CALLING;  // guiUpdate() every second checking m_QSOProgress based on m_ntx value for tab1, in tab2 m_ntx=7
}

void MainWindow::countQSOs ()
{
  //printing QSO count
  /* CE3TSK: while a contest runs the counter is the contest log's - the QSOs of THIS contest
     in the current mode - not the everyday log's; and the date and "Logd" labels are hidden
     meanwhile, the score label next to them says what matters and the status bar is crowded
     enough. Called
     from updateContestScore() as well, so the switch-over and every contest QSO refresh it. */
  LogBook& book = m_contest.running ? m_contestLog : m_logBook;
  date_label->setVisible (!m_contest.running);
  lastlogged_label->setVisible (!m_contest.running);   /* the "Logd" last-logged label too */
  char c_txt [20];
  if (m_mode == "FT8") { sprintf(c_txt,"FT8  %d",book.get_qso_count("FT8")); }
  else if (m_mode == "FT4") { sprintf(c_txt,"FT4  %d",book.get_qso_count("FT4")); }
  else if (m_mode == "FT2") { sprintf(c_txt,"FT2  %d",book.get_qso_count("FT2")); }   // CE3TSK
  else if (m_mode == "MSK144") { sprintf(c_txt,"MSK144  %d",book.get_qso_count("MSK144")); }   // CE3TSK 2026-11-17
  else if (m_mode == "Q65") { sprintf(c_txt,"Q65  %d",book.get_qso_count("Q65")); }               // CE3TSK 2026-12-01
  else if (m_mode == "JT9+JT65") { sprintf(c_txt,"JT65/9 %d/%d",book.get_qso_count("JT65"),book.get_qso_count("JT9")); }
  else if (m_mode == "JT9") { sprintf(c_txt,"JT9  %d",book.get_qso_count("JT9")); }
  else if (m_mode == "JT65") { sprintf(c_txt,"JT65  %d",book.get_qso_count("JT65")); }
  else if (m_mode == "T10") { sprintf(c_txt,"T10  %d",book.get_qso_count("T10")); }
  else { sprintf(c_txt," "); }
  qso_count_label->setText(c_txt);
  /* CE3TSK 2026-11-06, the operator: "a tooltip on the FT8/FT4 status line count of worked QSOs that shows the name of
     the contest" - the name its log comment carries; no tooltip outside a contest, as before */
  qso_count_label->setToolTip (m_contest.running ? m_config.special_op_name () : QString {});
}

void MainWindow::autoFilter (bool action) { ui->filterButton->setChecked(action); on_filterButton_clicked (action); }

void MainWindow::enableTab1TXRB(bool state)
{
  ui->txrb1->setEnabled(state && !m_contest.forcesSkipTx1);   /* CE3TSK: the Tx1 row stays greyed in WW Digi (applyContestLock) */
  ui->txrb2->setEnabled(state);
  ui->txrb3->setEnabled(state);
  ui->txrb4->setEnabled(state);
  ui->txrb5->setEnabled(state);
  ui->txrb6->setEnabled(state);
}

void MainWindow::dxbcallTxHaltedClear () { m_dxbcallTxHalted = ""; }

void MainWindow::lookup()                                       //lookup()
{
  QString hisCall=m_hisCall;
  if (hisCall.isEmpty () || hisCall.endsWith("/P") || hisCall.endsWith("/MM") || hisCall.endsWith("/A") || hisCall.endsWith("/M")) return;
  QFile f {m_dataDir.absoluteFilePath ("CALL3.TXT")};
  if (f.open (QIODevice::ReadOnly | QIODevice::Text))
    {
      char c[132];
      qint64 n=0;
      for(int i=0; i<999999; i++) {
        n=f.readLine(c,sizeof(c));
        if(n <= 0) {
          if (!m_hisGrid.isEmpty()) ui->dxGridEntry->clear();
          break;
        }
        QString t=QString(c);
        if(call3_file::entry_of (t, hisCall)) {   // CE3TSK 2026-10-23 (3.-200): the call's own line (was any starting with it)
          int i1=t.indexOf(",");
          QString hisgrid=t.mid(i1+1,6);
          i1=hisgrid.indexOf(",");
          if(i1>0) {
            hisgrid=hisgrid.left(4);
          } else {
            hisgrid=hisgrid.left(4) + hisgrid.mid(4,2).toLower();
          }
          /* CE3TSK 2026-10-05: CALL3.TXT is spot data, not heard on air (2016-2017 in the old bundled list, 2026-09 in
             the new one; Settings > General > Data files downloads it, 3.-199) - fine for distance and beam heading,
             never for the log or a US state. Marked only when it changes the box, so a Lookup that finds the grid
             already heard on air leaves that grid loggable. */
          if (hisgrid != ui->dxGridEntry->text ()) {
            ui->dxGridEntry->setText(hisgrid);
            m_hisGridFromCall3 = true;
          }
          break;
        }
      }
      f.close();
    }
}

void MainWindow::on_lookupButton_clicked() { lookup(); }

/* CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md stage 2): eQSL's member list from the log directory - the members
   a grid may be taken from (eqslmembers.h: a locator, an upload within the last 12 months); none while it is not there */
void MainWindow::readEqslMembers ()
{
  QFile f {m_dataDir.absoluteFilePath (eqsl_members::file_name)};
  m_eqslMembers = f.open (QIODevice::ReadOnly) ? eqsl_members::read (f.readAll (), QDateTime::currentDateTimeUtc ().date ())
                                               : QHash<QString, eqsl_members::Member> {};
  m_eqslMembersRead = true;
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"eQSL's member list: %1 members a missing grid may be taken from"}.arg (m_eqslMembers.size ()));
}

/* CE3TSK 2026-11-24 (TODO.md 3.-283, GRID_FILL_PLAN.md stage 3, G6): QRZ.com asked for a call's grid when the QSO's Tx
   starts - with the switch on, outside a contest, for a QSO that gave no grid and that no source here places - once a
   call a run (the Settings ask nothing without an XML login, a subscription, or again); the log takes the answer when it
   is there, never waiting for it */
void MainWindow::askQrzGrid (QString const& call)
{
  QString const c {call.trimmed ().toUpper ()};
  if (!m_config.fill_missing_grid () || m_contest.running || m_qrzAsked.contains (c)) return;
  QString historyGrid;
  m_qsoHistory.status (m_hisCall, historyGrid);
  if (log_grid (m_hisGridFromCall3 ? QString {} : m_hisGrid, historyGrid).size () >= 4) return;   // heard: nothing to fill
  if (missingGrid (c).filled ()) return;   // a source here places it
  m_qrzAsked.insert (c);
  m_config.qrz_grid_lookup (c);
}

/* CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md G2): the sources of a missing grid, in their order - the grid the
   call sent earlier, heard by this program (m_heardLog: a day, any band, never a likely phantom decode); the locator it
   reports to PSK Reporter, while the Reception map is open; (stage 2) the call's grid in eQSL's member list - each taken only as gridfill.h's usable () allows: inside
   the call's DXCC entity by cty.dat, as the decode windows name it */
/* CE3TSK 2026-11-24 (TODO.md 3.-283, GRID_FILL_PLAN.md stage 4): Club Log's users file, its small file in the log directory
   (clublogusers.h: a locator, an upload within 24 months; 12 asked at each lookup); none while there is none */
void MainWindow::readClublogUsers ()
{
  QFile f {m_dataDir.absoluteFilePath (club_log_users::file_name)};
  m_clublogUsers = f.open (QIODevice::ReadOnly) ? club_log_users::read (f.readAll ()) : QHash<QString, club_log_users::Member> {};
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"Club Log's users file: %1 calls a missing grid may be taken from"}.arg (m_clublogUsers.size ()));
}

grid_fill::Fill MainWindow::missingGrid (QString const& call)
{
  long long const now {QDateTime::currentSecsSinceEpoch ()};   // the heard log's clock (readFromStdout)
  // (the review) a mobile (/M) heard within the half hour alone: it moves (gridfill.h heard_seconds ())
  QString const heard {QString::fromStdString (m_heardLog.gridOf (call.toStdString (), now, grid_fill::heard_seconds (call)))};
  QString reported;
  if (m_receptionMap) reported = m_receptionMap->reportedLocator (call);   // the map open or not: the map's to say (reportedLocator)
  /* (2026-11-24, TODO.md 3.-289, the operator: "build the sl source with the two-receiver rule") then the square other
     stations heard it send - the sender's locator of their spots, two receivers at least that agree - the map's too */
  QString spotted;
  if (m_receptionMap) spotted = m_receptionMap->spottedSquare (call);
  // (stage 2) then the call's grid in eQSL's member list, while its last upload is within the 12 months
  QString const member {eqsl_members::grid (m_eqslMembers, call, QDateTime::currentDateTimeUtc ().date ())};
  return grid_fill::choose (call, {{grid_fill::Source::HeardEarlier, heard}, {grid_fill::Source::PskReporter, reported},
                                   {grid_fill::Source::HeardViaPskReporter, spotted},   // (3.-289)
                                   {grid_fill::Source::Eqsl, member},
                                   {grid_fill::Source::ClubLog, club_log_users::grid (m_clublogUsers, call, QDateTime::currentDateTimeUtc ().date ())},   // (stage 4)
                                   {grid_fill::Source::Qrz, m_qrzGrids.value (call.trimmed ().toUpper ())}},   // (stage 3) QRZ.com's answer, if one came
                            [this] (QString const& c) {QString entity; m_logBook.getDXCC (c, entity); return entity;});
}

void MainWindow::on_addButton_clicked()
{
  if(m_hisGrid.isEmpty()) {
    JTDXMessageBox::warning_message (this, "", tr ("Add to CALL3.TXT")
                                 , tr ("Please enter a valid grid locator"));
    return;
  }
  m_call3Modified=false;
  QString hisCall=m_hisCall;
  QString hisgrid=m_hisGrid;
  QString newEntry=hisCall + "," + hisgrid;
  newEntry += ",,,";
  
  QFile f1 {m_dataDir.absoluteFilePath ("CALL3.TXT")};
  if(!f1.open(QIODevice::ReadWrite | QIODevice::Text)) {
    JTDXMessageBox::warning_message (this, "", tr ("Add to CALL3.TXT")
                                 , tr ("Cannot open \"%1\" for read/write: %2")
                                 .arg (f1.fileName ()).arg (f1.errorString ()));
    return;
  }
  if(f1.size()==0) {
    QTextStream out(&f1);
    out << "ZZZZZZ" <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

    f1.close();
    f1.open(QIODevice::ReadOnly | QIODevice::Text);
  }
  QFile f2 {m_dataDir.absoluteFilePath ("CALL3.TMP")};
  if(!f2.open(QIODevice::WriteOnly | QIODevice::Text)) {
    JTDXMessageBox::warning_message (this, "", tr ("Add to CALL3.TXT")
                                 , tr ("Cannot open \"%1\" for writing: %2")
                                 .arg (f2.fileName ()).arg (f2.errorString ()));
    return;
  }
  QTextStream in(&f1);          //Read from CALL3.TXT
  QTextStream out(&f2);         //Copy into CALL3.TMP
  QString hc=hisCall;
  QString hc1="";
  QString hc2="000000";
  QString s;
  do {
    s=in.readLine();
    hc1=hc2;
    if(s.left(2)=="//") {
      out << s + QChar::LineFeed;          //Copy all comment lines
    } else {
      int i1=s.indexOf(",");
      hc2=s.left(i1);
      if(hc>hc1 && hc<hc2) {
        out << newEntry + QChar::LineFeed;
        out << s + QChar::LineFeed;
        m_call3Modified=true;
      } else if(hc==hc2) {
        QString t {tr ("%1\nis already in CALL3.TXT"
                       ", do you wish to replace it?").arg (s)};
        int ret = JTDXMessageBox::query_message (this, "", tr ("Add to CALL3.TXT"), t);
        if(ret==JTDXMessageBox::Yes) {
          out << newEntry + QChar::LineFeed;
          m_call3Modified=true;
        }
      } else {
        if(!s.isEmpty ()) out << s + QChar::LineFeed;
      }
    }
  } while(!s.isNull());

  f1.close();
  if(hc>hc1 && !m_call3Modified) out << newEntry + QChar::LineFeed;
  if(m_call3Modified) {
    QFile f0 {m_dataDir.absoluteFilePath ("CALL3.OLD")};
    if(f0.exists()) f0.remove();
    QFile f1 {m_dataDir.absoluteFilePath ("CALL3.TXT")};
    f1.rename(m_dataDir.absoluteFilePath ("CALL3.OLD"));
    f2.rename(m_dataDir.absoluteFilePath ("CALL3.TXT"));
    f2.close();
  }
}

/* CE3TSK 2026-10-18 (TODO.md 3.-135): what the 77-bit packer makes of a Tx message (txcheck.h) - packed as genft8 packs
   it at the start of a transmission, but with ntxhash 0: the TX hash tables are left as they are */
static tx_check::Result txCheck77 (QString text)
{
  text.remove (" ^");                        // as guiUpdate () sends Tx5 and the free text
  QByteArray const ba {text.toUpper ().toLatin1 ().leftJustified (37, ' ', true)};
  char message[38], msgsent[38], bits[77];
  int tones[79], i3 = -1, n3 = -1, ntxhash = 0;
  for (int i = 0; i < 37; ++i) message[i] = ba[i];
  message[37] = 0;
  genft8_ (message, &i3, &n3, &ntxhash, msgsent, bits, tones, 37, 37);
  msgsent[37] = 0;
  return tx_check::of (text, i3, n3, QString::fromLatin1 (msgsent));
}

// CE3TSK 2026-10-18: the field's own tooltip, and below it what goes out when that is not what it holds
static void showTxCheck (QWidget * field, tx_check::Result const& check)
{
  if (!field->property ("jtdxBaseToolTip").isValid ()) field->setProperty ("jtdxBaseToolTip", field->toolTip ());
  QString tip {field->property ("jtdxBaseToolTip").toString ()};
  QString note;
  if (tx_check::Kind::Changed == check.kind) note = MainWindow::tr ("Goes out as: %1").arg (check.sent);
  else if (tx_check::Kind::Unencodable == check.kind) note = MainWindow::tr ("This message cannot be sent");
  if (!note.isEmpty ()) tip = tip.isEmpty () ? note : tip + "\n" + note;
  field->setToolTip (tip);
}

void MainWindow::msgtype(QString t, QLineEdit* tx)               //msgtype()
{
  bool text=false;
  /* CE3TSK 2026-10-18 (TODO.md 3.-135): in FT8, FT4 and FT2 the colour says whether the 77-bit packer sends the text as
     it is written (txcheck.h): pink for free text, for a message it changes ("CE3TSK KH6/K1ABC RR73" goes out as
     "CE3TSK K1ABC RR73") and for one it cannot send, with what goes out in the tooltip. The 72-bit JT9 packer asked
     below for the other modes knew no brackets: every message the program builds for a non-standard call was pink, a
     changed one white - and the WW Digi roger with a grid and a CQ with a longer word needed exceptions of their own */
  if(messages_77bit (m_mode)) {
    /* CE3TSK 2026-11-18: a short message in MSK144 ("<K1ABC CE3TSK> R+03") is not the 77-bit packer's to judge - it
       goes out as its own frame of 40 symbols, or, when it says none of the sixteen things one can say, not at all */
    auto const check = (m_mode == "MSK144" && msk144::sh_form (t))
      ? tx_check::Result {msk144::sh_sendable (t) ? tx_check::Kind::AsWritten : tx_check::Kind::Unencodable, {}}
      : txCheck77 (t);
    text = tx_check::Kind::AsWritten != check.kind;
    showTxCheck (tx, check);
  } else {
    char message[38];
    char msgsent[38];
    int len1=22;
    QByteArray s=t.toUpper().toLocal8Bit();
    ba2msg(s,message);
    int ichk=1,itype=0;
    /* CE3TSK 2026-10-19 (TODO.md 3.-139): tones of its own, never itone - JT65, JT9 and T10 send itone as they go, and
       gen9 asked only to check still writes the test-tone form's frequency ("@1000") into the first tone: from that
       symbol on the transmission was one steady tone. WSJT-X hands its check a dummy array (itone0) */
    int tones[NUM_JT9_SYMBOLS];
    gen9_(message,&ichk,msgsent,tones,&itype,len1,len1);
    msgsent[22]=0;
    if(itype==6) text=true;
    showTxCheck (tx, {tx_check::Kind::AsWritten, {}});   // no note from an FT mode left behind
  }
  QPalette p(tx->palette());
  if(text) {
    p.setColor(QPalette::Base,Radio::convert_dark("#ffccff",m_useDarkStyle));
  } else {
    p.setColor(QPalette::Base,Radio::convert_dark("#ffffff",m_useDarkStyle));
  }
  tx->setPalette(p);
  auto pos  = tx->cursorPosition ();
  tx->setText(t.toUpper());
  tx->setCursorPosition (pos);
}

void MainWindow::on_tx1_editingFinished() { QString t=ui->tx1->text(); msgtype(t, ui->tx1); }
void MainWindow::on_tx2_editingFinished() { QString t=ui->tx2->text(); msgtype(t, ui->tx2); }
void MainWindow::on_tx3_editingFinished() { QString t=ui->tx3->text(); msgtype(t, ui->tx3); }
void MainWindow::on_tx4_editingFinished() { QString t=ui->tx4->text(); msgtype(t, ui->tx4); }

void MainWindow::on_tx5_currentTextChanged (QString const& text) //tx5 edited
{
  bool isAllowedAuto73=isAutoSeq73(text);
  if(!m_Tx5setAutoSeqOff && !isAllowedAuto73) m_Tx5setAutoSeqOff=true;
  if(isAllowedAuto73) m_Tx5setAutoSeqOff=false;
  if(!text.contains(QRegularExpression {R"([@#&^])"}) && !text.isEmpty()) {
    QString t="161545  -4  0.1 1939 & " + text;
    DecodedText decodedtext {t,this};
//      DecodedText decodedtext {"161545  -4  0.1 1939 & CQ RT9K/4    "};
    bool stdfreemsg = decodedtext.isStandardMessage();
    if(stdfreemsg) {
      ui->tx5->setStyleSheet(QString("QComboBox {background: %1}").arg(Radio::convert_dark("#7bff7b",m_useDarkStyle)));
    } else {
      if(!text.isEmpty () && text.length() < 14) { ui->tx5->setStyleSheet(QString("QComboBox {background: %1}").arg(Radio::convert_dark("#7bff7b",m_useDarkStyle))); }
      else if(text.length() >= 14) { ui->tx5->setStyleSheet(QString("QComboBox {background: %1}").arg(Radio::convert_dark("#ffff00",m_useDarkStyle))); }
      msgtype(text, ui->tx5->lineEdit ());
    }
  } else ui->tx5->setStyleSheet(QString("QComboBox {background: %1}").arg(Radio::convert_dark("#ffffff",m_useDarkStyle)));
}

void MainWindow::on_tx5_currentIndexChanged(int index)
{
//it is dedicated to change free message during Tx if new message is selected from the list
  if(m_transmitting && ui->txrb5->isChecked() && index != m_oldTx5Index) m_restart=true;
  m_oldTx5Index=index;
}

void MainWindow::on_tx6_editingFinished() { QString t=ui->tx6->text(); msgtype(t, ui->tx6); }

void MainWindow::on_wantedCall_textChanged(const QString &wcall)
{
  m_wantedCall = wcall.trimmed().toUpper();
  if (ui->wantedCall->text() != m_wantedCall) {
    auto pos = ui->wantedCall->cursorPosition ();
    ui->wantedCall->setText(m_wantedCall);
    ui->wantedCall->setCursorPosition (pos);
  } else if (m_wantedCall.size() < 3){ 
    m_wantedCallList.clear();
  } else { 
    m_wantedCallList = m_wantedCall.split(',');
  }
}

void MainWindow::on_wantedCountry_textChanged(const QString &wcountry)
{
  m_wantedCountry = wcountry.trimmed().toUpper();
  if (ui->wantedCountry->text() != m_wantedCountry) {
    auto pos = ui->wantedCountry->cursorPosition ();
    ui->wantedCountry->setText(m_wantedCountry);
    ui->wantedCountry->setCursorPosition (pos);
  } else if (m_wantedCountry.size() < 1){ 
    m_wantedCountryList.clear();
  } else { 
    m_wantedCountryList = m_wantedCountry.split(',');
  }
}

void MainWindow::on_wantedPrefix_textChanged(const QString &wprefix)
{
  m_wantedPrefix = wprefix.trimmed().toUpper();
  if (ui->wantedPrefix->text() != m_wantedPrefix) {
    auto pos = ui->wantedPrefix->cursorPosition ();
    ui->wantedPrefix->setText(m_wantedPrefix);
    ui->wantedPrefix->setCursorPosition (pos);
  } else if (m_wantedPrefix.size() < 2) {
    m_wantedPrefixList.clear();
  } else {
    m_wantedPrefixList = m_wantedPrefix.split(',');
  }
}

void MainWindow::on_wantedGrid_textChanged(const QString &wgrid)
{
  m_wantedGrid = wgrid.trimmed().toUpper();
  if (ui->wantedGrid->text() != m_wantedGrid) {
    auto pos = ui->wantedGrid->cursorPosition ();
    ui->wantedGrid->setText(m_wantedGrid);
    ui->wantedGrid->setCursorPosition (pos);
  } else if (m_wantedGrid.size() < 4) {
    m_wantedGridList.clear();
  } else {
    m_wantedGridList = m_wantedGrid.split(',');
  }
}

/* CE3TSK 2026-10-12: the word after CQ, in its two boxes - one on each tab, both holding the one word
   (cqdirection.h).

   A word TYPED is taken when the typing stops (cq_direction::typingPauseMs), on Enter, or when the box is
   left - not at each letter. Until then the box is yellow, m_cqdir is still the word before it, and nothing
   is generated: with four letters to type TE and TES are words too, and taken as they came each put a CQ of
   its own into Tx6 and restarted a CQ that was on the air. A word the program sets (setText (): the
   settings, the contest's WW, a request over the network) is taken at once, as it always was.
   isModified () tells the two apart: typing sets it, setText () clears it.

   Taking a word makes the CQ selected carry it (selectCqAgain ()) - since 2026-10-14 a word typed only when it
   changes the CQ that is sent, or no CQ was generated (cqdirection.h changesCq) -, each tab in its own way: the
   first selects Tx6 when no QSO's messages stand, the second presses the CQ button when a CQ is its message.
   The tab the word came through acts last, so its message is the one left selected. Then the CQ is
   generated - Tx6, and the second tab's message when that is a CQ. Selecting Tx6 and pressing the CQ button
   clear a DX call that was typed and the QSO's messages and restart a transmission: that is what choosing
   another CQ means, and it is why a change of MODE must not come through here: it shows the word
   (showCqWord ()), regenerates the CQ and presses nothing (commonActions ()). */
void MainWindow::on_directionLineEdit_textChanged(const QString &dir) { cqWordChanged (ui->directionLineEdit, dir); }
void MainWindow::on_direction1LineEdit_textChanged(const QString &dir) { cqWordChanged (ui->direction1LineEdit, dir); }
void MainWindow::on_directionLineEdit_editingFinished() { if (m_cqWordTimer.isActive ()) takeCqWord (true); }
void MainWindow::on_direction1LineEdit_editingFinished() { if (m_cqWordTimer.isActive ()) takeCqWord (true); }

void MainWindow::cqWordChanged (QLineEdit * box, QString const& dir)
{
  if (m_cqWordBusy) return;                                  // the two setText () below, coming round
  bool const typed {box->isModified ()};
  QString const word {dir.toUpper ()};
  m_cqWordBusy = true;
  auto const curpos = box->cursorPosition (); box->setText (word); box->setCursorPosition (curpos);
  (ui->directionLineEdit == box ? ui->direction1LineEdit : ui->directionLineEdit)->setText (word);
  m_cqWordBusy = false;
  m_cqWordBox = box;
  if (typed) { m_cqWordTimer.start (); showCqWord (); }
  else takeCqWord (false);
}

/* The boxes' colour and the CQ button's text. White: no word. Green: the word is in the CQ sent. Yellow: it
   is not - one letter, as before; three or four letters in a mode that carries two (JT65, JT9, T10), where
   the CQ is generated plain; or a word still being typed. The button reads the word in effect. */
void MainWindow::showCqWord ()
{
  QString const word {ui->directionLineEdit->text ()};       // both boxes hold it, upper case
  m_cqWordMode77 = messages_77bit (m_mode);
  bool const green {!m_cqWordTimer.isActive () && cq_direction::Box::InEffect == cq_direction::box (word, m_cqWordMode77)};
  QString const sheet {QString ("QLineEdit {background: %1}")
      .arg (Radio::convert_dark (word.isEmpty () ? "#ffffff" : green ? "#82ff8c" : "#fffa82", m_useDarkStyle))};
  ui->directionLineEdit->setStyleSheet (sheet);
  ui->direction1LineEdit->setStyleSheet (sheet);
  if (cq_direction::Box::InEffect == cq_direction::box (m_cqdir, m_cqWordMode77)) { ui->pbCallCQ->setText ("CQ " + m_cqdir); }
  else if (m_cqdir.length () != 1) { ui->pbCallCQ->setText ("CQ"); }
}

/* typed: by hand, the typing over - a word that came back to the one in effect changes nothing. Not typed:
   set by the program, and taken whatever it is. */
void MainWindow::takeCqWord (bool typed)
{
  m_cqWordTimer.stop ();
  QString const word {ui->directionLineEdit->text ()};
  bool const asItWas {typed && word == m_cqdir && m_cqGenerated};   // CE3TSK 2026-10-14 (review 3.-79): with no CQ generated, not as it was
  m_cqdir = word;
  showCqWord ();
  if (asItWas) return;
  if (typed && m_config.write_decoded_debug ()) writeToALLTXT ("CQ word typed: " + (m_cqdir.isEmpty () ? QString {"none"} : m_cqdir));
  if (1 == m_cqdir.length ()) return;                        // one letter: no CQ is generated for it, as before
  /* CE3TSK 2026-10-14: a word typed that leaves the CQ sent as it was selects nothing (cqdirection.h,
     changesCq): TEST typed in JT65 restarted the plain CQ on the air and cleared a DX call that was typed. Asked
     of the word in the CQ generated last, not of the word taken before - a one-letter word generates nothing */
  if (typed && !cq_direction::changesCq (m_cqGenerated, m_cqWordSent, m_cqdir, m_cqWordMode77, stdCall (m_config.my_callsign ()))) return;
  selectCqAgain (ui->direction1LineEdit == m_cqWordBox);
}

/* The CQ selected is selected again, to carry the word in effect: see the boxes' slots above. firstTabLast:
   the first tab acts after the second, and its Tx6 is what stays selected.
   Besides a word being taken, a change of style comes here (styleChanged ()), as it always did - through
   the boxes' slots, called for their colours. That call is what puts the CQ into the second tab's message
   when the program starts, so it stays; with it stays that switching the style with a CQ selected clears a
   DX call that was typed. */
void MainWindow::selectCqAgain (bool firstTabLast)
{
  auto const firstTab = [this] {
    if (ui->tx1->text ().isEmpty () && ui->txrb6->isChecked ()) ui->txb6->click ();
  };
  auto const secondTab = [this] {
    if (ui->genMsg->text ().startsWith ("CQ ") && ui->txrb6->isChecked ()) ui->pbCallCQ->click ();
  };
  if (firstTabLast) { secondTab (); firstTab (); }
  else { firstTab (); secondTab (); }
  /* Tx6 with the word in effect, whatever the tabs did - and through the generator. Selecting Tx6 generates
     nothing: letter by letter the word reached Tx6 with the SECOND letter's CQ button, and a word taken in
     one piece would stand in its box, green, beside the CQ of the word before. And with a QSO's messages
     standing Tx6 was written here directly, past the generator's test of the own call: with a compound call
     "CQ DX EA8/DL1ABC IL18" stood in Tx6, "CQ DX DL1ABC IL18" was sent, and it was not painted as what it was. */
  genCQMsg ();
  if (ui->genMsg->text ().startsWith ("CQ ")) ui->genMsg->setText (ui->tx6->text ());
}

void MainWindow::on_spotLineEdit_textChanged(const QString &text)
{
  m_spotText=text;
  QString spotTextTmp=text;
  spotTextTmp.replace("#G",m_config.my_grid() + "<" + ui->propLineEdit->text() + ">" + ui->dxGridEntry->text(), Qt::CaseInsensitive);
  spotTextTmp.replace("#D", ui->labDist->text().replace(" ",""), Qt::CaseInsensitive);
  spotTextTmp.replace("#R", m_rpt+"dB", Qt::CaseInsensitive);
  spotTextTmp.replace("#H", m_houndMode ? "F/H" : "");
  QString spotText;
  if(ui->spotLineEdit->text().isEmpty() && ui->propLineEdit->text().isEmpty()) { spotText="info: " + m_modeTx; }
  else if(ui->spotLineEdit->text().isEmpty() && !ui->propLineEdit->text().isEmpty()) { spotText="info: " + m_modeTx + " " + ui->propLineEdit->text(); }
  else if(!m_spotText.contains("#G", Qt::CaseInsensitive)) { spotText="info: " + m_modeTx + " " + ui->propLineEdit->text() + " " + spotTextTmp; }
  else { spotText="info: " + m_modeTx + " " + spotTextTmp; }
  ui->spotMsgLabel->setText(spotText);
}

void MainWindow::on_propLineEdit_textChanged(const QString &text) {
  if(text != text.toUpper()) ui->propLineEdit->setText(text.toUpper());
  on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

void MainWindow::on_dxCallEntry_textChanged(const QString &t) //dxCall changed
{
  int n=t.length();
  if (n < 3 ) {
      if (t != t.toUpper().trimmed()) ui->dxCallEntry->setText(t.toUpper().trimmed());
      if (m_hisCall.isEmpty()) { m_hisCallCompound=false; return; }
      else m_hisCall.clear();
  } else m_hisCall=t.toUpper().trimmed();
  m_q65PileupFlag.forget ();   // CE3TSK 2026-12-14 (Q65_PLAN.md 8h): the flag is the DX call's (q65pileup.h)
  mskShLabel ();   // CE3TSK 2026-11-19 (TODO.md 3.-275, the review's P8): what Tx4 will say hangs on the pair of calls
  /* CE3TSK 2026-10-21: Wait and Reply - a hold lasts while the call is the one it was taken for; Enable Tx yellow or not */
  m_waitReplyHeld = wait_reply::held_after_change (m_waitReplyHeld, m_hisCall);
  waitReplyRepaint ();
  waitCallCheck ();   // CE3TSK 2026-10-21: Wait and Call ends with another station in DX Call
  stationSyncCheck ();   // CE3TSK 2026-10-23: and a station sync (stationsync.h)
  if (m_jttyMacros) m_jttyMacros->dxCallChanged ();   // CE3TSK 2026-12-08 (JTTY step 2b): and Enter's sequence begins anew
  jttyQsoReset ();                                     //   (step 2c) with his report and what was received
  m_hisCallCompound=(!m_hisCall.isEmpty() && m_hisCall.contains("/")); // && !m_hisCall.endsWith("/P") && !m_hisCall.endsWith("/R"));
  if(m_myCallCompound && m_hisCallCompound) {
    if(m_skipTx1) { m_skipTx1=false; ui->skipTx1->setChecked(false); ui->skipGrid->setChecked(false); on_txb1_clicked(); }
    ui->skipTx1->setEnabled(false); ui->skipGrid->setEnabled(false);
  }
  /* CE3TSK: !contestHoldsSkipTx1 () - this runs on every DX call change, so without it the contest lock
     would be handed back the moment a callsign is entered. */
  else { if(!m_houndMode && !contestHoldsSkipTx1 ()) {ui->skipTx1->setEnabled(true); ui->skipGrid->setEnabled(true); }}
  auto pos = ui->dxCallEntry->cursorPosition (); 
  if (t != m_hisCall && !m_hisCall.isEmpty()) { ui->dxCallEntry->setText(m_hisCall); ui->dxCallEntry->setCursorPosition (pos); }
  else {
      QString grid;
      if (m_logBook.getData(m_hisCall,grid,m_name)) {
//            printf("DXCall log_data %s %s %s\n",m_hisCall.toStdString().c_str(),grid.toStdString().c_str(),m_name.toStdString().c_str());
            if (!grid.isEmpty()) {
              ui->dxGridEntry->setText(grid);
            }
          } else {
             m_name = "";
          }
      setDxCallEntryColour ("#ffffff");
      if (logClearDXTimer.isActive()) logClearDXTimer.stop();
      // Refresh Tx macros
      QStringListModel* model1 = m_config.macros();
      QStringList list1 = model1->stringList();
      QStringList list2 = list1.replaceInStrings("@", m_hisCall);
      list2 = list2.replaceInStrings("&", m_baseCall);
      list2 = list2.replaceInStrings("#", m_rpt);
      QString name=m_name.trimmed().split(" ").at(0);
      if(!name.isEmpty() && name.length()<=7) { 
        name = name.toUpper();
        QRegularExpression name_re("^[A-Z]{2,7}$"); QRegularExpressionMatch match = name_re.match(name);
        bool hasMatch = match.hasMatch();
        if(hasMatch) list2 = list2.replaceInStrings("^", name); 
      }
      QStringListModel* model2 = new QStringListModel(list2);
      ui->tx5->setModel(model2);
      ui->freeTextMsg->setModel(model2);
      if (m_spotDXsummit){
         ui->pbSpotDXCall->setText(tr("DX Call"));
         m_spotDXsummit=false;
      }
      m_dxCallHidden=false;   // CE3TSK
      if(m_config.spot_to_dxsummit()) { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#c4c4ff",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
      else { ui->pbSpotDXCall->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: outset;border-width: 1px;border-color: %3;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#aabec8",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle))); }
      m_bHisCallStd=stdCall(m_hisCall);
      statusChanged();
  }
}

void MainWindow::on_dxGridEntry_textChanged(const QString &t) //dxGrid changed
{
  m_hisGridFromCall3 = false;   // CE3TSK 2026-10-05: any change but lookup()'s own - lookup() sets it after its setText
  int n=t.length();
  if(n!=4 and n!=6 and n!=8 and n!=10) {
    if (n < 4 || n==5) {
        if (t != t.left(2).toUpper() + t.mid(2,2) + t.mid(4,1).toLower()) ui->dxGridEntry->setText(t.left(2).toUpper() + t.mid(2,2) + t.mid(4,1).toLower());
        /* CE3TSK: m_dxPoints goes with the grid it was computed from. It is assigned in one
           place only, the 4/6/8/10 character branch below, so without this a station worth
           3 points logged and then cleared left those 3 points on the next QSO logged
           without a grid - the stale-global class logfields.h exists to remove. */
        if (n < 4 && !m_hisGrid.isEmpty()) { ui->labAz->clear(); ui->labDist->clear(); m_hisGrid.clear(); m_dxPoints=0; statusUpdate (); }
    } else if (n==7){
        if (t != t.left(2).toUpper() + t.mid(2,2) + t.mid(4,2).toLower() + t.mid(6,1)) ui->dxGridEntry->setText(t.left(2).toUpper() + t.mid(2,2) + t.mid(4,2).toLower() + t.mid(6,1));
    } else if (n==9){
        if (t != t.left(2).toUpper() + t.mid(2,2) + t.mid(4,2).toLower() + t.mid(6,2) + t.mid(8,1).toLower()) ui->dxGridEntry->setText(t.left(2).toUpper() + t.mid(2,2) + t.mid(4,2).toLower() + t.mid(6,2) + t.mid(8,1).toLower());
    }  
 
    return;
  }
  m_hisGrid=t.left(2).toUpper() + t.mid(2,2) + t.mid(4,2).toLower() + t.mid(6,2) + t.mid(8,2).toLower();
  auto pos = ui->dxGridEntry->cursorPosition ();
  if (t != m_hisGrid) { ui->dxGridEntry->setText(m_hisGrid); ui->dxGridEntry->setCursorPosition (pos); }
  else {
        statusUpdate ();
        qint64 nsec = m_jtdxtime->currentMSecsSinceEpoch2() % 86400;
        double utch=nsec/3600.0;
          int nAz=0,nEl=0,nDmiles=0,nDkm=0,nHotAz,nHotABetter;
          /* CE3TSK: in a contest both grids are cut to the 4 characters the exchange
             carries, through contest_grid() so the DX panel and the per decode scoring use
             one rule. Scoring from a 6 character home grid would compute a distance the
             other station cannot reproduce from what we sent him. The points come from this
             same nDkm, so the distance shown, the distance logged and the score agree.
             CE3TSK 2026-11-07 (TODO.md 3.-231): asked of running, a contest that scores from the 4 characters, not of
             gridExchange: the FT Challenge has no grid exchange and measures its points the same way. */
          QString const myG = contest_grid (m_config.my_grid (), m_contest.running);
          QString const hisG = contest_grid (m_hisGrid, m_contest.running);
          bool const distanceKnown = !hisG.isEmpty() && !myG.isEmpty();
          if (distanceKnown) {
            /* buffers of the 8 characters azdist reads; it pads copies of its own since 2026-10-14 (TODO 3.-69) */
            QByteArray a = (myG + "        ").left (8).toLatin1();
            QByteArray b = (hisG + "        ").left (8).toLatin1();
            azdist_(a.data(), b.data(), &utch,
                  &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,8,8);
          }
          /* nDkm is 0 when unknown, and 0 km scores a point, so gate on distanceKnown */
          m_dxPoints = distanceKnown ? m_config.special_op_points (nDkm) : 0;
        QString t;
        t = QString::asprintf("Az: %d",nAz);
        ui->labAz->setText(t);
        if (m_config.miles ()) { t = QString::asprintf ("%d mi", nDmiles); }
        else { t = QString::asprintf ("%d km", nDkm); }
        ui->labDist->setText(t);
  }
  if(!ui->spotLineEdit->text().isEmpty() && ui->spotLineEdit->text().contains("#")) on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

void MainWindow::on_genStdMsgsPushButton_clicked() { genStdMsgs(m_rpt); }

void MainWindow::on_logQSOButton_clicked()
{
  if (m_hisCall.isEmpty()) return;
  m_waitReplyTimer.stop ();   // CE3TSK 2026-10-21: Wait and Reply's eight periods end here (WSJT-X: stopWRTimer)
  waitCallEnd ("Log QSO");    // and Wait and Call (waitcall.h)
  auto currenttime = m_jtdxtime->currentDateTimeUtc2();
  auto dateTimeQSOOff = currenttime;
  QString rrep,srep,distance;
  unsigned time = 0;

  if (!m_houndMode && (m_config.prompt_to_log() || m_config.autolog())) {
    if(m_mode == "FT8") dateTimeQSOOff = currenttime.addSecs (14);
    else if(m_mode == "FT4") dateTimeQSOOff = currenttime.addSecs (7);
    else if(m_mode == "FT2") dateTimeQSOOff = currenttime.addSecs (3);   // CE3TSK
    else if(m_mode == "MSK144") dateTimeQSOOff = currenttime.addSecs (qMax (1, int (m_TRperiod) - 1));   // CE3TSK 2026-11-17: its period is the operator's
    else if(m_mode == "Q65") dateTimeQSOOff = currenttime.addSecs (qMax (1, int (m_TRperiod) - 1));      // CE3TSK 2026-12-01: and Q65's
    else if(m_mode == "JTTY") dateTimeQSOOff = currenttime;   // CE3TSK 2026-12-08 (JTTY step 2c): no period to end - the QSO ends now
    else dateTimeQSOOff = currenttime.addSecs (50);
  }
  if (dateTimeQSOOff < m_dateTimeQSOOn) m_dateTimeQSOOn = dateTimeQSOOff;
  // 75 for FT4, 150 seconds delta for FT8, 600 seconds delta for other modes
  if (qAbs(dateTimeQSOOff.toMSecsSinceEpoch() - m_dateTimeQSOOn.toMSecsSinceEpoch()) > int(m_TRperiod) * 10000) m_dateTimeQSOOn = dateTimeQSOOff;
  bool autolog = false;
  if(m_logqso73) autolog = m_config.autolog();
  /* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2c, 8h): a JTTY QSO goes to the window by the second of the two calls
     below, which is handed the mode's own in three places. The reports are the exchange a macro's "%L" hands in
     (jttyLog ()), or none, for the operator to write (the Log QSO button) - never what another mode left in its
     own, and (the step's review) nothing of the mode's is left there for another mode to find. The QSO begins
     where it ends, as in WSJT-X: nothing in the mode marks its start. And the QSO history is not asked: it is
     the period modes', and what it holds of this call are another QSO's reports and another QSO's start. (The
     window is always shown: nothing in the mode asks for a log without it.) */
  bool const jttyQso {m_mode == "JTTY"};
  distance=ui->labDist->text();
  /* CE3TSK: the grid the station actually sent is in the QSO history; m_hisGrid is only the DX
     box, which clearDX empties - so a QSO completed from a late re-selection logged without a
     gridsquare although the grid had been decoded (logfields.h, WW_DIGI_CONTEST_SUPPORT 6b) */
  /* CE3TSK 2026-10-05: never a grid from CALL3.TXT - the log feeds Worked All States, now and on every reload, and
     CALL3.TXT's grids are spots of other days, not this QSO's (3.-199: the 2026 list, downloadable, as much as the
     old one). The box counts only when it holds an on-air or typed grid. */
  QString historyGrid;
  m_qsoHistory.status (m_hisCall, historyGrid);
  QString const hisGridHeard = log_grid (m_hisGridFromCall3 ? QString {} : m_hisGrid, historyGrid);
  /* CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md): a QSO that gave no grid - neither the box (heard or typed) nor
     its history - gets one before it is logged, with Settings > Reporting's "Fill a missing grid before logging" and never
     in a contest (the operator: "but only when not in contest mode"): what the station sent earlier, heard by this
     program, else the locator it reports to PSK Reporter (the map open) - checked as gridfill.h says. Log QSO shows it and
     names its source; the comment notes it. Never into the DX Grid box: what the decode windows judge by stays heard. */
  grid_fill::Fill const filled {hisGridHeard.size () < 4 && m_config.fill_missing_grid () && !m_contest.running ? missingGrid (m_hisCall)
                                                                                                                 : grid_fill::Fill {}};
  QString const hisGridLogged = filled.filled () ? filled.grid : hisGridHeard;
  /* CE3TSK 2026-10-05 (review): the box's distance belongs to the box's grid - when another is logged (the box held
     CALL3.TXT's, or was empty), the distance is worked out for the one logged, the DX panel's own way; it was dropped */
  if (hisGridLogged != m_hisGrid) distance = grid_distance_text (m_config.my_grid (), hisGridLogged, m_contest.running, m_config.miles ());   // running: see on_dxGridEntry_textChanged
  /* CE3TSK 2026-11-04 (TODO.md 3.-232): the comment's points. m_dxPoints comes from the distance, and is computed when the grid changes;
     a contest whose points come from the call asks here, for the call being logged. A QSO with no grid scores nothing. */
  /* (2026-11-07, TODO.md 3.-231) a contest where a QSO with no grid still counts: from the grid logged, which may not be the box's, and 1 with none */
  int const pointsLogged = m_contest.missingGridScores ? m_config.special_op_points (grid_distance_km (m_config.my_grid (), hisGridLogged, true))
    /* (2026-12-29, TODO.md 3.-445) the DMC WW FT8: the distance to the grid logged, and a member's 50 */
    : m_contest.dmcScore ? contest_qso::dmc_points (m_config.special_op_points (grid_distance_km (m_config.my_grid (), hisGridLogged, true))
                                                    , m_contestLog.isDmcMember (m_hisCall))
    : !m_contest.prefixCountryMultipliers ? m_dxPoints
    : hisGridLogged.length () < 4 ? 0
    : contest_qso::ybdxpi_points_of (*m_contestLog.countryData (), m_hisCall, m_config.my_callsign ());
  if (m_config.write_decoded_debug ()) {
    auto const shown = [] (QString const& s) { return s.isEmpty () ? QStringLiteral ("-") : s; };
    writeToALLTXT ("Log grid " + m_hisCall + ": box " + shown (m_hisGrid) + (m_hisGridFromCall3 ? " (CALL3.TXT, not logged)" : "")
                   + ", history " + shown (historyGrid) + ", sent by this call " + shown (m_qsoHistory.gridSentBy (m_hisCall))
                   + ", logged " + shown (hisGridLogged) + (filled.filled () ? " (filled from " + grid_fill::name (filled.source) + ")" : QString {})
                   + ", distance " + shown (distance));
  }
  if (!jttyQso && m_qsoHistory.log_data(m_hisCall,time,rrep,srep) > QsoHistory::SREPORT) {
      if (log_time_known (time)) {
          currenttime.setTime(QTime::fromMSecsSinceStartOfDay(time*1000));
          if (dateTimeQSOOff < currenttime) currenttime = currenttime.addSecs(-86400);
      }
      /* CE3TSK: no start recorded - leave currenttime as it is, which is now. Contest checking
         tolerates minutes of difference, so "the moment we logged it" is always inside
         tolerance, while m_dateTimeQSOOn is a global that may still hold the previous QSO's
         start - the same stale-global mistake as the exchange below. Midnight, which the old
         `time < 86400` test produced, is inside nothing. */
      rrep = log_exchange (rrep, m_rptRcvd, m_contest.running);
      if (srep.isEmpty()) srep=m_rptSent;
      m_logDlg->initLogQSO (m_hisCall, hisGridLogged, m_modeTx, srep, rrep, distance, m_name,
                        currenttime, dateTimeQSOOff, m_freqNominal + ui->TxFreqSpinBox->value(),
                        m_freqNominal + ui->RxFreqSpinBox->value(),autolog,pointsLogged,filled);   // CE3TSK 2026-11-13: + the Rx (satlog.h)
  } else { 
      m_logDlg->initLogQSO (m_hisCall, hisGridLogged, m_modeTx, jttyQso ? m_jttyLogSent : m_rptSent,
                        jttyQso ? m_jttyLogRcvd : log_exchange (QString {}, m_rptRcvd, m_contest.running), distance, m_name,
                        jttyQso ? dateTimeQSOOff : m_dateTimeQSOOn, dateTimeQSOOff, m_freqNominal + ui->TxFreqSpinBox->value(),
                        m_freqNominal + ui->RxFreqSpinBox->value(),autolog,pointsLogged,filled);   // 2026-11-23 (3.-283): + the grid filled
  }
  m_logqso73=false;
}

void MainWindow::acceptQSO2(QDateTime const& QSO_date_off, QString const& call, QString const& grid
                            , Frequency dial_freq, QString const& mode
                            , QString const& rpt_sent, QString const& rpt_received
                            , QString const& tx_power, QString const& comments
                            , QString const& name, QDateTime const& QSO_date_on
                            , QString const& eqslcomments
                            , QString const& prop_mode, QString const& satellite, QString const& sat_mode, QString const& freq_rx
                            , QByteArray const& myadif2)
{
  QString date = QSO_date_on.toString("yyyyMMdd");
  m_qsoLogged=true;
  stationSyncLogged (call);   // CE3TSK 2026-10-23: his QSO logged ends a station sync (stationsync.h, decision 3)
  m_logBook.addAsWorked (call, m_config.bands ()->find (dial_freq), mode, date, grid, name);
  /* CE3TSK 2026-11-22 (TODO.md 3.-280, the operator): and confirmed for now - no confirmation of it can be downloaded yet */
  if (!m_confirmedFrom.isEmpty ()) m_pendingBook.addAsWorked (call, m_config.bands ()->find (dial_freq), mode, date, grid, name);
  /* CE3TSK: the contest log has its own hashes; without this the multiplier and dupe
     highlighting would not reflect a QSO until the next restart. */
  if (m_contest.running) m_contestLog.addAsWorked (call, m_config.bands ()->find (dial_freq), mode, date, grid, name);
  if (m_contest.running) updateContestScore ();   /* CE3TSK */
  /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, decision 34): in Q65 Pileup the call logged is taken off the callers' list, as WSJT-X takes it off
     (WSJT-X only while its window is open; here whether the window is open or not) */
  if (q65Pileup () && mode == "Q65") q65CallerRemove (call);
  QString operator_call = m_config.my_callsign(); QString my_call = m_config.my_callsign(); QString my_grid = m_config.my_grid();
  /* CE3TSK 2026-10-14 (review 3.-67): the DX grid as ADIF's GRIDSQUARE takes it, 8 at most - loggers put this field there */
  /* CE3TSK 2026-11-13 (TODO.md 3.-247): WSJT-X's fields after My grid - exchange sent and received (logfields.h
     udp_exchange: in a contest the grids where the grid is the exchange, else the reports; none outside one, as WSJT-X),
     then the satellite's four */
  /* (2026-12-14, Q65_PLAN.md 8h) and in Q65 Pileup - the grid exchange of no contest - the two grids, as WSJT-X's Pileup sends them */
  UdpExchange const exchange {udp_exchange (m_contest.running || m_contest.gridExchange, m_contest.gridExchange, my_grid, grid, rpt_sent, rpt_received)};
  m_messageClient->qso_logged (QSO_date_off, call, adif_gridsquare (grid), dial_freq, mode, rpt_sent, rpt_received, tx_power, comments, name, QSO_date_on, operator_call, my_call, my_grid,
                               exchange.sent, exchange.received, prop_mode, satellite, sat_mode, freq_rx);
  if(m_config.enable_udp1_adif_sending()) m_messageClient->logged_ADIF(myadif2);
  if(m_config.enable_udp2_broadcast() && m_config.valid_udp2()) {
    QUdpSocket sock;
    if(-1 == sock.writeDatagram (myadif2, QHostAddress {m_config.udp2_server_name()}, m_config.udp2_server_port()))
      { JTDXMessageBox::warning_message (this, "", tr ("Error sending QSO ADIF data to secondary UDP server"), tr ("Write returned \"%1\"").arg (sock.errorString ())); }
  }
  if (m_config.send_to_eqsl())
      Eqsl->upload(m_config.eqsl_username(),m_config.eqsl_passwd(),m_config.eqsl_nickname(),call,mode,QSO_date_on,rpt_sent,m_config.bands ()->find (dial_freq),eqslcomments,
                   prop_mode,satellite,comments);   // CE3TSK 2026-11-13 (TODO.md 3.-247, its review): a satellite QSO as logged; (3.-296) its comment, for the card
  /* CE3TSK 2026-11-23 (TODO.md 3.-282, QSO_UPLOAD_PLAN.md): and to Club Log and QRZ.com, each when its box is ticked - the
     record the UDP clients get, in a contest too (U2) */
  m_config.upload_qso (myadif2);
  /* CE3TSK 2026-12-08 (JTTY step 2c, its review): not the next station's box - "TU Now" has put it there (jttylog.h) */
  if (!jtty_log::station_gone (mode, call, m_hisCall)) setDxCallEntryColour ("#7fff7f");
  m_lastloggedcall=call;
  m_lastloggedtime=m_jtdxtime->currentDateTimeUtc2();
  /* CE3TSK 2026-12-08 (JTTY step 2c and its review): a JTTY QSO - by the mode it was LOGGED in. The mode has no auto
     sequence that would clear the DX call for it and no period to wait for: cleared at once where the operator has
     that on, as in WSJT-X - and not at all when the station logged is no longer the one in DX Call: "TU Now" has
     put the next station there before the window of the QSO logged was confirmed (jttylog.h). */
  if (mode == "JTTY") { if (m_config.clear_DX () && !jtty_log::station_gone (mode, call, m_hisCall)) logClearDXTimer.start (0); }
  else if (m_config.clear_DX () && !logClearDXTimer.isActive() && !m_autoTx && !m_autoseq) logClearDXTimer.start ((qAbs(int(m_TRperiod)-m_nseq))*1000);
  countQSOs ();
  writeToALLTXT("QSO logged: " + m_lastloggedcall);
  setLastLogdLabel();
//clean up wanted call from window/list if QSO with this call is logged in
  if(ui->cbClearCallsign->isChecked ()) {
    int wcallidx=-1;
    if(messages_77bit (m_mode)) wcallidx=m_wantedCallList.indexOf(call);
    else wcallidx=m_wantedCallList.indexOf(Radio::base_callsign (call));
    if(wcallidx >= 0) {
      m_wantedCallList.removeAt(wcallidx); ui->wantedCall->setText(m_wantedCallList.join(","));
    }
  }
//clean up wanted grid from window/list if QSO with this grid is logged in
  if(ui->cbClearGrid->isChecked () && grid.trimmed().length()==4) {
    int wgrididx=-1;
    wgrididx=m_wantedGridList.indexOf(grid);
    if(wgrididx >= 0) {
      m_wantedGridList.removeAt(wgrididx); ui->wantedGrid->setText(m_wantedGridList.join(","));
    }
  }
  if (m_houndMode && !m_hisCall.isEmpty()) { clearDX (" cleared: QSO logged in DXpedition mode"); setDxCallEntryColour ("#ffffff"); }
}

void MainWindow::on_actionJT9_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="JT9";
  WSPR_config(false);
  switch_mode (Modes::JT9);
  if(m_modeTx!="JT9") on_pbTxMode_clicked();
  m_hsymStop=173; if(m_config.decode_at_52s()) m_hsymStop=179;
  setModeLabelStyle ("JT9");
  ui->actionJT9->setChecked(true);
  ui->pbTxMode->setText("Tx JT9  @");
  ui->pbTxMode->setEnabled(false);
  m_TRperiod=60.0;
  commonActions();
  enableHoundAccess(false);
}

void MainWindow::on_actionT10_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="T10";
  WSPR_config(false);
  switch_mode (Modes::T10);
  m_modeTx="T10";
  m_hsymStop=173; if(m_config.decode_at_52s()) m_hsymStop=179;
  setModeLabelStyle ("T10");
  ui->actionT10->setChecked(true);
  ui->pbTxMode->setText("Tx T10  +");
  ui->pbTxMode->setEnabled(false);
  m_TRperiod=60.0;
  commonActions();
  enableHoundAccess(false);
}

void MainWindow::on_actionFT4_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="FT4";
  WSPR_config(false);
  switch_mode (Modes::FT4);
  m_modeTx="FT4";
  m_hsymStop=21;
  setModeLabelStyle ("FT4"); //to be changed
  ui->actionFT4->setChecked(true);
  ui->pbTxMode->setText("Tx FT4 :");
  ui->pbTxMode->setEnabled(false);
  on_AutoSeqButton_clicked(true);
  m_TRperiod=7.5;
  if(!m_hint) ui->hintButton->click();
  commonActions();
  enableHoundAccess(false);
}

/* CE3TSK: FT2 - FT4's frame at twice the rate, 3.75 s periods. The decoder reaches it through
   nmode 52 and does the work in the FT4 chain (decoder.f90, which stretches the period x2), and
   since step 6 it transmits as well: the same genft4 coding and gen_ft4wave waveform as FT4, at
   288 samples per symbol, started 150 ms into the period - the instant WSJT-X improved's own FT2
   transmitter uses (Modulator.cpp, `if(mode=="FT2") delay_ms=150;`), verified against its source. */
void MainWindow::on_actionFT2_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="FT2";
  WSPR_config(false);
  switch_mode (Modes::FT2);
  m_modeTx="FT2";
  m_hsymStop=22;                 // 22*1728 = 38016 samples, the 36864 the decoder stretches plus a margin
  setModeLabelStyle ("FT2");
  ui->actionFT2->setChecked(true);
  ui->pbTxMode->setText("Tx FT2 ;");
  ui->pbTxMode->setEnabled(false);
  on_AutoSeqButton_clicked(true);
  m_TRperiod=3.75;
  if(!m_hint) ui->hintButton->click();
  commonActions();
  enableHoundAccess(false);
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144, WSJT-X's meteor-scatter mode - a 72 ms frame sent without a
   pause, decoded while the period is being received; (step 2) and transmitted the same way, for the whole of our
   period, on 1500 Hz - both frequency boxes are held there in this mode (mskModeState ()).
   The period is the operator's (Decode > MSK144 decoding > T/R: 5, 10, 15 or 30 s), not the mode's. The Detector's
   block becomes 3584 samples (commonActions), at whose every end mskSink () hands the decoder's thread a window. */
void MainWindow::on_actionMSK144_triggered()
{
  /* CE3TSK 2026-11-19 (TODO.md 3.-277): not offered - the entry is greyed, and Qt 5.15's QAction::trigger () fires a
     greyed entry all the same (actiongate.h). Nothing changes; the mark goes back to the mode the program is in. */
  if (!modeOffered ("MSK144")) { if (auto * const now = modeAction (m_mode)) now->setChecked (true); return; }
  if (m_mode=="WSPR-2") killFile();
  if (m_mode!="MSK144" && ui->enableTxButton->isChecked ()) ui->enableTxButton->click ();   // a transmission of the mode left ends here: the period and the frequency are others
  m_mode="MSK144";
  WSPR_config(false);
  m_mskTR=m_mskTRs[msk144::tr_slot (m_config.bands ()->find (m_freqNominal))];   // (step 1b) the band's
  m_TRperiod=m_mskTR;            // before switch_mode: a band change on the way reads the period
  switch_mode (Modes::MSK144);
  m_TRperiod=m_mskTR;            // (step 1b) the band's, should the mode's frequency be on another band
  m_logDlg->setMsk144Period (m_TRperiod);   // (step 2) the Log QSO window's step beside End
  m_modeTx="MSK144";
  setModeLabelStyle ("MSK144");
  ui->actionMSK144->setChecked(true);
  ui->pbTxMode->setText("Tx MSK144 &&");   // "&&" draws one: a lone & marks a shortcut key and is not drawn
  ui->pbTxMode->setEnabled(false);
  on_AutoSeqButton_clicked(true);   // (step 2) as the FT modes' slots - and as WSJT-X's own slot checks its Auto Seq
  /* (2026-11-18, the review 3.-270 P10) Hound and S-Hound end BEFORE commonActions (): its mskModeState () remembers
     the two frequency boxes for the way out of the mode, and S-Hound holds the Rx box on the Fox with the operator's
     value parked - handed back only when S-Hound ends. Ended after, the Fox's frequency was what MSK144 remembered and
     gave back, and the parked value was lost against the boxes' range of 1500 alone. */
  enableHoundAccess(false);
  commonActions();
  enableHoundAccess(false);
  mskMenuMark ();
  // CE3TSK 2026-11-17 (step 1b): the mode's picture is the Fast Graph, shown whenever the mode is entered (WSJT-X)
  m_fastGraph->setMode (m_mode);
  m_fastGraph->setTRPeriod (m_TRperiod);
  m_fastGraph->showNormal ();
}

/* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65 - WSJT-X's mode for weak and spread signals on 6 m and above. Its
   decoder is WSJT-X 3.3.0-beta11's, in the decoder process (lib/q65/): a period is handed to it at its end, as
   FT8's is - at the block q65::hsym_stop () names for the period (setStopHSym ()). The period (15 to 300 s), the
   sub-mode (A to E, F at 120 s), F Tol, the depth and the decoder's switches are the operator's: Decode > Q65
   decoding. The audio comes in FT8's blocks of 3456 samples and the waterfall runs as in FT8.
   (step 2) It transmits: 85 tones made by WSJT-X's generator (guiUpdate ()), sent by the modulator at the period's
   symbol length and the sub-mode's spacing (transmit ()); the QSO is this program's, with the 77-bit messages. */
void MainWindow::on_actionQ65_triggered()
{
  /* not offered ([Common] Q65Enabled, modetiming.h mode_offered ()): the entry is greyed, and Qt 5.15's
     QAction::trigger () fires a greyed entry all the same (actiongate.h). Nothing changes; the mark goes back. */
  if (!modeOffered ("Q65")) { if (auto * const now = modeAction (m_mode)) now->setChecked (true); return; }
  if (m_mode=="WSPR-2") killFile();
  if (m_mode!="Q65" && ui->enableTxButton->isChecked ()) ui->enableTxButton->click ();   // a transmission of the mode left ends here
  m_mode="Q65";
  WSPR_config(false);
  {   // (2026-12-04) the band's period and sub-mode: what was last picked on it, else what it begins with
    q65::BandMode const pair {q65::band_mode (m_q65BandModes, m_config.bands ()->find (m_freqNominal))};
    m_q65TR=pair.period; m_q65Submode=pair.submode;
  }
  m_q65Submode=q65::valid_submode (m_q65Submode, m_q65TR);
  m_TRperiod=m_q65TR;            // before switch_mode: a band change on the way reads the period
  switch_mode (Modes::Q65);
  m_TRperiod=m_q65TR;
  m_q65SubmodeInUse=m_q65Submode;
  m_logDlg->setQ65Period (m_TRperiod);   // (step 2) the Log QSO window's step beside End
  m_modeTx="Q65";
  m_hsymStop=q65::hsym_stop (m_q65TR, m_q65Eme);
  setModeLabelStyle ("Q65");
  ui->actionQ65->setChecked(true);
  ui->pbTxMode->setText("Tx Q65 =");
  ui->pbTxMode->setEnabled(false);
  on_AutoSeqButton_clicked(true);   // as the FT modes' slots - and as WSJT-X's own slot checks its Auto Seq
  enableHoundAccess(false);
  commonActions();
  enableHoundAccess(false);
  mode_label->setText (q65_pileup::label (q65::label (m_q65TR, m_q65Submode), q65Pileup ()));   // "Q65-30A", as WSJT-X names it; "Q65-30A Pileup"
  m_q65ClearAvg=true;            // the averages the decoder may still hold are another mode's time ago
  q65MenuMark ();
  // (step 1b) the Wide Graph: the signal's width at the marks, F Tol's bar, and where the decoder's sync curves stand
  m_wideGraph->setSubMode (m_q65Submode);
  m_wideGraph->setTol (m_q65FTol);
  m_wideGraph->setRedFile (m_config.temp_dir ().absoluteFilePath ("red.dat"));
}

/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY - WSJT-X's keyboard mode for RTTY-style contest exchanges and chat.
   There are no periods: a transmission is one or more frames of 1.888 s, begun when its operator keys. The receiver
   is WSJT-X 3.3.0-beta11's (lib/jtty), linked into this process and run in a thread of its own (jttyreceiver.h); it
   reads every signal in the waterfall's range all the time, and each message is shown as it grows - one line,
   rewritten in its place (jttylines.h): Band Activity shows them all, the Rx Frequency window those within F Tol
   (Decode > JTTY decoding) of the Rx frequency. The audio comes in FT8's blocks of 3456 samples through the
   Detector's continuous feed (Detector.hpp), beside the period's buffer the waterfall goes on reading; the period
   the program's clockwork needs is WSJT-X's 180 s (jttymode.h).
   Step 1: the mode receives. Enable Tx and Tune are refused in it with a line in the status bar. */
void MainWindow::on_actionJTTY_triggered()
{
  /* not offered ([Common] JTTYEnabled, modetiming.h mode_offered ()): the entry is greyed, and Qt 5.15's
     QAction::trigger () fires a greyed entry all the same (actiongate.h). Nothing changes; the mark goes back. */
  if (!modeOffered ("JTTY")) { if (auto * const now = modeAction (m_mode)) now->setChecked (true); return; }
  /* (decision 12) audio that comes through TCI does not pass the Detector: in this version the mode is refused
     then, with a word, rather than left half working. Asked from another mode nothing changes and the mark goes
     back; asked while the program is in the mode - at its start with the mode stored, or when Settings have just
     made the audio TCI's - the mode is left for FT8. */
  if (m_tci)
    {
      statusBar ()->showMessage (tr ("JTTY receives through the sound card only in this version, not through TCI audio"), 10000);
      if (m_mode == "JTTY") on_actionFT8_triggered ();
      else if (auto * const now = modeAction (m_mode)) now->setChecked (true);
      return;
    }
  if (m_mode=="WSPR-2") killFile();
  if (m_mode!="JTTY" && ui->enableTxButton->isChecked ()) ui->enableTxButton->click ();   // a transmission of the mode left ends here
  m_mode="JTTY";
  WSPR_config(false);
  m_TRperiod=jtty::period_s;     // before switch_mode: a band change on the way reads the period
  switch_mode (Modes::JTTY);
  m_TRperiod=jtty::period_s;
  m_modeTx="JTTY";
  m_hsymStop=jtty::hsym_stop;
  setModeLabelStyle ("JTTY");
  ui->actionJTTY->setChecked(true);
  ui->pbTxMode->setText("Tx JTTY");   // (step 2a) the mode transmits
  ui->pbTxMode->setEnabled(false);
  enableHoundAccess(false);
  commonActions();
  enableHoundAccess(false);
  jttyMenuMark ();
  m_wideGraph->setTol (m_jttyFTol);   // F Tol's bar either side of the Rx mark
}

/* JTTY's receiver in its thread, its lines in the two windows and the Detector's feed, set up once. The Detector
   lives in the audio thread and the receiver in its own: what goes to them goes through queued connections, and
   what the receiver says comes back the same way. Every call into lib/jtty is made in the receiver's thread. */
void MainWindow::jttySetup ()
{
  qRegisterMetaType<JttyUpdates> ("JttyUpdates");
  qRegisterMetaType<JttyReceiveMailboxPtr> ("JttyReceiveMailboxPtr");
  qRegisterMetaType<QVector<qint16> > ("QVector<qint16>");
  m_jttyReceiver = new JttyReceiver;
  m_jttyReceiver->moveToThread (m_jttyThread.get ());
  connect (m_jttyThread.get (), &QThread::finished, m_jttyReceiver, &QObject::deleteLater);
  connect (this, &MainWindow::jttyContinuous, m_detector, &Detector::setContinuous);
  connect (this, &MainWindow::jttyEnd, m_detector, &Detector::endContinuous);
  connect (m_detector, &Detector::continuousAudio, m_jttyReceiver, &JttyReceiver::audio);
  connect (this, &MainWindow::jttyFile, m_jttyReceiver, &JttyReceiver::file);
  connect (m_jttyReceiver, &JttyReceiver::began, this, &MainWindow::jttyBegan);
  connect (m_jttyReceiver, &JttyReceiver::said, this, &MainWindow::jttySaid);
  connect (m_jttyReceiver, &JttyReceiver::ended, this, &MainWindow::jttyEnded);
  connect (m_jttyReceiver, &JttyReceiver::lost, this, &MainWindow::jttyLost);
  connect (m_jttyReceiver, &JttyReceiver::fileDone, this, &MainWindow::jttyFileDone);
  m_jttyLines = new JttyLines {ui->decodedTextBrowser, ui->decodedTextBrowser2, this};
  connect (m_jttyLines, &JttyLines::ended, this, &MainWindow::jttyLineEnded);
  connect (m_jttyLines, &JttyLines::spot, this, &MainWindow::jttySpot);
  // Decode > JTTY decoding: F Tol - WSJT-X's values (jttymode.h) - and Lower case
  m_jttyFtolGroup = new QActionGroup {this};
  for (int tol : jtty::ftols ())
    {
      auto a = ui->menuJTTY_FTol->addAction (QString {"%1 Hz"}.arg (tol));
      a->setCheckable (true); a->setData (tol); a->setActionGroup (m_jttyFtolGroup);
    }
  connect (m_jttyFtolGroup, &QActionGroup::triggered, this, [this] (QAction * a) {
      m_jttyFTol = a->data ().toInt ();
      if (m_mode == "JTTY") m_wideGraph->setTol (m_jttyFTol);
    });
  connect (ui->actionJTTY_LowerCase, &QAction::triggered, this, [this] (bool on) {
      m_jttyLowerCase = on;
      if (m_jttyTx) m_jttyTx->setLowerCase (on);   // (step 2a) what is committed from now on
      m_jttyLines->setLowerCase (on);
      m_jttyLines->setFont (ui->decodedTextBrowser->contentFont ());
      m_jttyLines->refresh ();
    });
  jttyMenuMark ();
  m_jttyThread->start ();
  jttyTxSetup ();   // (step 2a) and the transmit side
}

// the marks of Decode > JTTY decoding
/* JTTY transmits (JTTY_PLAN.md step 2a; jttytransmit.h and jttytxstream.h have the story). Set up once: the page
   of the message tabs with the Tx box - made here, as the band-hopping page is -, the audio device in the audio
   thread, the transmit object, and what goes between them. */
void MainWindow::jttyTxSetup ()
{
  qRegisterMetaType<TxAudioQueueEpoch> ("TxAudioQueueEpoch");
  qRegisterMetaType<TxAudioQueueProgress> ("TxAudioQueueProgress");
  qRegisterMetaType<TxAudioQueueDrainState> ("TxAudioQueueDrainState");
  qRegisterMetaType<TxAudioQueueEnqueueFailure> ("TxAudioQueueEnqueueFailure");

  m_jttyTab = new QWidget {ui->tabWidget};
  m_jttyTab->hide ();   // CE3TSK 2026-12-28: no page of the message tabs until the mode is on (jttyTxMode ())
  m_jttyTab->setProperty (mode_page, true);   // CE3TSK 2026-12-29: its tab is coloured (ModeTabColour)
  m_jttyTab->setProperty (tab_tip, tr ("JTTY: the text and the macros to send"));
  auto * const layout = new QVBoxLayout {m_jttyTab};
  layout->setContentsMargins (4, 4, 4, 4);
  layout->setSpacing (4);
  m_jttyBox = new QPlainTextEdit {m_jttyTab};
  m_jttyBox->setObjectName ("jttyTxBox");
  m_jttyBox->setPlaceholderText (tr ("JTTY: type what is to be sent. F9 turns the transmitter on and off, Enter sends the box, Esc cancels."));
  m_jttyBox->setMinimumHeight (24);   // (step 2b) the macros' rows stand above it: the page keeps its height, the box gives
  m_jttyBox->installEventFilter (this);
  auto * const row = new QHBoxLayout;
  m_jttyPtt = new QPushButton {tr ("PTT (F9)"), m_jttyTab};
  m_jttyPtt->setObjectName ("jttyPttButton");
  m_jttyPtt->setCheckable (true);
  m_jttyLamp = new QLabel {m_jttyTab};
  m_jttyLamp->setObjectName ("jttyLamp");
  m_jttyLamp->setAlignment (Qt::AlignCenter);
  m_jttyCount = new QLabel {m_jttyTab};
  m_jttyCount->setObjectName ("jttyFrameCount");
  row->addWidget (m_jttyPtt);
  row->addWidget (m_jttyLamp);
  row->addWidget (m_jttyCount, 1);
  layout->addWidget (m_jttyBox, 1);
  layout->addLayout (row);

  m_jttyTxQueue = std::make_shared<TxAudioQueue> ();
  m_jttyTxStream = new JttyTxStream {m_jttyTxQueue};
  m_jttyTxStream->moveToThread (m_audioThread.get ());
  connect (m_audioThread.get (), &QThread::finished, m_jttyTxStream, &QObject::deleteLater);
  m_jttyTx = new JttyTransmit {m_jttyBox, ui->decodedTextBrowser2, m_jttyTxQueue.get (), this};
  connect (this, &MainWindow::jttyStartStream, m_jttyTxStream, &JttyTxStream::start);
  connect (this, &MainWindow::jttyEndStream, m_jttyTxStream, &JttyTxStream::stop);
  connect (m_jttyTx, &JttyTransmit::clearStream, m_jttyTxStream, &JttyTxStream::clearQueue);
  // direct: the device reserves room in this thread, then posts the samples to its own
  connect (m_jttyTx, &JttyTransmit::enqueue, m_jttyTxStream, &JttyTxStream::queuePcm, Qt::DirectConnection);
  // queued, as WSJT-X has them: a refusal for want of room is said inside the call that hands the samples over -
  // in this thread - and may not come back into the object inside that call
  connect (m_jttyTxStream, &JttyTxStream::enqueueAccepted, m_jttyTx, &JttyTransmit::enqueueAccepted, Qt::QueuedConnection);
  connect (m_jttyTxStream, &JttyTxStream::enqueueFailed, m_jttyTx, &JttyTransmit::enqueueFailed, Qt::QueuedConnection);
  connect (m_jttyTxStream, &JttyTxStream::progress, m_jttyTx, &JttyTransmit::progress);
  connect (m_jttyTxStream, &JttyTxStream::drained, m_jttyTx, &JttyTransmit::drained);
  connect (m_jttyTx, &JttyTransmit::transmitWanted, this, &MainWindow::jttyTransmitWanted);
  connect (m_jttyTx, &JttyTransmit::stopWanted, this, &MainWindow::jttyStopWanted);
  connect (m_jttyTx, &JttyTransmit::changed, this, &MainWindow::jttyTxChanged);
  connect (m_jttyTx, &JttyTransmit::said, this, &MainWindow::jttyTxSaid);
  connect (m_jttyTx, &JttyTransmit::over, this, &MainWindow::jttyOver);
  connect (m_jttyTx, &JttyTransmit::status, this, [this] (QString const& word) { statusBar ()->showMessage (word, 10000); });
  connect (m_jttyPtt, &QPushButton::clicked, this, [this] (bool on) { jttyKey (on); });
  connect (m_jttyBox, &QPlainTextEdit::textChanged, this, &MainWindow::jttyBoxChanged);
  jttyMacrosSetup (layout, row);   // (step 2b) the macros and the keys
  jttyTxMode ();
}

/* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2b, jttymacros.h): the macros and the mode's keys. On the page, above the Tx
   box: the three styles that are always there and the editor; the keys' buttons, F1 to F8 four to a row - a
   button is the key's legend as much as a thing to click - and Shift+F1 to Shift+F8 under them only while the set
   in use has one; and the two options, WSJT-X's, in WSJT-X's words. No button takes the keyboard: the caret stays
   in the Tx box.
   The sizes (the review of step 2b): every button of the panel takes what WIDTH there is (an Ignored policy,
   for which the program's size pass - uilimits.h - writes no floor of the label's width): the page, and with it
   the main window's minimum, is no wider for the panel, however long a label the operator writes; a label may be
   drawn cut in a window made very narrow. In HEIGHT a button is what the size pass makes every button, and the
   box gives: three lines of it are left on the page as it stands by default; with the two rows of Shift shown the
   box is at its one line and the block under Rx Frequency is a little higher for as long as such a set is in
   use (measured: tools/ui-check/jttytx.sh, case 16). The count of frames gives way first in its row. */
void MainWindow::jttyMacrosSetup (QVBoxLayout * page, QHBoxLayout * row)
{
  m_jttyMacros = new JttyMacros {m_jttyTx, m_jttyBox, this};
  auto * const styles = new QHBoxLayout;
  styles->setSpacing (2);
  QStringList const tips {
    tr ("Run: macros for calling CQ and working the stations that answer (F1-F8, Shift+F1-F8)."),
    tr ("Search and Pounce: macros for answering a station that is calling CQ."),
    tr ("Chat: macros for an ordinary conversation. Optionally puts your call in front of a message that does not contain it.")};
  int n {0};
  for (auto const& name : JttyMacros::builtInSets ())
    {
      auto * const button = new QPushButton {QString {name}.replace ("&", "&&"), m_jttyTab};
      button->setObjectName (QString {"jttyStyle%1"}.arg (n + 1));
      button->setProperty ("macroSet", name);
      button->setCheckable (true);
      button->setFocusPolicy (Qt::NoFocus);
      button->setToolTip (wrap_tooltip (tips.value (n)));   // (the review of 2026-12-10) the page's tips are folded: Qt draws a plain tip in one line (tooltip_wrap.hpp)
      button->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
      // (the click has turned the button's own mark over: the panel is drawn anew by the object's word - or here)
      connect (button, &QPushButton::clicked, this, [this, name] { if (!m_jttyMacros->select (name)) jttyMacrosChanged (); });
      styles->addWidget (button, 2);
      m_jttyStyleButtons << button;
      ++n;
    }
  m_jttyEdit = new QPushButton {tr ("Edit macros..."), m_jttyTab};
  m_jttyEdit->setObjectName ("jttyEditMacros");
  m_jttyEdit->setFocusPolicy (Qt::NoFocus);
  m_jttyEdit->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
  connect (m_jttyEdit, &QPushButton::clicked, this, &MainWindow::jttyMacrosEdit);
  styles->addWidget (m_jttyEdit, 4);
  m_jttyPrefixBox = new QCheckBox {tr ("MyCall: prefix"), m_jttyTab};
  m_jttyPrefixBox->setObjectName ("jttyMyCallPrefix");
  m_jttyPrefixBox->setFocusPolicy (Qt::NoFocus);
  m_jttyPrefixBox->setToolTip (wrap_tooltip (tr ("Chat style only: a message that does not contain your call gets \"YOURCALL: \" put in front of it, "
                                                 "so whoever reads it knows who is sending.")));
  connect (m_jttyPrefixBox, &QCheckBox::toggled, this, [this] (bool on) { m_jttyMacros->setMyCallPrefix (on); });
  styles->addWidget (m_jttyPrefixBox);

  auto * const grid = new QGridLayout;
  grid->setSpacing (2);
  for (int column = 0; column < 4; ++column) grid->setColumnStretch (column, 1);
  for (int key = 1; key <= JttyMacros::keyCount (); ++key)
    {
      auto * const button = new QPushButton {m_jttyTab};
      button->setObjectName (QString {"jttyMacro%1"}.arg (key));
      button->setFocusPolicy (Qt::NoFocus);
      button->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
      connect (button, &QPushButton::clicked, this, [this, key] { m_jttyMacros->functionKey (key); });
      grid->addWidget (button, (key - 1) / 4, (key - 1) % 4);
      m_jttyMacroButtons << button;
    }
  page->insertLayout (0, styles);
  page->insertLayout (1, grid);
  jttyQsoSetup (page);   // (step 2c) the contest side's row, under the keys

  m_jttyEnterBox = new QCheckBox {tr ("Enter sends message"), m_jttyTab};
  m_jttyCount->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Preferred);   // its row has the box beside it now: the count is cut before the row asks for more
  m_jttyEnterBox->setObjectName ("jttyEnterSends");
  m_jttyEnterBox->setFocusPolicy (Qt::NoFocus);
  m_jttyEnterBox->setToolTip (wrap_tooltip (tr ("Enter sends, as chosen for the macro set in Edit macros. Run: CQ, then call + exchange, then TU and log. "
                                                "S&P: my call, then exchange, then TU and log. Chat: like Send message, sending the Tx box with PTT off "
                                                "or ending the over with PTT on.")));
  connect (m_jttyEnterBox, &QCheckBox::toggled, this, [this] (bool on) { m_jttyMacros->setEnterSends (on); });
  row->addWidget (m_jttyEnterBox);

  m_jttyMacros->setWindows (this, m_wideGraph.data ());
  m_jttyMacros->setQsoFields (QList<QWidget *> {} << ui->dxCallEntry << m_jttyRcvd);   // (2c) Enter there is the QSO's next key
  m_jttyMacros->setContestSide (true);   // (step 2c) the exchange, the serial number, the call that is next, the log
  m_jttyMacros->setContext ([this] { JttyMacros::Context context; jttyMacroContext (context); return context; });
  // the transmitter and "send" the window's own way, with its holds - as F9 and the PTT button have them
  m_jttyMacros->setKey ([this] (bool on, bool finalOver) { jttyKey (on, finalOver); });
  m_jttyMacros->setSend ([this] { jttySend (); });
  connect (m_jttyMacros, &JttyMacros::changed, this, &MainWindow::jttyMacrosChanged);
  connect (m_jttyMacros, &JttyMacros::status, this, [this] (QString const& word) { statusBar ()->showMessage (word, 10000); });
  connect (m_jttyMacros, &JttyMacros::focusDxCallWanted, this, &MainWindow::jttyFocusDxCall);
  connect (m_jttyMacros, &JttyMacros::txFrequencyStep, this, &MainWindow::jttyTxFrequencyStep);
  connect (m_jttyMacros, &JttyMacros::logWanted, this, &MainWindow::jttyLog);
  m_jttyMacros->setLogHold ([this] { return jttyLogWaits () ? tr ("Answer the Log QSO window first: the QSO in it is not logged yet.") : QString {}; });
  connect (m_jttyMacros, &JttyMacros::nextQsoWanted, this, &MainWindow::jttyNextQso);
  jttyMacrosChanged ();
}

// the panel as the sets and the options stand (WSJT-X's refreshJttyMacroControls ())
void MainWindow::jttyMacrosChanged ()
{
  if (!m_jttyMacros) return;
  QString const set {m_jttyMacros->currentSet ()};
  // a set of the operator's own has no button: none is marked, and the editor's button names it
  bool const builtIn {m_jttyMacros->currentIsBuiltIn ()};
  for (auto * const button : m_jttyStyleButtons)
    button->setChecked (builtIn && button->property ("macroSet").toString () == set);
  if (m_jttyEdit)
    m_jttyEdit->setToolTip (wrap_tooltip (tr ("Edit the macros, their button labels, and the macro sets.") + "\n" + tr ("The set in use: %1").arg (set)));
  bool shifted {false};
  for (int key = 9; key <= m_jttyMacroButtons.size (); ++key) if (m_jttyMacros->hasMacro (key)) shifted = true;
  for (int key = 1; key <= m_jttyMacroButtons.size (); ++key)
    {
      auto * const button = m_jttyMacroButtons.at (key - 1);
      button->setText (m_jttyMacros->buttonText (key).replace ("&", "&&"));   // a label's "&" is a character, no shortcut's mark
      button->setToolTip (wrap_tooltip (m_jttyMacros->toolTip (key)));   // a macro is as long as the operator made it
      button->setEnabled (m_jttyMacros->hasMacro (key));
      if (key > 8) button->setVisible (shifted);
    }
  if (m_jttyEnterBox && m_jttyEnterBox->isChecked () != m_jttyMacros->enterSends ()) m_jttyEnterBox->setChecked (m_jttyMacros->enterSends ());
  if (m_jttyPrefixBox)
    {
      if (m_jttyPrefixBox->isChecked () != m_jttyMacros->myCallPrefix ()) m_jttyPrefixBox->setChecked (m_jttyMacros->myCallPrefix ());
      m_jttyPrefixBox->setEnabled (m_jttyMacros->chatStyle ());
    }
  if (m_jttyQsoRow) m_jttyQsoRow->setVisible (m_jttyMacros->contestStyle ());   // (step 2c) the contest side's row, for a contest's set
}

/* "Edit macros...": WSJT-X's editor, on a copy of the sets. Its OK is kept in the settings at once - what the
   operator has written is not left to the program's end */
void MainWindow::jttyMacrosEdit ()
{
  if (!m_jttyMacros || !m_jttyMacros->edit (this)) return;
  jttyMacrosStore ();
}

void MainWindow::jttyMacrosStore ()
{
  if (!m_jttyMacros) return;
  m_settings->beginGroup ("Common");
  m_jttyMacros->save (*m_settings);
  m_settings->endGroup ();
}

/* what a macro's tokens stand for now, into a context as it is made. (step 2c) His report is the SNR of the line
   his call was double-clicked on (-10 for a call that was typed); the call that is next and the serial number
   are the row's. The exchange is the serial number: the context's profile stays "none" - the two ARRL activities
   whose exchange WSJT-X sends instead cannot be chosen in this program (JTTY_PLAN.md 8h, 1). */
void MainWindow::jttyMacroContext (JttyMacros::Context& context) const
{
  context.myCall = m_config.my_callsign ();
  context.hisCall = m_hisCall;
  context.grid = m_config.my_grid ();
  context.snr = m_jttyHisSnr;
  if (m_jttyNext) context.callNext = m_jttyNext->text ();
  if (m_jttySerial) context.serial = m_jttySerial->value ();
}

/* CE3TSK 2026-12-08 (JTTY_PLAN.md step 2c, section 8h): the contest side's row on the page, between the keys'
   buttons and the Tx box - what was received, the call that is next, the serial number: WSJT-X's fields, with
   WSJT-X's words in their tool tips. (WSJT-X's "Call:" is this program's DX Call box, which stands beside the
   page; its "Sent:" would repeat the serial number, the one exchange this program sends - 8h.) Shown while the
   set in use is a contest's (jttyMacrosChanged ()). The fields take what width there is. */
void MainWindow::jttyQsoSetup (QVBoxLayout * page)
{
  m_jttyQsoRow = new QWidget {m_jttyTab};
  m_jttyQsoRow->setObjectName ("jttyQsoRow");
  auto * const row = new QHBoxLayout {m_jttyQsoRow};
  row->setContentsMargins (0, 0, 0, 0);
  row->setSpacing (3);
  auto * const rcvd = new QLabel {tr ("Rcvd:"), m_jttyQsoRow};
  m_jttyRcvd = new QLineEdit {m_jttyQsoRow};
  m_jttyRcvd->setObjectName ("jttyRcvd");
  m_jttyRcvd->setToolTip (wrap_tooltip (tr ("Exchange received from this station, saved in the log. Shift+double-click a word in a decode pane to add it.")));
  m_jttyRcvd->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
  rcvd->setBuddy (m_jttyRcvd);
  auto * const next = new QLabel {tr ("Call next"), m_jttyQsoRow};
  m_jttyNext = new QLineEdit {m_jttyQsoRow};
  m_jttyNext->setObjectName ("jttyCallNext");
  m_jttyNext->setToolTip (wrap_tooltip (tr ("Callsign to be worked next, sent by %Q. Ctrl+double-click a callsign in a decode pane to fill it. "
                                            "A macro with both %Q and %L (Run F6, TU NOW) logs the current QSO and makes this the new call.")));
  m_jttyNext->setSizePolicy (QSizePolicy::Ignored, QSizePolicy::Fixed);
  next->setBuddy (m_jttyNext);
  auto * const serial = new QLabel {tr ("Nr"), m_jttyQsoRow};
  m_jttySerial = new QSpinBox {m_jttyQsoRow};
  m_jttySerial->setObjectName ("jttySerial");
  m_jttySerial->setRange (1, 5000);
  m_jttySerial->setAlignment (Qt::AlignCenter);
  m_jttySerial->setToolTip (wrap_tooltip (tr ("Serial number of QSO for contest exchange.")));
  serial->setToolTip (m_jttySerial->toolTip ());
  serial->setBuddy (m_jttySerial);
  row->addWidget (rcvd);
  row->addWidget (m_jttyRcvd, 3);
  row->addWidget (next);
  row->addWidget (m_jttyNext, 2);
  row->addWidget (serial);
  row->addWidget (m_jttySerial);
  page->insertWidget (2, m_jttyQsoRow);
}

/* another station in DX Call (on_dxCallEntry_textChanged ()): his report is no longer the one read off a line, and
   what was received was the exchange of the station before (WSJT-X's on_dxCallEntry_textChanged ()). In EVERY
   mode (the step's review; WSJT-X does it in the mode alone): a call changed while another mode was on left the
   station before's exchange and report to be sent and logged for the new one when the mode came back. */
void MainWindow::jttyQsoReset ()
{
  if (!m_jttyRcvd) return;
  m_jttyHisSnr = -10;
  m_jttyRcvd->clear ();
}

/* a macro's "%L" (WSJT-X's logJttyQso ()): the QSO goes to the log as the Log QSO button sends it there, with the
   exchange as it was sent and as it was received - each with the contest's report in front, as the log reads
   them (jttylog.h) - and the serial number counts on, whether the Log QSO window is confirmed or not. */
void MainWindow::jttyLog ()
{
  if (m_mode != "JTTY" || !m_jttyMacros || !m_jttySerial || m_hisCall.isEmpty ()) return;
  m_jttyLogSent = jtty_log::logged (m_jttyMacros->expanded ("%E"));
  m_jttyLogRcvd = jtty_log::logged (m_jttyRcvd->text ());
  on_logQSOButton_clicked ();
  m_jttyLogSent.clear ();
  m_jttyLogRcvd.clear ();
  m_jttySerial->setValue (m_jttySerial->value () + 1);
}

/* (the review of step 2c) the Log QSO window is open with a QSO that has not been answered - confirmed or cancelled.
   It holds one QSO: a macro that logs is refused until it is answered (jttymacros.h, setLogHold ()). */
bool MainWindow::jttyLogWaits () const
{
  return !m_logDlg.isNull () && m_logDlg->isVisible ();
}

/* a macro with "%Q" and "%L" - Run's "TU Now" - has sent the next station its number and logged the QSO: the call
   that is next is the DX call now (WSJT-X's sendJttyFunctionKey ()). The DX call's change clears what was received. */
void MainWindow::jttyNextQso (QString const& call)
{
  if (m_mode != "JTTY" || !m_jttyNext) return;
  ui->dxCallEntry->setText (call);
  m_jttyNext->clear ();
}

/* a double click on one of JTTY's lines (doubleClickOnCall ()), in the mode - WSJT-X's three meanings
   (handleDecodeSelection ()): the word under the mouse is the DX call, and his report the SNR of the line it
   stands in; with Shift it is added to what was received; with Ctrl it is the call that is next. With the mode
   left such a line stays what it was since step 1: nothing to click. */
void MainWindow::jttyLineClicked (DisplayText * window)
{
  if (m_mode != "JTTY" || !window || !m_jttyRcvd) return;
  auto const block = window->document ()->findBlock (window->clickPosition ());
  QString const word {JttyLines::wordAt (block, window->clickPosition () - block.position ()).toUpper ()};
  if (word.isEmpty ()) return;
  /* (the step's review) with the contest side's row not shown - the Chat style - its fields take nothing: a click
     with Shift or Ctrl would fill them out of sight */
  bool const row {m_jttyQsoRow && !m_jttyQsoRow->isHidden ()};
  if (!row && (window->clickModifiers () & (Qt::ShiftModifier | Qt::ControlModifier))) return;
  if (window->clickModifiers () & Qt::ShiftModifier)
    {
      QString const text {m_jttyRcvd->text ().simplified ()};
      m_jttyRcvd->setText (text.isEmpty () ? word : text + " " + word);
      return;
    }
  if (window->clickModifiers () & Qt::ControlModifier)
    {
      m_jttyNext->setText (word);
      return;
    }
  ui->dxCallEntry->setText (word);              // (his report goes back to -10 with the call's change: jttyQsoReset ())
  m_jttyHisSnr = JttyLines::snrOf (block);
}

// F10: the DX call's field, its text marked - the next key typed is the new call (WSJT-X's focusJttyDxCall ())
void MainWindow::jttyFocusDxCall ()
{
  activateWindow ();
  raise ();
  ui->dxCallEntry->setFocus (Qt::ShortcutFocusReason);
  ui->dxCallEntry->selectAll ();
}

/* Shift+F11, Shift+F12: the Tx frequency 150 Hz down or up. Not while the box is locked - a transmission under
   way with "Allow Tx frequency changes while transmitting" off: a key does not go where the mouse may not. */
void MainWindow::jttyTxFrequencyStep (int hz)
{
  if (m_mode != "JTTY" || !ui->TxFreqSpinBox->isEnabled ()) return;
  ui->TxFreqSpinBox->setValue (ui->TxFreqSpinBox->value () + hz);
}

/* the Tx box's text has changed. Typing is the operator at the station: the Tx watchdog's minutes begin anew. And
   (the review of step 2b) text that has come into the box while another page of the message tabs is in front -
   typed with no field focused, a macro's, a key of the Wide Graph - brings the mode's page to the front: nothing
   is typed, and nothing goes out, where the operator does not see it. */
void MainWindow::jttyBoxChanged ()
{
  if (m_mode != "JTTY") return;
  txwatchdog (false);
  if (m_jttyBox->toPlainText ().isEmpty () || ui->tabWidget->currentWidget () == m_jttyTab) return;
  if (ui->tabWidget->isTabEnabled (ui->tabWidget->indexOf (m_jttyTab))) ui->tabWidget->setCurrentWidget (m_jttyTab);
}

/* into JTTY or out of it (jttyModeState ()): the transmit object takes nothing in another mode, nor with audio
   through TCI; the mode shows its page of the message tabs, and leaving it shows the page that stood before */
void MainWindow::jttyTxMode ()
{
  if (!m_jttyTx) return;
  bool const on {m_mode == "JTTY" && !m_tci};
  if (!on && m_jttyTx->active ()) jttyStopWanted (JttyTransmit::Cancelled);   // the mode left under a transmission
  m_jttyTx->setEnabled (on);
  if (m_jttyMacros) m_jttyMacros->setEnabled (on);   // (step 2b) and the mode's keys with it
  int const page {ui->tabWidget->indexOf (m_jttyTab)};
  /* CE3TSK 2026-12-28 (the operator: "instead of being disabled it is hidden"): the page is among the message tabs while the
     mode is on, and in no other mode - as page "Q" (modePages ()). Asked before it is taken out: Qt then shows the page beside it */
  bool const shown {ui->tabWidget->currentWidget () == m_jttyTab};
  // the pages by themselves, never by a number: the band-hopping page has made the numbers unsteady (messageTab ())
  if (on)
    {
      if (!shown)
        {
          if (page < 0) ui->tabWidget->addTab (m_jttyTab, "J");
          ui->tabWidget->setCurrentWidget (m_jttyTab);
        }
    }
  else
    {
      if (shown) ui->tabWidget->setCurrentIndex (0);   // CE3TSK 2026-12-29 (the operator): tab "1", as from "Q" and "M"
      if (page >= 0) ui->tabWidget->removeTab (page);
    }
  jttyTxChanged ();
}

// a JTTY transmission is being started, is under way, or is stopping
bool MainWindow::jttyTransmitting () const
{
  return m_jttyTx && m_jttyTx->active ();
}

/* what the transmit object is told before a transmission begins. The Tx frequency's split is set first, as at
   every transmission's start: the tones are made when the text is committed, before the PTT is up, and have to be
   made for the audio frequency the rig is then on. Then the rig's TX delay, the alphabet (Decode > JTTY > lower
   case), and how our own text looks - in the Rx Frequency window and in the sent part of the Tx box: the window's
   font and the colours of a transmitted message in every mode. */
void MainWindow::jttyTxTell ()
{
  setXIT (ui->TxFreqSpinBox->value ());
  m_jttyTx->setTxFrequency (ui->TxFreqSpinBox->value () - m_XIT);
  m_jttyTx->setShownFrequency (ui->TxFreqSpinBox->value ());
  m_jttyTx->setTxDelayMs (int (1000.0 * m_config.txDelay ()));
  m_jttyTx->setLowerCase (m_jttyLowerCase);
  m_jttyTx->setEchoStyle (ui->decodedTextBrowser2->contentFont (), m_config.color_TxMsg (),
                          QColor {Radio::convert_dark ("#000000", m_useDarkStyle)});
}

/* what keeps the transmitter off, whichever key asks for it, with a word: Tune (the sound output plays one
   source), and the radio's antenna tuner at work - the 6 s after a right click on Tune that hold Enable Tx in the
   other modes (atutune.h, TODO.md 3.-195): F9 and Enter are the operator's ways to transmit here */
bool MainWindow::jttyTxHeld ()
{
  if (m_tune)
    {
      statusBar ()->showMessage (tr ("JTTY: not while Tune is on"), 10000);
      return true;
    }
  if (atu_tune::holdsEnableTx (m_atuTuneClock.isValid (), m_atuTuneClock.isValid () ? m_atuTuneClock.elapsed () : -1))
    {
      statusBar ()->showMessage (tr ("JTTY: the transmitter stays off for %1 s after a right click on Tune, while the radio's antenna tuner works")
                                 .arg (atu_tune::enableTxHoldMs / 1000), 10000);
      return true;
    }
  /* (step 2c; the review of step 2b, 7) and the guard that keeps other modes out of the WSPR sub-band, asked here
     as it is asked when the transmission begins (jttyTransmitWanted ()): there the answer comes behind the key - a
     macro that logs, "%L", had moved Enter's sequence and logged a QSO whose last over never went out. Held here,
     the macro's text stands in the box, the sequence does not move and nothing is logged. */
  Frequency const air {m_freqNominal + ui->TxFreqSpinBox->value ()};
  if (tx_step::tx_guard (air, tx_step::wspr_sub_band (air, m_mode), m_mode, m_houndTXfreqJumps,
                         ui->TxFreqSpinBox->value (), ui->txrb1->isChecked ()).block)
    {
      statusBar ()->showMessage (tr ("JTTY: nothing is transmitted on this frequency"), 10000);
      return true;
    }
  return false;
}

/* F9, the PTT button, a macro's "%[" and "%]" (step 2b): the transmitter on or off. (The Tx watchdog is the
   operator's here: a key of the transmitter's is the operator at the station, and the watchdog's minutes begin
   anew.) finalOver: turned on for an over that is ended at once - a macro that keys and closes it - so that what is
   committed with the keying carries the end mark. */
void MainWindow::jttyKey (bool on, bool finalOver)
{
  if (!m_jttyTx || m_mode != "JTTY") return;
  txwatchdog (false);
  if (on && jttyTxHeld ()) { jttyTxChanged (); return; }
  if (on) jttyTxTell ();
  m_jttyTx->setPtt (on, finalOver);
  jttyTxChanged ();
}

// Enter in the Tx box: the box is sent once - or, with the transmitter on, the over is ended
void MainWindow::jttySend ()
{
  if (!m_jttyTx || m_mode != "JTTY") return;
  txwatchdog (false);
  if (!m_jttyTx->armed ())
    {
      if (jttyTxHeld ()) return;   // (with the transmitter on Enter ends the over, which nothing holds)
      jttyTxTell ();
    }
  m_jttyTx->send ();
}

/* the transmit object has the first audio of a transmission queued: the transmission begins. This program's
   transmissions are the period's - guiUpdate () raises the PTT when it is Tx time and makes the period's message;
   JTTY's is not, and is begun here as Tune's is begun there: the window marks itself transmitting (Monitor off for
   the transmission, the controls), and the PTT is raised with the same four statements guiUpdate () uses. The
   rig's answer starts the sequencer's delay and startTx2 (), and transmit () starts JTTY's audio device where it
   starts the Modulator in the other modes. In front of it the program's refusals: the Tx watchdog expired, the
   guard that keeps other modes out of the WSPR sub-band, a PTT that is up already, Tune switched on meanwhile. */
void MainWindow::jttyTransmitWanted ()
{
  Frequency const air {m_freqNominal + ui->TxFreqSpinBox->value ()};
  auto const guard = tx_step::tx_guard (air, tx_step::wspr_sub_band (air, m_mode), m_mode, m_houndTXfreqJumps,
                                        ui->TxFreqSpinBox->value (), ui->txrb1->isChecked ());
  /* and not while the PTT is up for something else (Tune): the audio's start is the sequencer's delay alone
     (txstep.h, audio_start; test/tx_audio_start_wiring.sh), which runs from the rig's answer to THIS PTT */
  if (m_txwatchdog || guard.block || m_mode != "JTTY" || 0 != g_iptt || m_tune)
    {
      statusBar ()->showMessage (m_txwatchdog ? tr ("JTTY: nothing is transmitted while the Tx watchdog has expired")
                                 : guard.block ? tr ("JTTY: nothing is transmitted on this frequency")
                                 : tr ("JTTY: nothing is transmitted now"), 10000);
      /* refused: nothing of the program's transmission is touched - no stopTx (), which would drop a PTT that is
         another's. The object alone is told, as stopTx () and stopTx2 () tell it: what it queued is cancelled, the
         transmitter is off, and it may begin again. */
      if (m_config.write_decoded_debug ()) writeToALLTXT ("JTTY: a transmission is refused");
      m_jttyTx->stopped ();
      m_jttyTx->released ();
      return;
    }
  m_curMsgTx = "JTTY"; m_currentMessage = m_curMsgTx; m_txShown.clear ();
  /* (the review of step 2a) What the window knows of the rig's PTT: we lowered it (stopTx2 (); g_iptt is 0 here).
     The rig's report of that may never be passed on - the rig thread waits 100 ms behind a PTT-off, and by then
     this PTT-on is the newest command, whose report alone is passed on (Configuration) - and the PTT's rise in
     handle_transceiver_update () would find no edge: no sequencer's delay, no audio, a keyed rig and silence until
     the object's watchdog. The period modes never key again that fast; F9 and Enter do. (tools/ui-check/jttytx.sh,
     case 8: F9 a tenth of a second behind an over's end, Enter a quarter of a second behind one.) */
  m_rigState.ptt (false);
  /* the PTT, with guiUpdate ()'s four statements and in guiUpdate ()'s order: BEFORE the window is marked
     transmitting - setRig () sends nothing once it is, where Tx frequency changes are not allowed meanwhile */
  g_iptt = 1;
  setRig ();
  setXIT (ui->TxFreqSpinBox->value ());
  Q_EMIT m_config.transceiver_ptt (true);       //Assert the PTT
  m_tx_when_ready = true;
  if (m_config.write_decoded_debug ()) writeToALLTXT ("JTTY: the PTT is raised for a transmission");
  if (!m_transmitting)
    {
      // as guiUpdate () marks every transmission's start: the Tx frequency held where the settings hold it, the
      // controls, and the status told (the UDP clients' "transmitting")
      m_transmitting = true;
      if (!m_config.tx_QSY_allowed ()) ui->TxFreqSpinBox->setDisabled (true);
      transmitDisplay (true);
      statusUpdate ();
    }
}

/* the transmit object wants stopTx (): its transmission has ended (the queue ran dry behind the last text), was
   cancelled (Esc; only diddle was left; the diddle's limit), or failed (a watchdog of its own - 2026-12-12: the
   one of the audio's start among them, a keyed rig that got no audio). stopTx () tells the object in turn
   (stopped ()), whoever called it. */
void MainWindow::jttyStopWanted (int why)
{
  if (m_config.write_decoded_debug ())
    writeToALLTXT (QString {"JTTY: the transmission ends (%1)"}.arg (JttyTransmit::Finished == why ? "finished"
                   : JttyTransmit::Cancelled == why ? "cancelled" : JttyTransmit::TimedOut == why ? "timed out"
                   : JttyTransmit::NotStarted == why ? "the audio did not start" : "failed"));
  stopTx ();
}

// the lamp, the count of frames and the PTT button follow the transmit object
void MainWindow::jttyTxChanged ()
{
  if (!m_jttyTx || !m_jttyLamp) return;
  static char const * const colours[] = {"", "#99dd99", "#ff6666", "#ffb266", "#ff9999"};
  QString const texts[] = {QString {}, tr ("Rx"), tr ("Tx"), tr ("Diddle"), tr ("Tx -> Rx")};
  int const lamp {qBound (0, int (m_jttyTx->lamp ()), 4)};
  if (m_jttyLamp->text () != texts[lamp])
    {
      m_jttyLamp->setText (texts[lamp]);
      m_jttyLamp->setStyleSheet (lamp ? QString {"QLabel{background-color: %1; color: black; font-weight: bold; border-radius: 4px; padding: 2px 8px}"}
                                          .arg (QLatin1String {colours[lamp]}) : QString {});
    }
  QString const count {m_jttyTx->framesTotal () > 0
      ? tr ("Frames: %1/%2").arg (m_jttyTx->framesSent ()).arg (m_jttyTx->framesTotal ()) : QString {}};
  if (m_jttyCount->text () != count) m_jttyCount->setText (count);
  if (m_jttyPtt->isChecked () != m_jttyTx->armed ()) m_jttyPtt->setChecked (m_jttyTx->armed ());
  QString tip {tr ("F9 turns the transmitter on and off: on, what is typed is sent as it is typed and diddle fills the gaps; "
                   "off, what is queued is sent and the transmitter drops. Esc cancels at once.")};
  if (!m_jttyTx->pendingText ().isEmpty ()) tip += "\n\n" + tr ("Still to be sent:") + "\n" + m_jttyTx->pendingText ();
  if (!m_jttyTx->notice ().isEmpty ()) tip += "\n\n" + m_jttyTx->notice ();
  tip = wrap_tooltip (tip);   // (the review of 2026-12-10) folded - what is still to be sent with it - before it is held against the tip that stands
  if (m_jttyPtt->toolTip () != tip) m_jttyPtt->setToolTip (tip);
}

// a piece of our text has gone out whole: it is the message being sent, for the status bar's "Tx:" - as far as
// forty characters of it (a piece is up to a message's eighty)
void MainWindow::jttyTxSaid (QString const& text)
{
  m_curMsgTx = text.size () > 40 ? text.left (39) + QChar {0x2026} : text;
  m_currentMessage = text; m_txShown.clear ();
}

/* an over has ended - the transmitter dropped, or the transmission was cancelled: what of it went out is filed in
   ALL.TXT as one line, in the form of every mode's transmission, and is the "LastTx" of the status bar */
void MainWindow::jttyOver (QString const& text)
{
  m_curMsgTx = text; m_currentMessage = text; m_txShown.clear ();   // (txShown (): what stopTx2 () shows as LastTx)
  if (!(m_config.write_decoded () || m_config.write_decoded_debug ())) return;
  QFile f;
  if (!openAllTxt (f)) return;
  QTextStream out (&f);
  out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz") << "(" << m_jtdxtime->GetOffset() << ")"
      << "  Transmitting " << qSetRealNumberPrecision (12)
      << (m_freqNominal / 1.e6) << " MHz + " << ui->TxFreqSpinBox->value () <<"Hz  JTTY:  " << text << "\n";
}

void MainWindow::jttyMenuMark ()
{
  if (!m_jttyFtolGroup) return;
  for (auto a : m_jttyFtolGroup->actions ()) a->setChecked (a->data ().toInt () == m_jttyFTol);
  ui->actionJTTY_LowerCase->setChecked (m_jttyLowerCase);
  if (m_jttyLines) m_jttyLines->setLowerCase (m_jttyLowerCase);
}

/* into JTTY or out of it (commonActions (), and the slot that does not come through it): the Detector's continuous
   feed is on while the mode is, and off in every other - the audio then goes to the period's buffer alone, as it
   always did. (Audio that comes through TCI does not pass the Detector; the mode's slot refuses the mode then.) */
void MainWindow::jttyModeState ()
{
  bool const on {m_mode == "JTTY" && !m_tci};
  jttyTxMode ();   // (step 2a) the transmit side follows the mode too
  if (on == m_jttyOn) return;
  m_jttyOn = on;
  if (on) jttyNewContext ();
  else Q_EMIT jttyContinuous (false, 0);
}

/* what is being received is another thing from here on - the mode entered, the dial moved: a new number, and the
   dial it stands for. The Detector ends the reception under way and the next audio begins one under the new number. */
void MainWindow::jttyNewContext ()
{
  m_jttyDial = static_cast<qint64> (m_freqNominal);
  m_jttyDials.insert (++m_jttyContext, m_jttyDial);
  m_jttyDials.remove (m_jttyContext - 16);   // the receptions of sixteen changes ago have ended long since
  Q_EMIT jttyContinuous (true, m_jttyContext);
}

/* every block of audio while the mode is on (dataSink ()): the dial has moved - what follows is another reception's,
   so that no message is put together from two frequencies and each line is filed under its own dial; and where the
   receiver looks: the waterfall's range, the Rx frequency and F Tol, as they stand. */
void MainWindow::jttyTick ()
{
  if (m_jttyOn && !m_diskData && static_cast<qint64> (m_freqNominal) != m_jttyDial) jttyNewContext ();
  if (m_diskData) return;   // a recording's walk keeps what stood when it was opened (jttyPlayRecording ())
  // the waterfall's range by its geometry as it stands (FmaxNow ()): Fmax () is what the last draw found
  if (m_jttyReceiver)
    m_jttyReceiver->setSearch (m_wideGraph->nStartFreq (), m_wideGraph->FmaxNow (), float (ui->RxFreqSpinBox->value ()), float (m_jttyFTol));
  if (m_jttyLines) m_jttyLines->setSelection (float (ui->RxFreqSpinBox->value ()), float (m_jttyFTol));
}

// a reception has begun: what its lines are told with - their group, its moment, the dial, where the Rx frequency stood
void MainWindow::jttyBegan (quint64 session, quint64 context, qint64 anchorUtcMs)
{
  JttyReception r;
  r.group = ++m_jttyGroup;
  r.anchor = QDateTime::fromMSecsSinceEpoch (anchorUtcMs, Qt::UTC);
  r.dialHz = m_jttyDials.value (context, m_jttyDial);
  r.myCall = m_config.my_callsign ();
  r.file = false;
  r.current = false;
  r.center = float (ui->RxFreqSpinBox->value ());
  r.tolerance = float (m_jttyFTol);
  m_jttyReceptions.insert (session, r);
}

/* what the receiver said after a step: into the two windows. A reception that is still the one under way, with
   the mode on, is shown by the Rx frequency and F Tol as they stand now; one that has been left - the dial moved,
   the mode changed - by what stood when it began. */
void MainWindow::jttySaid (JttyUpdates const& said)
{
  if (!m_jttyLines) return;
  if (said.file && said.session != m_jttyFileRun) return;   // a recording overtaken by the next one opened
  auto const it = m_jttyReceptions.constFind (said.file ? (said.session | (quint64 (1) << 63)) : said.session);
  if (it == m_jttyReceptions.constEnd ()) return;
  JttyReception r {it.value ()};
  r.current = !said.file && m_mode == "JTTY" && said.context == m_jttyContext;
  m_jttyLines->setFont (ui->decodedTextBrowser->contentFont ());
  m_jttyLines->setSpotting (m_config.spot_to_psk_reporter ());
  m_jttyLines->apply (said, r);
}

void MainWindow::jttyEnded (quint64 session)
{
  m_jttyReceptions.remove (session);
}

/* the audio a step needed was no longer there, or the mailbox ran over (the receiver's thread was kept from its work
   for three minutes): the receiver has ended the reception. Where the Detector still holds it as under way
   (restart) it is told to end it too, so that the next audio begins another; not when the mailbox ran over - its
   publisher has begun another already, and that one would be cut (the review of step 1). The words are WSJT-X's. */
void MainWindow::jttyLost (bool restart)
{
  statusBar ()->showMessage (tr ("JTTY receive audio was lost; decoding restarted."), 10000);
  if (m_config.write_decoded_debug ()) writeToALLTXT ("JTTY receive audio was lost; decoding restarted");
  if (restart) Q_EMIT jttyEnd (jtty::reason_input_error);
}

/* a recording opened in the mode (diskDat ()): a copy of its samples goes to the receiver's thread, which walks it as
   WSJT-X's window walks a file and as lib/jtty/jttyrx.f90 does (JttyReceiver::file ()). As far as 180 s of it are
   read - the mode's period, WSJT-X's limit too. Its lines carry the moments its name gives (jttymode.h), or none. */
void MainWindow::jttyPlayRecording ()
{
  if (!m_jttyReceiver) return;
  int const n {qBound (0, int (dec_data.params.kin), jtty::period_s * 12000)};
  QVector<qint16> samples (n);
  std::copy (dec_data.d2, dec_data.d2 + n, samples.begin ());
  QDateTime const start {jtty::recording_start (m_path)};
  /* the waterfall's range by its geometry as it stands (FmaxNow ()), not as the last draw found it: a recording
     opened right after the program's start was read as far as a range nothing had drawn yet (found by
     tools/ui-check/jttyrx.sh), and the Wide Graph draws only every N Avg-th row (the review of step 1) */
  m_jttyReceiver->setSearch (m_wideGraph->nStartFreq (), m_wideGraph->FmaxNow (), float (ui->RxFreqSpinBox->value ()), float (m_jttyFTol));
  m_jttyReceptions.remove (m_jttyFileRun | (quint64 (1) << 63));
  m_jttyReceiver->setFileRun (++m_jttyFileRun);
  JttyReception r;
  r.group = ++m_jttyGroup;
  r.anchor = start;
  r.dialHz = static_cast<qint64> (m_freqNominal);
  r.myCall = m_config.my_callsign ();
  r.file = true;
  r.current = false;
  r.center = float (ui->RxFreqSpinBox->value ());
  r.tolerance = float (m_jttyFTol);
  m_jttyReceptions.insert (m_jttyFileRun | (quint64 (1) << 63), r);
  if (m_jttyLines) m_jttyLines->forgetFile ();
  if (m_config.write_decoded_debug ())
    writeToALLTXT (QString {"JTTY recording: %1 samples, %2 to %3 Hz, Rx %4 Hz, F Tol %5"}.arg (n).arg (m_wideGraph->nStartFreq ())
                   .arg (m_wideGraph->FmaxNow ()).arg (ui->RxFreqSpinBox->value ()).arg (m_jttyFTol));
  Q_EMIT jttyFile (samples, m_jttyFileRun, 0, start.isValid () ? start.toMSecsSinceEpoch () : 0);
}

// a recording has been walked: the next one of "Decode remaining files in directory" may be opened
void MainWindow::jttyFileDone (quint64 run, int lines)
{
  if (run != m_jttyFileRun) return;
  if (m_config.write_decoded_debug ()) writeToALLTXT (QString {"JTTY recording walked: %1 line(s)"}.arg (lines));
  // the next recording when the waterfall's rows of this one are done too (diskDat ())
  if (m_jttyDrawing) m_jttyFileEnded = true;
  else if (m_diskData) m_startAnother = m_loopall;
}

/* a message has ended - complete, expired, or reception ended: its line in ALL.TXT, under the header of its own dial
   and mode as every decode's is (decodeorigin.h), when decodes are written or the line names our call - the other
   modes' rule. The line is jttymode.h's: the moment the message began, then WSJT-X's "freq dB  text". */
void MainWindow::jttyLineEnded (QString const& line, QDateTime const& began, qint64 dialHz, bool /* file */, int /* terminal */)
{
  if (!(line.contains (m_baseCall, Qt::CaseInsensitive) || m_config.write_decoded () || m_config.write_decoded_debug ())) return;
  QFile f;
  if (!openAllTxt (f)) return;
  QTextStream out (&f);
  decode_origin::Origin const origin {dialHz, QStringLiteral ("JTTY")};
  if (m_RxLog==1 || decode_origin::needs_header (origin, m_allTxtHeader.dial, m_allTxtHeader.mode))
    {
      out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss")
          << "  " << qSetRealNumberPrecision (12) << (origin.dial / 1.e6) << " MHz  " << origin.mode << "\n";
      m_RxLog=0;
      m_allTxtHeader = origin;
    }
  out << jtty::all_txt_line (began.isValid () ? began : m_jtdxtime->currentDateTimeUtc2 (), line) << "\n";
}

/* a completed "CQ call", "DE call" or "call call" line of a standard call that is not ours (jttylines.h, WSJT-X's
   rule): to PSK Reporter as WSJT-X sends it - the mode JTTY, the moment the message began, the grid when one
   follows the call and none otherwise. This program's own, as for every mode here: not a call whose country
   cty.dat does not know. */
void MainWindow::jttySpot (QString const& call, QString const& grid, qint64 frequencyHz, int snr, QDateTime const& began)
{
  if (!m_config.spot_to_psk_reporter () || countryUnknown (call)) return;
  pskSetLocal (m_config.bands ()->find (static_cast<Frequency> (frequencyHz)));
  psk_Reporter->addRemoteStation (call, grid, QString::number (frequencyHz), "JTTY", QString::number (snr),
                                  QString::number (began.toSecsSinceEpoch ()));
}

void MainWindow::on_actionFT8_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="FT8";
  WSPR_config(false);
  switch_mode (Modes::FT8);
  m_modeTx="FT8";
  m_hsymStop=50;
  setModeLabelStyle ("FT8");
  ui->actionFT8->setChecked(true);
  ui->pbTxMode->setText("Tx FT8 ~");
  ui->pbTxMode->setEnabled(false);
  on_AutoSeqButton_clicked(true);
  m_TRperiod=15.0;
  commonActions();
  if(!m_hint) ui->hintButton->click();
  ui->hintButton->setEnabled(false); ui->hintButton->setVisible(false);
  ui->candListSpinBox->setEnabled(true); ui->DTCenterSpinBox->setEnabled(true);
  ui->DTCenterSpinBox->setVisible(true); ui->pbTxMode->setVisible(false);
  enableHoundAccess(true);
}

void MainWindow::on_actionJT65_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  if(messages_77bit (m_mode) or m_mode=="T10" or m_mode.left(4)=="WSPR" or m_mode=="JTTY") {   // CE3TSK 2026-11-17: MSK144 (modetiming.h); 2026-12-07: JTTY
// If coming from FT,T10 or WSPR mode, pretend temporarily that we're coming
// from JT9 and click the pbTxMode button
    m_modeTx="JT9";
    on_pbTxMode_clicked();
  }
  m_mode="JT65";
  WSPR_config(false);
  switch_mode (Modes::JT65);
  if(m_modeTx!="JT65") on_pbTxMode_clicked();
  m_TRperiod=60.0;
  m_hsymStop=173; if(m_config.decode_at_52s()) m_hsymStop=179;
  setModeLabelStyle ("JT65");
  ui->actionJT65->setChecked(true);
  ui->pbTxMode->setText("Tx JT65  #");
  ui->pbTxMode->setEnabled(false);
  commonActions();
  enableHoundAccess(false);
}

void MainWindow::on_actionJT9_JT65_triggered()
{
  if (m_mode=="WSPR-2") killFile();
  m_mode="JT9+JT65";
  WSPR_config(false);
  switch_mode (Modes::JT65);
  ui->pbTxMode->setText("Tx JT65  #"); ui->pbTxMode->setEnabled(true);
  m_modeTx="JT65";
  m_TRperiod=60.0;
  m_hsymStop=173; if(m_config.decode_at_52s()) m_hsymStop=179;
  setModeLabelStyle ("JT9+JT65");
  ui->actionJT9_JT65->setChecked(true);
  commonActions();
  enableHoundAccess(false);
}

void MainWindow::on_actionWSPR_2_triggered()
{
  m_mode="WSPR-2";
  WSPR_config(true);
  switch_mode (Modes::WSPR);
  m_modeTx="WSPR-2";                                    //### not needed ?? ###
  m_TRperiod=120.0;
  if (m_tci) Q_EMIT m_config.transceiver_period(m_TRperiod); // TODO - not thread safe
  else {  m_modulator->setPeriod(m_TRperiod); m_detector->setPeriod(m_TRperiod); }// TODO - not thread safe
  m_nsps=6912;                   //For symspec only
  m_FFTSize = m_nsps / 2;
  if (m_tci) Q_EMIT m_config.transceiver_blocksize (m_FFTSize);
  else Q_EMIT FFTSize (m_FFTSize);
  m_hsymStop=396;
  m_toneSpacing=12000.0/8192.0;
  setModeLabelStyle ("WSPR-2");
  mode_label->setText(m_mode);
  ui->actionWSPR_2->setChecked(true);
  m_wideGraph->setPeriod(m_TRperiod,m_nsps);
  m_wideGraph->setMode(m_mode);
  m_wideGraph->setModeTx(m_modeTx);
  mskModeState ();   // CE3TSK 2026-11-17: out of MSK144 - this slot does not come through commonActions ()
  modePages ();    // CE3TSK 2026-12-28: and out of Q65
  jttyModeState ();  // CE3TSK 2026-12-07: and out of JTTY
  ui->TxFreqSpinBox->setValue(ui->WSPRfreqSpinBox->value());
  ui->pbTxMode->setText(tr("Tx WSPR"));
  ui->pbTxMode->setEnabled(false);
  /* CE3TSK: every other mode slot says so; this one left Hound (and with it S-Hound, which has
     the TX period parked) switched on in a mode that has neither. Before the two lines below,
     which grey the TX minute button for WSPR - handing the period back enables it. */
  enableHoundAccess(false);
  setMinButton();
  ui->TxMinuteButton->setEnabled(false); ui->candListSpinBox->setEnabled(false);
  ui->DTCenterSpinBox->setEnabled(false); ui->DTCenterSpinBox->setVisible(false);
  setClockStyle(true);
  progressBar->setMaximum(int(m_TRperiod));
  progressBar->setFormat("%v/%m");
  statusChanged();
  on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

void MainWindow::switch_mode (Mode mode)
{
  /* CE3TSK 2026-10-20 (review 3.-155 4): a mode changed by hand is the operator taking over - here, not only in
     band_changed (), which a mode with no row near the dial (FT4 on 160 m) never reaches */
  if (hopping () && !m_ownChange) stopHopping (tr ("the band or mode was changed"));
  mskNewRun ();   // CE3TSK 2026-11-17: into MSK144, out of it, or its T/R period changed - what waits is of before
  /* CE3TSK 2026-12-14 (Q65_PLAN.md 8h): the flag is a mode's (q65pileup.h), and so are the callers' "#" - forgotten when the mode
     changes; not when the Settings' OK runs the same mode's slot again (the review of 8h, finding 5: a repeat in a QSO went without
     its flag after an OK), as WSJT-X forgets them only at a change of mode */
  if (m_lastMode != m_mode) { m_q65PileupFlag.forget (); m_q65PileupCopied.forget (); }
  q65PileupApply ();           //   and Pileup in force in Q65 alone - its rules before the new mode's messages are made
// m_lastMode value is deliberately not assigned in constructor to let qsohistory init at SW startup 
  if(m_lastMode!=m_mode) {
     if (m_lastMode == "FT4") Q_EMIT m_config.transceiver_ft4_mode (false);
     else if (m_mode == "FT4") Q_EMIT m_config.transceiver_ft4_mode (true);
     m_qsoHistory.init(); 
     m_lastMode=m_mode; 
     if(m_config.write_decoded_debug()) writeToALLTXT("QSO history initialized by switch_mode");
  } 
  m_okToPost = false;
  m_config.frequencies ()->filter (m_config.region (),mode);
  auto const& row = m_config.frequencies ()->best_working_frequency (m_freqNominal);
  if (row >= 0) {
    ui->bandComboBox->setCurrentIndex (row);
    on_bandComboBox_activated (row);
  }
  if (!m_mode.startsWith ("WSPR")) {
	countQSOs ();
	if (m_config.prompt_to_log ()) { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#99ff99",m_useDarkStyle))); }
	else if (m_config.autolog ()) { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#9999ff",m_useDarkStyle))); }
	else { qso_count_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#ffffff",m_useDarkStyle))); }
  }
  refreshDecodePreset();   // P13: the preset lamp is greyed outside FT8 - every mode slot comes through here with m_mode set
  waitCallCheck ();      // CE3TSK 2026-10-21: another mode ends Wait and Call
  stationSyncCheck ();   // CE3TSK 2026-10-23: and a station sync (stationsync.h)
  waitReplyRepaint ();   // CE3TSK 2026-10-21: Wait and Reply is for the modes with AutoSeq - Enable Tx yellow or not
}

void MainWindow::commonActions ()
{
  /* CE3TSK: every mode change funnels through here, and the AutoSeq button's colour depends on
     the mode - with AutoSeq off it is grey in a non FT mode but light red in an FT one. None
     of the seven mode slots refreshed it, so switching mode left the button coloured for the
     mode being left; the contest restore made that visible by changing mode and button state
     together, but it is reachable by switching mode by hand with AutoSeq off. */
  setAutoSeqButtonStyle (m_autoseq);
//  m_modulator->setPeriod(m_TRperiod); // TODO - not thread safe
//  m_detector->setPeriod(m_TRperiod);   // TODO - not thread safe
  m_nsps=6912;                   //For symspec only
  if (m_mode=="FT2") m_nsps=3456;   // CE3TSK: half the block, so the waterfall keeps its rate in a half-length period
  if (m_mode=="MSK144") m_nsps=msk144::window;   // CE3TSK 2026-11-17: the Detector's block is half of it, 3584 - a window ends at each
  mskModeState ();                               // the Fast Graph is MSK144's alone, and so are the frequency boxes at 1500 Hz
  modePages ();                                // CE3TSK 2026-12-28: before JTTY's, which remembers the page that is in front
  jttyModeState ();                              // CE3TSK 2026-12-07 (JTTY step 1a): the Detector's continuous feed is JTTY's alone
  m_FFTSize = m_nsps / 2;
  if (m_tci) Q_EMIT m_config.transceiver_blocksize(m_FFTSize);
  else Q_EMIT FFTSize (m_FFTSize);
  m_toneSpacing=0.0;
  m_wideGraph->setMode(m_mode);
  m_wideGraph->setModeTx(m_modeTx);
  m_wideGraph->show();
  mode_label->setText(m_mode);
  QString t;
  if (m_mode=="MSK144") t = "UTC     dB    T "+tr("Freq   Message");   // CE3TSK 2026-11-17: T, the moment in the period
  else if (m_mode.startsWith("FT") || m_mode=="Q65") t = "UTC     dB   DT "+tr("Freq   Message");   // CE3TSK 2026-12-01: Q65's lines carry seconds too
  else if (m_mode=="JTTY") t = "UTC    "+tr("Freq  dB  Message");   // CE3TSK 2026-12-07: a JTTY line is "hhmmss freq dB  text" (jttylines.h)
  else t = "UTC   dB   DT "+tr("Freq   Message");
  ui->decodedTextLabel->setTextFormat(Qt::PlainText); ui->decodedTextLabel->setText(t);
  setBandLabelColour ("#fdedc5");
  ui->label_6->setText(tr("Band"));
  ui->decodedTextLabel2->setText(t);
  m_wideGraph->setPeriod(m_TRperiod,m_nsps);
  if (m_tci) Q_EMIT m_config.transceiver_period(m_TRperiod); // TODO - not thread safe
  else {m_modulator->setPeriod(m_TRperiod); m_detector->setPeriod(m_TRperiod); }  // TODO - not thread safe
  ui->label_6->setText(tr("Band"));
  ui->label_7->setText(tr("Rx Frequency"));
  ui->TxMinuteButton->setEnabled(true);
  setMinButton();
  setClockStyle(true);
  progressBar->setMaximum(int(m_TRperiod));
  progressBar->setFormat("%v/"+QString::number(m_TRperiod));
  statusChanged();
  on_spotLineEdit_textChanged(ui->spotLineEdit->text());
  if(ft4_family (m_mode)) {   // CE3TSK: FT2 has FT4's message set and hint memory
    if(m_rrr) { m_savedRRR=m_rrr; ui->rrrCheckBox->click(); }
    ui->rrrCheckBox->setEnabled(false); ui->rrr1CheckBox->setEnabled(false);
    if(!m_hint) ui->hintButton->click();
    ui->hintButton->setEnabled(false);
  }
  else {
    /* CE3TSK: !m_contest.running - this runs on every mode change, so switching FT4 to FT8 during
       a contest would otherwise hand back a control the contest locked. */
    /* CE3TSK: m_savedRRR is cleared as it is consumed. JTDX only ever set it true - on
       entering FT4 with RRR on - and never reset it, so after one FT8/FT4/FT8 round trip
       it stayed true: unticking RRR and repeating the trip silently re-ticked it. Making
       it a one shot "owed a restore" flag is also what the contest restore assumes. */
    if(!m_contest.running) { ui->rrrCheckBox->setEnabled(true); ui->rrr1CheckBox->setEnabled(true);
                    if(m_savedRRR) { m_savedRRR=false; ui->rrrCheckBox->click(); } }
    if(m_mode!="FT8") ui->hintButton->setEnabled(true);
  }
  if(m_mode!="FT8") {
    ui->candListSpinBox->setEnabled(false); ui->DTCenterSpinBox->setEnabled(false);
    ui->DTCenterSpinBox->setVisible(false); ui->pbTxMode->setVisible(true);
    ui->hintButton->setVisible(true); ui->syncButton->setVisible(false);
  } else {
    ui->syncButton->setVisible(true);
  }
  /* CE3TSK 2026-10-12: a CQ word of three or four letters is sent in FT8, FT4 and FT2 and in no other mode
     (cqdirection.h). So when the mode goes from one of those three to another kind, or back, the word's two
     boxes change their colour, the CQ button its text, and the CQ generated loses or regains the word - on
     both tabs: a "CQ TEST" left standing would go out in JT65 as free text, the call cut short. That is all.
     No button is pressed, and with the kind of mode as it was nothing is done: this function also runs when
     the Settings are closed and when the rig comes back online. (It went through the boxes' slots, which
     press the CQ button: a DX call that was typed and the QSO's messages were gone, AutoSeq was back on,
     and a CQ on the air was restarted.) */
  bool const mode77 {messages_77bit (m_mode)};
  if(m_cqdir.size () > 2 && mode77 != m_cqWordMode77) {
    showCqWord ();
    genCQMsg ();
    if(ui->genMsg->text ().startsWith ("CQ ")) ui->genMsg->setText (ui->tx6->text ());
  }
  m_cqWordMode77 = mode77;
  abortTxBackground("mode change", m_freqNominal, m_mode);   // CE3TSK
  m_modeChanged=true;
}

void MainWindow::WSPR_config(bool b)
{
  ui->decodedTextBrowser2->setVisible(!b);
  ui->decodedTextLabel2->setVisible(!b);
  ui->controls_stack_widget->setCurrentIndex (b ? 1 : 0);
  ui->QSO_controls_widget->setVisible (!b);
  ui->DX_controls_widget->setEnabled (!b);
  ui->WSPR_controls_widget->setVisible (b);
  /* CE3TSK: HoundButton is owned by enableHoundAccess(), which every mode slot calls after
     this and which folds in the contest rule - but this is the one site that fights it, so
     the condition is repeated here rather than left to depend on call order. */
  ui->label_6->setVisible(!b and ui->cbMenus->isChecked()); ui->label_7->setVisible(!b); ui->HoundButton->setEnabled(!b && !m_contest.running);
  ui->logQSOButton->setEnabled(!b); ui->DecodeButton->setEnabled(!b); ui->filterButton->setEnabled(!b);
  ui->AGCcButton->setEnabled(!b); ui->swlButton->setEnabled(!b); ui->ClearDxButton->setEnabled(!b);
  /* CE3TSK: AutoTx carries !m_contest.running for the same reason as the single shot button above.
     AutoSeq and hint are not part of the contest set. */
  ui->hintButton->setEnabled(!b); ui->AutoTxButton->setEnabled(!b && !m_contest.running); ui->AutoSeqButton->setEnabled(!b);
  /* CE3TSK: !m_contest.running on the single shot button only - every mode slot calls this, so
     switching FT8 to FT4 during a contest would otherwise hand back a control the contest
     locked; AnsB4 the same since 2026-11-04. bypass is not part of the contest set and keeps the stock behaviour. */
  ui->bypassButton->setEnabled(!b); ui->singleQSOButton->setEnabled(!b && !m_contest.running); ui->AnsB4Button->setEnabled(!b && !m_contest.running);
  ui->syncButton->setEnabled(!b); ui->syncButton->setVisible(!b);
  if(b) {
    ui->decodedTextLabel->setTextFormat(Qt::PlainText); ui->decodedTextLabel->setText("UTC    dB   DT "+tr("    Freq     Drift  Call          Grid    dBm   Dist"));
    setBandLabelColour ("#fdedc5");
    ui->label_6->setText(tr("Band"));
    if (m_config.is_transceiver_online ()) {
      Q_EMIT m_config.transceiver_tx_frequency (0); // turn off split
    }
    m_bSimplex = true;
  } else {
    QString t;
    if (m_mode.startsWith("FT") || m_mode=="Q65") t = "UTC     dB   DT "+tr("Freq   Message");   // CE3TSK 2026-12-01
    else t = "UTC   dB   DT "+tr("Freq   Message");
    ui->decodedTextLabel->setTextFormat(Qt::PlainText); ui->decodedTextLabel->setText(t);
    setBandLabelColour ("#fdedc5");
    ui->label_6->setText(tr("Band"));
    m_bSimplex = false;
  }
  enable_DXCC_entity ();  // sets text window proportions and (re)inits the logbook
}

void MainWindow::on_TxFreqSpinBox_valueChanged(int n)
{
//  if(n<200 && (!m_rigOk || ui->readFreq->text()!="S")) n=200;
  m_wideGraph->setTxFreq(n);
  if(txLockInEffect ()) ui->RxFreqSpinBox->setValue(n);   // CE3TSK
  if (m_tci) Q_EMIT m_config.transceiver_trfrequency(n - m_XIT);
  else Q_EMIT transmitFrequency (n - m_XIT);
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): and JTTY's transmit object, whose tones are made when text is
     committed: what is made from now on goes out on the new frequency, as the Modulator's tone follows it in the
     other modes. What is queued already stays where it was made - a frame or two of text typed as it goes, but all
     of a box that was sent at once. With a rig in split the Tx dial does not move for it (2026-12-12): the split
     stays as the transmission's start chose it (setXIT (), jttymode.h's split_stays), so that part stays where
     it was sent and what is made from now on goes where it is asked (WSJT-X moves the dial, and what is queued
     goes out beside both frequencies; JTTY_PLAN.md 8f, open point 2) */
  if (m_jttyTx) { m_jttyTx->setTxFrequency (n - m_XIT); m_jttyTx->setShownFrequency (n); }
  statusUpdate ();
}

void MainWindow::on_RxFreqSpinBox_valueChanged(int n)
{
  /* CE3TSK 2026-09-21: S-Hound - the box follows the Fox; whatever else set it (a double click on a decode, the
     DX call's line, clearDX, a band change) is put back. The put-back comes in here again, with the flag set. */
  if (m_superFoxApplied && !m_rxFoxForcing && n != m_rxFoxShown) {
    m_rxFoxForcing = true; ui->RxFreqSpinBox->setValue (m_rxFoxShown); m_rxFoxForcing = false;
    return;
  }
  m_wideGraph->setRxFreq(n);
  /* CE3TSK: while SuperFox mode is in effect the Tx=Rx lock never moves the TX frequency. A Hound
     keeps its own calling frequency for the whole QSO (SuperFox User Guide), and RX sits on the
     Fox's sync tone at 750 Hz, the one place every locked Hound would otherwise pile on to. Three
     paths lead there: this one (RX changes), a double click on a decode (processMessage) and the
     lock button itself, which styleChanged () also "presses" (on_pbTxLock_clicked). Ctrl + double
     click and the T<-R button remain: those are the operator moving TX on purpose. */
  if (txLockInEffect () && ui->TxFreqSpinBox->isEnabled ()) ui->TxFreqSpinBox->setValue (n);
  statusUpdate ();
}

void MainWindow::on_candListSpinBox_valueChanged(int n) { m_ncandthin=n; }

void MainWindow::on_actionQuickDecode_triggered() { m_ndepth=1; ui->actionQuickDecode->setChecked(true); }
void MainWindow::on_actionMediumDecode_triggered() { m_ndepth=2; ui->actionMediumDecode->setChecked(true); }
void MainWindow::on_actionDeepestDecode_triggered() { m_ndepth=3; ui->actionDeepestDecode->setChecked(true); }

void MainWindow::on_actionDecFT8cycles3_triggered() { m_nFT8Cycles=3; ui->actionDecFT8cycles3->setChecked(true); }
void MainWindow::on_actionDecFT8cycles4_triggered() { m_nFT8Cycles=4; ui->actionDecFT8cycles4->setChecked(true); }
void MainWindow::on_actionDecFT8cycles5_triggered() { m_nFT8Cycles=5; ui->actionDecFT8cycles5->setChecked(true); }
void MainWindow::on_actionDecFT8cycles6_triggered() { m_nFT8Cycles=6; ui->actionDecFT8cycles6->setChecked(true); }
void MainWindow::on_actionDecFT8cycles7_triggered() { m_nFT8Cycles=7; ui->actionDecFT8cycles7->setChecked(true); }
void MainWindow::on_actionDecFT8cycles8_triggered() { m_nFT8Cycles=8; ui->actionDecFT8cycles8->setChecked(true); }
void MainWindow::on_actionDecFT8cycles9_triggered() { m_nFT8Cycles=9; ui->actionDecFT8cycles9->setChecked(true); }

void MainWindow::on_actionDecFT8SWLcycles3_triggered() { m_nFT8SWLCycles=3; ui->actionDecFT8SWLcycles3->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles4_triggered() { m_nFT8SWLCycles=4; ui->actionDecFT8SWLcycles4->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles5_triggered() { m_nFT8SWLCycles=5; ui->actionDecFT8SWLcycles5->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles6_triggered() { m_nFT8SWLCycles=6; ui->actionDecFT8SWLcycles6->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles7_triggered() { m_nFT8SWLCycles=7; ui->actionDecFT8SWLcycles7->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles8_triggered() { m_nFT8SWLCycles=8; ui->actionDecFT8SWLcycles8->setChecked(true); }
void MainWindow::on_actionDecFT8SWLcycles9_triggered() { m_nFT8SWLCycles=9; ui->actionDecFT8SWLcycles9->setChecked(true); }

void MainWindow::on_actionRXfLow_triggered() { m_nFT8RXfSens=1; ui->actionRXfLow->setChecked(true); }
void MainWindow::on_actionRXfMedium_triggered() { m_nFT8RXfSens=2; ui->actionRXfMedium->setChecked(true); }
void MainWindow::on_actionRXfHigh_triggered() { m_nFT8RXfSens=3; ui->actionRXfHigh->setChecked(true); }

void MainWindow::on_actionFT4fast_triggered() { m_nFT4depth=1; ui->actionFT4fast->setChecked(true); }
void MainWindow::on_actionFT4medium_triggered() { m_nFT4depth=2; ui->actionFT4medium->setChecked(true); }
void MainWindow::on_actionFT4deep_triggered() { m_nFT4depth=3; ui->actionFT4deep->setChecked(true); }

void MainWindow::on_actionSwitch_Filter_OFF_at_sending_73_triggered(bool checked)
{
  if(checked) {
    if(ui->actionSwitch_Filter_OFF_at_getting_73->isChecked()) ui->actionSwitch_Filter_OFF_at_getting_73->setChecked(false);
    m_FilterState=1;
    ui->actionSwitch_Filter_OFF_at_sending_73->setChecked(true);
  } else {
    ui->actionSwitch_Filter_OFF_at_sending_73->setChecked(false);
    if(!ui->actionSwitch_Filter_OFF_at_getting_73->isChecked()) {
      m_FilterState=0;
      on_actionAutoFilter_toggled(false); ui->actionAutoFilter->setChecked(false);
    } else {
      m_FilterState=2;
    }
  }
}

void MainWindow::on_actionSwitch_Filter_OFF_at_getting_73_triggered(bool checked)
{
  if(checked) {
    if(ui->actionSwitch_Filter_OFF_at_sending_73->isChecked()) ui->actionSwitch_Filter_OFF_at_sending_73->setChecked(false);
    m_FilterState=2;
    ui->actionSwitch_Filter_OFF_at_getting_73->setChecked(true);
  } else {
    ui->actionSwitch_Filter_OFF_at_getting_73->setChecked(false);
    if(!ui->actionSwitch_Filter_OFF_at_sending_73->isChecked()) {
      m_FilterState=0;
      on_actionAutoFilter_toggled(false); ui->actionAutoFilter->setChecked(false);
    } else {
      m_FilterState=1;
    }
  }
}

void MainWindow::on_actionErase_ALL_TXT_triggered()          //Erase ALL.TXT
{
  int ret = JTDXMessageBox::warning_message(this, "", tr("Confirm Erase"),
                                 tr("Are you sure you want to erase file ALL.TXT ?"),
                                 "", JTDXMessageBox::Yes | JTDXMessageBox::No, JTDXMessageBox::Yes);
  if(ret==JTDXMessageBox::Yes) {
    QFile f {m_dataDir.absoluteFilePath (m_jtdxtime->currentDateTimeUtc2().toString("yyyyMM_")+"ALL.TXT")};
    f.remove();
    m_RxLog=1;
  }
}

void MainWindow::on_actionErase_wsjtx_log_adi_triggered()
{
  int ret = JTDXMessageBox::warning_message(this, "", tr("Confirm Erase"),
                                 tr("Are you sure you want to erase your QSO LOG?"),
                                 "", JTDXMessageBox::Yes | JTDXMessageBox::No, JTDXMessageBox::Yes);
  if(ret==JTDXMessageBox::Yes) {
    /* CE3TSK 2026-12-13 (TODO.md 3.-388): a backup first, with the backups switched on - this is the one place where
       the program removes the log. Kept (a new backup, or the newest one holds it already) or nothing to keep: it is
       erased. Not kept: asked once more, with the reason, and No is what Enter gives. */
    if (ui->actionBack_up_logs->isChecked ())
      {
        log_backup::Options sure;
        sure.prove = true;   // the backup that says it holds the log is read whole: the log goes on the strength of it
        auto const kept = log_backup::back_up (m_dataDir, log_backup::main_log, QDateTime::currentDateTimeUtc (), sure);
        if (!log_backup::kept (kept.outcome) || m_config.write_decoded_debug ()) logBackupNote (QStringList {log_backup::debug_line (kept)});
        if (!log_backup::kept (kept.outcome)
            && JTDXMessageBox::Yes != JTDXMessageBox::warning_message (this, "", tr ("Confirm Erase"),
                                        tr ("No backup of the log could be made: %1. Erase it all the same?").arg (logBackupWhy (kept)),
                                        "", JTDXMessageBox::Yes | JTDXMessageBox::No, JTDXMessageBox::No))
          return;
      }
    QFile f {m_dataDir.absoluteFilePath ("wsjtx_log.adi")};
    f.remove();
  }
}

void MainWindow::on_actionOpen_wsjtx_log_adi_triggered()
{
  QDesktopServices::openUrl (QUrl::fromLocalFile (m_dataDir.absoluteFilePath ("wsjtx_log.adi")));
}

void MainWindow::on_actionOpen_log_directory_triggered ()
{
  QDesktopServices::openUrl (QUrl::fromLocalFile (m_dataDir.absolutePath ()));
}

/* CE3TSK 2026-11-05 (TODO.md 3.-235): also with contest mode off, the logs are due after the contest. It only reads the logs. Not modal: the sequencer runs on behind it, and
   Halt Tx, Stop and Enable Tx have to stay within reach. */
void MainWindow::on_actionExport_Cabrillo_log_triggered ()
{
  if (!m_exportCabrillo)
    {
      m_exportCabrillo = new ExportCabrillo {m_settings, &m_config, m_logBook.countryData (), m_contestLogFile, this};   // (3.-253) the session's log first
      m_exportCabrillo->setAttribute (Qt::WA_DeleteOnClose);
    }
  m_exportCabrillo->show ();
  m_exportCabrillo->raise ();
  m_exportCabrillo->activateWindow ();
}

bool MainWindow::gridOK(QString g)
{
  bool b=false;
  if(g.length()>=4) {
    b=g.left(1).compare("A")>=0 and
        g.left(1).compare("R")<=0 and
        g.mid(1,1).compare("A")>=0 and
        g.mid(1,1).compare("R")<=0 and
        g.mid(2,1).compare("0")>=0 and
        g.mid(2,1).compare("9")<=0 and
        g.mid(3,1).compare("0")>=0 and
        g.mid(3,1).compare("9")<=0;
		
    if(g.length()==4 and g=="RR73") b=false;
  }
  return b;
}

bool MainWindow::gridRR73(QString g)
{
  bool RR73 = false;
  if (g.length()==4 and g=="RR73") RR73 = true;
  return RR73;
}

bool MainWindow::reportRCVD(QStringList msg)
{
  bool rprt_rcvd = false;
  if (msg.length() == 4) { // three words(max index 3) in the message where "CQ DX" is counted as single word
	if (msg.at (1).contains (m_baseCall) && msg.at (2).contains (Radio::base_callsign (m_hisCall))
		&& (msg.at (3).contains ("-") || msg.at (3).contains ("+"))) rprt_rcvd = true;
  }
  return rprt_rcvd;
}

bool MainWindow::rReportRCVD(QStringList msg)
{
  bool rogerrprt_rcvd = false;
  if (msg.length() == 4) { // three words(max index 3) in the message where "CQ DX" is counted as single word
	if (msg.at (1).contains (m_baseCall) && msg.at (2).contains (Radio::base_callsign (m_hisCall))
		&& (msg.at (3).contains ("R-") || msg.at (3).contains ("R+"))) rogerrprt_rcvd = true;
	}
  return rogerrprt_rcvd;
}

void MainWindow::on_bandComboBox_currentIndexChanged (int index)
{
  auto const& frequencies = m_config.frequencies ();
  auto const& source_index = frequencies->mapToSource (frequencies->index (index, FrequencyList_v2::frequency_column));
  Frequency frequency {m_freqNominal};
  if (source_index.isValid ())
    {
      frequency = frequencies->frequency_list ()[source_index.row ()].frequency_;
      m_callingFrequency = frequency;
    }

  // Lookup band
  auto const& band  = m_config.bands ()->find (frequency);
  if (!band.isEmpty ())
    {
      ui->bandComboBox->lineEdit ()->setStyleSheet ({});
      ui->bandComboBox->setCurrentText (band);
    }
  else
    {
      ui->bandComboBox->lineEdit ()->setStyleSheet (QString("QLineEdit {color: %1; background-color : %2}").arg(Radio::convert_dark("#ffff00",m_useDarkStyle),Radio::convert_dark("#ff0000",m_useDarkStyle)));
      ui->bandComboBox->setCurrentText (m_config.bands ()->oob ());
    }
  displayDialFrequency ();
}

void MainWindow::on_bandComboBox_activated (int index)
{
  auto const& frequencies = m_config.frequencies ();
  auto const& source_index = frequencies->mapToSource (frequencies->index (index, FrequencyList_v2::frequency_column));
  Frequency frequency {m_freqNominal};
  if (source_index.isValid ()) frequency = frequencies->frequency_list ()[source_index.row ()].frequency_;
  m_bandEdited = true;
  band_changed (frequency); if(m_config.write_decoded_debug()) writeToALLTXT("Band changed from bandComboBox, frequency: " + QString::number(frequency));
  m_wideGraph->setRxBand (m_config.bands ()->find (frequency));
}

void MainWindow::band_changed (Frequency f)
{
  m_ownBandClock.start ();   // CE3TSK 2026-10-15 (3.-107): the program's own band change - its echoes (rigreport.h (a)); start (),
                             // not restart (): restart () on a timer never started is undefined in Qt (3.-113, the review 3.-111 G9)
  m_dialWheelTimer.stop (); m_dialWheelClock.invalidate ();   // CE3TSK: any QSY ends a wheel burst, applyDialWheel () restarts the hold
  abortTxBackground("band change", f, m_mode);   // CE3TSK
  /* CE3TSK 2026-10-20: every band and mode change of the program ends here - the band selector, the band buttons, the
     dial, the Mode menu (switch_mode ()), the scheduler. One not made by a hop is the operator taking over. (After the
     echo clock, which band_change_wiring.sh keeps first.) */
  if (hopping () && !m_ownChange) stopHopping (tr ("the band or mode was changed"));
  waitCallCheck (m_config.bands ()->find (f));   // CE3TSK 2026-10-21: another band ends Wait and Call
  stationSyncCheck (m_config.bands ()->find (f));   // CE3TSK 2026-10-23: and a station sync (stationsync.h)
  if (m_bandEdited) {
    if (!m_mode.startsWith ("WSPR")) { // band hopping preserves auto Tx
      if (f + m_wideGraph->nStartFreq () > m_freqNominal + ui->TxFreqSpinBox->value ()
          || f + m_wideGraph->nStartFreq () + m_wideGraph->fSpan () <=
          m_freqNominal + ui->TxFreqSpinBox->value ()) {
        qDebug () << "start f:" << m_wideGraph->nStartFreq () << "span:" << m_wideGraph->fSpan () << "DF:" << ui->TxFreqSpinBox->value ();
        // disable auto Tx if "blind" QSY outside of waterfall
//        ui->stopTxButton->click (); // halt any transmission
        if(m_transmitting || g_iptt==1) haltTx("band changed ");
        enableTx_mode (false);       // switch off Enable Tx button
      }
    }
    auto const& newband = m_config.bands ()->find (f);
    auto const& oldband = m_config.bands ()->find (m_lastMonitoredFrequency);
    bool cleared=false;
    if (oldband != newband || m_oldmode != m_mode) {
      clearDX (" cleared, triggered by erase both windows option upon band change, new band/mode"); // Request from Boris UX8IW
      if (m_autoEraseBC) { // option: erase both windows if band is changed
          ui->decodedTextBrowser->clear();
          ui->decodedTextBrowser2->clear();
          cleared=true;
      }
    }
//    m_lastBand.clear ();
    m_bandEdited = false;
    psk_Reporter->sendReport();      // Upload any queued spots before changing band
    m_okToPost = false;
    if(!m_transmitting && !m_start2 && m_monitoroff) { monitor (true); m_monitoroff=false; }

    m_nsecBandChanged=0;
    if(!m_transmitting && (oldband != newband || m_oldmode != m_mode) && m_rigOk && !m_config.rig_name().startsWith("None")) {
      m_bandChanged=true;
      qint64 ms = m_jtdxtime->currentMSecsSinceEpoch2() % 86400000; int nsec=ms/1000;
      // TR period is the only reliable way in this point of code at the mode change
      double TRperiod=tr_period_of(m_mode);   // CE3TSK: modetiming.h - this chain used to forget FT2
      if(m_mode=="MSK144") TRperiod=m_mskTR;   // CE3TSK 2026-11-17: the operator's, not the mode's
      if(m_mode=="Q65") TRperiod=m_q65TR;      // CE3TSK 2026-12-01: and Q65's
      int nseqmod = fmod(double(nsec),TRperiod);
      m_nsecBandChanged=nseqmod;
    }

    m_freqNominal = f;
    m_freqTxNominal = m_freqNominal;
    highlightBandButton ();   // CE3TSK
    /* CE3TSK 2026-10-15 (TODO 3.-107, item 9 (c) of the review 3.-104): with "Allow Tx frequency changes while
       transmitting" off, no QSY while the PTT is up. A band click during a transmission halts it - m_transmitting ends at
       once, the PTT drops some 0.3 s later (stopTx ()/stopTx2 ()) - and the rig was retuned in between, keyed: seen on the
       dummy rig and on the operator's IC-7300 through flrig. The QSY - the receive dial (setRig ()) and in split the
       transmit dial (setXIT ()) - is kept now and sent once the PTT is lowered (stopTx2 () runs band_changed () again).
       rigreport.h has the story. 2026-10-16 (TODO 3.-113, the review 3.-111 G1, G2): also in the 200 ms before stopTx2 ()
       lowers the PTT (ptt0Timer), and with Tx frequency changes allowed once the transmission is halted. */
    if (rig_report::holdQsy (m_transmitting, g_iptt == 1, ptt0Timer.isActive (), m_config.tx_QSY_allowed ()))
      m_pendingQsy.refused (m_freqNominal, m_rigState.frequency ());
    else
      {
        setRig ();
        m_pendingQsy.drop ();
        setXIT (ui->TxFreqSpinBox->value ());
      }
    qint64 fDelta = m_lastDisplayFreq - m_freqNominal;
    /* CE3TSK: was `... && m_outAttenuation != 1) {setValue (m_outAttenuation); m_outAttenuation = 1;}`,
       which used m_outAttenuation itself as the "already done" sentinel and so could not tell
       "not restored yet" from "restored, and the value is 1".  writeSettings needs that
       distinction to avoid saving the slider's .ui default over a good stored value. */
    if (!m_outAttenuationRestored)
      {
        if (ui->outAttenuation->value () == 1) ui->outAttenuation->setValue (m_outAttenuation);
        m_outAttenuationRestored = true;
      }
    if (qAbs(fDelta)>1000000) {
        m_qsoHistory.init(); if(m_config.write_decoded_debug()) writeToALLTXT("QSO history initialized by band_changed");
        /* CE3TSK: SuperFox - another band is another Fox: none decoded yet, and its lowest tone is
           looked for at its nominal frequency again */
        superFoxSearchReset ();
        clearDX (" cleared, triggered by erase both windows option upon band change, delta frequency"); // Request from Boris UX8IW
        // CE3TSK: AFTER clearDX, which puts RX on TX in Hound mode: the marker back on the Fox
        if (superFoxActive ()) superFoxRxFollow (m_superFoxBase);
        if (m_autoEraseBC && !cleared) { // option: erase both windows if band is changed
            ui->decodedTextBrowser->clear();
            ui->decodedTextBrowser2->clear();
        }
    // Set the attenuation value if options are checked
        QString curBand;
        if (m_config.pwrBandTxMemory() && !m_tune) {
            if (m_mode == "JT9+JT65" && m_modeTx == "JT65") { curBand = m_config.bands ()->find (m_freqNominal)+m_modeTx; }
            else { curBand = m_config.bands ()->find (m_freqNominal)+m_mode; }
            if (m_pwrBandTxMemory.contains(curBand)) { m_PwrBandSetOK = false; ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt()); m_PwrBandSetOK = true;/* printf("set power from bandchange % lld %lld %s %d\n",m_lastDisplayFreq,m_freqNominal,curBand.toStdString().c_str(),m_pwrBandTxMemory[curBand].toInt());*/}
            else if (m_outAttenuationRestored) { m_pwrBandTxMemory[curBand] = ui->outAttenuation->value(); }   /* CE3TSK: only record a band once the slider holds a real value, never the .ui default */
        }
        ui->bandComboBox->setCurrentText (m_config.bands ()->find (m_freqNominal));
        m_wideGraph->setRxBand (m_config.bands ()->find (m_freqNominal));
    }
    m_lastDisplayFreq=m_freqNominal;
    m_oldmode=m_mode;
    bool commonFT8b=false;
//    Switch off Hound mode if coming to the regular FT8 band
    if(m_mode!="FT8") {
      if(m_houndMode) ui->actionEnable_hound_mode->setChecked(false);
    } else {
      for(long unsigned int i=0; i < sizeof (m_ft8Freq) / sizeof (m_ft8Freq[0]); i++) {
        int kHzdiff=m_freqNominal/1000 - m_ft8Freq[i];
        if(kHzdiff > -2 && kHzdiff < 3) { if(m_houndMode) ui->actionEnable_hound_mode->setChecked(false); commonFT8b=true; break; }
      }
      m_commonFT8b=commonFT8b;
      if (m_houndMode) {
      houndTxControl (true, true);   // CE3TSK: warns and switches Hound off, or derives the TX frequency control
        applySuperFoxMode ();   // CE3TSK: a SuperFox keeps the frequency control off
      }
    }
    m_lastloggedtime=m_lastloggedtime.addSecs(-7*int(m_TRperiod));
    m_lastloggedcall.clear(); setLastLogdLabel();
  }
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): the new band's T/R period. 2026-11-18 (the review 3.-270 P9): in every
     mode - the Decode menu's mark is the band's, and a pick there is stored for the band the dial is on. */
  mskBandPeriod (m_config.bands ()->find (m_freqNominal));
  q65BandMode (m_config.bands ()->find (m_freqNominal));   // CE3TSK 2026-12-04: Q65's period and sub-mode by band, the same way
}

void MainWindow::enable_DXCC_entity ()
{
  /* CE3TSK: the logbook, and with it cty.dat, is only (re)loaded here when a setting differs from
     its cached copy. The cached copies start as the settings' defaults, so on a fresh install
     with no callsign nothing differed, cty.dat was never read, and every call showed "where?"
     until a callsign was entered or a cty.dat/LoTW download forced a load. Load it the first
     time regardless. */
  bool const firstLoad {!m_logBookLoaded};
  if (m_mode.left(4)!="WSPR" && (firstLoad || m_callNotif != m_config.callNotif() || m_callsign != m_config.my_callsign() || m_gridNotif != m_config.gridNotif() || m_grid != m_config.my_grid() || m_timeFrom != m_config.timeFrom() || m_countryNameTranslated != m_config.countryNameTranslated() || m_strictdirCQ != m_config.strictdirCQ())) {
    if (firstLoad || m_callNotif != m_config.callNotif() || m_callsign != m_config.my_callsign() || m_gridNotif != m_config.gridNotif() || m_grid != m_config.my_grid() || m_timeFrom != m_config.timeFrom() || m_countryNameTranslated != m_config.countryNameTranslated()) {
      m_qsoHistory.init(); if(m_config.write_decoded_debug()) writeToALLTXT("QSO history initialized by enable_DXCC_entity");
      m_logBook.init(m_config.callNotif() ? m_config.my_callsign() : "",m_config.gridNotif() ? m_config.my_grid() : "",m_config.timeFrom(),"wsjtx_log.adi",nullptr,m_config.countryNameTranslated());
      m_logBookLoaded = true;
      initConfirmedBook ();   /* CE3TSK 2026-11-21: on the country data just read, with the call and date just set */
      refreshContestLog(true);   /* CE3TSK: country data has just been read */
      m_callsign = m_config.my_callsign();
      m_grid = m_config.my_grid();
      m_callNotif = m_config.callNotif();
      m_gridNotif = m_config.gridNotif();
      m_timeFrom = m_config.timeFrom();
      m_countryNameTranslated = m_config.countryNameTranslated();
    }
    QString countryName;
    m_logBook.getDXCC(m_config.my_callsign(),countryName);
    QStringList items=countryName.split(",");
    m_m_continent = items[0];
    ui->decodedTextBrowser->setMyContinent (m_m_continent);
    ui->decodedTextBrowser2->setMyContinent (m_m_continent);
    m_m_prefix = items[1];
    m_qsoHistory.owndata(items[0],items[1],m_config.my_grid(),m_config.strictdirCQ ());
    m_strictdirCQ = m_config.strictdirCQ();
  }
  updateGeometry ();
 }

void MainWindow::on_pbCallCQ_clicked()
{
//  clearDXfields(" field cleared, SLOT on_pbCallCQ_clicked()"); // this line is duplicated in SLOT on_txb6_clicked()
//need to sync CQ direction, instead of  ui->txrb6->setChecked(true); :
  ui->txb6->click (); // check if there is any dependency
  genStdMsgs(m_rpt);
  ui->genMsg->setText(ui->tx6->text());
  m_ntx=7;
  m_QSOProgress = CALLING;
  m_nlasttx=6;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}

void MainWindow::on_pbAnswerCaller_clicked()
{
  genStdMsgs(m_rpt);
  /* CE3TSK 2026-10-14 (review 3.-82 item 16): the answer is chosen in contestreply.h (unit test test_reply) - in WW Digi
     Tx3 at the roger-report stage, as a double click on his call sends; else Tx3 without its R, or Tx2 when Tx3 holds no
     signed report (stock cut at -1 and sent "1AB" in WW Digi) */
  CallerAnswer const answer {answer_caller (m_contest.gridExchange, ui->tx2->text (), ui->tx3->text ())};
  ui->genMsg->setText(answer.text);
  m_ntx=7;
  m_QSOProgress = 3 == answer.tx ? ROGER_REPORT : REPORT;
  m_nlasttx=answer.tx;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}

void MainWindow::on_pbSendRRR_clicked()
{
  genStdMsgs(m_rpt);
  ui->genMsg->setText(ui->tx4->text());
  m_ntx=7;
  m_QSOProgress = ROGERS;
  m_nlasttx=4;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}


void MainWindow::resizeEvent(QResizeEvent *event) { 
  if(event->size().height() != event->oldSize().height()) dynamicButtonsInit(); 
  /* CE3TSK: nothing to do here for the splitter - its share rides on stretch factors, which Qt
     honours during the layout this resize triggers. Correcting the sizes from here was tried and
     measured to do nothing: the layout runs afterwards and overwrites whatever is set. */
}

/* CE3TSK: the share is read once the window is up and laid out, and after that only the operator's
   own drag changes it. It must NOT be read during a resize: by then Qt has already redistributed the
   new width, so reading it there captures the drift and preserves THAT - measured 41.3 % becoming
   48.5 % on the first widening and sticking. */
void MainWindow::showEvent (QShowEvent *event)
{
  QMainWindow::showEvent (event);
  if (!m_splitLearned) {
    m_splitLearned = true;
    QTimer::singleShot (0, this, [this] { rememberSplitRatio (); });
  }
}

/* CE3TSK: the splitter keeps the share the operator gave it.
 *
 * QSplitter has no stretch factors here, so Qt hands new width to the panes by its own rule and the
 * bar slides: measured, the left pane held 41.3 % of a 1000 px window and 47.8 % of a 1600 px one,
 * the same either way whether the edge was dragged or the window resized in one step. Widening the
 * window therefore meant dragging the bar back every time.
 *
 * So the ratio is remembered whenever the operator moves the handle - that is the only thing that
 * should change it - and re-applied whenever the window's WIDTH changes. setSizes respects each
 * pane's minimum, so a window too narrow for the right-hand controls still gives them their hint
 * rather than the ratio; the ratio is restored as soon as there is room again. */
void MainWindow::rememberSplitRatio ()
{
  auto const s = ui->splitter->sizes ();
  if (s.size () != 2 || s[0] <= 0 || s[1] <= 0) return;
  m_splitRatio = double (s[0]) / (s[0] + s[1]);
  keepSplitRatio ();
}

/* The share is expressed to Qt as STRETCH FACTORS rather than corrected afterwards. Qt divides new
   width between the panes in proportion to these, so the panes grow and shrink together and no
   correction has to race the layout - which is what three earlier attempts did, each one measurably
   losing to it. Widths beyond a pane's own minimum or maximum are still Qt's to clamp: the
   right-hand controls keep their minimum on a narrow window, and the ratio returns as soon as there
   is room for it. */
void MainWindow::keepSplitRatio ()
{
  if (m_splitRatio <= 0.0 || m_splitRatio >= 1.0) return;
  m_splitApplying = true;
  ui->splitter->setStretchFactor (0, qRound (1000.0 * m_splitRatio));
  ui->splitter->setStretchFactor (1, qRound (1000.0 * (1.0 - m_splitRatio)));
  m_splitApplying = false;
}

void MainWindow::mousePressEvent(QMouseEvent *event)             //mousePressEvent
{
  if(ui->ClearDxButton->hasFocus() && (event->button() & Qt::RightButton)) {
    if (!m_hisCall.isEmpty()) {
      if (event->modifiers() & Qt::ControlModifier)
          m_qsoHistory.blacklist(m_hisCall);    
      else
          { m_qsoHistory.remove(m_hisCall); m_qsoHistory.forget(m_hisCall); }   // CE3TSK 2026-11-03: in a contest remove () alone keeps his grid
      clearDX (" cleared and erased from QSO history by right mouse button click, user action");
    }   
  }
  
  if(ui->EraseButton->hasFocus() && (event->button() & Qt::RightButton)) {
    qint64 ms=m_jtdxtime->currentMSecsSinceEpoch2();
    ui->decodedTextBrowser2->clear();
    if(m_mode.left(4)=="WSPR") { ui->decodedTextBrowser->clear(); }
    else {
      m_QSOText.clear();
      if((ms-m_msErase)<500) {
      ui->decodedTextBrowser->clear();
      m_messageClient->clear_decodes ();
//     QFile f(m_config.temp_dir ().absoluteFilePath ("decoded.txt"));
//     if(f.exists()) f.remove();
      }
    }
    m_msErase=ms;
  }

  if(ui->pbSpotDXCall->hasFocus() && (event->button() & Qt::RightButton)) {
    QString basecall = Radio::base_callsign (m_hisCall);
    if(basecall.length () > 2) {
        m_config.add_callsign_hideFilter (basecall);
        m_dxCallHidden=true; setSpotButtonStyle ();   // CE3TSK: remembered so a style switch keeps it
    }
  }
}

void MainWindow::on_pbAnswerCQ_clicked()
{
  genStdMsgs(m_rpt);
  ui->genMsg->setText(ui->tx1->text());
  if(!messages_77bit (m_mode)) { QString t=ui->tx2->text(); int i0=t.indexOf("/"); int i1=t.indexOf(" "); if(i0>0 and i0<i1) ui->genMsg->setText(t); }
  m_ntx=7;
  m_QSOProgress = REPLYING;
  m_nlasttx=1;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}

void MainWindow::on_pbSendReport_clicked()
{
  genStdMsgs(m_rpt);
  ui->genMsg->setText(ui->tx3->text());
  m_ntx=7;
  m_QSOProgress = ROGER_REPORT;
  m_nlasttx=3;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}

void MainWindow::on_pbSend73_clicked()
{
  genStdMsgs(m_rpt);
  ui->genMsg->setText(ui->tx5->currentText());
  m_ntx=7;
  m_QSOProgress = SIGNOFF;
  m_nlasttx=5;
  ui->rbGenMsg->setChecked(true);
  if(m_transmitting) m_restart=true;
}

void MainWindow::on_rbGenMsg_clicked(bool checked)
{
  m_freeText=!checked;
  if(!m_freeText) {
    if(m_ntx != 7 && m_transmitting) m_restart=true;
    m_ntx=7;
  }
}

void MainWindow::on_rbFreeText_clicked(bool checked)
{
  m_freeText=checked;
  if(m_freeText) {
    m_ntx=8;
    m_QSOProgress = SIGNOFF; // is one more value required for free text?
    m_nlasttx=8;
    if (m_transmitting) m_restart=true;
  }
}

void MainWindow::on_freeTextMsg_currentTextChanged (QString const& text)
{
  bool isAllowedAuto73=isAutoSeq73(text);
  if(!m_FTsetAutoSeqOff && !isAutoSeq73(text)) m_FTsetAutoSeqOff=true;
  if(isAllowedAuto73) m_FTsetAutoSeqOff=false;
  if(!text.contains(QRegularExpression {R"([@#&^])"}) && !text.isEmpty()) {
    /* CE3TSK 2026-10-18 (TODO.md 3.-135): in FT8, FT4 and FT2 green only when the 77-bit packer sends it as typed
       (txcheck.h) - DecodedText's "standard" said green for "CE3TSK KH6/K1ABC RR73", which goes out without the KH6/,
       and for "W6/UT5UF AF0G TNX", which cannot be sent; yellow for those, what goes out in the tooltip */
    bool const ft {messages_77bit (m_mode)};
    tx_check::Result const check {ft ? txCheck77 (text) : tx_check::Result {tx_check::Kind::AsWritten, {}}};
    bool stdfreemsg;
    showTxCheck (ui->freeTextMsg->lineEdit (), check);   // no note from an FT mode left behind in the others
    if(ft) {
      stdfreemsg = tx_check::Kind::AsWritten == check.kind;
    } else {
      QString t="161545  -4  0.1 1939 & " + text;
      DecodedText decodedtext {t,this};
//      DecodedText decodedtext {"161545  -4  0.1 1939 & CQ RT9K/4    ",this};
      stdfreemsg = decodedtext.isStandardMessage();
    }
    if(stdfreemsg) {
      ui->freeTextMsg->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#7bff7b",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
    } else {
      if(ft && (tx_check::Kind::Changed == check.kind || tx_check::Kind::Unencodable == check.kind)) {
        ui->freeTextMsg->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
      }
      else if(text.length() < 14) { ui->freeTextMsg->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#7bff7b",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle))); }
      else if(text.length() >= 14) { ui->freeTextMsg->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffff00",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle))); }
      msgtype(text, ui->freeTextMsg->lineEdit ());
    }
  }
}

void MainWindow::on_freeTextMsg_currentIndexChanged(int index)
{
//this functionality can affect AutoSeq operation
//it is dedicated to change free message during Tx if new message is selected from the list
  if(m_transmitting && ui->rbFreeText->isChecked() && index != m_oldFreeMsgIndex) m_restart=true;	
  m_oldFreeMsgIndex=index;
}

/* CE3TSK 2026-10-14 (review 3.-81): the messages again after the own grid changed in the Settings - and nothing else.
   genStdMsgs alone also resets the Tx selection and the QSO's progress, puts the generated Tx5 back, turns AutoSeq on
   again and, with no DX call, clears the second tab's message: a CQ running from that tab halted at the next period
   ("Transmission of the empty message is not allowed") and a QSO under way fell back to Tx1. Kept here: m_ntx and its
   button, the QSO's progress, Tx5, AutoSeq - and the second tab's message becomes the new form of the message it held
   (Tx1 to Tx6), or stays as it was when it held none of them. */
void MainWindow::regenerateForGrid ()
{
  QStringList const before {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (), ui->tx5->currentText (), ui->tx6->text ()};
  QString const gen0 {ui->genMsg->text ()};
  int const held = gen0.isEmpty () ? -1 : before.indexOf (gen0);
  QList<QRadioButton*> const txrb {ui->txrb1, ui->txrb2, ui->txrb3, ui->txrb4, ui->txrb5, ui->txrb6};
  int checked0 {-1};                                        // (review 3.-82) the Tx button as it was - also while tab 2 sends
  for (int i = 0; i < txrb.size (); ++i) if (txrb.at (i)->isChecked ()) checked0 = i;
  int const ntx0 {m_ntx};
  int const nlasttx0 {m_nlasttx};                           // (review 3.-82) the QSO stage the decoder is told
  auto const progress0 = m_QSOProgress;
  bool const wasAutoSeq0 {m_wasAutoSeq};
  bool const txGenerated0 {m_txGenerated};
  QString const colour0 {m_dxCallEntryColour};              // (review 3.-82) a DX call shown as logged stays so
  m_wasAutoSeq = false;                                     // genStdMsgs would turn AutoSeq on again
  genStdMsgs (m_rpt);
  m_wasAutoSeq = wasAutoSeq0;
  m_txGenerated = txGenerated0;
  if (!colour0.isEmpty ()) setDxCallEntryColour (colour0);
  m_QSOProgress = progress0;
  m_ntx = ntx0;
  m_nlasttx = nlasttx0;
  if (checked0 >= 0) txrb.at (checked0)->setChecked (true);
  if (noGridToExchange ()) { statusChanged (); return; }     // (review 3.-82) no exchange: every message stays cleared
  if (!m_hisCall.isEmpty ()) {
    // (review 3.-82) Tx2-Tx5 as they were - a text typed by hand, a free Tx5 - unless empty (nothing generated yet, or
    // cleared by a CQ) or carrying the old grid (WW Digi's exchange): the rule is gridchange.h's (unit test test_gridchange)
    auto const keep = [&] (int i) { return grid_change::keep_text (before.at (i), m_grid); };
    if (keep (1)) ui->tx2->setText (before.at (1));
    if (keep (2)) ui->tx3->setText (before.at (2));
    if (keep (3)) ui->tx4->setText (before.at (3));
    if (keep (4)) ui->tx5->setCurrentText (before.at (4));
  }
  QStringList const after {ui->tx1->text (), ui->tx2->text (), ui->tx3->text (), ui->tx4->text (), ui->tx5->currentText (), ui->tx6->text ()};
  ui->genMsg->setText (held >= 0 ? after.at (held) : gen0);
  statusChanged ();
}

void MainWindow::on_rptSpinBox_valueChanged(int n)
{
  m_rpt=QString::number(n);
  int ntx0=m_ntx;
  QString t=ui->tx5->currentText();
  genStdMsgs(m_rpt);
  ui->tx5->setCurrentText(t);
  m_ntx=ntx0;
  if(m_ntx==1) { ui->txrb1->setChecked(true); }
  else if(m_ntx==2) { ui->txrb2->setChecked(true); }
  else if(m_ntx==3) { ui->txrb3->setChecked(true); }
  else if(m_ntx==4) { ui->txrb4->setChecked(true); }
  else if(m_ntx==5) { ui->txrb5->setChecked(true); }
  else if(m_ntx==6) { ui->txrb6->setChecked(true); }
  statusChanged();
}

void MainWindow::on_tuneButton_clicked (bool checked)
{
  // CE3TSK 2026-12-07 (JTTY step 2a): not beside JTTY's own audio - the output plays one source (jttytxstream.h)
  if (checked && jttyTransmitting ()) { ui->tuneButton->setChecked (false); statusBar ()->showMessage (tr ("JTTY is transmitting"), 10000); return; }
  static bool lastChecked = false;
  if (lastChecked == checked) return;
  lastChecked = checked;
  if (checked && hopping ()) stopHopping (hopRefusalText (band_hopping::Refusal::Tuning));   // CE3TSK 2026-10-20
  if (checked) waitCallEnd ("Tune");   // CE3TSK 2026-10-21: Wait and Call (waitcall.h)
  if(!checked) m_addtx = -2;
  QString curBand;
  if (m_mode == "JT9+JT65" && m_modeTx == "JT65") { curBand = ui->bandComboBox->currentText()+m_modeTx; }
  else { curBand = ui->bandComboBox->currentText()+m_mode; }
  if (checked && m_tune==false) { // we're starting tuning so remember Tx and change pwr to Tune value
    /* CE3TSK: what the slider held before the tune, so the end of the tune can come back to it
       even on a band that has nothing remembered - otherwise the operator is left transmitting
       at tune drive. */
    m_outAttenuationPreTune = ui->outAttenuation->value();
    if (m_config.pwrBandTuneMemory ()) {
      /* CE3TSK: only record a band once the slider holds a real value, never the .ui default -
         the guard every power-memory write carries. */
      if (m_outAttenuationRestored) m_pwrBandTxMemory[curBand] = ui->outAttenuation->value(); // remember our Tx pwr
      if (m_pwrBandTuneMemory.contains(curBand)) {
        m_PwrBandSetOK = false;
        ui->outAttenuation->setValue(m_pwrBandTuneMemory[curBand].toInt()); // set to Tune pwr
        m_PwrBandSetOK = true;
      }
    }
  } else { // we're turning off so remember our Tune pwr setting and reset to Tx pwr
	if (m_config.pwrBandTuneMemory() || m_config.pwrBandTxMemory()) {
		/* CE3TSK: the same guard the other power-memory writes carry - a slider still at the .ui
		   default of 1 (the rig never came up, so band_changed () never restored it) must not be
		   memorised as this band's tune drive. */
		if (m_outAttenuationRestored) m_pwrBandTuneMemory[curBand] = ui->outAttenuation->value(); // remember our Tune pwr
		m_PwrBandSetOK = false;
		/* CE3TSK: come back to the remembered Tx drive, or failing that to whatever the slider
		   held before the tune. Reading an absent key would give 0, i.e. minimum drive, and
		   leaving the slider alone would transmit at tune drive. */
		if (m_pwrBandTxMemory.contains(curBand)) ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt()); // set to Tx pwr
		else if (m_outAttenuationPreTune >= 0) ui->outAttenuation->setValue(m_outAttenuationPreTune);
		m_PwrBandSetOK = true;
    }
	m_outAttenuationPreTune = -1;
  }
  if (m_tune) {
	if (!tuneButtonTimer.isActive())
		tuneButtonTimer.start(250);
  } else {
    m_sentFirst73=false;
    itone[0]=0;
//    on_monitorButton_clicked (true);
    m_tune=true;
  }
  if (m_tci) Q_EMIT m_config.transceiver_tune(checked);
  else Q_EMIT tune (checked);
  if(checked && m_config.tunetimer() && !m_tuneup) StopTuneTimer.start(m_config.tunetimer()*1000); // shall not start at WSPR band hopping
}

void MainWindow::stop_tuning ()
{
  if(StopTuneTimer.isActive()) StopTuneTimer.stop();
  on_tuneButton_clicked(false);
  ui->tuneButton->setChecked (false);
  ui->tuneButton->setText(tr("&Tune"));
  m_bTxTime=false;
  m_tune=false;
}

void MainWindow::stopTuneATU() { on_tuneButton_clicked(false); m_bTxTime=false; }

void MainWindow::on_stopTxButton_clicked()                    //Stop Tx
{
  if (hopping () && !m_ownChange) stopHopping (tr ("Halt Tx was pressed"));   // CE3TSK 2026-10-20
  if (m_transmitting || m_tune) m_addtx = -1;
  if (m_tune) stop_tuning ();
  if (m_enableTx and !m_tuneup) enableTx_mode (false);
  m_btxok=false;
  ptt1Timer.stop ();   // CE3TSK 2026-12-05 (TODO.md 3.-362): the audio's start that the PTT set going ends with the transmission
  m_nlasttx=0;
//  if(m_autofilter && m_autoseq && m_filter) autoFilter (false);
  if(m_filter && (m_FilterState==1 || m_FilterState==2)) autoFilter (false);
  if(!m_transmitting && g_iptt==1) m_haltTrans=true;
  /* CE3TSK 2026-12-07 (JTTY step 2a, its review): a JTTY transmission is halted whatever guiUpdate () has seen of
     it - one begun since its last tick has no "Tx ok" of the tick before to fall from, and went on, keyed -, and
     what waits for the PTT to come down (F9 or Enter pressed right behind an over's end) is dropped */
  if (jttyTransmitting ()) m_haltTrans=true;
  else if (m_jttyTx) m_jttyTx->cancelWaiting ();
  if (m_haltTxWritten) m_haltTxWritten=false;
  else writeHaltTxEvent("Halt Tx button clicked ");
  if(m_transmitting && m_skipTx1 && !m_hisCall.isEmpty() && (m_ntx==2 || m_QSOProgress==REPORT)) m_qsoHistory.remove(m_hisCall);
// sync TX variables, RX scenario is covered in on_enableTxButton_clicked ()
  m_bTxTime=false; m_tx_when_ready=false; m_transmitting=false; m_restart=false; m_txNext=false;
}

void MainWindow::rigOpen ()
{
  setRigLamp ("#ffa500");
  m_rigOk=false;
  ui->readFreq->setText ("");
  ui->readFreq->setEnabled (true);
  m_config.transceiver_online ();
  Q_EMIT m_config.sync_transceiver (true, true);
}

void MainWindow::on_pbR2T_clicked()
{
  if (ui->TxFreqSpinBox->isEnabled ()) ui->TxFreqSpinBox->setValue(ui->RxFreqSpinBox->value ());
}

void MainWindow::on_pbT2R_clicked()
{
  if (ui->RxFreqSpinBox->isEnabled ()) ui->RxFreqSpinBox->setValue (ui->TxFreqSpinBox->value ());
}

void MainWindow::on_readFreq_clicked()
{
  if (m_transmitting) return;
  if (m_config.transceiver_online ()) Q_EMIT m_config.sync_transceiver (true, true);
}

void MainWindow::on_pbTxMode_clicked()
{
  QString curBand;
  if(m_modeTx=="JT9") {
    m_modeTx="JT65";
    ui->pbTxMode->setText("Tx JT65  #");
  } else {
    m_modeTx="JT9";
    ui->pbTxMode->setText("Tx JT9  @");
  }
  if (m_config.pwrBandTxMemory() && !m_tune) {
      if (m_mode == "JT9+JT65" && m_modeTx == "JT65") { curBand = ui->bandComboBox->currentText()+m_modeTx; }
      else { curBand = ui->bandComboBox->currentText()+m_mode; }
      if (m_pwrBandTxMemory.contains(curBand)) { ui->outAttenuation->setValue(m_pwrBandTxMemory[curBand].toInt()); }
      else if (m_outAttenuationRestored) { m_pwrBandTxMemory[curBand] = ui->outAttenuation->value(); }   /* CE3TSK: only record a band once the slider holds a real value, never the .ui default */
  }
  m_wideGraph->setModeTx(m_modeTx);
  statusChanged();
  on_spotLineEdit_textChanged(ui->spotLineEdit->text());
}

void MainWindow::setXIT(int n, Frequency base)
{
  
  if(m_mode=="JT9+JT65") {
	if(m_wideGraph->Fmin() <= m_config.ntopfreq65()) {
		if(m_modeTx == "JT65" && n >= m_config.ntopfreq65()) {
			on_pbTxMode_clicked();
			on_pbT2R_clicked();
		} else {
			if(m_modeTx == "JT9" && n <= m_wideGraph->Fmin()) {
				on_pbTxMode_clicked();
				on_pbT2R_clicked();
			}
		}
	} else {
		if(m_modeTx == "JT65" && n >= m_wideGraph->Fmin()) {
			on_pbTxMode_clicked();
			on_pbT2R_clicked();
		} else {
			if(m_modeTx == "JT9" && n <= m_config.ntopfreq65()) {
				on_pbTxMode_clicked();
				on_pbT2R_clicked();
			}
		}
	}
  }
  
  if (!base) base = m_freqNominal;
  qint32 const xitChosen {m_XIT};   // CE3TSK 2026-12-12: what the transmission under way began with (below)
  m_XIT = 0;
  if (!m_bSimplex && base) {
    // m_bSimplex is false, so we can use split mode if requested
    if (m_config.split_mode ()) {if (m_tci) m_XIT = n - 1500; else m_XIT = (n/500)*500 - 1500;}
    /* CE3TSK 2026-12-12 (JTTY_PLAN.md 8f, open point 2 (c); the operator: "please do as recommended"): in a JTTY
       transmission the split stays as its start chose it (jttymode.h, split_stays) - what is queued was made for
       that step's audio frequency, and a Tx frequency moved across a step in the middle of an over sent it out
       beside both frequencies. The step alone is held: the Tx dial still follows the dial frequency (base), and
       the audio frequency below is the Tx frequency less the step that stays. */
    if (jtty::split_stays (m_transmitting, jttyTransmitting ())) m_XIT = xitChosen;
    if ((m_monitoring || m_transmitting) && m_config.is_transceiver_online () && m_config.split_mode ()) {
        // All conditions are met, reset the transceiver Tx dial
        // frequency
        m_freqTxNominal = base + m_XIT;
        /* CE3TSK 2026-11-14 (TODO.md 3.-217 (a), the operator, on Yoshi JP1LRT's question): Misc > "Crossband 160m
           operation with Japan" removed - a station outside Japan on 1908 kHz sent on 1840, a JA station on 1840 sent on
           1908. Since the JA allocation of 2020-04-21 (1825-1875 kHz added) JA stations work FT8 on 1840 kHz directly.
           A Crossband160mJA left in the settings is never read. Korea's crossband stays as it was. */
        if (base == 1810000) {
          if (m_crossbandHLOptionEnabled && m_m_prefix != "HL") m_freqTxNominal += 30000;
        } else if (base == 1840000) {
          if (m_crossbandHLOptionEnabled && m_m_prefix == "HL") m_freqTxNominal -= 30000;
        }
        Q_EMIT m_config.transceiver_tx_frequency (m_freqTxNominal);
	}
  }
  //Now set the audio Tx freq
  if (m_tci) Q_EMIT m_config.transceiver_trfrequency(ui->TxFreqSpinBox->value () - m_XIT);
  else Q_EMIT transmitFrequency (ui->TxFreqSpinBox->value () - m_XIT);
  if(m_transmitting) m_restart=true;
}

void MainWindow::setRxFreq4(int rxFreq)
{
    txwatchdog (false);
	if (m_mode=="JT9+JT65" && !m_transmitting && !m_lockTxFreq) {
		if(m_wideGraph->Fmin() <= m_config.ntopfreq65()) {
			if(m_modeTx == "JT65" && rxFreq >= m_config.ntopfreq65()) {
				on_pbTxMode_clicked();
				on_pbR2T_clicked();
			} else {
				if(m_modeTx == "JT9" && rxFreq <= m_wideGraph->Fmin()) {
					on_pbTxMode_clicked();
					on_pbR2T_clicked();
				}
			}
		} else {
			if(m_modeTx == "JT65" && rxFreq >= m_wideGraph->Fmin()) {
				on_pbTxMode_clicked();
				on_pbR2T_clicked();
			}
			if(m_modeTx == "JT65" && rxFreq > m_config.ntopfreq65() && rxFreq < m_wideGraph->Fmin()) {
				ui->RxFreqSpinBox->setValue (m_config.ntopfreq65());
			}
			if(m_modeTx == "JT9" && rxFreq <= m_config.ntopfreq65()) {
				on_pbTxMode_clicked();
				on_pbR2T_clicked();
			}
			if(m_modeTx == "JT9" && rxFreq < m_wideGraph->Fmin() && rxFreq > m_config.ntopfreq65()) {
				ui->RxFreqSpinBox->setValue (m_wideGraph->Fmin());
			}
		}
	}
}

void MainWindow::setFreq4(int rxFreq, int txFreq)
{
  txwatchdog (false);
  if (ui->RxFreqSpinBox->isEnabled ()) ui->RxFreqSpinBox->setValue(rxFreq);
  if(m_mode.left(4)=="WSPR") {
    ui->WSPRfreqSpinBox->setValue(txFreq);
  } else {
    if (ui->TxFreqSpinBox->isEnabled ()) {
      ui->TxFreqSpinBox->setValue(txFreq);
    }
  }
}

void MainWindow::on_pbTxLock_clicked(bool checked)
{
  m_lockTxFreq=checked;
  if(checked) {
     ui->pbTxLock->setText(tr("Lockd Tx=Rx"));
	 ui->pbTxLock->setToolTip(tr("<html><head/><body><p>Push button to allow Tx/Rx AF frequencies split operation.</p></body></html>"));
     ui->pbTxLock->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-radius: 5px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#ffff88",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle)));
  } else {
  	 ui->pbTxLock->setText(tr("Tx/Rx Split"));
     ui->pbTxLock->setToolTip(tr("<html><head/><body><p>Push button to lock Tx frequency to the Rx AF frequency.</p></body></html>"));
     ui->pbTxLock->setStyleSheet(QString("QPushButton {color: %1;background: %2;border-style: solid;border-width: 1px;border-color: %3;min-width: 5em;padding: 3px}").arg(Radio::convert_dark("#000000",m_useDarkStyle),Radio::convert_dark("#00ff00",m_useDarkStyle),Radio::convert_dark("#808080",m_useDarkStyle)));
  }
  syncTxLock ();   // CE3TSK: the wide graph's copy of the lock, out of effect under a SuperFox
  if(txLockInEffect ()) on_pbR2T_clicked();   // CE3TSK
}

void MainWindow::on_skipTx1_clicked(bool checked)
{
  m_skipTx1=checked;
  ui->skipGrid->setChecked(checked);
  if(checked) { if(ui->txrb1->isChecked()) on_txb2_clicked(); if(ui->genMsg->text() == ui->tx1->text()) ui->genMsg->setText(ui->tx2->text()); }
  else { if(ui->txrb2->isChecked()) on_txb1_clicked(); if(ui->genMsg->text() == ui->tx2->text()) ui->genMsg->setText(ui->tx1->text()); }
}

void MainWindow::on_skipGrid_clicked(bool checked)
{
  m_skipTx1=checked;
  ui->skipTx1->setChecked(checked);
  if(checked) { if(ui->txrb1->isChecked()) { ui->txrb2->setChecked(true); m_QSOProgress = REPORT; m_nlasttx=2; m_ntx=7; if(m_transmitting) m_restart=true;
                                             if(ui->genMsg->text() == ui->tx1->text()) ui->genMsg->setText(ui->tx2->text()); }}
  else { if(ui->txrb2->isChecked()) { ui->txrb1->setChecked(true); m_QSOProgress = REPLYING; m_nlasttx=1; m_ntx=7; if(m_transmitting) m_restart=true;
                                      if(ui->genMsg->text() == ui->tx2->text()) ui->genMsg->setText(ui->tx1->text()); }}	  
}

void MainWindow::handle_transceiver_update (Transceiver::TransceiverState const& s)
{
  // qDebug () << "MainWindow::handle_transceiver_update:" << s;
  Transceiver::TransceiverState old_state {m_rigState};

  if(m_config.write_decoded_debug()) {
    QString curPttState = m_rigState.ptt () ? "PTT On" : "PTT Off";
    QString reqPttState = s.ptt () ? "PTT On" : "PTT Off";
    QString tx_when_ready = m_tx_when_ready ? "true" : "false";
    writeToALLTXT("handle_transceiver_update started, current rig state: " + curPttState + 
      ", requested state: " + reqPttState + ", m_tx_when_ready: " + tx_when_ready + ", g_iptt=" + QString::number(g_iptt));
   }
//   printf("%s(%0.1f) tranceiver update %d %d old %d new %d\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),
//     m_jtdxtime->GetOffset(),m_tx_when_ready,g_iptt,m_rigState.ptt (),s.ptt ());
  if (!s.ptt() && m_rigState.ptt () && (m_transmitting || m_tune)) haltTx("Halt Tx from rig detected ");
  if (s.ptt () && !m_rigState.ptt ()) // safe to start audio
                                      // (caveat - DX Lab Suite Commander)
    {
      m_swrTripped = false;   // CE3TSK 2026-10-23 (swrguard.h): a new transmission, the SWR halt armed again
 // waiting to Tx and still needed
 //Start-of-transmission sequencer delay
      if (m_tx_when_ready && g_iptt) {
//          QThread::currentThread()->setPriority(QThread::HighestPriority);
          int ms_delay=1000*m_config.txDelay();
          if(ft4_family (m_mode)) ms_delay=20;   // CE3TSK step 6: FT2 starts 150 ms into the period, so the sequencer cannot take the default second
          ptt1Timer.start(ms_delay);
//          printf("ptt1Timer started\n");
          if(m_config.write_decoded_debug()) writeToALLTXT("ptt1Timer started");
      }
      m_tx_when_ready = false;
    }
  if(m_config.do_snr() && m_rigState.level() != s.level()) {
      ui->S_meter_button->setText(Radio::convert_Smeter(s.level(),ui->S_meter_button->isChecked()));
  }
  if(m_config.do_pwr()) {
    if (m_rigState.power() != s.power()) {
      ui->PWRlabel->setText(QString {tr("Pwr<br>%1 W")}.arg (round(s.power()/1000.)));
    }
    if (m_rigState.swr() != s.swr()) {
      /* CE3TSK 2026-10-23 (TODO.md 3.-196, swrguard.h): Halt Tx when SWR > 2.5, and the label coloured by the reading */
      if (swr_guard::halts (m_config.check_SWR (), s.swr (), m_transmitting || m_tune || g_iptt == 1, m_swrTripped)) swrHalt (s.swr ());
      swrLabel (s.swr ());
    }
  }    
  m_rigState = s;
  auto old_freqNominal = m_freqNominal;
  m_freqNominal = s.frequency ();
  highlightBandButton ();   // CE3TSK
  // initializing
  if (old_state.online () == false && s.online () == true) {
      on_monitorButton_clicked(true);
      if(m_config.write_decoded_debug()) writeToALLTXT("handle_transceiver_update: transceiver state transition from offline to online");
      /* CE3TSK 2026-10-20 (review 3.-158 3): a band changed at the rig while rig control was gone is the operator's - seen
         here, before the program puts its mode back: that QSY is its own, and its band change would make the rig's band
         the one the program knows, so the rig's report would never read as a change */
      if (hopping () && s.frequency () && !m_lastBand.isEmpty () && m_config.bands ()->find (s.frequency ()) != m_lastBand)
        stopHopping (tr ("the band or mode was changed"));
      band_hopping::OwnChange const own {m_ownChange};   // CE3TSK 2026-10-20 (review 3.-155 2): not the operator's
      runModeSlot (m_mode);   // CE3TSK 2026-09-26: modeTable ()
  }
  if (s.frequency () != old_state.frequency () || s.split () != m_splitMode) {
      m_splitMode = s.split ();
      if (!s.ptt ()) {
          if (old_freqNominal != m_freqNominal) m_freqTxNominal = m_freqNominal;
          if (m_monitoring) m_lastMonitoredFrequency = m_freqNominal;
          if (m_lastDialFreq != m_freqNominal)
            {
              m_lastDialFreq = m_freqNominal;
              m_secBandChanged=m_jtdxtime->currentMSecsSinceEpoch2()/1000;
//              if((s.frequency () < 30000000u || (s.frequency () > 30000000u && !m_config.tx_QSY_allowed ()))  && m_mode.left(4)!="WSPR") {
                // Write freq changes to ALL.TXT.
                QFile f2;
                if (openAllTxt (f2)) {
                  QTextStream out(&f2);
                  out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss")
                      << "  " << qSetRealNumberPrecision (12) << (m_freqNominal / 1.e6) << " MHz  "
                      << m_mode << " JTDX v" << QCoreApplication::applicationVersion () << revision () <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

                  f2.close();
                  m_allTxtHeader = {static_cast<qint64> (m_freqNominal), m_mode};   // CE3TSK 2026-10-20: decodeorigin.h
                }
//              }

              if (m_config.spot_to_psk_reporter ()) {
                pskSetLocal (ui->bandComboBox->currentText ());
              }
              statusChanged();
              m_wideGraph->setDialFreq(m_freqNominal / 1.e6);
            }
      } else {
          m_freqTxNominal = s.split () ? s.tx_frequency (): s.frequency ();
      }
      /* CE3TSK 2026-10-16 (TODO 3.-115): a receive dial reported while the PTT is up moves the Tx dial only where a QSY may
         go then - not while one is held (the halt's PTT still up), nor for a band changed at the rig, which halts the
         transmission (rigreport.h (d)); the next transmission sets the Tx dial again (setXIT () before its PTT) */
      if (s.split () && rig_report::txDialFollows (s.ptt (),
            rig_report::holdQsy (m_transmitting, g_iptt == 1, ptt0Timer.isActive (), m_config.tx_QSY_allowed ()),
            rig_report::decide (m_config.bands ()->find (s.frequency ()), m_lastBand, ui->bandComboBox->currentText (),
                                m_ownBandClock.isValid () ? m_ownBandClock.elapsed () : -1))) {
        setXIT (ui->TxFreqSpinBox->value ());
      }
  }

  displayDialFrequency ();
  setRigLamp ("#00ff00");
  m_rigOk=true;
  ui->readFreq->setEnabled (false);
  ui->readFreq->setText (s.split () ? "S" : "");
  if(m_config.write_decoded_debug()) {
    QString pttstate = s.ptt () ? "PTT On" : "PTT Off";
    QString splitstate = s.split () ? " Split On" : " Split Off";
    writeToALLTXT("handle_transceiver_update " + pttstate + splitstate  + " s.frequency:" + QString::number(s.frequency(),10) + " s.tx_frequency:"  + QString::number(s.tx_frequency(),10));
  }
  if(m_start2) { if(m_config.monitor_off_at_startup ()) on_monitorButton_clicked(false); m_start2=false; }
}

void MainWindow::handle_transceiver_failure (QString const& reason)
{
  setRigLamp ("#ff0000");
  m_rigOk=false;
  ui->readFreq->setEnabled (true);
  {
    /* CE3TSK 2026-10-20 (review 3.-155 10): this halt is the program's, not Halt Tx pressed - hopping, which never
       transmits, goes on, and its next due minute asks whether it may (the rig gone). Here, not in haltTx (): Esc and a
       UDP client's halt are the operator's, and stop hopping as the button does */
    band_hopping::OwnChange const own {m_ownChange};
    haltTx("Rig control error: " + reason + " ");
  }
  rigFailure (tr("Rig Control Error"), reason);
}

void MainWindow::rigFailure (QString const& reason, QString const& detail)
{
  static bool first_error {true};
  if (first_error) {
      // one automatic retry
      QTimer::singleShot (0, this, SLOT (rigOpen ()));
      first_error = false;
  } else {
      m_rigErrorMessageBox.setText (reason);
      m_rigErrorMessageBox.setDetailedText (detail);

      // don't call slot functions directly to avoid recursion
      switch (m_rigErrorMessageBox.exec ())
        {
        case JTDXMessageBox::Ok:
          QTimer::singleShot (0, this, SLOT (on_actionSettings_triggered ()));
          break;

        case JTDXMessageBox::Retry:
          QTimer::singleShot (0, this, SLOT (rigOpen ()));
          break;

        case JTDXMessageBox::Cancel:
          QTimer::singleShot (0, this, SLOT (close ()));
          break;
        }
      first_error = true;       // reset
  }
}

void MainWindow::transmit (double snr)
{
  double toneSpacing=0.0;
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): JTTY's audio is its own device's, which plays the queue the
     transmit object fills (jttytxstream.h) - started here, where the Modulator is started in the other modes */
  if (m_modeTx == "JTTY" && !m_tune) {
    if (m_jttyTx) Q_EMIT jttyStartStream (m_jttyTx->epoch (), m_soundOutput, m_config.audio_output_channel ());
    return;
  }
  /* and Tune in the mode is the Modulator's carrier on the Tx frequency, as in every mode: started with FT8's
     symbol, which is only the measure of how long a carrier may last (txstart.h, tune_end_frame), and no tone
     spacing - the carrier is the one tone. (Found by tools/ui-check/jttytx.sh, case 7: a keyed rig and no audio.) */
  if (m_modeTx == "JTTY") {
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_FT8_SYMBOLS,1920.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_FT8_SYMBOLS,1920.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "FT8") {
//    toneSpacing=12000.0/1920.0;
    toneSpacing=-3.0; //GFSK wave
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_FT8_SYMBOLS,1920.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_FT8_SYMBOLS,1920.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "FT4") {
    toneSpacing=-2.0;                     //Transmit a pre-computed, filtered waveform.
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_FT4_SYMBOLS,576.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_FT4_SYMBOLS,576.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "FT2") {   // CE3TSK step 6: FT4's 105 symbols, 288 samples each
    toneSpacing=-2.0;                     //Transmit a pre-computed, filtered waveform.
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_FT4_SYMBOLS,288.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_FT4_SYMBOLS,288.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): MSK144, as WSJT-X starts it - 6 samples a symbol, the tones at 1000 and
     2000 Hz (f0 1000, 6000/nsps apart) whatever the Tx box holds. 6 samples a symbol is what tells the modulators to
     send the frame over and over, from the period's start to half a second before its end (txstart.h). */
  else if (m_modeTx == "MSK144") {
    toneSpacing=1000.0;
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_MSK144_SYMBOLS,6.0,1000.0,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_MSK144_SYMBOLS,6.0,1000.0,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 2): Q65, as WSJT-X starts it - 85 symbols, each the period's length, the
     tones the sub-mode's multiple of the symbol rate apart, the lowest at the Tx frequency; the modulator makes
     them as it makes JT65's and JT9's. Its start delay is the symbol length's (txstart.h). And the moment is kept:
     "a priori for CQ alone" asks when we last transmitted (decode ()). */
  else if (m_modeTx == "Q65") {
    toneSpacing=q65::tone_spacing_hz (m_q65TR, m_q65Submode);
    double const sps {double (q65::nsps (m_q65TR))};
    if (!m_tune) m_q65LastTx = m_jtdxtime->currentDateTimeUtc2 ();
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(q65::symbols (),sps,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (q65::symbols (),sps,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "JT65") {
    toneSpacing=11025.0/4096.0;
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_JT65_SYMBOLS,4096.0*12000.0/11025.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_JT65_SYMBOLS,4096.0*12000.0/11025.0,ui->TxFreqSpinBox->value()-m_XIT,toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "JT9") {
    double sps=m_nsps; m_toneSpacing=12000.0/6912.0;
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_JT9_SYMBOLS,sps,ui->TxFreqSpinBox->value()-m_XIT, m_toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_JT9_SYMBOLS,sps,ui->TxFreqSpinBox->value()-m_XIT, m_toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_modeTx == "T10") {
    double sps=m_nsps; m_toneSpacing=4.0*12000.0/6912.0;
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_T10_SYMBOLS,sps,ui->TxFreqSpinBox->value()-m_XIT,m_toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_T10_SYMBOLS,sps,ui->TxFreqSpinBox->value()-m_XIT,m_toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  else if (m_mode=="WSPR-2") {
    if (m_tci) Q_EMIT m_config.transceiver_modulator_start(NUM_WSPR_SYMBOLS,8192.0,ui->TxFreqSpinBox->value()-1.5*12000/8192,m_toneSpacing,true,snr,m_TRperiod);
    else Q_EMIT sendMessage (NUM_WSPR_SYMBOLS,8192.0,ui->TxFreqSpinBox->value()-1.5*12000/8192,m_toneSpacing,m_soundOutput,
                        m_config.audio_output_channel(),true,snr,m_TRperiod);
  }
  if(m_nlasttx==0 && !m_tune) m_nlasttx=m_ntx;
}

/* CE3TSK 2026-12-01 (TODO.md 3.-329): the stored Tx level is put on the Pwr slider - and through it sent to the sound
   output - when the program starts, whatever the band and the mode.
   The sound output starts with no attenuation and learns the level only when the slider's value changes. Until now
   the stored level was put on the slider in band_changed () alone, in the part that runs once a band was chosen -
   which a start in a mode that has no frequency row on the dial's band never reaches (switch_mode () picks the band
   only when the mode's list has a row near the dial: Q65 or MSK144 on HF, FT4 on 160 m); and a stored level equal to
   the slider's own value in the form, 1, changed nothing there, so no signal went out. Either way the program
   transmitted at its FULL level with the slider at the bottom (found by tools/ui-check/badmessage.sh's Q65 rows on
   20 m: -3 dBFS; test: tools/ui-check/txlevel.sh). (2026-12-20, TODO.md 3.-401: the stored 1 left so again - legacy.)
   This is the program's own setValue, not the operator's hand: no tooltip, and nothing memorised as a band's level
   (m_PwrBandSetOK). The band's own remembered level is applied after this, where it always was (band_changed (),
   handle_transceiver_update ()); band_changed ()'s own restore stays for the one case left to it, below.
   With TCI audio the level is the rig's drive and goes to the rig, not to the sound output: that way is left as it
   was (not tried - no such rig here). */
void MainWindow::restoreTxLevel ()
{
  if (m_outAttenuationRestored || m_tci) return;
  bool const tips {m_block_pwr_tooltip};
  m_block_pwr_tooltip = true; m_PwrBandSetOK = false;
  /* 2026-12-20 (TODO.md 3.-401, the operator: "this is legacy behavior, and therefore we have to be bug compatible"): a
     stored level the slider already shows - 1, the form's own value - is NOT sent: the sound output keeps its full
     level until the slider moves, as inherited JTDX and rc13 had it (stations transmit so with the slider at the
     bottom: OA4DOS, TODO.md 3.-400). 3.-329 sent it, and such a station went silent. */
  if (ui->outAttenuation->value () != m_outAttenuation) ui->outAttenuation->setValue (m_outAttenuation);
  m_PwrBandSetOK = true; m_block_pwr_tooltip = tips;
  m_outAttenuationRestored = true;
}

void MainWindow::on_outAttenuation_valueChanged (int a)
{
  /* CE3TSK: only a change the operator made says the slider holds a real value. m_PwrBandSetOK is
     false around our own setValue calls (the band and tune memories), and setting the flag there
     defeated the guard it exists for: a tune started before band_changed () had restored the drive
     set the flag from its own setValue and then memorised the .ui default. band_changed () sets
     the flag itself once it restores. */
  if (m_PwrBandSetOK) m_outAttenuationRestored = true;
  QString tt_str; int areversed=450-a;
  qreal dBAttn {areversed / 10.};       // slider interpreted as dB / 100
  QString curBand;
  if (m_tune && m_config.pwrBandTuneMemory()) { tt_str = tr ("Tune digital gain"); }
  else { tt_str = tr ("Transmit digital gain"); }
  tt_str += (areversed ? QString::number (-dBAttn, 'f', 1) : " 0") + "dB";
  if (!m_block_pwr_tooltip) QToolTip::showText (QCursor::pos (), tt_str, ui->outAttenuation);
  if (m_mode == "JT9+JT65" && m_modeTx == "JT65") { curBand = ui->bandComboBox->currentText()+m_modeTx; }
  else { curBand = ui->bandComboBox->currentText()+m_mode; }
  if (m_PwrBandSetOK && !m_tune && m_config.pwrBandTxMemory ()) {
      m_pwrBandTxMemory[curBand] = a; // remember our Tx pwr
      qDebug () << "Tx=" << QString::number(a);
  }
  if (m_PwrBandSetOK && m_tune && m_config.pwrBandTuneMemory()) {
      m_pwrBandTuneMemory[curBand] = a; // remember our Tune pwr
      qDebug () << "Tune=" << QString::number(a);
  }
  // Updating attenuation for tuning is done in stop_tuning
  if (m_tci) Q_EMIT m_config.transceiver_txvolume(dBAttn);
  else Q_EMIT outAttenuationChanged (dBAttn);
}

void MainWindow::on_actionShort_list_of_add_on_prefixes_and_suffixes_triggered()
{
  if (!m_prefixes) m_prefixes.reset (new HelpTextWindow {tr ("Prefixes"), R"(Short-list of Add-On DXCC Prefixes:

 1A    1S    3A    3B6   3B8   3B9   3C    3C0   3D2   3D2C  3D2R  3DA   3V    3W    3X   
 3Y    3YB   3YP   4J    4L    4S    4U1I  4U1U  4W    4X    5A    5B    5H    5N    5R   
 5T    5U    5V    5W    5X    5Z    6W    6Y    7O    7P    7Q    7X    8P    8Q    8R   
 9A    9G    9H    9J    9K    9L    9M2   9M6   9N    9Q    9U    9V    9X    9Y    A2   
 A3    A4    A5    A6    A7    A9    AP    BS7   BV    BV9   BY    C2    C3    C5    C6   
 C9    CE    CE0X  CE0Y  CE0Z  CE9   CM    CN    CP    CT    CT3   CU    CX    CY0   CY9  
 D2    D4    D6    DL    DU    E3    E4    EA    EA6   EA8   EA9   EI    EK    EL    EP   
 ER    ES    ET    EU    EX    EY    EZ    F     FG    FH    FJ    FK    FKC   FM    FO   
 FOA   FOC   FOM   FP    FR    FRG   FRJ   FRT   FT5W  FT5X  FT5Z  FW    FY    M     MD   
 MI    MJ    MM    MU    MW    H4    H40   HA    HB    HB0   HC    HC8   HH    HI    HK   
 HK0A  HK0M  HL    HM    HP    HR    HS    HV    HZ    I     IS    IS0   J2    J3    J5   
 J6    J7    J8    JA    JDM   JDO   JT    JW    JX    JY    K     KG4   KH0   KH1   KH2  
 KH3   KH4   KH5   KH5K  KH6   KH7   KH8   KH9   KL    KP1   KP2   KP4   KP5   LA    LU   
 LX    LY    LZ    OA    OD    OE    OH    OH0   OJ0   OK    OM    ON    OX    OY    OZ   
 P2    P4    PA    PJ2   PJ7   PY    PY0F  PT0S  PY0T  PZ    R1F   R1M   S0    S2    S5   
 S7    S9    SM    SP    ST    SU    SV    SVA   SV5   SV9   T2    T30   T31   T32   T33  
 T5    T7    T8    T9    TA    TF    TG    TI    TI9   TJ    TK    TL    TN    TR    TT   
 TU    TY    TZ    UA    UA2   UA9   UK    UN    UR    V2    V3    V4    V5    V6    V7   
 V8    VE    VK    VK0H  VK0M  VK9C  VK9L  VK9M  VK9N  VK9W  VK9X  VP2E  VP2M  VP2V  VP5  
 VP6   VP6D  VP8   VP8G  VP8H  VP8O  VP8S  VP9   VQ9   VR    VU    VU4   VU7   XE    XF4  
 XT    XU    XW    XX9   XZ    YA    YB    YI    YJ    YK    YL    YN    YO    YS    YU   
 YV    YV0   Z2    Z3    ZA    ZB    ZC4   ZD7   ZD8   ZD9   ZF    ZK1N  ZK1S  ZK2   ZK3
 ZL    ZL7   ZL8   ZL9   ZP    ZS    ZS8   KC4   E5

Short-list of Add-on Suffixes:    /0 /1 /2 /3 /4 /5 /6 /7 /8 /9 /A /P
)", {"Courier", 10}});
  m_prefixes->showNormal();
  m_prefixes->raise ();
}

bool MainWindow::shortList(QString callsign)
{
  int n=callsign.length();
  int i1=callsign.indexOf("/");
  Q_ASSERT(i1>0 and i1<n);
  QString t1=callsign.left(i1);
  QString t2=callsign.mid(i1+1,n-i1-1);
  bool b=(m_pfx.contains(t1) or m_sfx.contains(t2));
  return b;
}

bool MainWindow::isAutoSeq73(QString const& text)
{
  QStringList parts = text.split (' ', SkipEmptyParts);
  auto partsSize = parts.size ();
  bool b=((partsSize > 0 && (parts[0] == "73" || parts[0] == "TNX" || parts[0] == "TKS" || parts[0] == "TU"))
       || (partsSize > 1 && (parts[1] == "73" || parts[1] == "TNX" || parts[1] == "TKS" || parts[1] == "TU"))
       || (partsSize > 2 && (parts[2] == "73" || parts[2] == "TNX" || parts[2] == "TKS" || parts[2] == "TU"))
       || (partsSize > 3 && (parts[3] == "73" || parts[3] == "TNX" || parts[3] == "TKS" || parts[3] == "TU")));
  return b;
}

void MainWindow::enableHoundAccess(bool b)
{
  /* CE3TSK: one owner for whether Hound is reachable. It is an FT8 only feature - every mode
     slot calls this, true from FT8 and false from the rest - and a contest forbids it as well,
     so the two conditions meet here rather than fighting. Without this, selecting FT8 during a
     contest called enableHoundAccess(true) and quietly un-greyed a control the contest had
     locked, because applyContestLock() does not run again on a mode change. */
  b = b && !m_contest.running;
  if(b) { ui->actionEnable_hound_mode->setEnabled(true); ui->HoundButton->setEnabled(true); }
  else { ui->actionEnable_hound_mode->setChecked(false); ui->actionEnable_hound_mode->setEnabled(false); ui->HoundButton->setEnabled(false);
         ui->actionUse_TX_frequency_jumps->setChecked(false);
  }
  /* CE3TSK: SuperFox mode can be chosen wherever Hound can, before or after Hound itself; the
     choice is kept when Hound becomes unreachable, only its effect ends */
  ui->actionSuperFox_mode->setEnabled (b);
  applySuperFoxMode ();
}

void MainWindow::setHoundAppearance(bool hound)
{
  bool b = !hound;
  ui->tx2->setEnabled(b); ui->txb2->setEnabled(b);
  ui->tx4->setEnabled(b); ui->txb4->setEnabled(b);
  ui->tx5->setEnabled(b); ui->txb5->setEnabled(b);
  ui->tx6->setEnabled(b); ui->txb6->setEnabled(b);
  ui->pbCallCQ->setEnabled(b); ui->pbAnswerCaller->setEnabled(b);
  ui->pbSendRRR->setEnabled(b); ui->pbSend73->setEnabled(b);
  ui->freeTextMsg->setEnabled(b); ui->rbFreeText->setEnabled(b);
}

void MainWindow::setLastLogdLabel()
{
  if(m_lastloggedcall.isEmpty()) { lastlogged_label->setText(tr("Logd ")); lastlogged_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#ffffff",m_useDarkStyle))); }
  else { lastlogged_label->setText(tr("Logd ") + m_lastloggedcall); lastlogged_label->setStyleSheet(QString("QLabel{background: %1}").arg(Radio::convert_dark("#7fff7f",m_useDarkStyle))); }
}

/* CE3TSK 2026-12-13 (TODO.md 3.-390; alltxtnotice.h has what was): the month's ALL.TXT opened for appending, for
   every writer of it - and when it cannot be opened the operator is told ONCE for a run of failures, in a box that
   comes up when the writer that met it has returned (a box opened here would run an event loop of its own inside the
   loop that reads the decoder's lines) and never while another such box stands open; and for as long as the file
   cannot be opened its name stands on red in the status bar. The writer writes nothing then and goes on; so does
   the program. */
bool MainWindow::openAllTxt (QFile& f)
{
  f.setFileName (m_dataDir.absoluteFilePath (m_jtdxtime->currentDateTimeUtc2 ().toString ("yyyyMM_") + "ALL.TXT"));
  bool const opened {f.open (QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)};
  /* for a test alone: the box as JTDX opened it - at every failure, and where the writer stands. tools/ui-check/
     txhalt.sh's case 4 needs a box INSIDE the pass that raises the PTT (TODO.md 3.-363, A3: keyed and silent), and
     this box was the one way to have one there */
  static bool const asItWas {qEnvironmentVariableIsSet ("JTDX_TEST_ALLTXT_BOX_IN_PLACE")};
  if (asItWas)
    {
      if (!opened) JTDXMessageBox::warning_message (this, "", tr ("File Open Error"), tr ("Cannot open \"%1\" for append: %2").arg (f.fileName ()).arg (f.errorString ()));
      return opened;
    }
  bool const say {alltxt_notice::tell (m_allTxtNotice, opened)};
  // the lasting sign (the review of the change): the file's name on red in the status bar while it cannot be opened
  if (alltxt_label)
    {
      if (!opened) alltxt_label->setToolTip (tr ("Cannot open \"%1\" for append: %2").arg (f.fileName ()).arg (f.errorString ()));
      if (alltxt_label->isHidden () == m_allTxtNotice.failing) alltxt_label->setVisible (m_allTxtNotice.failing);
    }
  if (say)
    {
      QString const name {f.fileName ()}, why {f.errorString ()};
      QTimer::singleShot (0, this, [this, name, why] {
          JTDXMessageBox::warning_message (this, "", tr ("File Open Error"), tr ("Cannot open \"%1\" for append: %2").arg (name).arg (why));
          alltxt_notice::answered (m_allTxtNotice);   // no box on a box: the next run of failures opens one only behind this answer
        });
    }
  return opened;
}

void MainWindow::writeToALLTXT(QString const& text)
{
  QFile f;
  if (openAllTxt (f)) {
     QTextStream out(&f);
     out << m_jtdxtime->currentDateTimeUtc2().toString("yyyyMMdd_hhmmss.zzz")  << "(" << m_jtdxtime->GetOffset() << ")" << "  " << text <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

     if(text.endsWith("count reached")) out << "Counters: "
       << "answerCQ" << (m_config.answerCQCount() ? "-On value=" : "-Off value=") << m_config.nAnswerCQCounter()
       << "; answerInCall" << (m_config.answerInCallCount() ? "-On value=" : "-Off value=") << m_config.nAnswerInCallCounter()
       << "; sentRReport" << (m_config.sentRReportCount() ? "-On value=" : "-Off value=") << m_config.nSentRReportCounter()
       << "; sentRR7373" << (m_config.sentRR7373Count() ? "-On value=" : "-Off value=") << m_config.nSentRR7373Counter()
       <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

     f.close();
  }
}

void MainWindow::setTxMsgBtnColor()
{
  if(0 == messageTab ()) {
    if(m_ntx==1) ui->txb1->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_ntx==2) ui->txb2->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_ntx==3) ui->txb3->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_ntx==4) ui->txb4->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_ntx==5) ui->txb5->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_ntx==6) ui->txb6->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
  }
  else if(1 == messageTab ()) {
    if(m_QSOProgress == CALLING) ui->pbCallCQ->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_QSOProgress == REPLYING) ui->pbAnswerCQ->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_QSOProgress == REPORT) ui->pbAnswerCaller->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_QSOProgress == ROGER_REPORT) ui->pbSendReport->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_QSOProgress == ROGERS) ui->pbSendRRR->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
    else if(m_QSOProgress == SIGNOFF) ui->pbSend73->setStyleSheet(QString("QPushButton{background: %1}").arg(Radio::convert_dark("#88ff88",m_useDarkStyle)));
  }
}

void MainWindow::resetTxMsgBtnColor()
{
  if(0 == messageTab ()) {
    ui->txb1->setStyleSheet(""); ui->txb2->setStyleSheet(""); ui->txb3->setStyleSheet("");
    ui->txb4->setStyleSheet(""); ui->txb5->setStyleSheet(""); ui->txb6->setStyleSheet("");
  }
  else if(1 == messageTab ()) {
    ui->pbCallCQ->setStyleSheet(""); ui->pbAnswerCQ->setStyleSheet(""); ui->pbAnswerCaller->setStyleSheet("");
    ui->pbSendReport->setStyleSheet(""); ui->pbSendRRR->setStyleSheet(""); ui->pbSend73->setStyleSheet("");
  }
}

void MainWindow::pskSetLocal (QString const& band)
{
  /* CE3TSK 2026-10-20 (review 3.-158 1): PSK Reporter sends the details with the queue, so the queue goes first whenever
     the band they are set for changes - whoever sets them: a spot, the rig's report of a new dial, Settings OK (the rig's
     report after a hop switched them while the old band's late spots were still queued) */
  if (band != m_pskLocalBand) psk_Reporter->sendReport ();
  m_pskLocalBand = band;
  // find the station row, if any, that matches the band
  auto stations = m_config.stations ();
  auto matches = stations->match (stations->index (0, StationList::band_column)
                                  , Qt::DisplayRole
                                  , band
                                  , 1
                                  , Qt::MatchExactly);
  QString antenna_description;
  if (!matches.isEmpty ()) antenna_description = stations->index (matches.first ().row (), StationList::description_column).data ().toString ();
  // qDebug() << "To PSKreporter: local station details";
  /* CE3TSK: the fork identifies itself to PSK Reporter as "JTDX v<version> <revision> contest",
     so a spot from this build is distinguishable from stock JTDX in the reporter's statistics.
     The program name stays JTDX - the reporter groups by it and the fork is a JTDX derivative. */
  psk_Reporter->setLocalStation(m_config.my_callsign (), m_config.my_grid_full (), antenna_description, QString {"JTDX v" + version() + (m_tci ? " tci " : " ") + revision() + " contest"}.simplified ());
}

void MainWindow::transmitDisplay (bool transmitting)
{
  if (transmitting == m_transmitting) {
    if (transmitting) {
      ui->signal_meter_widget->setValue(0);
      if (m_monitoring) monitorForTx (false);
      m_btxok=true;
    }
    auto QSY_allowed = !transmitting or m_config.tx_QSY_allowed () or !m_config.split_mode ();
    if (ui->pbTxLock->isChecked ()) {
      ui->RxFreqSpinBox->setEnabled (QSY_allowed && !m_superFoxApplied);   // CE3TSK: S-Hound keeps it greyed (on the Fox)
      ui->pbT2R->setEnabled (QSY_allowed);
    }
    if(!m_mode.startsWith ("WSPR")) {   // CE3TSK 2026-09-26, review: m_mode is "WSPR-2", never "WSPR"
      ui->TxFreqSpinBox->setEnabled (QSY_allowed);
      ui->pbR2T->setEnabled (QSY_allowed);
      ui->pbTxLock->setEnabled (QSY_allowed);
    }
    // the following are always disallowed in transmit
    ui->menuMode->setEnabled (!transmitting);
    /* CE3TSK 2026-09-26, review: and the mode ACTIONS, so every face of them follows - the Mode
       buttons row reads each action's enabled state, and gating one more widget here would have
       to be repeated for every face added later. Qt keeps an action disabled on its own (the
       contest lock's JT65 and the rest) disabled when the group comes back. */
    m_modeGroup->setEnabled (!transmitting);
    if (!transmitting) {
      // allow mode switch in Rx when in dual mode
      if ("JT9+JT65" == m_mode) ui->pbTxMode->setEnabled (true);
    } else {
      ui->pbTxMode->setEnabled (false);
    }
  }
}

// Takes a decoded message line and sets it up for reply
void MainWindow::replyToUDP (QTime time, qint32 snr, float delta_time, quint32 delta_frequency, QString const& mode, QString const& message_text
							, bool /*low_confidence*/, quint8 /*modifiers*/)
{
  if(m_config.write_decoded_debug()) writeToALLTXT("UDP Reply request received: " + message_text);
  if (!m_config.accept_udp_requests ()) { if(m_config.write_decoded_debug()) writeToALLTXT("UDP Reply request ignored: UDP accept option disabled"); return; }

  bool acceptMsg=false;
  if (m_acceptUDP==1) { acceptMsg=message_text.contains (QRegularExpression {R"(^(CQ |CQDX |QRZ))"}); }
  else if (m_acceptUDP==2) { acceptMsg=message_text.contains (QRegularExpression {R"(^(CQ |CQDX |QRZ)|(.+ 73|.+ RR73))"}); }
  else if (m_acceptUDP==3) { acceptMsg=true; }
  if (acceptMsg) {
//msgBox(message_text);
      // a message we are willing to accept
      QString format_string {"%1 %2 %3 %4 %5 %6"};
      /* CE3TSK 2026-11-19 (TODO.md 3.-275, the review's P1): the time as the LINE has it. It was "hhmmss" for the
         mode characters "~" and ":" alone - FT8's and FT4's - so a line of FT2 (";") or of MSK144 ("&"), whose times
         have seconds too, was looked for with "hhmm", not found, and the Reply dropped.
         (The operator's "as recommended": by the request's own mode character - modetiming.h's mark_has_seconds () -
         and the compared length below with it, not by the mode the program is in: a line left in Band Activity from
         a mode of the other kind, FT8's while in JT65 or JT65's while in FT8, is found too.) */
      bool const seconds {mark_has_seconds (mode)};
      auto const& time_string = time.toString (seconds ? "hhmmss" : "hhmm");
      auto msgText = format_string
        .arg (time_string)
        .arg (snr, 3)
        .arg (delta_time, 4, 'f', 1)
        .arg (delta_frequency, 4)
        .arg (mode, -1)
        .arg (message_text);
      auto messages = ui->decodedTextBrowser->toPlainText ();
      int position;
      if(seconds) position = messages.lastIndexOf (msgText.left(42));
      else position = messages.lastIndexOf (msgText.left(40));
      if (position < 0) {
          // try again with with -0.0 delta time
          position = messages.lastIndexOf (format_string
                                           .arg (time_string)
                                           .arg (snr, 3)
                                           .arg ('-' + QString::number (delta_time, 'f', 1), 4)
                                           .arg (delta_frequency, 4)
                                           .arg (mode, -1)
                                           .arg (message_text));
      }
      if (position >= 0) {
// provide JTAlert->Log4OM interaction in scenario where the call is in DX Call window:
          if(message_text.contains(" " + m_hisCall + " ")) {
            QChar submode {0};
            m_messageClient->status_update (m_freqNominal, m_mode, m_hisCall, QString::number (ui->rptSpinBox->value ()),
                                            m_modeTx, ui->enableTxButton->isChecked (), m_transmitting, m_decoderBusy,
                                            ui->RxFreqSpinBox->value (), ui->TxFreqSpinBox->value (),
                                            m_config.my_callsign (), m_config.my_grid (), m_hisGrid, m_txwatchdog,
                                            submode != QChar::Null ? QString {submode} : QString {}, false, m_txFirst, true);
          }
          if (m_config.udpWindowToFront ()) {
              show ();
              raise ();
              activateWindow ();
          }
          if (m_config.udpWindowRestore () && isMinimized ()) {
              showNormal ();
              raise ();
          }
          // find the linefeed at the end of the line
          position = ui->decodedTextBrowser->toPlainText().indexOf("\n",position);
          auto start = messages.left (position).lastIndexOf (QChar::LineFeed) + 1;
          DecodedText message {messages.mid (start, position - start),this};
          m_decodedText2 = true;
// keyboard modifiers and low confidence(Hint) '*' symbol are not supported yet in UDP 'reply' procedure
//          Qt::KeyboardModifiers kbmod {modifiers << 24};
//          processMessage (message, kbmod);
          processMessage (messages, position, false, false);
          txwatchdog (false);
          if(m_windowPopup) QApplication::alert (this); // raise up task bar under window popup option, Logger32 compatibility
          m_decodedText2 = false;
          if(m_config.write_decoded_debug()) writeToALLTXT("UDP Reply request processed");
      } else {
//          qDebug () << "reply to message request ignored, decode not found:" << msgText;
          if(m_config.write_decoded_debug()) writeToALLTXT("UDP Reply request ignored, decode not found: " + msgText);
      }
  } else {
//    qDebug () << "rejecting UDP request to reply as decode is not valid";
    if(m_config.write_decoded_debug()) writeToALLTXT("rejecting UDP request to reply as decode is not valid: " + message_text);
  }
}

void MainWindow::replayDecodes ()
{
  // we accept this request even if the setting to accept UDP requests
  // is not checked

  // attempt to parse the decoded text
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, its review): JTTY's lines stand in this window too and are no decode
     lines - read as one, a line went out with its frequency for the report and half its text for the mode. The
     window's text without them (jttylines.h; decision 14: JTTY's decodes are not sent). */
  Q_FOREACH (auto const& message, JttyLines::plainTextWithout (*ui->decodedTextBrowser->document ()).split ('\n', SkipEmptyParts))
    {
      if (message.size() >= 4 && message.left (4) != "----") {
          QStringList parts = message.split (' ', SkipEmptyParts);
          if (parts.size () >= 5 && parts[3].contains ('.')) { // WSPR
              postWSPRDecode (false, parts);
          } else {
              /* CE3TSK 2026-09-30: the line up to the window's marker - 49 characters for FT8, FT4 and FT2
                 (seconds in the time), 40 for JT65 and JT9 - so the time, the report and the WHOLE message
                 go out, without the marker and the country after it. It used to be cut at the first space
                 at or after column 35, which took a long message's last word - often its grid - with it.
                 The window's own marker says whether it was a hint decode ('*', the LoTW hint's degree
                 sign, the cross); and the line is looked up again (recall) - reported as it was live, but
                 no second hearing (phantomdecodes.h). No DecodedText is built: a full window is 10 000 lines. */
              int const eom = DisplayText::lineMarkerColumn (message);
              QString const line = message.left (eom);
              postDecode (false, line
                          , DecodedText::isHintMarker (message.mid (eom, 1))
                            || windowVerdict (message).lowConfidence ());
          }
      }
    }
  statusChanged ();
}

void MainWindow::postDecode (bool is_new, QString const& message, bool lowConfidence)
{
  auto const& decode = message.trimmed ();
  QStringList parts = decode.left (22).split (' ', SkipEmptyParts);
  if (parts.size () >= 5) {
      auto has_seconds = parts[0].size () > 4;
      /* CE3TSK 2026-09-30: a hint or a-priori decode is read where DecodedText reads its marker - column
         47, or 49 when the time carries seconds. This used to test column 47 (23 + 24) whatever the
         time, so for FT8, FT4 and FT2, whose time always has seconds, it met the padding of the
         message field and never flagged a hint decode; the TX background's hint cross was never
         asked at all. lowConfidence: a likely phantom decode (phantomdecodes.h). */
      bool low_confidence = DecodedText::isHintMarker (decode.mid (phantom_decodes::markerColumn (decode), 1)) || lowConfidence;
      m_messageClient->decode (is_new
                               , QTime::fromString (parts[0], has_seconds ? "hhmmss" : "hhmm")
                               , parts[1].toInt ()
                               , parts[2].toFloat (), parts[3].toUInt (), parts[4]
                               /* CE3TSK 2026-09-30: the whole message field - 26 characters, its padding
                                  dropped. It was cut at 23 (mid (x, 23)), the width of an older layout,
                                  as the hint column above was, so a longer message reached the UDP
                                  clients short. replyToUDP matches a returned text on the first 42
                                  characters of the line, which this leaves as they were. */
                               , decode.mid (has_seconds ? 23 : 21, 26).trimmed ()
                               , low_confidence
                               , m_diskData);
  }
}

/* CE3TSK 2026-09-30: the six settings of Settings > Filters > Phantom decodes (phantomdecodes.h), and our base call -
   the both-/P rule never marks a message with it. The where? mark only once cty.dat has been read: an empty
   table makes every call "where?", and every decode would be marked (as countryUnknown below). */
phantom_decodes::Settings MainWindow::phantomDecodeSettings ()
{
  phantom_decodes::Settings s;
  s.gridMark = m_config.phantomDecodeGridMark ();
  s.gridNoAnswer = m_config.phantomDecodeGridNoAnswer ();
  s.roverMark = m_config.phantomDecodeRoverMark ();
  s.roverNoAnswer = m_config.phantomDecodeRoverNoAnswer ();
  s.portableMark = m_config.phantomDecodePortableMark ();
  s.whereMark = m_config.phantomDecodeWhereMark () && (m_contest.running ? m_contestLog : m_logBook).countryData ()->loaded ();
  s.ownCall = m_baseCall;
  return s;
}

/* CE3TSK 2026-09-30: cty.dat's entry for a call through the lookup the windows use for the country
   column, so the entity a decode is judged against is the one the operator reads */
QString MainWindow::dxccOf (QString const& call)
{
  QString country;
  (m_contest.running ? m_contestLog : m_logBook).getDXCC (call, country);
  return country;
}

/* CE3TSK 2026-09-30: the verdict of a line read back from a window - the UDP replay, a double click. One place,
   so the two cannot drift apart. It is looked up again (Judge::recall): reported as it was live, never a hearing.
   A window keeps no free-text marker (',' and '.' - the live path never judges free text), so a MARKED line is
   packed to find out (DecodedText::isStandardMessage: false only for free text) - built only then, since a
   window holds 10 000 lines. */
phantom_decodes::Verdict MainWindow::windowVerdict (QString const& windowLine)
{
  // the line as the window shows it: the message, then the window's marker and the country - cut at the
  // marker; the SNR, its second field, serves the portable rule
  int const eom = DisplayText::lineMarkerColumn (windowLine);
  QString const line = windowLine.left (eom);
  int const snr = line.section (' ', 1, 1, QString::SectionSkipEmpty).toInt ();
  auto const v = m_phantomDecodes.recall (phantom_decodes::messageField (line), m_freqNominal, phantomDecodeSettings ()
                                        , [this] (QString const& call) {return dxccOf (call);}, snr);
  if (v.marked ())
    {
      DecodedText d {line};
      if (!d.isStandardMessage ()) return phantom_decodes::Verdict {};
    }
  return v;
}

/* CE3TSK 2026-09-30: a sender cty.dat cannot place (phantom_decodes::unknownCountry) - but only once cty.dat has been
   read: an empty table would make every call unknown, and not one spot would go out */
bool MainWindow::countryUnknown (QString const& call)
{
  return (m_contest.running ? m_contestLog : m_logBook).countryData ()->loaded ()
    && phantom_decodes::unknownCountry (call, [this] (QString const& c) {return dxccOf (c);});
}

void MainWindow::postWSPRDecode (bool is_new, QStringList parts)
{
  if (parts.size () < 8) parts.insert (6, "");

  m_messageClient->WSPR_decode (is_new, QTime::fromString (parts[0], "hhmm"), parts[1].toInt ()
                                , parts[2].toFloat (), Radio::frequency (parts[3].toFloat (), 6)
                                , parts[4].toInt (), parts[5], parts[6], parts[7].toInt (), m_diskData);
}

void MainWindow::networkError (QString const& e)
{
  if (JTDXMessageBox::Retry == JTDXMessageBox::warning_message (this, "", tr ("Network Error")
                                                  , tr ("Error: %1\nUDP server %2:%3")
                                                  .arg (e)
                                                  .arg (m_config.udp_server_name ())
                                                  .arg (m_config.udp_server_port ())
                                                  , "", JTDXMessageBox::Cancel | JTDXMessageBox::Retry, JTDXMessageBox::Cancel))
    {
      // retry server lookup
      m_messageClient->set_server (m_config.udp_server_name ());
    }
}

void MainWindow::p1ReadFromStdout()                        //p1readFromStdout
{
  while(p1.canReadLine()) {
    QString t = QString(p1.readLine());
    if(ui->cbNoOwnCall->isChecked()) {
      if(t.contains(" " + m_config.my_callsign() + " ")) continue;
      if(t.contains(" <" + m_config.my_callsign() + "> ")) continue;
    }
    QString t1;
    if(t.indexOf("<DecodeFinished>") >= 0) {
      m_bDecoded = m_nWSPRdecodes > 0;
      if(!m_diskData) {
        WSPR_history(m_dialFreqRxWSPR, m_nWSPRdecodes);
        if(m_nWSPRdecodes==0 and ui->band_hopping_group_box->isChecked()) {
          t = " Receiving " + m_mode + " ----------------------- " +
              m_config.bands ()->find (m_dialFreqRxWSPR);
          t=WSPR_hhmm(-60) + ' ' + t.rightJustified (66, '-');
          ui->decodedTextBrowser->appendText(t,Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle),0," ",Radio::convert_dark("#000000",m_useDarkStyle));
        }
        killFileTimer.start (int(750.0*m_TRperiod)); //Kill 3/4 period from now
      }
      m_nWSPRdecodes=0;
      ui->DecodeButton->setChecked (false);
      if(m_uploadSpots
         && m_config.is_transceiver_online ()) { // need working rig control
#if QT_VERSION >= QT_VERSION_CHECK (5, 15, 0)
        uploadTimer.start(QRandomGenerator::global ()->bounded (0, 20000)); // Upload delay
#else
        uploadTimer.start(20000 * qrand()/((double)RAND_MAX + 1.0)); // Upload delay
#endif
      } else {
        QFile f(QDir::toNativeSeparators(m_dataDir.absolutePath()) + "/wspr_spots.txt");
        if(f.exists()) f.remove();
      }
      m_RxLog=0;
      m_startAnother=m_loopall;
      m_blankLine=true;
      m_decoderBusy = false;
      statusUpdate ();
    } else {

      int n=t.length();
      t=t.left(n-2) + "                                                  ";
      t.remove(QRegularExpression("\\s+$"));
      QStringList rxFields = t.split(QRegularExpression("\\s+"));
      QString rxLine;
      QString grid="";
      if ( rxFields.count() == 8 ) {
          rxLine = QString("%1 %2 %3 %4 %5   %6  %7  %8")
                  .arg(rxFields.at(0), 4)
                  .arg(rxFields.at(1), 4)
                  .arg(rxFields.at(2), 5)
                  .arg(rxFields.at(3), 11)
                  .arg(rxFields.at(4), 4)
                  .arg(rxFields.at(5).leftJustified (12))
                  .arg(rxFields.at(6), -6)
                  .arg(rxFields.at(7), 3);
          postWSPRDecode (true, rxFields);
          grid = rxFields.at(6);
      } else if ( rxFields.count() == 7 ) { // Type 2 message
          rxLine = QString("%1 %2 %3 %4 %5   %6  %7  %8")
                  .arg(rxFields.at(0), 4)
                  .arg(rxFields.at(1), 4)
                  .arg(rxFields.at(2), 5)
                  .arg(rxFields.at(3), 11)
                  .arg(rxFields.at(4), 4)
                  .arg(rxFields.at(5).leftJustified (12))
                  .arg("", -6)
                  .arg(rxFields.at(6), 3);
          postWSPRDecode (true, rxFields);
      } else {
          rxLine = t;
      }
      if(!grid.isEmpty ()) {
        double utch=0.0;
        int nAz=0,nEl=0,nDmiles=0,nDkm=0,nHotAz,nHotABetter;
        if (!grid.isEmpty() && !m_config.my_grid ().isEmpty())
          azdist_(const_cast <char *> ((m_config.my_grid () + "        ").left (8).toLatin1().constData()),
                const_cast <char *> ((grid + "        ").left (8).toLatin1().constData()),&utch,
                &nAz,&nEl,&nDmiles,&nDkm,&nHotAz,&nHotABetter,8,8);
        if(m_config.miles()) {
          t1 = QString::asprintf("%7d",nDmiles);
        } else {
          t1 = QString::asprintf("%7d",nDkm);
        }
        rxLine += t1;
      }

      if (m_config.insert_blank () && m_blankLine) {
        QString band;
        Frequency f=1000000.0*rxFields.at(3).toDouble()+0.5;
        band = ' ' + m_config.bands ()->find (f);
        ui->decodedTextBrowser->appendText(band.rightJustified (71, '-'),Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle),0," ",Radio::convert_dark("#000000",m_useDarkStyle));
        m_blankLine = false;
      }
      m_nWSPRdecodes += 1;
      ui->decodedTextBrowser->appendText(rxLine,Radio::convert_dark("#ffffff",m_useDarkStyle),Radio::convert_dark("#000000",m_useDarkStyle),0," ",Radio::convert_dark("#000000",m_useDarkStyle));
    }
  }
}

QString MainWindow::WSPR_hhmm(int n)
{
  QDateTime t=m_jtdxtime->currentDateTimeUtc2().addSecs(n);
  int m=t.toString("hhmm").toInt()/2;
  QString t1;
  t1 = QString::asprintf("%04d",2*m);
  return t1;
}

void MainWindow::WSPR_history(Frequency dialFreq, int ndecodes)
{
  QDateTime t=m_jtdxtime->currentDateTimeUtc2().addSecs(-60);
  QString t1=t.toString("yyMMdd");
  QString t2=WSPR_hhmm(-60);
  QString t3;
  t3 = QString::asprintf("%13.6f",0.000001*dialFreq);
  if(ndecodes<0) {
    t1=t1 + " " + t2 + t3 + "  T";
  } else {
    QString t4;
    t4 = QString::asprintf("%4d",ndecodes);
    t1=t1 + " " + t2 + t3 + "  R" + t4;
  }
  QFile f {m_dataDir.absoluteFilePath ("WSPR_history.txt")};
  if (f.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Append)) {
    QTextStream out(&f);
    out << t1 <<
#if QT_VERSION < QT_VERSION_CHECK(5, 15, 0)
                 endl;
#else
                 Qt::endl;
#endif

    f.close();
  } else {
    JTDXMessageBox::warning_message (this, "", tr ("File Error")
                                 , tr ("Cannot open \"%1\" for append: %2")
                                 .arg (f.fileName ()).arg (f.errorString ()));
  }
}

void MainWindow::uploadSpots()
{
  // do not spot replays or if rig control not working
  if(m_diskData || !m_config.is_transceiver_online ()) return;
  if(m_uploading) {
    qDebug() << "Previous upload has not completed, spots were lost";
    wsprNet->abortOutstandingRequests ();
    m_uploading = false;
  }
  QString rfreq = QString("%1").arg(0.000001*(m_dialFreqRxWSPR + 1500), 0, 'f', 6);
  QString tfreq = QString("%1").arg(0.000001*(m_dialFreqRxWSPR +
                        ui->TxFreqSpinBox->value()), 0, 'f', 6);
  wsprNet->upload(m_config.my_callsign(), m_config.my_grid(), rfreq, tfreq,
                  m_mode, QString::number(ui->enableTxButton->isChecked() ? m_pctx : 0),
                  QString::number(m_dBm), version(),
                  QDir::toNativeSeparators(m_dataDir.absolutePath()) + "/wspr_spots.txt");
  m_uploading = true;
}

void MainWindow::uploadResponse(QString response)
{
  if (response == "done") {
    m_uploading=false;
  } else {
    if (response.startsWith ("Upload Failed")) m_uploading=false;
    qDebug () << "WSPRnet.org status:" << response;
  }
}

void MainWindow::on_TxPowerComboBox_currentIndexChanged(const QString &arg1)
{
  int i1=arg1.indexOf(" ");
  m_dBm=arg1.left(i1).toInt();
}

void MainWindow::on_sbTxPercent_valueChanged(int n)
{
  m_pctx=n;
  if(m_pctx>0) {
    ui->pbTxNext->setEnabled(true);
  } else {
    m_txNext=false;
    ui->pbTxNext->setChecked(false);
    ui->pbTxNext->setEnabled(false);
  }
}

void MainWindow::on_cbUploadWSPR_Spots_toggled(bool b)
{
  m_uploadSpots=b;
  if(m_uploadSpots) ui->cbUploadWSPR_Spots->setStyleSheet("");
  if(!m_uploadSpots) ui->cbUploadWSPR_Spots->setStyleSheet(QString("QCheckBox{background: %1}").arg(Radio::convert_dark("#ffff00",m_useDarkStyle)));
}

void MainWindow::on_WSPRfreqSpinBox_valueChanged(int n) { ui->TxFreqSpinBox->setValue(n); }
void MainWindow::on_pbTxNext_clicked(bool b) { m_txNext=b; }

void MainWindow::WSPR_scheduling ()
{
  m_WSPR_tx_next = false;
  if (m_config.is_transceiver_online () // need working rig control for hopping
      && !m_config.is_dummy_rig ()
      && ui->band_hopping_group_box->isChecked ()) {
    auto hop_data = m_WSPR_band_hopping.next_hop (m_enableTx);
    qDebug () << "hop data: period:" << hop_data.period_name_
              << "frequencies index:" << hop_data.frequencies_index_
              << "tune:" << hop_data.tune_required_
              << "tx:" << hop_data.tx_next_;
    m_WSPR_tx_next = hop_data.tx_next_;
    if (hop_data.frequencies_index_ >= 0) { // new band
      ui->bandComboBox->setCurrentIndex (hop_data.frequencies_index_);
      on_bandComboBox_activated (hop_data.frequencies_index_);
      m_cmnd.clear ();
      QString hardware_band; /* CE3TSK: the argument, kept apart from the program path */
      QStringList prefixes {".bat", ".cmd", ".exe", ""};
      for (auto const& prefix : prefixes)
        {
          auto const& path = m_appDir + "/user_hardware" + prefix;
          QFile f {path};
          if (f.exists ()) {
            m_cmnd = QDir::toNativeSeparators (f.fileName ());
            hardware_band = m_config.bands ()->find (m_freqNominal).remove ('m');
          }
        }
      /* CE3TSK: the single string overload of QProcess::start() is deprecated and splits the
         command on whitespace, so an installation path containing a space was either invoked
         with a mangled argument list or not found at all. Pass the program and its argument
         separately, which is also what the deprecation message asks for. */
      if(!m_cmnd.isEmpty ()) p3.start(m_cmnd, QStringList {hardware_band});     // Execute user's hardware controller

      // Produce a short tuneup signal
      m_tuneup = false;
      if (hop_data.tune_required_) {
        m_tuneup = true;
        on_tuneButton_clicked (true);
        tuneATU_Timer.start (2500);
      }
    }
  }
  else {
    m_WSPR_tx_next = m_WSPR_band_hopping.next_is_tx ();
  }
}

void MainWindow::setRig ()
{
  if(m_transmitting && !m_config.tx_QSY_allowed ()) return;
  if ((m_monitoring || m_transmitting) && m_config.transceiver_online ()) {
      if(m_transmitting && m_config.split_mode ()) { Q_EMIT m_config.transceiver_tx_frequency (m_freqTxNominal); }
      else { Q_EMIT m_config.transceiver_frequency (m_freqNominal); }
      Q_EMIT m_config.transceiver_ft4_mode (m_mode == "FT4");
  }
}

void MainWindow::on_the_minute ()
{
  if(minuteTimer.isSingleShot ()) { minuteTimer.setSingleShot (false); minuteTimer.start (60 * 1000); } // run free
  else {
    auto const& ms_error = ms_minute_error (m_jtdxtime);
    // keep drift within +-1s
    if (qAbs (ms_error) > 1000) { minuteTimer.setSingleShot (true); minuteTimer.start (ms_error + 60 * 1000); }
    }
  if(m_config.watchdog () && !m_mode.startsWith ("WSPR")) {
    qint64 deltasec=(m_jtdxtime->currentMSecsSinceEpoch2()/1000) - m_secTxStopped;
    bool update=true;
    if(!m_txwatchdog) {
       if(m_modeTx=="FT8") { if(deltasec > 32) update=false; }
       else if(m_modeTx=="FT4") { if(deltasec > 16) update=false; } //to be checked
       else { if(deltasec > 134) update=false; }
    }
    if (update && (m_idleMinutes < m_config.watchdog ())) { ++m_idleMinutes; update_watchdog_label (); }
  }
  else { txwatchdog (false); }
  //3...4 minutes to stop AP decoding
  if(!m_transmitting && m_mode=="FT8" && (m_jtdxtime->currentMSecsSinceEpoch2()-m_mslastTX) > 120000) m_lapmyc=0;
}

void MainWindow::toggle_skipTx1 ()
{
  if(m_bMyCallStd) {
    if(!ui->skipTx1->isEnabled() && !contestHoldsSkipTx1 ()) { if(!m_houndMode) ui->skipTx1->setEnabled(true); ui->skipGrid->setEnabled(true); }   /* CE3TSK */
  } else {
    if(m_skipTx1) { m_skipTx1=false; ui->skipTx1->setChecked(false); ui->skipGrid->setChecked(false); }
    ui->skipTx1->setEnabled(false); ui->skipGrid->setEnabled(false);
  }
}

void MainWindow::statusUpdate () const
{
  if (!ui) return;
  QChar submode {0};
  m_messageClient->status_update (m_freqNominal, m_mode, m_hisCall,
                                  QString::number (ui->rptSpinBox->value ()),
                                  m_modeTx, ui->enableTxButton->isChecked (),
                                  m_transmitting, m_decoderBusy,
                                  ui->RxFreqSpinBox->value (), ui->TxFreqSpinBox->value (),
                                  m_config.my_callsign (), m_config.my_grid (),
                                  m_hisGrid, m_txwatchdog, submode != QChar::Null ? QString {submode} : QString {},
                                  false, m_txFirst, false);
  /* CE3TSK 2026-11-16 (TODO.md 3.-260, stage 3): the Reception map follows our call, band and mode - told here, where
     every change of them comes by; the same again changes nothing there */
  if (m_receptionMap) m_receptionMap->setStation (m_config.my_callsign (), m_config.bands ()->find (m_freqNominal), m_mode);
}

void MainWindow::childEvent (QChildEvent * e)
{
  if (e->child ()->isWidgetType ())
    {
      switch (e->type ())
        {
        case QEvent::ChildAdded: add_child_to_event_filter (e->child ()); break;
        case QEvent::ChildRemoved: remove_child_from_event_filter (e->child ()); break;
        default: break;
        }
    }
  QMainWindow::childEvent (e);
}

// add widget and any child widgets to our event filter so that we can
// take action on key press and mouse press events anywhere in the main window
void MainWindow::add_child_to_event_filter (QObject * target)
{
  if (target && target->isWidgetType ())
    {
      target->installEventFilter (this);
    }
  auto const& children = target->children ();
  for (auto iter = children.begin (); iter != children.end (); ++iter)
    {
      add_child_to_event_filter (*iter);
    }
}

// recursively remove widget and any child widgets from our event filter
void MainWindow::remove_child_from_event_filter (QObject * target)
{
  auto const& children = target->children ();
  for (auto iter = children.begin (); iter != children.end (); ++iter)
    {
      remove_child_from_event_filter (*iter);
    }
  if (target && target->isWidgetType ())
    {
      target->removeEventFilter (this);
    }
}


void MainWindow::txwatchdog (bool triggered)
{
  auto prior = m_txwatchdog;
  m_txwatchdog = triggered;
  if (triggered)
    {
      m_bTxTime=false;
      if (m_enableTx) enableTx_mode (false);
      setTxStatusColour ("#ff8080");
      tx_status_label->setText (tr("Tx watchdog expired"));
    }
  else
    {
      m_idleMinutes = 0;
      update_watchdog_label ();
    }
  if (prior != triggered) statusUpdate ();
}

void MainWindow::update_watchdog_label ()
{
  if (m_config.watchdog () && !m_mode.startsWith ("WSPR"))
    {
      txwatchdog_label->setText (QString {tr("WD %1m")}.arg (m_config.watchdog () - m_idleMinutes));
      txwatchdog_label->setVisible (true);
    }
  else
    {
      txwatchdog_label->setText (QString {});
      txwatchdog_label->setVisible (false);
    }
}

void MainWindow::on_cbMenus_toggled(bool b)
{
  m_menus=b;
  hideMenus(!b);
  minimumSize().setHeight(422); 
  minimumSize().setWidth(733);
  dynamicButtonsInit();
}

void MainWindow::on_cbShowWanted_toggled(bool b)
{
  m_wantedchkd=b;
  ui->labWantCall->setVisible(b); ui->wantedCall->setVisible(b); ui->labWantCountry->setVisible(b); ui->wantedCountry->setVisible(b);
  ui->labWantPfx->setVisible(b); ui->wantedPrefix->setVisible(b); ui->labWantGrid->setVisible(b); ui->wantedGrid->setVisible(b);
  ui->cbClearCallsign->setVisible(b); ui->cbClearGrid->setVisible(b); dynamicButtonsInit();
}

void MainWindow::on_cbShowSpot_toggled(bool b) 
{
  ui->spotMsgLabel->setVisible(b); ui->spotEditLabel->setVisible(b);  ui->spotLineEdit->setVisible(b); ui->propEditLabel->setVisible(b); ui->propLineEdit->setVisible(b);
}

void MainWindow::dynamicButtonsInit()
{
  /* CE3TSK 2026-10-20: the four are hidden by height because they share the standard layout's column, which a short
     window cannot hold; the alternative has them in its receive and QSO rows, which it keeps at any height - hiding
     them there would leave holes (ALT_LAYOUT_PLAN.md find 4) */
  if (altLayoutShown ()) {
    ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->show();
    return;
  }
  QSize size=this->size();
  int height=size.height();
  if(m_menus) {
    if(!m_wantedchkd) {
      if(height <= 435) { ui->bypassButton->hide(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 435 && height <= 475) { ui->bypassButton->show(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 475 && height <= 500) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 500 && height <= 525) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->hide(); }
      else if(height > 525) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->show(); }
    } else {
      if(height <= 415) { ui->bypassButton->hide(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 415 && height <= 450) { ui->bypassButton->show(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 450 && height <= 485) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
      else if(height > 485 && height <= 520) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->hide(); }
      else if(height > 520) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->show(); }
    }
  } else {
    if(height <= 425) { ui->bypassButton->hide(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
    else if(height > 425 && height <= 450) { ui->bypassButton->show(); ui->singleQSOButton->hide(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
    else if(height > 450 && height <= 475) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->hide(); ui->stopButton->hide(); }
    else if(height > 475 && height <= 500) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->hide(); }
    else if(height > 500) { ui->bypassButton->show(); ui->singleQSOButton->show(); ui->AnsB4Button->show(); ui->stopButton->show(); }
  }
}
