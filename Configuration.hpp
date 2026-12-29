#ifndef CONFIGURATION_HPP_
#define CONFIGURATION_HPP_

#include <QObject>
#include <functional>
#include <vector>
#include <QList>
#include <QFont>

#include "Radio.hpp"
#include "contestrules.h"
#include "IARURegions.hpp"
#include "AudioDevice.hpp"
#include "TransceiverFactory.hpp"
#include "Transceiver.hpp"
#include "JTDXDateTime.h"

#include "pimpl_h.hpp"

class QSettings;
class QWidget;
class QNetworkAccessManager;
class QAudioDeviceInfo;
class QString;
class QDir;
class Bands;
class FrequencyList_v2;
class StationList;
class QStringListModel;
class QHostAddress;
class CountryDat;
namespace cabrillo {struct Contest;}
namespace contest_score {struct Qso; struct Score;}
namespace eqsl {struct Answer;}   // CE3TSK 2026-11-24 (TODO.md 3.-284): eqsl.h

//
// Class Configuration
//
//  Encapsulates the control, access  and, persistence of user defined
//  settings for the wsjtx GUI.  Setting values are accessed through a
//  QDialog window containing concept orientated tab windows.
//
// Responsibilities
//
//  Provides management of  the CAT and PTT  rig interfaces, providing
//  control access  via a minimal generic  set of Qt slots  and status
//  updates via Qt signals.  Internally  the rig control capability is
//  farmed out  to a  separate thread  since many  of the  rig control
//  functions are blocking.
//
//  All user  settings required by  the wsjtx GUI are  exposed through
//  query methods.  Settings only become  visible once they  have been
//  accepted by the user which is  done by clicking the "OK" button on
//  the settings dialog.
//
//  The QSettings instance  passed to the constructor is  used to read
//  and write user settings.
//
//  Pointers to three QAbstractItemModel  objects are provided to give
//  access to amateur band  information, user working frequencies and,
//  user operating  band information.  These porovide  consistent data
//  models that can  be used in GUI lists or  tables or simply queried
//  for user defined bands, default operating frequencies and, station
//  descriptions.
//
class Configuration final
  : public QObject
{
  Q_OBJECT;
  Q_ENUMS (DataMode Type2MsgGen);

public:
  using MODE = Transceiver::MODE;
  using TransceiverState = Transceiver::TransceiverState;
  using Frequency = Radio::Frequency;
  using port_type = quint16;

  enum DataMode {data_mode_none, data_mode_USB, data_mode_data};
  enum Type2MsgGen {type_2_msg_1_full, type_2_msg_3_full, type_2_msg_5_only};

  /* CE3TSK: special operating activity, selected on the Special operating tab. The full
     WSJT-X set is declared so that stored values keep their meaning if more are
     implemented later; NONE, WW_DIGI, ARRL_DIGI, YBDXPI, FT_CHALLENGE, FT4_FIELD_DAY, FT8_160M and DMC_FT8 are offered in the dialog today,
     the rest are shown disabled. Stored as an integer, so do not renumber existing entries. FIELD_DAY is WSJT-X's, the ARRL Field Day;
     FT4_FIELD_DAY is the FT4 Field Day International contest (2026-12-15, TODO.md 3.-392), and FT8_160M the 160m FT8 International contest;
     DMC_FT8 the Digital Modes Club's DMC WW FT8 contest (2026-12-29, TODO.md 3.-445). */
  enum class SpecialOperatingActivity {NONE = 0, NA_VHF = 1, EU_VHF = 2, FIELD_DAY = 3,
                                       RTTY = 4, WW_DIGI = 5, ARRL_DIGI = 6, YBDXPI = 7, FT_CHALLENGE = 8,
                                       FT4_FIELD_DAY = 9, FT8_160M = 10, DMC_FT8 = 11};

  explicit Configuration (QNetworkAccessManager * network_manager, QSettings * settings, QWidget * parent = nullptr);
  ~Configuration ();

  int exec ();
  bool is_active () const;

  QDir temp_dir () const;
  QDir doc_dir () const;
  QDir data_dir () const;

  QAudioDeviceInfo const& audio_input_device () const;
  AudioDevice::Channel audio_input_channel () const;
  QAudioDeviceInfo const& audio_output_device () const;
  AudioDevice::Channel audio_output_channel () const;

  // These query methods should be used after a call to exec() to
  // determine if either the audio input or audio output stream
  // parameters have changed. The respective streams should be
  // re-opened if they return true.
  bool restart_audio_input () const;
  bool restart_audio_output () const;
  bool restart_tci () const;
  QString my_callsign () const;
  QString my_grid () const;
  QString my_grid_full () const;   // CE3TSK 2026-10-14: up to 10, upper case - PSK Reporter's
  QString timeFrom () const;
  QString content () const;
  QString countries () const;
  QString callsigns () const;
  QFont decoded_text_font () const;
  qint32 id_interval () const;
  qint32 ntrials() const;
  qint32 ntrials10() const;
  qint32 ntrialsrxf10() const;
  qint32 npreampass() const;
  qint32 aggressive() const;
  qint32 harmonicsdepth() const;
  qint32 nsingdecatt() const;
  qint32 ntopfreq65() const;
  qint32 nAnswerCQCounter() const;
  qint32 nAnswerInCallCounter() const;
  qint32 nSentRReportCounter() const;
  qint32 nSentRR7373Counter() const;
  double txDelay() const;
  bool fmaskact() const;
  bool answerCQCount() const;
  bool answerInCallCount() const;
  bool sentRReportCount() const;
  bool sentRR7373Count() const;
  bool strictdirCQ() const;
  bool halttxreplyother() const;
  bool wait_and_reply () const;   // CE3TSK 2026-10-21: Wait and Reply (waitreply.h)
  bool check_SWR () const;   // CE3TSK 2026-10-23: Halt Tx when SWR > 2.5 (swrguard.h)
  bool hidefree() const;
  bool hide2ndHash() const;
  bool hideOwnContinent() const;
  bool showcq() const;
  bool showcqrrr73() const;
  bool showcq73() const;
  bool enableContent() const;
  bool enableCountryFilter() const;
  bool enableCallsignFilter() const;
  bool do_snr() const;
  bool do_pwr() const;
  bool rig_power() const;
  bool rig_power_off() const;
  bool rig_ptt_share() const;
  bool tci_audio() const;
  bool id_after_73 () const;
  bool tx_QSY_allowed () const;
  bool spot_to_psk_reporter () const;
  bool spot_to_dxsummit () const;
  bool prevent_spotting_false () const;
  bool filterUDP () const;
  bool send_to_eqsl () const;
  QString eqsl_username () const;
  QString eqsl_passwd () const;
  QString eqsl_nickname () const;
  bool usesched() const;
  QString sched_hh_1 () const;
  QString sched_mm_1 () const;
  QString sched_band_1 () const;
  bool sched_mix_1 () const;
  QString sched_hh_2 () const;
  QString sched_mm_2 () const;
  QString sched_band_2 () const;
  bool sched_mix_2 () const;
  QString sched_hh_3 () const;
  QString sched_mm_3 () const;
  QString sched_band_3 () const;
  bool sched_mix_3 () const;
  QString sched_hh_4 () const;
  QString sched_mm_4 () const;
  QString sched_band_4 () const;
  bool sched_mix_4 () const;
  QString sched_hh_5 () const;
  QString sched_mm_5 () const;
  QString sched_band_5 () const;
  bool sched_mix_5 () const;
  bool monitor_off_at_startup () const;
  bool monitor_last_used () const;
  bool log_as_RTTY () const;
  bool report_in_comments () const;
  bool distance_in_comments () const;
  /* CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md): Settings > Reporting "Fill a missing grid before logging" - a
     QSO that gave no grid gets one before it is logged (gridfill.h), never in a contest; off by default */
  bool fill_missing_grid () const;
  bool prompt_to_log () const;
  bool autolog () const;
  bool insert_blank () const;
  bool useDarkStyle () const;

  /* CE3TSK: switch the dark style from outside the Settings dialog (View > Use dark style). It
     takes effect at once, as accepting Settings with the box changed does, and is saved; the
     dialog's check box shows it the next time it opens. useDarkStyle () tells whether the switch
     happened - a missing style sheet or a -stylesheet file on the command line can refuse it. */
  void set_dark_style (bool dark);
  /* CE3TSK: fit every widget's size limits to its size hint, as setting the application font does.
     At startup the font is set while this object is being built, before the main window's widgets
     and the Wide Graph exist, so MainWindow runs this once more when they do - otherwise a fresh
     start is laid out differently from the same style or font chosen later. */
  void fit_widget_size_limits ();
  bool countryName () const;
  bool countryPrefix () const;
  bool countryNameTranslated () const;   // CE3TSK: DXCC names in the UI language
  bool usStates () const;   // CE3TSK 2026-10-02: a US station's state(s) after its DXCC name or prefix (usstates.h)
  bool callNotif () const;
  /* CE3TSK 2026-11-22 (TODO.md 3.-280): the confirmations files in the data directory the windows read - each source's
     only while it holds what the saved token or key (for Club Log with My Call) fetched */
  QStringList confirmations_files () const;
  bool lotw_direct () const;   // CE3TSK 2026-11-25 (TODO.md 3.-299, LD5): a LoTW login saved - LoTW's own confirmations downloaded
  /* CE3TSK 2026-11-23 (TODO.md 3.-282, QSO_UPLOAD_PLAN.md): a QSO just logged, as one ADIF record, to Club Log and to QRZ.com
     - each only when its box under Reporting is ticked (off by default), with the token and the key of the confirmations */
  void upload_qso (QByteArray const& adif_record);
  /* CE3TSK 2026-11-24 (TODO.md 3.-284, the operator: "keep eQSL's answer and show it like the others"): eQSL's answer
     for a QSO logged (eqsl.h) - on eQSL's line under Reporting and, refused or not sent, in the main window's note */
  // (3.-294) waiting: the QSOs eQSL's queue holds after this answer; next: its next try, when a failure kept the QSO
  void eqsl_answered (QString const& call, eqsl::Answer const& answer, int waiting = 0, QDateTime const& next = QDateTime {});
  void eqsl_kept (bool refused, QString const& call, int waiting);   // (3.-294) a QSO logged, not sent now
  // (3.-295, the review 6, 7) eQSL's queue as it is - QSOs waiting from an earlier run counted at the start; its file unwritten
  void eqsl_waiting (int waiting, bool unsaved);
  /* CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3): QRZ.com's XML data asked for a call's grid - with the XML login saved,
     once a call while it stays (qrzxml.h); the answer comes as qrz_grid () */
  void qrz_grid_lookup (QString const& call);
  bool gridNotif () const;
  bool otherMessagesMarker () const;
  bool RR73Marker () const;
  bool redMarker () const;
  bool blueMarker () const;
  bool hidehintMarker () const;
  bool txtColor () const;
  bool workedStriked () const;
  bool workedUnderlined () const;
  bool workedColor () const;
  bool workedDontShow () const;
  bool newCQZ () const;
  bool newCQZBand () const;
  bool newCQZBandMode () const;
  bool newITUZ () const;
  bool newITUZBand () const;
  bool newITUZBandMode () const;
  bool newDXCC () const;
  bool newState () const;   // CE3TSK 2026-10-03: Worked All States (displaytext.cpp, logbook matchState)
  bool anyNewTierChosen () const;   // CE3TSK 2026-10-03: any new-one tier chosen, zones included (the autoselect)
  bool newDXCCBand () const;
  bool newStateBand () const;
  bool newStateBandMode () const;   // CE3TSK 2026-10-04: Worked All States per mode
  bool newDXCCBandMode () const;
  bool newPx () const;
  bool newPxBand () const;
  bool newPxBandMode () const;
  bool newCall () const;
  bool newCallBand () const;
  bool newCallBandMode () const;
  bool newGrid () const;
  bool newGridBand () const;
  bool newGridBandMode () const;
  /* CE3TSK: the grid highlighting the operator actually chose. While a contest owns those
     settings newGrid() reports the forced value, which would otherwise make the auto
     sequencer behave as if wanted-criteria had been set when the operator set none. */
  bool newGridUserChoice () const;
  SpecialOperatingActivity special_op_id () const;
  contest_rules::Rules contest () const;   /* CE3TSK 2026-11-03: what the contest being run asks of the program, all false when none */
  QString special_op_name () const;   /* CE3TSK: contest name for the log comment, empty when none */
  QString special_op_cq_direction () const;   /* CE3TSK: directional CQ a contest calls with */
  int special_op_points (int distanceKm) const;   /* CE3TSK: QSO points, 0 when no contest */
  bool newPotential() const;
  QString hideContinents() const;
  bool clear_DX () const;
  bool clear_DX_exit () const;
  bool miles () const;
  bool showDistance () const;   // CE3TSK 2026-10-20: the distance after a decode's country, from its grid
  /* CE3TSK 2026-11-21 (TODO.md 3.-280, QSL_CONFIRMATIONS_PLAN.md D9): a LoTW user worked but not LoTW-confirmed counts as
     never worked in every highlight tier that is on, in a colour of its own (on by default; nothing before confirmations
     are downloaded, never in a contest) */
  bool countUnconfirmedAsNew () const;
  bool highlightConfirmed () const;   // CE3TSK 2026-11-22 (TODO.md 3.-280, D12): a worked call LoTW-confirmed in its colour
  bool showAzimuth () const;    //   and the azimuth
  bool scroll () const;
  int watchdog () const;
  int tunetimer () const;
  bool TX_messages () const;
  bool hide_TX_messages () const;
  bool split_mode () const;
  bool split_emulated () const;   // CE3TSK 2026-10-16 (TODO 3.-117): split by "Fake It" (EmulateSplitTransceiver)
  bool decode_at_52s () const;
  bool beepOnMyCall () const;
  bool beepOnNewCQZ () const;
  bool beepOnNewITUZ () const;
  bool beepOnNewDXCC () const;
  bool beepOnNewState () const;
  bool beepOnNewGrid () const;
  bool beepOnNewPx () const;
  bool beepOnNewCall () const;
  bool beepOnFirstMsg () const;
  bool post_decodes () const;
  QString udp_server_name () const;
  port_type udp_server_port () const;
  QString udp2_server_name () const;
  port_type udp2_server_port () const;
  QString tcp_server_name () const;
  port_type tcp_server_port () const;
  bool valid_udp2 () const;
  bool accept_udp_requests () const;
  bool enable_udp1_adif_sending () const;
  bool enable_udp2_broadcast () const;
  bool enable_tcp_connection () const;
  bool write_decoded () const;
  bool write_decoded_debug () const;
  /* CE3TSK 2026-09-30: Settings > Filters > Phantom decodes (phantomdecodes.h) - each "no answer" is
     read only together with its "mark", and all four default to on */
  bool phantomDecodeGridMark () const;
  bool phantomDecodeGridNoAnswer () const;
  bool phantomDecodeRoverMark () const;
  bool phantomDecodeRoverNoAnswer () const;
  bool phantomDecodePortableMark () const;   // no "do not answer" of its own (phantomdecodes.h)
  bool phantomDecodeWhereMark () const;      // nor this one: a call of no country is never picked anyway
  bool udpWindowToFront () const;
  bool udpWindowRestore () const;
  Bands * bands ();
  Bands const * bands () const;
  IARURegions::Region region () const;
  FrequencyList_v2 * frequencies ();
  FrequencyList_v2 * base_frequencies ();   /* CE3TSK: the everyday list, never the contest one */
  FrequencyList_v2 const * frequencies () const;
  StationList * stations ();
  StationList const * stations () const;
  QStringListModel * macros ();
  QStringListModel const * macros () const;
  QDir save_directory () const;
  QString rig_name () const;
  Type2MsgGen type_2_msg_gen () const;
  QColor color_CQ () const;
  QColor color_MyCall () const;
  QColor color_TxMsg () const;
  QColor color_NewCQZ () const;
  QColor color_NewCQZBand () const;
  QColor color_NewITUZ () const;
  QColor color_NewITUZBand () const;
  QColor color_NewDXCC () const;
  QColor color_NewState () const;
  QColor color_NewDXCCBand () const;
  QColor color_NewStateBand () const;
  QColor color_NewCall () const;
  QColor color_Unconfirmed () const;   // CE3TSK 2026-11-21 (TODO.md 3.-280): a LoTW user worked, not LoTW-confirmed
  QColor color_Confirmed () const;     // CE3TSK 2026-11-22 (D12): a worked call LoTW-confirmed in every tier on
  QColor color_NewCallBand () const;
  QColor color_NewPx () const;
  QColor color_NewPxBand () const;
  QColor color_NewGrid () const;
  QColor color_NewGridBand () const;
  QColor color_StandardCall () const;
  QColor color_WorkedCall () const;
  bool pwrBandTxMemory () const;
  bool pwrBandTuneMemory () const;

  // This method queries Port typ.
  TransceiverFactory::Capabilities::PortType current_port_type () const;

  // This method queries if a CAT and PTT connection is operational.
  bool is_transceiver_online () const;

  // Start the rig connection, safe and normal to call when rig is
  // already open.
  bool transceiver_online ();

  // check if a real rig is configured
  bool is_dummy_rig () const;
  bool is_tci () const;
  // Frequency resolution of the rig
  //
  //  0 - 1Hz
  //  1 - 10Hz rounded
  // -1 - 10Hz truncated
  //  2 - 100Hz rounded
  // -2 - 100Hz truncated
  int transceiver_resolution () const;

  // Close down connection to rig.
  void transceiver_offline ();
  void add_callsign_hideFilter (QString);
  void set_jtdxtime (JTDXDateTime*);
  /* CE3TSK 2026-10-04: how Settings looks up a call's DXCC country (LogBook::getDXCC's answer, "" while cty.dat is not
     read) - for the check of the operator's own call and grid (ownstation.h). Unset, nothing is checked. */
  void set_country_lookup (std::function<QString (QString const&)>);
  // Set transceiver frequency in Hertz.
  Q_SLOT void transceiver_frequency (Frequency);

  // Setting a non zero TX frequency means split operation
  // rationalise_mode means ensure TX uses same mode as RX.
  Q_SLOT void transceiver_tx_frequency (Frequency = 0u);

  // Set transceiver mode.
  //
  // Rationalise means ensure TX uses same mode as RX.
  Q_SLOT void transceiver_mode (MODE);

  // Set/unset PTT.
  //
  // Note that this must be called even if VOX PTT is selected since
  // the "Emulate Split" mode requires PTT information to coordinate
  // frequency changes.
  Q_SLOT void transceiver_ptt (bool = true);

  // Set/unset Fast_mode for polling tranceiver for FT4.
  //
  Q_SLOT void transceiver_ft4_mode (bool = false);

  // Set/unset Audio streaming for TCI.
  //
  Q_SLOT void transceiver_audio (bool = false);

  // Set/unset Tune for TCI.
  //
  Q_SLOT void transceiver_tune (bool = false);

  // Set period for TCI audio
  //
  Q_SLOT void transceiver_period (double = 15.0);

  // Set blocksize for TCI audio.
  //
  Q_SLOT void transceiver_blocksize (qint32 = 6912 / 2);

  // Set modulation start TCI audio
  //
  Q_SLOT void transceiver_modulator_start (unsigned = 79, double = 1920.0, double = 1500.0, double = -3.0, bool = true, double = 99., double = 60.0);

  // Set modulation start TCI audio
  //
  Q_SLOT void transceiver_modulator_stop (bool = false);

  // Set spread for TCI audio
  //
  Q_SLOT void transceiver_spread (double = 0.0);

  // Set nsym for TCI audio
  //
  Q_SLOT void transceiver_nsym (int = 79);

  // Set trfrequency for TCI audio
  //
  Q_SLOT void transceiver_trfrequency (double = 1500.0);

  // Set txvolume for TCI audio
  //
  Q_SLOT void transceiver_txvolume (double = 0);

    // Attempt to (re-)synchronise transceiver state.
  //
  // Force signal guarantees either a transceiver_update or a
  // transceiver_failure signal.
  //
  // The enforce_mode_and_split parameter ensures that future
  // transceiver updates have the correct mode and split setting
  // i.e. the transceiver is ready for use.
  Q_SLOT void sync_transceiver (bool force_signal = false, bool enforce_mode_and_split = false);


  //
  // This signal indicates that a font has been selected and accepted
  // for the decoded text.
  //
  Q_SIGNAL void decoded_text_font_changed (QFont);

  //
  // This signal is emitted when the UDP server changes
  //
  Q_SIGNAL void udp_server_changed (QString const& udp_server);
  Q_SIGNAL void udp_server_port_changed (port_type server_port);
  Q_SIGNAL void tcp_server_changed (QString const& tcp_server);
  Q_SIGNAL void tcp_server_port_changed (port_type server_port);

  //
  // CE3TSK: cty.dat or the LoTW user activity file was replaced by a download, so the logbook
  // should read its country data again
  //
  Q_SIGNAL void data_files_updated () const;

  //
  // CE3TSK 2026-11-21 (TODO.md 3.-280): Club Log's confirmed QSOs were downloaded anew (clublog.h); the file is
  // club_log::file_name in the data directory
  //
  Q_SIGNAL void confirmations_updated () const;

  //
  // CE3TSK 2026-11-23 (TODO.md 3.-282, U3): a QSO a site could not take, or a refusal - a short text for the main window's
  // status bar, shown for 10 s (review 1); sent again with each QSO logged while that site is not taking them
  //
  Q_SIGNAL void upload_note (QString const& site, QString const& text) const;
  // (stage 3) QRZ.com's answer for a call: the grid a QSO with it may take (qrzxml.h's grid_of ()), "" when none
  Q_SIGNAL void qrz_grid (QString const& call, QString const& grid) const;
  // (stage 4) Club Log's users file downloaded anew: its small file in the log directory (clublogusers.h) to be read again
  Q_SIGNAL void clublog_users_updated () const;
  // (3.-293) eQSL's member list downloaded: to be read again, and nothing else (no data file of the log's)
  Q_SIGNAL void eqsl_members_updated () const;

  //
  // These signals are emitted and reflect transceiver state changes
  //

  // signals a change in one of the TransceiverState members
  Q_SIGNAL void transceiver_update (Transceiver::TransceiverState const&) const;
  Q_SIGNAL void transceiver_TCIframesWritten (qint64) const;
  Q_SIGNAL void transceiver_TCImodActive (bool) const;

  // Signals a failure of a control rig CAT or PTT connection.
  //
  // A failed rig CAT or PTT connection is fatal and the underlying
  // connections are closed automatically. The connections can be
  // re-established with a call to transceiver_online(true) assuming
  // the fault condition has been rectified or is transient.
  Q_SIGNAL void transceiver_failure (QString const& reason) const;

private:
  class impl;
  pimpl<impl> m_;
};


