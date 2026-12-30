#include "Configuration.hpp"

//
// Read me!
//
// This file defines a configuration dialog with the user. The general
// strategy is to expose agreed  configuration parameters via a custom
// interface (See  Configuration.hpp). The state exposed  through this
// public   interface  reflects   stored  or   derived  data   in  the
// Configuration::impl object.   The Configuration::impl  structure is
// an implementation of the PIMPL (a.k.a.  Cheshire Cat or compilation
// firewall) implementation hiding idiom that allows internal state to
// be completely removed from the public interface.
//
// There  is a  secondary level  of parameter  storage which  reflects
// current settings UI  state, these parameters are not  copied to the
// state   store  that   the  public   interface  exposes   until  the
// Configuration:impl::accept() operation is  successful. The accept()
// operation is  tied to the settings  OK button. The normal  and most
// convenient place to store this intermediate settings UI state is in
// the data models of the UI  controls, if that is not convenient then
// separate member variables  must be used to store that  state. It is
// important for the user experience that no publicly visible settings
// are changed  while the  settings UI are  changed i.e.  all settings
// changes   must    be   deferred   until   the    "OK"   button   is
// clicked. Conversely, all changes must  be discarded if the settings
// UI "Cancel" button is clicked.
//
// There is  a complication related  to the radio interface  since the
// this module offers  the facility to test the  radio interface. This
// test means  that the  public visibility to  the radio  being tested
// must be  changed.  To  maintain the  illusion of  deferring changes
// until they  are accepted, the  original radio related  settings are
// stored upon showing  the UI and restored if the  UI is dismissed by
// canceling.
//
// It  should be  noted that  the  settings UI  lives as  long as  the
// application client that uses it does. It is simply shown and hidden
// as it  is needed rather than  creating it on demand.  This strategy
// saves a  lot of  expensive UI  drawing at the  expense of  a little
// storage and  gives a  convenient place  to deliver  settings values
// from.
//
// Here is an overview of the high level flow of this module:
//
// 1)  On  construction the  initial  environment  is initialized  and
// initial   values  for   settings  are   read  from   the  QSettings
// database. At  this point  default values for  any new  settings are
// established by  providing a  default value  to the  QSettings value
// queries. This should be the only place where a hard coded value for
// a   settings  item   is   defined.   Any   remaining  one-time   UI
// initialization is also done. At the end of the constructor a method
// initialize_models()  is called  to  load the  UI  with the  current
// settings values.
//
// 2) When the settings UI is displayed by a client calling the exec()
// operation, only temporary state need be stored as the UI state will
// already mirror the publicly visible settings state.
//
// 3) As  the user makes  changes to  the settings UI  only validation
// need be  carried out since the  UI control data models  are used as
// the temporary store of unconfirmed settings.  As some settings will
// depend  on each  other a  validate() operation  is available,  this
// operation implements a check of any complex multi-field values.
//
// 4) If the  user discards the settings changes by  dismissing the UI
// with the  "Cancel" button;  the reject()  operation is  called. The
// reject() operation calls initialize_models()  which will revert all
// the  UI visible  state  to  the values  as  at  the initial  exec()
// operation.  No   changes  are  moved   into  the  data   fields  in
// Configuration::impl that  reflect the  settings state  published by
// the public interface (Configuration.hpp).
//
// 5) If  the user accepts the  settings changes by dismissing  the UI
// with the "OK" button; the  accept() operation is called which calls
// the validate() operation  again and, if it passes,  the fields that
// are used  to deliver  the settings  state are  updated from  the UI
// control models  or other temporary  state variables. At the  end of
// the accept()  operation, just  before hiding  the UI  and returning
// control to the caller; the new  settings values are stored into the
// settings database by a call to the write_settings() operation, thus
// ensuring that  settings changes are  saved even if  the application
// crashes or is subsequently killed.
//
// 6)  On  destruction,  which   only  happens  when  the  application
// terminates,  the settings  are saved  to the  settings database  by
// calling the  write_settings() operation. This is  largely redundant
// but is still done to save the default values of any new settings on
// an initial run.
//
// To add a new setting:
//
// 1) Update the UI with the new widget to view and change the value.
//
// 2)  Add  a member  to  Configuration::impl  to store  the  accepted
// setting state. If the setting state is dynamic; add a new signal to
// broadcast the setting value.
//
// 3) Add a  query method to the  public interface (Configuration.hpp)
// to access the  new setting value. If the settings  is dynamic; this
// step  is optional  since  value  changes will  be  broadcast via  a
// signal.
//
// 4) Add a forwarding operation to implement the new query (3) above.
//
// 5)  Add a  settings read  call to  read_settings() with  a sensible
// default value. If  the setting value is dynamic, add  a signal emit
// call to broadcast the setting value change.
//
// 6) Add  code to  initialize_models() to  load the  widget control's
// data model with the current value.
//
// 7) If there is no convenient data model field, add a data member to
// store the proposed new value. Ensure  this member has a valid value
// on exit from read_settings().
//
// 8)  Add  any  required  inter-field validation  to  the  validate()
// operation.
//
// 9) Add code to the accept()  operation to extract the setting value
// from  the  widget   control  data  model  and  load   it  into  the
// Configuration::impl  member  that  reflects  the  publicly  visible
// setting state. If  the setting value is dynamic; add  a signal emit
// call to broadcast any changed state of the setting.
//
// 10) Add  a settings  write call  to save the  setting value  to the
// settings database.
//

#include <vector>
#include <QMap>
#include <QSortFilterProxyModel>
#include <QPainter>
#include <stdexcept>

/* CE3TSK: the Fortran geodesic used by grid_distance_km(), same routine MainWindow uses so
   the two can never disagree. Stateful and not reentrant - GUI thread only. */
extern "C" {
  void azdist_(char* MyGrid, char* HisGrid, double* utch, int* nAz, int* nEl,
               int* nDmiles, int* nDkm, int* nHotAz, int* nHotABetter,
               fortran_charlen_t, fortran_charlen_t);
}
#include <iterator>
#include <algorithm>
#include <functional>
#include <limits>
#include <cmath>

#include <QApplication>
#include <QAbstractButton>
#include <QMetaType>
#include <QList>
#include <QSettings>
#include <QSignalBlocker>   // (2026-11-24) the sites' boxes greyed by the program, no click
#include <QAudioDeviceInfo>
#include <QAudioInput>
#include <QDialog>
#include <QAction>
#include <QFileDialog>
#include <QFileSystemModel>
#include <QDir>
#include <QTemporaryFile>
#include <QFormLayout>
#include <QString>
#include <QStringList>
#include <QStringListModel>
#include <QLineEdit>
#include <QMessageBox>   /* CE3TSK 2026-10-04 */
#include <QPushButton>
#include <QRegExpValidator>
#include <QIntValidator>
#include <QThread>
#include <QTimer>
#include <QStandardPaths>
#include <QFont>
#include <QFontDialog>
#include <QColorDialog>
#include <QSerialPortInfo>
#include <QScopedPointer>
#include <QDebug>
#include <QtGui>
#include "qt_helpers.hpp"
#include "tooltip_wrap.hpp"   /* CE3TSK */
#include "swatchcontrast.h"   // CE3TSK 2026-11-12 (TODO.md 3.-246)
#include "thread_shutdown.hpp"   /* CE3TSK */
#include "MetaDataRegistry.hpp"
#include "SettingsGroup.hpp"
#include "FrequencyLineEdit.hpp"
#include "FrequencyDeltaLineEdit.hpp"
#include "CandidateKeyFilter.hpp"
#include "ForeignKeyDelegate.hpp"
#include "FrequencyDelegate.hpp"
#include "FrequencyDeltaDelegate.hpp"
#include "Bands.hpp"
#include "IARURegions.hpp"
#include "Modes.hpp"
#include "FrequencyList.hpp"
#include "StationList.hpp"
#include "NetworkServerLookup.hpp"
#include "JTDXMessageBox.hpp"
#include "FileDownload.hpp"            /* CE3TSK */
#include "call3file.h"   // CE3TSK 2026-10-23: CALL3.TXT's download (TODO.md 3.-199)
#include "eqslmembers.h"   // CE3TSK 2026-11-23: eQSL's member list's download (TODO.md 3.-283, stage 2)
#include "loginfile.h"     // CE3TSK 2026-11-24: eQSL's and QRZ.com's XML login, each in a file of its own (TODO.md 3.-283)
#include "qrzxml.h"        // (3.-283, stage 3) QRZ.com's XML data
#include "clublogusers.h"  // (3.-283, stage 4) Club Log's users file
#include <memory>
#include <QFutureWatcher>                   // (3.-283's review 2026-11-24, 4) the users file made on a worker thread
#include <QtConcurrent/QtConcurrentRun>
#include <QSaveFile>
#include <QFileInfo>                       // (3.-286) the member list's age
#include "clublog.h"     // CE3TSK 2026-11-21: Club Log's confirmed QSOs (TODO.md 3.-280)
#include "qrzlogbook.h"   // CE3TSK 2026-11-22: QRZ.com's LoTW confirmations (TODO.md 3.-280)
#include "lotw.h"        // CE3TSK 2026-11-25: LoTW's own confirmations (TODO.md 3.-299)
#include "statuslamp.h"  // CE3TSK 2026-11-25: the Logbooks tab's lamps (TODO.md 3.-300)
#include "tqsl.h"        // CE3TSK 2026-11-25: TQSL signs the QSOs sent to LoTW (TODO.md 3.-303)
#include <QProcess>
#include "qsoupload.h"    // CE3TSK 2026-11-23: the logged QSOs to Club Log and QRZ.com (TODO.md 3.-282)
#include "eqsl.h"         // CE3TSK 2026-11-24: eQSL's answer (TODO.md 3.-284)
#include "logbook/countrydat.h"       /* CE3TSK */
#include "ownstation.h"                /* CE3TSK 2026-10-04 */

#include "pimpl_impl.hpp"
#include "uilimits.h"   // CE3TSK: the .ui size limits against the current font
#include "contestcabrillo.h"   // CE3TSK 2026-11-05
#include "contestpoints.h"     // CE3TSK 2026-11-05: contest_log_score ()
#include "contestprofile.h"   // CE3TSK: JTDX_contest's own notification colours
#include "settingsfit.h"   // CE3TSK 2026-10-19: the dialog on a small screen

#include "ui_Configuration.h"
#include "moc_Configuration.cpp"

namespace
{
  // CE3TSK: on-demand data file updates. The big cty.dat is the variant JTDX bundles (the plain
  // one lacks the exact-callsign entries), and country-files.com serves it over plain http; ARRL
  // serves the LoTW file only over https. The names are the ones LogBook::init reads.
  char const * const cty_url {"http://www.country-files.com/bigcty/cty.dat"};
  char const * const lotw_url {"https://lotw.arrl.org/lotw-user-activity.csv"};
  char const * const cty_file_name {"cty.dat"};
  char const * const lotw_file_name {"lotw-user-activity.csv"};
  // CE3TSK 2026-10-03: the US licence states (licensestates.h), rebuilt from the FCC's file and published by the project
  char const * const license_url {"https://ce3tsk.com/download/us-license-states.txt"};
  char const * const license_file_name {"us-license-states.txt"};
  // CE3TSK 2026-12-29 (TODO.md 3.-445): the Digital Modes Club's members (logbook/dmcmembers.h), kept up to date by the club at this address
  char const * const dmc_url {"https://digitalmodes.club/dmc-members.txt"};
  char const * const dmc_file_name {"dmc-members.txt"};
  char const * const dmc_stations_url {"https://digitalmodes.club/dmc-stations.txt"};   // (2026-12-29, TODO.md 3.-446)
  char const * const dmc_stations_file_name {"dmc-stations.txt"};

  // these undocumented flag values when stored in (Qt::UserRole - 1)
  // of a ComboBox item model index allow the item to be enabled or
  // disabled
  int const combo_box_item_enabled (32 | 1);
  int const combo_box_item_disabled (0);

  QRegExp message_alphabet {"[- @A-Za-z0-9+./?#<>&^]*"};

  // Magic numbers for file validation
  constexpr quint32 qrg_magic {0xadbccbdb};
  constexpr quint32 qrg_version {101}; // M.mm

  /* CE3TSK: the recommended decode colors, one row per notification, light style then
     dark. These are the defaults a fresh profile gets and what the Notifications tab's
     'Recommended colors' button restores. They are not a matter of taste: every text
     color was checked against every background it can appear on, and the worst pair in
     each style clears about 3.3:1 (dark) and 4.5:1 (light). Only CQ, MyCall and
     StandardCall are text colors - TxMsg and WorkedCall are backgrounds, like every
     New* entry. The old values darkened the
     text for the dark style, which is backwards - 'my call' on a new-DXCC row measured
     1.3:1 and was effectively invisible. See UI_DARK_STYLE.md. */
  struct RecommendedColor { char const * key; char const * light; char const * dark; };
  RecommendedColor const recommended_colors[] = {
    {"colorCQ", "#000000", "#e6dcd2"},
    {"colorMyCall", "#850000", "#ff8c8c"},
    {"colorStandardCall", "#3e3e3e", "#9eb3a9"},
    {"colorTxMsg", "#ffff00", "#585800"},
    {"colorWorkedCall", "#00ff00", "#006500"},
    {"colorNewCQZ", "#e79a00", "#804000"},
    {"colorNewCQZBand", "#c3a586", "#6b5035"},
    {"colorNewITUZ", "#95b600", "#435d00"},
    {"colorNewITUZBand", "#c0d0a0", "#4f593b"},
    {"colorNewDXCC", "#ff6fff", "#800080"},
    {"colorNewDXCCBand", "#d792d7", "#813981"},
    /* CE3TSK 2026-10-03: Worked All States, blue - a hue no other row uses; worst text pair 4.78 light, 4.40 dark,
       and 6.45 / 3.52 for the band row */
    {"colorNewState", "#7fb0ff", "#1e3f8a"},
    {"colorNewStateBand", "#b4ccf4", "#3a527a"},
    {"colorNewGrid", "#f88b80", "#005f5f"},
    {"colorNewGridBand", "#80d0d0", "#2a5e5e"},
    {"colorNewPx", "#00c34e", "#006000"},
    {"colorNewPxBand", "#50e090", "#0a6231"},
    {"colorNewCall", "#afaf34", "#595900"},
    {"colorNewCallBand", "#e0e070", "#58581a"},
    /* CE3TSK 2026-11-21 (TODO.md 3.-280, D3): a LoTW user worked but not LoTW-confirmed - violet, a hue no other row uses;
       worst text pair about 4.9:1 light (#3e3e3e... #850000), 4.2:1 dark */
    {"colorUnconfirmed", "#c8a0ff", "#5a2d91"},
    /* CE3TSK 2026-11-22 (TODO.md 3.-280, D12): a worked call LoTW-confirmed in every tier that is on - green, apart from the
       worked row's lime (#00ff00) and the prefix rows' greens: pale light, olive dark */
    {"colorConfirmed", "#bff2b6", "#3a5f0b"},
  };

  QString recommended_color (QString const& key)
  {
    for (auto const& c : recommended_colors)
      {
        if (key == c.key) return c.light;
        if (key == QString {c.key} + "_dark") return c.dark;
      }
    return QString {};
  }

}


//
// Dialog to get a new Frequency item
//
class FrequencyDialog final
  : public QDialog
{
  Q_OBJECT;
public:
  using Item = FrequencyList_v2::Item;

  /* CE3TSK: modes_model widened from Modes* to the base type so a filtered proxy can be
     passed - the contest table offers only FT8 and FT4. Safe because the model is used only
     for setModel() and item() reads the mode back by text through Modes::value(). */
  explicit FrequencyDialog (IARURegions * regions_model, QAbstractItemModel * modes_model, QWidget * parent = nullptr)
    : QDialog {parent}
  {
    setWindowTitle (QApplication::applicationName () + " - " +
                    tr ("Add Frequency"));
    region_combo_box_.setModel (regions_model);
    mode_combo_box_.setModel (modes_model);

    auto form_layout = new QFormLayout ();
    form_layout->addRow (tr ("IARU &Region:"), &region_combo_box_);
    form_layout->addRow (tr ("&Mode:"), &mode_combo_box_);
    form_layout->addRow (tr ("&Frequency (MHz):"), &frequency_line_edit_);

    auto main_layout = new QVBoxLayout (this);
    main_layout->addLayout (form_layout);

    auto button_box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
    button_box->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    button_box->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    main_layout->addWidget (button_box);

    connect (button_box, &QDialogButtonBox::accepted, this, &FrequencyDialog::accept);
    connect (button_box, &QDialogButtonBox::rejected, this, &FrequencyDialog::reject);
  }

  Item item () const
  {
    return {frequency_line_edit_.frequency (), Modes::value (mode_combo_box_.currentText ()), IARURegions::value (region_combo_box_.currentText ()),false};
  }

private:
  QComboBox region_combo_box_;
  QComboBox mode_combo_box_;
  FrequencyLineEdit frequency_line_edit_;
};


//
// Dialog to get a new Station item
//
class StationDialog final
  : public QDialog
{
  Q_OBJECT;
public:
  explicit StationDialog (StationList const * stations, Bands * bands, QWidget * parent = nullptr)
    : QDialog {parent}
    , filtered_bands_ {new CandidateKeyFilter {bands, stations, 0, 0}}
  {
    setWindowTitle (QApplication::applicationName () + " - " + tr ("Add Station"));

    band_.setModel (filtered_bands_.data ());
      
    auto form_layout = new QFormLayout ();
    form_layout->addRow (tr ("&Band:"), &band_);
    form_layout->addRow (tr ("&Offset (MHz):"), &delta_);
    form_layout->addRow (tr ("&Antenna:"), &description_);

    auto main_layout = new QVBoxLayout (this);
    main_layout->addLayout (form_layout);

    auto button_box = new QDialogButtonBox {QDialogButtonBox::Ok | QDialogButtonBox::Cancel};
    button_box->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    button_box->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    main_layout->addWidget (button_box);

    connect (button_box, &QDialogButtonBox::accepted, this, &StationDialog::accept);
    connect (button_box, &QDialogButtonBox::rejected, this, &StationDialog::reject);

    if (delta_.text ().isEmpty ())
      {
        delta_.setText ("0");
      }
  }

  StationList::Station station () const
  {
    return {band_.currentText (), delta_.frequency_delta (), description_.text ()};
  }

  int exec () override
  {
    filtered_bands_->set_active_key ();
    return QDialog::exec ();
  }

private:
  QScopedPointer<CandidateKeyFilter> filtered_bands_;

  QComboBox band_;
  FrequencyDeltaLineEdit delta_;
  QLineEdit description_;
};

class RearrangableMacrosModel
  : public QStringListModel
{
public:
  Qt::ItemFlags flags (QModelIndex const& index) const override
  {
    auto flags = QStringListModel::flags (index);
    if (index.isValid ())
      {
        // disallow drop onto existing items
        flags &= ~Qt::ItemIsDropEnabled;
      }
    return flags;
  }
};


//
// Class MessageItemDelegate
//
//	Item delegate for message entry such as free text message macros.
//
class MessageItemDelegate final
  : public QStyledItemDelegate
{
public:
  explicit MessageItemDelegate (QObject * parent = nullptr)
    : QStyledItemDelegate {parent}
  {
  }

  QWidget * createEditor (QWidget * parent
                          , QStyleOptionViewItem const& /* option*/
                          , QModelIndex const& /* index */
                          ) const override
  {
    auto editor = new QLineEdit {parent};
    editor->setFrame (false);
    editor->setValidator (new QRegExpValidator {message_alphabet, editor});
    return editor;
  }
};

// Internal implementation of the Configuration class.
class Configuration::impl final
  : public QDialog
{
  Q_OBJECT;

public:
  using FrequencyDelta = Radio::FrequencyDelta;
  using port_type = Configuration::port_type;

  explicit impl (Configuration * self, QNetworkAccessManager * network_manager, QSettings * settings, QWidget * parent);
  ~impl ();

  bool have_rig ();

  void transceiver_frequency (Frequency);
  void transceiver_tx_frequency (Frequency);
  void transceiver_mode (MODE);
  void transceiver_ptt (bool);
  void transceiver_ft4_mode (bool);
  void transceiver_audio (bool);
  void transceiver_tune (bool);
  void transceiver_period (double);
  void transceiver_blocksize (qint32);
  void transceiver_modulator_start (unsigned, double, double, double, bool, double, double);
  void transceiver_modulator_stop (bool);
  void transceiver_spread (double);
  void transceiver_nsym (int);
  void transceiver_trfrequency (double);
  void transceiver_txvolume (double);
  void sync_transceiver (bool force_signal);
 
  Q_SLOT int exec () override;
  Q_SLOT void accept () override;
  Q_SLOT void reject () override;
  Q_SLOT void done (int) override;

private:
  typedef QList<QAudioDeviceInfo> AudioDevices;

  void read_settings ();
  void write_settings ();
  void write_own_colors ();   // CE3TSK: the notification colours and the style, see contestprofile.h

  /* CE3TSK: every notification colour - its key, and the live and pending members that hold it.
     read_settings and write_own_colors both go through this one list, so no colour can come from or
     go to the shared stock JTDX key while its neighbours use JTDX_contest's own. NOT through it yet:
     the Recommended colors button (on_pbDefaultColors_clicked) and the accept path (color_X_ =
     next_color_X_) still name all 34 by hand - a colour added here must be added there too. */
  struct ColorSlot { char const * key; QColor impl::* live; QColor impl::* next; };
  static ColorSlot const color_slots[];   // NOT "slots": Qt's moc macro expands it away
  /* CE3TSK 2026-11-04 (TODO.md 3.-233): every contest has a set of its own, which starts at the recommended colours; the members hold
     the set in use. The operator's everyday set stays under the keys it always had and comes back on leaving the contest, so a colour
     edited in a contest stays with that contest. Staged like its frequency list: the dialog shows the set of the activity chosen in
     it, and the one it showed stays staged until OK or Cancel. A contest's keys hold only what differs from the recommended. */
  using ColorSet = QVector<QColor>;   // in the order of color_slots[]
  ColorSet live_colors () const;
  ColorSet staged_colors () const;
  void stage_colors (ColorSet const&);
  void read_contest_colors ();
  void write_contest_colors ();
  void show_colors_of (SpecialOperatingActivity);
  static QString contest_color_key (SpecialOperatingActivity activity, char const * key)
  {
    return contest_profile::own_key (QString {"ContestColors%1/%2"}.arg (int (activity)).arg (key));
  }
  QMap<int, ColorSet> color_sets_;        // committed, by activity: None is the everyday set
  QMap<int, ColorSet> next_color_sets_;   // the dialog's
  SpecialOperatingActivity next_colors_shown_ = SpecialOperatingActivity::NONE;
  QString contest_colors_note_;
  QRadioButton * contest_radio (SpecialOperatingActivity activity) const
  {
    switch (activity)
      {
      case SpecialOperatingActivity::ARRL_DIGI: return ui_->rbSpecialOpARRLDigi;
      case SpecialOperatingActivity::YBDXPI: return ui_->rbSpecialOpYBDXPI;
      case SpecialOperatingActivity::FT_CHALLENGE: return ui_->rbSpecialOpFTChallenge;
      case SpecialOperatingActivity::FT4_FIELD_DAY: return ui_->rbSpecialOpFT4FieldDay;   // CE3TSK 2026-12-15 (TODO.md 3.-392)
      case SpecialOperatingActivity::FT8_160M: return ui_->rbSpecialOpFT8160m;
      case SpecialOperatingActivity::DMC_FT8: return ui_->rbSpecialOpDMCFT8;   // CE3TSK 2026-12-29 (TODO.md 3.-445)
      default: return ui_->rbSpecialOpWWDigi;
      }
  }
  /* CE3TSK 2026-10-04 (review): the six phantom-decode options and the suffixes of their keys - one table for
     read_settings and write_settings, which used to spell the six out three times */
  struct PhantomOption { char const * name; bool impl::* member; QCheckBox * Ui::configuration_dialog::* box; };
  static PhantomOption const phantom_options[];
  /* CE3TSK 2026-10-04: the check of the operator's own call and grid (ownstation.h) */
  std::function<QString (QString const&)> country_lookup_;
  QString call_tooltip_, grid_tooltip_;   // the boxes' own tooltips, before a doubt is added
  own_station::Verdict own_verdict () const;
  QString own_call_doubt (own_station::Verdict const&) const;
  QString own_grid_doubt (own_station::Verdict const&) const;
  void refresh_own_marks ();
  bool own_station_confirmed ();

  bool load_audio_devices (QAudio::Mode, QComboBox *, QAudioDeviceInfo *);
  void update_audio_channels (QComboBox const *, int, QComboBox *, bool);

  void set_application_font (QFont const&);
  void fit_size_limits ();   // CE3TSK

  void initialize_models ();
  /* CE3TSK: force and grey the settings a contest owns */
  void apply_special_op_lock (bool locked);
  /* CE3TSK 2026-10-03 (review item 10): is any "new one" tier on in the open dialog - and the one place the "worked"
     options and their samples are set from it; eight copies did this, and one had lost a tier */
  bool any_tier_staged () const;
  void refresh_worked_options ();
  /* every tier's sample labels from the staged values - overall, and band only under a ticked tier (review 2026-10-03,
     items 3 and 10: the per-slot copies were replaced, and an upgraded profile showed the band samples of an unticked
     new US state); each as three - the main one, "my call", and "other messages" (only with that option) */
  void refresh_samples ();
  void show_samples (QLabel * main, QLabel * mc, QLabel * sc, bool on);
  bool split_mode () const
  {
    return
      (WSJT_RIG_NONE_CAN_SPLIT || !rig_is_dummy_) &&
      (rig_params_.split_mode != TransceiverFactory::split_mode_none);
  }
  void set_cached_mode ();
  bool open_rig (bool force = false);
  //bool set_mode ();
  void close_rig ();
  TransceiverFactory::ParameterPack gather_rig_data ();
  void enumerate_rigs ();
  void select_stored_rig ();   // CE3TSK
  void set_rig_invariants ();
  bool validate ();
  void message_box_critical (QString const& reason, QString const& detail = QString ());
  void fill_port_combo_box (QComboBox *);
  Frequency apply_calibration (Frequency) const;
  Frequency remove_calibration (Frequency) const;

  void delete_frequencies ();
  void load_frequencies ();
  void merge_frequencies ();
  void save_frequencies ();
  void reset_frequencies ();
  void insert_frequency ();
  /* CE3TSK: the contest table's own six. Load, Merge and Reset each filter to FT8 and FT4:
     the mode proxy restricts the cell editor and the insert dialog, but a .qrg file or the
     stock defaults would otherwise put JT65 rows straight into a contest list. */
  void delete_contest_frequencies ();
  void insert_contest_frequency ();
  void load_contest_frequencies ();
  void save_contest_frequencies ();
  void merge_contest_frequencies ();
  void reset_contest_frequencies ();
  static FrequencyList_v2::FrequencyItems ft_only (FrequencyList_v2::FrequencyItems const&, contest_rules::Rules const&);   // (2026-12-15) the contest's modes
  static FrequencyList_v2::FrequencyItems contest_default_frequencies (SpecialOperatingActivity);
  /* CE3TSK 2026-11-04 (TODO.md 3.-227): each contest keeps its own working frequencies - ARRL Digi has 6 m and another 160 m, and one
     list edited for one contest would be wrong for the next. contest_frequencies_ is the list of the contest running, or of the first
     when none is, and every other committed list waits in contest_lists_; the dialog stages all of them. */
  static QString contest_frequencies_key (SpecialOperatingActivity activity)   // WW Digi keeps the key every earlier version wrote
  {
    return SpecialOperatingActivity::WW_DIGI == activity ? QString {"ContestFrequencies"}
                                                         : QString {"ContestFrequencies%1"}.arg (int (activity));
  }
  static SpecialOperatingActivity listed_contest (SpecialOperatingActivity activity)
  {
    return contest_rules_of (activity).running ? activity : SpecialOperatingActivity::WW_DIGI;
  }
  void show_contest_frequencies (SpecialOperatingActivity);
  QMap<int, FrequencyList_v2::FrequencyItems> contest_lists_;
  QMap<int, FrequencyList_v2::FrequencyItems> next_contest_lists_;
  SpecialOperatingActivity next_contest_shown_ {SpecialOperatingActivity::WW_DIGI};
  void set_contest_default_frequencies ();
  /* CE3TSK 2026-09-22: mark or unmark the selected rows of either table as default (the "*"); the band
     buttons show the default rows, and best_working_frequency() goes by them */
  void mark_default_frequencies (QTableView *, FrequencyList_v2 *, bool);
  FrequencyList_v2::FrequencyItems read_frequencies_file (QString const&);

  void delete_stations ();
  void insert_station ();

  Q_SLOT void on_font_push_button_clicked ();
  Q_SLOT void on_decoded_text_font_push_button_clicked ();
  Q_SLOT void on_PTT_port_combo_box_activated (int);
  Q_SLOT void on_CAT_port_combo_box_activated (int);
  Q_SLOT void on_CAT_serial_baud_combo_box_currentIndexChanged (int);
  Q_SLOT void on_CAT_data_bits_button_group_buttonClicked (int);
  Q_SLOT void on_CAT_stop_bits_button_group_buttonClicked (int);
  Q_SLOT void on_CAT_handshake_button_group_buttonClicked (int);
  Q_SLOT void on_CAT_poll_interval_spin_box_valueChanged (int);
  Q_SLOT void on_split_mode_button_group_buttonClicked (int);
  Q_SLOT void on_test_CAT_push_button_clicked ();
  Q_SLOT void on_test_PTT_push_button_clicked (bool checked);
  Q_SLOT void on_force_DTR_combo_box_currentIndexChanged (int);
  Q_SLOT void on_force_RTS_combo_box_currentIndexChanged (int);
  Q_SLOT void on_rig_combo_box_currentIndexChanged (int);
  Q_SLOT void on_refresh_push_button_clicked ();
  Q_SLOT void on_tci_audio_check_box_clicked(bool checked);
  Q_SLOT void on_sound_input_combo_box_currentTextChanged (QString const&);
  Q_SLOT void on_sound_output_combo_box_currentTextChanged (QString const&);
  Q_SLOT void on_add_macro_push_button_clicked (bool = false);
  Q_SLOT void on_delete_macro_push_button_clicked (bool = false);
  Q_SLOT void on_PTT_method_button_group_buttonClicked (int);
  Q_SLOT void on_callsign_line_edit_textChanged ();
  Q_SLOT void on_callsign_line_edit_editingFinished ();   // CE3TSK 2026-10-04
  Q_SLOT void on_grid_line_edit_textChanged ();
  Q_SLOT void on_grid_line_edit_editingFinished ();
  Q_SLOT void on_content_line_edit_textChanged(QString const&);
  Q_SLOT void on_countries_line_edit_textChanged(QString const&);
  Q_SLOT void on_callsigns_line_edit_textChanged(QString const&);
  Q_SLOT void on_add_macro_line_edit_editingFinished ();
  Q_SLOT void delete_macro ();
  void delete_selected_macros (QModelIndexList);
  Q_SLOT void on_save_path_select_push_button_clicked (bool);
  Q_SLOT void on_content_reset_push_button_clicked ();
  Q_SLOT void on_countries_clear_push_button_clicked ();
  Q_SLOT void on_callsigns_clear_push_button_clicked ();
  Q_SLOT void handle_transceiver_tciframeswritten (qint64);
  Q_SLOT void handle_transceiver_tci_mod_active (bool);
  Q_SLOT void handle_transceiver_update (TransceiverState const&, unsigned sequence_number);
  Q_SLOT void handle_transceiver_failure (QString const& reason);
  Q_SLOT void on_countryName_check_box_clicked(bool checked);
  Q_SLOT void on_usStates_check_box_clicked (bool checked);   /* CE3TSK 2026-10-02 */
  Q_SLOT void on_cty_download_push_button_clicked (bool);    // CE3TSK: data file updates
  Q_SLOT void on_lotw_download_push_button_clicked (bool);
  Q_SLOT void on_license_download_push_button_clicked (bool);   // CE3TSK 2026-10-03
  Q_SLOT void on_call3_download_push_button_clicked (bool);   // CE3TSK 2026-10-23 (TODO.md 3.-199)
  Q_SLOT void on_eqsl_download_push_button_clicked (bool);    // CE3TSK 2026-11-23 (TODO.md 3.-283, stage 2)
  Q_SLOT void on_dmc_download_push_button_clicked (bool);     // CE3TSK 2026-12-29 (TODO.md 3.-445)
  void start_data_file_download (FileDownload&, char const * url, char const * file_name,
                                 QDate (* version_of) (QByteArray const&), QString const& not_that_file);
  void data_file_download_failed (char const * file_name, FileDownload::Failure, QString const& detail);
  void update_data_file_labels ();
  /* CE3TSK 2026-11-21 (TODO.md 3.-280): Club Log's confirmed QSOs (clublog.h) - at the start and every
     club_log::refresh_hours when a token is there, or on the button */
  Q_SLOT void on_clublog_download_push_button_clicked (bool);
  void start_clublog_download (QString const& token, QString const& call, bool manual);
  bool clublog_token_acceptable ();   // OK's check of the token box (review 2026-11-21: not validate ()'s)
  // the tokens Club Log refused, each by club_log::token_id; inside SettingsGroup "Configuration" (review 2026-11-21)
  bool clublog_refused (QString const& token) const;
  // (2026-11-22) a call Club Log refused with a token (403, 422): by the SHA-256 of both (clublog_key) in the same list
  bool clublog_call_refused (QString const& token, QString const& call) const;
  void clublog_set_call_refused (QString const& token, QString const& call, bool refused);
  void clublog_set_refused (QString const& token, bool refused);
  Q_SLOT void clublog_check_due ();   // a slot: a test asks it by name, as the timers do
  void clublog_finished (bool ok, FileDownload::Failure failure, QString const& detail);
  void update_clublog_label ();
  bool clublog_current () const;   // (2026-11-22) the file is what the saved token and My Call fetched: the windows read it
  QString clublog_token_file () const {return club_log::token_path (settings_->fileName ());}
  /* CE3TSK 2026-11-22 (TODO.md 3.-280): QRZ.com's LoTW confirmations (qrzlogbook.h), added to Club Log's - at the start
     and every qrz_logbook::refresh_hours when a key is there, or on the button */
  Q_SLOT void on_qrz_download_push_button_clicked (bool);
  void start_qrz_download (QString const& key, bool full, bool manual);
  bool qrz_key_acceptable ();   // OK's check of the key box
  bool qrz_refused (QString const& key) const;   // inside SettingsGroup "Configuration", as the next two
  void qrz_set_refused (QString const& key, bool refused);
  bool qrz_full_needed (QString const& key, QDateTime const& now) const;
  Q_SLOT void qrz_check_due ();   // a slot: a test asks it by name, as the timers do
  void qrz_finished (bool ok, FileDownload::Failure failure, QString const& detail);
  void update_qrz_label ();
  bool qrz_current () const;   // the file is what the saved key fetched: the windows read it
  QString qrz_key_file () const {return qrz_logbook::key_path (settings_->fileName ());}
  /* CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's own confirmations (lotw.h), added to Club Log's and QRZ.com's - three
     minutes after the start and every lotw::refresh_hours while a login is saved, or on the button */
  Q_SLOT void on_lotwqsl_download_push_button_clicked (bool);
  void start_lotwqsl_download (QString const& user, QString const& password, bool full, bool manual);
  bool lotwqsl_full_needed (QString const& id, QDateTime const& now) const;   // inside SettingsGroup "Configuration"
  Q_SLOT void lotwqsl_check_due ();   // a slot: a test asks it by name, as the timers do
  void lotwqsl_finished (bool ok, FileDownload::Failure failure, QString const& detail);
  void update_lotwqsl_label ();
  // whose the file is: SHA-256 of the username and the call - never of the password (a changed one is the same account)
  QString lotwqsl_id (QString const& user, QString const& call) const;
  bool lotwqsl_current () const;   // the file is what the saved username and My Call fetched: the windows read it
  QString lotwqsl_login_file () const {return lotw::login_path (settings_->fileName ());}
  /* CE3TSK 2026-11-25 (TODO.md 3.-300): a status line's tooltip - what the line tells and what its lamp's colours mean -
     above the line itself; one for sending, one for the LoTW confirmations, each naming its site */
  QString send_tip (QString const& site) const;
  QString download_tip (QString const& site) const;
  // CE3TSK 2026-11-24 (TODO.md 3.-283): eQSL's login - username, password, QTH nickname - beside the settings file, never in it
  QString eqsl_login_file () const {return login_file::path (settings_->fileName (), "eqsl.login");}
  // (stage 3) QRZ.com's XML login - username, password - the same way (not the API key, which is the logbook's)
  QString qrz_xml_login_file () const {return login_file::path (settings_->fileName (), "qrz_xml.login");}
  void update_qrz_xml_label ();
  // (stage 4) Club Log's users file: weekly with the token while the fill is on (clublogusers.h)
  void clublog_users_check_due ();
  // (3.-286) eQSL's member list fetched by itself while the fill is ticked: when it is missing, then weekly
  void eqsl_members_check_due ();
  void start_eqsl_members_download (bool automatic);
  QString data_file_failure (FileDownload::Failure failure, QString const& detail) const;   // a failed download's reason, worded
  void clublog_users_finished (bool ok, int http_status, QString const& detail);   // (review) the status, 0 for none
  void update_clublog_users_label ();
  /* CE3TSK 2026-11-23 (TODO.md 3.-282, QSO_UPLOAD_PLAN.md): the logged QSOs to Club Log and QRZ.com with the token and key
     above, off by default. Club Log's refusals are the downloads' (the same token, the same call); QRZ.com's AUTH on INSERT
     is the upload's alone - the same key may still FETCH */
  void configure_uploads ();   // the credentials, the boxes, the refusals and a Retry-After on record into the uploaders
  bool qrz_upload_refused (QString const& key) const;   // inside SettingsGroup "Configuration"
  void qrz_set_upload_refused (QString const& key, bool refused);
  void upload_done (qso_upload::Site site, qso_upload::Result const& result, QString const& call, int waiting);
  void upload_refused (qso_upload::Site site, qso_upload::Result const& result, QString const& station_call, QString const& call);
  void upload_delayed (qso_upload::Site site, qso_upload::Result const& result, QString const& call, QDateTime const& next, int waiting);
  void upload_kept (qso_upload::Site site, bool refused, QString const& call);   // (review) a QSO logged, not sent now
  void update_upload_labels ();
  // (3.-284) eQSL's answer for a QSO logged, and its line - shown, as the others', only when there is something to report
  void eqsl_answered (QString const& call, eqsl::Answer const& answer, int waiting, QDateTime const& next);
  void eqsl_kept (bool refused, QString const& call, int waiting);
  void eqsl_waiting (int waiting, bool unsaved);
  void kept_note (QString const& name, bool refused, QString const& call);   // (3.-295) a QSO kept: the note, every site's
  void update_eqsl_upload_label ();
  void grey_upload_boxes (bool opening);   // (2026-11-24) Club Log's and QRZ.com's "Send logged QSOs" greyed without a token or key
  /* CE3TSK 2026-11-25 (TODO.md 3.-303, LOTW_PLAN.md section 5): the logged QSOs to LoTW, signed by TQSL - the program
     found by itself or chosen with Browse, the Station Location from TQSL's own file; its line, handlers and Test as the
     others' (their texts where the same words fit) */
  void configure_lotw_upload ();   // the saved choices into the uploader
  void refresh_tqsl_rows (bool opening);   // the program in use, the Station Locations, the box greyed without either
  void update_lotw_upload_label ();
  void lotw_upload_done (qso_upload::Result const& result, QString const& call);
  void lotw_upload_refused (qso_upload::Result const& result, QString const& call);
  void lotw_upload_delayed (qso_upload::Result const& result, QString const& call, QDateTime const& next);
  Q_SLOT void on_tqsl_browse_push_button_clicked (bool);
  Q_SLOT void tqsl_choose (QString const& path);   // a slot: a test chooses by name (Browse's file window)
  Q_SLOT void on_tqsl_test_push_button_clicked (bool);
  void tqsl_tested (bool started, QByteArray const& output, int exit_code = 0, bool crashed = false);   // (3.-306) how it ended
  /* CE3TSK 2026-11-28 (TODO.md 3.-305): the Test button coloured by the last Test of the program shown (statuslamp.h) - green
     TQSL answered and has a Station Location, orange it answered but has none, red it could not be started or gave no answer,
     grey none yet, one running or another program since; its tooltip what the colours mean and that Test's words */
  void show_tqsl_test ();
  QString tqsl_test_text () const;   // the last Test's words, and what is missing when TQSL has no Station Location
  // (3.-305, the review) what TQSL lacks to sign with the Station Location chosen - none at all, or not that one; "": nothing
  QString tqsl_station_missing () const;
  status_lamp::State tqsl_test_state () const;   // (3.-306) the Test's colour, one place: the button's and the box's kind
  QString tqsl_elevated_text () const;           // (3.-306) this program as Administrator: what TQSL does then, what to do
  Q_SLOT void on_callNotif_check_box_clicked(bool checked);
  Q_SLOT void on_otherMessagesMarker_check_box_clicked(bool checked);
  Q_SLOT void on_RR73_marker_check_box_clicked(bool checked);
  Q_SLOT void on_redMarker_check_box_clicked(bool checked);
  Q_SLOT void on_ShowCQ_check_box_clicked(bool checked);
  Q_SLOT void on_ShowCQRRR73_check_box_clicked(bool checked);
  Q_SLOT void on_ShowCQ73_check_box_clicked(bool checked);
  Q_SLOT void on_prompt_to_log_check_box_clicked(bool checked);
  Q_SLOT void on_autolog_check_box_clicked(bool checked);
  Q_SLOT void on_write_decoded_check_box_clicked(bool checked);
  Q_SLOT void on_write_decoded_debug_check_box_clicked(bool checked);
  Q_SLOT void on_phantomDecodeGridMark_check_box_toggled (bool checked);    /* CE3TSK */
  Q_SLOT void on_output_power_check_box_toggled (bool checked);   /* CE3TSK 2026-10-23: the SWR halt with it */
  Q_SLOT void on_phantomDecodeRoverMark_check_box_toggled (bool checked);   /* CE3TSK */
  Q_SLOT void on_txtColor_check_box_clicked(bool checked);
  Q_SLOT void on_workedStriked_check_box_clicked(bool checked);
  Q_SLOT void on_workedUnderlined_check_box_clicked(bool checked);
  Q_SLOT void on_workedColor_check_box_clicked(bool checked);
  Q_SLOT void on_workedDontShow_check_box_clicked(bool checked);
  Q_SLOT void on_rbSpecialOpNone_toggled(bool checked);   /* CE3TSK */
  Q_SLOT void on_rbSpecialOpWWDigi_toggled(bool checked); /* CE3TSK */
  Q_SLOT void on_rbSpecialOpARRLDigi_toggled(bool checked); /* CE3TSK 2026-11-04 */
  Q_SLOT void on_rbSpecialOpYBDXPI_toggled(bool checked);   /* CE3TSK 2026-11-04 */
  Q_SLOT void on_rbSpecialOpFTChallenge_toggled(bool checked);   /* CE3TSK 2026-11-07 */
  Q_SLOT void on_rbSpecialOpFT4FieldDay_toggled(bool checked);   /* CE3TSK 2026-12-15 (TODO.md 3.-392) */
  Q_SLOT void on_rbSpecialOpFT8160m_toggled(bool checked);
  Q_SLOT void on_rbSpecialOpDMCFT8_toggled(bool checked);   /* CE3TSK 2026-12-29 (TODO.md 3.-445) */
  Q_SLOT void on_newPotential_check_box_clicked(bool checked);

  Q_SLOT void on_eqsluser_edit_textEdited(const QString &arg1);
  Q_SLOT void on_eqslpasswd_edit_textEdited(const QString &arg1);
  Q_SLOT void on_eqslnick_edit_textEdited(const QString &arg1);

  Q_SLOT void on_pbCQmsg_clicked();
  Q_SLOT void on_pbMyCall_clicked();
  Q_SLOT void on_pbTxMsg_clicked();
  Q_SLOT void on_pbDefaultColors_clicked();
  Q_SLOT void on_pbNewCQZ_clicked();
  Q_SLOT void on_pbNewCQZBand_clicked();
  Q_SLOT void on_pbNewITUZ_clicked();
  Q_SLOT void on_pbNewITUZBand_clicked();
  Q_SLOT void on_pbNewDXCC_clicked();
  Q_SLOT void on_pbNewState_clicked();
  Q_SLOT void on_pbNewDXCCBand_clicked();
  Q_SLOT void on_pbNewStateBand_clicked();
  Q_SLOT void on_pbNewCall_clicked();
  Q_SLOT void on_count_unconfirmed_check_box_toggled (bool) {refresh_samples ();}   // CE3TSK 2026-11-21
  Q_SLOT void on_highlight_confirmed_check_box_toggled (bool) {refresh_samples ();}   // CE3TSK 2026-11-22 (D12)
  Q_SLOT void on_pbUnconfirmed_clicked();
  Q_SLOT void on_pbConfirmed_clicked();
  Q_SLOT void on_pbNewCallBand_clicked();
  Q_SLOT void on_pbNewPx_clicked();
  Q_SLOT void on_pbNewPxBand_clicked();
  Q_SLOT void on_pbNewGrid_clicked();
  Q_SLOT void on_pbNewGridBand_clicked();
  Q_SLOT void on_pbStandardCall_clicked();
  Q_SLOT void on_pbWorkedCall_clicked();

  Q_SLOT void on_hhComboBox_1_currentIndexChanged (int);
  Q_SLOT void on_mmComboBox_1_currentIndexChanged (int);
  Q_SLOT void on_hhComboBox_2_currentIndexChanged (int);
  Q_SLOT void on_mmComboBox_2_currentIndexChanged (int);
  Q_SLOT void on_hhComboBox_3_currentIndexChanged (int);
  Q_SLOT void on_mmComboBox_3_currentIndexChanged (int);
  Q_SLOT void on_hhComboBox_4_currentIndexChanged (int);
  Q_SLOT void on_mmComboBox_4_currentIndexChanged (int);
  Q_SLOT void on_hhComboBox_5_currentIndexChanged (int);
  Q_SLOT void on_mmComboBox_5_currentIndexChanged (int);
  
  Q_SLOT void on_bandComboBox_1_currentTextChanged (QString const&);
  Q_SLOT void on_bandComboBox_2_currentTextChanged (QString const&);
  Q_SLOT void on_bandComboBox_3_currentTextChanged (QString const&);
  Q_SLOT void on_bandComboBox_4_currentTextChanged (QString const&);
  Q_SLOT void on_bandComboBox_5_currentTextChanged (QString const&);

  // typenames used as arguments must match registered type names :(
  Q_SIGNAL void start_transceiver (unsigned seqeunce_number,JTDXDateTime * jtdxtime) const;
  Q_SIGNAL void set_transceiver (Transceiver::TransceiverState const&,
                                 unsigned sequence_number) const;
  Q_SIGNAL void stop_transceiver () const;

  Configuration * const self_;	// back pointer to public interface

  QThread * transceiver_thread_;
  TransceiverFactory transceiver_factory_;
  QList<QMetaObject::Connection> rig_connections_;

  QScopedPointer<Ui::configuration_dialog> ui_;

  QSettings * settings_;

  /* CE3TSK: null until MainWindow calls set_jtdxtime() (mainwindow.cpp:457). Left
     uninitialised it is a garbage pointer, and the transceiver thread dereferences it in
     PollingTransceiver::do_post_start() - a crash that only shows outside the normal
     startup order, where the assignment always happens first. */
  JTDXDateTime * jtdxtime_ = nullptr;
  
  QDir doc_dir_;
  QDir data_dir_;
  QNetworkAccessManager * network_manager_;   // CE3TSK: data file updates
  FileDownload cty_download_;
  FileDownload lotw_download_;
  FileDownload license_download_;   // CE3TSK 2026-10-03
  FileDownload call3_download_;     // CE3TSK 2026-10-23 (TODO.md 3.-199)
  FileDownload eqsl_download_;      // CE3TSK 2026-11-23 (TODO.md 3.-283, stage 2): eQSL's member list
  FileDownload dmc_download_;       // CE3TSK 2026-12-29 (TODO.md 3.-445): the Digital Modes Club's member list
  FileDownload dmc_stations_download_;   // (3.-446) and its stations, with the same button
  bool eqsl_members_automatic_ {false};   // (3.-286) the last download started is the program's own (set at each start): its failure on the row, no message box
  QString eqsl_members_error_;            // (3.-286) the last automatic download's failure, worded; "" after a good one
  FileDownload clublog_download_;   // CE3TSK 2026-11-21 (TODO.md 3.-280)
  QTimer clublog_timer_;            // looks every half hour whether a download is due
  QString clublog_token_;           // from its own file, never in the ini (clublog.h)
  bool clublog_manual_ {false};     // the button started it: a failure is shown in a box as well
  QDateTime clublog_next_try_;      // after a failure, club_log::next_try (); invalid: whenever one is due
  QString clublog_download_token_;  // the token the running download asks with
  QString clublog_download_call_;   // and the call whose log it asks for
  QString clublog_file_id_;         // (2026-11-22) what fetched the file: token_id (clublog_key (token, call)), ini ClubLogKeyId
  QString clublog_error_;           // the last attempt's failure, worded, for the status line
  club_log::Export clublog_export_; // the download being written: its validator reads it, its transform writes it
  qrz_logbook::Fetch qrz_fetch_;    // CE3TSK 2026-11-22 (TODO.md 3.-280): QRZ.com's, page by page
  QString qrz_key_;                 // from its own file, never in the ini (qrzlogbook.h)
  bool qrz_manual_ {false};         // the button started it: a failure is shown in a box as well
  QDateTime qrz_next_try_;          // after a failure, club_log::next_try (); invalid: whenever one is due
  QString qrz_fetch_key_;           // the key the running download asks with
  QString qrz_error_;               // the last attempt's failure, worded, for the status line
  QString qrz_file_id_;             // what fetched the file: club_log::token_id (key), ini QrzKeyId
  lotw::Download lotwqsl_download_;    // CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's own report
  QString lotwqsl_user_;               // from its own file, never in the ini (lotw.h, loginfile.h)
  QString lotwqsl_password_;
  bool lotwqsl_manual_ {false};        // the button started it: a failure is shown in a box as well
  QDateTime lotwqsl_next_try_;         // after a failure of the saved login's, lotw::retry_hours on (ini LotwNextTry)
  QString lotwqsl_fetch_id_;           // lotwqsl_id () of the running download's username and call
  QString lotwqsl_error_;              // the last attempt's failure, worded, for the status line
  QString lotwqsl_file_id_;            // what fetched the file: lotwqsl_id (), ini LotwKeyId
  qso_upload::Uploader clublog_upload_ {qso_upload::Site::ClubLog};   // CE3TSK 2026-11-23 (TODO.md 3.-282)
  qso_upload::Uploader qrz_upload_ {qso_upload::Site::Qrz};
  qso_upload::Uploader lotw_upload_ {qso_upload::Site::Lotw};   // CE3TSK 2026-11-25 (TODO.md 3.-303): TQSL signs, LoTW takes
  QProcess tqsl_test_;               // (3.-303) the Test button's `tqsl -q -v`
  QTimer tqsl_test_timer_;           // (3.-304) its limit - one timer, restarted at each Test
  bool tqsl_test_killed_ {false};    // (3.-304) the limit stopped it
  QString tqsl_program_;             // (3.-304) the program the rows show - found when they are refreshed, not at each line
  QString lotw_refused_by_ {"TQSL"}; // (3.-304) who refused: TQSL, or LoTW (2) - the kept QSOs' notes name it
  QString tqsl_tested_;              // (3.-305) the program the last Test ran - "": none, one running, or the program changed since
  bool tqsl_test_answered_ {false};  // (3.-305) it answered with its version
  QString tqsl_test_said_;           // (3.-305) its words, as its box said them
  QString tqsl_test_tip_;            // (3.-305) the Test button's own tooltip, the form's
  QStringList tqsl_locations_;       // (3.-305, the review) TQSL's own Station Locations, as the rows read them
  qrz_xml::Lookup qrz_xml_;          // CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3)
  qrz_xml::Login qrz_xml_login_;
  FileDownload clublog_users_download_;   // (stage 4) Club Log's users file: the ZIP as an answer (reply_only)
  // (the review 2026-11-24, 4) the ZIP made the small file on a worker thread - 386 ms with the real file, once a week,
  // held the main thread at whatever moment the download ended; the small file's text, or "" and why not
  QFutureWatcher<QPair<QByteArray, QString>> clublog_users_convert_;
  bool clublog_users_making_ {false};   // from the ZIP's arrival to its end here - not the watcher's isRunning (), false
                                        // before its finished () arrives: an OK between would ask Club Log again
  QString clublog_users_token_;           // the token it was asked with
  QString clublog_users_error_;           // the last download's failure, worded; "" after a good one
  QString clublog_upload_text_;     // the last upload's end, worded, for the status line
  QString qrz_upload_text_;
  // (review) what that text is: an upload's end, a refusal on record (the token, key or call - it goes once the refusal is
  // lifted), or a refusal of this run (the request - it goes at OK, which lifts it)
  enum class UploadText {Event, Recorded, Run};
  UploadText clublog_upload_kind_ {UploadText::Event};
  UploadText qrz_upload_kind_ {UploadText::Event};
  // (review, TODO.md 3.-282 review 3) the last text a QSO's good end - sent or in the log already: nothing to report, the
  // line stays hidden (Reporting no taller than General) and the box's tooltip tells it
  bool clublog_upload_good_ {false};
  bool qrz_upload_good_ {false};
  QString clublog_upload_tip_;      // the boxes' own tooltips, the status after them
  QString qrz_upload_tip_;
  // (3.-284) eQSL's last answer, worded; good: added or there already - nothing to report, the line hidden
  QString eqsl_upload_text_;
  bool eqsl_upload_good_ {true};
  int eqsl_waiting_ {0};   // (3.-294) the QSOs eQSL's queue holds
  bool eqsl_unsaved_ {false};        // (3.-295) its file could not be written
  bool eqsl_refused_login_ {false};  // (3.-295) the line's text is a refused login's: gone at OK, as the others' this-run refusals
  QString eqsl_upload_tip_;
  bool qrz_upload_toggled_ {false}; // the QRZ.com box was clicked since Settings opened: ticked at OK, a refusal is lifted
  bool clublog_upload_toggled_ {false};   // (review) the same for Club Log: another call's refusal is lifted
  bool lotw_upload_on_ {false};     // CE3TSK 2026-11-25 (TODO.md 3.-303): the logged QSOs to LoTW through TQSL - off
  QString tqsl_chosen_;             //   the TQSL program chosen with Browse, saved ("": found by itself)
  QString tqsl_pending_;            //   the same in the open dialog
  QString tqsl_station_;            //   the Station Location TQSL signs with, saved
  QString lotw_upload_text_;        //   the last run's end, worded
  bool lotw_upload_good_ {false};   //   sent, or in LoTW already
  bool lotw_upload_run_ {false};    //   the text is a refusal of this run: gone at OK, which lifts it
  QString lotw_upload_tip_;
  QDir temp_dir_;
  QDir default_save_directory_;
  QDir save_directory_;

  QFont font_ = QGuiApplication::font ();
  QFont next_font_;

  QFont decoded_text_font_;
  QFont next_decoded_text_font_;

  bool restart_sound_input_device_;
  bool restart_sound_output_device_;
  bool restart_tci_device_;

  Type2MsgGen type_2_msg_gen_;

  QStringListModel macros_;
  RearrangableMacrosModel next_macros_;
  QAction * macro_delete_action_;

  Bands bands_;
  IARURegions regions_;
  IARURegions::Region region_;
  Modes modes_;
  FrequencyList_v2 frequencies_;
  FrequencyList_v2 next_frequencies_;
  /* CE3TSK: a contest keeps its own working frequency list, edited on the Contest tab with
     the same table. frequencies() below hands this one out while a contest is selected, so
     everything that asks - the band selector, the validator, best_working_frequency() and
     the band change path - follows without knowing a contest is running. */
  FrequencyList_v2 contest_frequencies_;
  FrequencyList_v2 next_contest_frequencies_;
  StationList stations_;
  StationList next_stations_;
  FrequencyDelta current_offset_;
  FrequencyDelta current_tx_offset_;

  QAction * frequency_delete_action_;
  QAction * frequency_insert_action_;
  QAction * load_frequencies_action_;
  QAction * save_frequencies_action_;
  QAction * merge_frequencies_action_;
  QAction * reset_frequencies_action_;
  QAction * mark_default_frequencies_action_;     // CE3TSK
  QAction * unmark_default_frequencies_action_;   // CE3TSK
  FrequencyDialog * frequency_dialog_;
  /* CE3TSK: the contest table's own actions and dialog. A separate FrequencyDialog is what
     keeps Insert honest - the table delegate alone would restrict editing but not inserting,
     and the dialog carries its own mode selector. */
  QAction * contest_frequency_delete_action_;
  QAction * contest_frequency_insert_action_;
  QAction * contest_load_frequencies_action_;
  QAction * contest_save_frequencies_action_;
  QAction * contest_merge_frequencies_action_;
  QAction * contest_reset_frequencies_action_;
  QAction * contest_mark_default_frequencies_action_;     // CE3TSK
  QAction * contest_unmark_default_frequencies_action_;   // CE3TSK
  FrequencyDialog * contest_frequency_dialog_;
  QSortFilterProxyModel contest_modes_;

  QAction * station_delete_action_;
  QAction * station_insert_action_;
  StationDialog * station_dialog_;

  TransceiverFactory::ParameterPack rig_params_;
  TransceiverFactory::ParameterPack saved_rig_params_;
  TransceiverFactory::Capabilities::PortType last_port_type_;
  bool rig_is_dummy_;
  bool is_tci_;
  bool rig_active_;
  bool have_rig_;
  bool rig_changed_;
  bool geometry_placed_ {false};   // CE3TSK 2026-10-19 (settingsfit.h): a size and place restored or shown before
  TransceiverState cached_rig_state_;
  int rig_resolution_;          // see Transceiver::resolution signal
  double frequency_calibration_intercept_;
  double frequency_calibration_slope_ppm_;
  unsigned transceiver_command_number_;

  // configuration fields that we publish
  QString my_callsign_;
  QString my_grid_;
  QString timeFrom_;
  QString content_;
  QString countries_;
  QString callsigns_;
  QColor color_CQ_;
  QColor next_color_CQ_;
  QColor color_MyCall_;
  QColor next_color_MyCall_;
  QColor color_TxMsg_;
  QColor next_color_TxMsg_;
  QColor color_NewCQZ_;
  QColor next_color_NewCQZ_;
  QColor color_NewCQZBand_;
  QColor next_color_NewCQZBand_;
  QColor color_NewITUZ_;
  QColor next_color_NewITUZ_;
  QColor color_NewITUZBand_;
  QColor next_color_NewITUZBand_;
  QColor color_NewDXCC_;
  QColor color_NewState_;
  QColor next_color_NewDXCC_;
  QColor next_color_NewState_;
  QColor color_NewDXCCBand_;
  QColor color_NewStateBand_;
  QColor next_color_NewDXCCBand_;
  QColor next_color_NewStateBand_;
  QColor color_NewGrid_;
  QColor next_color_NewGrid_;
  QColor color_NewGridBand_;
  QColor next_color_NewGridBand_;
  QColor color_NewPx_;
  QColor next_color_NewPx_;
  QColor color_NewPxBand_;
  QColor next_color_NewPxBand_;
  QColor color_NewCall_;
  QColor color_Unconfirmed_;
  QColor color_Confirmed_;
  QColor next_color_NewCall_;
  QColor next_color_Unconfirmed_;
  QColor next_color_Confirmed_;
  QColor color_NewCallBand_;
  QColor next_color_NewCallBand_;
  QColor color_StandardCall_;
  QColor next_color_StandardCall_;
  QColor color_WorkedCall_;
  QColor next_color_WorkedCall_;
  QColor color_CQ_dark_;
  QColor next_color_CQ_dark_;
  QColor color_MyCall_dark_;
  QColor next_color_MyCall_dark_;
  QColor color_TxMsg_dark_;
  QColor next_color_TxMsg_dark_;
  QColor color_NewCQZ_dark_;
  QColor next_color_NewCQZ_dark_;
  QColor color_NewCQZBand_dark_;
  QColor next_color_NewCQZBand_dark_;
  QColor color_NewITUZ_dark_;
  QColor next_color_NewITUZ_dark_;
  QColor color_NewITUZBand_dark_;
  QColor next_color_NewITUZBand_dark_;
  QColor color_NewDXCC_dark_;
  QColor color_NewState_dark_;
  QColor next_color_NewDXCC_dark_;
  QColor next_color_NewState_dark_;
  QColor color_NewDXCCBand_dark_;
  QColor color_NewStateBand_dark_;
  QColor next_color_NewDXCCBand_dark_;
  QColor next_color_NewStateBand_dark_;
  QColor color_NewGrid_dark_;
  QColor next_color_NewGrid_dark_;
  QColor color_NewGridBand_dark_;
  QColor next_color_NewGridBand_dark_;
  QColor color_NewPx_dark_;
  QColor next_color_NewPx_dark_;
  QColor color_NewPxBand_dark_;
  QColor next_color_NewPxBand_dark_;
  QColor color_NewCall_dark_;
  QColor color_Unconfirmed_dark_;
  QColor color_Confirmed_dark_;
  QColor next_color_NewCall_dark_;
  QColor next_color_Unconfirmed_dark_;
  QColor next_color_Confirmed_dark_;
  QColor color_NewCallBand_dark_;
  QColor next_color_NewCallBand_dark_;
  QColor color_StandardCall_dark_;
  QColor next_color_StandardCall_dark_;
  QColor color_WorkedCall_dark_;
  QColor next_color_WorkedCall_dark_;
  qint32 id_interval_;
  qint32 ntrials_;
  qint32 ntrials10_;
  qint32 ntrialsrxf10_;
  qint32 npreampass_;
  qint32 aggressive_;
  qint32 harmonicsdepth_;
  qint32 nsingdecatt_;
  qint32 ntopfreq65_;
  qint32 nAnswerCQCounter_;
  qint32 nAnswerInCallCounter_;
  qint32 nSentRReportCounter_;
  qint32 nSentRR7373Counter_;
  double txDelay_;
  bool fmaskact_;
  bool answerCQCount_;
  bool answerInCallCount_;
  bool sentRReportCount_;
  bool sentRR7373Count_;
  bool strictdirCQ_;
  bool halttxreplyother_;
  bool waitAndReply_;            // CE3TSK 2026-10-21: Wait and Reply (waitreply.h)
  bool checkSWR_;                // CE3TSK 2026-10-23: Halt Tx when SWR > 2.5 (swrguard.h)
  bool hidefree_;
  bool hide2ndHash_;
  bool hideOwnContinent_;
  bool showcq_;
  bool showcqrrr73_;
  bool showcq73_;
  bool enableContent_;
  bool enableCountryFilter_;
  bool enableCallsignFilter_;
  bool do_snr_;
  bool do_pwr_;
  bool rig_power_;
  bool rig_power_off_;
  bool rig_ptt_share_;
  bool tci_audio_;
  bool id_after_73_;
  bool tx_QSY_allowed_;
  bool spot_to_psk_reporter_;
  bool spot_to_dxsummit_;
  bool prevent_spotting_false_;
  bool filterUDP_;
  bool send_to_eqsl_;
  QString eqsl_username_;
  QString eqsl_passwd_;  
  QString eqsl_nickname_;
  bool usesched_;
  QString sched_hh_1_;
  QString sched_mm_1_;
  QString sched_band_1_;
  bool sched_mix_1_;
  QString sched_hh_2_;
  QString sched_mm_2_;
  QString sched_band_2_;
  bool sched_mix_2_;
  QString sched_hh_3_;
  QString sched_mm_3_;
  QString sched_band_3_;
  bool sched_mix_3_;
  QString sched_hh_4_;
  QString sched_mm_4_;
  QString sched_band_4_;
  bool sched_mix_4_;
  QString sched_hh_5_;
  QString sched_mm_5_;
  QString sched_band_5_;
  bool sched_mix_5_;
  bool monitor_off_at_startup_;
  bool monitor_last_used_;
  bool log_as_RTTY_;
  bool report_in_comments_;
  bool distance_in_comments_;
  bool prompt_to_log_;
  bool autolog_;
  bool insert_blank_;
  bool useDarkStyle_;
  bool countryName_;
  bool countryPrefix_;
  bool countryNameTranslated_;   // CE3TSK
  bool showDistance_;            // CE3TSK 2026-10-20: distance and azimuth after the country (distancefield.h)
  bool countUnconfirmed_;        // CE3TSK 2026-11-21 (TODO.md 3.-280, D9): a LoTW user worked, not LoTW-confirmed, as new
  bool highlightConfirmed_;      // CE3TSK 2026-11-22 (TODO.md 3.-280, D12): a worked call LoTW-confirmed in every tier on, in its colour
  bool clublog_upload_on_;       // CE3TSK 2026-11-23 (TODO.md 3.-282): the logged QSOs to Club Log - off by default
  bool fill_missing_grid_;       // CE3TSK 2026-11-23 (TODO.md 3.-283): a QSO's missing grid filled before it is logged - (3.-298) on by default
  bool qrz_upload_on_;           //   and to QRZ.com
  bool showAzimuth_;
  bool usStates_;   /* CE3TSK 2026-10-02 */
  bool usStatesPending_;   /* CE3TSK: Show US states as last clicked in the open dialog - kept while the box is greyed */
  bool callNotif_;
  bool gridNotif_;
  bool otherMessagesMarker_;
  bool RR73Marker_;
  bool redMarker_;
  bool blueMarker_;
  bool hidehintMarker_;
  bool txtColor_;
  bool workedColor_;
  bool workedStriked_;
  bool workedUnderlined_;
  bool workedDontShow_;
  bool newCQZ_;
  bool newCQZBand_;
  bool newCQZBandMode_;
  bool newITUZ_;
  bool newITUZBand_;
  bool newITUZBandMode_;
  bool newDXCC_;
  bool newState_;
  bool newDXCCBand_;
  bool newStateBand_;
  bool newStateBandMode_;   // CE3TSK 2026-10-04: per mode, as the other tiers have it
  bool newDXCCBandMode_;
  bool newCall_;
  bool newCallBand_;
  bool newCallBandMode_;
  bool newPx_;
  bool newPxBand_;
  bool newPxBandMode_;
  bool newGrid_;
  bool newGridBand_;
  bool newGridBandMode_;
  /* CE3TSK: special operating activity, and the settings it takes over. While a contest is
     selected the operator's own values are parked in savedSpecialOp_ and handed back when it
     is switched off; specialOpSaved_ guards against a second save capturing the forced
     values and making the restore a no-op. dlgEntrySpecialOp_ is the same set as it stood
     when the dialog was opened, used to preview a return to None before anything has been
     committed - see on_rbSpecialOpNone_toggled().
     The initialisers below are JTDX's own stock defaults, so a set that was never captured
     looks like a fresh install. Every read is guarded by specialOpSaved_ and read_settings()
     overwrites them, so they should never actually be used. */
  struct SpecialOpSettings
  {
    bool newGrid = true;
    bool newGridBand = true;
    bool newGridBandMode = false;
    /* CE3TSK: new call and its band variants, forced on / on / off like the grid triple: a
       station counts once per band in WW Digi whatever the mode, so "new call on this band"
       IS the dupe check and must be lit; per band+mode would show a dupe as new */
    bool newCall = true;
    bool newCallBand = true;
    bool newCallBandMode = true;
    bool autolog = true;
    bool clearDX = true;
    bool distanceInComments = true;
    bool promptToLog = false;
    bool logAsRTTY = false;
    bool reportInComments = true;
    /* CE3TSK: the tiers a contest does not score - DXCC, both zones and prefix. A contest
       forces them off so their colors cannot contradict the ranking, where contest points
       outrank them; the forcing lives in the dialog, so these initialisers stay at the stock
       defaults like every other field here. */
    bool newCQZ = false;
    bool newCQZBand = false;
    bool newCQZBandMode = false;
    bool newITUZ = false;
    bool newITUZBand = false;
    bool newITUZBandMode = false;
    bool newDXCC = true;
    bool newState = true;
    bool newDXCCBand = true;
    bool newStateBand = true;
    bool newStateBandMode = false;
    bool newDXCCBandMode = true;
    bool newPx = false;
    bool newPxBand = false;
    bool newPxBandMode = false;
    /* CE3TSK: the beeps for those same tiers. Forcing a parent off cascades through
       cascade (), which unchecks the beep box as well, and accept() harvests it
       afterwards - so without parking these the operator loses them for good. The grid
       and call beeps need no entry: those parents are forced on, so the cascade
       preserves them. */
    bool beepOnNewCQZ = false;
    bool beepOnNewITUZ = false;
    bool beepOnNewDXCC = false;
    bool beepOnNewState = false;
    /* CE3TSK: automatic band switching. A contest picks its own bands, and the scheduler
       combo boxes stay bound to the everyday frequency list, so leaving it running would
       move the radio to a frequency the contest list does not contain. */
    bool beepOnNewPx = false;
    bool usesched = false;
    /* CE3TSK 2026-11-04 (TODO.md 3.-232): the Sequencing counters, each its box and its number (the table counters[]) */
    bool answerCQCount = true;
    bool answerInCallCount = true;
    bool sentRReportCount = true;
    bool sentRR7373Count = true;
    int answerCQCounter = 4;
    int answerInCallCounter = 4;
    int sentRReportCounter = 5;
    int sentRR7373Counter = 4;
  };
  SpecialOperatingActivity specialOp_;
  SpecialOpSettings savedSpecialOp_;
  SpecialOpSettings dlgEntrySpecialOp_;
  /* CE3TSK 2026-10-04 (review): leaving a contest in this dialog - "None" chosen while a committed contest holds the
     operator's own values parked. The members still hold what the contest forced, so a tier ticked there refills its
     children from the operator's own set, dlgEntrySpecialOp_ (handed back by on_rbSpecialOpNone_toggled), and a child
     clicked there is recorded in it - so OK keeps it even if its tier is turned off afterwards (accept, keep) */
  bool leaving_contest () const
  {
    return SpecialOperatingActivity::NONE != specialOp_ && SpecialOperatingActivity::NONE == next_specialOp_ && specialOpSaved_;
  }
  bool own (bool member, bool SpecialOpSettings::* parked) const {return leaving_contest () ? dlgEntrySpecialOp_.*parked : member;}
  /* CE3TSK 2026-10-04 (review item 9): the seven highlight tiers - new grid, call, CQ zone, ITU zone, DXCC, US state and
     prefix - each a box of its own with three under it: per band, per band and mode, and its beep. How the 28 hang
     together - a child greyed and unticked under an unticked tier, what a contest forces and parks, what OK reads,
     which keys hold them - was spelled out by hand in thirteen places, and one of them reading the wrong set went
     unseen (review 2026-10-04, finding 1). Now one row per tier, tiers[] below the class, and every routine walks it.
     A new tier is a row - plus its members, getters, preview labels and colours, which keep their names. */
  enum class Forced {Free, On, Off};             // what a contest does to a box
  enum class Fallback {Off, On, FreshInstall};   // a key the profile lacks: off, on, or on for a fresh install only
  struct TierBox
  {
    QCheckBox * Ui::configuration_dialog::* box;
    bool impl::* live;
    bool impl::* next;                  // the dialog's staged copy - a beep has none
    bool SpecialOpSettings::* parked;   // where a contest parks it - nullptr: not parked (the grid and call beeps)
    char const * key;                   // its settings key
    char const * parked_key;            // the key of its parked value - nullptr with parked
    bool ours;                          // both under JTDX_contest\ (contest_profile::own_key) - the state tier's
    Fallback fallback;
    Forced contest;
  };
  struct Tier
  {
    TierBox self, band, band_mode, beep;
    bool keeps_children;   // OK reads per band and per band+mode only while the tier is on: their values kept while greyed
    QLabel * Ui::configuration_dialog::* samples[6];   // the previews: plain, Mc, Sc, and the same per band
  };
  static Tier const tiers[];
  /* CE3TSK 2026-11-04 (TODO.md 3.-232): the four Settings > Sequencing counters, one row each, and every routine walks the rows. A
     contest holds each one on at the program's default number, greyed, and parks the operator's own box and number: every step of a
     QSO has its limit, and the score cannot depend on a counter left off (the operator, 2026-11-04). A profile already in a contest
     when a build first does this: read_settings parks what it finds and forces them. */
  struct SequenceCounter
  {
    QCheckBox * Ui::configuration_dialog::* box;
    QSpinBox * Ui::configuration_dialog::* number;
    bool impl::* on;
    qint32 impl::* value;
    bool SpecialOpSettings::* parked_on;
    int SpecialOpSettings::* parked_value;
    char const * parked_on_key;      // both under JTDX_contest\ (contest_profile::own_key)
    char const * parked_value_key;
    int contest_value;
  };
  static SequenceCounter const counters[];
  void force_counters ();
  void cascade (Tier const&, bool on);      // the tier ticked or unticked: its children follow - what a click does
  /* CE3TSK 2026-11-04 (TODO.md 3.-227): what a contest does to a box. tiers[] says what WW Digi forces; a contest with no field
     multipliers has no use for the new-grid tier: a new grid scores nothing there, so tier and children are off. Its beep stays
     as it is, like WW Digi's: accept () keeps it, see there. */
  Forced forced (Tier const& t, TierBox const& o, SpecialOperatingActivity activity) const
  {
    /* (2026-12-15, TODO.md 3.-392) a contest whose multiplier is the 4 character square, the 160m FT8: the tier as WW Digi forces it - the box
       then asks the square, not the field (matchGrid's last argument is fieldMultipliers) */
    if (&Ui::configuration_dialog::newGrid_check_box == t.self.box && Forced::Free != o.contest
        && !contest_rules_of (activity).fieldMultipliers && !contest_rules_of (activity).squareMultipliers)
      return Forced::Off;
    /* a contest whose multipliers are the prefix and the country: those tiers on with per band, new on the band being the multiplier; per
       band and mode off, FT8 alone; their beeps stay off and parked, as in the other contests */
    if ((&Ui::configuration_dialog::newPx_check_box == t.self.box || &Ui::configuration_dialog::newDXCC_check_box == t.self.box)
        && contest_rules_of (activity).prefixCountryMultipliers)
      return (&o == &t.self || &o == &t.band) ? Forced::On : Forced::Off;
    /* (2026-12-29, TODO.md 3.-445) the DXCC country on each band a multiplier beside the square (the DMC WW FT8): its tier the same way */
    if (&Ui::configuration_dialog::newDXCC_check_box == t.self.box && contest_rules_of (activity).countryMultipliers)
      return (&o == &t.self || &o == &t.band) ? Forced::On : Forced::Off;
    return o.contest;
  }
  SpecialOpSettings own_settings () const;  // the operator's own set, as the members hold it
  void set_own_settings (SpecialOpSettings const&);   // and that set back into the members
  static QString tier_key (char const * key, bool ours) {return ours ? contest_profile::own_key (key) : QString {key};}
  bool specialOpSaved_;
  bool newPotential_;
  bool hideAfrica_;
  bool hideAntarctica_;
  bool hideAsia_;
  bool hideEurope_;
  bool hideOceania_;
  bool hideNAmerica_;
  bool hideSAmerica_;
  bool next_txtColor_;
  bool next_workedColor_;
  bool next_workedStriked_;
  bool next_workedUnderlined_;
  bool next_workedDontShow_;
  bool next_newCQZ_;
  bool next_newCQZBand_;
  bool next_newCQZBandMode_;
  bool next_newITUZ_;
  bool next_newITUZBand_;
  bool next_newITUZBandMode_;
  bool next_newDXCC_;
  bool next_newState_;
  bool next_newDXCCBand_;
  bool next_newStateBand_;
  bool next_newStateBandMode_;
  bool next_newDXCCBandMode_;
  bool next_newCall_;
  bool next_newCallBand_;
  bool next_newCallBandMode_;
  bool next_newPx_;
  bool next_newPxBand_;
  bool next_newPxBandMode_;
  bool next_newGrid_;
  bool next_newGridBand_;
  bool next_newGridBandMode_;
  SpecialOperatingActivity next_specialOp_; /* CE3TSK */
  bool next_newPotential_;
  bool clear_DX_;
  bool clear_DX_exit_;
  bool miles_;
  bool scroll_;
  int watchdog_;
  int tunetimer_;
  bool TX_messages_;
  bool hide_TX_messages_;
  bool decode_at_52s_;
  bool beepOnMyCall_;
  bool beepOnNewCQZ_;
  bool beepOnNewITUZ_;
  bool beepOnNewDXCC_;
  bool beepOnNewState_;
  bool beepOnNewGrid_;
  bool beepOnNewCall_;
  bool beepOnNewPx_;
  bool beepOnFirstMsg_;
  QString udp_server_name_;
  port_type udp_server_port_;
  QString tcp_server_name_;
  port_type tcp_server_port_;
  QString udp2_server_name_;
  port_type udp2_server_port_;
  bool accept_udp_requests_;
  bool enable_udp1_adif_sending_;
  bool enable_tcp_connection_;
  bool enable_udp2_broadcast_;
  bool write_decoded_;
  bool write_decoded_debug_;
  bool phantomDecodeGridMark_;       /* CE3TSK */
  bool phantomDecodeGridNoAnswer_;
  bool phantomDecodeRoverMark_;
  bool phantomDecodeRoverNoAnswer_;
  bool phantomDecodePortableMark_;
  bool phantomDecodeWhereMark_;
  bool udpWindowToFront_;
  bool udpWindowRestore_;
  DataMode data_mode_;
  bool pwrBandTxMemory_;
  bool pwrBandTuneMemory_;

  QAudioDeviceInfo audio_input_device_;
  bool default_audio_input_device_selected_;
  AudioDevice::Channel audio_input_channel_;
  QAudioDeviceInfo audio_output_device_;
  bool default_audio_output_device_selected_;
  AudioDevice::Channel audio_output_channel_;
  
  

  friend class Configuration;
};

Configuration::impl::PhantomOption const Configuration::impl::phantom_options[] = {
  {"GridMark",      &impl::phantomDecodeGridMark_, &Ui::configuration_dialog::phantomDecodeGridMark_check_box},
  {"GridNoAnswer",  &impl::phantomDecodeGridNoAnswer_, &Ui::configuration_dialog::phantomDecodeGridNoAnswer_check_box},
  {"RoverMark",     &impl::phantomDecodeRoverMark_, &Ui::configuration_dialog::phantomDecodeRoverMark_check_box},
  {"RoverNoAnswer", &impl::phantomDecodeRoverNoAnswer_, &Ui::configuration_dialog::phantomDecodeRoverNoAnswer_check_box},
  {"PortableMark",  &impl::phantomDecodePortableMark_, &Ui::configuration_dialog::phantomDecodePortableMark_check_box},
  {"WhereMark",     &impl::phantomDecodeWhereMark_, &Ui::configuration_dialog::phantomDecodeWhereMark_check_box},
};

/* CE3TSK 2026-11-04 (TODO.md 3.-232): see SequenceCounter */
Configuration::impl::SequenceCounter const Configuration::impl::counters[] = {
  {&Ui::configuration_dialog::answerCQCount_checkBox, &Ui::configuration_dialog::sbAnswerCQCounter, &impl::answerCQCount_, &impl::nAnswerCQCounter_,
   &SpecialOpSettings::answerCQCount, &SpecialOpSettings::answerCQCounter, "SpecialOpSavedSeqAnswerCQCount", "SpecialOpSavedSeqAnswerCQCounterValue", 4},
  {&Ui::configuration_dialog::answerInCallCount_checkBox, &Ui::configuration_dialog::sbAnswerInCallCounter, &impl::answerInCallCount_, &impl::nAnswerInCallCounter_,
   &SpecialOpSettings::answerInCallCount, &SpecialOpSettings::answerInCallCounter, "SpecialOpSavedSeqAnswerInCallCount", "SpecialOpSavedSeqAnswerInCallCounterValue", 4},
  {&Ui::configuration_dialog::sentRReportCount_checkBox, &Ui::configuration_dialog::sbSentRReportCounter, &impl::sentRReportCount_, &impl::nSentRReportCounter_,
   &SpecialOpSettings::sentRReportCount, &SpecialOpSettings::sentRReportCounter, "SpecialOpSavedSeqSentRReportCount", "SpecialOpSavedSeqSentRReportCounterValue", 5},
  {&Ui::configuration_dialog::sentRR7373Count_checkBox, &Ui::configuration_dialog::sbSentRR7373Counter, &impl::sentRR7373Count_, &impl::nSentRR7373Counter_,
   &SpecialOpSettings::sentRR7373Count, &SpecialOpSettings::sentRR7373Counter, "SpecialOpSavedSeqSentRR7373Count", "SpecialOpSavedSeqSentRR7373CounterValue", 4},
};

void Configuration::impl::force_counters ()
{
  for (auto const& c : counters) {this->*c.on = true; this->*c.value = c.contest_value;}
}

/* CE3TSK 2026-10-04 (review item 9): see Tier. Columns: box, live, staged, parked, key, parked key, ours, fallback,
   what WW Digi forces. */
Configuration::impl::Tier const Configuration::impl::tiers[] = {
  // new grid: in WW Digi the field is the multiplier, counted once per band - per band and mode off, FT4 and FT8 share
  // it and per mode would count it twice; its beep stays the operator's, never parked
  {
    {&Ui::configuration_dialog::newGrid_check_box, &impl::newGrid_, &impl::next_newGrid_, &SpecialOpSettings::newGrid, "newGrid", "SpecialOpSavedNewGrid", false, Fallback::On, Forced::On},
    {&Ui::configuration_dialog::newGridBand_check_box, &impl::newGridBand_, &impl::next_newGridBand_, &SpecialOpSettings::newGridBand, "newGridBand", "SpecialOpSavedNewGridBand", false, Fallback::On, Forced::On},
    {&Ui::configuration_dialog::newGridBandMode_check_box, &impl::newGridBandMode_, &impl::next_newGridBandMode_, &SpecialOpSettings::newGridBandMode, "newGridBandMode", "SpecialOpSavedNewGridBandMode", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newGrid_check_box, &impl::beepOnNewGrid_, nullptr, nullptr, "BeepOnNewGrid", nullptr, false, Fallback::Off, Forced::Free},
    false, {&Ui::configuration_dialog::labNewGrid, &Ui::configuration_dialog::labNewMcGrid, &Ui::configuration_dialog::labNewScGrid, &Ui::configuration_dialog::labNewGridBand, &Ui::configuration_dialog::labNewMcGridBand, &Ui::configuration_dialog::labNewScGridBand}},
  // new call: a station counts once per band in WW Digi whatever the mode - per band IS the dupe check, per band and mode
  // off (the modes share the once-per-band rule); its beep stays the operator's
  {
    {&Ui::configuration_dialog::newCall_check_box, &impl::newCall_, &impl::next_newCall_, &SpecialOpSettings::newCall, "newCall", "SpecialOpSavedNewCall", false, Fallback::On, Forced::On},
    {&Ui::configuration_dialog::newCallBand_check_box, &impl::newCallBand_, &impl::next_newCallBand_, &SpecialOpSettings::newCallBand, "newCallBand", "SpecialOpSavedNewCallBand", false, Fallback::On, Forced::On},
    {&Ui::configuration_dialog::newCallBandMode_check_box, &impl::newCallBandMode_, &impl::next_newCallBandMode_, &SpecialOpSettings::newCallBandMode, "newCallBandMode", "SpecialOpSavedNewCallBandMode", false, Fallback::On, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newCall_check_box, &impl::beepOnNewCall_, nullptr, nullptr, "BeepOnNewCall", nullptr, false, Fallback::Off, Forced::Free},
    false, {&Ui::configuration_dialog::labNewCall, &Ui::configuration_dialog::labNewMcCall, &Ui::configuration_dialog::labNewScCall, &Ui::configuration_dialog::labNewCallBand, &Ui::configuration_dialog::labNewMcCallBand, &Ui::configuration_dialog::labNewScCallBand}},
  // the five a digital grid contest does not score: their colours would contradict the ranking - contest points rank
  // 36..49, new DXCC 26/27, new US state 19/20 (priorities.h) - so a contest turns them off, beeps included
  {
    {&Ui::configuration_dialog::newCQZ_check_box, &impl::newCQZ_, &impl::next_newCQZ_, &SpecialOpSettings::newCQZ, "newCQZ", "SpecialOpSavedNewCQZ", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newCQZBand_check_box, &impl::newCQZBand_, &impl::next_newCQZBand_, &SpecialOpSettings::newCQZBand, "newCQZBand", "SpecialOpSavedNewCQZBand", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newCQZBandMode_check_box, &impl::newCQZBandMode_, &impl::next_newCQZBandMode_, &SpecialOpSettings::newCQZBandMode, "newCQZBandMode", "SpecialOpSavedNewCQZBandMode", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newCQZ_check_box, &impl::beepOnNewCQZ_, nullptr, &SpecialOpSettings::beepOnNewCQZ, "BeepOnNewCQZ", "SpecialOpSavedBeepOnNewCQZ", false, Fallback::Off, Forced::Off},
    false, {&Ui::configuration_dialog::labNewCQZ, &Ui::configuration_dialog::labNewMcCQZ, &Ui::configuration_dialog::labNewScCQZ, &Ui::configuration_dialog::labNewCQZBand, &Ui::configuration_dialog::labNewMcCQZBand, &Ui::configuration_dialog::labNewScCQZBand}},
  {
    {&Ui::configuration_dialog::newITUZ_check_box, &impl::newITUZ_, &impl::next_newITUZ_, &SpecialOpSettings::newITUZ, "newITUZ", "SpecialOpSavedNewITUZ", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newITUZBand_check_box, &impl::newITUZBand_, &impl::next_newITUZBand_, &SpecialOpSettings::newITUZBand, "newITUZBand", "SpecialOpSavedNewITUZBand", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newITUZBandMode_check_box, &impl::newITUZBandMode_, &impl::next_newITUZBandMode_, &SpecialOpSettings::newITUZBandMode, "newITUZBandMode", "SpecialOpSavedNewITUZBandMode", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newITUZ_check_box, &impl::beepOnNewITUZ_, nullptr, &SpecialOpSettings::beepOnNewITUZ, "BeepOnNewITUZ", "SpecialOpSavedBeepOnNewITUZ", false, Fallback::Off, Forced::Off},
    false, {&Ui::configuration_dialog::labNewITUZ, &Ui::configuration_dialog::labNewMcITUZ, &Ui::configuration_dialog::labNewScITUZ, &Ui::configuration_dialog::labNewITUZBand, &Ui::configuration_dialog::labNewMcITUZBand, &Ui::configuration_dialog::labNewScITUZBand}},
  {
    {&Ui::configuration_dialog::newDXCC_check_box, &impl::newDXCC_, &impl::next_newDXCC_, &SpecialOpSettings::newDXCC, "newDXCC", "SpecialOpSavedNewDXCC", false, Fallback::On, Forced::Off},
    {&Ui::configuration_dialog::newDXCCBand_check_box, &impl::newDXCCBand_, &impl::next_newDXCCBand_, &SpecialOpSettings::newDXCCBand, "newDXCCBand", "SpecialOpSavedNewDXCCBand", false, Fallback::On, Forced::Off},
    {&Ui::configuration_dialog::newDXCCBandMode_check_box, &impl::newDXCCBandMode_, &impl::next_newDXCCBandMode_, &SpecialOpSettings::newDXCCBandMode, "newDXCCBandMode", "SpecialOpSavedNewDXCCBandMode", false, Fallback::On, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newDXCC_check_box, &impl::beepOnNewDXCC_, nullptr, &SpecialOpSettings::beepOnNewDXCC, "BeepOnNewDXCC", "SpecialOpSavedBeepOnNewDXCC", false, Fallback::Off, Forced::Off},
    false, {&Ui::configuration_dialog::labNewDXCC, &Ui::configuration_dialog::labNewMcDXCC, &Ui::configuration_dialog::labNewScDXCC, &Ui::configuration_dialog::labNewDXCCBand, &Ui::configuration_dialog::labNewMcDXCCBand, &Ui::configuration_dialog::labNewScDXCCBand}},
  // the US state: its keys are ours (JTDX_contest\\) - on for a fresh install, OFF for a profile that already exists (every
  // JTDX writes newDXCC), so an upgrade never changes what the autoselect answers; per band and mode off unless asked
  // for; and OK keeps its per band and per band+mode while the tier is off (review 2026-10-03)
  {
    {&Ui::configuration_dialog::newState_check_box, &impl::newState_, &impl::next_newState_, &SpecialOpSettings::newState, "NewState", "SpecialOpSavedNewState", true, Fallback::FreshInstall, Forced::Off},
    {&Ui::configuration_dialog::newStateBand_check_box, &impl::newStateBand_, &impl::next_newStateBand_, &SpecialOpSettings::newStateBand, "NewStateBand", "SpecialOpSavedNewStateBand", true, Fallback::On, Forced::Off},
    {&Ui::configuration_dialog::newStateBandMode_check_box, &impl::newStateBandMode_, &impl::next_newStateBandMode_, &SpecialOpSettings::newStateBandMode, "NewStateBandMode", "SpecialOpSavedNewStateBandMode", true, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newState_check_box, &impl::beepOnNewState_, nullptr, &SpecialOpSettings::beepOnNewState, "BeepOnNewState", "SpecialOpSavedBeepOnNewState", true, Fallback::Off, Forced::Off},
    true, {&Ui::configuration_dialog::labNewState, &Ui::configuration_dialog::labNewMcState, &Ui::configuration_dialog::labNewScState, &Ui::configuration_dialog::labNewStateBand, &Ui::configuration_dialog::labNewMcStateBand, &Ui::configuration_dialog::labNewScStateBand}},
  {
    {&Ui::configuration_dialog::newPx_check_box, &impl::newPx_, &impl::next_newPx_, &SpecialOpSettings::newPx, "newPx", "SpecialOpSavedNewPx", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newPxBand_check_box, &impl::newPxBand_, &impl::next_newPxBand_, &SpecialOpSettings::newPxBand, "newPxBand", "SpecialOpSavedNewPxBand", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::newPxBandMode_check_box, &impl::newPxBandMode_, &impl::next_newPxBandMode_, &SpecialOpSettings::newPxBandMode, "newPxBandMode", "SpecialOpSavedNewPxBandMode", false, Fallback::Off, Forced::Off},
    {&Ui::configuration_dialog::beep_on_newPx_check_box, &impl::beepOnNewPx_, nullptr, &SpecialOpSettings::beepOnNewPx, "BeepOnNewPx", "SpecialOpSavedBeepOnNewPx", false, Fallback::Off, Forced::Off},
    false, {&Ui::configuration_dialog::labNewPx, &Ui::configuration_dialog::labNewMcPx, &Ui::configuration_dialog::labNewScPx, &Ui::configuration_dialog::labNewPxBand, &Ui::configuration_dialog::labNewMcPxBand, &Ui::configuration_dialog::labNewScPxBand}},
};

Configuration::impl::ColorSlot const Configuration::impl::color_slots[] = {
  {"colorCQ",              &impl::color_CQ_,              &impl::next_color_CQ_},
  {"colorCQ_dark",         &impl::color_CQ_dark_,         &impl::next_color_CQ_dark_},
  {"colorMyCall",          &impl::color_MyCall_,          &impl::next_color_MyCall_},
  {"colorMyCall_dark",     &impl::color_MyCall_dark_,     &impl::next_color_MyCall_dark_},
  {"colorStandardCall",    &impl::color_StandardCall_,    &impl::next_color_StandardCall_},
  {"colorStandardCall_dark", &impl::color_StandardCall_dark_, &impl::next_color_StandardCall_dark_},
  {"colorTxMsg",           &impl::color_TxMsg_,           &impl::next_color_TxMsg_},
  {"colorTxMsg_dark",      &impl::color_TxMsg_dark_,      &impl::next_color_TxMsg_dark_},
  {"colorWorkedCall",      &impl::color_WorkedCall_,      &impl::next_color_WorkedCall_},
  {"colorWorkedCall_dark", &impl::color_WorkedCall_dark_, &impl::next_color_WorkedCall_dark_},
  {"colorNewCQZ",          &impl::color_NewCQZ_,          &impl::next_color_NewCQZ_},
  {"colorNewCQZ_dark",     &impl::color_NewCQZ_dark_,     &impl::next_color_NewCQZ_dark_},
  {"colorNewCQZBand",      &impl::color_NewCQZBand_,      &impl::next_color_NewCQZBand_},
  {"colorNewCQZBand_dark", &impl::color_NewCQZBand_dark_, &impl::next_color_NewCQZBand_dark_},
  {"colorNewITUZ",         &impl::color_NewITUZ_,         &impl::next_color_NewITUZ_},
  {"colorNewITUZ_dark",    &impl::color_NewITUZ_dark_,    &impl::next_color_NewITUZ_dark_},
  {"colorNewITUZBand",     &impl::color_NewITUZBand_,     &impl::next_color_NewITUZBand_},
  {"colorNewITUZBand_dark", &impl::color_NewITUZBand_dark_, &impl::next_color_NewITUZBand_dark_},
  {"colorNewDXCC",         &impl::color_NewDXCC_,         &impl::next_color_NewDXCC_},
  {"colorNewState",         &impl::color_NewState_,         &impl::next_color_NewState_},
  {"colorNewDXCC_dark",    &impl::color_NewDXCC_dark_,    &impl::next_color_NewDXCC_dark_},
  {"colorNewState_dark",    &impl::color_NewState_dark_,    &impl::next_color_NewState_dark_},
  {"colorNewDXCCBand",     &impl::color_NewDXCCBand_,     &impl::next_color_NewDXCCBand_},
  {"colorNewStateBand",     &impl::color_NewStateBand_,     &impl::next_color_NewStateBand_},
  {"colorNewDXCCBand_dark", &impl::color_NewDXCCBand_dark_, &impl::next_color_NewDXCCBand_dark_},
  {"colorNewStateBand_dark", &impl::color_NewStateBand_dark_, &impl::next_color_NewStateBand_dark_},
  {"colorNewGrid",         &impl::color_NewGrid_,         &impl::next_color_NewGrid_},
  {"colorNewGrid_dark",    &impl::color_NewGrid_dark_,    &impl::next_color_NewGrid_dark_},
  {"colorNewGridBand",     &impl::color_NewGridBand_,     &impl::next_color_NewGridBand_},
  {"colorNewGridBand_dark", &impl::color_NewGridBand_dark_, &impl::next_color_NewGridBand_dark_},
  {"colorNewPx",           &impl::color_NewPx_,           &impl::next_color_NewPx_},
  {"colorNewPx_dark",      &impl::color_NewPx_dark_,      &impl::next_color_NewPx_dark_},
  {"colorNewPxBand",       &impl::color_NewPxBand_,       &impl::next_color_NewPxBand_},
  {"colorNewPxBand_dark",  &impl::color_NewPxBand_dark_,  &impl::next_color_NewPxBand_dark_},
  {"colorNewCall",         &impl::color_NewCall_,         &impl::next_color_NewCall_},
  {"colorUnconfirmed",         &impl::color_Unconfirmed_,         &impl::next_color_Unconfirmed_},
  {"colorConfirmed",         &impl::color_Confirmed_,         &impl::next_color_Confirmed_},
  {"colorNewCall_dark",    &impl::color_NewCall_dark_,    &impl::next_color_NewCall_dark_},
  {"colorUnconfirmed_dark",    &impl::color_Unconfirmed_dark_,    &impl::next_color_Unconfirmed_dark_},
  {"colorConfirmed_dark",    &impl::color_Confirmed_dark_,    &impl::next_color_Confirmed_dark_},
  {"colorNewCallBand",     &impl::color_NewCallBand_,     &impl::next_color_NewCallBand_},
  {"colorNewCallBand_dark", &impl::color_NewCallBand_dark_, &impl::next_color_NewCallBand_dark_},
};

#include "Configuration.moc"


// delegate to implementation class
Configuration::Configuration (QNetworkAccessManager * network_manager, QSettings * settings, QWidget * parent)
  : m_ {this, network_manager, settings, parent}
{
}

Configuration::~Configuration ()
{
}

QDir Configuration::doc_dir () const {return m_->doc_dir_;}
QDir Configuration::data_dir () const {return m_->data_dir_;}
QDir Configuration::temp_dir () const {return m_->temp_dir_;}

int Configuration::exec () {return m_->exec ();}
bool Configuration::is_active () const {return m_->isVisible ();}

QAudioDeviceInfo const& Configuration::audio_input_device () const {return m_->audio_input_device_;}
AudioDevice::Channel Configuration::audio_input_channel () const {return m_->audio_input_channel_;}
QAudioDeviceInfo const& Configuration::audio_output_device () const {return m_->audio_output_device_;}
AudioDevice::Channel Configuration::audio_output_channel () const {return m_->audio_output_channel_;}
bool Configuration::restart_audio_input () const {return m_->restart_sound_input_device_;}
bool Configuration::restart_audio_output () const {return m_->restart_sound_output_device_;}
bool Configuration::restart_tci () const {return m_->restart_tci_device_;}
auto Configuration::type_2_msg_gen () const -> Type2MsgGen {return m_->type_2_msg_gen_;}
QString Configuration::my_callsign () const {return m_->my_callsign_;}
/* CE3TSK 2026-10-04: the first 8 characters at most (the operator) - the box takes a locator of 12 (IO91wm99aa00),
   but everything the program does with it - FT8, distances, the log, UDP - uses 8 at most: a 12 character grid ran
   past a fixed array in QsoHistory::fromQth and aborted production. (PSK Reporter gets 10 since 2026-10-14, and the box
   takes 10 again: my_grid_full below.) */
/* CE3TSK 2026-10-14 (the operator): in upper case - what the program sends and logs (ADIF MY_GRIDSQUARE, Logged
   ADIF, QSO Logged, the cluster spot's #G, WSPR, the wav files; PSK Reporter's 10 are my_grid_full's) was in the box's mixed case,
   FF46ab12, where WSJT-X sends FF46AB. The box and the profile keep what was typed, up to 10; every reader of the
   grid inside the program (azdist's grid2deg, QsoHistory::fromQth) takes either case. */
QString Configuration::my_grid () const {return m_->my_grid_.left (8).toUpper ();}
/* CE3TSK 2026-10-14 (the operator): the whole grid, 10 characters at most, in upper case - what PSK Reporter gets, as
   stock JTDX sends it (its box takes 10 and its my_grid () hands them on). The box takes 10 again: the 11th and 12th
   of 2026-10-04 were used nowhere. */
QString Configuration::my_grid_full () const {return m_->my_grid_.left (10).toUpper ();}
QString Configuration::timeFrom () const {return m_->timeFrom_;}
QString Configuration::content () const {return m_->content_;}
QString Configuration::countries () const {return m_->countries_;}
QString Configuration::callsigns () const {return m_->callsigns_;}
QString Configuration::hideContinents () const
{
  QString result;
  if (m_->hideAfrica_) result.append("AF");
  if (m_->hideAntarctica_) result.append("AN");
  if (m_->hideEurope_) result.append("EU");
  if (m_->hideAsia_) result.append("AS");
  if (m_->hideSAmerica_) result.append("SA");
  if (m_->hideOceania_) result.append("OC");
  if (m_->hideNAmerica_) result.append("NA");
  return result;
}
QColor Configuration::color_CQ () const {return m_->useDarkStyle_? m_->color_CQ_dark_ : m_->color_CQ_;}
QColor Configuration::color_MyCall () const {return m_->useDarkStyle_? m_->color_MyCall_dark_ : m_->color_MyCall_;}
QColor Configuration::color_TxMsg () const {return m_->useDarkStyle_? m_->color_TxMsg_dark_ : m_->color_TxMsg_;}
QColor Configuration::color_NewCQZ () const {return m_->useDarkStyle_? m_->color_NewCQZ_dark_ : m_->color_NewCQZ_;}
QColor Configuration::color_NewCQZBand () const {return m_->useDarkStyle_? m_->color_NewCQZBand_dark_ : m_->color_NewCQZBand_;}
QColor Configuration::color_NewITUZ () const {return m_->useDarkStyle_? m_->color_NewITUZ_dark_ : m_->color_NewITUZ_;}
QColor Configuration::color_NewITUZBand () const {return m_->useDarkStyle_? m_->color_NewITUZBand_dark_ : m_->color_NewITUZBand_;}
QColor Configuration::color_NewDXCC () const {return m_->useDarkStyle_? m_->color_NewDXCC_dark_ : m_->color_NewDXCC_;}
QColor Configuration::color_NewState () const {return m_->useDarkStyle_? m_->color_NewState_dark_ : m_->color_NewState_;}
QColor Configuration::color_NewDXCCBand () const {return m_->useDarkStyle_? m_->color_NewDXCCBand_dark_ : m_->color_NewDXCCBand_;}
QColor Configuration::color_NewStateBand () const {return m_->useDarkStyle_? m_->color_NewStateBand_dark_ : m_->color_NewStateBand_;}
QColor Configuration::color_NewGrid () const {return m_->useDarkStyle_? m_->color_NewGrid_dark_ : m_->color_NewGrid_;}
QColor Configuration::color_NewGridBand () const {return m_->useDarkStyle_? m_->color_NewGridBand_dark_ : m_->color_NewGridBand_;}
QColor Configuration::color_NewCall () const {return m_->useDarkStyle_? m_->color_NewCall_dark_ : m_->color_NewCall_;}
QColor Configuration::color_Unconfirmed () const {return m_->useDarkStyle_? m_->color_Unconfirmed_dark_ : m_->color_Unconfirmed_;}
QColor Configuration::color_Confirmed () const {return m_->useDarkStyle_? m_->color_Confirmed_dark_ : m_->color_Confirmed_;}
QColor Configuration::color_NewCallBand () const {return m_->useDarkStyle_? m_->color_NewCallBand_dark_ : m_->color_NewCallBand_;}
QColor Configuration::color_NewPx () const {return m_->useDarkStyle_? m_->color_NewPx_dark_ : m_->color_NewPx_;}
QColor Configuration::color_NewPxBand () const {return m_->useDarkStyle_? m_->color_NewPxBand_dark_ : m_->color_NewPxBand_;}
QColor Configuration::color_StandardCall () const {return m_->useDarkStyle_? m_->color_StandardCall_dark_ : m_->color_StandardCall_;}
QColor Configuration::color_WorkedCall () const {return  m_->useDarkStyle_? m_->color_WorkedCall_dark_ : m_->color_WorkedCall_;}
QFont Configuration::decoded_text_font () const {return m_->decoded_text_font_;}
qint32 Configuration::id_interval () const {return m_->id_interval_;}
qint32 Configuration::ntrials() const {return m_->ntrials_;}
qint32 Configuration::ntrials10() const {return m_->ntrials10_;}
qint32 Configuration::ntrialsrxf10() const {return m_->ntrialsrxf10_;}
qint32 Configuration::npreampass() const {return m_->npreampass_;}
qint32 Configuration::aggressive() const {return m_->aggressive_;}
qint32 Configuration::harmonicsdepth() const {return m_->harmonicsdepth_;}
qint32 Configuration::nsingdecatt() const {return m_->nsingdecatt_;}
qint32 Configuration::ntopfreq65() const {return m_->ntopfreq65_;}
qint32 Configuration::nAnswerCQCounter() const {return m_->nAnswerCQCounter_;}
qint32 Configuration::nAnswerInCallCounter() const {return m_->nAnswerInCallCounter_;}
qint32 Configuration::nSentRReportCounter() const {return m_->nSentRReportCounter_;}
qint32 Configuration::nSentRR7373Counter() const {return m_->nSentRR7373Counter_;}
double Configuration::txDelay() const {return m_->txDelay_;}
bool Configuration::fmaskact () const {return m_->fmaskact_;}
bool Configuration::answerCQCount () const {return m_->answerCQCount_;}
bool Configuration::answerInCallCount () const {return m_->answerInCallCount_;}
bool Configuration::sentRReportCount () const {return m_->sentRReportCount_;}
bool Configuration::sentRR7373Count () const {return m_->sentRR7373Count_;}
bool Configuration::strictdirCQ () const {return m_->strictdirCQ_;}
bool Configuration::halttxreplyother () const {return m_->halttxreplyother_;}
bool Configuration::wait_and_reply () const {return m_->waitAndReply_;}
bool Configuration::check_SWR () const {return m_->checkSWR_;}
bool Configuration::hidefree () const {return m_->hidefree_;}
bool Configuration::hide2ndHash () const {return m_->hide2ndHash_;}
bool Configuration::hideOwnContinent () const {return m_->hideOwnContinent_;}
bool Configuration::showcq () const {return m_->showcq_;}
bool Configuration::showcqrrr73 () const {return m_->showcqrrr73_;}
bool Configuration::showcq73 () const {return m_->showcq73_;}
bool Configuration::enableContent () const {return m_->enableContent_;}
bool Configuration::enableCountryFilter () const {return m_->enableCountryFilter_;}
bool Configuration::enableCallsignFilter () const {return m_->enableCallsignFilter_;}
bool Configuration::do_snr () const {return m_->do_snr_;}
bool Configuration::do_pwr () const {return m_->do_pwr_;}
bool Configuration::rig_power () const {return m_->rig_power_;}
bool Configuration::rig_power_off () const {return m_->rig_power_off_;}
bool Configuration::rig_ptt_share () const {return m_->rig_ptt_share_;}
bool Configuration::tci_audio () const {return m_->tci_audio_;}
bool Configuration::id_after_73 () const {return m_->id_after_73_;}
bool Configuration::tx_QSY_allowed () const {return m_->tx_QSY_allowed_;}
bool Configuration::spot_to_psk_reporter () const
{
  // rig must be open and working to spot externally
  return is_transceiver_online () && m_->spot_to_psk_reporter_;
}
bool Configuration::spot_to_dxsummit () const {return m_->spot_to_dxsummit_;}
bool Configuration::prevent_spotting_false () const {return m_->prevent_spotting_false_;}
bool Configuration::filterUDP () const {return m_->filterUDP_;}
bool Configuration::monitor_off_at_startup () const {return m_->monitor_off_at_startup_;}
bool Configuration::monitor_last_used () const {return m_->rig_is_dummy_ || m_->monitor_last_used_;}
bool Configuration::log_as_RTTY () const {return m_->log_as_RTTY_;}
bool Configuration::send_to_eqsl () const {return m_->send_to_eqsl_;}
QString Configuration::eqsl_username () const {return m_->eqsl_username_;}
QString Configuration::eqsl_passwd () const {return m_->eqsl_passwd_;}
QString Configuration::eqsl_nickname () const {return m_->eqsl_nickname_;}
bool Configuration::usesched () const {return m_->usesched_;}
QString Configuration::sched_hh_1 () const {return m_->sched_hh_1_;}
QString Configuration::sched_mm_1 () const {return m_->sched_mm_1_;}
QString Configuration::sched_band_1 () const {return m_->sched_band_1_;}
bool Configuration::sched_mix_1 () const {return m_->sched_mix_1_;}
QString Configuration::sched_hh_2 () const {return m_->sched_hh_2_;}
QString Configuration::sched_mm_2 () const {return m_->sched_mm_2_;}
QString Configuration::sched_band_2 () const {return m_->sched_band_2_;}
bool Configuration::sched_mix_2 () const {return m_->sched_mix_2_;}
QString Configuration::sched_hh_3 () const {return m_->sched_hh_3_;}
QString Configuration::sched_mm_3 () const {return m_->sched_mm_3_;}
QString Configuration::sched_band_3 () const {return m_->sched_band_3_;}
bool Configuration::sched_mix_3 () const {return m_->sched_mix_3_;}
QString Configuration::sched_hh_4 () const {return m_->sched_hh_4_;}
QString Configuration::sched_mm_4 () const {return m_->sched_mm_4_;}
QString Configuration::sched_band_4 () const {return m_->sched_band_4_;}
bool Configuration::sched_mix_4 () const {return m_->sched_mix_4_;}
QString Configuration::sched_hh_5 () const {return m_->sched_hh_5_;}
QString Configuration::sched_mm_5 () const {return m_->sched_mm_5_;}
QString Configuration::sched_band_5 () const {return m_->sched_band_5_;}
bool Configuration::sched_mix_5 () const {return m_->sched_mix_5_;}
bool Configuration::report_in_comments () const {return m_->report_in_comments_;}
bool Configuration::distance_in_comments () const {return m_->distance_in_comments_;}
bool Configuration::fill_missing_grid () const {return m_->fill_missing_grid_;}
bool Configuration::prompt_to_log () const {return m_->prompt_to_log_;}
bool Configuration::autolog () const {return m_->autolog_;}
bool Configuration::insert_blank () const {return m_->insert_blank_;}
bool Configuration::useDarkStyle () const {return m_->useDarkStyle_;}
bool Configuration::countryName () const {return m_->countryName_;}
bool Configuration::countryPrefix () const {return m_->countryPrefix_;}
bool Configuration::countryNameTranslated () const {return m_->countryNameTranslated_;}
bool Configuration::showDistance () const {return m_->showDistance_;}
bool Configuration::countUnconfirmedAsNew () const {return m_->countUnconfirmed_;}
bool Configuration::highlightConfirmed () const {return m_->highlightConfirmed_;}
bool Configuration::showAzimuth () const {return m_->showAzimuth_;}
bool Configuration::usStates () const {return m_->usStates_;}
bool Configuration::callNotif () const {return m_->callNotif_;}
// CE3TSK 2026-11-25 (TODO.md 3.-299, LD5): a LoTW login saved - the violet line's tooltip then names LoTW's own download
bool Configuration::lotw_direct () const {return !m_->lotwqsl_user_.isEmpty () && !m_->lotwqsl_password_.isEmpty ();}
QStringList Configuration::confirmations_files () const
{
  QStringList files;
  if (m_->clublog_current ()) files << club_log::file_name;
  if (m_->qrz_current ()) files << qrz_logbook::file_name;
  if (m_->lotwqsl_current ()) files << lotw::file_name;   // CE3TSK 2026-11-25 (TODO.md 3.-299)
  return files;
}
bool Configuration::gridNotif () const {return m_->gridNotif_;}
bool Configuration::otherMessagesMarker () const {return m_->otherMessagesMarker_;}
bool Configuration::RR73Marker () const {return m_->RR73Marker_;}
bool Configuration::redMarker () const {return m_->redMarker_;}
bool Configuration::blueMarker () const {return m_->blueMarker_;}
bool Configuration::hidehintMarker () const {return m_->hidehintMarker_;}
bool Configuration::txtColor () const {return m_->txtColor_;}
bool Configuration::workedColor () const {return m_->workedColor_;}
bool Configuration::workedStriked () const {return m_->workedStriked_;}
bool Configuration::workedUnderlined () const {return m_->workedUnderlined_;}
bool Configuration::workedDontShow () const {return m_->workedDontShow_;}
bool Configuration::newCQZ () const {return m_->newCQZ_;}
bool Configuration::newCQZBand () const {return m_->newCQZBand_;}
bool Configuration::newCQZBandMode () const {return m_->newCQZBandMode_;}
bool Configuration::newITUZ () const {return m_->newITUZ_;}
bool Configuration::newITUZBand () const {return m_->newITUZBand_;}
bool Configuration::newITUZBandMode () const {return m_->newITUZBandMode_;}
bool Configuration::newDXCC () const {return m_->newDXCC_;}
bool Configuration::newState () const {return m_->newState_;}
/* CE3TSK 2026-10-03 (review): any new-one tier chosen - the zones included, which the autoselect's copy of this left out;
   grid as the operator chose it, not as a contest forces it */
bool Configuration::anyNewTierChosen () const
{
  return m_->newCQZ_ || m_->newITUZ_ || m_->newDXCC_ || m_->newState_ || newGridUserChoice () || m_->newPx_ || m_->newCall_;
}
bool Configuration::newDXCCBand () const {return m_->newDXCCBand_;}
bool Configuration::newStateBand () const {return m_->newStateBand_;}
bool Configuration::newStateBandMode () const {return m_->newStateBandMode_;}
bool Configuration::newDXCCBandMode () const {return m_->newDXCCBandMode_;}
bool Configuration::newCall () const {return m_->newCall_;}
bool Configuration::newCallBand () const {return m_->newCallBand_;}
bool Configuration::newCallBandMode () const {return m_->newCallBandMode_;}
bool Configuration::newPx () const {return m_->newPx_;}
bool Configuration::newPxBand () const {return m_->newPxBand_;}
bool Configuration::newPxBandMode () const {return m_->newPxBandMode_;}
bool Configuration::newGrid () const {return m_->newGrid_;}
bool Configuration::newGridBand () const {return m_->newGridBand_;}
bool Configuration::newGridBandMode () const {return m_->newGridBandMode_;}
/* CE3TSK */
bool Configuration::newGridUserChoice () const {return m_->specialOpSaved_ ? m_->savedSpecialOp_.newGrid : m_->newGrid_;}
Configuration::SpecialOperatingActivity Configuration::special_op_id () const {return m_->specialOp_;}
contest_rules::Rules Configuration::contest () const {return contest_rules_of (m_->specialOp_);}

/* CE3TSK: the name a contest is known by, used to head the log comment. One line per
   activity as more are supported; an empty string means no contest is running. */
QString Configuration::special_op_name () const
{
  /* every enumerator is listed and there is no default, so -Wswitch warns when an activity
     is added without deciding what it is called in the log. A warning only - the build sets
     -Wall -Wextra but not -Werror - so it has to be read, not relied on to stop anything. */
  switch (m_->specialOp_)
    {
    case SpecialOperatingActivity::WW_DIGI: return QString {"WW-Digi"};
    case SpecialOperatingActivity::ARRL_DIGI: return QString {"ARRL-Digi"};
    case SpecialOperatingActivity::YBDXPI: return QString {"YBDXPI-FT8"};
    case SpecialOperatingActivity::FT_CHALLENGE: return QString {"FT-Challenge"};
    case SpecialOperatingActivity::FT4_FIELD_DAY: return QString {"FT4-Field-Day"};   // CE3TSK 2026-12-15 (TODO.md 3.-392)
    case SpecialOperatingActivity::FT8_160M: return QString {"160m-FT8"};
    case SpecialOperatingActivity::DMC_FT8: return QString {"DMC-WW-FT8"};   // CE3TSK 2026-12-29 (TODO.md 3.-445)
    case SpecialOperatingActivity::NONE:
    case SpecialOperatingActivity::NA_VHF:
    case SpecialOperatingActivity::EU_VHF:
    case SpecialOperatingActivity::FIELD_DAY:
    case SpecialOperatingActivity::RTTY: break;
    }
  return QString {};
}

/* CE3TSK: the directional CQ a contest is called with - "CQ WW ..." for WW Digi. Transient:
   MainWindow drops it into the Directional CQ box on a change of activity and it is neither
   forced nor greyed afterwards, so it can be typed over. Exhaustive switch as above. */
QString Configuration::special_op_cq_direction () const
{
  switch (m_->specialOp_)
    {
    case SpecialOperatingActivity::WW_DIGI: return QString {"WW"};
    case SpecialOperatingActivity::ARRL_DIGI: return QString {"TEST"};   // the rules' own example: "CQ TEST N1SFE FN31"
    case SpecialOperatingActivity::YBDXPI: return QString {"WW"};   // the rules name no word; their guide puts participants in WSJT-X's WW Digi mode
    /* CE3TSK 2026-11-07, the operator: plain CQ, as WSJT-X runs it for this contest; it draws the stations outside the contest, who count */
    case SpecialOperatingActivity::FT_CHALLENGE: return QString {};
    /* CE3TSK 2026-12-15 (TODO.md 3.-392, decision 1): plain CQ in both - their rules name no word, and every station counts; not "FD",
       the ARRL Field Day's, whose own messages WSJT-X sends in that mode */
    case SpecialOperatingActivity::FT4_FIELD_DAY:
    case SpecialOperatingActivity::FT8_160M:
    case SpecialOperatingActivity::DMC_FT8: return QString {};   // (2026-12-29) "No special contest mode is needed", and anyone counts: plain CQ too
    case SpecialOperatingActivity::NONE:
    case SpecialOperatingActivity::NA_VHF:
    case SpecialOperatingActivity::EU_VHF:
    case SpecialOperatingActivity::FIELD_DAY:
    case SpecialOperatingActivity::RTTY: break;
    }
  return QString {};
}

/* CE3TSK 2026-11-03 (TODO.md 3.-226): what each contest asks of the program. Exhaustive switch and no default, so a contest added
   without deciding this draws -Wswitch. */
contest_rules::Rules contest_rules_of (Configuration::SpecialOperatingActivity activity)
{
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::WW_DIGI: return contest_rules::ww_digi ();
    case Configuration::SpecialOperatingActivity::ARRL_DIGI: return contest_rules::arrl_digi ();
    case Configuration::SpecialOperatingActivity::YBDXPI: return contest_rules::ybdxpi ();
    case Configuration::SpecialOperatingActivity::FT_CHALLENGE: return contest_rules::ft_challenge ();
    case Configuration::SpecialOperatingActivity::FT4_FIELD_DAY: return contest_rules::ft4_field_day ();   // CE3TSK 2026-12-15 (TODO.md 3.-392)
    case Configuration::SpecialOperatingActivity::FT8_160M: return contest_rules::ft8_160m ();
    case Configuration::SpecialOperatingActivity::DMC_FT8: return contest_rules::dmc_ft8 ();   // CE3TSK 2026-12-29 (TODO.md 3.-445)
    case Configuration::SpecialOperatingActivity::NONE:
    case Configuration::SpecialOperatingActivity::NA_VHF:
    case Configuration::SpecialOperatingActivity::EU_VHF:
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
    case Configuration::SpecialOperatingActivity::RTTY: break;
    }
  return {};
}

/* CE3TSK: QSO points for a contest that scores by distance. Exhaustive switch and no
   default, so a contest added without a scoring rule draws -Wswitch. WW Digi scores one
   point per started 3000 km: 1 point below 3000, 2 to 5999, and so on. The maximum falls
   out of the geometry rather than a clamp - azdist returns 20400 km for exact antipodes,
   which is 7, and nothing on Earth is further. */
int contest_points (Configuration::SpecialOperatingActivity activity, int distanceKm)
{
  if (distanceKm < 0 && !contest_rules_of (activity).missingGridScores) return 0;   // distance not known, so nothing is scored
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::WW_DIGI: return 1 + distanceKm / 3000;
    /* CE3TSK 2026-11-04: rule 5.1 and 5.2: one point, plus one for each 500 km rounded up, and at least one for the distance:
       1,565 km is 1 + 4 = 5, under 500 km is 1 + 1 = 2, and the antipodes' 20400 km are 42 */
    case Configuration::SpecialOperatingActivity::ARRL_DIGI: return 1 + qMax (1, (distanceKm + 499) / 500);
    case Configuration::SpecialOperatingActivity::YBDXPI: return 0;   // from the call, not the distance: contestpoints.h
    /* CE3TSK 2026-11-07: its rules, "1 point plus 1 additional point for each 3000 km" between the grid square centres, WW Digi's: 5541 km is 2.
       A missing grid is 1 point (its FAQ), and so is an unknown distance: -1 counts as 0 km. */
    case Configuration::SpecialOperatingActivity::FT_CHALLENGE: return 1 + qMax (0, distanceKm) / 3000;
    /* CE3TSK 2026-12-15 (TODO.md 3.-392): both rules, "1 point per kilometre" between the centres of the two 4 character squares, "10 points" in
       the same square. The program's own distance (the operator: "just reuse the existing JTDX calculation"), not their sphere of 6378.16 km:
       up to about half a percent apart. Two squares the same are 0 km apart and two different ones about 111 km or more (near the poles
       less, never 0), so 0 km is the same square. */
    case Configuration::SpecialOperatingActivity::FT4_FIELD_DAY:
    case Configuration::SpecialOperatingActivity::FT8_160M:
    /* (2026-12-29, TODO.md 3.-445) and the DMC WW FT8's rule 8, word for word; a member's 50 are added by the call (contestpoints.h dmc_points ()) */
    case Configuration::SpecialOperatingActivity::DMC_FT8: return 0 == distanceKm ? 10 : distanceKm;
    case Configuration::SpecialOperatingActivity::NONE:
    case Configuration::SpecialOperatingActivity::NA_VHF:
    case Configuration::SpecialOperatingActivity::EU_VHF:
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
    case Configuration::SpecialOperatingActivity::RTTY: break;
    }
  return 0;
}

/* CE3TSK 2026-12-15 (TODO.md 3.-392): the rank's scale. The rank is ContestPointsBase + 2 x this (priorities.h), so this must stay small: in
   the four contests before these two it is the points themselves, unchanged. Where a point is a kilometre:
     the FT4 Field Day (decision 3): ARRL Digi's points of the distance, 1 + one for each 500 km started, at least 2 - 2 to 42, ranked
       36 to 119 as ARRL Digi has been since 2026-11-04; no multiplier tier stands above them in this contest.
     the 160m FT8 (decision 2): 1 + one for each full 1000 km, at most 8 - so 51 with LoTW, under the new square's 52 (NewField): a
       new square heads the chain, then the distance, finer than WW Digi's 3000 km steps, under which nearly every 160 m QSO would rank
       alike.
     the DMC WW FT8 (2026-12-29, TODO.md 3.-445): how many new multipliers first (square, country, DMC station: each adds the whole sum of the
       points once more), then the 160m's steps of the distance: 9 for each multiplier + 1 to 8 - ranked 36 to 105, from 54 with a multiplier. */
int contest_rank_points (Configuration::SpecialOperatingActivity activity, int distanceKm, int newMultipliers)
{
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::FT4_FIELD_DAY:
      return distanceKm < 0 ? 0 : contest_points (Configuration::SpecialOperatingActivity::ARRL_DIGI, distanceKm);
    case Configuration::SpecialOperatingActivity::FT8_160M: return distanceKm < 0 ? 0 : qMin (8, 1 + distanceKm / 1000);
    case Configuration::SpecialOperatingActivity::DMC_FT8: return distanceKm < 0 ? 0 : 9 * newMultipliers + qMin (8, 1 + distanceKm / 1000);
    case Configuration::SpecialOperatingActivity::WW_DIGI:
    case Configuration::SpecialOperatingActivity::ARRL_DIGI:
    case Configuration::SpecialOperatingActivity::YBDXPI:
    case Configuration::SpecialOperatingActivity::FT_CHALLENGE:
    case Configuration::SpecialOperatingActivity::NONE:
    case Configuration::SpecialOperatingActivity::NA_VHF:
    case Configuration::SpecialOperatingActivity::EU_VHF:
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
    case Configuration::SpecialOperatingActivity::RTTY: break;
    }
  return contest_points (activity, distanceKm);
}

/* (2026-12-15) the largest is the antipodes': azdist says 20400 km for them (contest_points () above) - 7 in WW Digi, 42 in ARRL Digi, 20400 here */
int contest_points_digits (Configuration::SpecialOperatingActivity activity)
{
  return QString::number (contest_points (activity, 20400)).size ();
}

QString contest_points_tag (int points, int digits)
{
  return points > 0 ? QString {" %1p"}.arg (points, digits) : QString {" "} + QString {"--"}.rightJustified (digits + 1);
}

int Configuration::special_op_points (int distanceKm) const
{
  return contest_points (m_->specialOp_, distanceKm);
}

/* CE3TSK: the one distance implementation. azdist is a spheroidal geodesic on the Clarke
   1866 ellipsoid; a spherical approximation differs by up to half a percent, tens of km at
   DX distances, which would move QSOs across the 3000 km point boundaries. (Since 2026-10-14
   geodist answers from a sphere where the ellipsoid formula is not finite, says 20004 km or more, or
   the sphere says 19990 km or more: near the antipode, where the formula was wrong by up to 2588 km and
   the sphere is within about 13 km - far beyond any 3000 km boundary -, and for some pairs of nearly
   the same point, near a pole or written across 180 degrees.)

   fourCharOnly is what a contest needs: the exchange carries 4 characters, so scoring from
   a 6 character home grid would compute a distance the other station cannot reproduce from
   what we sent him. azdist itself needs no change - a blank padded 4 character grid is
   already resolved as "ll55", the centre of subsquare ll, which sits 2.5' west and 1.25'
   south of the true square centre. Both endpoints shift the same way so the error largely
   cancels: FF46 to BK29 differs by 0.5 km from a true centre calculation. */
QString contest_grid (QString const& grid, bool fourCharOnly)
{
  return fourCharOnly ? grid.left (4) : grid;
}

std::vector<Configuration::SpecialOperatingActivity> contests_offered ()
{
  return {Configuration::SpecialOperatingActivity::WW_DIGI, Configuration::SpecialOperatingActivity::ARRL_DIGI, Configuration::SpecialOperatingActivity::YBDXPI, Configuration::SpecialOperatingActivity::FT_CHALLENGE
          , Configuration::SpecialOperatingActivity::FT4_FIELD_DAY, Configuration::SpecialOperatingActivity::FT8_160M   // CE3TSK 2026-12-15 (TODO.md 3.-392)
          , Configuration::SpecialOperatingActivity::DMC_FT8};   // CE3TSK 2026-12-29 (TODO.md 3.-445)
}

/* CE3TSK 2026-11-05 (TODO.md 3.-235): what a contest's Cabrillo file says. Exhaustive switch, no default. */
cabrillo::Contest contest_cabrillo (Configuration::SpecialOperatingActivity activity)
{
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::WW_DIGI: return cabrillo::ww_digi ();
    case Configuration::SpecialOperatingActivity::ARRL_DIGI: return cabrillo::arrl_digi ();
    case Configuration::SpecialOperatingActivity::YBDXPI: return cabrillo::ybdxpi ();
    case Configuration::SpecialOperatingActivity::FT_CHALLENGE: return cabrillo::ft_challenge ();   // CE3TSK 2026-11-07: its exchange has the report too
    case Configuration::SpecialOperatingActivity::FT4_FIELD_DAY: return cabrillo::ft4_field_day ();   // CE3TSK 2026-12-15 (TODO.md 3.-392)
    case Configuration::SpecialOperatingActivity::FT8_160M: return cabrillo::ft8_160m ();
    case Configuration::SpecialOperatingActivity::DMC_FT8: return cabrillo::dmc_ft8 ();   // CE3TSK 2026-12-29 (TODO.md 3.-445)
    case Configuration::SpecialOperatingActivity::NONE:
    case Configuration::SpecialOperatingActivity::NA_VHF:
    case Configuration::SpecialOperatingActivity::EU_VHF:
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
    case Configuration::SpecialOperatingActivity::RTTY: break;
    }
  return {};
}

contest_score::Score contest_log_score (contest_rules::Rules const& rules, Configuration::SpecialOperatingActivity activity, QList<contest_score::Qso> const& qsos
                                         , CountryDat& countries, QString const& myCall, QString const& myGrid)
{
  if (rules.dmcScore)   /* CE3TSK 2026-12-29 (TODO.md 3.-445): from the distance and the call */
    return contest_qso::dmc_score (qsos, countries, [&] (QString const& g) {return contest_points (activity, grid_distance_km (myGrid, g, true));});
  return rules.prefixCountryMultipliers   /* CE3TSK 2026-11-04: its points come from the call */
    ? contest_qso::ybdxpi_score (qsos, countries, myCall)
    : contest_score::sum (qsos, [&] (QString const& g) {
      return contest_points (activity, grid_distance_km (myGrid, g, true));
    }, rules.fieldMultipliers, rules.missingGridScores, rules.squareMultipliers);   // (2026-12-15) or the square
}

/* CE3TSK: filename stem for the contest's own log. Exhaustive switch, no default. */
QString contest_log_slug (Configuration::SpecialOperatingActivity activity)
{
  switch (activity)
    {
    case Configuration::SpecialOperatingActivity::WW_DIGI: return QString {"ww-digi"};
    case Configuration::SpecialOperatingActivity::ARRL_DIGI: return QString {"arrl-digi"};
    case Configuration::SpecialOperatingActivity::YBDXPI: return QString {"ybdxpi"};
    case Configuration::SpecialOperatingActivity::FT_CHALLENGE: return QString {"ft-challenge"};
    case Configuration::SpecialOperatingActivity::FT4_FIELD_DAY: return QString {"ft4-field-day"};   // CE3TSK 2026-12-15 (TODO.md 3.-392)
    case Configuration::SpecialOperatingActivity::FT8_160M: return QString {"160m-ft8"};
    case Configuration::SpecialOperatingActivity::DMC_FT8: return QString {"dmc-ww-ft8"};   // CE3TSK 2026-12-29 (TODO.md 3.-445)
    case Configuration::SpecialOperatingActivity::NONE:
    case Configuration::SpecialOperatingActivity::NA_VHF:
    case Configuration::SpecialOperatingActivity::EU_VHF:
    case Configuration::SpecialOperatingActivity::FIELD_DAY:
    case Configuration::SpecialOperatingActivity::RTTY: break;
    }
  return QString {};
}

/* (2026-11-13, TODO.md 3.-253) contest_period () and contest_log_filename () - a contest log named by the QSO's year, then year and
   month (3.-252) - are gone: a contest log is a session's file (contestsession.h), which MainWindow chooses and keeps. */

namespace
{
  /* both distances azdist gives, km and miles; false when either grid is missing (CE3TSK 2026-10-05: shared by
     grid_distance_km and grid_distance_text) */
  bool grid_distances (QString const& myGrid, QString const& hisGrid, bool fourCharOnly, int& km, int& miles, int& azimuth)
  {
    QString const mine = contest_grid (myGrid, fourCharOnly);
    QString const his = contest_grid (hisGrid, fourCharOnly);
    if (mine.isEmpty () || his.isEmpty ()) return false;
    /* buffers of the 8 characters azdist reads (it pads copies of its own since 2026-10-14, TODO 3.-69,
       and no longer writes into these) */
    QByteArray a = (mine + "        ").left (8).toLatin1 ();
    QByteArray b = (his + "        ").left (8).toLatin1 ();
    double utch = 0.0;
    int nEl = 0, nHotAz = 0, nHotABetter = 0;
    km = miles = azimuth = 0;
    azdist_ (a.data (), b.data (), &utch, &azimuth, &nEl, &miles, &km, &nHotAz, &nHotABetter, 8, 8);
    return true;
  }
}

int grid_distance_km (QString const& myGrid, QString const& hisGrid, bool fourCharOnly)
{
  int km, miles, az;
  return grid_distances (myGrid, hisGrid, fourCharOnly, km, miles, az) ? km : -1;
}

bool grid_distance_azimuth (QString const& myGrid, QString const& hisGrid, bool fourCharOnly, int& km, int& miles, int& azimuth)
{
  return grid_distances (myGrid, hisGrid, fourCharOnly, km, miles, azimuth);
}

QString grid_distance_text (QString const& myGrid, QString const& hisGrid, bool fourCharOnly, bool miles)
{
  int km, mi, az;
  if (!grid_distances (myGrid, hisGrid, fourCharOnly, km, mi, az)) return {};
  return miles ? QString::asprintf ("%d mi", mi) : QString::asprintf ("%d km", km);   // as the DX panel writes it
}
bool Configuration::newPotential () const {return m_->newPotential_;}
bool Configuration::clear_DX () const {return m_->clear_DX_;}
bool Configuration::clear_DX_exit () const {return m_->clear_DX_exit_;}
bool Configuration::miles () const {return m_->miles_;}
bool Configuration::scroll () const {return m_->scroll_;}
int Configuration::watchdog () const {return m_->watchdog_;}
int Configuration::tunetimer () const {return m_->tunetimer_;}
bool Configuration::TX_messages () const {return m_->TX_messages_;}
bool Configuration::hide_TX_messages () const {return m_->hide_TX_messages_;}
bool Configuration::decode_at_52s () const {return m_->decode_at_52s_;}
bool Configuration::beepOnMyCall () const {return m_->beepOnMyCall_;}
bool Configuration::beepOnNewCQZ () const {return m_->beepOnNewCQZ_;}
bool Configuration::beepOnNewITUZ () const {return m_->beepOnNewITUZ_;}
bool Configuration::beepOnNewDXCC () const {return m_->beepOnNewDXCC_;}
bool Configuration::beepOnNewState () const {return m_->beepOnNewState_;}
bool Configuration::beepOnNewGrid () const {return m_->beepOnNewGrid_;}
bool Configuration::beepOnNewCall () const {return m_->beepOnNewCall_;}
bool Configuration::beepOnNewPx () const {return m_->beepOnNewPx_;}
bool Configuration::beepOnFirstMsg () const {return m_->beepOnFirstMsg_;}
bool Configuration::split_mode () const {return m_->split_mode ();}
bool Configuration::split_emulated () const
{
  return m_->split_mode () && TransceiverFactory::split_mode_emulate == m_->rig_params_.split_mode;
}
QString Configuration::udp_server_name () const {return m_->udp_server_name_;}
auto Configuration::udp_server_port () const -> port_type {return m_->udp_server_port_;}
QString Configuration::udp2_server_name () const {return m_->udp2_server_name_;}
auto Configuration::udp2_server_port () const -> port_type {return m_->udp2_server_port_;}
QString Configuration::tcp_server_name () const {return m_->tcp_server_name_;}
auto Configuration::tcp_server_port () const -> port_type {return m_->tcp_server_port_;}
bool Configuration::accept_udp_requests () const {return m_->accept_udp_requests_;}
bool Configuration::enable_udp1_adif_sending () const {return m_->enable_udp1_adif_sending_;}
bool Configuration::enable_udp2_broadcast () const {return m_->enable_udp2_broadcast_;}
bool Configuration::enable_tcp_connection () const {return m_->enable_tcp_connection_;}
bool Configuration::write_decoded () const {return m_->write_decoded_;}
bool Configuration::write_decoded_debug () const {return m_->write_decoded_debug_;}
bool Configuration::phantomDecodeGridMark () const {return m_->phantomDecodeGridMark_;}
bool Configuration::phantomDecodeGridNoAnswer () const {return m_->phantomDecodeGridNoAnswer_;}
bool Configuration::phantomDecodeRoverMark () const {return m_->phantomDecodeRoverMark_;}
bool Configuration::phantomDecodeRoverNoAnswer () const {return m_->phantomDecodeRoverNoAnswer_;}
bool Configuration::phantomDecodePortableMark () const {return m_->phantomDecodePortableMark_;}
bool Configuration::phantomDecodeWhereMark () const {return m_->phantomDecodeWhereMark_;}
bool Configuration::udpWindowToFront () const {return m_->udpWindowToFront_;}
bool Configuration::udpWindowRestore () const {return m_->udpWindowRestore_;}
Bands * Configuration::bands () {return &m_->bands_;}
Bands const * Configuration::bands () const {return &m_->bands_;}
StationList * Configuration::stations () {return &m_->stations_;}
StationList const * Configuration::stations () const {return &m_->stations_;}
IARURegions::Region Configuration::region () const {return m_->region_;}
/* CE3TSK: while a contest is selected this hands out the contest list. Five of the seven
   callers in MainWindow ask at the point of use and so follow with no change; only the band
   combo's model and the LiveFrequencyValidator capture the pointer, and refreshSpecialOp()
   rebinds those two. Swapping only the combo would leave best_working_frequency() and the
   band change path on the everyday list - the dropdown and the radio disagreeing. */
FrequencyList_v2 * Configuration::frequencies ()
{
  return m_->specialOp_ != SpecialOperatingActivity::NONE ? &m_->contest_frequencies_ : &m_->frequencies_;
}
FrequencyList_v2 const * Configuration::frequencies () const
{
  return m_->specialOp_ != SpecialOperatingActivity::NONE ? &m_->contest_frequencies_ : &m_->frequencies_;
}
/* the everyday list, whatever the activity - the scheduler and anything else that must not
   follow a contest */
FrequencyList_v2 * Configuration::base_frequencies () {return &m_->frequencies_;}
QStringListModel * Configuration::macros () {return &m_->macros_;}
QStringListModel const * Configuration::macros () const {return &m_->macros_;}
QDir Configuration::save_directory () const {return m_->save_directory_;}
QString Configuration::rig_name () const {return m_->rig_params_.rig_name;}
bool Configuration::pwrBandTxMemory () const {return m_->pwrBandTxMemory_;}
bool Configuration::pwrBandTuneMemory () const {return m_->pwrBandTuneMemory_;}

TransceiverFactory::Capabilities::PortType Configuration::current_port_type () const
{
  return m_->last_port_type_;
}

bool Configuration::is_transceiver_online () const
{
  return m_->rig_active_;
}

bool Configuration::is_dummy_rig () const
{
  return m_->rig_is_dummy_;
}

bool Configuration::is_tci () const
{
  return m_->is_tci_;
}

bool Configuration::transceiver_online ()
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_online: " << m_->cached_rig_state_;
#endif

  return m_->have_rig ();
}

int Configuration::transceiver_resolution () const
{
  return m_->rig_resolution_;
}

void Configuration::transceiver_offline ()
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_offline:" << m_->cached_rig_state_;
#endif

  m_->close_rig ();
}

void Configuration::transceiver_frequency (Frequency f)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_frequency:" << f << m_->cached_rig_state_;
#endif
  m_->transceiver_frequency (f);
}

void Configuration::transceiver_tx_frequency (Frequency f)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_tx_frequency:" << f << m_->cached_rig_state_;
#endif

  m_->transceiver_tx_frequency (f);
}

void Configuration::transceiver_mode (MODE mode)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_mode:" << mode << m_->cached_rig_state_;
#endif

  m_->transceiver_mode (mode);
}

void Configuration::transceiver_ptt (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_ptt:" << on << m_->cached_rig_state_;
#endif

  m_->transceiver_ptt (on);
}

void Configuration::transceiver_ft4_mode (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_ft4_mode:" << on << m_->cached_rig_state_;
#endif

  m_->transceiver_ft4_mode (on);
}

void Configuration::transceiver_audio (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_audio:" << on << m_->cached_rig_state_;
#endif

  m_->transceiver_audio (on);
}

void Configuration::transceiver_tune (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_tune:" << on << m_->cached_rig_state_;
#endif

  m_->transceiver_tune (on);
}

void Configuration::transceiver_period (double period)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_period:" << period << m_->cached_rig_state_;
#endif

  m_->transceiver_period (period);
}

void Configuration::transceiver_blocksize (qint32 blocksize)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_blocksize:" << blocksize << m_->cached_rig_state_;
#endif

  m_->transceiver_blocksize (blocksize);
}

void Configuration::transceiver_modulator_start(unsigned symbolslength, double framespersymbol, double trfrequency,
                     double tonespacing, bool synchronize, double dbsnr, double trperiod)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_modulator_start:" << symbolslength << m_->cached_rig_state_;
#endif

  m_->transceiver_modulator_start(symbolslength,framespersymbol,trfrequency,tonespacing,synchronize,dbsnr,trperiod);
}

void Configuration::transceiver_modulator_stop (bool on)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_stop:" << on << m_->cached_rig_state_;
#endif

  m_->transceiver_modulator_stop (on);
}

void Configuration::transceiver_spread (double spread)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_spread:" << spread << m_->cached_rig_state_;
#endif

  m_->transceiver_spread (spread);
}

void Configuration::transceiver_nsym (qint32 nsym)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_nsym:" << nsym << m_->cached_rig_state_;
#endif

  m_->transceiver_nsym (nsym);
}

void Configuration::transceiver_trfrequency (double trfrequency)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_trfrequency:" << trfrequency << m_->cached_rig_state_;
#endif

  m_->transceiver_trfrequency (trfrequency);
}

void Configuration::transceiver_txvolume (qreal txvolume)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::transceiver_txvolume:" << txvolume << m_->cached_rig_state_;
#endif

  m_->transceiver_txvolume (txvolume);
}

void Configuration::sync_transceiver (bool force_signal, bool enforce_mode_and_split)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::sync_transceiver: force signal:" << force_signal << "enforce_mode_and_split:" << enforce_mode_and_split << m_->cached_rig_state_;
#endif

  m_->sync_transceiver (force_signal);
  if (!enforce_mode_and_split)
    {
      m_->transceiver_tx_frequency (0);
    }
}

bool Configuration::valid_udp2 () const
{
  auto server_name = m_->udp2_server_name_;
  auto port_number = m_->udp2_server_port_;
  return(!(server_name.trimmed().isEmpty() || port_number == 0));
}

namespace
{
#if defined (Q_OS_MAC)
  char const * app_root = "/../../../";
#else
  char const * app_root = "/../";
#endif
  QString doc_path ()
  {
#if CMAKE_BUILD
    if (QDir::isRelativePath (CMAKE_INSTALL_DOCDIR))
      {
        return QApplication::applicationDirPath () + app_root + CMAKE_INSTALL_DOCDIR;
      }
    return CMAKE_INSTALL_DOCDIR;
#else
    return QApplication::applicationDirPath ();
#endif
  }

  QString data_path ()
  {
#if CMAKE_BUILD
    if (QDir::isRelativePath (CMAKE_INSTALL_DATADIR))
      {
        return QApplication::applicationDirPath () + app_root + CMAKE_INSTALL_DATADIR + QChar {'/'} + CMAKE_PROJECT_NAME;
      }
    return CMAKE_INSTALL_DATADIR;
#else
    return QApplication::applicationDirPath ();
#endif
  }
}

Configuration::impl::impl (Configuration * self, QNetworkAccessManager * network_manager, QSettings * settings, QWidget * parent)
  : QDialog {parent}
  , self_ {self}
  , ui_ {new Ui::configuration_dialog}
  , settings_ {settings}
  , doc_dir_ {doc_path ()}
  , data_dir_ {data_path ()}
  , network_manager_ {network_manager}
  , restart_sound_input_device_ {false}
  , restart_sound_output_device_ {false}
  , restart_tci_device_ {false}
  , frequencies_ {&bands_}
  , next_frequencies_ {&bands_}
  , contest_frequencies_ {&bands_}          /* CE3TSK */
  , next_contest_frequencies_ {&bands_}     /* CE3TSK */
  , stations_ {&bands_}
  , next_stations_ {&bands_}
  , current_offset_ {0}
  , current_tx_offset_ {0}
  , frequency_dialog_ {new FrequencyDialog {&regions_, &modes_, this}}
  /* CE3TSK: the contest table and its insert dialog see only FT8 and FT4. The proxy is set
     up in the constructor body, where modes_ is a live source model. */
  , contest_frequency_dialog_ {nullptr}
  , station_dialog_ {new StationDialog {&next_stations_, &bands_, this}}
  , last_port_type_ {TransceiverFactory::Capabilities::none}
  , rig_is_dummy_ {false}
  , is_tci_ {false}
  , rig_active_ {false}
  , have_rig_ {false}
  , rig_changed_ {false}
  , rig_resolution_ {0}
  , transceiver_command_number_ {0}
  , default_audio_input_device_selected_ {false}
  , default_audio_output_device_selected_ {false}
{
  ui_->setupUi (this);
  contest_colors_note_ = ui_->labContestColors->text ();   // CE3TSK 2026-11-04 (TODO.md 3.-233): translated, its %1 still in it
  /* CE3TSK 2026-10-19 (TODO.md 3.-144): every page in a scroll area, so the dialog fits a small screen (settingsfit.h);
     a page is found by settings_fit::page_index () now - QTabWidget::indexOf () knows only the scroll areas */
  settings_fit::scroll_pages (ui_->configuration_tabs);
  /* the rig list no narrower than 16 characters - not its longest rig name, some 330 px at 11 pt, which would set the
     dialog's width (settings_fit measures every page as it is now); its list opens as wide as its names */
  ui_->rig_combo_box->setMinimumContentsLength (16);
  wrap_tooltips (this);   /* CE3TSK: Qt does not word-wrap a plain tooltip, see tooltip_wrap.hpp */
  /* CE3TSK 2026-11-12 (TODO.md 3.-246): Notifications - a swatch whose two colours would be hard to read on a decoded line
     gets a dashed frame and a tooltip with the ratio (swatchcontrast.h): the 42 of the tiers, the 7 others and (2026-11-21) the 3 of
     a LoTW user worked but not LoTW-confirmed. The
     text of a swatch with no text colour of its own (Tx messages) is the transmitted line's, convert_dark ("#000000"):
     black, in the dark style #e6dcd2. The ratio is rounded DOWN to the tenth - a pair at 2.97:1 is marked, and "3.0:1"
     would contradict "less than 3:1" - and written with a point in every language, as the "3:1" beside it (QLocale ()
     is the system's, not the program's language: main.cpp sets no default). */
  {
    auto * const marker = new swatch_contrast::Marker {
        [this] {return QColor {Radio::convert_dark ("#000000", useDarkStyle_)};},
        [this] (double r) {
          return wrap_tooltip (tr ("Hard to read: this text color stands only %1:1 against its background, less than 3:1. "
                                   "The Recommended colors button restores colors that read well.").arg (std::floor (r * 10.) / 10., 0, 'f', 1));
        },
        this};
    for (auto const& t : tiers)
      for (auto const s : t.samples) (ui_.data ()->*s)->installEventFilter (marker);
    for (QLabel * const l : {ui_->labCQ, ui_->labMyCall, ui_->labStandardCall, ui_->labTx, ui_->labWorkedCall, ui_->labWorkedMcCall,
                             ui_->labWorkedScCall, ui_->labUnconfirmed, ui_->labMcUnconfirmed, ui_->labScUnconfirmed,
                             ui_->labConfirmed, ui_->labMcConfirmed, ui_->labScConfirmed})
      l->installEventFilter (marker);
  }
  call_tooltip_ = ui_->callsign_line_edit->toolTip ();   // CE3TSK 2026-10-04: refresh_own_marks adds to them
  /* CE3TSK 2026-10-04 (review item 9): the tier boxes, one table - a tier cascades to the three under it, a child
     stages its value; and while a contest is being left (leaving_contest ()) a child clicked goes into the operator's
     own set as well, so OK keeps it even if its tier is turned off afterwards */
  for (auto const& t : tiers)
    {
      connect (ui_.data ()->*t.self.box, &QCheckBox::clicked, this, [this, &t] (bool on) {cascade (t, on);});
      for (auto const * o : {&t.band, &t.band_mode, &t.beep})
        if (o->next || o->parked)   // the grid and call beeps: nothing to stage, nothing to record
          connect (ui_.data ()->*o->box, &QCheckBox::clicked, this, [this, o] (bool on) {
              if (o->parked && leaving_contest ()) dlgEntrySpecialOp_.*o->parked = on;
              if (!o->next) return;
              this->*o->next = on;
              refresh_samples ();   // CE3TSK 2026-10-03: every sample from the staged values (item 10)
            });
    }
  grid_tooltip_ = ui_->grid_line_edit->toolTip ();

  {
    ui_->configuration_dialog_button_box->button(QDialogButtonBox::Ok)->setText(tr("&OK"));
    ui_->configuration_dialog_button_box->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    // Create a temporary directory in a suitable location
    QString temp_location {QStandardPaths::writableLocation (QStandardPaths::TempLocation)};
    if (!temp_location.isEmpty ())
      {
        temp_dir_.setPath (temp_location);
      }

    bool ok {false};
    QString unique_directory {QApplication::applicationName ()};
    do
      {
        if (!temp_dir_.mkpath (unique_directory)
            || !temp_dir_.cd (unique_directory))
          {
            JTDXMessageBox::critical_message (this, "JTDX", tr ("Create temporary directory error: ") + temp_dir_.absolutePath ());
            throw std::runtime_error {"Failed to create a temporary directory"};
          }
        if (!temp_dir_.isReadable () || !(ok = QTemporaryFile {temp_dir_.absoluteFilePath ("test")}.open ()))
          {
            if (JTDXMessageBox::Cancel == JTDXMessageBox::critical_message (this, "JTDX",
                                                              tr ("Create temporary directory error:\n%1\n"
                                                                  "Another application may be locking the directory").arg (temp_dir_.absolutePath ()),"","",
                                                              JTDXMessageBox::Retry | JTDXMessageBox::Cancel))
              {
                throw std::runtime_error {"Failed to create a usable temporary directory"};
              }
            temp_dir_.cdUp ();  // revert to parent as this one is no good
          }
      }
    while (!ok);
  }

  {
    // Find a suitable data file location
    QDir data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    if (!data_dir.mkpath ("."))
      {
        JTDXMessageBox::critical_message (this, "JTDX", tr ("Create data directory error: ") + data_dir.absolutePath ());
        throw std::runtime_error {"Failed to create data directory"};
      }

    // Make sure the default save directory exists
    QString save_dir {"save"};
    default_save_directory_ = data_dir;
    if (!default_save_directory_.mkpath (save_dir) || !default_save_directory_.cd (save_dir))
      {
        JTDXMessageBox::critical_message (this, "JTDX", tr ("Create Directory", "Cannot create directory \"") +
                               default_save_directory_.absoluteFilePath (save_dir) + "\".");
        throw std::runtime_error {"Failed to create save directory"};
      }

    // we now have a deafult save path that exists

    // make sure samples directory exists
    QString samples_dir {"samples"};
    if (!default_save_directory_.mkpath (samples_dir))
      {
        JTDXMessageBox::critical_message (this, "JTDX", tr ("Create Directory", "Cannot create directory \"") +
                               default_save_directory_.absoluteFilePath (samples_dir) + "\".");
        throw std::runtime_error {"Failed to create save directory"};
      }

    // copy in any new sample files to the sample directory
    QDir dest_dir {default_save_directory_};
    dest_dir.cd (samples_dir);
    
    QDir source_dir {":/" + samples_dir};
    source_dir.cd (save_dir);
    source_dir.cd (samples_dir);
    auto list = source_dir.entryInfoList (QStringList {{"*.wav"}}, QDir::Files | QDir::Readable);
    Q_FOREACH (auto const& item, list)
      {
        if (!dest_dir.exists (item.fileName ()))
          {
            QFile file {item.absoluteFilePath ()};
            file.copy (dest_dir.absoluteFilePath (item.fileName ()));
          }
      }
  }

  // this must be done after the default paths above are set
  read_settings ();

  //
  // validation
  //
  ui_->callsign_line_edit->setValidator (new QRegExpValidator {QRegExp {"[A-Za-z0-9/-]+"}, this});
  ui_->grid_line_edit->setValidator (new QRegExpValidator {QRegExp {"[A-Ra-r]{1,1}|[A-Ra-r]{2,2}|[A-Ra-r]{2,2}[0-9]{1,1}|[A-Ra-r]{2,2}[0-9]{2,2}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{1,1}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}[0-9]{1,1}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}[0-9]{2,2}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}[0-9]{2,2}[A-Xa-x]{1,1}|[A-Ra-r]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}[0-9]{2,2}[A-Xa-x]{2,2}"}, this});   // CE3TSK: 12 characters from 2026-10-04 (IO91wm99aa00), 10 again since 2026-10-14 - stock's, and what PSK Reporter gets (my_grid_full)
  ui_->logTime_line_edit->setValidator (new QRegExpValidator {QRegExp {"[0-9]+"}, this});
  ui_->content_line_edit->setValidator (new QRegExpValidator {QRegExp {"[A-Za-z0-9,]+"}, this});
  ui_->countries_line_edit->setValidator (new QRegExpValidator {QRegExp {"[A-Za-z0-9,/*]+"}, this});
  ui_->callsigns_line_edit->setValidator (new QRegExpValidator {QRegExp {"[A-Za-z0-9,]+"}, this});
  ui_->add_macro_line_edit->setValidator (new QRegExpValidator {message_alphabet, this});

  ui_->udp_server_port_spin_box->setMinimum (1);
  ui_->udp_server_port_spin_box->setMaximum (std::numeric_limits<port_type>::max ());
  ui_->tcp_server_port_spin_box->setMinimum (1);
  ui_->tcp_server_port_spin_box->setMaximum (std::numeric_limits<port_type>::max ());
  ui_->udp2_server_port_spin_box->setMinimum (1);
  ui_->udp2_server_port_spin_box->setMaximum (std::numeric_limits<port_type>::max ());

  // Dependent checkboxes 
  usStatesPending_ = usStates_;   // CE3TSK: the boxes under Show DXCC names, checked and enabled, in one place
  on_countryName_check_box_clicked (countryName_);

  // CE3TSK: data file updates - exactly one of complete() or error() arrives per download
  for (FileDownload * download : {&cty_download_, &lotw_download_, &license_download_, &call3_download_, &eqsl_download_, &dmc_download_, &dmc_stations_download_})
    {
      connect (download, &FileDownload::complete, this, [this, download] (QString const& file) {
          if (download == &call3_download_)   // (3.-202) the version a download brought, for the label (call3file.h)
            {
              QFile f {file};
              SettingsGroup g {settings_, "Configuration"};   // where read_settings () reads ours
              settings_->setValue (contest_profile::own_key (call3_file::downloaded_key),
                                   f.open (QIODevice::ReadOnly) ? call3_file::version (f.read (4096)) : QDate {});
            }
          if (download == &eqsl_download_)   // (3.-286) a good list: an automatic download's failure and its wait are over
            {
              eqsl_members_error_.clear ();
              SettingsGroup g {settings_, "Configuration"};
              settings_->remove (contest_profile::own_key ("EqslMembersNextTry"));
            }
          update_data_file_labels ();
          // (3.-199) CALL3.TXT is read where it is used - Lookup at each look-up, the decoder at its start: nothing to reload
          // (3.-293, the review) eQSL's member list its own news: the log is not read again for it - its weekly download did,
          // three quarters into a period
          if (download == &eqsl_download_) Q_EMIT self_->eqsl_members_updated ();
          else if (download != &call3_download_) Q_EMIT self_->data_files_updated ();
        });
      connect (download, &FileDownload::error, this, [this, download] (FileDownload::Failure failure, QString const& detail) {
          if (download == &eqsl_download_ && eqsl_members_automatic_)
            {
              /* (3.-286) the program's own download of eQSL's list: never a message box during operation - the reason on
                 the list's row, tried again after 6 hours, or at a Retry-After's time (a minute at least, a day at most) */
              eqsl_members_error_ = data_file_failure (failure, detail);
              auto const now = QDateTime::currentDateTimeUtc ();
              auto const retry = eqsl_download_.retry_after ();
              {
                SettingsGroup g {settings_, "Configuration"};
                settings_->setValue (contest_profile::own_key ("EqslMembersNextTry"),
                                     retry.isValid () ? qBound (now.addSecs (60), retry, now.addDays (1)) : now.addSecs (6 * 3600));
              }
              update_data_file_labels ();
              return;
            }
          update_data_file_labels ();
          data_file_download_failed (download == &cty_download_ ? cty_file_name
                                     : download == &lotw_download_ ? lotw_file_name
                                     : download == &license_download_ ? license_file_name
                                     : download == &dmc_download_ ? dmc_file_name
                                     : download == &dmc_stations_download_ ? dmc_stations_file_name
                                     : download == &eqsl_download_ ? eqsl_members::file_name : call3_file::file_name, failure, detail);
        });
    }

  // CE3TSK 2026-11-21 (TODO.md 3.-280): Club Log's confirmed QSOs - exactly one of complete() or error() per start
  clublog_token_ = club_log::read_token (clublog_token_file ());
  connect (&clublog_download_, &FileDownload::complete, this, [this] (QString const&) {
      clublog_finished (true, FileDownload::Failure::Network, QString {});
    });
  connect (&clublog_download_, &FileDownload::error, this, [this] (FileDownload::Failure failure, QString const& detail) {
      clublog_finished (false, failure, detail);
    });
  connect (&clublog_timer_, &QTimer::timeout, this, &Configuration::impl::clublog_check_due);
  clublog_timer_.start (30 * 60 * 1000);
  // (3.-286) eQSL's member list: looked for on the same half-hourly look, and 150 s after the start, not in it
  connect (&clublog_timer_, &QTimer::timeout, this, &Configuration::impl::eqsl_members_check_due);
  QTimer::singleShot (150 * 1000, this, [this] {eqsl_members_check_due ();});
  QTimer::singleShot (60 * 1000, this, [this] {clublog_check_due ();});   // a minute after the start, not in it
  // CE3TSK 2026-11-22 (TODO.md 3.-280): QRZ.com's, on the same half-hourly look, and half a minute after Club Log's first
  qrz_key_ = qrz_logbook::read_key (qrz_key_file ());
  {
    // (2026-11-22) what fetched each file: the windows read one only while it is the saved token's or key's
    SettingsGroup g {settings_, "Configuration"};
    clublog_file_id_ = settings_->value (contest_profile::own_key ("ClubLogKeyId")).toString ();
    qrz_file_id_ = settings_->value (contest_profile::own_key ("QrzKeyId")).toString ();
  }
  connect (&qrz_fetch_, &qrz_logbook::Fetch::finished, this, &Configuration::impl::qrz_finished);
  connect (&clublog_timer_, &QTimer::timeout, this, &Configuration::impl::qrz_check_due);
  QTimer::singleShot (90 * 1000, this, [this] {qrz_check_due ();});
  /* CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's own, on the same half-hourly look, three minutes after the start; a
     failure's wait kept over a restart, so LoTW is never asked more often than retry_hours by itself */
  {
    auto const login = login_file::read (lotwqsl_login_file (), 2);
    lotwqsl_user_ = login.value (0).trimmed ();
    lotwqsl_password_ = login.value (1);
    SettingsGroup g {settings_, "Configuration"};
    lotwqsl_file_id_ = settings_->value (contest_profile::own_key ("LotwKeyId")).toString ();
    lotwqsl_next_try_ = settings_->value (contest_profile::own_key ("LotwNextTry")).toDateTime ();
  }
  connect (&lotwqsl_download_, &lotw::Download::finished, this, &Configuration::impl::lotwqsl_finished);
  connect (&clublog_timer_, &QTimer::timeout, this, &Configuration::impl::lotwqsl_check_due);
  QTimer::singleShot (180 * 1000, this, [this] {lotwqsl_check_due ();});
  /* CE3TSK 2026-11-23 (TODO.md 3.-282): the logged QSOs to Club Log and QRZ.com - each queue in the data directory, and what
     an earlier run could not send tried a little after the start, between the downloads' first looks */
  {
    QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
    auto const agent = "JTDX_contest/" + QCoreApplication::applicationVersion () + " (https://github.com/ce3tsk/jtdx_contest)";
    clublog_upload_.configure (network_manager_, data_dir.absoluteFilePath (qso_upload::clublog_queue_file), agent);
    qrz_upload_.configure (network_manager_, data_dir.absoluteFilePath (qso_upload::qrz_queue_file), agent);
    lotw_upload_.configure (network_manager_, data_dir.absoluteFilePath (qso_upload::lotw_queue_file), agent);   // (3.-303)
    /* CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3): QRZ.com's XML data, with the login of its own file; its line follows
       its state, shown while "Fill a missing grid before logging" is ticked - the one use of it */
    auto const login = login_file::read (qrz_xml_login_file (), 2);
    qrz_xml_login_ = qrz_xml::Login {login.value (0), login.value (1)};
    qrz_xml_.configure (network_manager_, agent, "JTDX_contest/" + QCoreApplication::applicationVersion ());
    qrz_xml_.set_login (qrz_xml_login_);
    connect (&qrz_xml_, &qrz_xml::Lookup::state_changed, this, &Configuration::impl::update_qrz_xml_label);
    connect (&qrz_xml_, &qrz_xml::Lookup::answered, this, [this] (QString const& call, QString const& grid) {Q_EMIT self_->qrz_grid (call, grid);});
    connect (ui_->fill_missing_grid_check_box, &QCheckBox::toggled, this, &Configuration::impl::update_qrz_xml_label);
    /* (stage 4) Club Log's users file: looked for on Club Log's half-hourly look and two minutes after the start, downloaded
       weekly while the fill is on; its line shown while the fill is ticked */
    connect (&clublog_users_download_, &FileDownload::replied, this, [this] (int status, QByteArray const& zip) {
        if (200 != status)
          {
            clublog_users_finished (false, status, QString {});
            return;
          }
        // (the review, 4) inflated and read on a worker thread: the main thread only writes the small file
        QDate const today {QDateTime::currentDateTimeUtc ().date ()};
        auto const convert = [zip, today] {
          QString why;
          QByteArray const small {club_log_users::small_file (zip, today, &why)};
          return qMakePair (small, small.isEmpty () && why.isEmpty () ? QStringLiteral ("not Club Log's users file") : why);
        };
        clublog_users_making_ = true;
        clublog_users_convert_.setFuture (QtConcurrent::run (convert));
        update_clublog_users_label ();
      });
    connect (&clublog_users_download_, &FileDownload::error, this, [this] (FileDownload::Failure, QString const& d) {clublog_users_finished (false, 0, d);});
    connect (&clublog_users_convert_, &QFutureWatcher<QPair<QByteArray, QString>>::finished, this, [this] {
        auto const made = clublog_users_convert_.result ();
        clublog_users_making_ = false;
        if (made.first.isEmpty ())   // not a users file: as a failure - the one in use stays
          {
            clublog_users_finished (false, 0, made.second);
            return;
          }
        QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
        data_dir.mkpath (".");
        QSaveFile f {data_dir.absoluteFilePath (club_log_users::file_name)};   // whole or not at all
        if (!f.open (QIODevice::WriteOnly) || f.write (made.first) != made.first.size () || !f.commit ())
          {
            clublog_users_finished (false, 0, f.errorString ());
            return;
          }
        clublog_users_finished (true, 0, QString {});
      });
    connect (&clublog_timer_, &QTimer::timeout, this, &Configuration::impl::clublog_users_check_due);
    QTimer::singleShot (120 * 1000, this, [this] {clublog_users_check_due ();});
    connect (ui_->fill_missing_grid_check_box, &QCheckBox::toggled, this, &Configuration::impl::update_clublog_users_label);
  }
  for (auto * uploader : {&clublog_upload_, &qrz_upload_})
    {
      auto const site = uploader->site ();
      connect (uploader, &qso_upload::Uploader::done, this, [this, site] (qso_upload::Result const& r, QString const& call, int waiting) {
          upload_done (site, r, call, waiting);
        });
      connect (uploader, &qso_upload::Uploader::refused, this,
               [this, site] (qso_upload::Result const& r, QString const& station, QString const& call, int) {
                 upload_refused (site, r, station, call);
               });
      connect (uploader, &qso_upload::Uploader::delayed, this,
               [this, site] (qso_upload::Result const& r, QString const& call, QDateTime const& next, int waiting) {
                 upload_delayed (site, r, call, next, waiting);
               });
      connect (uploader, &qso_upload::Uploader::kept, this, [this, site] (bool refused, QString const& call, int) {
          upload_kept (site, refused, call);
        });
    }
  // (review) the boxes' own tooltips - folded already (wrap_tooltips above) - each site's status follows its own
  clublog_upload_tip_ = ui_->clublog_upload_check_box->toolTip ();
  qrz_upload_tip_ = ui_->qrz_upload_check_box->toolTip ();
  eqsl_upload_tip_ = ui_->eqsl_check_box->toolTip ();   // (3.-284) eQSL's line follows its box as the others' do
  // CE3TSK 2026-11-25 (TODO.md 3.-303): LoTW's through TQSL - its own handlers, the others' words where they fit
  lotw_upload_tip_ = ui_->lotw_upload_check_box->toolTip ();
  tqsl_test_tip_ = ui_->tqsl_test_push_button->toolTip ();   // (3.-305) the colours' meaning and the last Test's words after it
  connect (&lotw_upload_, &qso_upload::Uploader::done, this, [this] (qso_upload::Result const& r, QString const& call, int) {
      lotw_upload_done (r, call);
    });
  connect (&lotw_upload_, &qso_upload::Uploader::refused, this, [this] (qso_upload::Result const& r, QString const&, QString const& call, int) {
      lotw_upload_refused (r, call);
    });
  connect (&lotw_upload_, &qso_upload::Uploader::delayed, this, [this] (qso_upload::Result const& r, QString const& call, QDateTime const& next, int) {
      lotw_upload_delayed (r, call, next);
    });
  connect (&lotw_upload_, &qso_upload::Uploader::kept, this, [this] (bool refused, QString const& call, int) {
      kept_note (refused ? lotw_refused_by_ : QStringLiteral ("LoTW"), refused, call);   // (3.-304) the refusal's own
      update_lotw_upload_label ();
    });
  connect (ui_->lotw_upload_check_box, &QCheckBox::toggled, this, &Configuration::impl::update_lotw_upload_label);
  connect (ui_->tqsl_station_combo_box, static_cast<void (QComboBox::*) (int)> (&QComboBox::currentIndexChanged), this,
           [this] {update_lotw_upload_label (); show_tqsl_test ();});   // (3.-305, the review) Test's colour too
  tqsl_test_timer_.setSingleShot (true);   // (3.-304) one limit, restarted at each Test
  connect (&tqsl_test_timer_, &QTimer::timeout, this, [this] {
      if (QProcess::NotRunning != tqsl_test_.state ()) {tqsl_test_killed_ = true; tqsl_test_.kill ();}
    });
  connect (&tqsl_test_, static_cast<void (QProcess::*) (int, QProcess::ExitStatus)> (&QProcess::finished), this,
           [this] (int code, QProcess::ExitStatus status) {
             tqsl_tested (true, tqsl_test_.readAll (), code, QProcess::CrashExit == status);   // (3.-306) how it ended, said
           });
  connect (&tqsl_test_, &QProcess::errorOccurred, this, [this] (QProcess::ProcessError e) {
      if (QProcess::FailedToStart == e) tqsl_tested (false, tqsl_test_.errorString ().toUtf8 ());
    });
  connect (ui_->eqsl_check_box, &QCheckBox::toggled, this, &Configuration::impl::update_eqsl_upload_label);
  update_eqsl_upload_label ();
  connect (ui_->clublog_upload_check_box, &QCheckBox::toggled, this, [this] {clublog_upload_toggled_ = true; update_upload_labels ();});
  connect (ui_->qrz_upload_check_box, &QCheckBox::toggled, this, [this] {qrz_upload_toggled_ = true; update_upload_labels ();});
  // (2026-11-24, the operator) a token or key typed or cleared greys or frees its site's box at once, as eQSL's fields do eQSL's
  connect (ui_->clublog_token_edit, &QLineEdit::textChanged, this, [this] {grey_upload_boxes (false); update_clublog_label ();});   // (3.-300) and its button
  connect (ui_->qrz_key_edit, &QLineEdit::textChanged, this, [this] {grey_upload_boxes (false); update_qrz_label ();});   // (3.-300) and its button
  // CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's button greyed without a username and a password in the boxes
  connect (ui_->lotwqsl_user_edit, &QLineEdit::textChanged, this, [this] {update_lotwqsl_label ();});
  connect (ui_->lotwqsl_password_edit, &QLineEdit::textChanged, this, [this] {update_lotwqsl_label ();});
  configure_uploads ();
  QTimer::singleShot (75 * 1000, this, [this] {clublog_upload_.send_now (); qrz_upload_.send_now ();});
  configure_lotw_upload ();   // CE3TSK 2026-11-25 (TODO.md 3.-303): and LoTW's, what an earlier run left with them
  QTimer::singleShot (75 * 1000, this, [this] {lotw_upload_.send_now ();});
  ui_->gridNotif_check_box->setChecked(callNotif_ && gridNotif_);
  ui_->gridNotif_check_box->setEnabled(callNotif_);
  ui_->blueMarker_check_box->setChecked(redMarker_ && blueMarker_);
  ui_->blueMarker_check_box->setEnabled(redMarker_);

  refresh_worked_options ();   // CE3TSK 2026-10-03 (item 10)

  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9): the children under their tiers
    for (auto const * o : {&t.band, &t.band_mode, &t.beep})
      {
        (ui_.data ()->*o->box)->setChecked (this->*t.self.live && this->*o->live);
        (ui_.data ()->*o->box)->setEnabled (this->*t.self.live);
      }
  if(content_.isEmpty ()) {
     ui_->enableContent_check_box->setChecked(false);
     ui_->enableContent_check_box->setEnabled(false);
  }
  if(countries_.isEmpty ()) {
     ui_->enableCountryFilter_check_box->setChecked(false);
     ui_->enableCountryFilter_check_box->setEnabled(false);
  }
  if(callsigns_.isEmpty ()) {
  ui_->enableCallsignFilter_check_box->setChecked(false);
  ui_->enableCallsignFilter_check_box->setEnabled(false);
  }
  //
  // assign ids to radio buttons
  //
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_default_bit_radio_button, TransceiverFactory::default_data_bits);
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_7_bit_radio_button, TransceiverFactory::seven_data_bits);
  ui_->CAT_data_bits_button_group->setId (ui_->CAT_8_bit_radio_button, TransceiverFactory::eight_data_bits);

  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_default_stop_bit_radio_button, TransceiverFactory::default_stop_bits);
  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_one_stop_bit_radio_button, TransceiverFactory::one_stop_bit);
  ui_->CAT_stop_bits_button_group->setId (ui_->CAT_two_stop_bit_radio_button, TransceiverFactory::two_stop_bits);

  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_default_radio_button, TransceiverFactory::handshake_default);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_none_radio_button, TransceiverFactory::handshake_none);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_xon_radio_button, TransceiverFactory::handshake_XonXoff);
  ui_->CAT_handshake_button_group->setId (ui_->CAT_handshake_hardware_radio_button, TransceiverFactory::handshake_hardware);

  ui_->PTT_method_button_group->setId (ui_->PTT_VOX_radio_button, TransceiverFactory::PTT_method_VOX);
  ui_->PTT_method_button_group->setId (ui_->PTT_CAT_radio_button, TransceiverFactory::PTT_method_CAT);
  ui_->PTT_method_button_group->setId (ui_->PTT_DTR_radio_button, TransceiverFactory::PTT_method_DTR);
  ui_->PTT_method_button_group->setId (ui_->PTT_RTS_radio_button, TransceiverFactory::PTT_method_RTS);

  ui_->TX_audio_source_button_group->setId (ui_->TX_source_mic_radio_button, TransceiverFactory::TX_audio_source_front);
  ui_->TX_audio_source_button_group->setId (ui_->TX_source_data_radio_button, TransceiverFactory::TX_audio_source_rear);

  ui_->TX_mode_button_group->setId (ui_->mode_none_radio_button, data_mode_none);
  ui_->TX_mode_button_group->setId (ui_->mode_USB_radio_button, data_mode_USB);
  ui_->TX_mode_button_group->setId (ui_->mode_data_radio_button, data_mode_data);

  ui_->split_mode_button_group->setId (ui_->split_none_radio_button, TransceiverFactory::split_mode_none);
  ui_->split_mode_button_group->setId (ui_->split_rig_radio_button, TransceiverFactory::split_mode_rig);
  ui_->split_mode_button_group->setId (ui_->split_emulate_radio_button, TransceiverFactory::split_mode_emulate);

  //
  // setup hooks to keep audio channels aligned with devices
  //
  {
    using namespace std;
    using namespace std::placeholders;

    function<void (int)> cb (bind (&Configuration::impl::update_audio_channels, this, ui_->sound_input_combo_box, _1, ui_->sound_input_channel_combo_box, false));
    connect (ui_->sound_input_combo_box, static_cast<void (QComboBox::*)(int)> (&QComboBox::currentIndexChanged), cb);
    cb = bind (&Configuration::impl::update_audio_channels, this, ui_->sound_output_combo_box, _1, ui_->sound_output_channel_combo_box, true);
    connect (ui_->sound_output_combo_box, static_cast<void (QComboBox::*)(int)> (&QComboBox::currentIndexChanged), cb);
  }

  //
  // setup macros list view
  //
  ui_->macros_list_view->setModel (&next_macros_);
  ui_->macros_list_view->setItemDelegate (new MessageItemDelegate {this});

  macro_delete_action_ = new QAction {tr ("&Delete"), ui_->macros_list_view};
  ui_->macros_list_view->insertAction (nullptr, macro_delete_action_);
  connect (macro_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_macro);


  // setup IARU region combo box model
  ui_->region_combo_box->setModel (&regions_);

  //
  // setup working frequencies table model & view
  //
  frequencies_.sort (FrequencyList_v2::frequency_column);

  ui_->frequencies_table_view->setModel (&next_frequencies_);
  ui_->frequencies_table_view->horizontalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->frequencies_table_view->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->frequencies_table_view->sortByColumn (FrequencyList_v2::frequency_column, Qt::AscendingOrder);
  ui_->frequencies_table_view->setColumnHidden (FrequencyList_v2::frequency_mhz_column, true);
  ui_->frequencies_table_view->setColumnHidden (FrequencyList_v2::mode_frequency_mhz_column, true);

  // delegates
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::frequency_column, new FrequencyDelegate {this});
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::region_column, new ForeignKeyDelegate {&regions_, 0, this});
  ui_->frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::mode_column, new ForeignKeyDelegate {&modes_, 0, this});

  // actions
  frequency_delete_action_ = new QAction {tr ("&Delete"), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, frequency_delete_action_);
  connect (frequency_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_frequencies);

  frequency_insert_action_ = new QAction {tr ("&Insert ..."), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, frequency_insert_action_);
  connect (frequency_insert_action_, &QAction::triggered, this, &Configuration::impl::insert_frequency);

  load_frequencies_action_ = new QAction {tr ("&Load ..."), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, load_frequencies_action_);
  connect (load_frequencies_action_, &QAction::triggered, this, &Configuration::impl::load_frequencies);

  save_frequencies_action_ = new QAction {tr ("&Save as ..."), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, save_frequencies_action_);
  connect (save_frequencies_action_, &QAction::triggered, this, &Configuration::impl::save_frequencies);

  merge_frequencies_action_ = new QAction {tr ("&Merge ..."), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, merge_frequencies_action_);
  connect (merge_frequencies_action_, &QAction::triggered, this, &Configuration::impl::merge_frequencies);

  reset_frequencies_action_ = new QAction {tr ("&Reset"), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, reset_frequencies_action_);
  connect (reset_frequencies_action_, &QAction::triggered, this, &Configuration::impl::reset_frequencies);

  /* CE3TSK 2026-09-22: the default mark ("*") set and cleared by hand - the operator: "a way to be able to mark a
     frequency as default, both in normal and contest modes" */
  { auto * const sep = new QAction {ui_->frequencies_table_view}; sep->setSeparator (true);
    ui_->frequencies_table_view->insertAction (nullptr, sep); }
  mark_default_frequencies_action_ = new QAction {tr ("Mark as de&fault"), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, mark_default_frequencies_action_);
  connect (mark_default_frequencies_action_, &QAction::triggered, this, [this] {
      mark_default_frequencies (ui_->frequencies_table_view, &next_frequencies_, true); });
  unmark_default_frequencies_action_ = new QAction {tr ("&Unmark default"), ui_->frequencies_table_view};
  ui_->frequencies_table_view->insertAction (nullptr, unmark_default_frequencies_action_);
  connect (unmark_default_frequencies_action_, &QAction::triggered, this, [this] {
      mark_default_frequencies (ui_->frequencies_table_view, &next_frequencies_, false); });

  /* CE3TSK: the contest working frequency table. Same model class, same delegates and the
     same six actions as the everyday table above - only the model instance differs and the
     mode column is restricted. */
  contest_modes_.setSourceModel (&modes_);
  contest_modes_.setFilterKeyColumn (0);
  /* only the two modes a digital contest runs. Anchored, so "FT8" cannot also match a
     hypothetical "XFT8" later. */
  contest_modes_.setFilterRegularExpression (QRegularExpression {"^(FT8|FT4)$"});
  contest_frequency_dialog_ = new FrequencyDialog {&regions_, &contest_modes_, this};

  ui_->contest_frequencies_table_view->setModel (&next_contest_frequencies_);
  ui_->contest_frequencies_table_view->horizontalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->contest_frequencies_table_view->verticalHeader ()->setSectionResizeMode (QHeaderView::ResizeToContents);
  ui_->contest_frequencies_table_view->sortByColumn (FrequencyList_v2::frequency_column, Qt::AscendingOrder);
  ui_->contest_frequencies_table_view->setColumnHidden (FrequencyList_v2::frequency_mhz_column, true);
  ui_->contest_frequencies_table_view->setColumnHidden (FrequencyList_v2::mode_frequency_mhz_column, true);
  ui_->contest_frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::frequency_column, new FrequencyDelegate {this});
  ui_->contest_frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::region_column, new ForeignKeyDelegate {&regions_, 0, this});
  ui_->contest_frequencies_table_view->setItemDelegateForColumn (FrequencyList_v2::mode_column, new ForeignKeyDelegate {&contest_modes_, 0, this});

  contest_frequency_delete_action_ = new QAction {tr ("&Delete"), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_frequency_delete_action_);
  connect (contest_frequency_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_contest_frequencies);

  contest_frequency_insert_action_ = new QAction {tr ("&Insert ..."), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_frequency_insert_action_);
  connect (contest_frequency_insert_action_, &QAction::triggered, this, &Configuration::impl::insert_contest_frequency);

  contest_load_frequencies_action_ = new QAction {tr ("&Load ..."), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_load_frequencies_action_);
  connect (contest_load_frequencies_action_, &QAction::triggered, this, &Configuration::impl::load_contest_frequencies);

  contest_save_frequencies_action_ = new QAction {tr ("&Save as ..."), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_save_frequencies_action_);
  connect (contest_save_frequencies_action_, &QAction::triggered, this, &Configuration::impl::save_contest_frequencies);

  contest_merge_frequencies_action_ = new QAction {tr ("&Merge ..."), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_merge_frequencies_action_);
  connect (contest_merge_frequencies_action_, &QAction::triggered, this, &Configuration::impl::merge_contest_frequencies);

  contest_reset_frequencies_action_ = new QAction {tr ("&Reset"), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_reset_frequencies_action_);
  connect (contest_reset_frequencies_action_, &QAction::triggered, this, &Configuration::impl::reset_contest_frequencies);

  { auto * const sep = new QAction {ui_->contest_frequencies_table_view}; sep->setSeparator (true);
    ui_->contest_frequencies_table_view->insertAction (nullptr, sep); }
  contest_mark_default_frequencies_action_ = new QAction {tr ("Mark as de&fault"), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_mark_default_frequencies_action_);
  connect (contest_mark_default_frequencies_action_, &QAction::triggered, this, [this] {
      mark_default_frequencies (ui_->contest_frequencies_table_view, &next_contest_frequencies_, true); });
  contest_unmark_default_frequencies_action_ = new QAction {tr ("&Unmark default"), ui_->contest_frequencies_table_view};
  ui_->contest_frequencies_table_view->insertAction (nullptr, contest_unmark_default_frequencies_action_);
  connect (contest_unmark_default_frequencies_action_, &QAction::triggered, this, [this] {
      mark_default_frequencies (ui_->contest_frequencies_table_view, &next_contest_frequencies_, false); });

  connect (ui_->pbContestDefaults, &QPushButton::clicked, this, &Configuration::impl::set_contest_default_frequencies);


  // Schedulers

  ui_->bandComboBox_1->setModel(&next_frequencies_);
  ui_->bandComboBox_1->setModelColumn(FrequencyList_v2::mode_frequency_mhz_column);
  ui_->bandComboBox_2->setModel(&next_frequencies_);
  ui_->bandComboBox_2->setModelColumn(FrequencyList_v2::mode_frequency_mhz_column);
  ui_->bandComboBox_3->setModel(&next_frequencies_);
  ui_->bandComboBox_3->setModelColumn(FrequencyList_v2::mode_frequency_mhz_column);
  ui_->bandComboBox_4->setModel(&next_frequencies_);
  ui_->bandComboBox_4->setModelColumn(FrequencyList_v2::mode_frequency_mhz_column);
  ui_->bandComboBox_5->setModel(&next_frequencies_);
  ui_->bandComboBox_5->setModelColumn(FrequencyList_v2::mode_frequency_mhz_column);
  //
  // setup stations table model & view
  //
  stations_.sort (StationList::band_column);

  ui_->stations_table_view->setModel (&next_stations_);
  ui_->stations_table_view->sortByColumn (StationList::band_column, Qt::AscendingOrder);

  // delegates
  auto stations_item_delegate = new QStyledItemDelegate {this};
  stations_item_delegate->setItemEditorFactory (item_editor_factory ());
  ui_->stations_table_view->setItemDelegate (stations_item_delegate);
  ui_->stations_table_view->setItemDelegateForColumn (StationList::band_column, new ForeignKeyDelegate {&bands_, &next_stations_, 0, StationList::band_column, this});

  // actions
  station_delete_action_ = new QAction {tr ("&Delete"), ui_->stations_table_view};
  ui_->stations_table_view->insertAction (nullptr, station_delete_action_);
  connect (station_delete_action_, &QAction::triggered, this, &Configuration::impl::delete_stations);

  station_insert_action_ = new QAction {tr ("&Insert ..."), ui_->stations_table_view};
  ui_->stations_table_view->insertAction (nullptr, station_insert_action_);
  connect (station_insert_action_, &QAction::triggered, this, &Configuration::impl::insert_station);

  //
  // load combo boxes with audio setup choices
  //
  default_audio_input_device_selected_ = load_audio_devices (QAudio::AudioInput, ui_->sound_input_combo_box, &audio_input_device_);
  default_audio_output_device_selected_ = load_audio_devices (QAudio::AudioOutput, ui_->sound_output_combo_box, &audio_output_device_);

  update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
  update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);

  ui_->sound_input_channel_combo_box->setCurrentIndex (audio_input_channel_);
  ui_->sound_output_channel_combo_box->setCurrentIndex (audio_output_channel_);

  restart_sound_input_device_ = false;
  restart_sound_output_device_ = false;
  restart_tci_device_ = false;

  enumerate_rigs ();
  initialize_models ();

  transceiver_thread_ = new QThread {this};
  transceiver_thread_->start ();

}

Configuration::impl::~impl ()
{
  // CE3TSK 2026-11-25 (TODO.md 3.-304, the review): the Test button's TQSL still running - stopped, its end never answered
  // (a box from a dialog going away); LoTW's upload stops its own run (qso_upload::Uploader's destructor)
  tqsl_test_timer_.stop ();
  tqsl_test_.disconnect (this);
  if (QProcess::NotRunning != tqsl_test_.state ())
    {
      tqsl_test_.kill ();
      tqsl_test_.waitForFinished (3000);
    }
  // CE3TSK 2026-09-26: bounded (thread_shutdown.hpp). Hamlib's rig_open against an FLRig that
  // accepted the connection but never answered sat in read timeouts and retries for minutes, and
  // the unbounded wait here left the program unable to quit. The limit leaves the shutdown that
  // closeEvent queued - PTT off, split restore - room to finish on a slow rig. A thread left
  // running is still inside Hamlib, so the factory keeps the backends registered: unregistering
  // them would change Hamlib's global backend table under it.
  if (!thread_shutdown::quit_and_wait (transceiver_thread_, thread_shutdown::rig_msecs, "Rig control"))
    {
      transceiver_factory_.keep_backends_registered ();
    }
  write_settings ();
  temp_dir_.removeRecursively (); // clean up temp files
}

void Configuration::impl::initialize_models ()
{
  update_data_file_labels ();   // CE3TSK
  ui_->clublog_token_edit->setText (clublog_token_);   // CE3TSK 2026-11-21 (TODO.md 3.-280)
  update_clublog_label ();
  ui_->qrz_key_edit->setText (qrz_key_);   // CE3TSK 2026-11-22 (TODO.md 3.-280)
  update_qrz_label ();
  ui_->lotwqsl_user_edit->setText (lotwqsl_user_);   // CE3TSK 2026-11-25 (TODO.md 3.-299)
  ui_->lotwqsl_password_edit->setText (lotwqsl_password_);
  update_lotwqsl_label ();

  //
  // setup PTT port combo box drop down content
  //
  fill_port_combo_box (ui_->PTT_port_combo_box);
  ui_->PTT_port_combo_box->addItem ("CAT");

  ui_->callsign_line_edit->setText (my_callsign_);
  ui_->grid_line_edit->setText (my_grid_);
  refresh_own_marks ();   // CE3TSK 2026-10-04: the empty call's tint as before, and the doubts of ownstation.h
  ui_->logTime_line_edit->setText (timeFrom_);
  ui_->content_line_edit->setText (content_);
  ui_->countries_line_edit->setText (countries_);
  ui_->callsigns_line_edit->setText (callsigns_);
  ui_->labTx->setStyleSheet(QString("background: %1").arg(useDarkStyle_? color_TxMsg_dark_.name() : color_TxMsg_.name()));
  ui_->test_PTT_push_button->setStyleSheet(QString("QPushButton:checked { background-color: %1; border-style: outset; border-width: 1px; border-radius: 5px; border-color: %2; min-width: 5em; padding: 3px;}").arg(Radio::convert_dark("#ff0000",useDarkStyle_),Radio::convert_dark("#000000",useDarkStyle_)));
  ui_->macros_list_view->setStyleSheet(QString("QListView { show-decoration-selected: 1; } "
"QListView::item:alternate { background: %1; } "
"QListView::item:selected { border: 1px solid %2; } "
"QListView::item:selected:!active { background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1, stop: 0 %3, stop: 1 %4); } "
"QListView::item:selected:active { background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1, stop: 0 %5, stop: 1 %6); } "
"QListView::item:hover { background: qlineargradient(x1: 0, y1: 0, x2: 0, y2: 1, stop: 0 %7, stop: 1 %8); }").arg(Radio::convert_dark("#eeeeee",useDarkStyle_),Radio::convert_dark("#6a6ea9",useDarkStyle_),
Radio::convert_dark("#abafe5",useDarkStyle_),Radio::convert_dark("#8588b2",useDarkStyle_),
Radio::convert_dark("#6a6ea9",useDarkStyle_),Radio::convert_dark("#888dd9",useDarkStyle_),
Radio::convert_dark("#fafbfe",useDarkStyle_),Radio::convert_dark("#dcdef1",useDarkStyle_)));
  ui_->save_path_display_label->setStyleSheet(QString("background-color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_)));
  /* CE3TSK 2026-11-04 (TODO.md 3.-233): the colours from the set in use. Before the radio buttons below, whose slots then find nothing
     to change. A colour edited and cancelled used to stay staged, and a later OK committed it. */
  stage_colors (live_colors ());
  next_color_sets_ = color_sets_;
  next_colors_shown_ = specialOp_;
  next_txtColor_ = txtColor_;
  next_workedColor_ = workedColor_;
  next_workedStriked_ = workedStriked_;
  next_workedUnderlined_ = workedUnderlined_;
  next_workedDontShow_ = workedDontShow_;
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    for (auto const * o : {&t.self, &t.band, &t.band_mode}) this->*o->next = this->*o->live;
  next_newPotential_ = newPotential_;
  if (txtColor_){
    ui_->labCQ->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labMyCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labStandardCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    if (workedColor_) {
      if (workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      } else if (workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      }
    } else if (workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    } else if (workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    }
    ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
  } else {
    ui_->labCQ->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labMyCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labStandardCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
    if (workedColor_) {
      if (workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      } else if (workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? color_WorkedCall_dark_.name() : color_WorkedCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
      }
    } else if (workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    } else if (workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_CQ_dark_.name() : color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    }
    ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_MyCall_dark_.name() : color_MyCall_.name()));
    ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZ_dark_.name() : color_NewCQZ_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCQZBand_dark_.name() : color_NewCQZBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZ_dark_.name() : color_NewITUZ_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewITUZBand_dark_.name() : color_NewITUZBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCC_dark_.name() : color_NewDXCC_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewState_dark_.name() : color_NewState_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewDXCCBand_dark_.name() : color_NewDXCCBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewStateBand_dark_.name() : color_NewStateBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGrid_dark_.name() : color_NewGrid_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewGridBand_dark_.name() : color_NewGridBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPx_dark_.name() : color_NewPx_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewPxBand_dark_.name() : color_NewPxBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCall_dark_.name() : color_NewCall_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Unconfirmed_dark_.name() : color_Unconfirmed_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_Confirmed_dark_.name() : color_Confirmed_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
    ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? color_NewCallBand_dark_.name() : color_NewCallBand_.name(),useDarkStyle_? color_StandardCall_dark_.name() : color_StandardCall_.name()));
  }
  refresh_samples ();   // CE3TSK 2026-10-03: every sample from the staged values (item 10)
//  ui_->labStandardCall->setVisible((!newCQZ_ && !newITUZ_ && !newDXCC_ && !newGrid_ && !newCall_) && newPotential_);
//  ui_->labCQ->setVisible(!newCQZ_ && !newITUZ_ && !newDXCC_ && !newGrid_ && !newCall_);
//  ui_->labMyCall->setVisible(!newCQZ_ && !newITUZ_ && !newDXCC_ && !newGrid_ && !newCall_);

  ui_->CW_id_interval_spin_box->setValue (id_interval_);  
  ui_->sbNtrials->setValue (ntrials_);
  ui_->sbTxDelay->setValue (txDelay_);
  ui_->sbNtrials10->setValue (ntrials10_);
  ui_->sbNtrialsRXF10->setValue (ntrialsrxf10_);
  ui_->sbNpreampass->setValue (npreampass_);
  ui_->sbAggressive->setValue (aggressive_);
  ui_->sbHarmonics->setValue (harmonicsdepth_);
  ui_->sbNsingdecatt->setValue (nsingdecatt_);
  ui_->fMask_check_box->setChecked (fmaskact_);
  ui_->answerCQCount_checkBox->setChecked (answerCQCount_);
  ui_->answerInCallCount_checkBox->setChecked (answerInCallCount_);
  ui_->sentRReportCount_checkBox->setChecked (sentRReportCount_);
  ui_->sentRR7373Count_checkBox->setChecked (sentRR7373Count_);
  ui_->strictDirCQ_checkBox->setChecked (strictdirCQ_);
  ui_->haltTxReplyOther_checkBox->setChecked (halttxreplyother_);
  ui_->waitAndReply_check_box->setChecked (waitAndReply_);   // CE3TSK 2026-10-21
  ui_->HideFree_check_box->setChecked (hidefree_);
  ui_->Hide2ndHash_check_box->setChecked (hide2ndHash_);
  ui_->HideOwnContinent_check_box->setChecked (hideOwnContinent_);
  ui_->ShowCQ_check_box->setChecked (showcq_);
  ui_->ShowCQRRR73_check_box->setChecked (showcqrrr73_);
  ui_->ShowCQ73_check_box->setChecked (showcq73_);
  ui_->enableContent_check_box->setChecked (enableContent_);
  ui_->enableCountryFilter_check_box->setChecked (enableCountryFilter_);
  ui_->enableCallsignFilter_check_box->setChecked (enableCallsignFilter_);
  ui_->S_meter_check_box->setChecked (do_snr_);
  ui_->output_power_check_box->setChecked (do_pwr_);
  ui_->check_SWR_check_box->setChecked (checkSWR_);   // CE3TSK 2026-10-23
  ui_->check_SWR_check_box->setEnabled (do_pwr_);     // toggled () does not fire for a box that already holds the value
  ui_->rig_power_check_box->setChecked (rig_power_);
  ui_->rig_power_off_check_box->setChecked (rig_power_off_);
  ui_->rig_ptt_share_check_box->setChecked (rig_ptt_share_);
  ui_->tci_audio_check_box->setChecked (tci_audio_);
  ui_->sbTopFreq->setValue (ntopfreq65_);
  ui_->sbAnswerCQCounter->setValue (nAnswerCQCounter_);
  ui_->sbAnswerInCallCounter->setValue (nAnswerInCallCounter_);
  ui_->sbSentRReportCounter->setValue (nSentRReportCounter_);
  ui_->sbSentRR7373Counter->setValue (nSentRR7373Counter_);
  ui_->label_11->setText ("<a><img src=\":/decpasses.png\" height=\"464\" /></a>");
  ui_->label_13->setText ("<a><img src=\":/dtrange.png\" height=\"165\" /></a>");

  ui_->PTT_method_button_group->button (rig_params_.ptt_type)->setChecked (true);
  ui_->save_path_display_label->setText (save_directory_.absolutePath ());
  ui_->CW_id_after_73_check_box->setChecked (id_after_73_);
  ui_->tx_QSY_check_box->setChecked (tx_QSY_allowed_);
  ui_->psk_reporter_check_box->setChecked (spot_to_psk_reporter_);
  ui_->dxsummit_check_box->setChecked (spot_to_dxsummit_);
  ui_->preventFalseUDP_check_box->setChecked (prevent_spotting_false_);
  ui_->filterUDP_check_box->setChecked (filterUDP_);
  ui_->eqsluser_edit->setText (eqsl_username_);
  ui_->eqslpasswd_edit->setText (eqsl_passwd_);
  ui_->eqslnick_edit->setText (eqsl_nickname_);
  if(!eqsl_username_.isEmpty () && !eqsl_passwd_.isEmpty ()) {   // CE3TSK 2026-11-24 (TODO.md 3.-285): the QTH nickname optional
    ui_->eqsl_check_box->setEnabled (true);
    ui_->eqsl_check_box->setChecked (send_to_eqsl_);
  }
  next_frequencies_.frequency_list (frequencies_.frequency_list ());
  next_contest_frequencies_.frequency_list (contest_frequencies_.frequency_list ());   /* CE3TSK */
  next_contest_lists_ = contest_lists_;   /* CE3TSK 2026-11-04 */
  next_contest_shown_ = listed_contest (specialOp_);
  ui_->UseSched_check_box->setChecked (usesched_);
  ui_->hhComboBox_1->setCurrentText (sched_hh_1_);
  ui_->mmComboBox_1->setCurrentText (sched_mm_1_);
  if (sched_band_1_.isEmpty()) ui_->bandComboBox_1->setCurrentIndex (-1); else ui_->bandComboBox_1->setCurrentText (sched_band_1_);
  ui_->band_mix_check_box_1->setChecked (sched_mix_1_);
  ui_->hhComboBox_2->setCurrentText (sched_hh_2_);
  ui_->mmComboBox_2->setCurrentText (sched_mm_2_);
  if (sched_band_2_.isEmpty()) ui_->bandComboBox_2->setCurrentIndex (-1); else ui_->bandComboBox_2->setCurrentText (sched_band_2_);
  ui_->band_mix_check_box_2->setChecked (sched_mix_2_);
  ui_->hhComboBox_3->setCurrentText (sched_hh_3_);
  ui_->mmComboBox_3->setCurrentText (sched_mm_3_);
  if (sched_band_3_.isEmpty()) ui_->bandComboBox_3->setCurrentIndex (-1); else ui_->bandComboBox_3->setCurrentText (sched_band_3_);
  ui_->band_mix_check_box_3->setChecked (sched_mix_3_);
  ui_->hhComboBox_4->setCurrentText (sched_hh_4_);
  ui_->mmComboBox_4->setCurrentText (sched_mm_4_);
  if (sched_band_4_.isEmpty()) ui_->bandComboBox_4->setCurrentIndex (-1); else ui_->bandComboBox_4->setCurrentText (sched_band_4_);
  ui_->band_mix_check_box_4->setChecked (sched_mix_4_);
  ui_->hhComboBox_5->setCurrentText (sched_hh_5_);
  ui_->mmComboBox_5->setCurrentText (sched_mm_5_);
  if (sched_band_5_.isEmpty()) ui_->bandComboBox_5->setCurrentIndex (-1); else ui_->bandComboBox_5->setCurrentText (sched_band_5_);
  ui_->band_mix_check_box_5->setChecked (sched_mix_5_);
  ui_->monitor_off_check_box->setChecked (monitor_off_at_startup_);
  ui_->monitor_last_used_check_box->setChecked (monitor_last_used_);
  ui_->log_as_RTTY_check_box->setChecked (log_as_RTTY_);
  ui_->report_in_comments_check_box->setChecked (report_in_comments_);
  ui_->distance_in_comments_check_box->setChecked (distance_in_comments_);
  ui_->prompt_to_log_check_box->setChecked (prompt_to_log_);
  ui_->autolog_check_box->setChecked (autolog_);
  ui_->insert_blank_check_box->setChecked (insert_blank_);
  ui_->useDarkStyle_check_box->setChecked (useDarkStyle_);
  ui_->countryName_check_box->setChecked (countryName_);
  /* CE3TSK 2026-10-02: the boxes under it, checked AND enabled - only checked was restored here, so after a Cancel
     (reject () reverts through here) Show US states could come back greyed under a ticked Show DXCC names, or
     enabled under an unticked one (review) */
  usStatesPending_ = usStates_;
  on_countryName_check_box_clicked (countryName_);
  ui_->callNotif_check_box->setChecked (callNotif_);
  ui_->gridNotif_check_box->setChecked (gridNotif_ && callNotif_);
  ui_->otherMessagesMarker_check_box->setChecked (otherMessagesMarker_);
  ui_->RR73_marker_check_box->setChecked (RR73Marker_);
  ui_->redMarker_check_box->setChecked (redMarker_);
  ui_->blueMarker_check_box->setChecked (redMarker_ && blueMarker_);
  ui_->hideHint_check_box->setChecked (hidehintMarker_);
  ui_->txtColor_check_box->setChecked (txtColor_);
  /* CE3TSK 2026-10-03 (item 10): enabled as well as ticked - a Cancel left them greyed - and the worked samples
     counting the prefix tier, which the first of them had lost */
  refresh_worked_options ();
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    {
      (ui_.data ()->*t.self.box)->setChecked (this->*t.self.live);
      for (auto const * o : {&t.band, &t.band_mode}) (ui_.data ()->*o->box)->setChecked (this->*o->live && this->*t.self.live);
    }
  /* CE3TSK: show the stored special operating activity and let it take over the grid
     highlighting widgets. Done after the check boxes are populated above so the forced
     state is what the operator sees. */
  /* remember the operator's own choice before the radio below fires its slot: if a contest
     is already committed the live flags hold its forced values, and the real choice is the
     parked triple */
  dlgEntrySpecialOp_ = specialOpSaved_ ? savedSpecialOp_ : own_settings ();
  switch (specialOp_) {
    case SpecialOperatingActivity::WW_DIGI: ui_->rbSpecialOpWWDigi->setChecked (true); break;
    case SpecialOperatingActivity::ARRL_DIGI: ui_->rbSpecialOpARRLDigi->setChecked (true); break;
    case SpecialOperatingActivity::YBDXPI: ui_->rbSpecialOpYBDXPI->setChecked (true); break;
    case SpecialOperatingActivity::FT_CHALLENGE: ui_->rbSpecialOpFTChallenge->setChecked (true); break;
    case SpecialOperatingActivity::FT4_FIELD_DAY: ui_->rbSpecialOpFT4FieldDay->setChecked (true); break;   // CE3TSK 2026-12-15
    case SpecialOperatingActivity::FT8_160M: ui_->rbSpecialOpFT8160m->setChecked (true); break;
    case SpecialOperatingActivity::DMC_FT8: ui_->rbSpecialOpDMCFT8->setChecked (true); break;   // CE3TSK 2026-12-29
    default: ui_->rbSpecialOpNone->setChecked (true); break;
  }
  next_specialOp_ = specialOp_;
  apply_special_op_lock (contest_rules_of (specialOp_).running);
  ui_->newPotential_check_box->setChecked (newPotential_);
  ui_->Africa_check_box->setChecked (hideAfrica_);
  ui_->Antarctica_check_box->setChecked (hideAntarctica_);
  ui_->Asia_check_box->setChecked (hideAsia_);
  ui_->Europe_check_box->setChecked (hideEurope_);
  ui_->Oceania_check_box->setChecked (hideOceania_);
  ui_->NAmerica_check_box->setChecked (hideNAmerica_);
  ui_->SAmerica_check_box->setChecked (hideSAmerica_);
  ui_->clear_DX_check_box->setChecked (clear_DX_);
  ui_->clear_DX_exit_check_box->setChecked (clear_DX_exit_);
  ui_->miles_check_box->setChecked (miles_);
  ui_->showDistance_check_box->setChecked (showDistance_);   // CE3TSK 2026-10-20
  ui_->count_unconfirmed_check_box->setChecked (countUnconfirmed_);   // CE3TSK 2026-11-21 (TODO.md 3.-280)
  ui_->highlight_confirmed_check_box->setChecked (highlightConfirmed_);   // CE3TSK 2026-11-22 (D12)
  ui_->fill_missing_grid_check_box->setChecked (fill_missing_grid_);   // CE3TSK 2026-11-23 (TODO.md 3.-283)
  grey_upload_boxes (true);   // CE3TSK 2026-11-23 (TODO.md 3.-282): the sites' boxes, as saved - greyed without a token or key (2026-11-24)
  tqsl_pending_ = tqsl_chosen_;   // CE3TSK 2026-11-25 (TODO.md 3.-303): TQSL's rows as saved
  refresh_tqsl_rows (true);
  ui_->qrz_xml_user_edit->setText (qrz_xml_login_.user);   // CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3)
  ui_->qrz_xml_password_edit->setText (qrz_xml_login_.password);
  update_qrz_xml_label ();
  update_clublog_users_label ();   // (stage 4)
  ui_->showAzimuth_check_box->setChecked (showAzimuth_);
  ui_->scroll_check_box->setChecked (scroll_);
  ui_->tx_watchdog_spin_box->setValue (watchdog_);
  ui_->tune_timer_spin_box->setValue (tunetimer_);
  ui_->TX_messages_check_box->setChecked (TX_messages_);
  ui_->hide_TX_messages_check_box->setChecked (hide_TX_messages_);
  ui_->decode_at_52s_check_box->setChecked(decode_at_52s_);
  ui_->beep_on_my_call_check_box->setChecked(beepOnMyCall_);
  for (auto const& t : tiers) (ui_.data ()->*t.beep.box)->setChecked (this->*t.beep.live && this->*t.self.live);   // CE3TSK 2026-10-04 (review item 9)
  ui_->beep_on_firstMsg_check_box->setChecked(beepOnFirstMsg_);
  ui_->type_2_msg_gen_combo_box->setCurrentIndex (type_2_msg_gen_);
  select_stored_rig ();   // CE3TSK: same silent-no-op trap as enumerate_rigs
  ui_->TX_mode_button_group->button (data_mode_)->setChecked (true);
  ui_->split_mode_button_group->button (rig_params_.split_mode)->setChecked (true);
  ui_->CAT_serial_baud_combo_box->setCurrentText (QString::number (rig_params_.baud));
  ui_->CAT_data_bits_button_group->button (rig_params_.data_bits)->setChecked (true);
  ui_->CAT_stop_bits_button_group->button (rig_params_.stop_bits)->setChecked (true);
  ui_->CAT_handshake_button_group->button (rig_params_.handshake)->setChecked (true);
  ui_->checkBoxPwrBandTxMemory->setChecked(pwrBandTxMemory_);
  ui_->checkBoxPwrBandTuneMemory->setChecked(pwrBandTuneMemory_);  
  if (rig_params_.force_dtr)
    {
      ui_->force_DTR_combo_box->setCurrentIndex (rig_params_.dtr_high ? 1 : 2);
    }
  else
    {
      ui_->force_DTR_combo_box->setCurrentIndex (0);
    }
  if (rig_params_.force_rts)
    {
      ui_->force_RTS_combo_box->setCurrentIndex (rig_params_.rts_high ? 1 : 2);
    }
  else
    {
      ui_->force_RTS_combo_box->setCurrentIndex (0);
    }
  ui_->TX_audio_source_button_group->button (rig_params_.audio_source)->setChecked (true);
  ui_->CAT_poll_interval_spin_box->setValue (rig_params_.poll_interval & 0x7fff);
  ui_->udp_server_line_edit->setText (udp_server_name_);
  ui_->udp_server_port_spin_box->setValue (udp_server_port_);
  ui_->accept_udp_requests_check_box->setChecked (accept_udp_requests_);
  ui_->udpWindowToFront->setChecked(udpWindowToFront_);
  ui_->udpWindowRestore->setChecked(udpWindowRestore_);
  ui_->udp1_adif_enable_check_box->setChecked (enable_udp1_adif_sending_);
  ui_->udp2_server_line_edit->setText (udp2_server_name_);
  ui_->udp2_server_port_spin_box->setValue (udp2_server_port_);
  ui_->udp2_enable_check_box->setChecked (enable_udp2_broadcast_);
  ui_->tcp_server_line_edit->setText (tcp_server_name_);
  ui_->tcp_server_port_spin_box->setValue (tcp_server_port_);
  ui_->TCP_checkBox->setChecked (enable_tcp_connection_);
  ui_->write_decoded_check_box->setChecked (write_decoded_);
  ui_->write_decoded_debug_check_box->setChecked (write_decoded_debug_);
  for (auto const& o : phantom_options) (ui_.data ()->*o.box)->setChecked (this->*o.member);   /* CE3TSK 2026-10-04: one table */
  // toggled () does not fire for a box that already holds the value, so the greying is set here too
  ui_->phantomDecodeGridNoAnswer_check_box->setEnabled (phantomDecodeGridMark_);
  ui_->phantomDecodeRoverNoAnswer_check_box->setEnabled (phantomDecodeRoverMark_);

  ui_->calibration_intercept_spin_box->setValue (frequency_calibration_intercept_);
  ui_->calibration_slope_ppm_spin_box->setValue (frequency_calibration_slope_ppm_);

  if (rig_params_.ptt_port.isEmpty ())
    {
      if (ui_->PTT_port_combo_box->count ())
        {
          ui_->PTT_port_combo_box->setCurrentText (ui_->PTT_port_combo_box->itemText (0));
        }
    }
  else
    {
      ui_->PTT_port_combo_box->setCurrentText (rig_params_.ptt_port);
    }
  ui_->region_combo_box->setCurrentIndex (region_);
  next_macros_.setStringList (macros_.stringList ());
  next_stations_.station_list (stations_.station_list ());

  set_rig_invariants ();
}

void Configuration::impl::done (int r)
{
  // do this here since window is still on screen at this point
  SettingsGroup g {settings_, "Configuration"};
  settings_->setValue ("window/geometry", saveGeometry ());

  QDialog::done (r);
}

void Configuration::impl::read_settings ()
{
  auto const colors_from = contest_profile::origin (*settings_);   // CE3TSK: outside the group, it reads [Common] too
  SettingsGroup g {settings_, "Configuration"};
  if (restoreGeometry (settings_->value ("window/geometry").toByteArray ())) geometry_placed_ = true;

  my_callsign_ = settings_->value ("MyCall", "").toString ();
  my_grid_ = settings_->value ("MyGrid", "").toString ().left (10);   // CE3TSK 2026-10-14: an 11th and 12th of 2026-10-04 dropped

  timeFrom_ = settings_->value ("timeFromLogFiltering", "").toString ();
  if(!timeFrom_.isEmpty()) {
    QRegularExpression timefrom_re("^[0-9]{14,14}$"); QRegularExpressionMatch match = timefrom_re.match(timeFrom_);
    bool hasMatch = match.hasMatch(); if(!hasMatch) timeFrom_="";
  }
  
  content_ = settings_->value ("Content", "").toString ();
  countries_= settings_->value ("CountryFilterList", "").toString ();
  callsigns_= settings_->value ("CallsignFilterList", "").toString ();
  /* CE3TSK 2026-09-29: the notification colours and the dark style are JTDX_contest's own copy,
     beside stock JTDX's keys of the same names, which this program no longer writes -
     contestprofile.h says why, and where the copy starts from. A key missing from the copy reads
     as its recommended value, and so does every key on a first run: a fresh install and a profile
     arriving from stock JTDX both start with the recommended colours in the dark style, with no
     question asked. The copy is written at once, so it is taken from the shared keys only once,
     however this session ends. */
  auto own_setting = [&] (QString const& key, QVariant const& recommended) {
    switch (colors_from)
      {
      case contest_profile::Origin::own: return settings_->value (contest_profile::own_key (key), recommended);
      case contest_profile::Origin::earlier_contest: return settings_->value (key, recommended);
      case contest_profile::Origin::first_run: break;
      }
    return recommended;
  };
  color_sets_.clear ();   // CE3TSK 2026-11-04 (TODO.md 3.-233): read_contest_colors () below, once the contest is known
  for (auto const& c : color_slots)
    {
      this->*(c.live) = this->*(c.next) = QColor {own_setting (c.key, recommended_color (c.key)).toString ()};
    }
  useDarkStyle_ = own_setting ("UseDarkStyle", true).toBool ();
  if (contest_profile::Origin::own != colors_from)
    {
      write_own_colors ();
      settings_->sync ();
    }

  next_font_.fromString (settings_->value ("Font", QGuiApplication::font ().toString ()).toString ());
  if (next_font_ != font_ || useDarkStyle_)
    {
      font_ = next_font_;
      set_application_font (font_);
    }

  if (next_decoded_text_font_.fromString (settings_->value ("DecodedTextFont", "Courier, 10").toString ())
      && next_decoded_text_font_ != decoded_text_font_)
    {
      decoded_text_font_ = next_decoded_text_font_;
      Q_EMIT self_->decoded_text_font_changed (decoded_text_font_);
    }
  else
    {
      next_decoded_text_font_ = decoded_text_font_;
    }

  id_interval_ = settings_->value ("IDint", 0).toInt (); if(!(id_interval_>=0 && id_interval_<=99)) id_interval_=0;
  ntrials_ = settings_->value ("nTrials", 3).toInt (); if(!(ntrials_>=1 && ntrials_<=8)) ntrials_=3;

  qint32 ntxDelay=settings_->value ("TxDelayInt",100).toInt();
  txDelay_ = static_cast<double>(ntxDelay/1000.); if(!(txDelay_>-0.001 && txDelay_<0.501)) txDelay_=0.1;
  ntrials10_ = settings_->value ("nTrialsT10", 1).toInt (); if(!(ntrials10_>=1 && ntrials10_<=8)) ntrials10_=1;
  ntrialsrxf10_ = settings_->value ("nTrialsRxFreqT10", 1).toInt (); if(!(ntrialsrxf10_>=1 && ntrialsrxf10_<=3)) ntrialsrxf10_=1;
  npreampass_ = settings_->value ("nPreampass", 4).toInt (); if(!(npreampass_>=2 && npreampass_<=4)) npreampass_=4;
  aggressive_ = settings_->value ("Aggressive", 1).toInt (); if(!(aggressive_>=1 && aggressive_<=5)) aggressive_=1;
  harmonicsdepth_ = settings_->value ("HarmonicsDecodingDepth", 0).toInt (); if(!(harmonicsdepth_>=0 && harmonicsdepth_<=4)) harmonicsdepth_=0;
  ntopfreq65_ = settings_->value ("TopFrequencyJT65", 2700).toInt (); if(!(ntopfreq65_>=100 && ntopfreq65_<=5000)) ntopfreq65_=2700;
  nAnswerCQCounter_ = settings_->value ("SeqAnswerCQCounterValue", 4).toInt (); if(!(nAnswerCQCounter_>=1 && nAnswerCQCounter_<=21)) nAnswerCQCounter_=4;
  nAnswerInCallCounter_ = settings_->value ("SeqAnswerInCallCounterValue", 4).toInt (); if(!(nAnswerInCallCounter_>=1 && nAnswerInCallCounter_<=21)) nAnswerInCallCounter_=4;
  nSentRReportCounter_ = settings_->value ("SeqSentRReportCounterValue", 5).toInt (); if(!(nSentRReportCounter_>=1 && nSentRReportCounter_<=21)) nSentRReportCounter_=5;
  nSentRR7373Counter_ = settings_->value ("SeqSentRR7373CounterValue", 4).toInt (); if(!(nSentRR7373Counter_>=1 && nSentRR7373Counter_<=21)) nSentRR7373Counter_=4;
  nsingdecatt_ = settings_->value ("nSingleDecodeAttempts", 1).toInt (); if(!(nsingdecatt_>=1 && nsingdecatt_<=3)) nsingdecatt_=1;
  fmaskact_ = settings_->value ("FMaskDecoding", false).toBool ();
  answerCQCount_ = settings_->value ("SeqAnswerCQCount", true).toBool ();
  answerInCallCount_ = settings_->value ("SeqAnswerInCallCount", true).toBool ();
  sentRReportCount_ = settings_->value ("SeqSentRReportCount", true).toBool ();
  sentRR7373Count_ = settings_->value ("SeqSentRR7373Count", true).toBool ();
  strictdirCQ_ = settings_->value ("StrictDirectionalCQ", false).toBool ();
  halttxreplyother_ = settings_->value ("SeqHaltTxReplyOther", false).toBool ();
  waitAndReply_ = settings_->value (contest_profile::own_key ("WaitAndReply"), false).toBool ();   // CE3TSK 2026-10-21: ours, off
  checkSWR_ = settings_->value (contest_profile::own_key ("CheckSWR"), false).toBool ();   // CE3TSK 2026-10-23: ours (WSJT-X's name), off

  if(settings_->value ("HideFreeMsgs").toString()=="false" || settings_->value ("HideFreeMsgs").toString()=="true")
    hidefree_ = settings_->value ("HideFreeMsgs").toBool ();
  else hidefree_ = false;

  hide2ndHash_ = settings_->value ("HideMsgsWith2ndCallAsHash", false).toBool ();
  hideOwnContinent_ = settings_->value ("HideMsgsWithOwnContinent", false).toBool ();

  if(settings_->value ("ShowCQMsgsOnly").toString()=="false" || settings_->value ("ShowCQMsgsOnly").toString()=="true")
    showcq_ = settings_->value ("ShowCQMsgsOnly").toBool ();
  else showcq_ = false;

  if(settings_->value ("ShowCQRRR73MsgsOnly").toString()=="false" || settings_->value ("ShowCQRRR73MsgsOnly").toString()=="true")
    showcqrrr73_ = settings_->value ("ShowCQRRR73MsgsOnly").toBool ();
  else showcqrrr73_ = false;

  if(settings_->value ("ShowCQ73MsgsOnly").toString()=="false" || settings_->value ("ShowCQ73MsgsOnly").toString()=="true")
    showcq73_ = settings_->value ("ShowCQ73MsgsOnly").toBool ();
  else showcq73_ = false;

  enableContent_ = settings_->value ("EnableContent", false).toBool ();

  if(settings_->value ("EnableCountryFilter").toString()=="false" || settings_->value ("EnableCountryFilter").toString()=="true")
    enableCountryFilter_ = settings_->value ("EnableCountryFilter").toBool ();
  else enableCountryFilter_ = false;

  if(settings_->value ("EnableCallsignFilter").toString()=="false" || settings_->value ("EnableCallsignFilter").toString()=="true")
    enableCallsignFilter_ = settings_->value ("EnableCallsignFilter", false).toBool ();
  else enableCallsignFilter_ = false;

  do_snr_ = settings_->value ("CATRequestSNR", false).toBool ();
  do_pwr_ = settings_->value ("CATRequestPower", false).toBool ();
  rig_power_ = settings_->value ("RigPower", false).toBool ();
  rig_power_off_ = settings_->value ("RigPower_off", rig_power_).toBool ();
  rig_ptt_share_ = settings_->value ("RigShare_ptt", false).toBool ();
  tci_audio_ = settings_->value ("TCIAudio", is_tci_).toBool ();
  if(settings_->value ("hideAfrica").toString()=="false" || settings_->value ("hideAfrica").toString()=="true")
    hideAfrica_ = settings_->value ("hideAfrica").toBool ();
  else hideAfrica_ = false;

  if(settings_->value ("hideAntarctica").toString()=="false" || settings_->value ("hideAntarctica").toString()=="true")
    hideAntarctica_ = settings_->value ("hideAntarctica").toBool ();
  else hideAntarctica_ = false;

  if(settings_->value ("hideAsia").toString()=="false" || settings_->value ("hideAsia").toString()=="true")
    hideAsia_ = settings_->value ("hideAsia").toBool ();
  else hideAsia_ = false;

  if(settings_->value ("hideEurope").toString()=="false" || settings_->value ("hideEurope").toString()=="true")
    hideEurope_ = settings_->value ("hideEurope").toBool ();
  else hideEurope_ = false;

  if(settings_->value ("hideOceania").toString()=="false" || settings_->value ("hideOceania").toString()=="true")
    hideOceania_ = settings_->value ("hideOceania").toBool ();
  else hideOceania_ = false;

  if(settings_->value ("hideNAmerica").toString()=="false" || settings_->value ("hideNAmerica").toString()=="true")
    hideNAmerica_ = settings_->value ("hideNAmerica").toBool ();
  else hideNAmerica_ = false;

  if(settings_->value ("hideSAmerica").toString()=="false" || settings_->value ("hideSAmerica").toString()=="true")
    hideSAmerica_ = settings_->value ("hideSAmerica").toBool ();
  else hideSAmerica_ = false;

  save_directory_.setPath (settings_->value ("SaveDir", default_save_directory_.absolutePath ()).toString ());

  {
    //
    // retrieve audio input device
    //
    auto saved_name = settings_->value ("SoundInName").toString ();

    // deal with special Windows default audio devices
    auto default_device = QAudioDeviceInfo::defaultInputDevice ();
    if (saved_name == default_device.deviceName ())
      {
        audio_input_device_ = default_device;
        default_audio_input_device_selected_ = true;
      }
    else
      {
        default_audio_input_device_selected_ = false;
        Q_FOREACH (auto const& p, QAudioDeviceInfo::availableDevices (QAudio::AudioInput)) // available audio input devices
          {
            if (p.deviceName () == saved_name)
              {
                audio_input_device_ = p;
              }
          }
      }
  }

  {
    //
    // retrieve audio output device
    //
    auto saved_name = settings_->value("SoundOutName").toString();

    // deal with special Windows default audio devices
    auto default_device = QAudioDeviceInfo::defaultOutputDevice ();
    if (saved_name == default_device.deviceName ())
      {
        audio_output_device_ = default_device;
        default_audio_output_device_selected_ = true;
      }
    else
      {
        default_audio_output_device_selected_ = false;
        Q_FOREACH (auto const& p, QAudioDeviceInfo::availableDevices (QAudio::AudioOutput)) // available audio output devices
          {
            if (p.deviceName () == saved_name)
              {
                audio_output_device_ = p;
              }
          }
      }
  }

  // retrieve audio channel info
  audio_input_channel_ = AudioDevice::fromString (settings_->value ("AudioInputChannel", "Mono").toString ());
  audio_output_channel_ = AudioDevice::fromString (settings_->value ("AudioOutputChannel", "Mono").toString ());

  type_2_msg_gen_ = settings_->value ("Type2MsgGen", QVariant::fromValue (Configuration::type_2_msg_3_full)).value<Configuration::Type2MsgGen> ();

  if(settings_->value ("MonitorOFF").toString()=="false" || settings_->value ("MonitorOFF").toString()=="true")
    monitor_off_at_startup_ = settings_->value ("MonitorOFF").toBool ();
  else monitor_off_at_startup_ = false;

  monitor_last_used_ = settings_->value ("MonitorLastUsed", false).toBool ();
  spot_to_psk_reporter_ = settings_->value ("PSKReporter", true).toBool (); /* CE3TSK: on unless the user turned it off */
  spot_to_dxsummit_ = settings_->value ("AllowSpotsDXSummit", false).toBool ();
  /* CE3TSK: off by the operator's decision 2026-09-16 - their own station has run it off for
     years. It does mean a fresh install forwards decodes flagged isWrong () to UDP consumers such
     as JTAlert, which may re-spot them; the fork's phantom-decode report gate (irpt>105) is what
     keeps the worst of them out of reports. */
  prevent_spotting_false_ = settings_->value ("preventFalseUDPspots", false).toBool ();

  if(settings_->value ("ApplyFiltersToUDPmessages").toString()=="false" || settings_->value ("ApplyFiltersToUDPmessages").toString()=="true")
    filterUDP_ = settings_->value ("ApplyFiltersToUDPmessages").toBool ();
  else filterUDP_ = false;

  /* CE3TSK 2026-11-24 (TODO.md 3.-283, the operator: "save the eqsl data in an extra file only read by me just like the
     new qrz.com one, and add a code that takes the existing data from the ini and saves it to the new file on first run
     and from then on use the new file"): eQSL's login in JTDX_eqsl.login, the owner's alone (loginfile.h). The first
     run moves the settings file's three - and only once they are safe in the file are they removed from the settings
     file; a file that cannot be written leaves them where they are, read from there. Stock JTDX, which shares the
     settings file, finds none of them afterwards. "EQSLSend" stays in the settings file: it is no secret. */
  {
    auto const file = eqsl_login_file ();
    QStringList const in_settings {settings_->value ("EQSLUser").toString (), settings_->value ("EQSLPasswd").toString (),
                                   settings_->value ("EQSLNick").toString ()};
    if (!QFile::exists (file) && !in_settings.join (QString {}).isEmpty () && login_file::write (file, in_settings).isEmpty ())
      for (auto const* key : {"EQSLUser", "EQSLPasswd", "EQSLNick"}) settings_->remove (key);
    QStringList const login {QFile::exists (file) ? login_file::read (file, 3) : in_settings};
    eqsl_username_ = login.value (0);
    eqsl_passwd_ = login.value (1);
    eqsl_nickname_ = login.value (2);
  }
  send_to_eqsl_ = settings_->value ("EQSLSend", false).toBool ();
  /* CE3TSK 2026-11-24 (TODO.md 3.-285, the operator: "Let's relax the requirement to what eQSL really needs"): eQSL's
     upload needs the user and the password ("Error: Missing eQSL_User", "Error: Missing eQSL_Pswd"); the QTH nickname
     is optional - eQSL's ImportADIF.txt: without it eQSL files a QSO "by looking at the QSO Date and determining which
     account has the correct Callsign Start and End Date" (eqsl.h). The inherited box wanted all three. */
  if(eqsl_username_.isEmpty () || eqsl_passwd_.isEmpty ()) {
    ui_->eqsl_check_box->setChecked (false); ui_->eqsl_check_box->setEnabled (false); send_to_eqsl_=false; 
  }
  usesched_ = settings_->value ("UseSchedBands", false).toBool ();
  sched_hh_1_ = settings_->value ("Sched_hh_1", "").toString ();
  sched_mm_1_ = settings_->value ("Sched_mm_1", "").toString ();
  sched_band_1_ = settings_->value ("Sched_band_1", "").toString ();
  sched_mix_1_ = settings_->value ("Sched_mix_1", false).toBool ();
  sched_hh_2_ = settings_->value ("Sched_hh_2", "").toString ();
  sched_mm_2_ = settings_->value ("Sched_mm_2", "").toString ();
  sched_band_2_ = settings_->value ("Sched_band_2", "").toString ();
  sched_mix_2_ = settings_->value ("Sched_mix_2", false).toBool ();
  sched_hh_3_ = settings_->value ("Sched_hh_3", "").toString ();
  sched_mm_3_ = settings_->value ("Sched_mm_3", "").toString ();
  sched_band_3_ = settings_->value ("Sched_band_3", "").toString ();
  sched_mix_3_ = settings_->value ("Sched_mix_3", false).toBool ();
  sched_hh_4_ = settings_->value ("Sched_hh_4", "").toString ();
  sched_mm_4_ = settings_->value ("Sched_mm_4", "").toString ();
  sched_band_4_ = settings_->value ("Sched_band_4", "").toString ();
  sched_mix_4_ = settings_->value ("Sched_mix_4", false).toBool ();
  sched_hh_5_ = settings_->value ("Sched_hh_5", "").toString ();
  sched_mm_5_ = settings_->value ("Sched_mm_5", "").toString ();
  sched_band_5_ = settings_->value ("Sched_band_5", "").toString ();
  sched_mix_5_ = settings_->value ("Sched_mix_5", false).toBool ();

//check scheduler settings for consistency
  if(sched_hh_1_.isEmpty ()) { sched_mm_1_=""; ui_->mmComboBox_1->setEnabled(false); }
  if(sched_mm_1_.isEmpty ()) { sched_band_1_=""; ui_->bandComboBox_1->setCurrentIndex(-1); ui_->bandComboBox_1->setEnabled(false); }
  if(sched_band_1_.isEmpty ()) { ui_->band_mix_check_box_1->setEnabled(false); ui_->band_mix_check_box_1->setChecked (false); sched_hh_2_=""; ui_->hhComboBox_2->setEnabled(false); }

  if(sched_hh_2_.isEmpty ()) { sched_mm_2_=""; ui_->mmComboBox_2->setEnabled(false); }
  if(sched_mm_2_.isEmpty ()) { sched_band_2_=""; ui_->bandComboBox_2->setCurrentIndex(-1); ui_->bandComboBox_2->setEnabled(false); }
  if(sched_band_2_.isEmpty ()) { ui_->band_mix_check_box_2->setEnabled(false); ui_->band_mix_check_box_2->setChecked (false); sched_hh_3_=""; ui_->hhComboBox_3->setEnabled(false); }

  if(sched_hh_3_.isEmpty ()) { sched_mm_3_=""; ui_->mmComboBox_3->setEnabled(false); }
  if(sched_mm_3_.isEmpty ()) { sched_band_3_=""; ui_->bandComboBox_3->setCurrentIndex(-1); ui_->bandComboBox_3->setEnabled(false); }
  if(sched_band_3_.isEmpty ()) { ui_->band_mix_check_box_3->setEnabled(false); ui_->band_mix_check_box_3->setChecked (false); sched_hh_4_=""; ui_->hhComboBox_4->setEnabled(false); }

  if(sched_hh_4_.isEmpty ()) { sched_mm_4_=""; ui_->mmComboBox_4->setEnabled(false); }
  if(sched_mm_4_.isEmpty ()) { sched_band_4_=""; ui_->bandComboBox_4->setCurrentIndex(-1); ui_->bandComboBox_4->setEnabled(false); }
  if(sched_band_4_.isEmpty ()) { ui_->band_mix_check_box_4->setEnabled(false); ui_->band_mix_check_box_4->setChecked (false); sched_hh_5_=""; ui_->hhComboBox_5->setEnabled(false); }

  if(sched_hh_5_.isEmpty ()) { sched_mm_5_=""; ui_->mmComboBox_5->setEnabled(false); }
  if(sched_mm_5_.isEmpty ()) { sched_band_5_=""; ui_->bandComboBox_5->setCurrentIndex(-1); ui_->bandComboBox_5->setEnabled(false); }
  if(sched_band_5_.isEmpty ()) { ui_->band_mix_check_box_5->setEnabled(false); ui_->band_mix_check_box_5->setChecked (false); }

  if(settings_->value ("After73").toString()=="false" || settings_->value ("After73").toString()=="true")
    id_after_73_ = settings_->value ("After73").toBool ();
  else id_after_73_ = false;

  if(settings_->value ("TxQSYAllowed").toString()=="true" || settings_->value ("TxQSYAllowed").toString()=="true")
    tx_QSY_allowed_ = settings_->value ("TxQSYAllowed").toBool ();
  else tx_QSY_allowed_ = false;

  macros_.setStringList (settings_->value ("Macros", QStringList {"@ TNX 73","TU ^ 73","@ &","@ #","@ R#"}).toStringList ());

  region_ = settings_->value ("Region", QVariant::fromValue (IARURegions::ALL)).value<IARURegions::Region> ();

  if (settings_->contains ("FrequenciesForModes"))
    {
      auto const& v = settings_->value ("FrequenciesForModes");
      if (v.isValid ())
        {
          frequencies_.frequency_list (v.value<FrequencyList_v2::FrequencyItems> ());
          /* CE3TSK: the table is stored whole, so FT2's default rows - added to the shipped list in
             2026-09 - never reach a profile that already has a table of its own, and the mode would
             have no working frequency anywhere. Seed them once. The flag is what makes it once: an
             operator who deletes the rows keeps them deleted. */
          /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144's rows the same way, under a flag of their own; the
             two steps are FrequencyList_v2::seed_rows and restore_rows now (test/harness/test_freqseed.cpp) */
          // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): and Q65's
          for (auto const& added : {std::make_pair (Modes::FT2, "FT2FrequenciesSeeded"),
                                    std::make_pair (Modes::MSK144, "MSK144FrequenciesSeeded"),
                                    std::make_pair (Modes::Q65, "Q65FrequenciesSeeded"),
                                    std::make_pair (Modes::JTTY, "JTTYFrequenciesSeeded")})   // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): and JTTY's
            {
              if (settings_->value (added.second, false).toBool ()) continue;
              auto list = frequencies_.frequency_list ();
              if (FrequencyList_v2::seed_rows (list, added.first)) frequencies_.frequency_list (list);
              settings_->setValue (added.second, true);
            }
          /* CE3TSK 2026-09-22: FT2 rows that came back as ALL. A program that does not know FT2 - stock JTDX,
             which shares this ini, or an older build of this one - reads the mode name "FT2" as the first mode,
             ALL (qt_helpers.hpp, ENUM_QDATASTREAM_OPS_IMPL), and saves the rows back that way: on 2026-09-16 a stock
             run did, and FT2's frequencies then sat in EVERY mode's band list and band buttons as defaults. So on
             every load an ALL row on exactly one of FT2's shipped frequencies (same region) is FT2 again - every
             load, because the next stock run does it again; only existing rows are touched, so an FT2 row the
             operator deleted stays deleted. */
          {
            // an FT2 row already there (re-added by hand after a stock run) keeps the ALL copy from becoming a
            // duplicate of it (review 2026-09-22). 2026-11-17: MSK144's rows the same - stock JTDX knows neither mode
            auto list = frequencies_.frequency_list ();
            bool changed {false};
            for (auto mode : {Modes::FT2, Modes::MSK144, Modes::Q65, Modes::JTTY}) changed = FrequencyList_v2::restore_rows (list, mode) || changed;
            if (changed) frequencies_.frequency_list (list);
          }
        }
      else
        {
          frequencies_.reset_to_defaults ();
        }
    }
  else
    {
      frequencies_.reset_to_defaults ();
    }

  /* CE3TSK: the contest list. Seeded the first time with the published WW Digi frequencies
     (contest_default_frequencies(), the same list the "Contest defaults" button applies) -
     the one contest implemented, and the list an operator switching it on expects to see in
     the band selector: six FT8 and six FT4 rows, not every FT row of the everyday list.
     The everyday FT8/FT4 rows remain the fallback should that list ever be empty. After
     that it is the operator's to edit, and it persists separately. */
  for (auto const activity : contests_offered ())   /* CE3TSK 2026-11-04: each its own, the live one chosen below, once the activity is read */
    {
      auto const cv = settings_->value (contest_frequencies_key (activity));
      if (cv.isValid () && cv.canConvert<FrequencyList_v2::FrequencyItems> ())
        {
          contest_lists_[int (activity)] = cv.value<FrequencyList_v2::FrequencyItems> ();
        }
      else
        {
          auto seed = contest_default_frequencies (activity);
          if (seed.isEmpty ()) seed = ft_only (frequencies_.frequency_list (), contest_rules_of (activity));   // (2026-12-15) the modes it allows
          contest_lists_[int (activity)] = seed;
        }
    }

  stations_.station_list (settings_->value ("stations").value<StationList::Stations> ());

  log_as_RTTY_ = settings_->value ("toRTTY", false).toBool ();
  report_in_comments_ = settings_->value("dBtoComments", true).toBool ();
  distance_in_comments_ = settings_->value("distanceToComments", true).toBool ();
  rig_params_.rig_name = settings_->value ("Rig", TransceiverFactory::basic_transceiver_name_).toString ();
  rig_is_dummy_ = TransceiverFactory::basic_transceiver_name_ == rig_params_.rig_name;
  is_tci_ = rig_params_.rig_name.startsWith("TCI Cli");
  rig_params_.tci_port = settings_->value ("CATTCIPort").toString ();
  rig_params_.network_port = settings_->value ("CATNetworkPort").toString ();
  rig_params_.usb_port = settings_->value ("CATUSBPort").toString ();
  rig_params_.serial_port = settings_->value ("CATSerialPort").toString ();
  rig_params_.baud = settings_->value ("CATSerialRate", 4800).toInt ();
  rig_params_.data_bits = settings_->value ("CATDataBits", QVariant::fromValue (TransceiverFactory::default_data_bits)).value<TransceiverFactory::DataBits> ();
  rig_params_.stop_bits = settings_->value ("CATStopBits", QVariant::fromValue (TransceiverFactory::default_stop_bits)).value<TransceiverFactory::StopBits> ();
  rig_params_.handshake = settings_->value ("CATHandshake", QVariant::fromValue (TransceiverFactory::handshake_default)).value<TransceiverFactory::Handshake> ();
  rig_params_.force_dtr = settings_->value ("CATForceDTR", false).toBool ();
  rig_params_.dtr_high = settings_->value ("DTR", false).toBool ();
  rig_params_.force_rts = settings_->value ("CATForceRTS", false).toBool ();
  rig_params_.rts_high = settings_->value ("RTS", false).toBool ();
  rig_params_.ptt_type = settings_->value ("PTTMethod", QVariant::fromValue (TransceiverFactory::PTT_method_VOX)).value<TransceiverFactory::PTTMethod> ();
  rig_params_.audio_source = settings_->value ("TXAudioSource", QVariant::fromValue (TransceiverFactory::TX_audio_source_front)).value<TransceiverFactory::TXAudioSource> ();
  rig_params_.ptt_port = settings_->value ("PTTport").toString ();
  data_mode_ = settings_->value ("DataMode", QVariant::fromValue (data_mode_none)).value<Configuration::DataMode> ();
  prompt_to_log_ = settings_->value ("PromptToLog", false).toBool ();   /* CE3TSK: mutually exclusive with AutoQSOLogging, which now defaults on */
  autolog_ = settings_->value ("AutoQSOLogging", true).toBool ();
  content_ = settings_->value ("Content", "AVI,CMD,GIF,HTML,HYBRID,IMAGE,JOINT,JPG,MP4,PHOTO").toString ();
  countries_ = settings_->value ("CountryFilterList", "").toString ();
  callsigns_ = settings_->value ("CallsignFilterList", "").toString ();
  insert_blank_ = settings_->value ("InsertBlank", true).toBool ();
  countryName_ = settings_->value ("countryName", true).toBool ();
  countryPrefix_ = settings_->value ("countryPrefix", false).toBool ();
  countryNameTranslated_ = settings_->value ("countryNameTranslated", false).toBool ();
  showDistance_ = settings_->value (contest_profile::own_key ("ShowDistance"), false).toBool ();   // CE3TSK 2026-10-20: ours
  countUnconfirmed_ = settings_->value (contest_profile::own_key ("CountUnconfirmedAsNew"), true).toBool ();   // 2026-11-21 (D9): on
  highlightConfirmed_ = settings_->value (contest_profile::own_key ("HighlightConfirmed"), false).toBool ();   // 2026-11-22 (D12): off
  clublog_upload_on_ = settings_->value (contest_profile::own_key ("ClubLogUpload"), false).toBool ();   // 2026-11-23 (3.-282): off
  fill_missing_grid_ = settings_->value (contest_profile::own_key ("FillMissingGrid"), true).toBool ();   // 2026-11-23 (3.-283); (3.-298) on by default
  qrz_upload_on_ = settings_->value (contest_profile::own_key ("QrzUpload"), false).toBool ();
  lotw_upload_on_ = settings_->value (contest_profile::own_key ("LotwUpload"), false).toBool ();   // 2026-11-25 (3.-303): off
  tqsl_chosen_ = settings_->value (contest_profile::own_key ("TqslPath")).toString ();
  tqsl_station_ = settings_->value (contest_profile::own_key ("TqslStation")).toString ();
  showAzimuth_ = settings_->value (contest_profile::own_key ("ShowAzimuth"), false).toBool ();
  usStates_ = settings_->value (contest_profile::own_key ("ShowUSStates"), true).toBool ();   /* CE3TSK */

  if(settings_->value ("callsignLogFiltering").toString()=="false" || settings_->value ("callsignLogFiltering").toString()=="true")
    callNotif_ = settings_->value ("callsignLogFiltering").toBool ();
  else callNotif_ = false;

  if(settings_->value ("gridLogFiltering").toString()=="false" || settings_->value ("gridLogFiltering").toString()=="true")
    gridNotif_ = settings_->value ("gridLogFiltering").toBool ();
  else gridNotif_ = false;

  next_txtColor_ = txtColor_ = settings_->value ("txtColor", false).toBool ();
  next_workedColor_ = workedColor_ = settings_->value ("workedColor", false).toBool ();
  next_workedStriked_ = workedStriked_ = settings_->value ("workedStriked", false).toBool ();
  next_workedUnderlined_ = workedUnderlined_ = settings_->value ("workedUnderlined", true).toBool ();

  if(settings_->value ("workedDontShow").toString()=="false" || settings_->value ("workedDontShow").toString()=="true")
    next_workedDontShow_ = workedDontShow_ = settings_->value ("workedDontShow").toBool ();
  else next_workedDontShow_ = workedDontShow_ = false;   /* CE3TSK 2026-10-04: the live value too - a profile without the
     key (a fresh install until the first OK) left it unset, so worked stations were hidden or not by whatever the
     memory held (inherited from JTDX; found by the review item 9 comparison, test_unsetsettings) */

  /* CE3TSK 2026-10-04 (review item 9): the tiers, one table - tiers[] holds each key and its default */
  for (auto const& t : tiers)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
      {
        bool const fallback = Fallback::FreshInstall == o->fallback ? !settings_->contains ("newDXCC") : Fallback::On == o->fallback;
        this->*o->live = settings_->value (tier_key (o->key, o->ours), fallback).toBool ();
        if (o->next) this->*o->next = this->*o->live;
      }
  /* CE3TSK: special operating activity. Migrated once from the WWDigiContest boolean that
     used to live under [Common] with the Misc menu item, so an existing contest setting is
     carried over rather than silently reset. */
  {
    int stored = settings_->value ("SpecialOpActivity", -1).toInt ();
    if (stored < 0) {
      /* read_settings() runs inside SettingsGroup "Configuration", so step out of it to
         reach the old top level key and step back in. The pair is nesting balanced: the
         SettingsGroup destructor closes the group this beginGroup() reopens. */
      settings_->endGroup ();
      bool const legacy = settings_->value ("Common/WWDigiContest", false).toBool ();
      settings_->beginGroup ("Configuration");
      stored = legacy ? static_cast<int> (SpecialOperatingActivity::WW_DIGI)
                      : static_cast<int> (SpecialOperatingActivity::NONE);
    }
    if (stored < 0 || stored > static_cast<int> (SpecialOperatingActivity::DMC_FT8)) stored = 0;   // (2026-12-29) the last one offered
    specialOp_ = static_cast<SpecialOperatingActivity> (stored);
  }
  /* CE3TSK: SpecialOpGridSaved was the flag of the first interlock, which parked only the
     three grid settings. SpecialOpSaved replaced it when the parked set grew. Nothing reads
     it, so drop it rather than leave it in the file for good. */
  settings_->remove ("SpecialOpGridSaved");
  next_newPotential_ = newPotential_ = settings_->value ("newPotential", false).toBool ();
  otherMessagesMarker_ = settings_->value ("OtherStandardMessagesMarker", true).toBool () && !newPotential_;
  RR73Marker_= settings_->value ("73RR73Marker", true).toBool ();   /* CE3TSK: it also sets QsoHistory::RFIN, the only way auto sequence sees a station that has just signed off */
  on_RR73_marker_check_box_clicked(RR73Marker_);
  redMarker_ = settings_->value ("redMarker", true).toBool ();
  blueMarker_ = settings_->value ("blueMarker", false).toBool ();
  hidehintMarker_ = settings_->value ("hidehintMarker", false).toBool ();
  clear_DX_ = settings_->value ("ClearCallGrid", true).toBool ();

  clear_DX_exit_ = settings_->value ("ClearCallGridExit", true).toBool ();
  miles_ = settings_->value ("Miles", false).toBool ();
  scroll_ = settings_->value ("Scroll", false).toBool ();
  watchdog_ = settings_->value ("TxWatchdogTimer", 6).toInt (); if(!(watchdog_>=0 && watchdog_<=999)) watchdog_=6;
  tunetimer_ = settings_->value ("TuneTimer", 30).toInt (); if(!(tunetimer_>=0 && tunetimer_<=300)) tunetimer_=30;
  TX_messages_ = settings_->value ("Tx2QSO", true).toBool ();
  hide_TX_messages_ = settings_->value ("HideTxMessages", false).toBool ();
  decode_at_52s_ = settings_->value("Decode52",false).toBool ();
  beepOnMyCall_ = settings_->value("BeepOnMyCall", false).toBool();

  /* CE3TSK: the parked set, read after every setting it shadows so that a key absent from
     the file can fall back to the live value. That matters when a build adds a setting to
     the forced set while the operator is already in a contest: SpecialOpSaved is true, so
     accept() will not capture again, and a struct default would be handed back on leaving
     the contest in place of the value actually in use. */
  auto parked = [this] (QString const& key, bool live) {
    return settings_->contains (key) ? settings_->value (key).toBool () : live;
  };
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
      if (o->parked) savedSpecialOp_.*o->parked = parked (tier_key (o->parked_key, o->ours), this->*o->live);
  savedSpecialOp_.autolog = parked ("SpecialOpSavedAutolog", autolog_);
  savedSpecialOp_.clearDX = parked ("SpecialOpSavedClearDX", clear_DX_);
  savedSpecialOp_.distanceInComments = parked ("SpecialOpSavedDistanceComments", distance_in_comments_);
  savedSpecialOp_.promptToLog = parked ("SpecialOpSavedPromptToLog", prompt_to_log_);
  savedSpecialOp_.logAsRTTY = parked ("SpecialOpSavedLogAsRTTY", log_as_RTTY_);
  savedSpecialOp_.reportInComments = parked ("SpecialOpSavedReportComments", report_in_comments_);
  savedSpecialOp_.usesched = parked ("SpecialOpSavedUseSched", usesched_);
  for (auto const& c : counters)   // CE3TSK 2026-11-04 (TODO.md 3.-232)
    {
      savedSpecialOp_.*c.parked_on = parked (tier_key (c.parked_on_key, true), this->*c.on);
      auto const * const spin = ui_.data ()->*c.number;
      int const n = settings_->value (tier_key (c.parked_value_key, true), this->*c.value).toInt ();
      savedSpecialOp_.*c.parked_value = n >= spin->minimum () && n <= spin->maximum () ? n : this->*c.value;
    }
  specialOpSaved_ = settings_->value ("SpecialOpSaved", false).toBool ();
  /* CE3TSK 2026-10-04 (review): an activity this build does not offer - None and contests_offered ()'s are; the others come from
     a hand-edited profile or another build - is left here, as choosing None and OK leaves a contest. The dialog showed
     None for it, but OK applied that activity's forcing and silently overwrote the operator's tier edits. Its parked
     set comes back, so no parked set is left behind without a contest (it would be handed back on some later exit). */
  if (SpecialOperatingActivity::NONE != specialOp_ && !contest_rules_of (specialOp_).running)
    {
      specialOp_ = SpecialOperatingActivity::NONE;
      if (specialOpSaved_) set_own_settings (savedSpecialOp_);
      specialOpSaved_ = false;
    }
  /* (TODO.md 3.-232) a contest from before the counters were forced: what the members hold is the operator's own, parked just above.
     With no parked set - a hand edited profile - the members stay the operator's until OK parks them, as every other setting here. */
  if (SpecialOperatingActivity::NONE != specialOp_ && specialOpSaved_) force_counters ();
  contest_frequencies_.frequency_list (contest_lists_.value (int (listed_contest (specialOp_))));   /* CE3TSK 2026-11-04 */
  read_contest_colors ();
  beepOnFirstMsg_ = settings_->value("BeepOnFirstMsg", false).toBool();
  rig_params_.poll_interval = settings_->value ("Polling", 1).toInt (); if(!(rig_params_.poll_interval>=0 && rig_params_.poll_interval<=999)) rig_params_.poll_interval=1;
  rig_params_.split_mode = settings_->value ("SplitMode", QVariant::fromValue (TransceiverFactory::split_mode_none)).value<TransceiverFactory::SplitMode> ();
  udp_server_name_ = settings_->value ("UDPServer", "127.0.0.1").toString ();
  udp_server_port_ = settings_->value ("UDPServerPort", 2237).toUInt ();
  udp2_server_name_ = settings_->value ("UDP2Server", "127.0.0.1").toString ();
  udp2_server_port_ = settings_->value ("UDP2ServerPort", 2333).toUInt ();
  tcp_server_name_ = settings_->value ("TCPServer", "127.0.0.1").toString ();
  tcp_server_port_ = settings_->value ("TCPServerPort", 52001).toUInt ();
  accept_udp_requests_ = settings_->value ("AcceptUDPRequests", false).toBool ();   /* CE3TSK: off until the operator asks - a UDP request can key the transmitter */

  if(settings_->value ("EnableUDP1adifSending").toString()=="false" || settings_->value ("EnableUDP1adifSending").toString()=="true")
    enable_udp1_adif_sending_ = settings_->value("EnableUDP1adifSending").toBool ();
  else enable_udp1_adif_sending_ = true;
  if(settings_->value ("EnableUDP2adifBroadcast").toString()=="false" || settings_->value ("EnableUDP2adifBroadcast").toString()=="true")
    enable_udp2_broadcast_ = settings_->value("EnableUDP2adifBroadcast").toBool ();
  else enable_udp2_broadcast_ = false;
  if(settings_->value ("EnableTCPConnection").toString()=="false" || settings_->value ("EnableTCPConnection").toString()=="true")
    enable_tcp_connection_ = settings_->value("EnableTCPConnection").toBool ();
  else enable_tcp_connection_ = false;

  write_decoded_ = settings_->value ("WriteDecodedALLTXT", true).toBool ();
  write_decoded_debug_ = settings_->value ("WriteDecodedDebugALLTXT", false).toBool ();
  /* CE3TSK 2026-09-30: JTDX_contest's own keys, beside the colours (contestprofile.h) - stock JTDX
     has no such settings. On by default, so a fresh install and an upgrade both start marking. */
  /* CE3TSK 2026-10-04: the keys were named FalseDecode* until the operator renamed false decodes phantom decodes (a
     false decode implies a fault in the decoder; these are decodes noise made plausible) - a profile saved before
     keeps its choices. write_settings writes both keys with the same value, so they differ only when an older build
     (a rollback) wrote the old one later - which then wins (review); a profile with only the new key reads that */
  for (auto const& o : phantom_options)
    this->*o.member = settings_->value (contest_profile::own_key (QString {"FalseDecode"} + o.name),
                                        settings_->value (contest_profile::own_key (QString {"PhantomDecode"} + o.name), true)).toBool ();
  udpWindowToFront_ = settings_->value ("udpWindowToFront",false).toBool ();
  udpWindowRestore_ = settings_->value ("udpWindowRestore",false).toBool ();
  frequency_calibration_intercept_ = settings_->value ("CalibrationIntercept", 0.).toDouble ();
  frequency_calibration_slope_ppm_ = settings_->value ("CalibrationSlopePPM", 0.).toDouble ();

  if(settings_->value ("pwrBandTxMemory").toString()=="false" || settings_->value ("pwrBandTxMemory").toString()=="true")
    pwrBandTxMemory_ = settings_->value("pwrBandTxMemory").toBool ();
  else pwrBandTxMemory_ = true;

  if(settings_->value ("pwrBandTuneMemory").toString()=="false" || settings_->value ("pwrBandTuneMemory").toString()=="true")
    pwrBandTuneMemory_ = settings_->value("pwrBandTuneMemory").toBool ();
  else pwrBandTuneMemory_ = true;
}

void Configuration::add_callsign_hideFilter (QString basecall)
{
  QString curcallsigns = m_->callsigns_;
  if(curcallsigns.isEmpty ()) { m_->callsigns_ = basecall; m_->enableCallsignFilter_ = true;}
  else { if(!curcallsigns.contains ("," + basecall + ",") && !curcallsigns.endsWith (basecall) && !curcallsigns.startsWith (basecall)) m_->callsigns_ = curcallsigns + "," + basecall; }
}

void Configuration::set_jtdxtime (JTDXDateTime * jtdxtime)
{
  m_->jtdxtime_ = jtdxtime;
}

void Configuration::set_country_lookup (std::function<QString (QString const&)> lookup)   // CE3TSK 2026-10-04
{
  m_->country_lookup_ = lookup;
}

/* CE3TSK 2026-10-04: the operator's own call and grid as the boxes hold them, judged as a decode's (ownstation.h) - the
   grid's form always, the country check only with the lookup MainWindow hands over */
own_station::Verdict Configuration::impl::own_verdict () const
{
  auto const none = [] (QString const&) {return QString {};};
  QString const call = ui_->callsign_line_edit->text (), grid = ui_->grid_line_edit->text ();
  return country_lookup_ ? own_station::judge (call, grid, country_lookup_) : own_station::judge (call, grid, none);
}

QString Configuration::impl::own_call_doubt (own_station::Verdict const& v) const
{
  if (own_station::Call::NoCountry != v.call) return {};
  return tr ("No DXCC country in cty.dat has the prefix of %1.").arg (ui_->callsign_line_edit->text ().trimmed ().toUpper ());
}

QString Configuration::impl::own_grid_doubt (own_station::Verdict const& v) const
{
  switch (v.grid)
    {
    case own_station::Grid::Malformed:
      return tr ("A grid has 4, 6, 8 or 10 characters, as IO91, IO91wm, IO91wm99 or IO91wm99aa.");
    case own_station::Grid::Outside:
      return tr ("Your grid %1 does not lie in %2, the DXCC country of %3.")
        .arg (v.square, v.country, ui_->callsign_line_edit->text ().trimmed ().toUpper ());
    case own_station::Grid::Fine: break;
    }
  return {};
}

/* the boxes as the values are typed: pink while empty (as before), red while in doubt, white when fine - the doubt
   ahead of the box's own tooltip (the operator, 2026-10-04) */
void Configuration::impl::refresh_own_marks ()
{
  auto const v = own_verdict ();
  auto mark = [this] (QLineEdit * box, QString const& doubt, QString const& own) {
      bool const empty = box->text ().trimmed ().isEmpty ();
      /* a style sheet, not the palette: the dark style's sheet (darkstyle.qss) gives every QLineEdit its background,
         and a sheet beats the palette - in the dark style neither the red nor the pink ever showed (the operator).
         Nothing in doubt: no sheet of our own, the style's background. Nothing else sets a sheet on these two boxes.
         Set only when it changes: every setStyleSheet restyles the box, and this runs on each keystroke (review). */
      QString const sheet = empty || !doubt.isEmpty ()
        ? QString {"QLineEdit {background-color: %1;}"}.arg (Radio::convert_dark (empty ? "#ffccff" : "#ff9c9c", useDarkStyle_))
        : QString {};
      if (box->styleSheet () != sheet) box->setStyleSheet (sheet);
      box->setToolTip (doubt.isEmpty () ? own : "<p>" + doubt.toHtmlEscaped () + "</p>" + own);
    };
  mark (ui_->callsign_line_edit, own_call_doubt (v), call_tooltip_);
  mark (ui_->grid_line_edit, own_grid_doubt (v), grid_tooltip_);
}

/* asked on OK: keep a call or grid in doubt, or go back and correct it - a warning, never a refusal for a doubtful
   country; a grid that is not a whole locator cannot be kept (the FT8 message would carry it), so that question offers
   only "Correct it". "Correct it" puts the focus on the box in doubt, on the call when both are (the operator) */
bool Configuration::impl::own_station_confirmed ()
{
  auto const v = own_verdict ();
  if (v.fine ()) return true;
  QStringList doubts;
  for (auto const& d : {own_call_doubt (v), own_grid_doubt (v)}) if (!d.isEmpty ()) doubts << d;
  QMessageBox q {QMessageBox::Warning, tr ("Check your call and grid"), doubts.join ("\n\n"), QMessageBox::NoButton, this};
  q.setInformativeText (tr ("Distances, PSK Reporter spots and the WW Digi exchange are worked out from them."));
  QPushButton * const keep = own_station::Grid::Malformed == v.grid ? nullptr : q.addButton (tr ("&Keep it"), QMessageBox::AcceptRole);
  QPushButton * const fix = q.addButton (tr ("&Correct it"), QMessageBox::RejectRole);
  q.setDefaultButton (fix);
  q.setEscapeButton (fix);
  q.exec ();
  if (keep && q.clickedButton () == keep) return true;
  QLineEdit * const box = own_station::Call::Fine != v.call ? ui_->callsign_line_edit : ui_->grid_line_edit;
  settings_fit::show_on_page (ui_->configuration_tabs, box);   // its tab, its page scrolled to it (2026-10-19)
  box->setFocus ();
  box->selectAll ();
  return false;
}

void Configuration::impl::write_settings ()
{
  SettingsGroup g {settings_, "Configuration"};

  settings_->setValue ("MyCall", my_callsign_);
  settings_->setValue ("MyGrid", my_grid_);
  settings_->setValue ("timeFromLogFiltering", timeFrom_);
  settings_->setValue ("Content", content_);
  settings_->setValue ("CountryFilterList", countries_);
  settings_->setValue ("CallsignFilterList", callsigns_);
  write_own_colors ();   // CE3TSK: never the shared keys, see contestprofile.h
  write_contest_colors ();
  settings_->setValue ("Font", font_.toString ());
  settings_->setValue ("DecodedTextFont", decoded_text_font_.toString ());
  settings_->setValue ("IDint", id_interval_);
  settings_->setValue ("nTrials", ntrials_);
  int ntxDelay=1000*txDelay_;
  settings_->setValue ("TxDelayInt", ntxDelay);
  settings_->setValue ("nTrialsT10", ntrials10_);
  settings_->setValue ("nTrialsRxFreqT10", ntrialsrxf10_);
  settings_->setValue ("nPreampass", npreampass_);
  settings_->setValue ("Aggressive", aggressive_);
  settings_->setValue ("HarmonicsDecodingDepth", harmonicsdepth_);
  settings_->setValue ("TopFrequencyJT65", ntopfreq65_);
  settings_->setValue ("SeqAnswerCQCounterValue", nAnswerCQCounter_);
  settings_->setValue ("SeqAnswerInCallCounterValue", nAnswerInCallCounter_);
  settings_->setValue ("SeqSentRReportCounterValue", nSentRReportCounter_);
  settings_->setValue ("SeqSentRR7373CounterValue", nSentRR7373Counter_);
  settings_->setValue ("FMaskDecoding", fmaskact_);
  settings_->setValue ("SeqAnswerCQCount", answerCQCount_);
  settings_->setValue ("SeqAnswerInCallCount", answerInCallCount_);
  settings_->setValue ("SeqSentRReportCount", sentRReportCount_);
  settings_->setValue ("SeqSentRR7373Count", sentRR7373Count_);
  settings_->setValue ("StrictDirectionalCQ", strictdirCQ_);
  settings_->setValue ("SeqHaltTxReplyOther", halttxreplyother_);
  settings_->setValue (contest_profile::own_key ("WaitAndReply"), waitAndReply_);   // CE3TSK 2026-10-21
  settings_->setValue (contest_profile::own_key ("CheckSWR"), checkSWR_);   // CE3TSK 2026-10-23
  settings_->setValue ("HideFreeMsgs", hidefree_);
  settings_->setValue ("HideMsgsWith2ndCallAsHash", hide2ndHash_);
  settings_->setValue ("HideMsgsWithOwnContinent", hideOwnContinent_);
  settings_->setValue ("ShowCQMsgsOnly", showcq_);
  settings_->setValue ("ShowCQRRR73MsgsOnly", showcqrrr73_);
  settings_->setValue ("ShowCQ73MsgsOnly", showcq73_);
  settings_->setValue ("EnableContent", enableContent_);
  settings_->setValue ("EnableCountryFilter", enableCountryFilter_);
  settings_->setValue ("EnableCallsignFilter", enableCallsignFilter_);
  settings_->setValue ("CATRequestSNR", do_snr_);
  settings_->setValue ("CATRequestPower", do_pwr_);
  settings_->setValue ("RigPower", rig_power_);
  settings_->setValue ("RigPower_off", rig_power_off_);
  settings_->setValue ("RigShare_ptt", rig_ptt_share_);
  settings_->setValue ("TCIAudio", tci_audio_);
  settings_->setValue ("hideAfrica", hideAfrica_);
  settings_->setValue ("hideAntarctica", hideAntarctica_);
  settings_->setValue ("hideAsia", hideAsia_);
  settings_->setValue ("hideEurope", hideEurope_);
  settings_->setValue ("hideOceania", hideOceania_);
  settings_->setValue ("hideNAmerica", hideNAmerica_);
  settings_->setValue ("hideSAmerica", hideSAmerica_);
  settings_->setValue ("nSingleDecodeAttempts", nsingdecatt_);
  settings_->setValue ("PTTMethod", QVariant::fromValue (rig_params_.ptt_type));
  settings_->setValue ("PTTport", rig_params_.ptt_port);
  settings_->setValue ("SaveDir", save_directory_.absolutePath ());

  if (default_audio_input_device_selected_)
    {
      settings_->setValue ("SoundInName", QAudioDeviceInfo::defaultInputDevice ().deviceName ());
    }
  else
    {
      settings_->setValue ("SoundInName", audio_input_device_.deviceName ());
    }

  if (default_audio_output_device_selected_)
    {
      settings_->setValue ("SoundOutName", QAudioDeviceInfo::defaultOutputDevice ().deviceName ());
    }
  else
    {
      settings_->setValue ("SoundOutName", audio_output_device_.deviceName ());
    }

  settings_->setValue ("AudioInputChannel", AudioDevice::toString (audio_input_channel_));
  settings_->setValue ("AudioOutputChannel", AudioDevice::toString (audio_output_channel_));
  settings_->setValue ("Type2MsgGen", QVariant::fromValue (type_2_msg_gen_));
  settings_->setValue ("MonitorOFF", monitor_off_at_startup_);
  settings_->setValue ("MonitorLastUsed", monitor_last_used_);
  settings_->setValue ("PSKReporter", spot_to_psk_reporter_);
  settings_->setValue ("AllowSpotsDXSummit", spot_to_dxsummit_);
  settings_->setValue ("preventFalseUDPspots", prevent_spotting_false_);
  settings_->setValue ("ApplyFiltersToUDPmessages", filterUDP_);
  settings_->setValue ("EQSLSend", send_to_eqsl_);
  // (2026-11-24, TODO.md 3.-283) eQSL's username, password and QTH nickname: its own file (OK writes it), never here
  settings_->setValue ("UseSchedBands", usesched_);
  settings_->setValue ("Sched_hh_1", sched_hh_1_);
  settings_->setValue ("Sched_mm_1", sched_mm_1_);
  settings_->setValue ("Sched_band_1", sched_band_1_);
  settings_->setValue ("Sched_mix_1", sched_mix_1_);
  settings_->setValue ("Sched_hh_2", sched_hh_2_);
  settings_->setValue ("Sched_mm_2", sched_mm_2_);
  settings_->setValue ("Sched_band_2", sched_band_2_);
  settings_->setValue ("Sched_mix_2", sched_mix_2_);
  settings_->setValue ("Sched_hh_3", sched_hh_3_);
  settings_->setValue ("Sched_mm_3", sched_mm_3_);
  settings_->setValue ("Sched_band_3", sched_band_3_);
  settings_->setValue ("Sched_mix_3", sched_mix_3_);
  settings_->setValue ("Sched_hh_4", sched_hh_4_);
  settings_->setValue ("Sched_mm_4", sched_mm_4_);
  settings_->setValue ("Sched_band_4", sched_band_4_);
  settings_->setValue ("Sched_mix_4", sched_mix_4_);
  settings_->setValue ("Sched_hh_5", sched_hh_5_);
  settings_->setValue ("Sched_mm_5", sched_mm_5_);
  settings_->setValue ("Sched_band_5", sched_band_5_);
  settings_->setValue ("Sched_mix_5", sched_mix_5_);
  settings_->setValue ("After73", id_after_73_);
  settings_->setValue ("TxQSYAllowed", tx_QSY_allowed_);
  settings_->setValue ("Macros", macros_.stringList ());
  settings_->setValue ("FrequenciesForModes", QVariant::fromValue (frequencies_.frequency_list ()));
  contest_lists_[int (listed_contest (specialOp_))] = contest_frequencies_.frequency_list ();   /* CE3TSK 2026-11-04 */
  for (auto const activity : contests_offered ())
    settings_->setValue (contest_frequencies_key (activity), QVariant::fromValue (contest_lists_.value (int (activity))));
  settings_->setValue ("stations", QVariant::fromValue (stations_.station_list ()));
  settings_->setValue ("toRTTY", log_as_RTTY_);
  settings_->setValue ("dBtoComments", report_in_comments_);
  settings_->setValue ("distanceToComments", distance_in_comments_);
  settings_->setValue ("Rig", rig_params_.rig_name);
  settings_->setValue ("CATTCIPort", rig_params_.tci_port);
  settings_->setValue ("CATNetworkPort", rig_params_.network_port);
  settings_->setValue ("CATUSBPort", rig_params_.usb_port);
  settings_->setValue ("CATSerialPort", rig_params_.serial_port);
  settings_->setValue ("CATSerialRate", rig_params_.baud);
  settings_->setValue ("CATDataBits", QVariant::fromValue (rig_params_.data_bits));
  settings_->setValue ("CATStopBits", QVariant::fromValue (rig_params_.stop_bits));
  settings_->setValue ("CATHandshake", QVariant::fromValue (rig_params_.handshake));
  settings_->setValue ("DataMode", QVariant::fromValue (data_mode_));
  settings_->setValue ("PromptToLog", prompt_to_log_);
  settings_->setValue ("AutoQSOLogging", autolog_);
  settings_->setValue ("InsertBlank", insert_blank_);
  settings_->setValue ("countryName", countryName_);
  settings_->setValue ("countryPrefix", countryPrefix_);
  settings_->setValue ("countryNameTranslated", countryNameTranslated_);
  settings_->setValue (contest_profile::own_key ("ShowDistance"), showDistance_);   // CE3TSK 2026-10-20
  settings_->setValue (contest_profile::own_key ("CountUnconfirmedAsNew"), countUnconfirmed_);   // CE3TSK 2026-11-21
  settings_->setValue (contest_profile::own_key ("HighlightConfirmed"), highlightConfirmed_);   // CE3TSK 2026-11-22
  settings_->setValue (contest_profile::own_key ("ClubLogUpload"), clublog_upload_on_);   // CE3TSK 2026-11-23 (3.-282)
  settings_->setValue (contest_profile::own_key ("FillMissingGrid"), fill_missing_grid_);   // CE3TSK 2026-11-23 (3.-283)
  settings_->setValue (contest_profile::own_key ("QrzUpload"), qrz_upload_on_);
  settings_->setValue (contest_profile::own_key ("LotwUpload"), lotw_upload_on_);   // CE3TSK 2026-11-25 (3.-303)
  settings_->setValue (contest_profile::own_key ("TqslPath"), tqsl_chosen_);
  settings_->setValue (contest_profile::own_key ("TqslStation"), tqsl_station_);
  settings_->setValue (contest_profile::own_key ("ShowAzimuth"), showAzimuth_);
  settings_->setValue (contest_profile::own_key ("ShowUSStates"), usStates_);   /* CE3TSK */
  settings_->setValue ("callsignLogFiltering", callNotif_);
  settings_->setValue ("gridLogFiltering", gridNotif_);
  settings_->setValue ("OtherStandardMessagesMarker", otherMessagesMarker_);
  settings_->setValue ("73RR73Marker", RR73Marker_);
  settings_->setValue ("redMarker", redMarker_);
  settings_->setValue ("blueMarker", blueMarker_);
  settings_->setValue ("hidehintMarker", hidehintMarker_);
  settings_->setValue ("txtColor", txtColor_);
  settings_->setValue ("workedColor", workedColor_);
  settings_->setValue ("workedStriked", workedStriked_);
  settings_->setValue ("workedUnderlined", workedUnderlined_);
  settings_->setValue ("workedDontShow", workedDontShow_);
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep}) settings_->setValue (tier_key (o->key, o->ours), this->*o->live);
  /* CE3TSK: special operating activity and the grid highlighting it parked */
  settings_->setValue ("SpecialOpActivity", static_cast<int> (specialOp_));
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
      if (o->parked) settings_->setValue (tier_key (o->parked_key, o->ours), savedSpecialOp_.*o->parked);
  settings_->setValue ("SpecialOpSavedAutolog", savedSpecialOp_.autolog);
  settings_->setValue ("SpecialOpSavedClearDX", savedSpecialOp_.clearDX);
  settings_->setValue ("SpecialOpSavedDistanceComments", savedSpecialOp_.distanceInComments);
  settings_->setValue ("SpecialOpSavedPromptToLog", savedSpecialOp_.promptToLog);
  settings_->setValue ("SpecialOpSavedLogAsRTTY", savedSpecialOp_.logAsRTTY);
  settings_->setValue ("SpecialOpSavedReportComments", savedSpecialOp_.reportInComments);
  settings_->setValue ("SpecialOpSavedUseSched", savedSpecialOp_.usesched);
  for (auto const& c : counters)   // CE3TSK 2026-11-04 (TODO.md 3.-232)
    {
      settings_->setValue (tier_key (c.parked_on_key, true), savedSpecialOp_.*c.parked_on);
      settings_->setValue (tier_key (c.parked_value_key, true), savedSpecialOp_.*c.parked_value);
    }
  settings_->setValue ("SpecialOpSaved", specialOpSaved_);
  settings_->setValue ("newPotential", newPotential_);
  settings_->setValue ("ClearCallGrid", clear_DX_);
  settings_->setValue ("ClearCallGridExit", clear_DX_exit_);
  settings_->setValue ("Miles", miles_);
  settings_->setValue ("Scroll", scroll_);
  settings_->setValue ("TxWatchdogTimer", watchdog_);
  settings_->setValue ("TuneTimer", tunetimer_);
  settings_->setValue ("Tx2QSO", TX_messages_);
  settings_->setValue ("HideTxMessages", hide_TX_messages_);
  settings_->setValue ("CATForceDTR", rig_params_.force_dtr);
  settings_->setValue ("DTR", rig_params_.dtr_high);
  settings_->setValue ("CATForceRTS", rig_params_.force_rts);
  settings_->setValue ("RTS", rig_params_.rts_high);
  settings_->setValue ("TXAudioSource", QVariant::fromValue (rig_params_.audio_source));
  settings_->setValue ("Polling", rig_params_.poll_interval & 0x7fff);
  settings_->setValue ("SplitMode", QVariant::fromValue (rig_params_.split_mode));
  settings_->setValue ("Decode52", decode_at_52s_);
  settings_->setValue ("BeepOnMyCall", beepOnMyCall_);
  settings_->setValue ("BeepOnFirstMsg", beepOnFirstMsg_);
  settings_->setValue ("UDPServer", udp_server_name_);
  settings_->setValue ("UDPServerPort", udp_server_port_);
  settings_->setValue ("UDP2Server", udp2_server_name_);
  settings_->setValue ("UDP2ServerPort", udp2_server_port_);
  settings_->setValue ("TCPServer", tcp_server_name_);
  settings_->setValue ("TCPServerPort", tcp_server_port_);
  settings_->setValue ("AcceptUDPRequests", accept_udp_requests_);
  settings_->setValue ("EnableUDP1adifSending", enable_udp1_adif_sending_);
  settings_->setValue ("EnableUDP2adifBroadcast", enable_udp2_broadcast_);
  settings_->setValue ("EnableTCPConnection", enable_tcp_connection_);
  settings_->setValue ("WriteDecodedALLTXT", write_decoded_);
  settings_->setValue ("WriteDecodedDebugALLTXT", write_decoded_debug_);
  /* CE3TSK: the phantom-decode options. Since 2026-10-04 under the new keys AND the old ones, with the same values: a
     build of before that day - a rollback, the published rc09 - reads only the old keys and would find every option
     back at its default (review). The old keys can go once no such build is in use. */
  for (auto const& o : phantom_options)
    for (char const * prefix : {"PhantomDecode", "FalseDecode"})
      settings_->setValue (contest_profile::own_key (QString {prefix} + o.name), this->*o.member);
  settings_->setValue ("udpWindowToFront", udpWindowToFront_);
  settings_->setValue ("udpWindowRestore", udpWindowRestore_);
  settings_->setValue ("CalibrationIntercept", frequency_calibration_intercept_);
  settings_->setValue ("CalibrationSlopePPM", frequency_calibration_slope_ppm_);
  settings_->setValue ("pwrBandTxMemory", pwrBandTxMemory_);
  settings_->setValue ("pwrBandTuneMemory", pwrBandTuneMemory_);
  settings_->setValue ("Region", QVariant::fromValue (region_));  
}

void Configuration::impl::set_rig_invariants ()
{
  auto const& rig = ui_->rig_combo_box->currentText ();
  auto const& ptt_port = ui_->PTT_port_combo_box->currentText ();
  auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());

  auto CAT_PTT_enabled = transceiver_factory_.has_CAT_PTT (rig);
  auto CAT_indirect_serial_PTT = transceiver_factory_.has_CAT_indirect_serial_PTT (rig);
  auto asynchronous_CAT = transceiver_factory_.has_asynchronous_CAT (rig);
  auto is_hw_handshake = ui_->CAT_handshake_group_box->isEnabled ()
    && TransceiverFactory::handshake_hardware == static_cast<TransceiverFactory::Handshake> (ui_->CAT_handshake_button_group->checkedId ());
  is_tci_ = ui_->rig_combo_box->currentText().startsWith("TCI Cli");
  ui_->tci_audio_check_box->setVisible(is_tci_);
  ui_->test_CAT_push_button->setStyleSheet ({});

  ui_->CAT_poll_interval_label->setEnabled (!asynchronous_CAT);
  ui_->CAT_poll_interval_spin_box->setEnabled (!asynchronous_CAT);

  auto port_type = transceiver_factory_.CAT_port_type (rig);

  bool is_serial_CAT (TransceiverFactory::Capabilities::serial == port_type);
  auto const& cat_port = ui_->CAT_port_combo_box->currentText ();

  // only enable CAT option if transceiver has CAT PTT
  ui_->PTT_CAT_radio_button->setEnabled (CAT_PTT_enabled);
  ui_->PTT_VOX_radio_button->setEnabled (!is_tci_);
  ui_->PTT_DTR_radio_button->setEnabled (!is_tci_);

  auto enable_ptt_port = TransceiverFactory::PTT_method_CAT != ptt_method && TransceiverFactory::PTT_method_VOX != ptt_method;
  ui_->PTT_port_combo_box->setEnabled (enable_ptt_port);
  ui_->PTT_port_label->setEnabled (enable_ptt_port);
  ui_->rig_ptt_share_check_box->setEnabled (enable_ptt_port);
  
  if (CAT_indirect_serial_PTT)
    {
      ui_->PTT_port_combo_box->setItemData (ui_->PTT_port_combo_box->findText ("CAT")
                                            , combo_box_item_enabled, Qt::UserRole - 1);
    }
  else
    {
      ui_->PTT_port_combo_box->setItemData (ui_->PTT_port_combo_box->findText ("CAT")
                                            , combo_box_item_disabled, Qt::UserRole - 1);
      if ("CAT" == ui_->PTT_port_combo_box->currentText () && ui_->PTT_port_combo_box->currentIndex () > 0)
        {
          ui_->PTT_port_combo_box->setCurrentIndex (ui_->PTT_port_combo_box->currentIndex () - 1);
        }
    }
  ui_->PTT_RTS_radio_button->setEnabled (!((is_serial_CAT && ptt_port == cat_port && is_hw_handshake) || is_tci_));

  if (TransceiverFactory::basic_transceiver_name_ == rig)
    {
      // makes no sense with rig as "None"
      ui_->monitor_last_used_check_box->setEnabled (false);

      ui_->CAT_control_group_box->setEnabled (false);
      ui_->test_CAT_push_button->setEnabled (false);
      ui_->test_PTT_push_button->setEnabled (TransceiverFactory::PTT_method_DTR == ptt_method
                                             || TransceiverFactory::PTT_method_RTS == ptt_method);
      ui_->TX_audio_source_group_box->setEnabled (false);
      ui_->rig_power_check_box->setChecked (false);
      ui_->rig_power_off_check_box->setChecked (false);
      ui_->rig_power_check_box->setEnabled (false);
      ui_->rig_power_off_check_box->setEnabled (false);
      ui_->S_meter_check_box->setChecked (false);
      ui_->S_meter_check_box->setEnabled (false);
      ui_->output_power_check_box->setChecked (false);
      ui_->output_power_check_box->setEnabled (false);
    }
  else
    {
      ui_->monitor_last_used_check_box->setEnabled (true);
      ui_->CAT_control_group_box->setEnabled (true);
      if(!ui_->rig_combo_box->currentText().startsWith("OmniRig") && !ui_->rig_combo_box->currentText().startsWith("DX Lab") &&
         !ui_->rig_combo_box->currentText().startsWith("Ham Radio") && !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-480") &&
         !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-850") &&
         !ui_->rig_combo_box->currentText().startsWith("Kenwood TS-870")) {
         ui_->rig_power_check_box->setEnabled (true);
         ui_->rig_power_off_check_box->setEnabled (true);
         ui_->S_meter_check_box->setEnabled (true);
         ui_->output_power_check_box->setEnabled (true);
      }
      ui_->test_CAT_push_button->setEnabled (true);
      ui_->test_PTT_push_button->setEnabled (false);
      ui_->TX_audio_source_group_box->setEnabled (transceiver_factory_.has_CAT_PTT_mic_data (rig) && TransceiverFactory::PTT_method_CAT == ptt_method);
      if (port_type == TransceiverFactory::Capabilities::serial) fill_port_combo_box (ui_->CAT_port_combo_box);
      if (port_type != last_port_type_)
        {
          last_port_type_ = port_type;
          switch (port_type)
            {
            case TransceiverFactory::Capabilities::serial:
              ui_->CAT_port_combo_box->setCurrentText (rig_params_.serial_port);
              if (ui_->CAT_port_combo_box->currentText ().isEmpty () && ui_->CAT_port_combo_box->count ())
                {
                  ui_->CAT_port_combo_box->setCurrentText (ui_->CAT_port_combo_box->itemText (0));
                }
              ui_->CAT_port_label->setText (tr ("Serial Port:"));
              ui_->CAT_port_combo_box->setToolTip (tr ("Serial port used for CAT control"));
              ui_->CAT_port_combo_box->setEnabled (true);
              break;

            case TransceiverFactory::Capabilities::tci:
              ui_->CAT_port_combo_box->clear ();
              ui_->CAT_port_combo_box->setCurrentText (rig_params_.tci_port);
              ui_->CAT_port_label->setText (tr ("TCI Server:"));
              ui_->CAT_port_combo_box->setToolTip (tr ("Optional hostname and port of TCI service.\n"
                                                       "Leave blank for a sensible default on this machine.\n"
                                                       "Formats:\n"
                                                       "\thostname:port\n"
                                                       "\tIPv4-address:port\n"
                                                       "\t[IPv6-address]:port"));
              ui_->CAT_port_combo_box->setEnabled (true);
              break;

            case TransceiverFactory::Capabilities::network:
              ui_->CAT_port_combo_box->clear ();
              ui_->CAT_port_combo_box->setCurrentText (rig_params_.network_port);
              ui_->CAT_port_label->setText (tr ("Network Server:"));
              ui_->CAT_port_combo_box->setToolTip (tr ("Optional hostname and port of network service.\n"
                                                       "Leave blank for a sensible default on this machine.\n"
                                                       "Formats:\n"
                                                       "\thostname:port\n"
                                                       "\tIPv4-address:port\n"
                                                       "\t[IPv6-address]:port"));
              ui_->CAT_port_combo_box->setEnabled (true);
              break;

            case TransceiverFactory::Capabilities::usb:
              ui_->CAT_port_combo_box->clear ();
              ui_->CAT_port_combo_box->setCurrentText (rig_params_.usb_port);
              ui_->CAT_port_label->setText (tr ("USB Device:"));
              ui_->CAT_port_combo_box->setToolTip (tr ("Optional device identification.\n"
                                                       "Leave blank for a sensible default for the rig.\n"
                                                       "Format:\n"
                                                       "\t[VID[:PID[:VENDOR[:PRODUCT]]]]"));
              ui_->CAT_port_combo_box->setEnabled (true);
              break;

            default:
              ui_->CAT_port_combo_box->clear ();
              ui_->CAT_port_combo_box->setEnabled (false);
              break;
            }
        }
      ui_->CAT_serial_port_parameters_group_box->setEnabled (is_serial_CAT);
      ui_->force_DTR_combo_box->setEnabled (is_serial_CAT
                                            && (cat_port != ptt_port
                                                || !ui_->PTT_DTR_radio_button->isEnabled ()
                                                || !ui_->PTT_DTR_radio_button->isChecked ()));
      ui_->force_RTS_combo_box->setEnabled (is_serial_CAT
                                            && !is_hw_handshake
                                            && (cat_port != ptt_port
                                                || !ui_->PTT_RTS_radio_button->isEnabled ()
                                                || !ui_->PTT_RTS_radio_button->isChecked ()));
    }
  ui_->mode_group_box->setEnabled (WSJT_RIG_NONE_CAN_SPLIT
                                   || TransceiverFactory::basic_transceiver_name_ != rig);
  ui_->split_operation_group_box->setEnabled (WSJT_RIG_NONE_CAN_SPLIT
                                              || TransceiverFactory::basic_transceiver_name_ != rig);
}

namespace
{
  // CE3TSK 2026-11-21 (review): what a Club Log download was made with - the token and the call whose log it is
  QString clublog_key (QString const& token, QString const& call)
  {
    return token + '\n' + call.trimmed ().toUpper ();
  }
}

/* CE3TSK 2026-11-22 (TODO.md 3.-280): the file is what the saved token and My Call fetched - not what the button fetched
   with a token or call left unsaved, an older program's (no fingerprint), or one kept after the box was emptied */
bool Configuration::impl::clublog_current () const
{
  return club_log::token_id (clublog_key (clublog_token_, my_callsign_)) == clublog_file_id_;   // no token: no file's
}

bool Configuration::impl::qrz_current () const
{
  return club_log::token_id (qrz_key_) == qrz_file_id_;   // no key: no file's
}

/* CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's own confirmations (lotw.h). The button downloads with the login in the boxes,
   saved or not yet; the automatic downloads with the saved one. A download is full - every QSL since lotw::first_day - the
   first time, for a username or My Call the file was not fetched with, a missing file, no newest QSL known, and every
   lotw::full_days; else the QSLs since the last report's newest, merged into the file. A failure of the saved login's
   waits lotw::retry_hours: LoTW does not tell a wrong password from being busy, so it is asked at most four times a day by
   itself (LD4). Only My Call's QSLs (LD3). */
QString Configuration::impl::send_tip (QString const& site) const
{
  return tr ("Sending the QSOs you log to %1, in this run: the last answer, the QSOs waiting, a refusal. Green: the last QSO went. Red: the last try failed, or %1 refused - the line says why. Grey: nothing sent yet, or sending is off.").arg (site);
}

QString Configuration::impl::download_tip (QString const& site) const
{
  return tr ("Downloading your LoTW confirmations from %1: the last download and what it brought. Green: the last download worked. Red: it failed, or %1 refused - the line says why. Grey: nothing downloaded yet, or nothing to download with.").arg (site);
}

QString Configuration::impl::lotwqsl_id (QString const& user, QString const& call) const
{
  return user.isEmpty () ? QString {} : club_log::token_id (user.toLower () + '\n' + call.trimmed ().toUpper ());
}

bool Configuration::impl::lotwqsl_current () const
{
  return !lotwqsl_user_.isEmpty () && !lotwqsl_password_.isEmpty () && lotwqsl_id (lotwqsl_user_, my_callsign_) == lotwqsl_file_id_;
}

bool Configuration::impl::lotwqsl_full_needed (QString const& id, QDateTime const& now) const
{
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  return !QFile::exists (data_dir.absoluteFilePath (lotw::file_name)) || lotwqsl_file_id_ != id
    || settings_->value (contest_profile::own_key ("LotwLastQsl")).toString ().isEmpty ()
    || lotw::full_due (settings_->value (contest_profile::own_key ("LotwFullDownloaded")).toDateTime (), now);
}

void Configuration::impl::on_lotwqsl_download_push_button_clicked (bool)
{
  auto const user = ui_->lotwqsl_user_edit->text ().trimmed ();
  auto const password = ui_->lotwqsl_password_edit->text ();
  if (user.isEmpty () || password.isEmpty ()) return;   // the button is greyed then
  bool full {true};
  {
    SettingsGroup g {settings_, "Configuration"};
    full = lotwqsl_full_needed (lotwqsl_id (user, my_callsign_), QDateTime::currentDateTimeUtc ());
  }
  start_lotwqsl_download (user, password, full, true);
}

void Configuration::impl::lotwqsl_check_due ()
{
  if (lotwqsl_download_.running () || lotwqsl_user_.isEmpty () || lotwqsl_password_.isEmpty () || !network_manager_) return;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (lotwqsl_next_try_.isValid () && now < lotwqsl_next_try_) return;
  bool full {false};
  QDateTime last;
  {
    SettingsGroup g {settings_, "Configuration"};
    last = settings_->value (contest_profile::own_key ("LotwDownloaded")).toDateTime ();
    full = lotwqsl_full_needed (lotwqsl_id (lotwqsl_user_, my_callsign_), now);
  }
  if (!lotwqsl_current () && isVisible ()) return;   // a file not the saved login's waits while Settings are open, as the others'
  if (!full && !lotw::due (last, now)) return;
  start_lotwqsl_download (lotwqsl_user_, lotwqsl_password_, full, false);
}

void Configuration::impl::start_lotwqsl_download (QString const& user, QString const& password, bool full, bool manual)
{
  if (lotwqsl_download_.running () || !network_manager_ || user.isEmpty () || password.isEmpty ()) return;
  if (lotw::api_base ().isEmpty ())
    {
      lotwqsl_error_ = tr ("LoTW downloads are switched off (JTDX_LOTW_API).");
      update_lotwqsl_label ();
      if (manual) JTDXMessageBox::warning_message (this, tr ("Download from LoTW failed"), lotwqsl_error_);
      return;
    }
  QString since;   // empty: a full report
  if (!full)
    {
      SettingsGroup g {settings_, "Configuration"};
      since = settings_->value (contest_profile::own_key ("LotwLastQsl")).toString ();
    }
  lotwqsl_manual_ = manual;
  lotwqsl_fetch_id_ = lotwqsl_id (user, my_callsign_);
  lotwqsl_error_.clear ();
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  lotwqsl_download_.start (network_manager_, user, password, my_callsign_.trimmed ().toUpper (), since,
                        data_dir.absoluteFilePath (lotw::file_name),
                        "JTDX_contest/" + QCoreApplication::applicationVersion () + " (https://github.com/ce3tsk/jtdx_contest)");
  update_lotwqsl_label ();
}

void Configuration::impl::lotwqsl_finished (bool ok, FileDownload::Failure failure, QString const& detail)
{
  auto const manual = lotwqsl_manual_;
  lotwqsl_manual_ = false;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (ok)
    {
      {
        SettingsGroup g {settings_, "Configuration"};
        settings_->setValue (contest_profile::own_key ("LotwDownloaded"), lotwqsl_download_.started ());
        if (lotwqsl_download_.full ()) settings_->setValue (contest_profile::own_key ("LotwFullDownloaded"), lotwqsl_download_.started ());
        settings_->setValue (contest_profile::own_key ("LotwLastQsl"), lotwqsl_download_.last_qsl ());
        lotwqsl_file_id_ = lotwqsl_fetch_id_;
        settings_->setValue (contest_profile::own_key ("LotwKeyId"), lotwqsl_file_id_);
        settings_->setValue (contest_profile::own_key ("LotwConfirmed"), lotwqsl_download_.confirmed ());
        settings_->setValue (contest_profile::own_key ("LotwEntities"), lotwqsl_download_.entities ());
        settings_->remove (contest_profile::own_key ("LotwNextTry"));
      }
      lotwqsl_next_try_ = QDateTime {};
      lotwqsl_error_.clear ();
      update_lotwqsl_label ();
      Q_EMIT self_->confirmations_updated ();
      // the button's with a login not saved: the saved one's at once (its look asks only when the file is not its own)
      if (!isVisible ()) QTimer::singleShot (0, this, [this] {lotwqsl_check_due ();});
      return;
    }
  if (lotwqsl_fetch_id_ == lotwqsl_id (lotwqsl_user_, my_callsign_))   // the saved login's: its schedule waits; another's leaves it alone
    {
      lotwqsl_next_try_ = now.addSecs (qint64 {lotw::retry_hours} * 3600);
      SettingsGroup g {settings_, "Configuration"};
      settings_->setValue (contest_profile::own_key ("LotwNextTry"), lotwqsl_next_try_);
    }
  switch (failure)
    {
    case FileDownload::Failure::Rejected:
      lotwqsl_error_ = "no LoTW report" == detail ? tr ("LoTW sent no report: the username or the password may be wrong, or LoTW is busy.")
                                               : tr ("LoTW's answer was not a whole report (%1).").arg (detail);
      break;
    case FileDownload::Failure::HttpStatus: lotwqsl_error_ = tr ("The server answered with HTTP status %1.").arg (detail); break;
    case FileDownload::Failure::NoSsl: lotwqsl_error_ = tr ("SSL/TLS support is not installed, so %1 cannot be fetched.").arg ("LoTW"); break;
    case FileDownload::Failure::TooLarge: lotwqsl_error_ = tr ("The download was stopped at %1 MB.").arg (detail); break;
    case FileDownload::Failure::Write: lotwqsl_error_ = tr ("The file could not be saved: %1").arg (detail); break;
    case FileDownload::Failure::Network: lotwqsl_error_ = tr ("Network error: %1").arg (detail); break;
    }
  if (lotwqsl_next_try_.isValid () && now < lotwqsl_next_try_)
    lotwqsl_error_ += ' ' + tr ("The next try is at %1 UTC.").arg (lotwqsl_next_try_.toUTC ().toString ("yyyy-MM-dd hh:mm"));
  update_lotwqsl_label ();
  if (manual)
    JTDXMessageBox::warning_message (this, tr ("Download from LoTW failed"), lotwqsl_error_, tr ("The copy in use has not been changed."));
}

void Configuration::impl::update_lotwqsl_label ()
{
  auto const running = lotwqsl_download_.running ();
  auto const typed = !ui_->lotwqsl_user_edit->text ().trimmed ().isEmpty () && !ui_->lotwqsl_password_edit->text ().isEmpty ();
  ui_->lotwqsl_download_push_button->setEnabled (!running && typed);
  if (running)
    {
      ui_->lotwqsl_status_label->setText (tr ("downloading..."));
      return;
    }
  QDateTime last;
  int confirmed {0}, entities {0};
  {
    SettingsGroup g {settings_, "Configuration"};
    last = settings_->value (contest_profile::own_key ("LotwDownloaded")).toDateTime ();
    confirmed = settings_->value (contest_profile::own_key ("LotwConfirmed"), 0).toInt ();
    entities = settings_->value (contest_profile::own_key ("LotwEntities"), 0).toInt ();
  }
  QString text;
  if (!typed && (lotwqsl_user_.isEmpty () || lotwqsl_password_.isEmpty ()))
    text = tr ("No login: nothing is downloaded from LoTW.");
  else if (last.isValid ())
    text = tr ("%1 QSOs confirmed by LoTW, %2 DXCC entities; downloaded %3 UTC")
      .arg (QLocale {}.toString (confirmed)).arg (entities).arg (last.toUTC ().toString ("yyyy-MM-dd hh:mm"));
  else
    text = tr ("Not downloaded yet.");
  if (!lotwqsl_error_.isEmpty ()) text += '\n' + lotwqsl_error_;
  ui_->lotwqsl_status_label->setText (text);
  // (3.-300) its lamp, as Club Log's and QRZ.com's
  auto const state = !lotwqsl_error_.isEmpty () ? status_lamp::Bad
                     : last.isValid () && !lotwqsl_user_.isEmpty () && !lotwqsl_password_.isEmpty () ? status_lamp::Good : status_lamp::Idle;
  auto const why = wrap_tooltip (download_tip ("LoTW") + "\n\n" + text);
  ui_->lotwqsl_status_label->setToolTip (why);
  status_lamp::show (ui_->lotwqsl_download_lamp, state, why);
}

bool Configuration::impl::validate ()
{
  if (ui_->sound_input_combo_box->currentIndex () < 0
      && !QAudioDeviceInfo::availableDevices (QAudio::AudioInput).empty ())
    {
      message_box_critical (tr ("Invalid audio input device"));
      return false;
    }

  if (ui_->sound_output_combo_box->currentIndex () < 0
      && !QAudioDeviceInfo::availableDevices (QAudio::AudioOutput).empty ())
    {
      message_box_critical (tr ("Invalid audio output device"));
      return false;
    }

  if (!ui_->PTT_method_button_group->checkedButton ()->isEnabled ())
    {
      message_box_critical (tr ("Invalid PTT method"));
      return false;
    }

  auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
  auto ptt_port = ui_->PTT_port_combo_box->currentText ();
  if ((TransceiverFactory::PTT_method_DTR == ptt_method || TransceiverFactory::PTT_method_RTS == ptt_method)
      && (ptt_port.isEmpty ()
          || combo_box_item_disabled == ui_->PTT_port_combo_box->itemData (ui_->PTT_port_combo_box->findText (ptt_port), Qt::UserRole - 1)))
    {
      message_box_critical (tr ("Invalid PTT port"));
      return false;
    }

  return true;
}

int Configuration::impl::exec ()
{
  qrz_upload_toggled_ = false;   // CE3TSK 2026-11-23 (TODO.md 3.-282): a click on the QRZ.com box counts from here
  clublog_upload_toggled_ = false;   // (review) and on the Club Log box
  // macros can be modified in the main window
  next_macros_.setStringList (macros_.stringList ());

  have_rig_ = rig_active_;	// record that we started with a rig open
  saved_rig_params_ = rig_params_; // used to detect changes that
                                   // require the Transceiver to be
                                   // re-opened
  rig_changed_ = false;

  initialize_models ();
  /* CE3TSK 2026-10-19 (TODO.md 3.-144): no taller than the screen - its pages held at the height they need (they
     scroll, never squeeze), its size cut to the work area, OK and Cancel on the screen (settingsfit.h) */
  settings_fit::fit_dialog (this, ui_->configuration_tabs, geometry_placed_);
  geometry_placed_ = true;
  return QDialog::exec();
}

TransceiverFactory::ParameterPack Configuration::impl::gather_rig_data ()
{
  TransceiverFactory::ParameterPack result;
  result.rig_name = ui_->rig_combo_box->currentText ();

  switch (transceiver_factory_.CAT_port_type (result.rig_name))
    {
    case TransceiverFactory::Capabilities::tci:
      result.tci_port = ui_->CAT_port_combo_box->currentText ();
      result.network_port = rig_params_.network_port;
      result.usb_port = rig_params_.usb_port;
      result.serial_port = rig_params_.serial_port;
      break;

    case TransceiverFactory::Capabilities::network:
      result.network_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.usb_port = rig_params_.usb_port;
      result.serial_port = rig_params_.serial_port;
      break;

    case TransceiverFactory::Capabilities::usb:
      result.usb_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.network_port = rig_params_.network_port;
      result.serial_port = rig_params_.serial_port;
      break;

    default:
      result.serial_port = ui_->CAT_port_combo_box->currentText ();
      result.tci_port = rig_params_.tci_port;
      result.network_port = rig_params_.network_port;
      result.usb_port = rig_params_.usb_port;
      break;
    }

  result.baud = ui_->CAT_serial_baud_combo_box->currentText ().toInt ();
  result.data_bits = static_cast<TransceiverFactory::DataBits> (ui_->CAT_data_bits_button_group->checkedId ());
  result.stop_bits = static_cast<TransceiverFactory::StopBits> (ui_->CAT_stop_bits_button_group->checkedId ());
  result.handshake = static_cast<TransceiverFactory::Handshake> (ui_->CAT_handshake_button_group->checkedId ());
  result.force_dtr = ui_->force_DTR_combo_box->isEnabled () && ui_->force_DTR_combo_box->currentIndex () > 0;
  result.dtr_high = ui_->force_DTR_combo_box->isEnabled () && 1 == ui_->force_DTR_combo_box->currentIndex ();
  result.force_rts = ui_->force_RTS_combo_box->isEnabled () && ui_->force_RTS_combo_box->currentIndex () > 0;
  result.rts_high = ui_->force_RTS_combo_box->isEnabled () && 1 == ui_->force_RTS_combo_box->currentIndex ();
  result.poll_interval = ui_->CAT_poll_interval_spin_box->value ();
  if(ui_->S_meter_check_box->isChecked ()) result.poll_interval |= do__snr;
  if(ui_->output_power_check_box->isChecked ()) result.poll_interval |= do__pwr;
  if(ui_->rig_power_check_box->isChecked ()) result.poll_interval |= rig__power;
  if(ui_->rig_power_off_check_box->isChecked ()) result.poll_interval |= rig__power_off;
  if(ui_->rig_ptt_share_check_box->isChecked ()) result.poll_interval |= ptt__share;
  if(is_tci_ && ui_->tci_audio_check_box->isChecked ()) result.poll_interval |= tci__audio;
  result.ptt_type = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
  result.ptt_port = ui_->PTT_port_combo_box->currentText ();
  result.audio_source = static_cast<TransceiverFactory::TXAudioSource> (ui_->TX_audio_source_button_group->checkedId ());
  result.split_mode = static_cast<TransceiverFactory::SplitMode> (ui_->split_mode_button_group->checkedId ());
  return result;
}

void Configuration::impl::accept ()
{
  // Called when OK button is clicked.

  if (!validate ())
    {
      return;			// not accepting
    }
  if (!clublog_token_acceptable ()) return;   // CE3TSK 2026-11-21 (review): here, not in validate () - Test CAT runs that too
  if (!qrz_key_acceptable ()) return;         // CE3TSK 2026-11-22: the same for QRZ.com's key
  if (!own_station_confirmed ()) return;   // CE3TSK 2026-10-04: the operator chose to correct the call or grid

  /* CE3TSK: capture the grid highlighting as committed before this dialog run, so that
     entering a contest can park the operator's own choice. Taken here, ahead of the check
     box harvest further down, because by then the forced values have overwritten it. */
  bool const was_special_op = (specialOp_ != SpecialOperatingActivity::NONE);
  SpecialOpSettings const prev_special_op = own_settings ();

  // extract all rig related configuration parameters into temporary
  // structure for checking if the rig needs re-opening without
  // actually updating our live state
  auto temp_rig_params = gather_rig_data ();

  // open_rig() uses values from models so we use it to validate the
  // Transceiver settings before agreeing to accept the configuration
  if (temp_rig_params != rig_params_ && !open_rig ())
    {
      return;			// not accepting
    }

  QDialog::accept();            // do this before accessing custom
                                // models so that any changes in
                                // delegates in views get flushed to
                                // the underlying models before we
                                // access them

  sync_transceiver (true);	// force an update

  //
  // from here on we are bound to accept the new configuration
  // parameters so extract values from models and make them live
  //

  if (next_font_ != font_ || useDarkStyle_ != ui_->useDarkStyle_check_box->isChecked ())
    {
      useDarkStyle_ = ui_->useDarkStyle_check_box->isChecked ();
      font_ = next_font_;
      set_application_font (font_);
    }

  if (next_decoded_text_font_ != decoded_text_font_)
    {
      decoded_text_font_ = next_decoded_text_font_;
      Q_EMIT self_->decoded_text_font_changed (decoded_text_font_);
    }

  color_CQ_ = next_color_CQ_;
  color_MyCall_ = next_color_MyCall_;
  color_TxMsg_ = next_color_TxMsg_;
  color_NewCQZ_ = next_color_NewCQZ_;
  color_NewCQZBand_ = next_color_NewCQZBand_;
  color_NewITUZ_ = next_color_NewITUZ_;
  color_NewITUZBand_ = next_color_NewITUZBand_;
  color_NewDXCC_ = next_color_NewDXCC_;
  color_NewState_ = next_color_NewState_;
  color_NewDXCCBand_ = next_color_NewDXCCBand_;
  color_NewStateBand_ = next_color_NewStateBand_;
  color_NewGrid_ = next_color_NewGrid_;
  color_NewGridBand_ = next_color_NewGridBand_;
  color_NewPx_ = next_color_NewPx_;
  color_NewPxBand_ = next_color_NewPxBand_;
  color_NewCall_ = next_color_NewCall_;
  color_Unconfirmed_ = next_color_Unconfirmed_;
  color_Confirmed_ = next_color_Confirmed_;
  color_NewCallBand_ = next_color_NewCallBand_;
  color_StandardCall_ = next_color_StandardCall_;
  color_WorkedCall_ = next_color_WorkedCall_;
  color_CQ_dark_ = next_color_CQ_dark_;
  color_MyCall_dark_ = next_color_MyCall_dark_;
  color_TxMsg_dark_ = next_color_TxMsg_dark_;
  color_NewCQZ_dark_ = next_color_NewCQZ_dark_;
  color_NewCQZBand_dark_ = next_color_NewCQZBand_dark_;
  color_NewITUZ_dark_ = next_color_NewITUZ_dark_;
  color_NewITUZBand_dark_ = next_color_NewITUZBand_dark_;
  color_NewDXCC_dark_ = next_color_NewDXCC_dark_;
  color_NewState_dark_ = next_color_NewState_dark_;
  color_NewDXCCBand_dark_ = next_color_NewDXCCBand_dark_;
  color_NewStateBand_dark_ = next_color_NewStateBand_dark_;
  color_NewGrid_dark_ = next_color_NewGrid_dark_;
  color_NewGridBand_dark_ = next_color_NewGridBand_dark_;
  color_NewPx_dark_ = next_color_NewPx_dark_;
  color_NewPxBand_dark_ = next_color_NewPxBand_dark_;
  color_NewCall_dark_ = next_color_NewCall_dark_;
  color_Unconfirmed_dark_ = next_color_Unconfirmed_dark_;
  color_Confirmed_dark_ = next_color_Confirmed_dark_;
  color_NewCallBand_dark_ = next_color_NewCallBand_dark_;
  color_StandardCall_dark_ = next_color_StandardCall_dark_;
  color_WorkedCall_dark_ = next_color_WorkedCall_dark_;

  rig_params_ = temp_rig_params; // now we can go live with the rig
                                 // related configuration parameters
  rig_is_dummy_ = TransceiverFactory::basic_transceiver_name_ == rig_params_.rig_name;
  is_tci_ = rig_params_.rig_name.startsWith("TCI Cli");
  // Check to see whether SoundInThread must be restarted,
  // and save user parameters.
  {
    auto const& device_name = ui_->sound_input_combo_box->currentText ();
    if (device_name != audio_input_device_.deviceName ())
      {
        auto const& default_device = QAudioDeviceInfo::defaultInputDevice ();
        if (device_name == default_device.deviceName ())
          {
            audio_input_device_ = default_device;
          }
        else
          {
            bool found {false};
            Q_FOREACH (auto const& d, QAudioDeviceInfo::availableDevices (QAudio::AudioInput))
              {
                if (device_name == d.deviceName ())
                  {
                    audio_input_device_ = d;
                    found = true;
                  }
              }
            if (!found)
              {
                audio_input_device_ = default_device;
              }
          }
        restart_sound_input_device_ = true;
      }
  }

  {
    auto const& device_name = ui_->sound_output_combo_box->currentText ();
    if (device_name != audio_output_device_.deviceName ())
      {
        auto const& default_device = QAudioDeviceInfo::defaultOutputDevice ();
        if (device_name == default_device.deviceName ())
          {
            audio_output_device_ = default_device;
          }
        else
          {
            bool found {false};
            Q_FOREACH (auto const& d, QAudioDeviceInfo::availableDevices (QAudio::AudioOutput))
              {
                if (device_name == d.deviceName ())
                  {
                    audio_output_device_ = d;
                    found = true;
                  }
              }
            if (!found)
              {
                audio_output_device_ = default_device;
              }
          }
        restart_sound_output_device_ = true;
      }
  }

  if (audio_input_channel_ != static_cast<AudioDevice::Channel> (ui_->sound_input_channel_combo_box->currentIndex ()))
    {
      audio_input_channel_ = static_cast<AudioDevice::Channel> (ui_->sound_input_channel_combo_box->currentIndex ());
      restart_sound_input_device_ = true;
    }
  Q_ASSERT (audio_input_channel_ <= AudioDevice::Right);

  if (audio_output_channel_ != static_cast<AudioDevice::Channel> (ui_->sound_output_channel_combo_box->currentIndex ()))
    {
      audio_output_channel_ = static_cast<AudioDevice::Channel> (ui_->sound_output_channel_combo_box->currentIndex ());
      restart_sound_output_device_ = true;
    }
  Q_ASSERT (audio_output_channel_ <= AudioDevice::Both);

  auto const clublog_old_call = my_callsign_;   // CE3TSK 2026-11-21 (review): a new call is another Club Log log
  my_callsign_ = ui_->callsign_line_edit->text ();
  my_grid_ = ui_->grid_line_edit->text ();
  timeFrom_ = ui_->logTime_line_edit->text ();
  content_ = ui_->content_line_edit->text ();
  countries_ = ui_->countries_line_edit->text ();
  callsigns_ = ui_->callsigns_line_edit->text ();
  spot_to_psk_reporter_ = ui_->psk_reporter_check_box->isChecked ();
  spot_to_dxsummit_ = ui_->dxsummit_check_box->isChecked ();
  prevent_spotting_false_ = ui_->preventFalseUDP_check_box->isChecked ();
  filterUDP_ =  ui_->filterUDP_check_box->isChecked ();
  if(!ui_->eqsluser_edit->text ().isEmpty () && !ui_->eqslpasswd_edit->text ().isEmpty ()) send_to_eqsl_ = ui_->eqsl_check_box->isChecked ();   // (3.-285)
  else send_to_eqsl_ = false;
  /* CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3): QRZ.com's XML login into its own file when changed - asked anew with it */
  {
    qrz_xml::Login const login {ui_->qrz_xml_user_edit->text ().trimmed (), ui_->qrz_xml_password_edit->text ()};
    if (login != qrz_xml_login_)
      {
        auto const why = login_file::write (qrz_xml_login_file (), QStringList {login.user, login.password});
        if (!why.isEmpty ()) JTDXMessageBox::warning_message (this, tr ("The QRZ.com XML login could not be saved"), why);
        else
          {
            qrz_xml_login_ = login;
            qrz_xml_.set_login (login);
          }
      }
  }
  /* CE3TSK 2026-11-24 (TODO.md 3.-283): eQSL's login into its own file when changed - never the settings file; a file
     that cannot be written is said so, and the login in use stays what it was */
  {
    QStringList const login {ui_->eqsluser_edit->text (), ui_->eqslpasswd_edit->text (), ui_->eqslnick_edit->text ()};
    if (login != QStringList {eqsl_username_, eqsl_passwd_, eqsl_nickname_})
      {
        auto const why = login_file::write (eqsl_login_file (), login);
        if (!why.isEmpty ()) JTDXMessageBox::warning_message (this, tr ("The eQSL login could not be saved"), why);
        else
          {
            eqsl_username_ = login.value (0);
            eqsl_passwd_ = login.value (1);
            eqsl_nickname_ = login.value (2);
          }
      }
  }
  /* CE3TSK 2026-11-25 (TODO.md 3.-299): LoTW's login into its own file when changed - never the settings file; a new one is
     asked with at once (a failure's wait was the old one's) */
  {
    QStringList const login {ui_->lotwqsl_user_edit->text ().trimmed (), ui_->lotwqsl_password_edit->text ()};
    if (login != QStringList {lotwqsl_user_, lotwqsl_password_})
      {
        auto const why = login_file::write (lotwqsl_login_file (), login);
        if (!why.isEmpty ()) JTDXMessageBox::warning_message (this, tr ("The LoTW login could not be saved"), why);
        else
          {
            lotwqsl_user_ = login.value (0);
            lotwqsl_password_ = login.value (1);
            lotwqsl_next_try_ = QDateTime {};
            lotwqsl_error_.clear ();
            update_lotwqsl_label ();
          }
      }
  }
  /* CE3TSK 2026-11-21 (TODO.md 3.-280): the Club Log token into its own file (clublog.h), never the ini. A new token, or
     a new My Call (another log), is asked with at once: it may be another account's */
  {
    auto const token = ui_->clublog_token_edit->text ().trimmed ();
    bool changed {clublog_old_call.trimmed ().toUpper () != my_callsign_.trimmed ().toUpper ()};
    if (token != clublog_token_)
      {
        auto const why = club_log::write_token (clublog_token_file (), token);
        if (!why.isEmpty ())
          {
            JTDXMessageBox::warning_message (this, tr ("The Club Log token could not be saved"), why);
          }
        else
          {
            {
              SettingsGroup g {settings_, "Configuration"};
              // (review) a refusal stays with the token Club Log refused: re-written with the old token still saved,
              // so that an older program's plain "true" becomes that token's id before another is saved
              clublog_set_refused (clublog_token_, clublog_refused (clublog_token_));
              settings_->remove (contest_profile::own_key ("ClubLogRetryAfter"));
            }
            clublog_token_ = token;
            clublog_next_try_ = QDateTime {};
            clublog_error_.clear ();
            changed = true;
          }
      }
    if (changed)
      {
        clublog_error_.clear ();   // (2026-11-22) the last failure was another call's or token's (a refused call named)
        // the counts of the last download stay until a download replaces them (the operator 2026-11-21: they were lost
        // when the time of that download was thrown away here); a token or call no download has used yet is asked with
        // at once, without the 12 hours - what the button has just used is not asked again, a refused token never
        update_clublog_label ();   // (2026-11-22) the look below asks by the file's fingerprint (clublog_current)
      }
  }
  /* CE3TSK 2026-11-22 (TODO.md 3.-280): the QRZ.com key into its own file, never the ini. A new key is asked with at once:
     the file was fetched with another, so qrz_check_due () finds a full download needed */
  {
    auto const key = ui_->qrz_key_edit->text ().trimmed ();
    if (key != qrz_key_)
      {
        auto const why = club_log::write_token (qrz_key_file (), key);
        if (!why.isEmpty ())
          {
            JTDXMessageBox::warning_message (this, tr ("The QRZ.com API key could not be saved"), why);
          }
        else
          {
            {
              SettingsGroup g {settings_, "Configuration"};
              settings_->remove (contest_profile::own_key ("QrzRetryAfter"));
            }
            qrz_key_ = key;
            qrz_next_try_ = QDateTime {};
            qrz_error_.clear ();
            update_qrz_label ();
          }
      }
  }
  /* CE3TSK 2026-11-23 (TODO.md 3.-282): the logged QSOs to Club Log and QRZ.com. QRZ.com's refusal of the upload is lifted
     when its box is clicked and left ticked (a subscription bought since); Club Log's by another token or a good download.
     What waits is tried at once, with the token, key and My Call now saved */
  {
    clublog_upload_on_ = ui_->clublog_upload_check_box->isChecked ();
    qrz_upload_on_ = ui_->qrz_upload_check_box->isChecked ();
    fill_missing_grid_ = ui_->fill_missing_grid_check_box->isChecked ();   // (2026-11-23, TODO.md 3.-283)
    if (qrz_upload_on_ && qrz_upload_toggled_)
      {
        SettingsGroup g {settings_, "Configuration"};
        qrz_set_upload_refused (qrz_key_, false);
      }
    qrz_upload_toggled_ = false;
    /* (review) Club Log's refusal of another call than My Call (QSOs logged before My Call changed) is lifted the same way -
       the call added to the account since; My Call's is the downloads' too, and the download button lifts it */
    if (clublog_upload_on_ && clublog_upload_toggled_)
      {
        SettingsGroup g {settings_, "Configuration"};
        auto const mine = my_callsign_.trimmed ().toUpper ();
        for (auto const& call : clublog_upload_.station_calls ())
          if (call != mine) clublog_set_call_refused (clublog_token_, call, false);
      }
    clublog_upload_toggled_ = false;
    clublog_upload_.resume ();   // a refusal of the request in this run: OK tries again
    qrz_upload_.resume ();
    if (UploadText::Run == clublog_upload_kind_) {clublog_upload_text_.clear (); clublog_upload_kind_ = UploadText::Event;}
    if (UploadText::Run == qrz_upload_kind_) {qrz_upload_text_.clear (); qrz_upload_kind_ = UploadText::Event;}
    if (eqsl_refused_login_) {eqsl_upload_text_.clear (); eqsl_refused_login_ = false; update_eqsl_upload_label ();}   // (3.-295, the review 8) eQSL's as theirs
    configure_uploads ();
    QTimer::singleShot (0, this, [this] {clublog_upload_.send_now (); qrz_upload_.send_now ();});
  }
  // CE3TSK 2026-11-25 (TODO.md 3.-303): LoTW's - the box, the program and the Station Location as chosen; a refusal of this
  // run lifted, what waits tried at once
  {
    // (3.-304, the review) a box greyed - TQSL or its Station Locations not found just now - keeps the saved choice
    if (ui_->lotw_upload_check_box->isEnabled ()) lotw_upload_on_ = ui_->lotw_upload_check_box->isChecked ();
    tqsl_chosen_ = tqsl_pending_;
    if (ui_->tqsl_station_combo_box->count ()) tqsl_station_ = ui_->tqsl_station_combo_box->currentText ();
    lotw_upload_.resume ();
    if (lotw_upload_run_) {lotw_upload_text_.clear (); lotw_upload_run_ = false;}
    configure_lotw_upload ();
    QTimer::singleShot (0, this, [this] {lotw_upload_.send_now ();});
  }
  /* CE3TSK 2026-11-22 (TODO.md 3.-280, review): OK looks for both at once, changed or not, as Cancel does - a file that is
     not the saved token's and call's or key's (the button's, an older program's, one the start's look met with Settings
     open) is fetched again; what the button has just fetched with what is now saved is theirs, and a current file not due
     asks nothing */
  QTimer::singleShot (0, this, [this] {clublog_check_due (); qrz_check_due (); clublog_users_check_due (); lotwqsl_check_due ();});   // (3.-283 stage 4) the users file; (3.-299) and LoTW
  QTimer::singleShot (0, this, [this] {eqsl_members_check_due ();});   // (3.-286) eQSL's member list, while the fill is ticked
  usesched_ = ui_->UseSched_check_box->isChecked ();
  sched_hh_1_ = ui_->hhComboBox_1->currentText ();
  sched_mm_1_ = ui_->mmComboBox_1->currentText ();
  sched_band_1_ = ui_->bandComboBox_1->currentText ();
  sched_mix_1_ = ui_->band_mix_check_box_1->isChecked ();
  sched_hh_2_ = ui_->hhComboBox_2->currentText ();
  sched_mm_2_ = ui_->mmComboBox_2->currentText ();
  sched_band_2_ = ui_->bandComboBox_2->currentText ();
  sched_mix_2_ = ui_->band_mix_check_box_2->isChecked ();
  sched_hh_3_ = ui_->hhComboBox_3->currentText ();
  sched_mm_3_ = ui_->mmComboBox_3->currentText ();
  sched_band_3_ = ui_->bandComboBox_3->currentText ();
  sched_mix_3_ = ui_->band_mix_check_box_3->isChecked ();
  sched_hh_4_ = ui_->hhComboBox_4->currentText ();
  sched_mm_4_ = ui_->mmComboBox_4->currentText ();
  sched_band_4_ = ui_->bandComboBox_4->currentText ();
  sched_mix_4_ = ui_->band_mix_check_box_4->isChecked ();
  sched_hh_5_ = ui_->hhComboBox_5->currentText ();
  sched_mm_5_ = ui_->mmComboBox_5->currentText ();
  sched_band_5_ = ui_->bandComboBox_5->currentText ();
  sched_mix_5_ = ui_->band_mix_check_box_5->isChecked ();
  id_interval_ = ui_->CW_id_interval_spin_box->value ();
  ntrials_ = ui_->sbNtrials->value ();
  txDelay_ = ui_->sbTxDelay->value ();
  ntrials10_ = ui_->sbNtrials10->value ();
  ntrialsrxf10_ = ui_->sbNtrialsRXF10->value ();
  npreampass_= ui_->sbNpreampass->value ();
  aggressive_= ui_->sbAggressive->value ();
  harmonicsdepth_= ui_->sbHarmonics->value ();
  nsingdecatt_ = ui_->sbNsingdecatt->value ();
  ntopfreq65_ = ui_->sbTopFreq->value ();
  nAnswerCQCounter_ = ui_->sbAnswerCQCounter->value ();
  nAnswerInCallCounter_ = ui_->sbAnswerInCallCounter->value ();
  nSentRReportCounter_ = ui_->sbSentRReportCounter->value ();
  nSentRR7373Counter_ = ui_->sbSentRR7373Counter->value ();
  fmaskact_ = ui_->fMask_check_box->isChecked ();
  answerCQCount_ = ui_->answerCQCount_checkBox->isChecked ();
  answerInCallCount_ = ui_->answerInCallCount_checkBox->isChecked ();
  sentRReportCount_ = ui_->sentRReportCount_checkBox->isChecked ();
  sentRR7373Count_ = ui_->sentRR7373Count_checkBox->isChecked ();
  strictdirCQ_ = ui_->strictDirCQ_checkBox->isChecked ();
  halttxreplyother_ = ui_->haltTxReplyOther_checkBox->isChecked ();
  waitAndReply_ = ui_->waitAndReply_check_box->isChecked ();   // CE3TSK 2026-10-21
  checkSWR_ = ui_->check_SWR_check_box->isChecked ();   // CE3TSK 2026-10-23
  hidefree_ = ui_->HideFree_check_box->isChecked ();
  hide2ndHash_ = ui_->Hide2ndHash_check_box->isChecked ();
  hideOwnContinent_ = ui_->HideOwnContinent_check_box->isChecked ();
  showcq_ = ui_->ShowCQ_check_box->isChecked ();
  showcqrrr73_ = ui_->ShowCQRRR73_check_box->isChecked ();
  showcq73_ = ui_->ShowCQ73_check_box->isChecked ();
  enableContent_ = ui_->enableContent_check_box->isChecked ();
  enableCountryFilter_ = ui_->enableCountryFilter_check_box->isChecked ();
  enableCallsignFilter_ = ui_->enableCallsignFilter_check_box->isChecked ();
  do_snr_ = ui_->S_meter_check_box->isChecked ();
  do_pwr_ = ui_->output_power_check_box->isChecked ();
  rig_power_ = ui_->rig_power_check_box->isChecked ();
  rig_power_off_ = ui_->rig_power_off_check_box->isChecked ();
  rig_ptt_share_ = ui_->rig_ptt_share_check_box->isChecked ();
  tci_audio_ = ui_->tci_audio_check_box->isChecked ();
  id_after_73_ = ui_->CW_id_after_73_check_box->isChecked ();
  tx_QSY_allowed_ = ui_->tx_QSY_check_box->isChecked ();
  monitor_off_at_startup_ = ui_->monitor_off_check_box->isChecked ();
  monitor_last_used_ = ui_->monitor_last_used_check_box->isChecked ();
  type_2_msg_gen_ = static_cast<Type2MsgGen> (ui_->type_2_msg_gen_combo_box->currentIndex ());
  log_as_RTTY_ = ui_->log_as_RTTY_check_box->isChecked ();
  report_in_comments_ = ui_->report_in_comments_check_box->isChecked ();
  distance_in_comments_ = ui_->distance_in_comments_check_box->isChecked ();
  prompt_to_log_ = ui_->prompt_to_log_check_box->isChecked ();
  autolog_ = ui_->autolog_check_box->isChecked ();
  insert_blank_ = ui_->insert_blank_check_box->isChecked ();
  watchdog_ = ui_->tx_watchdog_spin_box->value ();
  tunetimer_= ui_->tune_timer_spin_box->value ();
  countryName_ = ui_->countryName_check_box->isChecked ();
  countryPrefix_ = ui_->countryPrefix_check_box->isChecked ();
  countryNameTranslated_ = ui_->countryNameTranslated_check_box->isChecked ();
  showDistance_ = ui_->showDistance_check_box->isChecked ();   // CE3TSK 2026-10-20
  countUnconfirmed_ = ui_->count_unconfirmed_check_box->isChecked ();   // CE3TSK 2026-11-21 (TODO.md 3.-280)
  highlightConfirmed_ = ui_->highlight_confirmed_check_box->isChecked ();   // CE3TSK 2026-11-22 (D12)
  showAzimuth_ = ui_->showAzimuth_check_box->isChecked ();
  /* CE3TSK: the box shows unticked while it is greyed, as its neighbours do - but its value is the one last
     clicked, so switching the DXCC names off (and on again) neither loses it nor brings back an older one */
  usStates_ = usStatesPending_;
  callNotif_ = ui_->callNotif_check_box->isChecked ();
  gridNotif_ = ui_->gridNotif_check_box->isChecked ();
  otherMessagesMarker_ = ui_->otherMessagesMarker_check_box->isChecked ();
  RR73Marker_ = ui_->RR73_marker_check_box->isChecked ();
  redMarker_ = ui_->redMarker_check_box->isChecked ();
  blueMarker_ = ui_->blueMarker_check_box->isChecked ();
  hidehintMarker_ = ui_->hideHint_check_box->isChecked ();
  txtColor_ = ui_->txtColor_check_box->isChecked ();
  workedColor_ = ui_->workedColor_check_box->isChecked ();
  workedStriked_ = ui_->workedStriked_check_box->isChecked ();
  workedUnderlined_ = ui_->workedUnderlined_check_box->isChecked ();
  workedDontShow_ = ui_->workedDontShow_check_box->isChecked ();
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9)
    {
      this->*t.self.live = (ui_.data ()->*t.self.box)->isChecked ();
      for (auto const * o : {&t.band, &t.band_mode})
        if (!t.keeps_children || this->*t.self.live) this->*o->live = (ui_.data ()->*o->box)->isChecked ();
      /* CE3TSK 2026-11-04: a tier the chosen contest turns off shows its beep unticked (cascade), and the grid beep is not parked:
         read from the box it would be gone when the contest is left. The member keeps it; with its tier off nothing reads it. */
      if (t.beep.parked || !contest_rules_of (next_specialOp_).running || Forced::Off != forced (t, t.self, next_specialOp_))
        this->*t.beep.live = (ui_.data ()->*t.beep.box)->isChecked ();
    }

  newPotential_ = ui_->newPotential_check_box->isChecked ();
  hideAfrica_= ui_->Africa_check_box->isChecked ();
  hideAntarctica_= ui_->Antarctica_check_box->isChecked ();
  hideAsia_= ui_->Asia_check_box->isChecked ();
  hideEurope_= ui_->Europe_check_box->isChecked ();
  hideOceania_= ui_->Oceania_check_box->isChecked ();
  hideNAmerica_= ui_->NAmerica_check_box->isChecked ();
  hideSAmerica_= ui_->SAmerica_check_box->isChecked ();
  clear_DX_ = ui_->clear_DX_check_box->isChecked ();
  clear_DX_exit_ = ui_->clear_DX_exit_check_box->isChecked ();

  miles_ = ui_->miles_check_box->isChecked ();
  scroll_ = ui_->scroll_check_box->isChecked ();
  TX_messages_ = ui_->TX_messages_check_box->isChecked ();
  hide_TX_messages_ = ui_->hide_TX_messages_check_box->isChecked ();
  data_mode_ = static_cast<DataMode> (ui_->TX_mode_button_group->checkedId ());
  save_directory_.setPath (ui_->save_path_display_label->text ());
  decode_at_52s_ = ui_->decode_at_52s_check_box->isChecked ();
  beepOnMyCall_ = ui_->beep_on_my_call_check_box->isChecked();

  /* CE3TSK: commit the special operating activity and the settings it owns. Placed after
     every harvest above - clear_DX_ and the tier beeps included - so nothing it forces is
     overwritten by a later read of a widget. Entering a contest parks the operator's own
     values, leaving one hands them back, and specialOpSaved_ stops a second entry capturing
     the forced values and making the restore a no-op. next_specialOp_ is maintained by the
     radio slots and reset by initialize_models(), the same staging the rest of this dialog
     uses. */
  SpecialOperatingActivity const chosen = next_specialOp_;
  if (chosen != SpecialOperatingActivity::NONE) {
    if (!specialOpSaved_) {
      savedSpecialOp_ = prev_special_op;
      specialOpSaved_ = true;
    }
    for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9): what the contest needs - tiers[] says why
      for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
        if (Forced::Free != o->contest) this->*o->live = Forced::On == forced (t, *o, chosen);
    autolog_ = true;
    clear_DX_ = true;
    distance_in_comments_ = true;
    prompt_to_log_ = false;       // mutually exclusive with autolog
    log_as_RTTY_ = false;         // the log must record the mode actually used
    report_in_comments_ = false;  // the exchange is a grid, the dB report is noise
    usesched_ = false;
    /* the counters: read above from the boxes, which the lock has forced (apply_special_op_lock) */
  } else if (was_special_op && specialOpSaved_) {
    /* CE3TSK 2026-10-04 (review): leaving the contest in this dialog. Selecting "None" handed the operator's own values
       back into the boxes (on_rbSpecialOpNone_toggled) and everything above read the boxes - so a box changed after
       the hand-back counts, where this branch used to overwrite all of them with the parked set. Only what a box
       cannot show comes from the operator's own set: the children of a tier that is off - greyed, unticked - keep the
       values that set holds, the parked ones or what was clicked while leaving (leaving_contest). */
    auto const keep = [] (bool parent, bool& child, bool parked) {if (!parent) child = parked;};
    for (auto const& t : tiers)
      for (auto const * o : {&t.band, &t.band_mode, &t.beep})
        if (o->parked) keep (this->*t.self.live, this->*o->live, dlgEntrySpecialOp_.*o->parked);
    specialOpSaved_ = false;
  }
  specialOp_ = chosen;
  next_specialOp_ = chosen;
  /* CE3TSK 2026-11-04 (TODO.md 3.-233): the radio slots keep the chosen set on the tab, so the members took that one above */
  next_color_sets_[int (next_colors_shown_)] = staged_colors ();
  color_sets_ = next_color_sets_;
  beepOnFirstMsg_ = ui_->beep_on_firstMsg_check_box->isChecked();
  frequency_calibration_intercept_ = ui_->calibration_intercept_spin_box->value ();
  frequency_calibration_slope_ppm_ = ui_->calibration_slope_ppm_spin_box->value ();
  pwrBandTxMemory_ = ui_->checkBoxPwrBandTxMemory->isChecked ();
  pwrBandTuneMemory_ = ui_->checkBoxPwrBandTuneMemory->isChecked ();  

  auto new_server = ui_->udp_server_line_edit->text ();
  if (new_server != udp_server_name_)
    {
      udp_server_name_ = new_server;
      Q_EMIT self_->udp_server_changed (new_server);
    }

  auto new_port = ui_->udp_server_port_spin_box->value ();
  if (new_port != udp_server_port_)
    {
      udp_server_port_ = new_port;
      Q_EMIT self_->udp_server_port_changed (new_port);
    }

  auto new_tcpserver = ui_->tcp_server_line_edit->text ();
  if (new_tcpserver != tcp_server_name_)
    {
      tcp_server_name_ = new_tcpserver;
      Q_EMIT self_->tcp_server_changed (new_tcpserver);
    }

  auto new_tcpport = ui_->tcp_server_port_spin_box->value ();
  if (new_tcpport != tcp_server_port_)
    {
      tcp_server_port_ = new_tcpport;
      Q_EMIT self_->tcp_server_port_changed (new_tcpport);
    }

  accept_udp_requests_ = ui_->accept_udp_requests_check_box->isChecked ();
  enable_tcp_connection_ = ui_->TCP_checkBox->isChecked ();
  write_decoded_ = ui_->write_decoded_check_box->isChecked ();
  write_decoded_debug_ = ui_->write_decoded_debug_check_box->isChecked ();
  for (auto const& o : phantom_options) this->*o.member = (ui_.data ()->*o.box)->isChecked ();   /* CE3TSK 2026-10-04: one table */
  udpWindowToFront_ = ui_->udpWindowToFront->isChecked ();
  udpWindowRestore_ = ui_->udpWindowRestore->isChecked ();
  enable_udp1_adif_sending_ = ui_->udp1_adif_enable_check_box->isChecked ();
  udp2_server_name_ = ui_->udp2_server_line_edit->text ();
  udp2_server_port_ = ui_->udp2_server_port_spin_box->value ();
  enable_udp2_broadcast_ = ui_->udp2_enable_check_box->isChecked ();

  if (macros_.stringList () != next_macros_.stringList ())
    {
      macros_.setStringList (next_macros_.stringList ());
    }

  region_ = IARURegions::value (ui_->region_combo_box->currentText ());

  if (!identical_rows (frequencies_.frequency_list (), next_frequencies_.frequency_list ()))   // CE3TSK: the default mark counts too
    {
      frequencies_.frequency_list (next_frequencies_.frequency_list ());
      frequencies_.sort (FrequencyList_v2::frequency_column);
    }

  /* CE3TSK: the contest list commits the same way */
  next_contest_lists_[int (next_contest_shown_)] = next_contest_frequencies_.frequency_list ();   // CE3TSK 2026-11-04: one list per contest
  contest_lists_ = next_contest_lists_;
  {
    auto const live = contest_lists_.value (int (listed_contest (specialOp_)));
    if (!identical_rows (contest_frequencies_.frequency_list (), live))
      {
        contest_frequencies_.frequency_list (live);
        contest_frequencies_.sort (FrequencyList_v2::frequency_column);
      }
  }

  if (stations_.station_list () != next_stations_.station_list ())
    {
      stations_.station_list(next_stations_.station_list ());
      stations_.sort (StationList::band_column);
    }
 
  write_settings ();		// make visible to all
}

void Configuration::impl::reject ()
{
  on_RR73_marker_check_box_clicked(RR73Marker_);
  initialize_models ();		// reverts to settings as at exec ()
  /* CE3TSK 2026-11-22 (TODO.md 3.-280): the button may have fetched with a token, call or key left unsaved - the saved
     ones' at once (the looks ask only when a file is not theirs, and not for a download still running: its end asks) */
  QTimer::singleShot (0, this, [this] {clublog_check_due (); qrz_check_due (); clublog_users_check_due (); lotwqsl_check_due ();});   // (3.-283 stage 4) the users file; (3.-299) and LoTW

  // check if the Transceiver instance changed, in which case we need
  // to re open any prior Transceiver type
  if (rig_changed_)
    {
      if (have_rig_)
        {
          // we have to do this since the rig has been opened since we
          // were exec'ed even though it might fail
          open_rig ();
        }
      else
        {
//          printf("%s(%0.1f) Configuration impl_reject close rig\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
          close_rig ();
        }
    }

  QDialog::reject ();
}

void Configuration::impl::message_box_critical (QString const& reason, QString const& detail)
{
/*  QPushButton::tr("OK");
  QPushButton::tr("Save");
  QPushButton::tr("Save All");
  QPushButton::tr("Open");
  QPushButton::tr("&Yes");
  QPushButton::tr("Yes to &All");
  QPushButton::tr("&No");
  QPushButton::tr("N&o to All");
  QPushButton::tr("Abort");
  QPushButton::tr("Retry");
  QPushButton::tr("Ignore");
  QPushButton::tr("Close");
  QPushButton::tr("Cancel");
  QPushButton::tr("Discard");
  QPushButton::tr("Help");
  QPushButton::tr("Apply");
  QPushButton::tr("Reset");
  QPushButton::tr("Restore Defaults");*/

  JTDXMessageBox mb;
  mb.setText (reason);
  if (!detail.isEmpty ())
    {
      mb.setDetailedText (detail);
    }
  mb.setStandardButtons (JTDXMessageBox::Ok);
  mb.setDefaultButton (JTDXMessageBox::Ok);
  mb.setIcon (JTDXMessageBox::Critical);
  mb.translate_buttons();
  mb.exec ();
}

// CE3TSK 2026-11-24 (TODO.md 3.-285): the box free with the user and the password - the QTH nickname optional, as at eQSL
void Configuration::impl::on_eqsluser_edit_textEdited(const QString &user)
{
  ui_->eqsl_check_box->setEnabled (!user.isEmpty () && !ui_->eqslpasswd_edit->text ().isEmpty ());
  ui_->eqsl_check_box->setChecked (!user.isEmpty () && !ui_->eqslpasswd_edit->text ().isEmpty () && send_to_eqsl_);
}

void Configuration::impl::on_eqslpasswd_edit_textEdited(const QString &passwd)
{
  ui_->eqsl_check_box->setEnabled (!ui_->eqsluser_edit->text ().isEmpty () && !passwd.isEmpty ());
  ui_->eqsl_check_box->setChecked (!ui_->eqsluser_edit->text ().isEmpty () && !passwd.isEmpty () && send_to_eqsl_);
}

void Configuration::impl::on_eqslnick_edit_textEdited(const QString &nick)
{
  Q_UNUSED (nick)   // (3.-285) the nickname, typed or cleared, frees or greys nothing
}

void Configuration::impl::on_font_push_button_clicked ()
{
  next_font_ = QFontDialog::getFont (0, next_font_, this);
}

// CE3TSK: data file updates
void Configuration::impl::on_cty_download_push_button_clicked (bool)
{
  start_data_file_download (cty_download_, cty_url, cty_file_name, &CountryDat::ctyVersion,
                            tr ("The downloaded file is not a cty.dat file."));
}

void Configuration::impl::on_lotw_download_push_button_clicked (bool)
{
  start_data_file_download (lotw_download_, lotw_url, lotw_file_name, &CountryDat::lotwVersion,
                            tr ("The downloaded file is not a LoTW user activity file."));
}

void Configuration::impl::on_license_download_push_button_clicked (bool)   // CE3TSK 2026-10-03
{
  start_data_file_download (license_download_, license_url, license_file_name, &LicenseStates::version,
                            tr ("The downloaded file is not a list of US license states."));
}

/* CE3TSK 2026-12-29 (TODO.md 3.-445): the Digital Modes Club's member list, for the DMC WW FT8 contest's 50 points. The logs are read again
   behind it (data_files_updated ()), and the score with them */
void Configuration::impl::on_dmc_download_push_button_clicked (bool)
{
  start_data_file_download (dmc_download_, dmc_url, dmc_file_name, &DmcMembers::version,
                            tr ("The downloaded file is not the DMC member list."));
  start_data_file_download (dmc_stations_download_, dmc_stations_url, dmc_stations_file_name, &DmcMembers::stationsVersion,   // (3.-446)
                            tr ("The downloaded file is not the DMC station list."));
}

/* CE3TSK 2026-10-23 (TODO.md 3.-199, call3file.h): CALL3.TXT from where WSJT-X and WS take theirs. The copy in use is
   kept beside it first, as CALL3_backup.TXT: calls added with Add are in it, and the download replaces the whole file
   (only a good one: a refused or failed download leaves the copy in use as it was) */
void Configuration::impl::on_call3_download_push_button_clicked (bool)
{
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QFile::remove (data_dir.absoluteFilePath (call3_file::backup_name));
  QFile::copy (data_dir.absoluteFilePath (call3_file::file_name), data_dir.absoluteFilePath (call3_file::backup_name));
  QByteArray const source {call3_file::source_url ()};   // (3.-201) url, or JTDX_CALL3_URL's for a test
  start_data_file_download (call3_download_, source.constData (), call3_file::file_name, &call3_file::checked_version,
                            tr ("The downloaded file is not a CALL3.TXT call list."));
}

/* CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md stage 2): eQSL's member list - each member's grid and last upload,
   for a QSO that gave no grid (gridfill.h, eqslmembers.h). Only a file that is the list replaces the copy in use. */
void Configuration::impl::on_eqsl_download_push_button_clicked (bool)
{
  start_eqsl_members_download (false);
}

void Configuration::impl::start_eqsl_members_download (bool automatic)
{
  if (eqsl_download_.running ()) return;
  eqsl_members_automatic_ = automatic;   // first: a failure may come before start returns (no SSL)
  QByteArray const source {eqsl_members::source_url ()};   // eQSL's, or JTDX_EQSL_MEMBERS_URL's for a test
  start_data_file_download (eqsl_download_, source.constData (), eqsl_members::file_name, &eqsl_members::version,
                            tr ("The downloaded file is not eQSL's member list."));
}

/* CE3TSK 2026-11-24 (TODO.md 3.-286, the operator: "Let's bundle the eQSL memebers file with the application"; eQSL's
   copyright page: "All rights reserved. No part of this web site or database may be reproduced, duplicated, printed,
   copied, or downloaded without permission" - none is given for bundling - so "Download it automatically"): while "Fill a
   missing grid before logging" is ticked, eQSL's list is fetched as its Programming page offers it to loggers - when the
   log directory has none, then once a week (eQSL makes it 4 times a day; a grid is taken only from a member who uploaded
   within 12 months, so a week changes little) - never while a download runs, never before a failure's wait is over. The
   button in Settings > General > Data files stays; its failure is still a message box, the program's own never. */
void Configuration::impl::eqsl_members_check_due ()
{
  if (!fill_missing_grid_ || eqsl_download_.running ()) return;
  auto const now = QDateTime::currentDateTimeUtc ();
  QFileInfo const copy {QDir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)}.absoluteFilePath (eqsl_members::file_name)};
  if (copy.exists ())
    {
      auto const at = copy.lastModified ().toUTC ();
      if (at <= now && at.secsTo (now) < 7 * 86400) return;   // weekly
    }
  {
    SettingsGroup g {settings_, "Configuration"};
    auto const next = settings_->value (contest_profile::own_key ("EqslMembersNextTry")).toDateTime ();
    if (next.isValid () && now < next) return;   // a failure's wait
  }
  start_eqsl_members_download (true);
}

void Configuration::impl::start_data_file_download (FileDownload& download, char const * url, char const * file_name,
                                                    QDate (* version_of) (QByteArray const&), QString const& not_that_file)
{
  // the directory LogBook::init reads its copies from
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  download.configure (network_manager_, url, data_dir.absoluteFilePath (file_name),
                      "JTDX_contest/" + QCoreApplication::applicationVersion (),
                      [version_of, not_that_file] (QByteArray const& content) {
                        return version_of (content).isValid () ? QString {} : not_that_file;
                      });
  download.start_download ();
  update_data_file_labels ();
}

QString Configuration::impl::data_file_failure (FileDownload::Failure failure, QString const& detail) const
{
  QString reason;
  switch (failure)
    {
    case FileDownload::Failure::NoSsl: reason = tr ("SSL/TLS support is not installed, so %1 cannot be fetched.").arg (detail); break;
    case FileDownload::Failure::HttpStatus: reason = tr ("The server answered with HTTP status %1.").arg (detail); break;
    case FileDownload::Failure::TooLarge: reason = tr ("The download was stopped at %1 MB.").arg (detail); break;
    case FileDownload::Failure::Rejected: reason = detail; break;
    case FileDownload::Failure::Write: reason = tr ("The file could not be saved: %1").arg (detail); break;
    case FileDownload::Failure::Network: reason = tr ("Network error: %1").arg (detail); break;
    }
  return reason;
}

void Configuration::impl::data_file_download_failed (char const * file_name, FileDownload::Failure failure, QString const& detail)
{
  JTDXMessageBox::warning_message (this, tr ("Download of %1 failed").arg (file_name), data_file_failure (failure, detail),
                                   tr ("The copy in use has not been changed."));
}

/* CE3TSK 2026-11-21 (TODO.md 3.-280): Club Log's confirmed QSOs (clublog.h). The button downloads with the token in
   the box, saved or not yet; the automatic downloads with the saved one. */
void Configuration::impl::on_clublog_download_push_button_clicked (bool)
{
  auto const token = ui_->clublog_token_edit->text ().trimmed ();
  if (!club_log::plausible_token (token))
    {
      JTDXMessageBox::warning_message (this, tr ("This is not a Club Log token"),
                                       tr ("A Club Log API token begins with cl_. Make one in Club Log under Settings > API, copy it with the button beside it and paste it here."));
      return;
    }
  {
    SettingsGroup g {settings_, "Configuration"};
    if (clublog_refused (token))   // (review) never asked again with a token Club Log refused
      {
        JTDXMessageBox::warning_message (this, tr ("Download from Club Log failed"),
                                         tr ("Club Log refused the token. Make a new one in Club Log under Settings > API and paste it here."));
        return;
      }
    /* (2026-11-22) a call Club Log refused with this token (403, 422) is asked again here, once a press: the user may have
       added it to the account - a revoked token cannot come back, a call can. The automatic looks never ask it again, and
       a good download clears the refusal */
  }
  // (review) the call in the General tab's box, saved or not yet - as the token is taken from its box
  start_clublog_download (token, ui_->callsign_line_edit->text (), true);
}

/* CE3TSK 2026-11-21 (review): OK takes a Club Log token as Club Log makes them, or none. Only a token changed in the
   box is judged: the one already saved came through here or read_token (), and Test CAT and Test PTT call validate (),
   which must not ask about it */
bool Configuration::impl::clublog_token_acceptable ()
{
  auto const token = ui_->clublog_token_edit->text ().trimmed ();
  if (token.isEmpty () || token == clublog_token_ || club_log::plausible_token (token)) return true;
  JTDXMessageBox::warning_message (this, tr ("This is not a Club Log token"),
                                   tr ("A Club Log API token begins with cl_. Make one in Club Log under Settings > API, copy it with the button beside it and paste it here."));
  return false;
}

namespace
{
  /* the refused tokens' ids as the settings hold them; "true": 3137fe36 to 89829892 kept a plain flag, meaning the token
     saved then - a bool when set in this run, the text "true" when read from the file */
  QStringList clublog_refused_ids (QVariant const& v)
  {
    if (QVariant::Bool == v.type ()) return v.toBool () ? QStringList {"true"} : QStringList {};
    return v.toStringList ();
  }
}

bool Configuration::impl::clublog_refused (QString const& token) const
{
  if (token.isEmpty ()) return false;
  auto const ids = clublog_refused_ids (settings_->value (contest_profile::own_key ("ClubLogRefused")));
  return ids.contains (club_log::token_id (token)) || (ids.contains ("true") && token == clublog_token_);
}

bool Configuration::impl::clublog_call_refused (QString const& token, QString const& call) const
{
  if (token.isEmpty ()) return false;
  return clublog_refused_ids (settings_->value (contest_profile::own_key ("ClubLogRefused"))).contains (club_log::token_id (clublog_key (token, call)));
}

void Configuration::impl::clublog_set_call_refused (QString const& token, QString const& call, bool refused)
{
  if (token.isEmpty ()) return;
  auto ids = clublog_refused_ids (settings_->value (contest_profile::own_key ("ClubLogRefused")));
  auto const id = club_log::token_id (clublog_key (token, call));
  ids.removeAll (id);
  if (refused) ids << id;
  while (ids.size () > 8) ids.removeFirst ();
  if (ids.isEmpty ()) settings_->remove (contest_profile::own_key ("ClubLogRefused"));
  else settings_->setValue (contest_profile::own_key ("ClubLogRefused"), ids);
}

void Configuration::impl::clublog_set_refused (QString const& token, bool refused)
{
  auto ids = clublog_refused_ids (settings_->value (contest_profile::own_key ("ClubLogRefused")));
  ids.removeAll ("false");
  if (ids.removeAll ("true") && !clublog_token_.isEmpty ()) ids << club_log::token_id (clublog_token_);
  if (!token.isEmpty ())
    {
      auto const id = club_log::token_id (token);
      ids.removeAll (id);
      if (refused) ids << id;
    }
  while (ids.size () > 8) ids.removeFirst ();   // the last eight are plenty
  if (ids.isEmpty ()) settings_->remove (contest_profile::own_key ("ClubLogRefused"));
  else settings_->setValue (contest_profile::own_key ("ClubLogRefused"), ids);
}

void Configuration::impl::clublog_check_due ()
{
  if (clublog_download_.running () || clublog_token_.isEmpty () || !network_manager_) return;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (clublog_next_try_.isValid () && now < clublog_next_try_) return;
  QDateTime last;
  {
    SettingsGroup g {settings_, "Configuration"};
    if (clublog_refused (clublog_token_)) return;   // the user must act
    if (clublog_call_refused (clublog_token_, my_callsign_)) return;   // (2026-11-22) so for a call Club Log refused with it
    auto const retry = settings_->value (contest_profile::own_key ("ClubLogRetryAfter")).toDateTime ();
    if (retry.isValid () && now < retry) return;
    last = settings_->value (contest_profile::own_key ("ClubLogDownloaded")).toDateTime ();
  }
  // (2026-11-22) a file not the saved token's and call's: theirs at once - but not while Settings are open, where the button
  // may just have fetched it; OK and Cancel look again
  if (!clublog_current () && isVisible ()) return;
  if (clublog_current () && !club_log::due (last, now)) return;
  start_clublog_download (clublog_token_, my_callsign_, false);
}

void Configuration::impl::start_clublog_download (QString const& token, QString const& call, bool manual)
{
  if (clublog_download_.running () || !network_manager_ || !club_log::plausible_token (token)) return;
  auto const url = club_log::export_url (club_log::api_base (), call);
  if (url.isEmpty ())
    {
      clublog_error_ = club_log::api_base ().isEmpty () ? tr ("Club Log downloads are switched off (JTDX_CLUBLOG_API).")
                                                         : tr ("My Call on the General tab is not a call Club Log can have a log of.");
      update_clublog_label ();
      if (manual) JTDXMessageBox::warning_message (this, tr ("Download from Club Log failed"), clublog_error_);
      return;
    }
  clublog_manual_ = manual;
  clublog_download_token_ = token;
  clublog_download_call_ = call;
  clublog_error_.clear ();
  FileDownload::Request request;
  request.method = "POST";
  request.headers = {{"Authorization", "Bearer " + token.toLatin1 ()}, {"Content-Type", "application/json"}};
  request.body = "{}";   // the whole log
  request.max_body_size = club_log::max_export_size;
  request.timeout_ms = club_log::timeout_ms;
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  clublog_download_.configure (network_manager_, url, data_dir.absoluteFilePath (club_log::file_name),
                               "JTDX_contest/" + QCoreApplication::applicationVersion () + " (https://github.com/ce3tsk/jtdx_contest)",
                               [this] (QByteArray const& body) {
                                 clublog_export_ = club_log::read_export (body, QDateTime::currentDateTimeUtc ());
                                 return clublog_export_.error.isEmpty () ? QString {} : tr ("The answer was not a Club Log ADIF export.");
                               },
                               request,
                               [this] (QByteArray const&) {return clublog_export_.confirmed;});
  clublog_download_.start_download ();
  update_clublog_label ();
}

void Configuration::impl::clublog_finished (bool ok, FileDownload::Failure failure, QString const& detail)
{
  auto const manual = clublog_manual_;
  clublog_manual_ = false;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (ok)
    {
      {
        SettingsGroup g {settings_, "Configuration"};
        settings_->setValue (contest_profile::own_key ("ClubLogDownloaded"), now);
        clublog_file_id_ = club_log::token_id (clublog_key (clublog_download_token_, clublog_download_call_));   // never the token
        settings_->setValue (contest_profile::own_key ("ClubLogKeyId"), clublog_file_id_);
        settings_->setValue (contest_profile::own_key ("ClubLogQsos"), clublog_export_.qsos);
        settings_->setValue (contest_profile::own_key ("ClubLogConfirmed"), clublog_export_.confirmed_qsos);
        settings_->setValue (contest_profile::own_key ("ClubLogEntities"), clublog_export_.entities);
        clublog_set_refused (clublog_download_token_, false);
        clublog_set_call_refused (clublog_download_token_, clublog_download_call_, false);
        settings_->remove (contest_profile::own_key ("ClubLogRetryAfter"));
      }
      clublog_export_ = club_log::Export {};
      clublog_next_try_ = QDateTime {};
      clublog_error_.clear ();
      update_clublog_label ();
      Q_EMIT self_->confirmations_updated ();
      /* (2026-11-23, TODO.md 3.-282) what waits for Club Log goes now: the refused calls read anew - a call's refusal
         lifted (My Call's: the download's own) lets its QSOs go - and the token proven good lifts the uploads' stop for
         its refusal (a 401 to an upload while this download was under way; the record lifted above). (review) A refusal
         of the request itself is not lifted here - no resume (): it holds until OK or the next start, as its line says,
         and Club Log asks for a 409 not to be sent again as it was */
      clublog_upload_.token_good ();
      configure_uploads ();
      clublog_upload_.send_now ();
      // (2026-11-22) the button's, with a token or call not saved, ending after Cancel: the saved ones' now
      if (!isVisible ()) QTimer::singleShot (0, this, [this] {clublog_check_due ();});
      return;
    }
  clublog_export_ = club_log::Export {};
  int const status {FileDownload::Failure::HttpStatus == failure ? detail.toInt () : 0};
  auto const after = club_log::after_status (status);
  auto const retry_after = clublog_download_.retry_after ();
  // (review) a refusal is the token's that asked: one the button tried from the box leaves the saved token's schedule;
  // (2026-11-22) a call's refusal the saved call's only when that call asked
  bool const callAsked {clublog_key (clublog_download_token_, clublog_download_call_) == clublog_key (clublog_token_, my_callsign_)};
  if ((club_log::After::TokenRefused != after && club_log::After::CallRefused != after)
      || (club_log::After::TokenRefused == after && clublog_download_token_ == clublog_token_) || (club_log::After::CallRefused == after && callAsked))
    clublog_next_try_ = club_log::next_try (after, retry_after, now);
  {
    SettingsGroup g {settings_, "Configuration"};
    if (club_log::After::TokenRefused == after) clublog_set_refused (clublog_download_token_, true);
    if (club_log::After::CallRefused == after) clublog_set_call_refused (clublog_download_token_, clublog_download_call_, true);
    if (club_log::After::WaitRetryAfter == after && retry_after.isValid ())   // as next_try () bounded it
      settings_->setValue (contest_profile::own_key ("ClubLogRetryAfter"), clublog_next_try_);
  }
  switch (failure)
    {
    case FileDownload::Failure::HttpStatus:
      if (club_log::After::TokenRefused == after)
        clublog_error_ = tr ("Club Log refused the token (HTTP status %1). Make a new one in Club Log under Settings > API and paste it here.").arg (status);
      else if (club_log::After::CallRefused == after)   // (2026-11-22) 403, 422: that call with that token
        clublog_error_ = tr ("Club Log refused %1 with this token (HTTP status %2): the call is not on the token's Club Log account, or Club Log asks to correct the request. Add the call to your Club Log account and press the download button, or correct My Call on the General tab.")
                         .arg (clublog_download_call_.trimmed ().toUpper ()).arg (status);
      else if (club_log::After::WaitRetryAfter == after)
        clublog_error_ = retry_after.isValid ()   // (review) "asks" only when Club Log named a time
          ? tr ("Club Log asks to wait until %1 UTC.").arg (clublog_next_try_.toUTC ().toString ("yyyy-MM-dd hh:mm"))
          : tr ("Club Log is busy; the next try is at %1 UTC.").arg (clublog_next_try_.toUTC ().toString ("yyyy-MM-dd hh:mm"));
      else
        clublog_error_ = tr ("The server answered with HTTP status %1.").arg (detail);
      break;
    case FileDownload::Failure::NoSsl: clublog_error_ = tr ("SSL/TLS support is not installed, so %1 cannot be fetched.").arg (detail); break;
    case FileDownload::Failure::TooLarge: clublog_error_ = tr ("The download was stopped at %1 MB.").arg (detail); break;
    case FileDownload::Failure::Rejected: clublog_error_ = detail; break;
    case FileDownload::Failure::Write: clublog_error_ = tr ("The file could not be saved: %1").arg (detail); break;
    case FileDownload::Failure::Network: clublog_error_ = tr ("Network error: %1").arg (detail); break;
    }
  update_clublog_label ();
  configure_uploads ();   // (2026-11-23, TODO.md 3.-282) the token or call refused for the downloads is for the uploads too
  if (manual)
    JTDXMessageBox::warning_message (this, tr ("Download from Club Log failed"), clublog_error_,
                                     tr ("The copy in use has not been changed."));
}

void Configuration::impl::update_clublog_label ()
{
  auto const running = clublog_download_.running ();
  // (3.-300) greyed without a token in the box, as LoTW's without a login
  ui_->clublog_download_push_button->setEnabled (!running && !ui_->clublog_token_edit->text ().trimmed ().isEmpty ());
  if (running)
    {
      ui_->clublog_status_label->setText (tr ("downloading..."));
      return;
    }
  QDateTime last;
  int qsos {0}, confirmed {0}, entities {0};
  bool refused {false}, callRefused {false};
  {
    SettingsGroup g {settings_, "Configuration"};
    last = settings_->value (contest_profile::own_key ("ClubLogDownloaded")).toDateTime ();
    qsos = settings_->value (contest_profile::own_key ("ClubLogQsos"), 0).toInt ();
    confirmed = settings_->value (contest_profile::own_key ("ClubLogConfirmed"), 0).toInt ();
    entities = settings_->value (contest_profile::own_key ("ClubLogEntities"), 0).toInt ();
    refused = clublog_refused (clublog_token_);
    callRefused = clublog_call_refused (clublog_token_, my_callsign_);
  }
  QString text;
  if (clublog_token_.isEmpty () && ui_->clublog_token_edit->text ().trimmed ().isEmpty ())
    text = tr ("No token: nothing is downloaded from Club Log.");
  else if (last.isValid ())
    text = tr ("%1 of %2 QSOs confirmed by LoTW, %3 DXCC entities; downloaded %4 UTC")
      .arg (QLocale {}.toString (confirmed)).arg (QLocale {}.toString (qsos)).arg (entities)
      .arg (last.toUTC ().toString ("yyyy-MM-dd hh:mm"));
  else
    text = tr ("Not downloaded yet.");
  if (!clublog_error_.isEmpty ()) text += '\n' + clublog_error_;
  else if (refused) text += '\n' + tr ("Club Log refused the token. Make a new one in Club Log under Settings > API and paste it here.");
  else if (callRefused)
    text += '\n' + tr ("Club Log refused %1 with this token: the call is not on the token's Club Log account, or Club Log asks to correct the request. Add the call to your Club Log account and press the download button, or correct My Call on the General tab.")
                   .arg (my_callsign_.trimmed ().toUpper ());
  ui_->clublog_status_label->setText (text);
  // (3.-300) its lamp: green the last download worked, red it failed or a refusal holds, grey nothing yet or no token
  auto const state = !clublog_error_.isEmpty () || refused || callRefused ? status_lamp::Bad
                     : last.isValid () && !clublog_token_.isEmpty () ? status_lamp::Good : status_lamp::Idle;
  auto const why = wrap_tooltip (download_tip ("Club Log") + "\n\n" + text);
  ui_->clublog_status_label->setToolTip (why);
  status_lamp::show (ui_->clublog_download_lamp, state, why);
}

/* CE3TSK 2026-11-23 (TODO.md 3.-282, QSO_UPLOAD_PLAN.md): the logged QSOs to Club Log and QRZ.com (qsoupload.h). */
void Configuration::qrz_grid_lookup (QString const& call)
{
  m_->qrz_xml_.ask (call);   // nothing without a login, a subscription, or for a call asked already (qrzxml.h)
}

void Configuration::upload_qso (QByteArray const& adif_record)
{
  m_->clublog_upload_.add (adif_record);   // each only while its box is ticked (Uploader::add)
  m_->qrz_upload_.add (adif_record);
  m_->lotw_upload_.add (adif_record);   // CE3TSK 2026-11-25 (TODO.md 3.-303): and to LoTW, signed by TQSL
  m_->update_upload_labels ();
  m_->update_lotw_upload_label ();
}

void Configuration::eqsl_answered (QString const& call, eqsl::Answer const& answer, int waiting, QDateTime const& next)
{
  m_->eqsl_answered (call, answer, waiting, next);
}

void Configuration::eqsl_kept (bool refused, QString const& call, int waiting)
{
  m_->eqsl_kept (refused, call, waiting);
}

void Configuration::eqsl_waiting (int waiting, bool unsaved)
{
  m_->eqsl_waiting (waiting, unsaved);
}

void Configuration::impl::configure_uploads ()
{
  clublog_upload_.set_own_call (my_callsign_);   // first: a record without STATION_CALLSIGN is My Call's (station_calls ())
  qrz_upload_.set_own_call (my_callsign_);
  bool clublog_blocked {false}, qrz_blocked {false};
  QStringList clublog_refused_calls;
  QDateTime clublog_wait, qrz_wait;
  {
    SettingsGroup g {settings_, "Configuration"};
    // (review 2) the token's refusal holds every QSO; a call's - My Call's or another's - that call's QSOs alone
    clublog_blocked = clublog_refused (clublog_token_);
    for (auto const& call : clublog_upload_.station_calls ())
      if (clublog_call_refused (clublog_token_, call)) clublog_refused_calls << call;
    qrz_blocked = qrz_upload_refused (qrz_key_);
    clublog_wait = settings_->value (contest_profile::own_key ("ClubLogUploadRetryAfter")).toDateTime ();
    qrz_wait = settings_->value (contest_profile::own_key ("QrzUploadRetryAfter")).toDateTime ();
  }
  clublog_upload_.set_credential (clublog_token_);
  clublog_upload_.set_enabled (clublog_upload_on_);
  clublog_upload_.set_blocked (clublog_blocked);
  clublog_upload_.set_refused_calls (clublog_refused_calls);
  clublog_upload_.set_not_before (clublog_wait);
  qrz_upload_.set_credential (qrz_key_);
  qrz_upload_.set_enabled (qrz_upload_on_);
  qrz_upload_.set_blocked (qrz_blocked);
  qrz_upload_.set_not_before (qrz_wait);
  /* (review) a refusal on record lifted (another token or key, a good download, the box ticked anew): its words go with it.
     A call's refusal has no words of its own here: the line names it from the record while that call's QSOs wait */
  if (!clublog_blocked && UploadText::Recorded == clublog_upload_kind_) {clublog_upload_text_.clear (); clublog_upload_kind_ = UploadText::Event;}
  if (!qrz_blocked && UploadText::Recorded == qrz_upload_kind_) {qrz_upload_text_.clear (); qrz_upload_kind_ = UploadText::Event;}
  update_upload_labels ();
}

bool Configuration::impl::qrz_upload_refused (QString const& key) const
{
  if (key.isEmpty ()) return false;
  return settings_->value (contest_profile::own_key ("QrzUploadRefused")).toStringList ().contains (club_log::token_id (key));
}

void Configuration::impl::qrz_set_upload_refused (QString const& key, bool refused)
{
  if (key.isEmpty ()) return;
  auto ids = settings_->value (contest_profile::own_key ("QrzUploadRefused")).toStringList ();
  auto const id = club_log::token_id (key);   // the key's SHA-256, never the key
  ids.removeAll (id);
  if (refused) ids << id;
  while (ids.size () > 8) ids.removeFirst ();
  if (ids.isEmpty ()) settings_->remove (contest_profile::own_key ("QrzUploadRefused"));
  else settings_->setValue (contest_profile::own_key ("QrzUploadRefused"), ids);
  if (!refused) settings_->remove (contest_profile::own_key ("QrzUploadRefusedWhy"));
}

namespace
{
  QString utc_time (QDateTime const& t, QDateTime const& now)
  {
    return t.toUTC ().toString (t.toUTC ().date () == now.toUTC ().date () ? "hh:mm" : "yyyy-MM-dd hh:mm");
  }
}

void Configuration::impl::upload_done (qso_upload::Site site, qso_upload::Result const& result, QString const& call, int)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  auto& text = qso_upload::Site::ClubLog == site ? clublog_upload_text_ : qrz_upload_text_;
  switch (result.kind)
    {
    case qso_upload::Result::Sent:
      text = result.test ? tr ("%1 checked at %2 UTC with a test token: nothing stored.").arg (call).arg (utc_time (now, now))
                         : tr ("%1 sent at %2 UTC.").arg (call).arg (utc_time (now, now));
      break;
    case qso_upload::Result::Duplicate: text = tr ("%1 was in the log already (%2 UTC).").arg (call).arg (utc_time (now, now)); break;
    default: text = tr ("%1 refused at %2 UTC: %3").arg (call).arg (utc_time (now, now)).arg (result.reason); break;
    }
  (qso_upload::Site::ClubLog == site ? clublog_upload_kind_ : qrz_upload_kind_) = UploadText::Event;
  // (review 3) a QSO sent or in the log already is nothing to report; a test token's check is (nothing stored), a refusal is
  (qso_upload::Site::ClubLog == site ? clublog_upload_good_ : qrz_upload_good_)
    = (qso_upload::Result::Sent == result.kind && !result.test) || qso_upload::Result::Duplicate == result.kind;
  {
    SettingsGroup g {settings_, "Configuration"};   // an answer: a Retry-After on record is over
    settings_->remove (contest_profile::own_key (qso_upload::Site::ClubLog == site ? "ClubLogUploadRetryAfter" : "QrzUploadRetryAfter"));
  }
  // (review 1) the main window told of a QSO refused - a short note for 10 s; a QSO sent needs none
  auto const name = qso_upload::site_name (site);
  if (qso_upload::Result::Rejected == result.kind)
    Q_EMIT self_->upload_note (name, tr ("%1 refused the QSO with %2 - see Settings > Logbooks.").arg (name).arg (call));
  update_upload_labels ();
}

void Configuration::impl::upload_refused (qso_upload::Site site, qso_upload::Result const& result, QString const& station_call, QString const& call)
{
  auto const name = qso_upload::site_name (site);
  // the site's own words, with the HTTP status when it is not 200 (QRZ.com answers AUTH with 200) and not named already
  auto const why = result.http_status && 200 != result.http_status && !result.reason.startsWith ("HTTP")
    ? QString {"HTTP %1: %2"}.arg (result.http_status).arg (result.reason) : result.reason;
  QString text;
  {
    SettingsGroup g {settings_, "Configuration"};
    if (qso_upload::Site::ClubLog == site && qso_upload::Result::Token == result.scope)
      {
        clublog_set_refused (clublog_token_, true);   // the downloads' refusal too: the same token
        text = tr ("Club Log refused the token. Make a new one in Club Log under Settings > API and paste it here.");
      }
    else if (qso_upload::Site::ClubLog == site && qso_upload::Result::Call == result.scope)
      /* (review 2) on record, by the token and the call's SHA-256: My Call's is the downloads' too (the download button
         lifts it), another call's (QSOs logged before My Call changed) holds that call's QSOs alone until the call is on
         the account and the box is clicked off and on. The line names either from the record (update_upload_labels) */
      clublog_set_call_refused (clublog_token_, station_call, true);
    else if (qso_upload::Site::Qrz == site && qso_upload::Result::Token == result.scope)
      {
        qrz_set_upload_refused (qrz_key_, true);   // the upload's alone: the key may still FETCH
        settings_->setValue (contest_profile::own_key ("QrzUploadRefusedWhy"), why);   // QRZ.com's words, for the next start's line
        text = tr ("QRZ.com refused the upload with this key (%1): sending QSOs needs a QRZ.com subscription. Once you have one, click the box off and on and press OK, or save another key.").arg (why);
      }
    else
      text = tr ("%1 refused the request (%2): nothing more is sent until you press OK in Settings or start the program again.").arg (name).arg (why);
  }
  (qso_upload::Site::ClubLog == site ? clublog_upload_text_ : qrz_upload_text_) = text;
  (qso_upload::Site::ClubLog == site ? clublog_upload_good_ : qrz_upload_good_) = false;
  // a refusal of the request is this run's: its words go at OK, which lifts it; one on record goes when the record does
  (qso_upload::Site::ClubLog == site ? clublog_upload_kind_ : qrz_upload_kind_)
    = qso_upload::Result::Request == result.scope ? UploadText::Run : UploadText::Recorded;
  if (qso_upload::Site::ClubLog == site) update_clublog_label ();
  Q_EMIT self_->upload_note (name, tr ("%1 refused the upload: the QSO with %2 is kept - see Settings > Logbooks.").arg (name).arg (call));
  configure_uploads ();
}

void Configuration::impl::upload_delayed (qso_upload::Site site, qso_upload::Result const& result, QString const& call,
                                          QDateTime const& next, int)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  // (review 5) an answer the program does not understand says so, with what it was, not "HTTP status 200"
  auto const why = qso_upload::Result::Wait == result.kind ? tr ("asked to wait")
    : 0 == result.http_status ? tr ("no connection: %1").arg (result.reason)
    : result.http_status >= 200 && result.http_status < 300 ? tr ("an answer not understood: %1").arg (result.reason)
    : tr ("HTTP status %1").arg (result.http_status);
  // (3.-295, the review 9) the four in one arg (): a %2 in a site's or the transport's words never takes the next try's time
  auto const text = tr ("%1 not sent at %2 UTC: %3. Kept; the next try at %4 UTC.").arg (call, utc_time (now, now), why, utc_time (next, now));
  if (qso_upload::Result::Wait == result.kind)
    {
      SettingsGroup g {settings_, "Configuration"};   // a Retry-After holds across a start too
      settings_->setValue (contest_profile::own_key (qso_upload::Site::ClubLog == site ? "ClubLogUploadRetryAfter" : "QrzUploadRetryAfter"), next);
    }
  (qso_upload::Site::ClubLog == site ? clublog_upload_text_ : qrz_upload_text_) = text;
  (qso_upload::Site::ClubLog == site ? clublog_upload_kind_ : qrz_upload_kind_) = UploadText::Event;
  (qso_upload::Site::ClubLog == site ? clublog_upload_good_ : qrz_upload_good_) = false;
  auto const name = qso_upload::site_name (site);
  Q_EMIT self_->upload_note (name, tr ("%1: the QSO with %2 is not sent yet, kept - see Settings > Logbooks.").arg (name).arg (call));
  update_upload_labels ();
}

/* (review 1) a QSO just logged that the site is not taking now - a refusal holds it, or a Retry-After, no token or key,
   the uploads switched off: the main window's note again, so that a refusal is not missed while the operator works */
void Configuration::impl::upload_kept (qso_upload::Site site, bool refused, QString const& call)
{
  kept_note (qso_upload::site_name (site), refused, call);
}

void Configuration::impl::kept_note (QString const& name, bool refused, QString const& call)
{
  Q_EMIT self_->upload_note (name, refused ? tr ("%1 refused the upload: the QSO with %2 is kept - see Settings > Logbooks.").arg (name).arg (call)
                                           : tr ("%1: the QSO with %2 is not sent yet, kept - see Settings > Logbooks.").arg (name).arg (call));
}

/* CE3TSK 2026-11-24 (TODO.md 3.-284, the operator: "keep eQSL's answer and show it like the others"): eQSL's answer in the
   uploads' own words - sent, in the log already, refused with eQSL's line - and (3.-294) a QSO not sent kept and tried
   again, as Club Log's and QRZ.com's, a refused login holding them all until OK. A refusal or a QSO kept is the main
   window's note too, for 10 s */
void Configuration::impl::eqsl_answered (QString const& call, eqsl::Answer const& answer, int waiting, QDateTime const& next)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  auto const name = QStringLiteral ("eQSL");
  eqsl_waiting_ = waiting;
  eqsl_upload_good_ = eqsl::Answer::Added == answer.kind || eqsl::Answer::Duplicate == answer.kind;
  eqsl_refused_login_ = eqsl::Answer::LoginRefused == answer.kind;   // (3.-295) its text goes at OK
  switch (answer.kind)
    {
    case eqsl::Answer::Added: eqsl_upload_text_ = tr ("%1 sent at %2 UTC.").arg (call).arg (utc_time (now, now)); break;
    case eqsl::Answer::Duplicate: eqsl_upload_text_ = tr ("%1 was in the log already (%2 UTC).").arg (call).arg (utc_time (now, now)); break;
    case eqsl::Answer::Refused:
      eqsl_upload_text_ = tr ("%1 refused at %2 UTC: %3").arg (call, utc_time (now, now), answer.text);   // (3.-295) one arg ()
      Q_EMIT self_->upload_note (name, tr ("%1 refused the QSO with %2 - see Settings > Logbooks.").arg (name).arg (call));
      break;
    case eqsl::Answer::LoginRefused:   // (3.-294) kept: nothing more until the login is corrected and OK pressed
      eqsl_upload_text_ = tr ("%1 refused at %2 UTC: %3").arg (call, utc_time (now, now), answer.text) + ' '
        + tr ("eQSL refused the login or the QTH nickname: the QSOs are kept, and nothing more is sent until you correct them here and press OK.");
      Q_EMIT self_->upload_note (name, tr ("%1 refused the upload: the QSO with %2 is kept - see Settings > Logbooks.").arg (name).arg (call));
      break;
    default:
      {
        auto const why = answer.http_status && 200 != answer.http_status ? tr ("HTTP status %1").arg (answer.http_status)
          : 0 == answer.http_status ? tr ("no connection: %1").arg (answer.text)
          : eqsl::Answer::Unclear == answer.kind ? tr ("an answer not understood: %1").arg (answer.text)
          : answer.text;   // eQSL's own "Error: ... down ..."
        // (3.-294) kept and tried again, as Club Log's and QRZ.com's
        // (3.-295, the review 9) the four in one arg (): a %2 in eQSL's words never takes the next try's time
        eqsl_upload_text_ = tr ("%1 not sent at %2 UTC: %3. Kept, tried again at %4 UTC.").arg (call, utc_time (now, now), why,
                                                                                               utc_time (next.isValid () ? next : now, now));
        Q_EMIT self_->upload_note (name, tr ("%1: the QSO with %2 is not sent yet, kept - see Settings > Logbooks.").arg (name).arg (call));
      }
    }
  update_eqsl_upload_label ();
}

// (3.-284) eQSL's line as the others' (update_upload_labels): shown only while the box is ticked and the last answer is
// something to report; the box's tooltip always tells it
void Configuration::impl::update_eqsl_upload_label ()
{
  auto const on = ui_->eqsl_check_box->isChecked ();
  QString text {!on ? tr ("Off: the QSOs you log are not sent to %1.").arg ("eQSL")   // (3.-300) the line always shown
                : eqsl_upload_text_.isEmpty () ? tr ("QSOs you log are sent as you log them.") : eqsl_upload_text_};
  if (eqsl_waiting_ > 0) text += '\n' + tr ("QSOs waiting to be sent: %1.").arg (eqsl_waiting_);   // (3.-294) as the others'
  if (eqsl_unsaved_) text += '\n' + tr ("%1: the QSOs waiting could not be written to their file - they are lost if the program is closed before they are sent.").arg ("eQSL");
  ui_->eqsl_upload_status_label->setText (text);
  // (3.-300) its lamp: green the last QSO went, red a failure or a refusal or a file not written, grey nothing yet or off
  auto const state = (on && !eqsl_upload_good_ && !eqsl_upload_text_.isEmpty ()) || eqsl_unsaved_ ? status_lamp::Bad
                     : on && eqsl_upload_good_ && !eqsl_upload_text_.isEmpty () ? status_lamp::Good : status_lamp::Idle;
  auto const why = wrap_tooltip (send_tip ("eQSL") + "\n\n" + text);
  ui_->eqsl_upload_status_label->setToolTip (why);
  status_lamp::show (ui_->eqsl_upload_lamp, state, why);
  ui_->eqsl_check_box->setToolTip (eqsl_upload_tip_ + "\n\n" + wrap_tooltip (text));
}

// (3.-294) a QSO logged and not sent now: the note, as the others' (upload_kept), and the line's count
void Configuration::impl::eqsl_kept (bool refused, QString const& call, int waiting)
{
  eqsl_waiting_ = waiting;
  kept_note (QStringLiteral ("eQSL"), refused, call);   // (3.-295) the others' note, eQSL's name - no Site of theirs
  update_eqsl_upload_label ();
}

// (3.-295, the review 6, 7) eQSL's queue as it is: what an earlier run left counted from the start, a file not written said
void Configuration::impl::eqsl_waiting (int waiting, bool unsaved)
{
  eqsl_waiting_ = waiting;
  eqsl_unsaved_ = unsaved;
  update_eqsl_upload_label ();
}

/* CE3TSK 2026-11-24 (TODO.md 3.-283's Option B, the operator: "grey Send logged QSOs for Club Log and QRZ just like eQSL,
   e.g. if there is no token or API key"): a site's box can be ticked only while its token or key box holds one - greyed
   and unticked without, as eQSL's box without its username, password and nickname; OK then keeps it off. Opening, each
   box shows what is saved; as a token or key is typed or cleared, a box that becomes usable shows what is saved again and
   one that stays usable keeps what the operator made of it. The program's own change is no click of the operator's: the
   box's signal is blocked, so a refusal of another call is never lifted by it (the box clicked off and on with OK lifts
   that, 3.-282's review 2). */
void Configuration::impl::grey_upload_boxes (bool opening)
{
  auto const set = [opening] (QCheckBox * box, bool can, bool saved) {
    if (!opening && can == box->isEnabled ()) return;
    QSignalBlocker block {box};
    box->setEnabled (can);
    box->setChecked (can && saved);
  };
  set (ui_->clublog_upload_check_box, !ui_->clublog_token_edit->text ().trimmed ().isEmpty (), clublog_upload_on_);
  set (ui_->qrz_upload_check_box, !ui_->qrz_key_edit->text ().trimmed ().isEmpty (), qrz_upload_on_);
  update_upload_labels ();
}

/* CE3TSK 2026-11-24 (TODO.md 3.-283, stage 3): QRZ.com's XML data's line - what asking it for a grid does now - while
   "Fill a missing grid before logging" is ticked, its one use */
void Configuration::impl::update_qrz_xml_label ()
{
  using State = qrz_xml::Lookup::State;
  QString text;
  switch (qrz_xml_.state ())
    {
    case State::NoLogin: text = tr ("XML data: no login - QRZ.com is not asked for missing grids."); break;
    case State::Idle: text = tr ("XML data: asked as a QSO that gave no grid starts."); break;
    case State::LoggedIn: text = tr ("XML data: logged in at %1 UTC, subscription to %2.").arg (qrz_xml_.logged_in ().toString ("hh:mm"))
                                                                                          .arg (qrz_xml_.subscription ()); break;
    case State::NoSubscription: text = tr ("XML data: this account has no XML subscription - QRZ.com gives no grids."); break;
    case State::Refused: text = tr ("XML data: QRZ.com refused the login (%1).").arg (qrz_xml_.detail ()); break;
    case State::Failed: text = tr ("XML data: no answer (%1) - asked again with the next QSO.").arg (qrz_xml_.detail ()); break;
    }
  ui_->qrz_xml_status_label->setText (text);
  ui_->qrz_xml_status_label->setVisible (ui_->fill_missing_grid_check_box->isChecked ());
  // (3.-300) a tooltip of its own: what the line is about, then the line
  ui_->qrz_xml_status_label->setToolTip (wrap_tooltip (tr ("QRZ.com's XML data: a grid square asked of QRZ.com for a QSO logged without one (\"Fill a missing grid before logging\", on the Reporting tab), with the XML login. It needs a QRZ.com XML subscription.") + "\n\n" + text));
}

/* CE3TSK 2026-11-24 (TODO.md 3.-283, GRID_FILL_PLAN.md stage 4): Club Log's users file - one general request a week
   with the token, and only while "Fill a missing grid before logging" is on (the one use of it; Club Log: "Download on a
   schedule"). Never with a token Club Log refused; after a failure not before Club Log's Retry-After (a day at most) or
   6 hours. The ZIP becomes the small file as it comes (club_log_users::small_file (), the download's transform): only a
   users file replaces the one in use, and the ZIP itself is not kept. */
void Configuration::impl::clublog_users_check_due ()
{
  if (!fill_missing_grid_ || clublog_token_.isEmpty () || clublog_users_download_.running () || clublog_users_making_) return;
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  auto const now = QDateTime::currentDateTimeUtc ();
  {
    SettingsGroup g {settings_, "Configuration"};
    if (clublog_refused (clublog_token_)) return;
    // (the review, 1) a 403 or 422 to the users file: never asked again with that token (Club Log: never retry them)
    if (club_log::token_id (clublog_token_) == settings_->value (contest_profile::own_key ("ClubLogUsersRefused")).toString ().section (' ', 0, 0)) return;
    auto const last = settings_->value (contest_profile::own_key ("ClubLogUsersDownloaded")).toDateTime ();
    auto const next = settings_->value (contest_profile::own_key ("ClubLogUsersNextTry")).toDateTime ();
    if (data_dir.exists (club_log_users::file_name) && last.isValid () && last <= now && last.secsTo (now) < 7 * 86400) return;   // weekly
    if (next.isValid () && now < next) return;
  }
  FileDownload::Request r;
  r.headers = {{"Authorization", "Bearer " + clublog_token_.toLatin1 ()}};
  r.timeout_ms = 120000;
  r.reply_only = true;   // (the review, 4) the ZIP as an answer: made the small file on a worker thread (the constructor)
  clublog_users_token_ = clublog_token_;
  clublog_users_download_.configure (network_manager_, club_log::api_base () + club_log_users::path, QString {},
                                     "JTDX_contest/" + QCoreApplication::applicationVersion () + " (https://github.com/ce3tsk/jtdx_contest)",
                                     FileDownload::Validator {}, r);
  clublog_users_download_.start_download ();
  update_clublog_users_label ();
}

void Configuration::impl::clublog_users_finished (bool ok, int status, QString const& detail)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  {
    SettingsGroup g {settings_, "Configuration"};
    if (ok)
      {
        QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
        QFile f {data_dir.absoluteFilePath (club_log_users::file_name)};
        int const members {f.open (QIODevice::ReadOnly) ? qMax (0, f.readAll ().count ('\n') - 1) : 0};
        settings_->setValue (contest_profile::own_key ("ClubLogUsersDownloaded"), now);
        settings_->setValue (contest_profile::own_key ("ClubLogUsersCount"), members);
        settings_->remove (contest_profile::own_key ("ClubLogUsersNextTry"));
        clublog_users_error_.clear ();
      }
    else
      {
        /* (the review 2026-11-24, 1) Club Log's rules, as the confirmations' download keeps them (club_log::after_status):
           a 401 refuses the token - the downloads' and uploads' refusal too, one token; a 403 or 422 refuses the users
           file to this token - never asked again until another is saved (a 403 was asked again every 6 hours); a 429 or
           503 waits for its Retry-After, a minute at least, a day at most (a 503's 12 hours were cut to 6) */
        auto const after = club_log::after_status (status);
        if (club_log::After::TokenRefused == after) clublog_set_refused (clublog_users_token_, true);
        if (club_log::After::CallRefused == after)
          settings_->setValue (contest_profile::own_key ("ClubLogUsersRefused"), club_log::token_id (clublog_users_token_) + ' ' + QString::number (status));
        auto const retry = clublog_users_download_.retry_after ();
        settings_->setValue (contest_profile::own_key ("ClubLogUsersNextTry"),
                             club_log::After::WaitRetryAfter == after && retry.isValid ()
                             ? qBound (now.addSecs (60), retry, now.addSecs (club_log::max_wait_hours * 3600)) : now.addSecs (6 * 3600));
        clublog_users_error_ = status ? tr ("HTTP status %1").arg (status) : detail;
      }
  }
  if (ok) Q_EMIT self_->clublog_users_updated ();
  else
    {
      update_clublog_label ();
      configure_uploads ();
    }
  update_clublog_users_label ();
}

// (stage 4) the users file's line: what it holds, or why it does not - while "Fill a missing grid before logging" is ticked
void Configuration::impl::update_clublog_users_label ()
{
  QDateTime last;
  int count {0};
  bool token_refused {false};
  int file_refused {0};   // (the review, 1) the 403 or 422 that refused the users file to this token
  {
    SettingsGroup g {settings_, "Configuration"};
    last = settings_->value (contest_profile::own_key ("ClubLogUsersDownloaded")).toDateTime ();
    count = settings_->value (contest_profile::own_key ("ClubLogUsersCount")).toInt ();
    if (!clublog_token_.isEmpty ())
      {
        token_refused = clublog_refused (clublog_token_);
        auto const rec = settings_->value (contest_profile::own_key ("ClubLogUsersRefused")).toString ();
        if (club_log::token_id (clublog_token_) == rec.section (' ', 0, 0)) file_refused = rec.section (' ', 1, 1).toInt ();
      }
  }
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  QString text;
  if (clublog_users_download_.running ()) text = tr ("Users file (grids): downloading...");
  else if (clublog_users_making_) text = tr ("Users file (grids): reading the download...");   // (the review, 4)
  else if (token_refused) text = tr ("Users file (grids): not asked - Club Log refused the token.");   // (the review, 1)
  else if (file_refused)
    text = tr ("Users file (grids): Club Log refused it to this token (HTTP status %1) - not asked again until another token is saved.").arg (file_refused);
  else if (!clublog_users_error_.isEmpty ()) text = tr ("Users file (grids): not downloaded (%1) - tried again later.").arg (clublog_users_error_);
  else if (data_dir.exists (club_log_users::file_name) && last.isValid ())
    text = tr ("Users file (grids): %1, %2 members with a locator.").arg (last.toString ("yyyy-MM-dd")).arg (count);
  else if (clublog_token_.isEmpty ()) text = tr ("Users file (grids): no token - not downloaded.");
  else text = tr ("Users file (grids): downloaded weekly with the token while \"Fill a missing grid before logging\" is on.");
  ui_->clublog_users_status_label->setText (text);
  ui_->clublog_users_status_label->setVisible (ui_->fill_missing_grid_check_box->isChecked ());
  // (3.-300) a tooltip of its own: what the line is about, then the line
  ui_->clublog_users_status_label->setToolTip (wrap_tooltip (tr ("Club Log's users file: the grid squares Club Log knows of its users, for a QSO logged without one (\"Fill a missing grid before logging\", on the Reporting tab). Downloaded once a week with the token.") + "\n\n" + text));
}

void Configuration::impl::update_upload_labels ()
{
  bool clublog_refused_token {false}, clublog_refused_call {false}, qrz_refused_upload {false};
  QString qrz_why;
  QString clublog_other;   // (review 2) another call than My Call refused with this token, its QSOs waiting
  {
    SettingsGroup g {settings_, "Configuration"};
    clublog_refused_token = clublog_refused (clublog_token_);
    clublog_refused_call = clublog_call_refused (clublog_token_, my_callsign_);
    qrz_refused_upload = qrz_upload_refused (qrz_key_);
    qrz_why = settings_->value (contest_profile::own_key ("QrzUploadRefusedWhy"), "RESULT=AUTH").toString ();
    auto const mine = my_callsign_.trimmed ().toUpper ();
    for (auto const& call : clublog_upload_.station_calls ())
      if (call != mine && clublog_call_refused (clublog_token_, call)) {clublog_other = call; break;}
  }
  /* (review 3, the operator's choice (a)) the line showed only when there was something to report, so that a ticked box
     made Reporting no taller than General; (3.-300, the operator: "status lamps ... (Success: green) or not (Error: red) or
     nothing happened (grey)", on a page of their own since 3.-297) always shown, headed by its lamp - off, nothing sent
     yet, the last answer - and with a tooltip of its own */
  auto line = [this] (qso_upload::Uploader const& u, QString const& credential, QString const& refusal, QString const& last, bool good,
                      char const * env, QCheckBox * box, QString const& tip, QLabel * label, QLabel * lamp) {
    auto const site = qso_upload::site_name (u.site ());
    auto const on = box->isChecked ();
    QStringList text;
    bool bad {false};
    if (!on) text << tr ("Off: the QSOs you log are not sent to %1.").arg (site);
    else if (credential.isEmpty ()) text << tr ("No token or key: nothing is sent.");
    else if (u.base ().isEmpty ()) {text << tr ("Uploads to %1 are switched off (%2).").arg (site).arg (env); bad = true;}
    else if (!refusal.isEmpty ()) {if (refusal != last) text << refusal; bad = true;}
    if (on && !last.isEmpty ()) {text << last; bad = bad || !good;}
    else if (text.isEmpty ()) text << tr ("QSOs you log are sent as you log them.");
    if (u.waiting ()) text << tr ("QSOs waiting to be sent: %1.").arg (u.waiting ());
    // (3.-295, the review 7) a queue file that could not be written: said - the QSOs live in memory alone
    if (u.unsaved ()) {text << tr ("%1: the QSOs waiting could not be written to their file - they are lost if the program is closed before they are sent.").arg (site); bad = true;}
    label->setText (text.join ('\n'));
    auto const state = bad ? status_lamp::Bad : on && good && !last.isEmpty () ? status_lamp::Good : status_lamp::Idle;
    auto const why = wrap_tooltip (send_tip (site) + "\n\n" + text.join ('\n'));
    label->setToolTip (why);
    status_lamp::show (lamp, state, why);
    box->setToolTip (tip + "\n\n" + wrap_tooltip (text.join ('\n')));
  };
  QString const clublog_refusal {clublog_refused_token
      ? tr ("Club Log refused the token. Make a new one in Club Log under Settings > API and paste it here.")
      : clublog_refused_call
      ? tr ("Club Log refused %1 with this token: the call is not on the token's Club Log account, or Club Log asks to correct the request. Add the call to your Club Log account and press the download button, or correct My Call on the General tab.")
        .arg (my_callsign_.trimmed ().toUpper ())
      : !clublog_other.isEmpty ()
      ? tr ("Club Log refused %1 with this token: the call is not on the token's Club Log account. Its QSOs are kept, the others go on. Add the call to your Club Log account, then click the box off and on and press OK.")
        .arg (clublog_other)
      : QString {}};
  line (clublog_upload_, clublog_token_, clublog_refusal, clublog_upload_text_, clublog_upload_good_, club_log::api_env,
        ui_->clublog_upload_check_box, clublog_upload_tip_, ui_->clublog_upload_status_label, ui_->clublog_upload_lamp);
  // (review) a refusal on record shown from the record, as Club Log's: after a start too
  QString const qrz_refusal {qrz_refused_upload
      ? tr ("QRZ.com refused the upload with this key (%1): sending QSOs needs a QRZ.com subscription. Once you have one, click the box off and on and press OK, or save another key.").arg (qrz_why)
      : QString {}};
  line (qrz_upload_, qrz_key_, qrz_refusal, qrz_upload_text_, qrz_upload_good_, qrz_logbook::api_env, ui_->qrz_upload_check_box, qrz_upload_tip_,
        ui_->qrz_upload_status_label, ui_->qrz_upload_lamp);
}

/* CE3TSK 2026-11-25 (TODO.md 3.-303, LOTW_PLAN.md section 5, the operator: "Let's add the LotW QSO log upload via TQSL, so we
   would need a way to select automatically the tqsl executable, and if not found there should be a way to select it
   similar to what GridTracker does", "with the same queue and features as the other logbooks"): each QSO logged signed by
   TQSL with the user's certificate and uploaded to LoTW - qso_upload's queue (Site::Lotw), TQSL found by itself or chosen
   with Browse, the Station Location from TQSL's own file. The certificate's password is TQSL's alone: it asks in its own
   window when the certificate has one (the operator's choice) - never asked, kept or passed here */
void Configuration::impl::configure_lotw_upload ()
{
  lotw_upload_.set_own_call (my_callsign_);   // a record without STATION_CALLSIGN is My Call's
  lotw_upload_.set_program (tqsl::program (tqsl_chosen_));
  lotw_upload_.set_credential (tqsl_station_);
  lotw_upload_.set_enabled (lotw_upload_on_);
  update_lotw_upload_label ();
}

void Configuration::impl::refresh_tqsl_rows (bool opening)
{
  tqsl_program_ = tqsl::program (tqsl_pending_);   // (3.-304) found here, read by the line and the buttons
  auto const& program = tqsl_program_;
  ui_->tqsl_path_edit->setText (QDir::toNativeSeparators (program));
  ui_->tqsl_test_push_button->setEnabled (!program.isEmpty () && QProcess::NotRunning == tqsl_test_.state ());   // (3.-305, the review) not while one runs
  {
    // the Station Locations TQSL has; the saved one kept even when TQSL no longer has it (TQSL then says so); else the
    // one whose call is My Call, else the first
    QSignalBlocker block {ui_->tqsl_station_combo_box};
    auto const keep = opening ? tqsl_station_ : ui_->tqsl_station_combo_box->currentText ();
    auto const locations = tqsl::station_locations (tqsl::station_file ());
    tqsl_locations_.clear ();
    for (auto const& l : locations) tqsl_locations_ << l.first;   // (3.-305, the review) what the chosen one is judged by
    ui_->tqsl_station_combo_box->clear ();
    for (auto const& l : locations) ui_->tqsl_station_combo_box->addItem (l.first);
    int pick {keep.isEmpty () ? -1 : ui_->tqsl_station_combo_box->findText (keep)};
    if (pick < 0 && !keep.isEmpty ())
      {
        ui_->tqsl_station_combo_box->addItem (keep);
        pick = ui_->tqsl_station_combo_box->count () - 1;
      }
    auto const mine = my_callsign_.trimmed ().toUpper ();
    for (int i = 0; pick < 0 && i < locations.size (); ++i) if (locations[i].second == mine) pick = i;
    if (pick < 0 && ui_->tqsl_station_combo_box->count ()) pick = 0;
    ui_->tqsl_station_combo_box->setCurrentIndex (pick);
  }
  {
    // the box usable only with a program and a Station Location - as Club Log's without a token (grey_upload_boxes)
    bool const can {!program.isEmpty () && ui_->tqsl_station_combo_box->count () > 0};
    auto * send_box = ui_->lotw_upload_check_box;
    if (opening || can != send_box->isEnabled ())
      {
        QSignalBlocker block {send_box};
        send_box->setEnabled (can);
        send_box->setChecked (lotw_upload_on_);   // (3.-304) greyed: the saved choice shown, the line says what is missing
      }
  }
  if (tqsl_tested_ != tqsl_program_) tqsl_tested_.clear ();   // (3.-305) TQSL gone, or another chosen: not tested
  show_tqsl_test ();
  update_lotw_upload_label ();
}

void Configuration::impl::update_lotw_upload_label ()
{
  auto const site = QStringLiteral ("LoTW");
  auto const on = ui_->lotw_upload_check_box->isChecked ();
  auto const& program = tqsl_program_;   // (3.-304) as the rows found it
  QStringList text;
  bool bad {false};
  if (!on) text << tr ("Off: the QSOs you log are not sent to %1.").arg (site);
  if (program.isEmpty ())
    {
      text << (tqsl::switched_off () ? tr ("Uploads to %1 are switched off (%2).").arg (site).arg (tqsl::program_env)
                                     : tr ("TQSL was not found: install TQSL from the ARRL, or choose its program with Browse."));
      bad = on || tqsl::switched_off ();
    }
  else if (!ui_->tqsl_station_combo_box->count ())
    {
      text << tr ("TQSL has no Station Location: add one in TQSL (Station Location, Add Station Location), then open Settings again.");
      bad = on;
    }
  else if (!tqsl_station_missing ().isEmpty ())   // (3.-305, the review) the one chosen - a saved one kept in the list - not TQSL's
    {
      text << tqsl_station_missing ();
      bad = on;
    }
  if (on && !lotw_upload_text_.isEmpty ()) {text << lotw_upload_text_; bad = bad || !lotw_upload_good_;}
  else if (text.isEmpty ()) text << tr ("QSOs you log are sent as you log them.");
  if (lotw_upload_.waiting ()) text << tr ("QSOs waiting to be sent: %1.").arg (lotw_upload_.waiting ());
  if (lotw_upload_.unsaved ()) {text << tr ("%1: the QSOs waiting could not be written to their file - they are lost if the program is closed before they are sent.").arg (site); bad = true;}
  // (3.-306) said; the lamp as it is - TQSL may be let go on. (3.-307, the review) only while sending (with it off only Test
  // runs TQSL, and Test says it), and only while TQSL asks - not once it was told "Always allow running as Administrator."
  if (on && !program.isEmpty () && tqsl::asks_as_admin ()) text << tqsl_elevated_text ();
  ui_->lotw_upload_status_label->setText (text.join ('\n'));
  auto const state = bad ? status_lamp::Bad : on && lotw_upload_good_ && !lotw_upload_text_.isEmpty () ? status_lamp::Good : status_lamp::Idle;
  auto const why = wrap_tooltip (send_tip (site) + "\n\n" + text.join ('\n'));
  ui_->lotw_upload_status_label->setToolTip (why);
  status_lamp::show (ui_->lotw_upload_lamp, state, why);
  ui_->lotw_upload_check_box->setToolTip (lotw_upload_tip_ + "\n\n" + wrap_tooltip (text.join ('\n')));
}

void Configuration::impl::lotw_upload_done (qso_upload::Result const& result, QString const& call)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  switch (result.kind)
    {
    case qso_upload::Result::Duplicate:
      lotw_upload_text_ = tr ("%1 was in the log already (%2 UTC).").arg (call).arg (utc_time (now, now));
      lotw_upload_good_ = true;
      break;
    case qso_upload::Result::Rejected:
      // (3.-304, the review) TQSL signed none (8): dropped - in TQSL's words, the lamp red, the main window told
      lotw_upload_text_ = tr ("%1 refused at %2 UTC: %3").arg (call, utc_time (now, now), "TQSL: " + result.reason);
      lotw_upload_good_ = false;
      Q_EMIT self_->upload_note (QStringLiteral ("TQSL"), tr ("%1 refused the QSO with %2 - see Settings > Logbooks.").arg ("TQSL").arg (call));
      break;
    default:
      lotw_upload_text_ = tr ("%1 sent at %2 UTC.").arg (call).arg (utc_time (now, now));
      lotw_upload_good_ = 9 != result.code;   // (3.-304) 9: TQSL skipped some - its words, the lamp red
      if (9 == result.code) lotw_upload_text_ += "\nTQSL: " + result.reason;
      break;
    }
  lotw_upload_run_ = false;
  update_lotw_upload_label ();
}

void Configuration::impl::lotw_upload_refused (qso_upload::Result const& result, QString const& call)
{
  // TQSL's own words: its password window closed, the Station Location or the certificate - the user acts, then OK
  lotw_upload_text_ = tr ("TQSL did not sign or upload the QSOs (%1): they are kept, and nothing more is sent until you press OK in Settings or start the program again.").arg (result.reason);
  lotw_upload_good_ = false;
  lotw_upload_run_ = true;
  // (3.-304, the review) TQSL's refusal named TQSL's - its password window closed, its Station Location, its certificate;
  // LoTW's (2) LoTW's
  lotw_refused_by_ = 2 == result.code ? QStringLiteral ("LoTW") : QStringLiteral ("TQSL");
  Q_EMIT self_->upload_note (lotw_refused_by_, tr ("%1 refused the upload: the QSO with %2 is kept - see Settings > Logbooks.").arg (lotw_refused_by_).arg (call));
  update_lotw_upload_label ();
}

void Configuration::impl::lotw_upload_delayed (qso_upload::Result const& result, QString const& call, QDateTime const& next)
{
  auto const now = QDateTime::currentDateTimeUtc ();
  lotw_upload_text_ = tr ("%1 not sent at %2 UTC: %3. Kept; the next try at %4 UTC.").arg (call, utc_time (now, now), "TQSL: " + result.reason, utc_time (next, now));
  lotw_upload_good_ = false;
  lotw_upload_run_ = false;
  Q_EMIT self_->upload_note (QStringLiteral ("LoTW"), tr ("%1: the QSO with %2 is not sent yet, kept - see Settings > Logbooks.").arg ("LoTW").arg (call));
  update_lotw_upload_label ();
}

// Browse: TQSL's program chosen in a file window, as GridTracker2's "TQSL Path"
void Configuration::impl::on_tqsl_browse_push_button_clicked (bool)
{
  auto const& now = tqsl_program_;
  auto const path = QFileDialog::getOpenFileName (this, tr ("Choose the TQSL program"), now.isEmpty () ? QDir::homePath () : QFileInfo {now}.absolutePath ());
  if (!path.isEmpty ()) tqsl_choose (path);
}

void Configuration::impl::tqsl_choose (QString const& path)
{
  auto const program = tqsl::program_in (path);   // (3.-304, the review) macOS: a bundle chosen - its program inside
  if (!tqsl::runnable (program))
    {
      JTDXMessageBox::warning_message (this, tr ("Choose the TQSL program"), tr ("%1 is not a program that can be run.").arg (QDir::toNativeSeparators (path)));
      return;
    }
  tqsl_pending_ = program;
  refresh_tqsl_rows (false);
}

// Test: `tqsl -q -v`, as GridTracker2's "Test TQSL" - that it is found and starts; its version in a box. The user's click only
void Configuration::impl::on_tqsl_test_push_button_clicked (bool)
{
  auto const& program = tqsl_program_;
  if (program.isEmpty () || QProcess::NotRunning != tqsl_test_.state ()) return;
  ui_->tqsl_test_push_button->setEnabled (false);
  tqsl_tested_.clear ();   // (3.-305) grey while it runs - the last result no longer stands
  show_tqsl_test ();
  tqsl_test_.setProgram (program);
  tqsl_test_.setArguments ({"-q", "-v"});
  tqsl_test_.setProcessChannelMode (QProcess::MergedChannels);
  tqsl_test_.start ();
  tqsl_test_killed_ = false;
  tqsl_test_timer_.start (tqsl::test_timeout_ms ());   // (3.-304, the review) this run's own limit
}

void Configuration::impl::tqsl_tested (bool started, QByteArray const& output, int exit_code, bool crashed)
{
  tqsl_test_timer_.stop ();
  ui_->tqsl_test_push_button->setEnabled (!tqsl_program_.isEmpty ());
  auto const answer = started ? tqsl::version (output) : QString::fromUtf8 (output);
  tqsl_tested_ = tqsl_test_.program ();   // (3.-305) the program it ran - Browse may have chosen another meanwhile
  tqsl_test_answered_ = false;
  if (tqsl_test_killed_)   // (3.-304, the review) stopped by its limit: it started, and said nothing in time
    tqsl_test_said_ = tr ("TQSL gave no answer within %1 seconds and was stopped.").arg (tqsl::test_timeout_ms () / 1000);
  else if (started && !answer.isEmpty ())
    {
      tqsl_test_answered_ = true;
      tqsl_test_said_ = tr ("TQSL answered: %1").arg (answer);
    }
  else if (started)   // (3.-306) it ran, and ended saying nothing - not "could not be started": TQSL's own refusal before it
                      // reads its options ends so (exit code 4 - as Administrator, tqsl_elevated_text ())
    tqsl_test_said_ = crashed ? tr ("TQSL ended without an answer (it crashed).") : tr ("TQSL ended without an answer (exit code %1).").arg (tqsl::exit_code_text (exit_code));   // (3.-307)
  else
    tqsl_test_said_ = tr ("TQSL could not be started: %1").arg (answer.isEmpty () ? tr ("no answer") : answer);
  update_lotw_upload_label ();   // (3.-307) TQSL's "Always allow" may have been chosen in this very run: the line as it now is
  show_tqsl_test ();   // (3.-305) the colour first - behind the box; the box a warning unless all is well
  if (status_lamp::Good == tqsl_test_state ())   // (3.-306) as its colour says
    JTDXMessageBox::information_message (this, "TQSL", tqsl_test_text ());
  else
    JTDXMessageBox::warning_message (this, "TQSL", tqsl_test_text ());
}

// (3.-305) the operator: "green if everything is OK and red if there is an error, while orange could be reserved for warning
// (in case something like that is needed). Grey is basically for the untested case." The warning: TQSL answered, but it has
// not the Station Location chosen - none at all (the send box is greyed for it too), or (the review) not that one: a saved
// one kept in the list after TQSL lost it; (3.-306) or this program runs as Administrator - (3.-307) and TQSL asks: not
// once it was told "Always allow running as Administrator." (tqsl::asks_as_admin ())
status_lamp::State Configuration::impl::tqsl_test_state () const
{
  bool const tested {!tqsl_program_.isEmpty () && tqsl_tested_ == tqsl_program_};
  return !tested ? status_lamp::Idle
    : !tqsl_test_answered_ ? status_lamp::Bad
    : tqsl_station_missing ().isEmpty () && !tqsl::asks_as_admin () ? status_lamp::Good : status_lamp::Warn;
}

void Configuration::impl::show_tqsl_test ()
{
  auto const state = tqsl_test_state ();
  auto tip = tr ("Green: TQSL answered and has the Station Location chosen. Orange: TQSL answered, but does not have the Station Location chosen to sign with, or asks each time whether to go on as Administrator. Red: TQSL could not be started, or gave no answer. Grey: not tested yet with the program shown, or a Test running.");
  if (status_lamp::Idle != state) tip += "\n\n" + tqsl_test_text ();   // tested
  status_lamp::paint (ui_->tqsl_test_push_button, state, tqsl_test_tip_ + "\n\n" + wrap_tooltip (tip));
}

QString Configuration::impl::tqsl_test_text () const
{
  auto text = tqsl_test_said_;
  auto const missing = tqsl_station_missing ();
  if (tqsl_test_answered_ && !missing.isEmpty ()) text += "\n\n" + missing;
  if (tqsl::asks_as_admin ()) text += "\n\n" + tqsl_elevated_text ();   // (3.-306) whatever TQSL did: why it asked, or ended
  return text;
}

/* (3.-306, OA4DOS's report: TQSL's "Administrator Error" over Settings) this program as Administrator - and so every program
   it starts: TQSL must not run that way, and asks before it reads its options (-q or not) whether to go on - "Exit" ends it
   with code 4 and no word, "this time" goes on, "always" goes on from then on (TQSL's own setting). tqsl.h, elevated ().
   (3.-307, the review) and the way for one who must run so (OmniRig does when it runs as Administrator): TQSL's "always" */
QString Configuration::impl::tqsl_elevated_text () const
{
  return tr ("JTDX_contest runs as Administrator, so each TQSL it starts does too - TQSL must not run that way and asks whether to go on. Close JTDX_contest and start it again from its shortcut, not as Administrator. If it must run as Administrator (OmniRig may need that), choose \"Always allow running as Administrator\" in TQSL once instead.");
}

QString Configuration::impl::tqsl_station_missing () const
{
  auto const chosen = ui_->tqsl_station_combo_box->currentText ();
  if (!chosen.isEmpty () && tqsl_locations_.contains (chosen)) return {};
  if (tqsl_locations_.isEmpty ())
    return tr ("TQSL has no Station Location: add one in TQSL (Station Location, Add Station Location), then open Settings again.");
  return tr ("TQSL has no Station Location named \"%1\": choose one it has, or add it in TQSL (Station Location, Add Station Location) and open Settings again.").arg (chosen);
}

/* CE3TSK 2026-11-22 (TODO.md 3.-280): QRZ.com's LoTW confirmations (qrzlogbook.h), added to Club Log's. The button downloads
   with the key in the box, saved or not yet; the automatic downloads with the saved one. A download is full - every
   confirmed QSO - the first time, for a key the file was not fetched with (so a key tried from the box and then not
   saved is followed at once by the saved key's own), and once a week; else only what changed since the last one. */
void Configuration::impl::on_qrz_download_push_button_clicked (bool)
{
  auto const key = ui_->qrz_key_edit->text ().trimmed ();
  if (!qrz_logbook::plausible_key (key))
    {
      JTDXMessageBox::warning_message (this, tr ("This is not a QRZ.com API key"),
                                       tr ("A QRZ.com Logbook API key is four groups of four letters and digits, as XXXX-XXXX-XXXX-XXXX. Copy it from your logbook's settings at QRZ.com and paste it here."));
      return;
    }
  bool full {true};
  {
    SettingsGroup g {settings_, "Configuration"};
    if (qrz_refused (key))   // never asked again with a key QRZ.com refused
      {
        JTDXMessageBox::warning_message (this, tr ("Download from QRZ.com failed"),
                                         tr ("QRZ.com refused the key. Copy your logbook's key from QRZ.com again and paste it here; the API needs a QRZ.com subscription."));
        return;
      }
    full = qrz_full_needed (key, QDateTime::currentDateTimeUtc ());
  }
  start_qrz_download (key, full, true);
}

// OK takes a key as QRZ.com makes them, or none; only a key changed in the box is judged (as clublog_token_acceptable)
bool Configuration::impl::qrz_key_acceptable ()
{
  auto const key = ui_->qrz_key_edit->text ().trimmed ();
  if (key.isEmpty () || key == qrz_key_ || qrz_logbook::plausible_key (key)) return true;
  JTDXMessageBox::warning_message (this, tr ("This is not a QRZ.com API key"),
                                   tr ("A QRZ.com Logbook API key is four groups of four letters and digits, as XXXX-XXXX-XXXX-XXXX. Copy it from your logbook's settings at QRZ.com and paste it here."));
  return false;
}

// the keys QRZ.com refused, each by its SHA-256 (club_log::token_id), never the key; inside SettingsGroup "Configuration"
bool Configuration::impl::qrz_refused (QString const& key) const
{
  return !key.isEmpty () && settings_->value (contest_profile::own_key ("QrzRefused")).toStringList ().contains (club_log::token_id (key));
}

void Configuration::impl::qrz_set_refused (QString const& key, bool refused)
{
  if (key.isEmpty ()) return;
  auto ids = settings_->value (contest_profile::own_key ("QrzRefused")).toStringList ();
  auto const id = club_log::token_id (key);
  ids.removeAll (id);
  if (refused) ids << id;
  while (ids.size () > 8) ids.removeFirst ();
  if (ids.isEmpty ()) settings_->remove (contest_profile::own_key ("QrzRefused"));
  else settings_->setValue (contest_profile::own_key ("QrzRefused"), ids);
}

// a full download: no file yet, a file another key fetched, or the last full one a week or more ago; inside SettingsGroup
bool Configuration::impl::qrz_full_needed (QString const& key, QDateTime const& now) const
{
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  return !QFile::exists (data_dir.absoluteFilePath (qrz_logbook::file_name))
    || qrz_file_id_ != club_log::token_id (key)
    || qrz_logbook::full_due (settings_->value (contest_profile::own_key ("QrzFullDownloaded")).toDateTime (), now);
}

void Configuration::impl::qrz_check_due ()
{
  if (qrz_fetch_.running () || qrz_key_.isEmpty () || !network_manager_) return;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (qrz_next_try_.isValid () && now < qrz_next_try_) return;
  bool full {false};
  QDateTime last;
  {
    SettingsGroup g {settings_, "Configuration"};
    if (qrz_refused (qrz_key_)) return;   // the user must act
    auto const retry = settings_->value (contest_profile::own_key ("QrzRetryAfter")).toDateTime ();
    if (retry.isValid () && now < retry) return;
    last = settings_->value (contest_profile::own_key ("QrzDownloaded")).toDateTime ();
    full = qrz_full_needed (qrz_key_, now);
  }
  // (2026-11-22) a file not the saved key's (qrz_full_needed: a full download at once) waits while Settings are open, as
  // Club Log's
  if (!qrz_current () && isVisible ()) return;
  if (!full && !qrz_logbook::due (last, now)) return;
  start_qrz_download (qrz_key_, full, false);
}

void Configuration::impl::start_qrz_download (QString const& key, bool full, bool manual)
{
  if (qrz_fetch_.running () || !network_manager_ || !qrz_logbook::plausible_key (key)) return;
  if (qrz_logbook::api_base ().isEmpty ())
    {
      qrz_error_ = tr ("QRZ.com downloads are switched off (JTDX_QRZ_API).");
      update_qrz_label ();
      if (manual) JTDXMessageBox::warning_message (this, tr ("Download from QRZ.com failed"), qrz_error_);
      return;
    }
  QDate since;   // a day of overlap: MODSINCE counts in days
  {
    SettingsGroup g {settings_, "Configuration"};
    auto const last = settings_->value (contest_profile::own_key ("QrzDownloaded")).toDateTime ();
    if (last.isValid ()) since = last.toUTC ().date ().addDays (-1);
  }
  qrz_manual_ = manual;
  qrz_fetch_key_ = key;
  qrz_error_.clear ();
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  qrz_fetch_.start (network_manager_, key, full, since, data_dir.absoluteFilePath (qrz_logbook::file_name),
                    "JTDX_contest/" + QCoreApplication::applicationVersion () + " (https://github.com/ce3tsk/jtdx_contest)");
  update_qrz_label ();
}

void Configuration::impl::qrz_finished (bool ok, FileDownload::Failure failure, QString const& detail)
{
  auto const manual = qrz_manual_;
  qrz_manual_ = false;
  auto const now = QDateTime::currentDateTimeUtc ();
  if (ok)
    {
      {
        SettingsGroup g {settings_, "Configuration"};
        // the start's time: what changed after it is asked for next time
        settings_->setValue (contest_profile::own_key ("QrzDownloaded"), qrz_fetch_.started ());
        if (qrz_fetch_.full ()) settings_->setValue (contest_profile::own_key ("QrzFullDownloaded"), qrz_fetch_.started ());
        qrz_file_id_ = club_log::token_id (qrz_fetch_key_);
        settings_->setValue (contest_profile::own_key ("QrzKeyId"), qrz_file_id_);
        settings_->setValue (contest_profile::own_key ("QrzConfirmed"), qrz_fetch_.confirmed ());
        settings_->setValue (contest_profile::own_key ("QrzEntities"), qrz_fetch_.entities ());
        qrz_set_refused (qrz_fetch_key_, false);
        settings_->remove (contest_profile::own_key ("QrzRetryAfter"));
      }
      qrz_next_try_ = QDateTime {};
      qrz_error_.clear ();
      update_qrz_label ();
      Q_EMIT self_->confirmations_updated ();
      if (!isVisible ()) QTimer::singleShot (0, this, [this] {qrz_check_due ();});   // (2026-11-22) as Club Log's
      return;
    }
  int const status {FileDownload::Failure::HttpStatus == failure ? detail.toInt () : 0};
  auto const after = qrz_fetch_.refused () || club_log::After::CallRefused == club_log::after_status (status)   // (2026-11-22) no call
                     ? club_log::After::TokenRefused : club_log::after_status (status);                        // asked: the key's
  auto const retry_after = qrz_fetch_.retry_after ();
  // a refusal is the key's that asked: one the button tried from the box leaves the saved key's schedule alone
  if (club_log::After::TokenRefused != after || qrz_fetch_key_ == qrz_key_)
    qrz_next_try_ = club_log::next_try (after, retry_after, now);
  {
    SettingsGroup g {settings_, "Configuration"};
    if (club_log::After::TokenRefused == after) qrz_set_refused (qrz_fetch_key_, true);
    if (club_log::After::WaitRetryAfter == after && retry_after.isValid ())   // as next_try () bounded it
      settings_->setValue (contest_profile::own_key ("QrzRetryAfter"), qrz_next_try_);
  }
  if (club_log::After::TokenRefused == after)
    qrz_error_ = tr ("QRZ.com refused the key (%1). Copy your logbook's key from QRZ.com again and paste it here; the API needs a QRZ.com subscription.").arg (detail);
  else
    switch (failure)
      {
      case FileDownload::Failure::HttpStatus:
        if (club_log::After::WaitRetryAfter == after)
          qrz_error_ = retry_after.isValid ()
            ? tr ("QRZ.com asks to wait until %1 UTC.").arg (qrz_next_try_.toUTC ().toString ("yyyy-MM-dd hh:mm"))
            : tr ("QRZ.com is busy; the next try is at %1 UTC.").arg (qrz_next_try_.toUTC ().toString ("yyyy-MM-dd hh:mm"));
        else
          qrz_error_ = tr ("The server answered with HTTP status %1.").arg (detail);
        break;
      case FileDownload::Failure::NoSsl: qrz_error_ = tr ("SSL/TLS support is not installed, so %1 cannot be fetched.").arg (detail); break;
      case FileDownload::Failure::TooLarge: qrz_error_ = tr ("The download was stopped at %1 MB.").arg (detail); break;
      case FileDownload::Failure::Rejected: qrz_error_ = tr ("QRZ.com answered: %1").arg (detail); break;
      case FileDownload::Failure::Write: qrz_error_ = tr ("The file could not be saved: %1").arg (detail); break;
      case FileDownload::Failure::Network: qrz_error_ = tr ("Network error: %1").arg (detail); break;
      }
  update_qrz_label ();
  if (manual)
    JTDXMessageBox::warning_message (this, tr ("Download from QRZ.com failed"), qrz_error_,
                                     tr ("The copy in use has not been changed."));
}

void Configuration::impl::update_qrz_label ()
{
  auto const running = qrz_fetch_.running ();
  // (3.-300) greyed without a key in the box, as LoTW's without a login
  ui_->qrz_download_push_button->setEnabled (!running && !ui_->qrz_key_edit->text ().trimmed ().isEmpty ());
  if (running)
    {
      ui_->qrz_status_label->setText (tr ("downloading..."));
      return;
    }
  QDateTime last;
  int confirmed {0}, entities {0};
  bool refused {false};
  {
    SettingsGroup g {settings_, "Configuration"};
    last = settings_->value (contest_profile::own_key ("QrzDownloaded")).toDateTime ();
    confirmed = settings_->value (contest_profile::own_key ("QrzConfirmed"), 0).toInt ();
    entities = settings_->value (contest_profile::own_key ("QrzEntities"), 0).toInt ();
    refused = qrz_refused (qrz_key_);
  }
  QString text;
  if (qrz_key_.isEmpty () && ui_->qrz_key_edit->text ().trimmed ().isEmpty ())
    text = tr ("No key: nothing is downloaded from QRZ.com.");
  else if (last.isValid ())
    text = tr ("%1 QSOs confirmed by LoTW, %2 DXCC entities; downloaded %3 UTC")
      .arg (QLocale {}.toString (confirmed)).arg (entities).arg (last.toUTC ().toString ("yyyy-MM-dd hh:mm"));
  else
    text = tr ("Not downloaded yet.");
  if (!qrz_error_.isEmpty ()) text += '\n' + qrz_error_;
  else if (refused) text += '\n' + tr ("QRZ.com refused the key. Copy your logbook's key from QRZ.com again and paste it here; the API needs a QRZ.com subscription.");
  ui_->qrz_status_label->setText (text);
  // (3.-300) its lamp, as Club Log's
  auto const state = !qrz_error_.isEmpty () || refused ? status_lamp::Bad
                     : last.isValid () && !qrz_key_.isEmpty () ? status_lamp::Good : status_lamp::Idle;
  auto const why = wrap_tooltip (download_tip ("QRZ.com") + "\n\n" + text);
  ui_->qrz_status_label->setToolTip (why);
  status_lamp::show (ui_->qrz_download_lamp, state, why);
}

void Configuration::impl::update_data_file_labels ()
{
  QDir const data_dir {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  auto const show = [this, &data_dir] (QLabel * label, QPushButton * button, FileDownload const& download,
                                       char const * file_name, QDate (* version_of) (QByteArray const&)) {
      button->setEnabled (!download.running ());
      if (download.running ())
        {
          label->setText (tr ("downloading..."));
          return;
        }
      QDate version;
      auto const path = CountryDat::fileToUse (data_dir, file_name, version_of, &version);
      auto const date = version.isValid () ? version.toString (Qt::ISODate) : tr ("version unknown");
      label->setText (path.startsWith (":/") ? tr ("%1, bundled with this release").arg (date)
                                             : tr ("%1, downloaded").arg (date));
    };
  show (ui_->cty_file_status_label, ui_->cty_download_push_button, cty_download_, cty_file_name, &CountryDat::ctyVersion);
  show (ui_->lotw_file_status_label, ui_->lotw_download_push_button, lotw_download_, lotw_file_name, &CountryDat::lotwVersion);
  show (ui_->license_file_status_label, ui_->license_download_push_button, license_download_, license_file_name, &LicenseStates::version);
  show (ui_->dmc_file_status_label, ui_->dmc_download_push_button, dmc_download_, dmc_file_name, &DmcMembers::version);   // CE3TSK 2026-12-29
  if (dmc_stations_download_.running ())   // (3.-446) one button, two files: free when both are done
    {
      ui_->dmc_download_push_button->setEnabled (false);
      ui_->dmc_file_status_label->setText (tr ("downloading..."));
    }

  /* (2026-11-23, TODO.md 3.-283) eQSL's member list: the copy in the log directory alone - none is bundled - its newest
     upload, or none yet. Before CALL3.TXT's row, which returns while its download runs. (3.-286) An automatic download's
     failure after it, until a good one. */
  ui_->eqsl_download_push_button->setEnabled (!eqsl_download_.running ());
  if (eqsl_download_.running ()) ui_->eqsl_file_status_label->setText (tr ("downloading..."));
  else
    {
      QFile f {data_dir.absoluteFilePath (eqsl_members::file_name)};
      QDate const version {f.open (QIODevice::ReadOnly) ? eqsl_members::version (f.readAll ()) : QDate {}};
      ui_->eqsl_file_status_label->setText (!f.exists () ? (eqsl_members_error_.isEmpty () ? tr ("not downloaded yet")
                                                            : tr ("not downloaded (%1) - tried again later").arg (eqsl_members_error_))
                                            : !version.isValid () ? tr ("version unknown")
                                            : eqsl_members_error_.isEmpty () ? tr ("%1, downloaded").arg (version.toString (Qt::ISODate))
                                            : tr ("%1, downloaded - the weekly update failed (%2), tried again later").arg (version.toString (Qt::ISODate)).arg (eqsl_members_error_));
    }

  /* (3.-199) CALL3.TXT: always the copy in the log directory - its version, "bundled with this release" when it is the
     bundled list's; the list of 2016-2017 has no version line. (3.-202) "downloaded" when a download brought that version,
     though it be the bundled list's too - the operator: "when I download the CALL3.TXT file it still says that it is the
     bundled version"; the other three rows say "downloaded" for a downloaded copy of the bundled version too */
  ui_->call3_download_push_button->setEnabled (!call3_download_.running ());
  if (call3_download_.running ())
    {
      ui_->call3_file_status_label->setText (tr ("downloading..."));
      return;
    }
  auto const head = [] (QString const& path) {QFile f {path}; return f.open (QIODevice::ReadOnly) ? f.read (4096) : QByteArray {};};
  QDate const in_use {call3_file::version (head (data_dir.absoluteFilePath (call3_file::file_name)))};
  QDate const bundled {call3_file::version (head (data_dir_.absoluteFilePath (call3_file::file_name)))};
  QDate downloaded;
  {
    SettingsGroup g {settings_, "Configuration"};
    downloaded = settings_->value (contest_profile::own_key (call3_file::downloaded_key)).toDate ();
  }
  ui_->call3_file_status_label->setText (!in_use.isValid () ? tr ("version unknown")
                                         : in_use == bundled && in_use != downloaded ? tr ("%1, bundled with this release").arg (in_use.toString (Qt::ISODate))
                                         : tr ("%1, downloaded").arg (in_use.toString (Qt::ISODate)));
}

void Configuration::impl::on_countryName_check_box_clicked(bool checked)
{
  ui_->countryPrefix_check_box->setChecked(checked && countryPrefix_);
  ui_->countryPrefix_check_box->setEnabled(checked);
  ui_->countryNameTranslated_check_box->setChecked(checked && countryNameTranslated_);
  ui_->countryNameTranslated_check_box->setEnabled(checked);
  ui_->usStates_check_box->setChecked(checked && usStatesPending_);   // CE3TSK
  ui_->usStates_check_box->setEnabled(checked);
}

void Configuration::impl::on_usStates_check_box_clicked (bool checked)   // CE3TSK 2026-10-02
{
  usStatesPending_ = checked;
}

void Configuration::impl::on_callNotif_check_box_clicked(bool checked)
{
  ui_->gridNotif_check_box->setChecked(checked && gridNotif_);
  ui_->gridNotif_check_box->setEnabled(checked);
}

void Configuration::impl::on_otherMessagesMarker_check_box_clicked(bool checked)
{
   if(checked) ui_->newPotential_check_box->setChecked(false);
}

void Configuration::impl::on_RR73_marker_check_box_clicked(bool checked)
{
   if(checked) ui_->pbCQmsg->setText(tr("CQ/73 in message"));
   else ui_->pbCQmsg->setText(tr("CQ in message"));
}

void Configuration::impl::on_redMarker_check_box_clicked(bool checked)
{
  ui_->blueMarker_check_box->setChecked(checked && blueMarker_);
  ui_->blueMarker_check_box->setEnabled(checked);
}

void Configuration::impl::on_ShowCQ_check_box_clicked(bool checked)
{
  if(checked) {
    ui_->ShowCQ73_check_box->setChecked(false);
    ui_->ShowCQRRR73_check_box->setChecked(false);
  }
}

void Configuration::impl::on_ShowCQRRR73_check_box_clicked(bool checked)
{
  if(checked) {
    ui_->ShowCQ_check_box->setChecked(false);
    ui_->ShowCQ73_check_box->setChecked(false);
  }
}

void Configuration::impl::on_ShowCQ73_check_box_clicked(bool checked)
{
  if(checked) {
    ui_->ShowCQ_check_box->setChecked(false);
    ui_->ShowCQRRR73_check_box->setChecked(false);
  }
}

void Configuration::impl::on_prompt_to_log_check_box_clicked(bool checked)
{
  if(checked) ui_->autolog_check_box->setChecked(false);
}

void Configuration::impl::on_autolog_check_box_clicked(bool checked)
{
  if(checked) ui_->prompt_to_log_check_box->setChecked(false);
}

void Configuration::impl::on_write_decoded_check_box_clicked(bool checked)
{
  if(checked) ui_->write_decoded_debug_check_box->setChecked(false);
}

void Configuration::impl::on_write_decoded_debug_check_box_clicked(bool checked)
{
  if(checked) ui_->write_decoded_check_box->setChecked(false);
}

/* CE3TSK 2026-09-30: "do not answer" means nothing without its mark, so it is greyed with it - its
   own value is kept, and is back when the mark is */
void Configuration::impl::on_phantomDecodeGridMark_check_box_toggled (bool checked)
{
  ui_->phantomDecodeGridNoAnswer_check_box->setEnabled (checked);
}

void Configuration::impl::on_phantomDecodeRoverMark_check_box_toggled (bool checked)
{
  ui_->phantomDecodeRoverNoAnswer_check_box->setEnabled (checked);
}

/* CE3TSK 2026-10-23 (swrguard.h): the SWR is read only with Output power - the halt is greyed without it; its own value is
   kept, and is back when Output power is (Output power unticked by the program for a rig without the reading greys it too) */
void Configuration::impl::on_output_power_check_box_toggled (bool checked)
{
  ui_->check_SWR_check_box->setEnabled (checked);
}

void Configuration::impl::on_txtColor_check_box_clicked(bool checked)
{
  next_txtColor_ = checked;
  if (next_txtColor_){
    ui_->labCQ->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labMyCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labStandardCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
    ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
  } else {
    ui_->labCQ->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labMyCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labStandardCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
    ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
    ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
    ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
  }
}

void Configuration::impl::on_workedColor_check_box_clicked(bool checked)
{
  next_workedColor_ = checked;
  if (next_txtColor_) {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  } else {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  }
}

void Configuration::impl::on_workedDontShow_check_box_clicked(bool checked)
{
  next_workedDontShow_ = checked;
}

void Configuration::impl::on_workedStriked_check_box_clicked(bool checked)
{
  next_workedStriked_ = checked;
  ui_->workedUnderlined_check_box->setChecked(!checked && workedUnderlined_);
  next_workedUnderlined_ = !checked && workedUnderlined_;   // CE3TSK 2026-10-03: the staged copy follows the box (review)
  ui_->workedUnderlined_check_box->setEnabled(!checked);
  if (next_txtColor_) {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  } else {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  }
}

void Configuration::impl::on_workedUnderlined_check_box_clicked(bool checked)
{
  next_workedUnderlined_ = checked;
  ui_->workedStriked_check_box->setChecked(!checked && workedStriked_);
  next_workedStriked_ = !checked && workedStriked_;   // CE3TSK 2026-10-03: the staged copy follows the box (review)
  ui_->workedStriked_check_box->setEnabled(!checked);
  if (next_txtColor_) {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  } else {
    if (next_workedColor_) {
      if (next_workedStriked_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else if (next_workedUnderlined_) {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    } else if (next_workedStriked_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else if (next_workedUnderlined_) {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    } else {
      ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
      ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
      ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
    }
  }
}

void Configuration::impl::on_newPotential_check_box_clicked(bool checked)
{
  next_newPotential_ = checked;
  refresh_samples ();   // CE3TSK 2026-10-03: every sample from the staged values (item 10)
  if(checked) ui_->otherMessagesMarker_check_box->setChecked(false);
}

/* CE3TSK 2026-10-04 (review item 9): a tier ticked or unticked, by a click or by the dialog - the three under it follow:
   ticked, each takes its own value (the operator's own set while a contest is being left, see own ()), unticked,
   each is unticked and greyed. What the seven tier slots did, one per tier. */
void Configuration::impl::cascade (Tier const& t, bool on)
{
  this->*t.self.next = on;
  for (auto const * o : {&t.band, &t.band_mode, &t.beep})
    {
      bool const value = on && (o->parked ? own (this->*o->live, o->parked) : this->*o->live);
      (ui_.data ()->*o->box)->setChecked (value);
      if (o->next) this->*o->next = value;
      (ui_.data ()->*o->box)->setEnabled (on);
    }
  refresh_samples ();   // CE3TSK 2026-10-03: every sample from the staged values (item 10)
  refresh_worked_options ();   // CE3TSK 2026-10-03: the worked options follow the tiers (item 10)
}

/* CE3TSK 2026-10-04 (review item 9): the operator's own set as the members hold it - what a contest parks on entry
   (accept) and what the dialog hands back when None is chosen in it (initialize_models) */
Configuration::impl::SpecialOpSettings Configuration::impl::own_settings () const
{
  SpecialOpSettings s;
  for (auto const& t : tiers)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
      if (o->parked) s.*o->parked = this->*o->live;
  s.autolog = autolog_;
  s.clearDX = clear_DX_;
  s.distanceInComments = distance_in_comments_;
  s.promptToLog = prompt_to_log_;
  s.logAsRTTY = log_as_RTTY_;
  s.reportInComments = report_in_comments_;
  s.usesched = usesched_;
  for (auto const& c : counters) {s.*c.parked_on = this->*c.on; s.*c.parked_value = this->*c.value;}
  return s;
}

/* CE3TSK 2026-10-04 (review): own_settings () the other way round - what leaving a contest hands back, here for one
   this build does not offer (read_settings) */
void Configuration::impl::set_own_settings (SpecialOpSettings const& s)
{
  for (auto const& t : tiers)
    for (auto const * o : {&t.self, &t.band, &t.band_mode, &t.beep})
      if (o->parked)
        {
          this->*o->live = s.*o->parked;
          if (o->next) this->*o->next = this->*o->live;
        }
  autolog_ = s.autolog;
  clear_DX_ = s.clearDX;
  distance_in_comments_ = s.distanceInComments;
  prompt_to_log_ = s.promptToLog;
  log_as_RTTY_ = s.logAsRTTY;
  report_in_comments_ = s.reportInComments;
  usesched_ = s.usesched;
  for (auto const& c : counters) {this->*c.on = s.*c.parked_on; this->*c.value = s.*c.parked_value;}
}

/* CE3TSK: while a contest owns the grid highlighting, show the settings it requires and
   stop the operator editing them. WW Digi scores the 2 character field once per band, so
   per band is forced on and per band-and-mode forced off: FT4 and FT8 count toward the same
   multiplier, and matching on mode as well would score the same field twice. */
void Configuration::impl::apply_special_op_lock (bool locked)
{
  if (locked) {
    /* setChecked() emits toggled, not clicked, so nothing would cascade and the next_ staging copies would keep their
       old values - they drive the colour previews and the worked-before boxes. So each tier goes through cascade (), as
       a click does, and then its children take what the contest forces (tiers[] says what, and why). */
    for (auto const& t : tiers)
      {
        bool const on = Forced::On == forced (t, t.self, next_specialOp_);
        (ui_.data ()->*t.self.box)->setChecked (on);
        cascade (t, on);
        for (auto const * o : {&t.band, &t.band_mode, &t.beep})
          if (Forced::Free != o->contest)
            {
              bool const value = Forced::On == forced (t, *o, next_specialOp_);
              (ui_.data ()->*o->box)->setChecked (value);
              if (o->next) this->*o->next = value;
            }
      }
    refresh_samples ();   // CE3TSK 2026-10-03: the samples follow the forced values (item 10)
    /* the logging settings a contest dictates. autolog and prompt_to_log are already
       mutually exclusive in this dialog, so both are set explicitly rather than relying on
       one slot to clear the other - setChecked() would not fire it anyway. */
    ui_->autolog_check_box->setChecked (true);
    ui_->clear_DX_check_box->setChecked (true);
    ui_->distance_in_comments_check_box->setChecked (true);
    ui_->prompt_to_log_check_box->setChecked (false);
    ui_->log_as_RTTY_check_box->setChecked (false);
    ui_->report_in_comments_check_box->setChecked (false);
    ui_->UseSched_check_box->setChecked (false);
    for (auto const& c : counters)   // CE3TSK 2026-11-04 (TODO.md 3.-232)
      {
        (ui_.data ()->*c.box)->setChecked (true);
        (ui_.data ()->*c.number)->setValue (c.contest_value);
      }
  }
  /* the tiers: locked by a contest, their children greyed under a tier that is off - as stock JTDX already tied them;
     a beep follows its tier alone, contest or not, so the grid and call beeps stay the operator's. CE3TSK 2026-10-03:
     a Cancel (initialize_models comes through here) had left the beeps greyed under a ticked tier. */
  for (auto const& t : tiers)
    {
      auto * const self = ui_.data ()->*t.self.box;
      self->setEnabled (!locked);
      for (auto const * o : {&t.band, &t.band_mode}) (ui_.data ()->*o->box)->setEnabled (!locked && self->isChecked ());
      (ui_.data ()->*t.beep.box)->setEnabled (self->isChecked ());
    }
  ui_->autolog_check_box->setEnabled (!locked);
  ui_->clear_DX_check_box->setEnabled (!locked);
  ui_->distance_in_comments_check_box->setEnabled (!locked);
  ui_->prompt_to_log_check_box->setEnabled (!locked);
  ui_->log_as_RTTY_check_box->setEnabled (!locked);
  ui_->report_in_comments_check_box->setEnabled (!locked);
  /* CE3TSK: the scheduler's master switch. Its own combo boxes stay on the everyday
     frequency list, so it must not run while a contest is using a different one. */
  ui_->UseSched_check_box->setEnabled (!locked);
  /* CE3TSK 2026-11-04 (TODO.md 3.-233): whose colours the tab shows, by the name on its radio button */
  ui_->labContestColors->setVisible (locked);
  if (locked) ui_->labContestColors->setText (contest_colors_note_.arg (contest_radio (next_specialOp_)->text ().remove ('&')));
  for (auto const& c : counters)   // CE3TSK 2026-11-04 (TODO.md 3.-232)
    {
      (ui_.data ()->*c.box)->setEnabled (!locked);
      (ui_.data ()->*c.number)->setEnabled (!locked);
    }
  /* CE3TSK: the contest frequency table is the opposite way round from everything else in
     this function - it is FOR the contest, so it is editable while one is selected and
     greyed otherwise. Disabling the group box also blocks the context menu actions. */
  ui_->gbContestFrequencies->setEnabled (locked);
  /* CE3TSK: mark the Contest tab's title while a contest is selected, so the dialog says so
     at a glance from any tab. Qt has no per-tab background or font - tabs are not widgets -
     but text color and icon are stock per-tab properties, so both are used: the title in
     green plus a green dot. An invalid QColor and an empty QIcon reset to normal. */
  {
    int const tab = settings_fit::page_index (ui_->configuration_tabs, ui_->special_op_tab);
    auto * bar = ui_->configuration_tabs->tabBar ();
    /* darker green for the text than the dot, for contrast against a light tab bar */
    bar->setTabTextColor (tab, locked ? QColor {0, 64, 0} : QColor {});
    if (locked)
      {
        QPixmap dot {12, 12};
        dot.fill (Qt::transparent);
        QPainter painter {&dot};
        painter.setRenderHint (QPainter::Antialiasing);
        painter.setBrush (QColor {0, 170, 0});
        painter.setPen (Qt::NoPen);
        painter.drawEllipse (1, 1, 10, 10);
        ui_->configuration_tabs->setTabIcon (tab, QIcon {dot});
      }
    else ui_->configuration_tabs->setTabIcon (tab, QIcon {});
  }
  /* and the everyday Working Frequencies table the other way round: while a contest is
     using its own list, edits to the everyday one would silently take effect only after the
     contest - greying says so. The table view alone, not its group box: the Frequency
     Calibration spin boxes are nested inside that box and are rig properties a contest has
     no claim on. A disabled view also receives no right click, so the context menu actions
     are blocked with it. */
  ui_->frequencies_table_view->setEnabled (!locked);
}

/* CE3TSK 2026-10-03: see the declarations (review item 10) */
bool Configuration::impl::any_tier_staged () const
{
  for (auto const& t : tiers) if (this->*t.self.next) return true;   // CE3TSK 2026-10-04 (review item 9)
  return false;
}

void Configuration::impl::refresh_worked_options ()
{
  bool const any = any_tier_staged ();
  ui_->workedColor_check_box->setChecked (any && next_workedColor_);
  ui_->workedColor_check_box->setEnabled (any);
  ui_->workedStriked_check_box->setChecked (any && !next_workedUnderlined_ && next_workedStriked_);
  ui_->workedStriked_check_box->setEnabled (any && !next_workedUnderlined_);
  ui_->workedUnderlined_check_box->setChecked (any && !next_workedStriked_ && next_workedUnderlined_);
  ui_->workedUnderlined_check_box->setEnabled (any && !next_workedStriked_);
  ui_->workedDontShow_check_box->setChecked (any && next_workedDontShow_);
  ui_->workedDontShow_check_box->setEnabled (any);
  ui_->labWorkedCall->setVisible (any);
  ui_->labWorkedMcCall->setVisible (any);
  ui_->labWorkedScCall->setVisible (any && next_newPotential_);
}

void Configuration::impl::refresh_samples ()
{
  for (auto const& t : tiers)   // CE3TSK 2026-10-04 (review item 9): the labels are in the tier table
    {
      bool const on = this->*t.self.next;
      auto const label = [&] (int i) {return ui_.data ()->*t.samples[i];};
      show_samples (label (0), label (1), label (2), on);
      show_samples (label (3), label (4), label (5), on && (this->*t.band.next || this->*t.band_mode.next));
    }
  ui_->labStandardCall->setVisible (next_newPotential_);
  ui_->labWorkedScCall->setVisible (any_tier_staged () && next_newPotential_);
  // CE3TSK 2026-11-21 (TODO.md 3.-280): the colour of a LoTW user worked but not LoTW-confirmed, while the box counts them
  show_samples (ui_->labUnconfirmed, ui_->labMcUnconfirmed, ui_->labScUnconfirmed, ui_->count_unconfirmed_check_box->isChecked ());
  show_samples (ui_->labConfirmed, ui_->labMcConfirmed, ui_->labScConfirmed, ui_->highlight_confirmed_check_box->isChecked ());
}

void Configuration::impl::show_samples (QLabel * main, QLabel * mc, QLabel * sc, bool on)
{
  main->setVisible (on);
  mc->setVisible (on);
  sc->setVisible (on && next_newPotential_);
}

/* CE3TSK: radio buttons are exclusive, so only the newly checked one needs to act */
void Configuration::impl::on_rbSpecialOpNone_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::NONE;
  show_colors_of (next_specialOp_);   // CE3TSK 2026-11-04 (TODO.md 3.-233)
  /* Hand the operator's own choice back straight away so the dialog previews what OK does,
     through cascade () so the staging copies and preview labels follow. Restored from the
     dialog entry triple, not from saved*_: the latter only becomes valid once a contest has
     been committed, so selecting one and going back inside a single dialog session would
     otherwise leave the forced values on display. */
  ui_->autolog_check_box->setChecked (dlgEntrySpecialOp_.autolog);
  ui_->clear_DX_check_box->setChecked (dlgEntrySpecialOp_.clearDX);
  ui_->distance_in_comments_check_box->setChecked (dlgEntrySpecialOp_.distanceInComments);
  ui_->prompt_to_log_check_box->setChecked (dlgEntrySpecialOp_.promptToLog);
  ui_->log_as_RTTY_check_box->setChecked (dlgEntrySpecialOp_.logAsRTTY);
  ui_->report_in_comments_check_box->setChecked (dlgEntrySpecialOp_.reportInComments);
  ui_->UseSched_check_box->setChecked (dlgEntrySpecialOp_.usesched);
  for (auto const& c : counters)   // CE3TSK 2026-11-04 (TODO.md 3.-232)
    {
      (ui_.data ()->*c.box)->setChecked (dlgEntrySpecialOp_.*c.parked_on);
      (ui_.data ()->*c.number)->setValue (dlgEntrySpecialOp_.*c.parked_value);
    }
  /* CE3TSK: the tiers, each through cascade () as a click does, then its children and beep explicitly from this same
     set. The cascade already gives them the operator's own values - the members while no contest is committed, this set
     while a committed one is being left (leaving_contest) - so the explicit part matters only for a profile with a
     parked set but no contest, where this set is the parked one and the members are not (test_interlock and
     test_tiergolden pin it). The grid and call beeps are not parked: the cascade gives them their own value. */
  for (auto const& t : tiers)
    {
      bool const on = dlgEntrySpecialOp_.*t.self.parked;
      (ui_.data ()->*t.self.box)->setChecked (on);
      cascade (t, on);
      for (auto const * o : {&t.band, &t.band_mode, &t.beep})
        if (o->parked)
          {
            (ui_.data ()->*o->box)->setChecked (on && dlgEntrySpecialOp_.*o->parked);
            if (o->next) this->*o->next = on && dlgEntrySpecialOp_.*o->parked;
          }
    }
  refresh_samples ();   // CE3TSK 2026-10-03: every tier's samples from the values handed back (item 10)
  apply_special_op_lock (false);
}

void Configuration::impl::on_rbSpecialOpWWDigi_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::WW_DIGI;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);   // CE3TSK 2026-11-04 (TODO.md 3.-233)
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpARRLDigi_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::ARRL_DIGI;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);   // CE3TSK 2026-11-04 (TODO.md 3.-233)
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpYBDXPI_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::YBDXPI;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);   // CE3TSK 2026-11-04 (TODO.md 3.-233)
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpFTChallenge_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::FT_CHALLENGE;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpFT4FieldDay_toggled(bool checked)   // CE3TSK 2026-12-15 (TODO.md 3.-392)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::FT4_FIELD_DAY;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpFT8160m_toggled(bool checked)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::FT8_160M;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);
  apply_special_op_lock (true);
}

void Configuration::impl::on_rbSpecialOpDMCFT8_toggled(bool checked)   // CE3TSK 2026-12-29 (TODO.md 3.-445)
{
  if (!checked) return;
  next_specialOp_ = SpecialOperatingActivity::DMC_FT8;
  show_contest_frequencies (next_specialOp_);
  show_colors_of (next_specialOp_);
  apply_special_op_lock (true);
}

/* CE3TSK 2026-11-04 (TODO.md 3.-227): the dialog's table shows the list of the contest chosen in it; the one it showed stays staged */
void Configuration::impl::show_contest_frequencies (SpecialOperatingActivity activity)
{
  /* (TODO.md 3.-232) the modes the Insert dialog and the table's mode column offer follow the contest too: before the return below,
     the radio button coming back to the contest already shown */
  contest_modes_.setFilterRegularExpression (QRegularExpression {contest_rules_of (activity).ft8Only ? "^FT8$" : contest_rules_of (activity).ft4Only ? "^FT4$" : "^(FT8|FT4)$"});
  if (activity == next_contest_shown_) return;
  next_contest_lists_[int (next_contest_shown_)] = next_contest_frequencies_.frequency_list ();
  next_contest_shown_ = activity;
  next_contest_frequencies_.frequency_list (next_contest_lists_.value (int (activity)));
  ui_->contest_frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
}

void Configuration::impl::on_pbCQmsg_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()), this, "CQ Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_CQ_dark_ = new_color; else next_color_CQ_ = new_color;
      if (next_txtColor_) {
        ui_->labCQ->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          } else {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        } else {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        }
      } else {      
        ui_->labCQ->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          } else {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        } else {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        }
      }
    }
}

void Configuration::impl::on_pbMyCall_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()), this, "My Call Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_MyCall_dark_ = new_color; else next_color_MyCall_ = new_color;
      if (next_txtColor_) {
        ui_->labMyCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          } else {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        } else {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        }
      } else {      
        ui_->labMyCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          } else {
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        } else {
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        }
      }
    }
}

void Configuration::impl::on_pbStandardCall_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()), this, "Standard Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_StandardCall_dark_ = new_color; else next_color_StandardCall_ = new_color;
      if (next_txtColor_) {
        ui_->labStandardCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        }
      } else {
        ui_->labStandardCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name(),Radio::convert_dark("#ffffff",useDarkStyle_)));
        ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else {
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else {
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        }
      }
    }
}

void Configuration::impl::on_pbTxMsg_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_TxMsg_dark_.name() : next_color_TxMsg_.name()), this, "Tx Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_TxMsg_dark_ = new_color; else next_color_TxMsg_ = new_color;
      ui_->labTx->setStyleSheet(QString("background: %1").arg(useDarkStyle_? next_color_TxMsg_dark_.name() : next_color_TxMsg_.name()));
    }
}

/* CE3TSK 2026-09-29: the notification colours and the style go to JTDX_contest's own keys only,
   never to the shared ones stock JTDX reads (contestprofile.h). RecommendedColorsOffered stays in
   the file, true, for an older JTDX_contest started on this profile: it would otherwise offer its
   colours again, and that offer wrote the shared keys. Runs inside the Configuration group. */
void Configuration::impl::write_own_colors ()
{
  /* CE3TSK 2026-11-04 (TODO.md 3.-233): the everyday set, whichever is in use. On the first start read_settings comes here before the
     sets exist: the members are that set. */
  ColorSet const everyday = color_sets_.value (int (SpecialOperatingActivity::NONE), live_colors ());
  int slot = 0;
  for (auto const& c : color_slots) settings_->setValue (contest_profile::own_key (c.key), everyday.value (slot++));
  settings_->setValue (contest_profile::own_key ("UseDarkStyle"), useDarkStyle_);
  settings_->setValue ("RecommendedColorsOffered", true);
}

void Configuration::set_dark_style (bool dark)
{
  if (dark == m_->useDarkStyle_) return;
  m_->useDarkStyle_ = dark;
  m_->ui_->useDarkStyle_check_box->setChecked (dark);
  m_->set_application_font (m_->font_);                  // reloads the style sheet, may refuse
  m_->write_settings ();
}

void Configuration::fit_widget_size_limits ()
{
  m_->fit_size_limits ();
}

/* CE3TSK: restore the recommended colors - both styles at once, so switching the style
   later finds a sane palette too. The swatches are repainted by handing the existing
   text-color handler the current state, which redraws every one of them. */
/* CE3TSK 2026-11-04 (TODO.md 3.-233): see ColorSet */
Configuration::impl::ColorSet Configuration::impl::live_colors () const
{
  ColorSet set;
  for (auto const& c : color_slots) set << this->*(c.live);
  return set;
}

Configuration::impl::ColorSet Configuration::impl::staged_colors () const
{
  ColorSet set;
  for (auto const& c : color_slots) set << this->*(c.next);
  return set;
}

void Configuration::impl::stage_colors (ColorSet const& set)
{
  int slot = 0;
  for (auto const& c : color_slots) this->*(c.next) = set.value (slot++);
}

void Configuration::impl::read_contest_colors ()
{
  color_sets_[int (SpecialOperatingActivity::NONE)] = live_colors ();   // what read_settings has just read
  for (auto const activity : contests_offered ())
    {
      ColorSet set;
      for (auto const& c : color_slots)
        {
          QColor const stored {settings_->value (contest_color_key (activity, c.key)).toString ()};
          set << (stored.isValid () ? stored : QColor {recommended_color (c.key)});
        }
      color_sets_[int (activity)] = set;
    }
  ColorSet const in_use = color_sets_.value (int (specialOp_));
  int slot = 0;
  for (auto const& c : color_slots) this->*(c.live) = this->*(c.next) = in_use.value (slot++);
}

void Configuration::impl::write_contest_colors ()
{
  for (auto const activity : contests_offered ())
    {
      ColorSet const set = color_sets_.value (int (activity));
      int slot = 0;
      for (auto const& c : color_slots)
        {
          QColor const color = set.value (slot++);
          QString const key = contest_color_key (activity, c.key);
          if (color.isValid () && color != QColor {recommended_color (c.key)}) settings_->setValue (key, color);
          else settings_->remove (key);
        }
    }
}

/* the Notifications tab shows the set of the activity chosen in the dialog; the one it showed stays staged */
void Configuration::impl::show_colors_of (SpecialOperatingActivity activity)
{
  if (activity == next_colors_shown_) return;
  next_color_sets_[int (next_colors_shown_)] = staged_colors ();
  next_colors_shown_ = activity;
  stage_colors (next_color_sets_.value (int (activity)));
  on_txtColor_check_box_clicked (next_txtColor_);       // the previews, as the Recommended colors button repaints them
  on_workedColor_check_box_clicked (next_workedColor_);
  ui_->labTx->setStyleSheet (QString ("background: %1").arg (useDarkStyle_ ? next_color_TxMsg_dark_.name () : next_color_TxMsg_.name ()));
}

void Configuration::impl::on_pbDefaultColors_clicked()
{
  next_color_CQ_ = QColor {recommended_color ("colorCQ")};
  next_color_CQ_dark_ = QColor {recommended_color ("colorCQ_dark")};
  next_color_MyCall_ = QColor {recommended_color ("colorMyCall")};
  next_color_MyCall_dark_ = QColor {recommended_color ("colorMyCall_dark")};
  next_color_StandardCall_ = QColor {recommended_color ("colorStandardCall")};
  next_color_StandardCall_dark_ = QColor {recommended_color ("colorStandardCall_dark")};
  next_color_TxMsg_ = QColor {recommended_color ("colorTxMsg")};
  next_color_TxMsg_dark_ = QColor {recommended_color ("colorTxMsg_dark")};
  next_color_WorkedCall_ = QColor {recommended_color ("colorWorkedCall")};
  next_color_WorkedCall_dark_ = QColor {recommended_color ("colorWorkedCall_dark")};
  next_color_NewCQZ_ = QColor {recommended_color ("colorNewCQZ")};
  next_color_NewCQZ_dark_ = QColor {recommended_color ("colorNewCQZ_dark")};
  next_color_NewCQZBand_ = QColor {recommended_color ("colorNewCQZBand")};
  next_color_NewCQZBand_dark_ = QColor {recommended_color ("colorNewCQZBand_dark")};
  next_color_NewITUZ_ = QColor {recommended_color ("colorNewITUZ")};
  next_color_NewITUZ_dark_ = QColor {recommended_color ("colorNewITUZ_dark")};
  next_color_NewITUZBand_ = QColor {recommended_color ("colorNewITUZBand")};
  next_color_NewITUZBand_dark_ = QColor {recommended_color ("colorNewITUZBand_dark")};
  next_color_NewDXCC_ = QColor {recommended_color ("colorNewDXCC")};
  next_color_NewState_ = QColor {recommended_color ("colorNewState")};
  next_color_NewDXCC_dark_ = QColor {recommended_color ("colorNewDXCC_dark")};
  next_color_NewState_dark_ = QColor {recommended_color ("colorNewState_dark")};
  next_color_NewDXCCBand_ = QColor {recommended_color ("colorNewDXCCBand")};
  next_color_NewStateBand_ = QColor {recommended_color ("colorNewStateBand")};
  next_color_NewDXCCBand_dark_ = QColor {recommended_color ("colorNewDXCCBand_dark")};
  next_color_NewStateBand_dark_ = QColor {recommended_color ("colorNewStateBand_dark")};
  next_color_NewGrid_ = QColor {recommended_color ("colorNewGrid")};
  next_color_NewGrid_dark_ = QColor {recommended_color ("colorNewGrid_dark")};
  next_color_NewGridBand_ = QColor {recommended_color ("colorNewGridBand")};
  next_color_NewGridBand_dark_ = QColor {recommended_color ("colorNewGridBand_dark")};
  next_color_NewPx_ = QColor {recommended_color ("colorNewPx")};
  next_color_NewPx_dark_ = QColor {recommended_color ("colorNewPx_dark")};
  next_color_NewPxBand_ = QColor {recommended_color ("colorNewPxBand")};
  next_color_NewPxBand_dark_ = QColor {recommended_color ("colorNewPxBand_dark")};
  next_color_NewCall_ = QColor {recommended_color ("colorNewCall")};
  next_color_Unconfirmed_ = QColor {recommended_color ("colorUnconfirmed")};
  next_color_Confirmed_ = QColor {recommended_color ("colorConfirmed")};
  next_color_NewCall_dark_ = QColor {recommended_color ("colorNewCall_dark")};
  next_color_Unconfirmed_dark_ = QColor {recommended_color ("colorUnconfirmed_dark")};
  next_color_Confirmed_dark_ = QColor {recommended_color ("colorConfirmed_dark")};
  next_color_NewCallBand_ = QColor {recommended_color ("colorNewCallBand")};
  next_color_NewCallBand_dark_ = QColor {recommended_color ("colorNewCallBand_dark")};
  on_txtColor_check_box_clicked (next_txtColor_);
  on_workedColor_check_box_clicked (next_workedColor_);
}

void Configuration::impl::on_pbNewCQZ_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name()), this, "New CQZ Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewCQZ_dark_ = new_color; else next_color_NewCQZ_ = new_color;
      if (next_txtColor_) {
        ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCQZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZ_dark_.name() : next_color_NewCQZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewCQZBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name()), this, "New CQZ on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewCQZBand_dark_ = new_color; else next_color_NewCQZBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCQZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCQZBand_dark_.name() : next_color_NewCQZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewITUZ_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name()), this, "New ITUZ Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewITUZ_dark_ = new_color; else next_color_NewITUZ_ = new_color;
      if (next_txtColor_) {
        ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScITUZ->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZ_dark_.name() : next_color_NewITUZ_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewITUZBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name()), this, "New ITUZ on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewITUZBand_dark_ = new_color; else next_color_NewITUZBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScITUZBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewITUZBand_dark_.name() : next_color_NewITUZBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewDXCC_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name()), this, "New DXCC Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewDXCC_dark_ = new_color; else next_color_NewDXCC_ = new_color;
      if (next_txtColor_) {
        ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScDXCC->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCC_dark_.name() : next_color_NewDXCC_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewState_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name()), this, "New US State Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewState_dark_ = new_color; else next_color_NewState_ = new_color;
      if (next_txtColor_) {
        ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScState->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewState_dark_.name() : next_color_NewState_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewDXCCBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name()), this, "New DXCC on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewDXCCBand_dark_ = new_color; else next_color_NewDXCCBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScDXCCBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewDXCCBand_dark_.name() : next_color_NewDXCCBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewStateBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name()), this, "New US State on Band Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewStateBand_dark_ = new_color; else next_color_NewStateBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScStateBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewStateBand_dark_.name() : next_color_NewStateBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewGrid_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name()), this, "New Grid Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewGrid_dark_ = new_color; else next_color_NewGrid_ = new_color;
      if (next_txtColor_) {
        ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScGrid->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGrid_dark_.name() : next_color_NewGrid_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewGridBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name()), this, "New Grid on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewGridBand_dark_ = new_color; else next_color_NewGridBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScGridBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewGridBand_dark_.name() : next_color_NewGridBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewPx_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name()), this, "New Prefix Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewPx_dark_ = new_color; else next_color_NewPx_ = new_color;
      if (next_txtColor_) {
        ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScPx->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPx_dark_.name() : next_color_NewPx_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewPxBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name()), this, "New Prefix on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewPxBand_dark_ = new_color; else next_color_NewPxBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScPxBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewPxBand_dark_.name() : next_color_NewPxBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

/* CE3TSK 2026-11-21 (TODO.md 3.-280): a LoTW user worked but not LoTW-confirmed, as on_pbNewCall_clicked */
void Configuration::impl::on_pbUnconfirmed_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name()), this, "Worked, not LoTW-Confirmed Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_Unconfirmed_dark_ = new_color; else next_color_Unconfirmed_ = new_color;
      if (next_txtColor_) {
        ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labMcUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labScUnconfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Unconfirmed_dark_.name() : next_color_Unconfirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbConfirmed_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name()), this, "Worked, LoTW-Confirmed Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_Confirmed_dark_ = new_color; else next_color_Confirmed_ = new_color;
      if (next_txtColor_) {
        ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labMcConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labScConfirmed->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_Confirmed_dark_.name() : next_color_Confirmed_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewCall_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name()), this, "New Call Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewCall_dark_ = new_color; else next_color_NewCall_ = new_color;
      if (next_txtColor_) {
        ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCall->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCall_dark_.name() : next_color_NewCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbNewCallBand_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name()), this, "New Call on Band/Mode Messages Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_NewCallBand_dark_ = new_color; else next_color_NewCallBand_ = new_color;
      if (next_txtColor_) {
        ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %2;color: %1").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      } else {
        ui_->labNewCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
        ui_->labNewMcCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
        ui_->labNewScCallBand->setStyleSheet(QString("font-weight: bold;background: %1;color: %2").arg(useDarkStyle_? next_color_NewCallBand_dark_.name() : next_color_NewCallBand_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
      }
    }
}

void Configuration::impl::on_pbWorkedCall_clicked()
{
  auto new_color = QColorDialog::getColor(QColor(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name()), this, "Worked Call Color");
  if (new_color.isValid ())
    {
      if (useDarkStyle_) next_color_WorkedCall_dark_ = new_color; else next_color_WorkedCall_ = new_color;
      if (next_txtColor_) {
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else {
            ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else {
          ui_->labWorkedCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %2;color: %1").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        }
      } else {
        if (next_workedColor_) {
          if (next_workedStriked_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else if (next_workedUnderlined_) {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          } else {
            ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
            ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
            ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(useDarkStyle_? next_color_WorkedCall_dark_.name() : next_color_WorkedCall_.name(),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
          }
        } else if (next_workedStriked_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: line-through").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else if (next_workedUnderlined_) {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2;text-decoration: underline").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        } else {
          ui_->labWorkedCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_CQ_dark_.name() : next_color_CQ_.name()));
          ui_->labWorkedMcCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_MyCall_dark_.name() : next_color_MyCall_.name()));
          ui_->labWorkedScCall->setStyleSheet(QString("background: %1;color: %2").arg(Radio::convert_dark("#ffffff",useDarkStyle_),useDarkStyle_? next_color_StandardCall_dark_.name() : next_color_StandardCall_.name()));
        }
      }
    }
}

void Configuration::impl::on_decoded_text_font_push_button_clicked ()
{
  next_decoded_text_font_ = QFontDialog::getFont (0, decoded_text_font_ , this
                                                  , tr ("JTDX Decoded Text Font Chooser")
                                                  , QFontDialog::MonospacedFonts
                                                  );
}

void Configuration::impl::on_PTT_port_combo_box_activated (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_port_combo_box_activated (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_serial_baud_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_handshake_button_group_buttonClicked (int /* id */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_rig_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
  if(ui_->rig_combo_box->currentText().startsWith("OmniRig") || ui_->rig_combo_box->currentText().startsWith("DX Lab") ||
     ui_->rig_combo_box->currentText().startsWith("Ham Radio") || ui_->rig_combo_box->currentText().startsWith("Kenwood TS-480") ||
     ui_->rig_combo_box->currentText().startsWith("Kenwood TS-850") ||
     ui_->rig_combo_box->currentText().startsWith("Kenwood TS-870")) {
     ui_->rig_power_check_box->setChecked (false); ui_->rig_power_check_box->setEnabled (false);
     ui_->rig_power_off_check_box->setChecked (false); ui_->rig_power_off_check_box->setEnabled (false);
     ui_->S_meter_check_box->setChecked (false); ui_->S_meter_check_box->setEnabled (false);
     ui_->output_power_check_box->setChecked (false); ui_->output_power_check_box->setEnabled (false);
  }
}

void Configuration::impl::on_CAT_data_bits_button_group_buttonClicked (int /* id */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_stop_bits_button_group_buttonClicked (int /* id */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_CAT_poll_interval_spin_box_valueChanged (int /* value */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_split_mode_button_group_buttonClicked (int /* id */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_test_CAT_push_button_clicked ()
{
  if (!validate ())
    {
      return;
    }

  ui_->test_CAT_push_button->setStyleSheet ({});
  if (open_rig (true))
    {
      //Q_EMIT sync (true);
    }

  set_rig_invariants ();
}

void Configuration::impl::on_test_PTT_push_button_clicked (bool checked)
{
  ui_->test_PTT_push_button->setChecked (!checked); // let status
                                                    // update check us
  if (!validate ())
    {
      return;
    }

  if (open_rig ())
    {
      Q_EMIT self_->transceiver_ptt (checked);
    }
}

void Configuration::impl::on_force_DTR_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_force_RTS_combo_box_currentIndexChanged (int /* index */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_PTT_method_button_group_buttonClicked (int /* id */)
{
  set_rig_invariants ();
}

void Configuration::impl::on_callsign_line_edit_textChanged ()
{
  auto pos = ui_->callsign_line_edit->cursorPosition (); ui_->callsign_line_edit->setText (ui_->callsign_line_edit->text ().toUpper ());
  ui_->callsign_line_edit->setCursorPosition (pos);
  refresh_own_marks ();   // CE3TSK 2026-10-04: red while in doubt, as it is typed
}

void Configuration::impl::on_callsign_line_edit_editingFinished ()   // CE3TSK 2026-10-04
{
  refresh_own_marks ();
}

void Configuration::impl::on_grid_line_edit_textChanged ()
{
  auto pos = ui_->grid_line_edit->cursorPosition (); auto text = ui_->grid_line_edit->text ();
  ui_->grid_line_edit->setText (text.left (4).toUpper () + text.mid (4).toLower ()); ui_->grid_line_edit->setCursorPosition (pos);
  refresh_own_marks ();   // CE3TSK 2026-10-04: red while in doubt, as it is typed
}
void Configuration::impl::on_grid_line_edit_editingFinished ()
{
  /* CE3TSK 2026-10-04: a grid of one to three characters no longer pops a box and empties the field on leaving it - the
     box stays red while it is not a whole locator, and OK will not save it (own_station_confirmed). A stray odd
     character is still dropped, as before (up to 10 characters again since 2026-10-14). */
  auto text = ui_->grid_line_edit->text (); auto grid_size = text.length();
  if (grid_size == 9 ||  grid_size == 7 ||  grid_size == 5) ui_->grid_line_edit->setText (text.left(grid_size - 1));
  refresh_own_marks ();   // CE3TSK 2026-10-04
}
void Configuration::impl::on_content_line_edit_textChanged (QString const& text)
{
  auto pos = ui_->content_line_edit->cursorPosition (); ui_->content_line_edit->setText(text.toUpper ()); ui_->content_line_edit->setCursorPosition (pos);
  if(text.isEmpty ()) ui_->enableContent_check_box->setChecked(false);
  ui_->enableContent_check_box->setEnabled(!text.isEmpty ());
}

void Configuration::impl::on_countries_line_edit_textChanged (QString const& text)
{
  auto pos = ui_->countries_line_edit->cursorPosition (); ui_->countries_line_edit->setText(text.toUpper ()); ui_->countries_line_edit->setCursorPosition (pos);
  ui_->enableCountryFilter_check_box->setChecked(!text.isEmpty ());
  ui_->enableCountryFilter_check_box->setEnabled(!text.isEmpty ());
}

void Configuration::impl::on_callsigns_line_edit_textChanged (QString const& text)
{
  auto pos = ui_->callsigns_line_edit->cursorPosition (); ui_->callsigns_line_edit->setText(text.toUpper ()); ui_->callsigns_line_edit->setCursorPosition (pos);
  ui_->enableCallsignFilter_check_box->setChecked(!text.isEmpty ());
  ui_->enableCallsignFilter_check_box->setEnabled(!text.isEmpty ());
}

void Configuration::impl::on_refresh_push_button_clicked ()
{
  //
  // load combo boxes with audio setup choices
  //
  default_audio_input_device_selected_ = load_audio_devices (QAudio::AudioInput, ui_->sound_input_combo_box, &audio_input_device_);
  default_audio_output_device_selected_ = load_audio_devices (QAudio::AudioOutput, ui_->sound_output_combo_box, &audio_output_device_);

  update_audio_channels (ui_->sound_input_combo_box, ui_->sound_input_combo_box->currentIndex (), ui_->sound_input_channel_combo_box, false);
  update_audio_channels (ui_->sound_output_combo_box, ui_->sound_output_combo_box->currentIndex (), ui_->sound_output_channel_combo_box, true);

  ui_->sound_input_channel_combo_box->setCurrentIndex (audio_input_channel_);
  ui_->sound_output_channel_combo_box->setCurrentIndex (audio_output_channel_);

  restart_sound_input_device_ = false;
  restart_sound_output_device_ = false;
  restart_tci_device_ = false;
}

void Configuration::impl::on_tci_audio_check_box_clicked(bool checked)
{
  tci_audio_ = checked;
}

void Configuration::impl::on_sound_input_combo_box_currentTextChanged (QString const& text)
{
  default_audio_input_device_selected_ = QAudioDeviceInfo::defaultInputDevice ().deviceName () == text;
}

void Configuration::impl::on_sound_output_combo_box_currentTextChanged (QString const& text)
{
  default_audio_output_device_selected_ = QAudioDeviceInfo::defaultOutputDevice ().deviceName () == text;
}

void Configuration::impl::on_hhComboBox_1_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->mmComboBox_1->setEnabled(true);
     ui_->mmComboBox_1->setCurrentText (sched_mm_1_);
  } else {
     ui_->mmComboBox_1->setEnabled(false);
     ui_->mmComboBox_1->setCurrentIndex(0);
     sched_mm_1_="";
  }
//  printf("hh1 changed %d\n",index);
}

void Configuration::impl::on_mmComboBox_1_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->bandComboBox_1->setEnabled(true);
     ui_->bandComboBox_1->setCurrentText (sched_band_1_);
  } else {
     ui_->bandComboBox_1->setEnabled(false);
     ui_->bandComboBox_1->setCurrentIndex(-1);
     sched_band_1_="";
  }
//  printf("mm1 changed %d\n",index);
}

void Configuration::impl::on_bandComboBox_1_currentTextChanged(QString const& text)
{
  if (!text.isEmpty ()){
      ui_->bandComboBox_1->setCurrentText(text);
      ui_->hhComboBox_2->setEnabled(true);
      ui_->hhComboBox_2->setCurrentText (sched_hh_2_);
      /* CE3TSK: not while a contest holds the scheduler down - this slot fires whenever the
         first scheduler band changes, so without the guard editing a row hands it back. */
      if (specialOp_ == SpecialOperatingActivity::NONE) {
        ui_->UseSched_check_box->setEnabled(true);
        ui_->UseSched_check_box->setChecked (usesched_);
      }
      if (text.right(4) == "JT65") {
        ui_->band_mix_check_box_1->setEnabled(true);
        ui_->band_mix_check_box_1->setChecked (sched_mix_1_);
      } else {
        ui_->band_mix_check_box_1->setEnabled(false);
        ui_->band_mix_check_box_1->setChecked (false);
      }
  } else if (ui_->bandComboBox_1->isEnabled()) {
      ui_->bandComboBox_1->setCurrentText(sched_band_1_);
      if (!sched_band_1_.isEmpty ()){
        ui_->hhComboBox_2->setEnabled(true);
        ui_->hhComboBox_2->setCurrentText (sched_hh_2_);
        /* CE3TSK: not while a contest holds the scheduler down */
        if (specialOp_ == SpecialOperatingActivity::NONE) {
          ui_->UseSched_check_box->setEnabled(true);
          ui_->UseSched_check_box->setChecked (usesched_);
        }
        if (sched_band_1_.right(4) == "JT65") {
          ui_->band_mix_check_box_1->setEnabled(true);
          ui_->band_mix_check_box_1->setChecked (sched_mix_1_);
        } else {
          ui_->band_mix_check_box_1->setEnabled(false);
          ui_->band_mix_check_box_1->setChecked (false);
        }
      } else {
        ui_->hhComboBox_2->setEnabled(false);
        ui_->hhComboBox_2->setCurrentIndex(0);
        sched_hh_2_="";
        ui_->UseSched_check_box->setEnabled(false);
        ui_->UseSched_check_box->setChecked (false);
        ui_->band_mix_check_box_1->setEnabled(false);
        ui_->band_mix_check_box_1->setChecked (false);
      }
  } 
  else {
      ui_->bandComboBox_1->setCurrentText("");
      sched_band_1_="";
      ui_->hhComboBox_2->setEnabled(false);
      ui_->hhComboBox_2->setCurrentIndex(0);
      sched_hh_2_="";
      ui_->UseSched_check_box->setEnabled(false);
      ui_->UseSched_check_box->setChecked (false);
      ui_->band_mix_check_box_1->setEnabled(false);
      ui_->band_mix_check_box_1->setChecked (false);
  }
//  printf("band1 changed %s:%s\n",text.toStdString().c_str(),ui_->bandComboBox_1->currentText().toStdString().c_str());
}

void Configuration::impl::on_hhComboBox_2_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->mmComboBox_2->setEnabled(true);
     ui_->mmComboBox_2->setCurrentText (sched_mm_2_);
  } else {
     ui_->mmComboBox_2->setEnabled(false);
     ui_->mmComboBox_2->setCurrentIndex(0);
     sched_mm_2_="";
  }
//  printf("hh2 changed %d\n",index);
}

void Configuration::impl::on_mmComboBox_2_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->bandComboBox_2->setEnabled(true);
     ui_->bandComboBox_2->setCurrentText (sched_band_2_);
  } else {
     ui_->bandComboBox_2->setEnabled(false);
     ui_->bandComboBox_2->setCurrentIndex(-1);
     sched_band_2_="";
  }
//  printf("mm2 changed %d\n",index);
}

void Configuration::impl::on_bandComboBox_2_currentTextChanged(QString const& text)
{
  if (!text.isEmpty ()){
      ui_->bandComboBox_2->setCurrentText(text);
      ui_->hhComboBox_3->setEnabled(true);
      ui_->hhComboBox_3->setCurrentText (sched_hh_3_);
      if (text.right(4) == "JT65") {
        ui_->band_mix_check_box_2->setEnabled(true);
        ui_->band_mix_check_box_2->setChecked (sched_mix_2_);
      } else {
        ui_->band_mix_check_box_2->setEnabled(false);
        ui_->band_mix_check_box_2->setChecked (false);
      }
  } else if (ui_->bandComboBox_2->isEnabled()) {
      ui_->bandComboBox_2->setCurrentText(sched_band_2_);
      if (!sched_band_2_.isEmpty ()){
        ui_->hhComboBox_3->setEnabled(true);
        ui_->hhComboBox_3->setCurrentText (sched_hh_3_);
        if (sched_band_2_.right(4) == "JT65") {
          ui_->band_mix_check_box_2->setEnabled(true);
          ui_->band_mix_check_box_2->setChecked (sched_mix_2_);
        } else {
          ui_->band_mix_check_box_2->setEnabled(false);
          ui_->band_mix_check_box_2->setChecked (false);
        }
      } else {
        ui_->hhComboBox_3->setEnabled(false);
        ui_->hhComboBox_3->setCurrentIndex(0);
        sched_hh_3_="";
        ui_->band_mix_check_box_2->setEnabled(false);
        ui_->band_mix_check_box_2->setChecked (false);
      }
  } 
  else {
      ui_->bandComboBox_2->setCurrentText("");
      sched_band_2_="";
      ui_->hhComboBox_3->setEnabled(false);
      ui_->hhComboBox_3->setCurrentIndex(0);
      sched_hh_3_="";
      ui_->band_mix_check_box_2->setEnabled(false);
      ui_->band_mix_check_box_2->setChecked (false);
  }
//  printf("band2 changed %s:%s\n",text.toStdString().c_str(),ui_->bandComboBox_2->currentText().toStdString().c_str());
}

void Configuration::impl::on_hhComboBox_3_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->mmComboBox_3->setEnabled(true);
     ui_->mmComboBox_3->setCurrentText (sched_mm_3_);
  } else {
     ui_->mmComboBox_3->setEnabled(false);
     ui_->mmComboBox_3->setCurrentIndex(0);
     sched_mm_3_="";
  }
//  printf("hh3 changed %d\n",index);
}

void Configuration::impl::on_mmComboBox_3_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->bandComboBox_3->setEnabled(true);
     ui_->bandComboBox_3->setCurrentText (sched_band_3_);
  } else {
     ui_->bandComboBox_3->setEnabled(false);
     ui_->bandComboBox_3->setCurrentIndex(-1);
     sched_band_3_="";
  }
//  printf("mm3 changed %d\n",index);
}

void Configuration::impl::on_bandComboBox_3_currentTextChanged(QString const& text)
{
  if (!text.isEmpty ()){
      ui_->bandComboBox_3->setCurrentText(text);
      ui_->hhComboBox_4->setEnabled(true);
      ui_->hhComboBox_4->setCurrentText (sched_hh_4_);
      if (text.right(4) == "JT65") {
        ui_->band_mix_check_box_3->setEnabled(true);
        ui_->band_mix_check_box_3->setChecked (sched_mix_3_);
      } else {
        ui_->band_mix_check_box_3->setEnabled(false);
        ui_->band_mix_check_box_3->setChecked (false);
      }
  } else if (ui_->bandComboBox_3->isEnabled()) {
      ui_->bandComboBox_3->setCurrentText(sched_band_3_);
      if (!sched_band_3_.isEmpty ()){
        ui_->hhComboBox_4->setEnabled(true);
        ui_->hhComboBox_4->setCurrentText (sched_hh_4_);
        if (sched_band_3_.right(4) == "JT65") {
          ui_->band_mix_check_box_3->setEnabled(true);
          ui_->band_mix_check_box_3->setChecked (sched_mix_3_);
        } else {
          ui_->band_mix_check_box_3->setEnabled(false);
          ui_->band_mix_check_box_3->setChecked (false);
        }
      } else {
        ui_->hhComboBox_4->setEnabled(false);
        ui_->hhComboBox_4->setCurrentIndex(0);
        sched_hh_4_="";
        ui_->band_mix_check_box_3->setEnabled(false);
        ui_->band_mix_check_box_3->setChecked (false);
      }
  } 
  else {
      ui_->bandComboBox_3->setCurrentText("");
      sched_band_3_="";
      ui_->hhComboBox_4->setEnabled(false);
      ui_->hhComboBox_4->setCurrentIndex(0);
      sched_hh_4_="";
      ui_->band_mix_check_box_3->setEnabled(false);
      ui_->band_mix_check_box_3->setChecked (false);
  }
//  printf("band3 changed %s:%s\n",text.toStdString().c_str(),ui_->bandComboBox_3->currentText().toStdString().c_str());
}

void Configuration::impl::on_hhComboBox_4_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->mmComboBox_4->setEnabled(true);
     ui_->mmComboBox_4->setCurrentText (sched_mm_4_);
  } else {
     ui_->mmComboBox_4->setEnabled(false);
     ui_->mmComboBox_4->setCurrentIndex(0);
     sched_mm_4_="";
  }
//  printf("hh4 changed %d\n",index);
}

void Configuration::impl::on_mmComboBox_4_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->bandComboBox_4->setEnabled(true);
     ui_->bandComboBox_4->setCurrentText (sched_band_4_);
  } else {
     ui_->bandComboBox_4->setEnabled(false);
     ui_->bandComboBox_4->setCurrentIndex(-1);
     sched_band_4_="";
  }
//  printf("mm4 changed %d\n",index);
}

void Configuration::impl::on_bandComboBox_4_currentTextChanged(QString const& text)
{
  if (!text.isEmpty ()){
      ui_->bandComboBox_4->setCurrentText(text);
      ui_->hhComboBox_5->setEnabled(true);
      ui_->hhComboBox_5->setCurrentText (sched_hh_5_);
      if (text.right(4) == "JT65") {
        ui_->band_mix_check_box_4->setEnabled(true);
        ui_->band_mix_check_box_4->setChecked (sched_mix_4_);
      } else {
        ui_->band_mix_check_box_4->setEnabled(false);
        ui_->band_mix_check_box_4->setChecked (false);
      }
  } else if (ui_->bandComboBox_4->isEnabled()) {
      ui_->bandComboBox_4->setCurrentText(sched_band_4_);
      if (!sched_band_4_.isEmpty ()){
        ui_->hhComboBox_5->setEnabled(true);
        ui_->hhComboBox_5->setCurrentText (sched_hh_5_);
        if (sched_band_4_.right(4) == "JT65") {
          ui_->band_mix_check_box_4->setEnabled(true);
          ui_->band_mix_check_box_4->setChecked (sched_mix_4_);
        } else {
          ui_->band_mix_check_box_4->setEnabled(false);
          ui_->band_mix_check_box_4->setChecked (false);
        }
      } else {
        ui_->hhComboBox_5->setEnabled(false);
        ui_->hhComboBox_5->setCurrentIndex(0);
        sched_hh_5_="";
        ui_->band_mix_check_box_4->setEnabled(false);
        ui_->band_mix_check_box_4->setChecked (false);
      }
  } 
  else {
      ui_->bandComboBox_4->setCurrentText("");
      sched_band_4_="";
      ui_->hhComboBox_5->setEnabled(false);
      ui_->hhComboBox_5->setCurrentIndex(0);
      sched_hh_5_="";
      ui_->band_mix_check_box_4->setEnabled(false);
      ui_->band_mix_check_box_4->setChecked (false);
  }
//  printf("band4 changed %s:%s\n",text.toStdString().c_str(),ui_->bandComboBox_4->currentText().toStdString().c_str());
}

void Configuration::impl::on_hhComboBox_5_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->mmComboBox_5->setEnabled(true);
     ui_->mmComboBox_5->setCurrentText (sched_mm_5_);
  } else {
     ui_->mmComboBox_5->setEnabled(false);
     ui_->mmComboBox_5->setCurrentIndex(0);
     sched_mm_5_="";
  }
//  printf("hh5 changed %d\n",index);
}

void Configuration::impl::on_mmComboBox_5_currentIndexChanged(int index)
{
  if (index > 0) {
     ui_->bandComboBox_5->setEnabled(true);
     ui_->bandComboBox_5->setCurrentText (sched_band_5_);
  } else {
     ui_->bandComboBox_5->setEnabled(false);
     ui_->bandComboBox_5->setCurrentIndex(-1);
     sched_band_5_="";
  }
//  printf("mm5 changed %d\n",index);
}

void Configuration::impl::on_bandComboBox_5_currentTextChanged(QString const& text)
{
  if (!text.isEmpty ()){
      ui_->bandComboBox_5->setCurrentText(text);
      if (text.right(4) == "JT65") {
        ui_->band_mix_check_box_5->setEnabled(true);
        ui_->band_mix_check_box_5->setChecked (sched_mix_5_);
      } else {
        ui_->band_mix_check_box_5->setEnabled(false);
        ui_->band_mix_check_box_5->setChecked (false);
      }
  } else if (ui_->bandComboBox_5->isEnabled()) {
      ui_->bandComboBox_5->setCurrentText(sched_band_5_);
      if (!sched_band_5_.isEmpty ()){
        if (sched_band_5_.right(4) == "JT65") {
          ui_->band_mix_check_box_5->setEnabled(true);
          ui_->band_mix_check_box_5->setChecked (sched_mix_5_);
        } else {
          ui_->band_mix_check_box_5->setEnabled(false);
          ui_->band_mix_check_box_5->setChecked (false);
        }
      } else {
        ui_->band_mix_check_box_5->setEnabled(false);
        ui_->band_mix_check_box_5->setChecked (false);
      }
  } 
  else {
      ui_->bandComboBox_5->setCurrentText("");
      sched_band_5_="";
      ui_->band_mix_check_box_5->setEnabled(false);
      ui_->band_mix_check_box_5->setChecked (false);
  }
//  printf("band5 changed %s:%s\n",text.toStdString().c_str(),ui_->bandComboBox_5->currentText().toStdString().c_str());
}

void Configuration::impl::on_add_macro_line_edit_editingFinished ()
{
  ui_->add_macro_line_edit->setText (ui_->add_macro_line_edit->text ().toUpper ());
}

void Configuration::impl::on_delete_macro_push_button_clicked (bool /* checked */)
{
  auto selection_model = ui_->macros_list_view->selectionModel ();
  if (selection_model->hasSelection ())
    {
      // delete all selected items
      delete_selected_macros (selection_model->selectedRows ());
    }
}

void Configuration::impl::delete_macro ()
{
  auto selection_model = ui_->macros_list_view->selectionModel ();
  if (!selection_model->hasSelection ())
    {
      // delete item under cursor if any
      auto index = selection_model->currentIndex ();
      if (index.isValid ())
        {
          next_macros_.removeRow (index.row ());
        }
    }
  else
    {
      // delete the whole selection
      delete_selected_macros (selection_model->selectedRows ());
    }
}

void Configuration::impl::delete_selected_macros (QModelIndexList selected_rows)
{
  // sort in reverse row order so that we can delete without changing
  // indices underneath us
  std::sort (selected_rows.begin (), selected_rows.end (), [] (QModelIndex const& lhs, QModelIndex const& rhs)
         {
           return rhs.row () < lhs.row (); // reverse row ordering
         });

  // now delete them
  Q_FOREACH (auto index, selected_rows)
    {
      next_macros_.removeRow (index.row ());
    }
}

void Configuration::impl::on_add_macro_push_button_clicked (bool /* checked */)
{
  if (next_macros_.insertRow (next_macros_.rowCount ()))
    {
      auto index = next_macros_.index (next_macros_.rowCount () - 1);
      ui_->macros_list_view->setCurrentIndex (index);
      next_macros_.setData (index, ui_->add_macro_line_edit->text ());
      ui_->add_macro_line_edit->clear ();
    }
}

/* CE3TSK: keep only the two modes a digital contest runs. Applied wherever items can enter
   the contest list other than through the restricted editor. */
FrequencyList_v2::FrequencyItems
Configuration::impl::ft_only (FrequencyList_v2::FrequencyItems const& in, contest_rules::Rules const& rules)
{
  FrequencyList_v2::FrequencyItems out;
  for (auto const& item : in)
    if ((Modes::FT8 == item.mode_ && !rules.ft4Only) || (Modes::FT4 == item.mode_ && !rules.ft8Only)) out << item;
  return out;
}

/* CE3TSK: the published default frequencies of a contest, worldwide so region ALL.
   Exhaustive switch and no default, so a contest added without deciding its frequencies
   draws -Wswitch; an empty list is a valid answer and the button reports it. */
FrequencyList_v2::FrequencyItems
Configuration::impl::contest_default_frequencies (SpecialOperatingActivity activity)
{
  FrequencyList_v2::FrequencyItems list;
  switch (activity)
    {
    case SpecialOperatingActivity::WW_DIGI:
      /* default_ true is not decoration: best_working_frequency() considers only rows with
         it set (FrequencyList.cpp:307,329), and that is what makes an FT8/FT4 mode change
         snap the band selector to the matching contest frequency. */
      for (auto f : {1840000ull, 3580000ull, 7080000ull, 14080000ull, 21080000ull, 28080000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT4, IARURegions::ALL, true};
      for (auto f : {1844000ull, 3590000ull, 7090000ull, 14090000ull, 21090000ull, 28090000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::ARRL_DIGI:
      /* CE3TSK 2026-11-04: the bottom of each sub-band the rules recommend. 160 m differs from WW Digi's, and 6 m is extra. */
      for (auto f : {1836000ull, 3580000ull, 7080000ull, 14080000ull, 21080000ull, 28080000ull, 50330000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT4, IARURegions::ALL, true};
      for (auto f : {1840000ull, 3590000ull, 7090000ull, 14090000ull, 21090000ull, 28090000ull, 50340000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::YBDXPI:
      /* CE3TSK 2026-11-04: FT8 alone, the bottom of each sub-band the rules recommend: WW Digi's FT8 list */
      for (auto f : {1844000ull, 3590000ull, 7090000ull, 14090000ull, 21090000ull, 28090000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::FT_CHALLENGE:
      /* CE3TSK 2026-11-07: its five bands, no 160 m and no 6 m; FT4 on 20 m at 14.080 as in the other contests, not the 14.083 its rules
         suggest (the operator, 2026-11-04). Its JA sub-bands on 80 m are not in the list. */
      for (auto f : {3580000ull, 7080000ull, 14080000ull, 21080000ull, 28080000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT4, IARURegions::ALL, true};
      for (auto f : {3590000ull, 7090000ull, 14090000ull, 21090000ull, 28090000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::FT4_FIELD_DAY:
      /* CE3TSK 2026-12-15 (TODO.md 3.-392): FT4 alone, the frequencies its rules designate, on its six bands */
      for (auto f : {1843000ull, 3575000ull, 7047500ull, 14080000ull, 21140000ull, 28180000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT4, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::FT8_160M:
      /* (2026-12-15) FT8 alone on 160 m: 1.840 is its main frequency, the default; 1.841 and 1.842 its rules keep for heavy activity, rows
         of the list but not defaults - best_working_frequency () and the band buttons go by the default row, so the band stays one */
      list << FrequencyList_v2::Item {Frequency {1840000ull}, Modes::FT8, IARURegions::ALL, true};
      for (auto f : {1841000ull, 1842000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, false};
      break;
    case SpecialOperatingActivity::DMC_FT8:
      /* CE3TSK 2026-12-29 (TODO.md 3.-445): FT8 alone on its six bands, "the usual FT8 calling frequencies" */
      for (auto f : {1840000ull, 3573000ull, 7074000ull, 14074000ull, 21074000ull, 28074000ull})
        list << FrequencyList_v2::Item {Frequency {f}, Modes::FT8, IARURegions::ALL, true};
      break;
    case SpecialOperatingActivity::NONE:
    case SpecialOperatingActivity::NA_VHF:
    case SpecialOperatingActivity::EU_VHF:
    case SpecialOperatingActivity::FIELD_DAY:
    case SpecialOperatingActivity::RTTY:
      break;
    }
  return list;
}

void Configuration::impl::set_contest_default_frequencies ()
{
  /* next_specialOp_, not specialOp_: the button acts on the contest selected in the dialog,
     committed or not, like everything else the radio buttons preview */
  auto const list = contest_default_frequencies (next_specialOp_);
  if (list.isEmpty ())
    {
      JTDXMessageBox::information_message (this, tr ("Contest defaults"),
                                           tr ("No default frequencies are defined for the selected contest."));
      return;
    }
  JTDXMessageBox msgbox;
  msgbox.setWindowTitle (tr ("Contest defaults"));
  msgbox.setIcon (JTDXMessageBox::Question);
  msgbox.setText (tr ("Are you sure you want to discard your current contest frequencies and "
                      "replace them with the selected contest's defaults?"));
  msgbox.setStandardButtons (JTDXMessageBox::Yes | JTDXMessageBox::No);
  msgbox.setDefaultButton (JTDXMessageBox::No);
  msgbox.translate_buttons ();
  if (JTDXMessageBox::Yes == msgbox.exec ())
    {
      next_contest_frequencies_.frequency_list (list);
      ui_->contest_frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
    }
}

void Configuration::impl::delete_contest_frequencies ()
{
  auto selection_model = ui_->contest_frequencies_table_view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  next_contest_frequencies_.removeDisjointRows (selection_model->selectedRows ());
  ui_->contest_frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
}

void Configuration::impl::insert_contest_frequency ()
{
  /* the dialog is built against contest_modes_, so it can only offer what the contest allows (show_contest_frequencies) */
  if (QDialog::Accepted == contest_frequency_dialog_->exec ())
    {
      ui_->contest_frequencies_table_view->setCurrentIndex (next_contest_frequencies_.add (contest_frequency_dialog_->item ()));
      ui_->contest_frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
    }
}

void Configuration::impl::load_contest_frequencies ()
{
  QFileDialog* fileDlg = new QFileDialog (this);
  fileDlg->setWindowTitle (tr ("Load Contest Frequencies"));
  fileDlg->setFileMode (QFileDialog::ExistingFile);
  fileDlg->setNameFilter (tr ("Frequency files (*.qrg);;All files (*.*)"));
  fileDlg->setDirectory (data_dir_.absolutePath ());
  fileDlg->setLabelText (QFileDialog::Reject, tr ("Cancel"));
  QString file_name = "";
  if (fileDlg->exec ()) file_name = fileDlg->selectedFiles ()[0];
  delete fileDlg;
  if (!file_name.isEmpty ())
    {
      auto const list = ft_only (read_frequencies_file (file_name), contest_rules_of (next_contest_shown_));
      if (list.size ()
          && (!next_contest_frequencies_.frequency_list ().size ()
              || JTDXMessageBox::Yes == JTDXMessageBox::query_message (this
                                                               , tr ("Replace Contest Frequencies")
                                                               , tr ("Are you sure you want to discard your current "
                                                                     "contest frequencies and replace them with the "
                                                                     "loaded ones?"))))
        {
          next_contest_frequencies_.frequency_list (list);
        }
    }
}

void Configuration::impl::save_contest_frequencies ()
{
  auto file_name = QFileDialog::getSaveFileName (this, tr ("Save Contest Frequencies"), data_dir_.absolutePath (), tr ("Frequency files (*.qrg);;All files (*.*)"));
  if (!file_name.isNull ())
    {
      if (!file_name.endsWith (".qrg")) file_name += ".qrg";
      QFile frequencies_file {file_name};
      frequencies_file.open (QFile::WriteOnly);
      QDataStream ods {&frequencies_file};
      ods << qrg_magic << qrg_version << next_contest_frequencies_.frequency_list ();
    }
}

void Configuration::impl::merge_contest_frequencies ()
{
  QFileDialog* fileDlg = new QFileDialog (this);
  fileDlg->setWindowTitle (tr ("Merge Contest Frequencies"));
  fileDlg->setFileMode (QFileDialog::ExistingFile);
  fileDlg->setNameFilter (tr ("Frequency files (*.qrg);;All files (*.*)"));
  fileDlg->setDirectory (data_dir_.absolutePath ());
  fileDlg->setLabelText (QFileDialog::Reject, tr ("Cancel"));
  QString file_name = "";
  if (fileDlg->exec ()) file_name = fileDlg->selectedFiles ()[0];
  delete fileDlg;
  if (!file_name.isEmpty ())
    {
      next_contest_frequencies_.frequency_list_merge (ft_only (read_frequencies_file (file_name), contest_rules_of (next_contest_shown_)));
    }
}

void Configuration::impl::reset_contest_frequencies ()
{
  JTDXMessageBox msgbox;
  msgbox.setWindowTitle (tr ("Reset Contest Frequencies"));
  msgbox.setIcon (JTDXMessageBox::Question);
  /* Reset re-seeds from the everyday list rather than calling reset_to_defaults(), which
     would pull in the stock JT65 and JT9 rows a contest list must not hold. */
  msgbox.setText (tr ("Are you sure you want to discard your current contest frequencies and "
                      "replace them with the FT8 and FT4 entries from the working frequencies?"));
  msgbox.setStandardButtons (JTDXMessageBox::Yes | JTDXMessageBox::No);
  msgbox.setDefaultButton (JTDXMessageBox::No);
  msgbox.translate_buttons ();
  if (JTDXMessageBox::Yes == msgbox.exec ())
    {
      next_contest_frequencies_.frequency_list (ft_only (next_frequencies_.frequency_list (), contest_rules_of (next_contest_shown_)));
    }
}

void Configuration::impl::mark_default_frequencies (QTableView * view, FrequencyList_v2 * list, bool on)
{
  auto selection_model = view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  list->set_default (selection_model->selectedRows (), on);
}

void Configuration::impl::delete_frequencies ()
{
  auto selection_model = ui_->frequencies_table_view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  next_frequencies_.removeDisjointRows (selection_model->selectedRows ());
  ui_->frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
}

void Configuration::impl::load_frequencies ()
{
  QDialogButtonBox::tr("OK");
  
  QFileDialog::tr("Directory:");
  QFileDialog::tr("File &name:");
  QFileDialog::tr("&Open");
  QFileDialog::tr("&Choose");
  QFileDialog::tr("&Save");
  QFileDialog::tr("Cancel");
  QFileDialog::tr("All files (*)");
  QFileDialog::tr("New Folder");
  QFileDialog::tr("Delete");
  QFileDialog::tr("&Delete");
  QFileDialog::tr("&Rename");
  QFileDialog::tr("Show &hidden files");
  QFileDialog::tr("&New Folder");
  QFileDialog::tr("Look in:");
  QFileDialog::tr("Files of type:");
  QFileDialog::tr("'%1' is write protected.\nDo you want to delete it anyway?");
  QFileDialog::tr("Are you sure you want to delete '%1'?");
  QFileDialog::tr("Could not delete directory.");
  QFileDialog::tr("%1\nDirectory not found.\nPlease verify the "
                                            "correct directory name was given.");
  QFileDialog::tr("Recent Places");
  QFileDialog::tr("Back");
  QFileDialog::tr("Go back");
  QFileDialog::tr("Alt+Left");
  QFileDialog::tr("Forward");
  QFileDialog::tr("Go forward");
  QFileDialog::tr("Alt+Right");
  QFileDialog::tr("Parent Directory");
  QFileDialog::tr("Go to the parent directory");
  QFileDialog::tr("Alt+Up");
  QFileDialog::tr("Create New Folder");
  QFileDialog::tr("Create a New Folder");
  QFileDialog::tr("List View");
  QFileDialog::tr("Change to list view mode");
  QFileDialog::tr("Detail View");
  QFileDialog::tr("Change to detail view mode");
  QFileDialog::tr("Sidebar");
  QFileDialog::tr("List of places and bookmarks");

  QFileSystemModel::tr("Name");
  QFileSystemModel::tr("Size");
  QFileSystemModel::tr("Type");
  QFileSystemModel::tr("Date Modified");

  // CE3TSK 2026-09-27: Qt 5 takes the text of every standard button - a QDialogButtonBox's OK,
  // Cancel and Close, the file chooser's Cancel - from context QPlatformTheme (the QDialogButtonBox
  // and QFileDialog "Cancel"/"OK" lines above are read by nothing since Qt 4), and the file
  // chooser's column menu is QFileDialog "Show " + the column's name. No shipped package carries
  // Qt's own catalogues, so without these the buttons and that menu are English in every language.
  QCoreApplication::translate ("QPlatformTheme", "OK");
  QCoreApplication::translate ("QPlatformTheme", "Cancel");
  QCoreApplication::translate ("QPlatformTheme", "Close");
  QFileDialog::tr ("Show ");
  // ... and on Linux desktops of the GNOME family (GNOME, XFCE, Cinnamon, MATE, Unity, LXDE - not KDE or
  // Pantheon) Qt's platform plugin takes the same buttons from context QGnomeTheme, with a keyboard letter
  // (fix review 2026-09-27, checked under a real X display - the offscreen platform never picks that theme)
  QCoreApplication::translate ("QGnomeTheme", "&OK");
  QCoreApplication::translate ("QGnomeTheme", "&Cancel");
  QCoreApplication::translate ("QGnomeTheme", "&Close");
  // the file chooser in directory mode (Settings > Save directory) shows this in its file type box
  QFileDialog::tr ("Directories");

  QFileDialog* fileDlg=new QFileDialog(this);
    fileDlg->setWindowTitle(tr ("Load Working Frequencies"));
  fileDlg->setFileMode(QFileDialog::ExistingFile);
  fileDlg->setNameFilter(tr ("Frequency files (*.qrg);;All files (*.*)"));
  fileDlg->setDirectory(data_dir_.absolutePath ());
  fileDlg->setLabelText(QFileDialog::Reject,tr("Cancel"));
  QString file_name = "";
  if (fileDlg->exec()) {
      file_name = fileDlg->selectedFiles()[0];
  }   
//  auto file_name = fileDlg->getOpenFileName (this, tr ("Load Working Frequencies"), data_dir_.absolutePath (), tr ("Frequency files (*.qrg);;All files (*.*)"),NULL,QFileDialog::DontUseNativeDialog);
  delete fileDlg;
  if (!file_name.isEmpty ())
    {
      
      auto const list = read_frequencies_file (file_name);
      if (list.size ()
          && (!next_frequencies_.frequency_list ().size ()
              || JTDXMessageBox::Yes == JTDXMessageBox::query_message (this
                                                               , tr ("Replace Working Frequencies")
                                                               , tr ("Are you sure you want to discard your current "
                                                                     "working frequencies and replace them with the "
                                                                     "loaded ones?"))))
        {
          next_frequencies_.frequency_list (list); // update the model
        }
    }
}

void Configuration::impl::merge_frequencies ()
{
  QFileDialog* fileDlg=new QFileDialog(this);
    fileDlg->setWindowTitle(tr ("Merge Working Frequencies"));
  fileDlg->setFileMode(QFileDialog::ExistingFile);
  fileDlg->setNameFilter(tr ("Frequency files (*.qrg);;All files (*.*)"));
  fileDlg->setDirectory(data_dir_.absolutePath ());
  fileDlg->setLabelText(QFileDialog::Reject,tr("Cancel"));
  QString file_name = "";
  if (fileDlg->exec()) {
      file_name = fileDlg->selectedFiles()[0];
  }   
//  auto file_name = QFileDialog::getOpenFileName (this, tr ("Merge Working Frequencies"), data_dir_.absolutePath (), tr ("Frequency files (*.qrg);;All files (*.*)"));
delete fileDlg;
  if (!file_name.isEmpty ())
    {
      next_frequencies_.frequency_list_merge (read_frequencies_file (file_name)); // update the model
    }
}

FrequencyList_v2::FrequencyItems Configuration::impl::read_frequencies_file (QString const& file_name)
{
  QFile frequencies_file {file_name};
  frequencies_file.open (QFile::ReadOnly);
  QDataStream ids {&frequencies_file};
  FrequencyList_v2::FrequencyItems list;
  quint32 magic;
  ids >> magic;
  if (qrg_magic != magic)
    {
      JTDXMessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Incorrect file magic"));
      return list;
    }
  quint32 version;
  ids >> version;
  // handle version checks and QDataStream version here if
  // necessary
  if (version > qrg_version)
    {
      JTDXMessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Version is too new"));
      return list;
    }

  // de-serialize the data using version if necessary to
  // handle old schemata
  ids >> list;

  if (ids.status () != QDataStream::Ok || !ids.atEnd ())
    {
      JTDXMessageBox::warning_message (this, tr ("Not a valid frequencies file"), tr ("Contents corrupt"));
      list.clear ();
      return list;
    }

  return list;
}

void Configuration::impl::save_frequencies ()
{
  auto file_name = QFileDialog::getSaveFileName (this, tr ("Save Working Frequencies"), data_dir_.absolutePath (), tr ("Frequency files (*.qrg);;All files (*.*)"));
  if (!file_name.isNull ())
    {
      if (!file_name.endsWith(".qrg")) file_name += ".qrg";
      QFile frequencies_file {file_name};
      frequencies_file.open (QFile::WriteOnly);
      QDataStream ods {&frequencies_file};
      auto selection_model = ui_->frequencies_table_view->selectionModel ();
      if (selection_model->hasSelection ()) {
          JTDXMessageBox msgbox;
          msgbox.setWindowTitle(tr("Only Save Selected  Working Frequencies"));
          msgbox.setIcon(JTDXMessageBox::Question);
          msgbox.setText(tr("Are you sure you want to save only the "
                                                                 "working frequencies that are currently selected? "
                                                                 "Click No to save all."));
          msgbox.setStandardButtons(JTDXMessageBox::Yes | JTDXMessageBox::No);
          msgbox.setDefaultButton(JTDXMessageBox::No);
          msgbox.translate_buttons();
          
          if (JTDXMessageBox::Yes == msgbox.exec())
            {
              selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
              ods << qrg_magic << qrg_version << next_frequencies_.frequency_list (selection_model->selectedRows ());
            }
          else 
            {
              ods << qrg_magic << qrg_version << next_frequencies_.frequency_list ();
            }
        }
      else
        {
          ods << qrg_magic << qrg_version << next_frequencies_.frequency_list ();
        }
    }
}

void Configuration::impl::reset_frequencies ()
{
  JTDXMessageBox msgbox;
  msgbox.setWindowTitle(tr("Reset Working Frequencies"));
  msgbox.setIcon(JTDXMessageBox::Question);
  msgbox.setText(tr("Are you sure you want to discard your current "
                                                       "working frequencies and replace them with default "
                                                       "ones?"));
  msgbox.setStandardButtons(JTDXMessageBox::Yes | JTDXMessageBox::No);
  msgbox.setDefaultButton(JTDXMessageBox::No);
  msgbox.translate_buttons();

  if (JTDXMessageBox::Yes == msgbox.exec())
    {
      next_frequencies_.reset_to_defaults ();
    }
}

void Configuration::impl::on_content_reset_push_button_clicked ()
{
	ui_->content_line_edit->setText ("AVI,CMD,GIF,HTML,HYBRID,IMAGE,JOINT,JPG,MP4,PHOTO");
}

void Configuration::impl::on_countries_clear_push_button_clicked ()
{
    ui_->countries_line_edit->setText ("");
    ui_->enableCountryFilter_check_box->setChecked(false);
}

void Configuration::impl::on_callsigns_clear_push_button_clicked ()
{
    ui_->callsigns_line_edit->setText ("");
    ui_->enableCallsignFilter_check_box->setChecked(false);
}

void Configuration::impl::insert_frequency ()
{
  if (QDialog::Accepted == frequency_dialog_->exec ())
    {
      ui_->frequencies_table_view->setCurrentIndex (next_frequencies_.add (frequency_dialog_->item ()));
      ui_->frequencies_table_view->resizeColumnToContents (FrequencyList_v2::mode_column);
    }
}

void Configuration::impl::delete_stations ()
{
  auto selection_model = ui_->stations_table_view->selectionModel ();
  selection_model->select (selection_model->selection (), QItemSelectionModel::SelectCurrent | QItemSelectionModel::Rows);
  next_stations_.removeDisjointRows (selection_model->selectedRows ());
  ui_->stations_table_view->resizeColumnToContents (StationList::band_column);
  ui_->stations_table_view->resizeColumnToContents (StationList::offset_column);
}

void Configuration::impl::insert_station ()
{
  if (QDialog::Accepted == station_dialog_->exec ())
    {
      ui_->stations_table_view->setCurrentIndex (next_stations_.add (station_dialog_->station ()));
      ui_->stations_table_view->resizeColumnToContents (StationList::band_column);
      ui_->stations_table_view->resizeColumnToContents (StationList::offset_column);
    }
}

void Configuration::impl::on_save_path_select_push_button_clicked (bool /* checked */)
{
  QFileDialog fd {this, tr ("Save Directory"), ui_->save_path_display_label->text ()};
  fd.setFileMode (QFileDialog::Directory);
  fd.setOption (QFileDialog::ShowDirsOnly);
  if (fd.exec ())
    {
      if (fd.selectedFiles ().size ())
        {
          ui_->save_path_display_label->setText (fd.selectedFiles ().at (0));
        }
    }
}

bool Configuration::impl::have_rig ()
{
  if (!open_rig ())
    {
      JTDXMessageBox::critical_message (this, "JTDX", tr ("Failed to open connection to rig"));
    }
  return rig_active_;
}

bool Configuration::impl::open_rig (bool force)
{
  auto result = false;

  auto const rig_data = gather_rig_data ();
  if (force || !rig_active_ || rig_data != saved_rig_params_)
    {
      try
        {
//    printf("%s(%0.1f) Configuration rig_open, active %d, force %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),rig_active_,force);

          if (is_tci_ && rig_active_ && tci_audio_) restart_tci_device_ = true; 
          close_rig ();

          // create a new Transceiver object
          auto rig = transceiver_factory_.create (rig_data, transceiver_thread_);
          cached_rig_state_ = Transceiver::TransceiverState {};

          // hook up Configuration transceiver control signals to Transceiver slots
          //
          // these connections cross the thread boundary
          rig_connections_ << connect (this, &Configuration::impl::set_transceiver,
                                       rig.get (), &Transceiver::set);

          // hook up Transceiver signals to Configuration signals
          //
          // these connections cross the thread boundary
          rig_connections_ << connect (rig.get (), &Transceiver::resolution, this, [=] (int resolution) {
//              printf("Configuration resolution from rig %d\n",resolution);
              rig_resolution_ = resolution;
            });
          rig_connections_ << connect (rig.get (), &Transceiver::tciframeswritten, this, &Configuration::impl::handle_transceiver_tciframeswritten);
          rig_connections_ << connect (rig.get (), &Transceiver::tci_mod_active, this, &Configuration::impl::handle_transceiver_tci_mod_active);
          rig_connections_ << connect (rig.get (), &Transceiver::update, this, &Configuration::impl::handle_transceiver_update);
          rig_connections_ << connect (rig.get (), &Transceiver::failure, this, &Configuration::impl::handle_transceiver_failure);

          // setup thread safe startup and close down semantics
          rig_connections_ << connect (this, &Configuration::impl::start_transceiver, rig.get (), &Transceiver::start);
          rig_connections_ << connect (this, &Configuration::impl::stop_transceiver, rig.get (), &Transceiver::stop);

          auto p = rig.release ();	// take ownership

          // schedule destruction on thread quit
          connect (transceiver_thread_, &QThread::finished, p, &QObject::deleteLater);

          // schedule eventual destruction for non-closing situations
          //
          // must   be   queued    connection   to   avoid   premature
          // self-immolation  since finished  signal  is  going to  be
          // emitted from  the object that  will get destroyed  in its
          // own  stop  slot  i.e.  a   same  thread  signal  to  slot
          // connection which by  default will be reduced  to a method
          // function call.
          connect (p, &Transceiver::finished, p, &Transceiver::deleteLater, Qt::QueuedConnection);

          ui_->test_CAT_push_button->setStyleSheet ({});
          rig_active_ = true;
//    printf("%s(%0.1f) Configuration rig_open, start transceiver #:%d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1);
          Q_EMIT start_transceiver (++transceiver_command_number_,jtdxtime_); // start rig on its thread
          rig_params_ = gather_rig_data ();
          result = true;
        }
      catch (std::exception const& e)
        {
          handle_transceiver_failure (e.what ());
        }

      saved_rig_params_ = rig_data;
      rig_changed_ = true;
    }
  else
    {
      result = true;
    }
  return result;
}

void Configuration::impl::set_cached_mode ()
{
  MODE mode {Transceiver::UNK};
  // override cache mode with what we want to enforce which includes
  // UNK (unknown) where we want to leave the rig mode untouched
  switch (data_mode_)
     {
     case data_mode_USB: mode = Transceiver::USB; break;
     case data_mode_data: mode = Transceiver::DIG_U; break;
     default: break;
     }

  cached_rig_state_.mode (mode);
}

void Configuration::impl::transceiver_frequency (Frequency f)
{
  cached_rig_state_.online (true); // we want the rig online
  bool mode_change = ((data_mode_ == data_mode_USB && cached_rig_state_.mode() != Transceiver::USB) || (data_mode_ == data_mode_data && cached_rig_state_.mode() != Transceiver::DIG_U));
  set_cached_mode ();
  // apply any offset & calibration
  // we store the offset here for use in feedback from the rig, we
  // cannot absolutely determine if the offset should apply but by
  // simply picking an offset when the Rx frequency is set and
  // sticking to it we get sane behaviour
  if (current_offset_ != stations_.offset (f) || cached_rig_state_.frequency() != apply_calibration (f + current_offset_) || mode_change)
  {
    current_offset_ = stations_.offset (f);
    cached_rig_state_.frequency (apply_calibration (f + current_offset_));

//    printf("%s(%0.1f) Configuration #:%d transceiver_frequency: %lld\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,f);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_tx_frequency (Frequency f)
{
  Q_ASSERT (!f || split_mode ());
  if (split_mode ())
    {
      cached_rig_state_.online (true); // we want the rig online
      set_cached_mode ();
      if (cached_rig_state_.split() != f ||  cached_rig_state_.tx_frequency() != f ||
         (f && (current_tx_offset_ != stations_.offset (f) || cached_rig_state_.tx_frequency() != apply_calibration (f + current_tx_offset_))))
      {
        cached_rig_state_.split (f);
        cached_rig_state_.tx_frequency (f);

        // lookup offset for tx and apply calibration
        if (f)
          {
            // apply and offset and calibration
            // we store the offset here for use in feedback from the
            // rig, we cannot absolutely determine if the offset should
            // apply but by simply picking an offset when the Rx
            // frequency is set and sticking to it we get sane behaviour
            current_tx_offset_ = stations_.offset (f);
            cached_rig_state_.tx_frequency (apply_calibration (f + current_tx_offset_));
          }

//        printf("%s(%0.1f) Configuration #:%d transceiver_tx_frequency: %lld\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,f);
        Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
      }
    }
}

void Configuration::impl::transceiver_mode (MODE m)
{
  cached_rig_state_.online (true); // we want the rig online
  if (cached_rig_state_.mode() != m)
  {
    cached_rig_state_.mode (m);
//    printf("%s(%0.1f) Configuration #:%d mode: %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,m);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_ptt (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  cached_rig_state_.ptt (on);
//  printf("%s(%0.1f) Configuration #:%d ptt: %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,on);
  Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
}

void Configuration::impl::transceiver_ft4_mode (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.ft4_mode() != on)
  {
    cached_rig_state_.ft4_mode (on);
//    printf("%s(%0.1f) Configuration #:%d ft4_mode: %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,on);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_audio (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.audio() != on)
  {
    cached_rig_state_.audio (on);
//    printf("%s(%0.1f) Configuration #:%d audio: %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,on);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_tune (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.tune() != on)
  {
    cached_rig_state_.tune (on);
//    printf("%s(%0.1f) Configuration #:%d tune: %d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,on);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_period (double period)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.period() != period)
  {
//    printf("%s(%0.1f) Configuration #:%d period: %0.1f cached: %0.1f\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,period,cached_rig_state_.period());
    cached_rig_state_.period (period);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_blocksize (qint32 blocksize)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.blocksize() != blocksize)
  {
//    printf("%s(%0.1f) Configuration #:%d blocksize: %d cached:%d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,blocksize,cached_rig_state_.blocksize());
    cached_rig_state_.blocksize (blocksize);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_spread (double spread)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.spread() != spread)
  {
//    printf("%s(%0.1f) Configuration #:%d spread: %0.1f cached: %0.1f\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,spread,cached_rig_state_.spread());
    cached_rig_state_.spread (spread);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_nsym (int nsym)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.nsym() != nsym)
  {
//    printf("%s(%0.1f) Configuration #:%d nsym: %d cached:%d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,nsym,cached_rig_state_.nsym());
    cached_rig_state_.nsym (nsym);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_trfrequency (double trfrequency)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.trfrequency() != trfrequency)
  {
//    printf("%s(%0.1f) Configuration #:%d trfrequency: %0.1f cached: %0.1f\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,trfrequency,cached_rig_state_.trfrequency());
    cached_rig_state_.trfrequency (trfrequency);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_txvolume (double txvolume)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.volume() != txvolume)
  {
//    printf("%s(%0.1f) Configuration #:%d txvolume: %0.1f cached: %0.1f\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,txvolume,cached_rig_state_.volume());
    cached_rig_state_.volume (txvolume);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
}

void Configuration::impl::transceiver_modulator_start (unsigned symbolslength, double framespersymbol, double frequency, double tonespacing, bool synchronize, double dbsnr, double trperiod)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (!cached_rig_state_.tx_audio())
  {
    cached_rig_state_.tx_audio (true);
    cached_rig_state_.symbolslength (symbolslength);
    cached_rig_state_.framespersymbol (framespersymbol);
    cached_rig_state_.trfrequency (frequency);
    cached_rig_state_.tonespacing (tonespacing);
    cached_rig_state_.synchronize (synchronize);
    cached_rig_state_.dbsnr (dbsnr);
    cached_rig_state_.trperiod (trperiod);
//    printf("%s(%0.1f) Configuration #:%d modulator_start: symbolslength=%d framespersymbol=%0.1f frequency=%0.1f tonespacing=%0.1f synchronize= %d dbsnr=%0.1f trperiod=%0.1f\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,symbolslength,framespersymbol,frequency,tonespacing,synchronize,dbsnr,trperiod);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
//  else printf("%s(%0.1f) Configuration modulator_start: WAS ALLREADY RUNNING\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
}

void Configuration::impl::transceiver_modulator_stop (bool on)
{
  cached_rig_state_.online (true); // we want the rig online
  set_cached_mode ();
  if (cached_rig_state_.tx_audio())
  {
    cached_rig_state_.tx_audio (false);
    cached_rig_state_.quick (on);
//    printf("%s(%0.1f) Configuration #:%d modulator_stop: quick=%d\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),transceiver_command_number_+1,on);
    Q_EMIT set_transceiver (cached_rig_state_, ++transceiver_command_number_);
  }
//  else printf("%s(%0.1f) Configuration modulator_stop: WAS NOT RUNNING\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
}

void Configuration::impl::sync_transceiver (bool /*force_signal*/)
{
//  printf("%s(%0.1f) Configuration sync force: NULL\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
  // pass this on as cache must be ignored
  // Q_EMIT sync (force_signal);
}

void Configuration::impl::handle_transceiver_tciframeswritten (qint64 count)
{
  Q_EMIT self_->transceiver_TCIframesWritten (count);
}

void Configuration::impl::handle_transceiver_tci_mod_active (bool on)
{
  Q_EMIT self_->transceiver_TCImodActive (on);
}

void Configuration::impl::handle_transceiver_update (TransceiverState const& state,
                                                     unsigned sequence_number)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::handle_transceiver_update: Transceiver State #:" << sequence_number << state;
#endif

  // only follow rig on some information, ignore other stuff
  cached_rig_state_.online (state.online ());
  cached_rig_state_.frequency (state.frequency ());
  cached_rig_state_.split (state.split ());

  if (state.online ())
    {
      ui_->test_PTT_push_button->setChecked (state.ptt ());

      if (isVisible ())
        {
          ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: green;}");

          auto const& rig = ui_->rig_combo_box->currentText ();
          auto ptt_method = static_cast<TransceiverFactory::PTTMethod> (ui_->PTT_method_button_group->checkedId ());
          auto CAT_PTT_enabled = transceiver_factory_.has_CAT_PTT (rig);
          ui_->test_PTT_push_button->setEnabled ((TransceiverFactory::PTT_method_CAT == ptt_method && CAT_PTT_enabled)
                                                 || TransceiverFactory::PTT_method_DTR == ptt_method
                                                 || TransceiverFactory::PTT_method_RTS == ptt_method);
        }
    }
  else
    {
//      printf("%s(%0.1f) Configuration #:%d %d transceiver_update close rig\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset(),sequence_number,transceiver_command_number_);
      if (sequence_number == transceiver_command_number_) close_rig ();
    }

  // pass on to clients if current command is processed
  if (sequence_number == transceiver_command_number_)
    {
      TransceiverState reported_state {state};
      // take off calibration & offset
      reported_state.frequency (remove_calibration (reported_state.frequency ()) - current_offset_);

      if (reported_state.tx_frequency ())
        {
          // take off calibration & offset
          reported_state.tx_frequency (remove_calibration (reported_state.tx_frequency ()) - current_tx_offset_);
        }

      Q_EMIT self_->transceiver_update (reported_state);
    }
}

void Configuration::impl::handle_transceiver_failure (QString const& reason)
{
#if WSJT_TRACE_CAT
  qDebug () << "Configuration::handle_transceiver_failure: reason:" << reason;
#endif

//  printf("%s(%0.1f) Configuration transceiver_failure close rig\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
  close_rig ();
  ui_->test_PTT_push_button->setChecked (false);

  if (isVisible ())
    {
      message_box_critical (tr ("Rig failure"), reason);
    }
  else
    {
      // pass on if our dialog isn't active
      Q_EMIT self_->transceiver_failure (reason);
    }
}

void Configuration::impl::close_rig ()
{
  ui_->test_PTT_push_button->setEnabled (false);

  // revert to no rig configured
  if (rig_active_)
    {
      ui_->test_CAT_push_button->setStyleSheet ("QPushButton {background-color: red;}");
      Q_EMIT stop_transceiver ();
      if (is_tci_) QThread::msleep (100);
      for (auto const& connection: rig_connections_)
        {
          disconnect (connection);
        }
      rig_connections_.clear ();
      rig_active_ = false;
//      printf("%s(%0.1f) Configuration running rig closed\n",jtdxtime_->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),jtdxtime_->GetOffset());
    }
}

// load the available audio devices into the selection combo box and
// select the default device if the current device isn't set or isn't
// available
bool Configuration::impl::load_audio_devices (QAudio::Mode mode, QComboBox * combo_box, QAudioDeviceInfo * device)
{
  using std::copy;
  using std::back_inserter;

//  printf("load audio devices: tci:%d %d %d\n",is_tci_,tci_audio_,ui_->tci_audio_check_box->isChecked());
  bool result {false};

  combo_box->clear ();

  int current_index = -1;
  int default_index = -1;
  if (is_tci_ && tci_audio_) {
    default_index = 0;
    QList<QVariant> channel_counts;
    QList<int> scc({1});
    copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));
    combo_box->addItem ("TCI audio", channel_counts);
    current_index = 0;
    return true;
  }
  int extra_items {0};

  auto const& default_device = (mode == QAudio::AudioInput ? QAudioDeviceInfo::defaultInputDevice () : QAudioDeviceInfo::defaultOutputDevice ());

  // deal with special default audio devices on Windows
  if ("Default Input Device" == default_device.deviceName ()
      || "Default Output Device" == default_device.deviceName ())
    {
      default_index = 0;

      QList<QVariant> channel_counts;
      auto scc = default_device.supportedChannelCounts ();
      copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));

      combo_box->addItem (default_device.deviceName (), channel_counts);
      ++extra_items;
      if (default_device == *device)
        {
          current_index = 0;
          result = true;
        }
    }

  Q_FOREACH (auto const& p, QAudioDeviceInfo::availableDevices (mode))
    {
      // convert supported channel counts into something we can store in the item model
      QList<QVariant> channel_counts;
      auto scc = p.supportedChannelCounts ();
      copy (scc.cbegin (), scc.cend (), back_inserter (channel_counts));

      combo_box->addItem (p.deviceName (), channel_counts);
      if (p == *device)
        {
          current_index = combo_box->count () - 1;
        }
      else if (p == default_device)
        {
          default_index = combo_box->count () - 1;
        }
    }
  if (current_index < 0)	// not found - use default
    {
      *device = default_device;
      result = true;
      current_index = default_index;
    }
  combo_box->setCurrentIndex (current_index);

  return result;
}

// enable only the channels that are supported by the selected audio device
void Configuration::impl::update_audio_channels (QComboBox const * source_combo_box, int index, QComboBox * combo_box, bool allow_both)
{
  // disable all items
  for (int i (0); i < combo_box->count (); ++i)
    {
      combo_box->setItemData (i, combo_box_item_disabled, Qt::UserRole - 1);
    }

  Q_FOREACH (QVariant const& v, source_combo_box->itemData (index).toList ())
    {
      // enable valid options
      int n {v.toInt ()};
      if (2 == n)
        {
          combo_box->setItemData (AudioDevice::Left, combo_box_item_enabled, Qt::UserRole - 1);
          combo_box->setItemData (AudioDevice::Right, combo_box_item_enabled, Qt::UserRole - 1);
          if (allow_both)
            {
              combo_box->setItemData (AudioDevice::Both, combo_box_item_enabled, Qt::UserRole - 1);
            }
        }
      else if (1 == n)
        {
          combo_box->setItemData (AudioDevice::Mono, combo_box_item_enabled, Qt::UserRole - 1);
        }
    }
}

void Configuration::impl::set_application_font (QFont const& font)
{
//  qApp->setFont (font);
  QString ss;
    if (qApp->styleSheet ().size ())
    {
      auto sheet = qApp->styleSheet ();
      if (sheet.startsWith("file:///")) {
        sheet.remove ("file:///");
        QFile sf {sheet};
        if (sf.open (QFile::ReadOnly | QFile::Text)) {
            ss = sf.readAll () + ss;
            useDarkStyle_ = true;
            ui_->useDarkStyle_check_box->setChecked (useDarkStyle_);
        }
      }
      else if (useDarkStyle_){
        int lopp = sheet.indexOf("* { font-family:");
        if (lopp > 0) ss = sheet.mid(0,lopp);
        else {
          QFile sf {":/qdarkstyle/dark/darkstyle.qss"};
          if (sf.open (QFile::ReadOnly | QFile::Text))
            ss = sf.readAll () + ss;
          else {
            useDarkStyle_ = false;
            ui_->useDarkStyle_check_box->setChecked (useDarkStyle_);
            ss = "";
          }
        }
      }
      else 
        ss = "";
    }
    else if (useDarkStyle_) {
      QFile sf {":/qdarkstyle/dark/darkstyle.qss"};
      if (sf.open (QFile::ReadOnly | QFile::Text))
        ss = sf.readAll () + ss;
      else {
        useDarkStyle_ = false;
        ui_->useDarkStyle_check_box->setChecked (useDarkStyle_);
        ss = "";
      }
    }
  qApp->setStyleSheet (ss + "* {" + font_as_stylesheet (font) + '}');
  fit_size_limits ();
}

// CE3TSK: see the comment inside; also run once by MainWindow after its widgets and the Wide Graph exist
void Configuration::impl::fit_size_limits ()
{
  /* CE3TSK: the .ui files pin ~30 widgets with hard pixel maximumSize caps chosen for the font
     they were drawn at, so a larger application font cannot grow past them and the text is
     clipped ("Rx 305 Hz" lost the Hz, "GenMsgs" the s). uilimits.h raises each limit to what the
     current font needs - and, for a button, no further than its label needs, which is what keeps
     the layout the width stock JTDX has. */
  for (auto& widget : qApp->topLevelWidgets ())
    {
      JTDX::fit_size_limits (widget);
      widget->updateGeometry ();
    }
}

// load all the supported rig names into the selection combo box
void Configuration::impl::enumerate_rigs ()
{
  ui_->rig_combo_box->clear ();

  auto rigs = transceiver_factory_.supported_transceivers ();

  for (auto r = rigs.cbegin (); r != rigs.cend (); ++r)
    {
      if ("None" == r.key ())
        {
          // put None first
          ui_->rig_combo_box->insertItem (0, r.key (), r.value ().model_number_);
        }
      else
        {
          ui_->rig_combo_box->addItem (r.key (), r.value ().model_number_);
        }
    }

  select_stored_rig ();
}

/* CE3TSK: seat the configured rig in the combo box, and cope with it not being there.

   setCurrentText() on a NON-EDITABLE combo box silently does nothing when the text is absent,
   leaving whatever was selected before - after enumerate_rigs()'s clear() + addItem() that is
   whatever sorted first, "ADAT www.adat.ch ADT-200A".  The configured name really can vanish
   from the list: hamlib renames its own FLRig entry once it has talked to the radio, so
   "FLRig " becomes "FLRig IC-7300(FLRig)", and any re-enumeration inside one process - the
   in-place restart the language menu performs - no longer finds the stored name.

   Silently selecting a DIFFERENT radio is the worst outcome, because accept() then gathers it
   from the combo and write_settings() persists it over the real one.  So: match on the
   manufacturer prefix, which recovers the renamed entry, else fall back to "None".

   Both places that seat the stored rig come through here: enumerate_rigs() at construction,
   and initialize_models(), which runs on every exec() of the settings dialog. */
void Configuration::impl::select_stored_rig ()
{
  ui_->rig_combo_box->setCurrentText (rig_params_.rig_name);
  if (ui_->rig_combo_box->currentText () != rig_params_.rig_name)
    {
      /* an empty prefix matches EVERYTHING - findText ("", MatchStartsWith) returns 0 - so an
         empty stored name would silently select whatever happens to sit first.  That is "None"
         today only because enumerate_rigs () inserts it at 0; go there deliberately instead. */
      auto index = rig_params_.rig_name.trimmed ().isEmpty ()
        ? -1
        : ui_->rig_combo_box->findText (rig_params_.rig_name, Qt::MatchStartsWith);
      if (index < 0)
        {
          index = ui_->rig_combo_box->findText (TransceiverFactory::basic_transceiver_name_);
        }
      if (index >= 0)
        {
          ui_->rig_combo_box->setCurrentIndex (index);
        }
    }
}

void Configuration::impl::fill_port_combo_box (QComboBox * cb)
{
  auto current_text = cb->currentText ();
  cb->clear ();
  Q_FOREACH (auto const& p, QSerialPortInfo::availablePorts ())
    {
      if (!p.portName ().contains ( "NULL" )) // virtual serial port pairs
        {
          // remove possibly confusing Windows device path (OK because
          // it gets added back by Hamlib)
          cb->addItem (p.systemLocation ().remove (QRegularExpression {R"(^\\\\\.\\)"}));
        }
    }
  cb->addItem("USB");
  cb->setEditText (current_text);
}

auto Configuration::impl::apply_calibration (Frequency f) const -> Frequency
{
  return std::llround (frequency_calibration_intercept_
                       + (1. + frequency_calibration_slope_ppm_ / 1.e6) * f);
}

auto Configuration::impl::remove_calibration (Frequency f) const -> Frequency
{
  return std::llround ((f - frequency_calibration_intercept_)
                       / (1. + frequency_calibration_slope_ppm_ / 1.e6));
}

#if !defined (QT_NO_DEBUG_STREAM)
ENUM_QDEBUG_OPS_IMPL (Configuration, DataMode);
ENUM_QDEBUG_OPS_IMPL (Configuration, Type2MsgGen);
#endif

ENUM_QDATASTREAM_OPS_IMPL (Configuration, DataMode);
ENUM_QDATASTREAM_OPS_IMPL (Configuration, Type2MsgGen);

ENUM_CONVERSION_OPS_IMPL (Configuration, DataMode);
ENUM_CONVERSION_OPS_IMPL (Configuration, Type2MsgGen);