Q_DECLARE_METATYPE (Configuration::DataMode);
Q_DECLARE_METATYPE (Configuration::Type2MsgGen);

/* CE3TSK: contest scoring, free so that DisplayText can score a decode without holding a
   Configuration pointer - it deliberately copies what it needs in setConfiguration() rather
   than keeping one. Configuration::special_op_points() delegates to contest_points(). */
int contest_points (Configuration::SpecialOperatingActivity, int distanceKm);
/* CE3TSK 2026-12-15 (TODO.md 3.-392): what the rank reads of a QSO's distance - the points where they are small (every contest before
   these two), a scale of its own where a point is a kilometre (the FT4 Field Day, the 160m FT8): the rank is ContestPointsBase + 2 x this
   (priorities.h), and kilometres would pass every tier, a new square too. (2026-12-29) newMultipliers: how many multipliers the QSO would
   bring, where a contest ranks by them (the DMC WW FT8, up to three: square, country, DMC station) */
int contest_rank_points (Configuration::SpecialOperatingActivity, int distanceKm, int newMultipliers = 0);
/* (2026-12-15) the digits of the largest points the contest gives, the antipodes': the points tag's width */
int contest_points_digits (Configuration::SpecialOperatingActivity);
/* CE3TSK 2026-11-03: the row of contestrules.h for an activity */
contest_rules::Rules contest_rules_of (Configuration::SpecialOperatingActivity);
/* CE3TSK 2026-11-05 (TODO.md 3.-235): the contests the program offers; what each one's Cabrillo file says (contestcabrillo.h); and a
   contest log's score, one sum for the status bar and the file's CLAIMED-SCORE: contest mode may be off when the file is written. */
std::vector<Configuration::SpecialOperatingActivity> contests_offered ();
cabrillo::Contest contest_cabrillo (Configuration::SpecialOperatingActivity);
contest_score::Score contest_log_score (contest_rules::Rules const&, Configuration::SpecialOperatingActivity, QList<contest_score::Qso> const&
                                         , CountryDat&, QString const& myCall, QString const& myGrid);

/* CE3TSK: the points tag the message window puts in front of the country name while a
   contest runs: " 1p" .. " 7p" (" 8734p" where a point is a kilometre), and " --" of the same width when nothing is scored (no grid
   in the message, so the distance is unknown; in the FT Challenge, which scores a station with
   no grid at 1 point, a line with no call) - the country column stays aligned instead
   of shifting left on those lines, and the dash says "not scored" at a glance. Only meaningful during a contest; the caller
   decides whether to add it at all. */
QString contest_points_tag (int points, int digits = 1);   /* digits: what the contest's largest score takes, so its column stays straight */

/* Great circle km between two grids, or -1 when it cannot be known. -1 rather than 0
   because 0 km is a real answer, a station in our own square, and scores a point.
   fourCharOnly cuts both grids to the 4 characters a contest actually exchanges. */
int grid_distance_km (QString const& myGrid, QString const& hisGrid, bool fourCharOnly);

/* CE3TSK 2026-10-20: the distance - km and miles - and the azimuth from my grid to his, by the same grid_distances ()
   (azdist) as the score's grid_distance_km (); false when either grid is missing (distancefield.h: the field after a
   decode's country). The DX panel calls azdist itself, on the same grids. */
bool grid_distance_azimuth (QString const& myGrid, QString const& hisGrid, bool fourCharOnly, int& km, int& miles, int& azimuth);

/* CE3TSK 2026-10-05: the same distance as the DX panel shows it - "1234 km", or "767 mi" with miles chosen - for the
   log's comment when the grid logged is not the box's (MainWindow::on_logQSOButton_clicked); "" when unknown. */
QString grid_distance_text (QString const& myGrid, QString const& hisGrid, bool fourCharOnly, bool miles);

/* The grid as a contest sees it. One definition, so the DX panel and the per decode scoring
   cannot drift apart. */
QString contest_grid (QString const& grid, bool fourCharOnly);

/* CE3TSK: the separate log a contest keeps, named by this slug ("ww-digi"; empty when no contest). The file is a session's
   (contestsession.h, TODO.md 3.-253): wsjtx_ww-digi-2026-10-17_log.adi, chosen and kept by MainWindow. */
QString contest_log_slug (Configuration::SpecialOperatingActivity);

#if !defined (QT_NO_DEBUG_STREAM)
ENUM_QDEBUG_OPS_DECL (Configuration, DataMode);
ENUM_QDEBUG_OPS_DECL (Configuration, Type2MsgGen);
#endif

ENUM_QDATASTREAM_OPS_DECL (Configuration, DataMode);
ENUM_QDATASTREAM_OPS_DECL (Configuration, Type2MsgGen);

ENUM_CONVERSION_OPS_DECL (Configuration, DataMode);
ENUM_CONVERSION_OPS_DECL (Configuration, Type2MsgGen);

#endif
