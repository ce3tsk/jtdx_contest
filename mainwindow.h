
// -*- Mode: C++ -*-
#ifndef MAINWINDOW_H
#define MAINWINDOW_H
#ifdef QT5
#include <QtWidgets>
#include "contestignore.h"   // CE3TSK: the contest's five minute skip list
#include "decodepreset.h"
#include "ft2preset.h"   // CE3TSK step 5: FT2's own tiers, in FT4's fields
#include "msk144preset.h"   // CE3TSK 2026-12-18 (MSK144_PLAN.md section 24): MSK144's presets, sets of its additions
#include "q65preset.h"      // CE3TSK 2026-12-27 (Q65_PLAN.md 8x): Q65's presets, the same way
#include "decodebudget.h"   // CE3TSK P7   // CE3TSK
#include "deletedlog.h"   // CE3TSK 2026-10-12: the record of the decodes the prefix-to-grid table deleted
#include "bandhopping.h"   // CE3TSK 2026-10-20: band hopping's rules
#include "decodeorigin.h"   // CE3TSK 2026-10-20: the dial and mode a decode began on
#else
#include <QtGui>
#endif
#include <QThread>
#include <memory>
#include <QPointer>
#include <QTimer>
#include <QElapsedTimer>   // CE3TSK: the update icon's pulse
#include <QList>
#include <QStringList>
#include <QAudioDeviceInfo>
#include <QScopedPointer>
#include <QDir>
#include <QProgressDialog>
#include <QAbstractSocket>
#include <QHostAddress>
#include <QPointer>
#include <QSet>
#include <QHash>
#include <QFuture>
#include <QFutureWatcher>
#include <QFileSystemWatcher>
#include <QClipboard>

#include "NonInheritingProcess.hpp"
#include "AudioDevice.hpp"
#include "commons.h"
#include "Radio.hpp"
#include "waitcall.h"   // CE3TSK 2026-10-21: Wait and Call
#include "stationsync.h"   // CE3TSK 2026-10-23: sync to one station
#include "Modes.hpp"
#include "contestrules.h"
#include "Configuration.hpp"
#include "WSPRBandHopping.hpp"
#include "Transceiver.hpp"
#include "psk_reporter.h"
#include "logbook/logbook.h"
#include "decodedtext.h"
#include "JTDXMessageBox.hpp"
#include "qsohistory.h"
#include "JTDXDateTime.h"
#include "thread_shutdown.hpp"   // CE3TSK: m_audioThread's deleter
#include "msk144decoder.h"       // CE3TSK 2026-11-17: MSK144's decoder, in its own thread (MSK144_PLAN.md step 1a)
#include "q65mode.h"             // CE3TSK 2026-12-01: Q65's numbers and rules (Q65_PLAN.md step 1a)
#include "q65pileup.h"           // CE3TSK 2026-12-14: Q65 Pileup's rules (Q65_PLAN.md 8h)
#include "jttyreceiver.h"        // CE3TSK 2026-12-07: JTTY's receiver, in its own thread (JTTY_PLAN.md step 1a)
#include "jttylines.h"           //   its lines in the two windows
#include "jttymode.h"            //   and the mode's numbers and rules
#include "jttytransmit.h"        // CE3TSK 2026-12-07 (step 2a): what JTTY transmits, the main window's side of it
#include "jttymacros.h"          // CE3TSK 2026-12-08 (step 2b): its macros and keys
#include "rigreport.h"   // CE3TSK 2026-10-15 (3.-107): the rig's band reports and a QSY the PTT held back
#include "receptionspots.h"   // CE3TSK 2026-11-16 (3.-260): what we hear, kept from the program's start for the Reception map
#include "call3file.h"        // (3.-261) CALL3.TXT by call, for where a station we hear is
#include "gridfill.h"         // CE3TSK 2026-11-23 (3.-283): a QSO's missing grid filled before it is logged
#include "eqslmembers.h"      // (3.-283, stage 2) eQSL's member list, one of its sources
#include "clublogusers.h"     // (3.-283, stage 4) Club Log's users file, another
#include "alltxtnotice.h"     // CE3TSK 2026-12-13 (3.-390): ALL.TXT cannot be written - said once


//--------------------------------------------------------------- MainWindow
namespace Ui {
  class MainWindow;
}

class QProcessEnvironment;
class QSettings;
class QNetworkAccessManager;
class FoxVerifier;   /* CE3TSK */
class UpdateChecker;   // CE3TSK
class QToolButton;   // CE3TSK
class QLineEdit;
class QMessageBox;   // CE3TSK 2026-11-13 (3.-253's review 1)
class ExportCabrillo;
class QFont;
class QHostInfo;
namespace log_backup { struct Result; }   // CE3TSK 2026-12-13: logbackup.h
class WideGraph;
class FastGraph;   // CE3TSK 2026-11-17 (MSK144_PLAN.md step 1b): WSJT-X's Fast Graph
class LogQSO;
class Transceiver;
class MessageClient;
class QTime;
class WSPRBandHopping;
class HelpTextWindow;
class EQSL;
class WSPRNet;
class SoundOutput;
class Modulator;
class JttyTxStream;
class QPlainTextEdit;
class QCheckBox;
class QSpinBox;
class DisplayText;
class QHBoxLayout;
class QVBoxLayout;
class SoundInput;
class Detector;
class DecodedText;
class AltLayout;   // CE3TSK 2026-10-20: View > Alternative layout
class ReceptionMap;   // CE3TSK 2026-11-16: View > Reception map (TODO.md 3.-260)
class Q65CallersWindow;   // CE3TSK 2026-12-14: View > Q65 Pileup callers (Q65_PLAN.md 8h, P3)
class MainWindow : public QMainWindow
{
  Q_OBJECT;

public:
  using Frequency = Radio::Frequency;
  using FrequencyDelta = Radio::FrequencyDelta;
  using Mode = Modes::Mode;

  // Multiple instances: call MainWindow() with *thekey
  explicit MainWindow(bool multiple, QSettings *, QSharedMemory *shdmem,
                      unsigned downSampleFactor, QNetworkAccessManager * network_manager,
                      QProcessEnvironment const&, QWidget *parent = 0);
  ~MainWindow();

public slots:
  void showSoundInError(const QString& errorMsg);
  void showSoundOutError(const QString& errorMsg);
  void audioOutputStarted (qint64 ms);   // CE3TSK 2026-12-08: the sound output's own start, for ALL.TXT's debug lines
  void showStatusMessage(const QString& statusMsg);
  void dataSink(qint64 frames);
  void tci_mod_active(bool on) {m_tci_mod_active = on;}
  void diskDat();
  void freezeDecode(int n);
  void guiUpdate();
  void doubleClickOnCall(bool alt, bool ctrl);
  void doubleClickOnCall2(bool alt, bool ctrl);
  void readFromStdout();
  void process_Auto();
  void p1ReadFromStdout();
  void setXIT(int n, Frequency base = 0u);
  void setFreq4(int rxFreq, int txFreq);
  void setRxFreq4(int rxFreq);
  void filter_on();
  void toggle_filter();
  void escapeHalt();

protected:
  virtual void keyPressEvent( QKeyEvent *e );
  void  closeEvent(QCloseEvent*);
  void childEvent(QChildEvent *) override;
  virtual bool eventFilter(QObject *object, QEvent *event);
  virtual void resizeEvent(QResizeEvent *event);
  void changeEvent (QEvent *event) override;   // CE3TSK: the pane floor follows a font or style change
  virtual void showEvent(QShowEvent *event);   // CE3TSK: where the splitter's share is first read
  virtual void mousePressEvent(QMouseEvent *event);

private slots:
  void on_tx1_editingFinished();
  void on_tx2_editingFinished();
  void on_tx3_editingFinished();
  void on_tx4_editingFinished();
  void on_tx5_currentTextChanged (QString const&);
  void on_tx5_currentIndexChanged(int index);
  void on_tx6_editingFinished();
  void on_wantedCall_textChanged(const QString &arg1);
  void on_wantedCountry_textChanged(const QString &arg1);
  void on_wantedPrefix_textChanged(const QString &arg1);
  void on_wantedGrid_textChanged(const QString &arg1);
  void on_directionLineEdit_textChanged(const QString &arg1);
  void on_direction1LineEdit_textChanged(const QString &arg1);
  void on_directionLineEdit_editingFinished();    /* CE3TSK: a word being typed is taken on Enter or on leaving the box */
  void on_direction1LineEdit_editingFinished();
  void on_spotLineEdit_textChanged(const QString &text);
  void on_propLineEdit_textChanged(const QString &text);
  void on_actionSettings_triggered();
  void on_monitorButton_clicked (bool);
  void on_swlButton_clicked (bool);
  void on_filterButton_clicked (bool);
  void on_AGCcButton_clicked (bool);
  void on_actionAbout_triggered();
  void on_actionCheck_for_updates_triggered();   // CE3TSK
  void on_enableTxButton_clicked (bool);
  void on_stopTxButton_clicked();
  void on_stopButton_clicked();
  void on_AnsB4Button_clicked (bool);
  void on_singleQSOButton_clicked (bool);
  void on_bypassButton_clicked (bool);
  void on_pbSpotDXCall_clicked ();  
  void on_actionJTDX_Web_Site_triggered();
  void on_actionWide_Waterfall_triggered();
  void on_actionFast_Graph_triggered();   // CE3TSK 2026-11-17
  void on_actionReception_map_triggered ();   // CE3TSK 2026-11-16 (TODO.md 3.-260)
  void on_actionQ65_Pileup_callers_triggered ();          // CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3)
  void on_actionErase_list_of_Q65_callers_triggered ();   //   and File > Erase list of Q65 callers
  void on_actionUse_dark_style_triggered (bool checked);   // CE3TSK
  void on_actionMode_buttons_toggled (bool checked);   // CE3TSK
  void on_actionBand_buttons_toggled (bool checked);   // CE3TSK
  void on_actionBand_mode_buttons_toggled (bool checked);   // CE3TSK 2026-09-28
  void on_actionNarrow_controls_toggled (bool checked);   // CE3TSK
  void on_actionAlternative_layout_toggled (bool checked);   // CE3TSK 2026-10-20
  void on_actionOpen_triggered();
  void on_actionConvert_bit_depth_triggered();   /* CE3TSK */
  void on_actionOpen_next_in_directory_triggered();
  void on_actionDecode_remaining_files_in_directory_triggered();
  void on_actionDelete_all_wav_files_in_SaveDir_triggered();
  void on_actionOpen_log_directory_triggered ();
  void on_actionExport_Cabrillo_log_triggered ();   // CE3TSK 2026-11-05
  void on_actionNone_triggered();
  void on_actionSave_all_triggered();
  void on_actionEnglish_triggered();
  void on_actionEstonian_triggered();
  void on_actionRussian_triggered();
  void on_actionPolish_triggered();
  void on_actionPortuguese_triggered();
  void on_actionPortuguese_BR_triggered();
  void on_actionCatalan_triggered();
  void on_actionCroatian_triggered();
  void on_actionDanish_triggered();
  void on_actionDutch_triggered();
  void on_actionHungarian_triggered();
  void on_actionSpanish_triggered();
  void on_actionSwedish_triggered();
  void on_actionFrench_triggered();
  void on_actionItalian_triggered();
  void on_actionGerman_triggered();
  void on_actionKorean_triggered();
  void on_actionLatvian_triggered();
  void on_actionChinese_simplified_triggered();
  void on_actionChinese_traditional_triggered();
  void on_actionJapanese_triggered();
  void on_actionCallNone_toggled(bool checked);
  void on_actionCallFirst_toggled(bool checked);
  void on_actionCallMid_toggled(bool checked);
  void on_actionCallEnd_toggled(bool checked);
  void on_actionCallPriorityAndSearchCQ_toggled(bool checked);
  void on_actionMaxDistance_toggled(bool checked);
  void on_actionAnswerWorkedB4_toggled(bool checked);
  void on_actionCallWorkedB4_toggled(bool checked);
  void on_actionCallHigherNewCall_toggled(bool checked);
  void on_actionSingleShot_toggled(bool checked);
  void on_actionAutoFilter_toggled(bool checked);
  void on_actionEnable_hound_mode_toggled(bool checked);
  void on_actionUse_TX_frequency_jumps_triggered(bool checked);
  void on_actionSuperFox_mode_toggled(bool checked);   /* CE3TSK: SuperFox receive, SUPERFOX_PLAN.md */
  void on_actionVerify_Fox_online_toggled(bool checked);   /* CE3TSK: the Fox verifier, SUPERFOX_PLAN.md M2 */
  void on_actionWait_and_Call_toggled (bool checked);   // CE3TSK 2026-10-21: Wait and Call (waitcall.h)
  void on_actionMTAuto_triggered();
  void on_actionMT1_triggered();
  void on_actionMT2_triggered();
  void on_actionMT3_triggered();
  void on_actionMT4_triggered();
  void on_actionMT5_triggered();
  void on_actionMT6_triggered();
  void on_actionMT7_triggered();
  void on_actionMT8_triggered();
  void on_actionMT9_triggered();
  void on_actionMT10_triggered();
  void on_actionMT11_triggered();
  void on_actionMT12_triggered();
  void on_actionMT13_triggered();
  void on_actionMT14_triggered();
  void on_actionMT15_triggered();
  void on_actionMT16_triggered();
  void on_actionMT17_triggered();
  void on_actionMT18_triggered();
  void on_actionMT19_triggered();
  void on_actionMT20_triggered();
  void on_actionMT21_triggered();
  void on_actionMT22_triggered();
  void on_actionMT23_triggered();
  void on_actionMT24_triggered();
  void on_actionAcceptUDPCQ_triggered();
  void on_actionAcceptUDPCQ73_triggered();
  void on_actionAcceptUDPAny_triggered();
  void on_actionDisableTx73_toggled(bool checked);
  void on_actionShow_tooltips_main_window_toggled(bool checked);
  void on_actionColor_Tx_message_buttons_toggled(bool checked);
  void on_actionCallsign_to_clipboard_toggled(bool checked);
  void on_actionCrossband_160m_HL_toggled(bool checked);
  void on_actionShow_messages_decoded_from_harmonics_toggled(bool checked);
  void on_actionMyCallRXFwindow_toggled(bool checked);
  void on_actionWantedCallRXFwindow_toggled(bool checked);
  void on_actionFT8SensMin_toggled(bool checked);
  void on_actionlowFT8thresholds_toggled(bool checked);
  void setDecodeBandwidthAction();   // CE3TSK: Decode -> FT8 decoding -> decode bandwidth
  void setDecodeMenuColours();   // CE3TSK: the Presets (green), RX (blue) and TX background (red) submenus, per the dark style
  void markRecommendedPresets();   // CE3TSK: the tiers of DECODE_RECIPE_PLAN.md section 13 in the presets submenu (dot, bold, tier prefix)
  void on_actionFT8DeepOSD_toggled(bool checked);   // CE3TSK
  void on_actionFT8TwoSlicings_toggled(bool checked);   // CE3TSK
  void on_actionFT8AltPass_toggled(bool checked);   // CE3TSK
  void on_actionFT8Neural_toggled(bool checked);   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network
  void on_actionFT4Neural_toggled(bool checked);   // CE3TSK 2026-12-31 (TODO.md 3.-448): FT4's and FT2's
  void on_actionFT2Neural_toggled(bool checked);
  void on_actionFT4AltPass_toggled(bool checked);   // CE3TSK: FT4 expert
  void on_actionFT4DeepOSD_toggled(bool checked);   // CE3TSK item 58
  void on_actionFT4EnsembleOff_triggered();   // CE3TSK: FT4 ensemble members, as FT8 counts its own
  void on_actionFT4Ensemble1_triggered();
  void on_actionFT4Ensemble2_triggered();
  void on_actionFT4Ensemble3_triggered();
  void on_actionFT4Ensemble4_triggered();
  void on_actionFT4Ensemble5_triggered();
  void on_actionFT4Ensemble6_triggered();
  void on_actionFT4TwoSlicings_toggled(bool checked);   // CE3TSK
  void setFT4EnsembleAction();
  void setFT4BgEnsembleAction();   // CE3TSK item 59
  void setFT4BgEffortAction();   // CE3TSK item 69
  void on_actionFT4BgFast_triggered();
  void on_actionFT4BgMedium_triggered();
  void on_actionFT4BgDeep_triggered();
  void on_actionFT4BgAltPass_toggled(bool checked);
  void on_actionFT4BgDeepOSD_toggled(bool checked);
  void on_actionFT4BgTwoSlicings_toggled(bool checked);
  void on_actionFT4BgResidual_toggled(bool checked);   // CE3TSK item 72
  void on_actionFT4BgEnabled_toggled(bool checked);   // CE3TSK item 74
  void on_actionFT4RXfLow_triggered();   // CE3TSK item 75
  void on_actionFT4RXfMedium_triggered();
  void on_actionFT4RXfHigh_triggered();
  void on_actionFT4BgRXfLow_triggered();
  void on_actionFT4BgRXfMedium_triggered();
  void on_actionFT4BgRXfHigh_triggered();
  void setFT4RXfActions();
  void on_actionFT4SensStd_triggered();
  void on_actionFT4SensLow_triggered();
  void setFT4SensAction();
  void on_actionFT4EnsembleAuto_triggered();   // CE3TSK item 73: members by thread count
  void on_actionFT4EnsembleBudget_triggered();   // CE3TSK item 80: members by the RX budget
  void on_actionFT4BgEnsembleAuto_triggered();
  void on_actionFT4BgSensStd_triggered();
  void on_actionFT4BgSensLow_triggered();
  void setFT4BgSensAction();
  int ft4Threads() const;   // the decoder's thread count, for the ladders
  void on_actionFT4BgEnsembleOff_triggered();
  void on_actionFT4BgEnsemble1_triggered();
  void on_actionFT4BgEnsemble2_triggered();
  void on_actionFT4BgEnsemble3_triggered();
  void on_actionFT4BgEnsemble4_triggered();
  void on_actionFT4BgEnsemble5_triggered();
  void on_actionFT4BgEnsemble6_triggered();
  void on_actionFT2PresetFast_triggered();        // CE3TSK step 5: FT2's tiers
  void on_actionFT2PresetDefault_triggered();
  void on_actionFT2PresetRecommended_triggered();
  void on_actionFT2PresetMaxEffort_triggered();
  void on_actionFT2BgEnabled_toggled(bool checked);
  void on_actionFT2EnsembleOff_triggered();
  void on_actionFT2EnsembleAuto_triggered();
  void on_actionFT2EnsembleBudget_triggered();
  void on_actionFT2BgEnsembleOff_triggered();
  void on_actionFT2BgEnsemble3_triggered();
  void on_actionFT2BgEnsemble6_triggered();
  void on_actionFT2BgEnsembleAuto_triggered();
  void on_actionFT4PresetFast_triggered();        // CE3TSK: FT4 presets, as FT8 has them (item 67: FT8's tiers)
  void on_actionFT4PresetDefault_triggered();
  void on_actionFT4PresetBestPower_triggered();
  void on_actionFT4PresetRecommended_triggered();
  void on_actionFT4PresetMaxDecodes_triggered();
  void on_actionFT4PresetMaxEffort_triggered();
  void applyFT2Preset (FT2Preset p);   // CE3TSK step 5: FT2's four tiers
  void on_actionMSK144PresetDefault_triggered();      // CE3TSK 2026-12-18 (MSK144_PLAN.md section 24): MSK144's six presets
  void on_actionMSK144PresetBestValue_triggered();
  void on_actionMSK144PresetRecommended_triggered();
  void on_actionMSK144PresetHigh_triggered();
  void on_actionMSK144PresetHigher_triggered();
  void on_actionMSK144PresetMost_triggered();
  void applyMSK144Preset (MSK144Preset p);
  void markMSK144Presets();
  void refreshMSK144Preset();
  void on_actionQ65PresetDefault_triggered();      // CE3TSK 2026-12-27 (Q65_PLAN.md 8x): Q65's five presets
  void on_actionQ65PresetBestValue_triggered();
  void on_actionQ65PresetRecommended_triggered();
  void on_actionQ65PresetHigh_triggered();
  void on_actionQ65PresetMost_triggered();
  void applyQ65Preset (Q65Preset p);
  void markQ65Presets();
  void refreshQ65Preset();
  void markFT2Presets();
  void refreshFT2Preset();
  void setFT2EnsembleActions();
  void applyFT4Preset (FT4Preset p);
  void refreshFT4Preset();
  FT4Recipe currentFT4Recipe () const;   // CE3TSK: the FT4 controls as one recipe (built at two sites before)
  void markFT4Presets();   // CE3TSK item 67: the tiers in the FT4 presets submenu (dot, bold, tier prefix), as markRecommendedPresets does for FT8
  void on_actionFT8EnsembleOff_triggered();   // CE3TSK: ensemble effort
  void on_actionFT8EnsembleAuto_triggered();
  void on_actionFT8EnsembleBudget_triggered();   // CE3TSK P8
  void on_actionFT8Ensemble1_triggered();
  void on_actionFT8Ensemble2_triggered();
  void on_actionFT8Ensemble3_triggered();
  void on_actionFT8Ensemble4_triggered();
  void on_actionFT8Ensemble5_triggered();
  void setEnsembleEffortAction();
  void on_actionFT8BgOff_triggered();   // CE3TSK: TX background (pipeline ensemble) - ensemble effort
  void on_actionFT8BgAuto_triggered();
  void on_actionFT8Bg1_triggered();
  void on_actionFT8Bg2_triggered();
  void on_actionFT8Bg3_triggered();
  void on_actionFT8Bg4_triggered();
  void on_actionFT8Bg5_triggered();
  void on_actionFT8BgEnabled_toggled(bool checked);   // CE3TSK: TX background - its recipe
  void on_actionFT8BgSWL_toggled(bool checked);
  void on_actionBgCycles3_triggered();
  void on_actionBgCycles4_triggered();
  void on_actionBgCycles5_triggered();
  void on_actionBgCycles6_triggered();
  void on_actionBgCycles7_triggered();
  void on_actionBgCycles8_triggered();
  void on_actionBgCycles9_triggered();
  void on_actionBgSWLcycles3_triggered();
  void on_actionBgSWLcycles4_triggered();
  void on_actionBgSWLcycles5_triggered();
  void on_actionBgSWLcycles6_triggered();
  void on_actionBgSWLcycles7_triggered();
  void on_actionBgSWLcycles8_triggered();
  void on_actionBgSWLcycles9_triggered();
  void on_actionBgRXfLow_triggered();
  void on_actionBgRXfMedium_triggered();
  void on_actionBgRXfHigh_triggered();
  void on_actionBgSensMin_triggered();
  void on_actionBgSensLow_triggered();
  void on_actionBgSensSubpass_triggered();
  void on_actionFT8BgDeepOSD_toggled(bool checked);
  void on_actionFT8BgTwoSlicings_toggled(bool checked);
  void on_actionFT8BgAltPass_toggled(bool checked);
  void on_actionFT8BgClassic_toggled(bool checked);
  void setBackgroundActions();
  void abortTxBackground(QString const& reason, Frequency dial, QString const& mode);   // CE3TSK: band/mode change stops the background
  void updateDecodeLabel();
  void on_actionFT8PresetPipeline_triggered();
  void on_actionFT8PresetPipelineFull_triggered();
  void on_actionFT8PresetPipelineRun_triggered();
  void on_actionFT8PresetDefault_triggered();   // CE3TSK
  void on_actionFT8PresetMaxDecodes_triggered();
  void on_actionFT8PresetPipelineLight_triggered();   // CE3TSK P10
  void on_actionFT8PresetMaxEfficiency_triggered();
  void applyDecodePreset(DecodePreset p);   // CE3TSK
  /* CE3TSK 2026-09-22: a recipe onto the controls of both phases (what applyDecodePreset does for a named one), and
     the PARKED recipe of S-Hound mode: the operator, "during superfox mode there cannot be any preset chosen ...
     the default 3 cycles preset can be used and the previously chosen preset gets parked" - the Fox's period has no
     TX background. Parked on the way in (and again at the end of readSettings, which brings the mode in before it
     has read the decoding controls), handed back on the way out and before writeSettings writes the controls. */
  void applyDecodeRecipe(DecodeRecipe const& r, int rxEnsembleEffort, bool earlyStart, bool wideDxSearch);
  void parkDecodePreset(bool park);
  void refreshDecodePreset();
  void updateTimingLamps();   // CE3TSK: the RX / TX timing lamps
  void fitDecodeLabels();     // CE3TSK: keep the header line tall enough for the text it holds
  void on_actionFT8subpass_toggled(bool checked);
  void on_actionFT8EarlyStart_toggled(bool checked);
  void on_actionFT8WidebandDXCallSearch_toggled(bool checked);
  void on_actionBypass_text_filters_on_RX_frequency_toggled(bool checked);
  void on_actionBypass_all_text_filters_toggled(bool checked);
  void on_actionHide_clear_phantom_messages_toggled (bool checked);   // CE3TSK 2026-10-23 (m_hideClearPhantoms below)
  void on_actionEnable_main_window_popup_toggled(bool checked);
  void on_actionAutoErase_toggled(bool checked);
  void on_actionEraseWindowsAtBandChange_toggled(bool checked);
  void on_actionReport_message_priority_toggled(bool checked);
  void on_actionKeyboard_shortcuts_triggered();
  void on_actionSpecial_mouse_commands_triggered();
  void on_actionCopyright_Notice_triggered();
  void on_DecodeButton_clicked (bool);
  void decode();
  void decodeBusy(bool b);
  void on_EraseButton_clicked();
  void on_ClearDxButton_clicked();
  void on_txb1_clicked();
  void on_TxMinuteButton_clicked(bool checked);
  void on_rrrCheckBox_stateChanged(int arg1);
  void on_rrr1CheckBox_stateChanged(int arg1);
  void set_ntx(int n);
  void on_txb2_clicked();
  void on_txb3_clicked();
  void on_txb4_clicked();
  void on_txb5_clicked();
  void on_txb6_clicked();
  void on_lookupButton_clicked();
  void on_addButton_clicked();
  void on_dxCallEntry_textChanged(const QString &arg1);
  void on_dxGridEntry_textChanged(const QString &arg1);
  void on_genStdMsgsPushButton_clicked();
  void on_logQSOButton_clicked();
  void on_actionJT9_triggered();
  void on_actionT10_triggered();
  void on_actionFT4_triggered();
  void on_actionFT2_triggered();   // CE3TSK
  void on_actionMSK144_triggered();   // CE3TSK 2026-11-17
  void on_actionQ65_triggered();      // CE3TSK 2026-12-01
  void on_actionJTTY_triggered();     // CE3TSK 2026-12-07
  void on_actionFT8_triggered();
  void on_actionJT65_triggered();
  void on_actionJT9_JT65_triggered();
  void on_TxFreqSpinBox_valueChanged(int arg1);
  void on_actionSave_decoded_triggered();
  void on_actionQuickDecode_triggered();
  void on_actionMediumDecode_triggered();
  void on_actionDeepestDecode_triggered();
  void on_actionDecFT8cycles3_triggered();
  void on_actionDecFT8cycles4_triggered();
  void on_actionDecFT8cycles5_triggered();
  void on_actionDecFT8cycles6_triggered();
  void on_actionDecFT8cycles7_triggered();
  void on_actionDecFT8cycles8_triggered();
  void on_actionDecFT8cycles9_triggered();
  void on_actionDecFT8SWLcycles3_triggered();
  void on_actionDecFT8SWLcycles4_triggered();
  void on_actionDecFT8SWLcycles5_triggered();
  void on_actionDecFT8SWLcycles6_triggered();
  void on_actionDecFT8SWLcycles7_triggered();
  void on_actionDecFT8SWLcycles8_triggered();
  void on_actionDecFT8SWLcycles9_triggered();
  void on_actionRXfLow_triggered();
  void on_actionRXfMedium_triggered();
  void on_actionRXfHigh_triggered();
  void on_actionFT4fast_triggered();
  void on_actionFT4medium_triggered();
  void on_actionFT4deep_triggered();
  void on_actionSwitch_Filter_OFF_at_sending_73_triggered(bool checked);
  void on_actionSwitch_Filter_OFF_at_getting_73_triggered(bool checked);
  void bumpFqso(int n);
  void on_actionErase_ALL_TXT_triggered();
  void on_actionErase_wsjtx_log_adi_triggered();
  void on_actionOpen_wsjtx_log_adi_triggered();
  void startTx2();
  void stopTx();
  void stopTx2();
  void on_pbCallCQ_clicked();
  void on_pbAnswerCaller_clicked();
  void on_pbSendRRR_clicked();
  void on_pbAnswerCQ_clicked();
  void on_pbSendReport_clicked();
  void on_pbSend73_clicked();
  void on_rbGenMsg_clicked(bool checked);
  void on_rbFreeText_clicked(bool checked);
  void on_freeTextMsg_currentTextChanged (QString const&);
  void on_freeTextMsg_currentIndexChanged(int index);
  void on_rptSpinBox_valueChanged(int n);
  void killFile();
  void set_language(QString const& lang);
  void on_tuneButton_clicked (bool);
  void on_pbR2T_clicked();
  void on_pbT2R_clicked();
  void acceptQSO2(QDateTime const&, QString const& call, QString const& grid
                  , Frequency dial_freq, QString const& mode
                  , QString const& rpt_sent, QString const& rpt_received
                  , QString const& tx_power, QString const& comments
                  , QString const& name, QDateTime const&, QString const& eqslcomments
                  , QString const& prop_mode, QString const& satellite, QString const& sat_mode, QString const& freq_rx
                  , QByteArray const& myadif2);
  void on_bandComboBox_currentIndexChanged (int index);
  void on_bandComboBox_activated (int index);
  void on_readFreq_clicked();
  void on_pbTxMode_clicked();
  void on_RxFreqSpinBox_valueChanged(int n);
  void on_candListSpinBox_valueChanged(int n);
  void on_pbTxLock_clicked(bool);
  void on_skipTx1_clicked(bool checked);
  void on_skipGrid_clicked(bool checked);
  void on_outAttenuation_valueChanged (int);
  void rigOpen ();
  void handle_transceiver_update (Transceiver::TransceiverState const&);
  void handle_transceiver_failure (QString const& reason);
  void on_actionShort_list_of_add_on_prefixes_and_suffixes_triggered();
  void band_changed (Frequency);
  void monitor (bool);
  void monitorForTx (bool);   // CE3TSK 2026-11-18: for our own transmission (MSK144: no new run)
  void stop_tuning ();
  void stopTuneATU();
  void enableTx_mode(bool);
  void enableTxButton_off();
  void on_hintButton_clicked(bool);
  void on_HoundButton_clicked(bool);
  void on_AutoTxButton_clicked(bool);
  void on_AutoSeqButton_clicked(bool);
  void networkError (QString const&);
  void statusUpdate () const;
  void add_child_to_event_filter (QObject *);
  void remove_child_from_event_filter (QObject *);
  void txwatchdog (bool triggered);
  void update_watchdog_label ();
  void on_cbMenus_toggled(bool b);
  void on_cbShowWanted_toggled(bool b);
  void on_cbShowSpot_toggled(bool b);
  void dynamicButtonsInit();
  void on_actionWSPR_2_triggered();
  void on_TxPowerComboBox_currentIndexChanged(const QString &arg1);
  void on_sbTxPercent_valueChanged(int n);
  void on_cbUploadWSPR_Spots_toggled(bool b);
  void WSPR_config(bool b);
  void uploadSpots();
  void TxAgain();
  void RxQSY();
  void uploadResponse(QString response);
  void on_WSPRfreqSpinBox_valueChanged(int n);
  void on_pbTxNext_clicked(bool b);
  void set_scheduler(QString const& band,bool mixed);
  void haltTx(QString reason);
  void haltTxTuneTimer();
  void logChanged();
  void dataFilesUpdated ();   // CE3TSK
  bool stdCall(QString const& w);
  void ScrollBarPosition(int n);
  void on_S_meter_button_clicked(bool checked);

private:
  Q_SIGNAL void initializeAudioOutputStream (QAudioDeviceInfo,
      unsigned channels, unsigned msBuffered) const;
  Q_SIGNAL void stopAudioOutputStream () const;
  Q_SIGNAL void startAudioInputStream (QAudioDeviceInfo const&,
      int framesPerBuffer, AudioDevice * sink,
      unsigned downSampleFactor, AudioDevice::Channel) const;
  Q_SIGNAL void suspendAudioInputStream () const;
  Q_SIGNAL void resumeAudioInputStream () const;
  Q_SIGNAL void startDetector (AudioDevice::Channel) const;
  Q_SIGNAL void FFTSize (unsigned) const;
  Q_SIGNAL void mskWindow (Msk144Window const&) const;   // CE3TSK 2026-11-17: a window for the MSK144 decoder's thread
  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): to the Detector, in the audio thread, and to JTTY's receiver, in its own
  Q_SIGNAL void jttyContinuous (bool on, quint64 context) const;
  Q_SIGNAL void jttyEnd (int reason) const;
  Q_SIGNAL void jttyFile (QVector<qint16> const& samples, quint64 run, quint64 context, qint64 anchorUtcMs) const;
  // (step 2a) to JTTY's audio device, in the audio thread: play the queue of this transmission; stop
  Q_SIGNAL void jttyStartStream (TxAudioQueueEpoch epoch, SoundOutput * stream, AudioDevice::Channel channel) const;
  Q_SIGNAL void jttyEndStream () const;
  Q_SIGNAL void detectorClose () const;
  Q_SIGNAL void finished () const;
  Q_SIGNAL void transmitFrequency (double) const;
  Q_SIGNAL void endTransmitMessage (bool quick = false) const;
  Q_SIGNAL void tune (bool = true) const;
  Q_SIGNAL void sendMessage (unsigned symbolsLength, double framesPerSymbol,
      double frequency, double toneSpacing,
      SoundOutput *, AudioDevice::Channel = AudioDevice::Mono,
      bool synchronize = true, double dBSNR = 99., int TRperiod=60) const;
  Q_SIGNAL void outAttenuationChanged (qreal) const;
  Q_SIGNAL void toggleShorthand () const;

private:
  void hideMenus (bool b);

  JTDXDateTime * m_jtdxtime;
  QProcessEnvironment const& m_env;
  QDir m_dataDir;
  bool m_valid;
  QString m_revision;
  bool m_multiple;
  QSettings * m_settings;

  QScopedPointer<Ui::MainWindow> ui;

  // other windows
  Configuration m_config;
  WSPRBandHopping m_WSPR_band_hopping;
  bool m_WSPR_tx_next;
  JTDXMessageBox m_rigErrorMessageBox;

  QScopedPointer<WideGraph> m_wideGraph;
  QScopedPointer<FastGraph> m_fastGraph;   // CE3TSK 2026-11-17: MSK144's picture of the period (step 1b)
  QScopedPointer<ReceptionMap> m_receptionMap;   // CE3TSK 2026-11-16 (TODO.md 3.-260): made when first opened
  QPointer<Q65CallersWindow> m_q65CallersWindow;   // CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): made when first opened
  reception_spots::HeardLog m_heardLog;          // (stage 3) the stations WE hear, from our own decodes - kept from the start, window or no window
  long long m_heardPruned {0};                   //   the minute it was last pruned in
  call3_file::Index m_call3Index;                //   CALL3.TXT by call (3.-261), read when the map first asks where a call is
  bool m_call3Read {false};
  QString localGridOf (QString const& call);     //   a call's grid as the program itself knows it: its log, then CALL3.TXT
  // CE3TSK 2026-11-23 (TODO.md 3.-283, GRID_FILL_PLAN.md): a grid for a QSO that gave none, from the sources in their
  // order - what the call sent earlier, heard by this program; the locator it reports to PSK Reporter - or none (gridfill.h)
  grid_fill::Fill missingGrid (QString const& call);
  // (stage 2) eQSL's member list (eqslmembers.h): read at the first log init and after each data file download
  void readEqslMembers ();
  void eqslMembersUpdated ();     // (3.-293) the list downloaded: read alone, at the next quiet moment
  bool m_eqslMembersDue {false};
  QHash<QString, eqsl_members::Member> m_eqslMembers;
  bool m_eqslMembersRead {false};
  // (stage 3) QRZ.com's XML data: asked as a QSO with no grid starts, once a call a run; its answers, "" for none
  void askQrzGrid (QString const& call);
  QHash<QString, QString> m_qrzGrids;
  QSet<QString> m_qrzAsked;
  // (stage 4) Club Log's users file's small file (clublogusers.h): read with eQSL's list, and after each download of it
  void readClublogUsers ();
  QHash<QString, club_log_users::Member> m_clublogUsers;
  QScopedPointer<LogQSO> m_logDlg;
  QPointer<ExportCabrillo> m_exportCabrillo;   // CE3TSK 2026-11-05: open or not, and one at a time
  QScopedPointer<HelpTextWindow> m_shortcuts;
  QScopedPointer<HelpTextWindow> m_prefixes;
  QScopedPointer<HelpTextWindow> m_mouseCmnds;

  Transceiver::TransceiverState m_rigState;
  Frequency  m_lastDialFreq;
  QString m_lastBand;
  Frequency  m_callingFrequency;
  Frequency  m_dialFreqRxWSPR;  // best guess at WSPR QRG

  Detector * m_detector;
  unsigned m_FFTSize;
  SoundInput * m_soundInput;
  Modulator * m_modulator;
  SoundOutput * m_soundOutput;
  int m_rx_audio_buffer_frames;
  int m_tx_audio_buffer_frames;
  int m_outAttenuation = 225;
  /* CE3TSK: has m_outAttenuation actually reached the slider yet?  The stored power is only
     applied once the rig reports a frequency (band_changed / displayDialFrequency), but it
     used to be written back from the slider unconditionally - so a session where the rig
     never came up saved the .ui default of 1 over it, and poisoned the per-band memories
     with 1 as well.  Seen after an in-place language restart. */
  bool m_outAttenuationRestored = false;
  int m_outAttenuationPreTune = -1;   // CE3TSK: the drive to come back to when a tune ends, -1 = none captured
  void restoreTxLevel ();   // CE3TSK 2026-12-01 (TODO.md 3.-329): at the program's start - band_changed () never ran on a band the mode has no row for
  // CE3TSK 2026-09-26: owned through a deleter that stops the thread within a bound, and leaves
  // it running if it is stuck in CoreAudio (thread_shutdown.hpp) - destroying a running QThread
  // member is fatal. The deleter also runs if the constructor throws after start ().
  std::unique_ptr<QThread, thread_shutdown::stop_and_delete> m_audioThread {
    new QThread, thread_shutdown::stop_and_delete {thread_shutdown::audio_msecs, "Audio"}};
  QClipboard *clipboard = QGuiApplication::clipboard();

  double  m_TRperiod;

  qint64  m_msErase;
  qint64  m_secBandChanged;
  qint64  m_secTxStopped;
  qint64  m_msDecStarted;
  Frequency m_freqNominal;
  Frequency m_freqTxNominal;
  quint64  m_lastDisplayFreq;
  quint64  m_mslastTX;
  quint64  m_mslastMon;
  quint64  m_msDecoderStarted;   /* CE3TSK: when the current decode was requested, for the recovery watchdog */

  qint32  m_waterfallAvg;
  qint32  m_ntx;
  qint32  m_addtx;
  qint32  m_nlasttx;
  qint32  m_lapmyc;
  qint32  m_delay;
  qint32  m_timeout;
  qint32  m_XIT;
  qint32  m_ndepth;
  qint32  m_ncandthin;
  qint32  m_nFT8Cycles;
  qint32  m_nFT8SWLCycles;
  qint32  m_nFT8RXfSens;
  qint32  m_nFT4depth;
  qint32  m_sec0;
  qint32  m_RxLog;
  qint32  m_nutc0;
  qint32  m_ntr;
  qint32  m_tx;
  qint32  m_hsym;
  qint32  m_nsps;
  qint32  m_hsymStop;
  qint32  m_ncw;
  qint32  m_secID;
  qint32  m_dBm;
  qint32  m_pctx;
  qint32  m_nseq;
  qint32  m_nWSPRdecodes;
  qint32  m_used_freq;
  qint32  m_nguardfreq;
  qint32  m_idleMinutes;
  qint32  m_oldTx5Index;
  qint32  m_oldFreeMsgIndex;
  qint32  m_ft8threads;
  qint32  m_acceptUDP;
  qint32  m_lastCallingFreq;
  qint32  m_saveWav;
  qint32  m_callMode;
  qint32  m_ft8Sensitivity;
  qint32  m_position;
  qint32  m_nsecBandChanged;
  qint32  m_nDecodes;
  qint32  m_ncand;
    
  bool    m_btxok;		//True if OK to transmit
  bool    m_diskData;
  bool    m_loopall;
  bool    m_decoderBusy;
  bool    m_txFirst;   // CE3TSK: written ONLY by setTxFirst () (and the settings read): S-Hound holds the period, and a writer of its own would put the Hound on the Fox
  bool    m_txGenerated;
  bool    m_rrr;
  bool    m_enableTx;
  bool    m_restart;
  bool    m_startAnother;
  bool    m_showHarmonics;
  bool	  m_showMyCallMsgRxWindow;
  bool    m_showWantedCallRxWindow;
  bool    m_FT8EarlyStart;
  bool m_ft8DeepOSD;   // CE3TSK: OSD order 2 for every FT8 candidate
  int m_decodeBandwidth;   // CE3TSK: FT8/FT4 decode range choice (decoderange.h): 0 waterfall, 1-9 fixed, 10 full band
  bool m_ft8TwoSlicings;   // CE3TSK: second slicing pass for threaded FT8 decoding
  bool m_ft8Neural = false;   // CE3TSK 2026-12-30 (TODO.md 3.-447): FT8's neural network, no part of a preset
  bool m_ft4Neural = false;   // CE3TSK 2026-12-31 (TODO.md 3.-448): FT4's and FT2's, a switch each
  bool m_ft2Neural = false;
  bool m_ft8AltPass;   // CE3TSK: alternate-approach pass (7 cycles + OSD) after the others
  bool m_ft4AltPass;   // CE3TSK: FT4 alternate pass on the residual
  bool m_ft4DeepOSD;   // CE3TSK: FT4 deep OSD (item 58)
  int m_ft4BgEnsemble;   // CE3TSK: FT4 TX background target member count (item 59)
  bool m_ft4TwoSlicings;   // CE3TSK: FT4 second slicing pass - on by default, unlike FT8's
  int m_ft4BgDepth;   // CE3TSK item 69: the FT4 TX background's own settings (Decode -> FT4 decoding -> expert -> TX background)
  bool m_ft4BgDeepOSD;
  bool m_ft4BgAltPass;
  bool m_ft4BgTwoSlicings;
  bool m_ft4BgResidual;   // CE3TSK item 72: the residual unit in the FT4 TX background
  int m_ft4Sens;   // CE3TSK item 72: FT4 decoder sensitivity, 0 or 1
  int m_ft4BgSens;   // CE3TSK item 73: the TX background phase's own
  bool m_ft4BgEnabled;   // CE3TSK item 74: TX background decoding on, FT8's explicit switch
  int m_ft4RXfSens;   // CE3TSK item 75: QSO RX frequency sensitivity 0-3, RX and background
  int m_ft4BgRXfSens;
  int m_ft4Ensemble;   // CE3TSK: FT4 ensemble members 0-6 (decodepreset.h), as m_ft8EnsembleEffort counts FT8's
  int m_ft8EnsembleEffort;   // CE3TSK: ensemble effort: -1 auto (by thread count), 0 off, 1-5 members
  bool m_bgEnabled;            // CE3TSK: TX background decoding (pipeline ensemble) and its own recipe
  bool m_bgSWL, m_bgDeepOSD, m_bgTwoSlicings, m_bgAltPass;
  int m_nBgCycles, m_nBgSWLCycles, m_bgSensitivity, m_bgRXfSens, m_bgEnsembleEffort;
  int m_bgClassic;   // CE3TSK P9: the classic background unit's cycles, 0 off (key FT8BgClassicCycles)
  int m_ft8BackgroundMargin;   // tenths of a second the background phase leaves before the next decode
  bool m_rxPhase;              // the period's decode is running
  bool m_bgPhase;              // between <DecodeFinished> and <BackgroundFinished> - no period spacer for late lines
  bool m_bgRan;                // a background phase finished for this period
  double m_rxLag;              // CE3TSK: the last RX burst's lag in seconds, as the label prints it
  bool m_rxLagKnown;           // CE3TSK: false until a period has been decoded on air
  bool m_bgLastCut;            // CE3TSK: the last finished background was cut short - the TX lamp holds this
  bool m_bgLastKnown;          // CE3TSK: false until a background has finished under the current switch
  bool m_bgCut;                // item 81: the last background was cut short by the next period's decode - the label shows " X" until one completes
  bool m_bgAbortAsked;         // item 81: the GUI itself aborted it (band or mode change) - not a load problem, no X
  int m_txPeriod;              // CE3TSK P7: the index of the period our last transmission started in (-1: none)
  int m_ft8RXBudget;           // CE3TSK P8: the RX budget for ensemble effort "budget auto", tenths of a second
  int m_ft4RXBudget;           // CE3TSK item 80: FT4's (13 = 1.3 s against the 1.36 s reply deadline)
  int m_ft4BgMargin;           // CE3TSK item 80: FT4's background margin, tenths (the max effort preset sets 5)
  /* CE3TSK step 5 of the FT2 port: FT2's own settings. FT2 is decoded by the FT4 chain and writes
     FT4's parameter fields, but its period is half as long and its reply deadline about 580 ms, so
     the VALUES have to be its own - they are kept as one FT4Recipe rather than sixteen members,
     which is also what the preset table and the lamp compare against. */
  FT4Recipe m_ft2Recipe;
  int m_ft2RXBudget;           // tenths; FT2's deadline is 0.58 s, so its default is 5, not FT4's 13
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): MSK144. It is not decoded by jtdxjt9 after the period but while the
     period is received, 0.6 s windows every 0.3 s, by WSJT-X's decoder linked into this process and run in a thread of
     its own (msk144decoder.h; the windows' arithmetic is msk144feed.h). The thread is owned as the audio thread is.
     (Step 2) It transmits: the frame over and over for the whole of our period (txstart.h, the modulators). */
  std::unique_ptr<QThread, thread_shutdown::stop_and_delete> m_mskThread {
    new QThread, thread_shutdown::stop_and_delete {thread_shutdown::audio_msecs, "MSK144 decoder"}};
  Msk144Decoder * m_mskDecoder = nullptr;   // lives in m_mskThread and is deleted when the thread finishes
  int m_mskRun = 0;              // raised whenever what is received changes: the mode, the band, monitoring, a recording
  int m_mskTR = 15;              // the T/R period in use, s: 5, 10, 15 or 30 - the band's (step 1b)
  int m_mskTRs[3] = {30, 30, 15};   // as WSJT-X keeps it: every other band, 2 m, 6 m and 4 m (msk144::TrSlot)
  void mskBandPeriod (QString const& band);
  bool m_mskEndPosted = false;   // (step 2) the period being received has had its end handed to the decoder
  int m_mskBoxRx = -1;           // (step 2) the Rx and Tx frequency boxes' values of the other modes, kept while
  int m_mskBoxTx = -1;           //   MSK144 holds both at 1500 Hz; -1: not in the mode
  void mskModeState ();
  void mskSequencerPeriodEnd (int periodUtc, bool replay = false);
  void mskSequencerPeriodBegin ();   // (2026-11-19, TODO.md 3.-275 P2) the first word of a period: the flags of the one before let go
  bool m_mskSeqOver = true;          //   ... which are let go once: the period they are of has had its end (or nothing was received yet)
  void mskClosePeriod ();
  void mskDecodeMoment (int periodUtc, bool replay);
  bool m_mskOwnTx = false;       // monitoring is being switched for our own transmission (monitorForTx ())
  bool m_mskActive = false;      // the mode's slot has run and no other since: its period may be applied
  // (step 1b) the period's audio, block by block as it arrives, for its recording; and the recording waiting for
  // the decoder's word on the period (Save > Save decoded keeps a period that gave a line)
  QVector<qint16> m_mskAudio;
  QVector<qint16> m_mskSaveAudio;
  int m_mskSaveUtc = -1;
  QString m_mskSaveName;
  int m_mskFtol = 50;            // F Tol, Hz
  int m_mskDepth = 3;            // 1 Fast, 2 Normal, 3 Deep (WSJT-X's default)
  /* (2026-11-18, MSK144_PLAN.md section 17) short messages, WSJT-X's "Sh": Decode > MSK144 decoding > Short messages
     (Sh). The setting is m_mskSh; what is sent and decoded asks mskShInEffect () - the mode, and a pair of calls a
     short message has room for (msk144feed.h, sh_fits). */
  bool m_mskSh = false;
  /* (2026-11-19, TODO.md 3.-277) MSK144 switched on in this profile: [Common] MSK144Enabled, no control in the GUI.
     Off, the mode is not offered (modetiming.h mode_offered ()): its entry and button greyed, no way into it.
     (2026-12-17, the operator) On when the ini does not say: MSK144 needs no key any more. */
  bool m_mskEnabled = true;
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1): Q65 - WSJT-X 3.3.0-beta11's decoder in the decoder process (lib/q65/),
     entered at each period's end as FT8's. The period and the sub-mode are the operator's (Decode > Q65 decoding);
     q65mode.h holds the mode's numbers. [Common] Q65Enabled, no control in the GUI: off, the mode is not offered.
     (2026-12-27, the operator: "let's enable Q65 mode by default") On when the ini does not say. */
  bool m_q65Enabled = true;
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1): JTTY - WSJT-X's keyboard mode, with no periods. Its receiver is WSJT-X
     3.3.0-beta11's (lib/jtty), linked into this process and run in a thread of its own (jttyreceiver.h), which is
     owned as the audio thread and MSK144's are; the Detector hands it the audio without a break (Detector.hpp, the
     continuous feed); each message has one line in a window, rewritten as it grows (jttylines.h); jttymode.h holds
     the mode's numbers. [Common] JTTYEnabled, no control in the GUI: off, the mode is not offered. Step 1: the
     mode receives - Enable Tx and Tune are refused in it. */
  std::unique_ptr<QThread, thread_shutdown::stop_and_delete> m_jttyThread {
    new QThread, thread_shutdown::stop_and_delete {thread_shutdown::audio_msecs, "JTTY receiver"}};
  JttyReceiver * m_jttyReceiver = nullptr;   // lives in m_jttyThread and is deleted when the thread finishes
  JttyLines * m_jttyLines = nullptr;
  bool m_jttyEnabled = false;
  bool m_jttyOn = false;           // the Detector's continuous feed is on: the mode is on and the audio is the sound card's
  int m_jttyFTol = jtty::default_ftol;   // Decode > JTTY decoding
  bool m_jttyLowerCase = false;
  quint64 m_jttyContext = 0;       // what is being received: raised when the mode is entered and when the dial moves
  qint64 m_jttyDial = 0;           //   and the dial it stands for, Hz
  quint64 m_jttyGroup = 0;         // a reception's lines stand together in Band Activity: its number
  quint64 m_jttyFileRun = 0;       // the recording being walked: raised with each one opened
  bool m_jttyDrawing = false;      // diskDat () is drawing a recording's rows
  bool m_jttyFileEnded = false;    //   and the recording's walk ended meanwhile: the next one waits for the rows
  QHash<quint64, qint64> m_jttyDials;               // a context's dial
  QHash<quint64, JttyReception> m_jttyReceptions;   // a reception under way by its session; a recording by its run, the top bit set
  QActionGroup * m_jttyFtolGroup = nullptr;
  /* (step 2a, jttytransmit.h) JTTY transmits: the queue of 48 kHz samples between the two threads (WSJT-X's, as it
     is), the audio device that plays it in the place of the Modulator (in the audio thread), the transmit object
     (this thread), and the page of the message tabs with the Tx box */
  std::shared_ptr<TxAudioQueue> m_jttyTxQueue;   // shared with the device: an audio thread that would not end keeps it
  JttyTxStream * m_jttyTxStream = nullptr;
  JttyTransmit * m_jttyTx = nullptr;
  QWidget * m_jttyTab = nullptr;
  QPlainTextEdit * m_jttyBox = nullptr;
  QPushButton * m_jttyPtt = nullptr;
  QLabel * m_jttyLamp = nullptr;
  QLabel * m_jttyCount = nullptr;
  /* (step 2b, jttymacros.h) the macros and the keys: the object, and its panel on the page - the three styles'
     buttons, the editor's, the sixteen keys' (the eight of Shift only while the set in use has one), two options */
  JttyMacros * m_jttyMacros = nullptr;
  QVector<QPushButton *> m_jttyStyleButtons;
  QVector<QPushButton *> m_jttyMacroButtons;
  QPushButton * m_jttyEdit = nullptr;
  QCheckBox * m_jttyEnterBox = nullptr;
  QCheckBox * m_jttyPrefixBox = nullptr;
  /* (step 2c, JTTY_PLAN.md 8h) the contest side: the row on the page - what was received, the call that is next,
     the serial number -, his report as it was read off the line his call was taken from, and the exchange a
     macro's "%L" hands to the log */
  QWidget * m_jttyQsoRow = nullptr;
  QLineEdit * m_jttyRcvd = nullptr;
  QLineEdit * m_jttyNext = nullptr;
  QSpinBox * m_jttySerial = nullptr;
  int m_jttyHisSnr = -10;
  QString m_jttyLogSent;
  QString m_jttyLogRcvd;
  void jttySetup ();
  void jttyMenuMark ();
  void jttyModeState ();
  void jttyNewContext ();
  void jttyTick ();
  void jttyPlayRecording ();
  void jttyBegan (quint64 session, quint64 context, qint64 anchorUtcMs);
  void jttySaid (JttyUpdates const&);
  void jttyEnded (quint64 session);
  void jttyLost (bool restart);
  void jttyFileDone (quint64 run, int lines);
  void jttyLineEnded (QString const& line, QDateTime const& began, qint64 dialHz, bool file, int terminal);
  void jttySpot (QString const& call, QString const& grid, qint64 frequencyHz, int snr, QDateTime const& began);
  void jttyTxSetup ();
  void jttyTxMode ();
  void jttyBoxChanged ();          // the Tx box's text: the Tx watchdog, and the page shown when text comes in out of sight
  bool jttyTransmitting () const;
  void jttyTxTell ();              // what the transmit object is told before a transmission
  bool jttyTxHeld ();              // Tune, the radio's antenna tuner at work: the transmitter stays off, with a word
  void jttyKey (bool on, bool finalOver = false);
  void jttySend ();
  void jttyMacrosSetup (QVBoxLayout * page, QHBoxLayout * row);
  void jttyMacrosChanged ();       // the panel, as the sets and the options stand
  void jttyMacrosEdit ();
  void jttyMacrosStore ();
  void jttyMacroContext (JttyMacros::Context& context) const;   // what the tokens stand for now
  void jttyFocusDxCall ();         // F10
  void jttyQsoSetup (QVBoxLayout * page);
  void jttyQsoReset ();            // another station in DX Call: his report and what was received are not his
  void jttyLog ();                 // a macro's "%L"
  bool jttyLogWaits () const;      // the Log QSO window is open, unanswered: a macro that logs waits for it
  void jttyNextQso (QString const& call);   // "TU Now": the call that is next is the DX call
  void jttyLineClicked (DisplayText * window);   // a double click on one of JTTY's lines
  void jttyTxFrequencyStep (int hz);   // Shift+F11, Shift+F12
  void jttyTransmitWanted ();
  void jttyStopWanted (int why);
  void jttyTxChanged ();
  void jttyTxSaid (QString const& text);
  void jttyOver (QString const& text);
  int m_q65TR = 30;              // the T/R period, s: 15, 30, 60, 120 or 300 (WSJT-X begins with 30)
  int m_q65Submode = 0;          // 0 A ... 5 F: the tone spacing, 1 to 32 times the symbol rate
  int m_q65FTol = 50;            // F Tol, Hz
  int m_q65Depth = 3;            // 1 Fast, 2 Normal, 3 Deep
  int m_q65MaxDrift = 0;         // Max Drift, 0 to 50
  bool m_q65Averaging = true;    // the periods of a sequence averaged (2026-12-04: on to begin with, as the operator's station)
  bool m_q65AutoClear = true;    // the averages emptied after a decode (2026-12-04: on to begin with)
  bool m_q65Single = false;      // one decode a period, at the receive frequency
  bool m_q65Eme = false;         // Decode after EME delay: a signal up to 2.5 s late more is looked for
  bool m_q65Repeat73 = false;    // (2026-12-13) Repeat 73: the 73 that answers his RRR or RR73 goes out again, to the Settings' count (autoseqstep.h run_of_73 ())
  bool m_q65RunBroken = false;   //   the T/R period or the sub-mode changed since the DX call's entry last stood below S73: no run of 73s goes on
  /* (2026-12-14, Q65_PLAN.md 8h) Pileup: [Common] Q65Pileup, off unless stored - in force in Q65 alone (q65pileup.h) */
  bool m_q65Pileup = false;
  bool m_q65PileupInForce = false;           //   as q65PileupApply () last found it
  q65_pileup::CopiedFlag m_q65PileupFlag;    //   the flag of our next transmission: a decode from the DX Call box's station
  struct { bool valid = false; bool skipTx1 = false; } m_q65PileupParked;   //   the operator's Skip Tx1 while Pileup holds it on ([Common] Q65PileupParked...)
  bool q65Pileup () const {return q65_pileup::on (m_mode == "Q65", m_q65Pileup);}
  q65_pileup::CopiedCallers m_q65PileupCopied;   //   (P3) the callers whose last line carried the flag: "#" in the callers window
  q65_pileup::CallersEdits m_q65CallersEdits;     //   (the review's finding 2) edits of tsil.3q made during a decode: made again at its end
  bool m_q65PileupMoonDown = false;          //   (P3, decision 35) [Common] Q65PileupMoonDown: callers whose Moon is down shown too
  QString q65CallersFile () const;           //   tsil.3q in the decoder's data folder
  void q65CallersRefresh ();                 //   the window's rows, when it is open
  void q65CallerWork (QString const& call, QString const& grid);   // a click on a caller
  void q65CallerRemove (QString const& call);                      // Ctrl+click, and a QSO logged
  void q65CallersRedo ();                                           // a decode's end: its write undid the edits made meanwhile
  int m_q65Threads = 0;          // (2026-12-03) Threads: the decoder's fine search - 0 Auto, 1 to 8 (q65mode.h threads_setting ())
  bool m_q65Fast = true;   // CE3TSK 2026-12-27: [Common] Q65Fast, the Q65 decoder's fast routines
  /* CE3TSK 2026-12-27 (Q65_PLAN.md 8x): the decoder's additions that are switched on, set by Decode > Q65 decoding >
     Presets: [Common] Q65Additions, the sum of their numbers (q65mode.h). The key not there: the start preset's
     (q65preset.h q65_start_preset ()). 0: none, the decoder is WSJT-X's. */
  int m_q65Add = 0;
  bool m_q65ClearAvg = true;     // Clear Avg asked: the next decode empties the averages first (true at the start, as WSJT-X)
  int m_q65Averages = 0;         // 1000 x the even periods + the odd periods in the decoder's averages, as it last said
  QActionGroup * m_q65TRGroup = nullptr;
  QActionGroup * m_q65SubmodeGroup = nullptr;
  QActionGroup * m_q65FtolGroup = nullptr;
  QActionGroup * m_q65DepthGroup = nullptr;
  QActionGroup * m_q65DriftGroup = nullptr;
  QActionGroup * m_q65ThreadsGroup = nullptr;
  QDateTime m_q65LastTx;         // when we last began to transmit (the program's start until then): "a priori CQ only"
  int m_q65SubmodeInUse = 0;    // (step 2) the sub-mode a transmission under way was started with (q65Apply ())
  /* (2026-12-04) the T/R period and sub-mode by band: what was last picked on a band, as "60C" under the band's
     name - [Common] Q65BandModes; a band that is not in it has what it begins with (q65mode.h band_default ()) */
  QMap<QString, QString> m_q65BandModes;
  void q65BandMode (QString const& band);
  void q65BandRemember ();
  void q65MenuSetup ();
  void q65MenuMark ();
  void q65DepthMark ();          // CE3TSK 2026-12-29: Fast, Normal, Deep - the one in force, free with the default preset alone
  /* CE3TSK 2026-12-28 (the operator: "it would be a Q tab for Q65"): page "Q" of the message tabs, behind "J" - the most used
     entries of Decode > Q65 decoding in the main window. Each control stands for entries of that menu and presses them */
  QWidget * m_q65Page = nullptr;
  void q65PageSetup ();
  QWidget * m_mskPage = nullptr;   // (2026-12-29) and "M", MSK144's
  void mskPageSetup ();
  void modePages ();        // each among the tabs in its mode alone
  void q65Apply ();
  void q65PileupApply ();   // (2026-12-14) Pileup in force or not: the rules, Skip Tx1, the Tx1 row, the label, the flag
  void q65SaveRecording (QDateTime const& now);
  /* (2026-11-29, MSK144_PLAN.md step 3 and section 21) this program's additions to WSJT-X's decoder that are switched
     on: [Common] MSK144Additions, the letters F A C B D E or ALL, set by Decode > MSK144 decoding > Presets (2026-12-18).
     The key not there: the start preset's, best medium effort - B D (msk144preset.h msk144_start_preset). None - the
     key there and EMPTY - and the decoder is WSJT-X's, line for line (msk144feed.h additions_mask (),
     lib/msk144/msk144_extra.f90). */
  int m_mskAdd = 0;
  QString m_mskAddText;          // the key as it stood in the ini: written back as it was when it could not be read
  /* (2026-11-30, MSK144_PLAN.md 5f) Decode > MSK144 decoding > Threads: how many threads the decoder's frequency
     searches run on - 0 Auto, 1 to 8 (msk144feed.h threads_setting (), lib/msk144/msk144_threads.f90). [Common]
     MSK144threads. */
  int m_mskThreads = 0;
  bool modeOffered (QString const& mode) const;
  void modeEntriesEnable (bool contestLocked);   // which entries of the Mode menu can be picked
  bool mskShInEffect () const;
  void mskShSet (bool on);
  void mskShMessages ();
  void mskShLabel ();
  bool rrrInEffect () const;     // RRR, not RR73, answers his roger: the operator's choice, or short messages (no RR73)
  QActionGroup * m_mskTRGroup = nullptr;
  QActionGroup * m_mskFtolGroup = nullptr;
  QActionGroup * m_mskDepthGroup = nullptr;
  QActionGroup * m_mskThreadsGroup = nullptr;
  QList<QByteArray> m_mskLines;  // the decoder's lines on their way through readFromStdout ()
  int m_mskLastK = 0;            // the samples of the period at the block before: fewer now, a new period has begun
  bool m_mskOwn = false;         // (2026-11-19, TODO.md 3.-275) ... if that count is the feed's own: this block came a block after the one before
  bool m_mskFromBoundary = false;   // (2026-11-19) the samples are counted from the Detector's own period start - not
                                    // from the audio coming on (Monitor, the start, a transmission's end): msk144feed.h
  int m_mskK0 = -1;              // (2026-11-19, TODO.md 3.-275 P3) where the feed's count begins in the Detector's, which goes
                                 //   on from another mode's blocks when the mode is entered; -1: with the next block
  int m_mskSkip = 0;             // (2026-11-19, 3.-275 P4) blocks still passed over after the dial moved
  qint64 m_mskDial = 0;          //   ... the dial at the block before (0: none yet)
  bool m_mskOpen = false;        // windows of a period have been handed over and its end has not
  Msk144Window m_mskOf;          // what the last window handed over was of (no samples)
  int m_mskSpecK = 0;            // the samples of the period at the Fast Graph's last block: fewer now, a new picture
  void mskSpectra (int k);
  void mskSink (qint64 frames);
  void mskPost (int k);
  void mskEndPeriod ();
  void mskNewRun ();
  void mskPlayRecording ();
  void mskDecoded (QString const& line, Msk144Window const& of);
  void mskPeriodEnd (Msk144Window const& of, int lines);
  void mskSaveRecording (Msk144Window const& of);
  void mskMenuSetup ();
  void mskApplyPeriod ();
  void mskDepthMark ();          // CE3TSK 2026-12-29: Q65's q65DepthMark () for MSK144
  void mskMenuMark ();
  int m_ft2BgMargin;           // tenths, as FT4's
  int m_nDecodesRx;            // decodes of the period's own decode, before the background
  QString m_decodeLabelPrefix; // "UTC dB DT Freq Avg= Lag=" as set at <DecodeFinished>; the lag and the count follow
  QString m_decodeLag;         // the lag figure, coloured separately; empty while the decode runs
  QString m_decodeAvg;         // the average DT, coloured separately; empty while the decode runs
  QString m_decodeLabelMid;    // "Lag=" between the two (no leading space: see decodelabel.h)
  bool    m_bypassRxfFilters;
  bool    m_bypassAllFilters;
  bool    m_windowPopup;
  bool    m_autoErase;
  bool    m_autoEraseBC;
  bool    m_rprtPriority;
  bool    m_call3Modified;
  bool    m_dataAvailable;
  bool    m_killAll;
  bool    m_bDecoded;
  bool    m_noSuffix;
  bool    m_blankLine;
  bool    m_notified;
  bool    m_start;
  bool    m_start2;
  bool    m_decodedText2;
  bool    m_freeText;
  bool    m_sentFirst73;
  bool    m_reply_me;
  bool	  m_reply_other;
  bool	  m_reply_CQ73;
  bool	  m_tci_mod_active;
  bool    m_tci;
  qint32  m_counter;
  qint32  m_currentMessageType;
  QString m_currentMessage;
  QString m_curMsgTx;
  /* CE3TSK 2026-11-18 (MSK144_PLAN.md section 17): a short message of MSK144 as it is sent, "<K1ABC CE3TSK> R+03" - for
     ALL.TXT, the Tx lines and the status bar. The two above are the sequencer's text and carry no brackets, as every
     77-bit mode's: without them a short message reads as the long one, and no record could say which went out. Empty
     for every other transmission. */
  QString m_txShown;
  QString txShown () const { return m_txShown.isEmpty () ? m_currentMessage : m_txShown; }
  qint32  m_lastMessageType;
  QString m_lastMessageSent;
  bool    m_lockTxFreq;
  bool    m_skipTx1;
  bool    m_swl;
  bool    m_filter;
  bool    m_agcc;
  bool    m_hint;
  bool    m_disable_TX_on_73;
  bool    m_showTooltips;
  bool    m_autoTx;
  bool    m_autoseq;
  bool    m_wasAutoSeq;
  bool    m_Tx5setAutoSeqOff;
  bool    m_FTsetAutoSeqOff;
  bool    m_uploadSpots;
  bool    m_uploading;
  bool    m_txNext;
  bool    m_grid6;
  bool    m_tuneup;
  bool    m_bTxTime;
  bool    m_rxDone;
  bool    m_bSimplex; // not using split even if it is available
  bool	  m_logqso73;
  bool	  m_processAuto_done;
  bool    m_haltTrans;
  bool	  m_crossbandHLOptionEnabled;
  QString m_repliedCQ;
  QString m_dxbcallTxHalted;
  QString m_currentQSOcallsign;
  bool m_callPrioCQ;
  bool m_callFirst73;
  bool m_maxDistance;
  bool m_answerWorkedB4;
  bool m_passOnDecodeLine = false;   // CE3TSK 2026-11-04: process_Auto () was run by a line, the decoder still printing
  bool m_callWorkedB4;
  bool m_callHigherNewCall;
  bool m_singleshot;
  contest_rules::Rules m_contest; /* CE3TSK 2026-11-03: what the contest being run asks of the program (contestrules.h) */
  Configuration::SpecialOperatingActivity m_contestActivity {Configuration::SpecialOperatingActivity::NONE};
  int m_dxPoints = 0;                    /* CE3TSK: contest points for the current DX station */
  bool m_autofilter;
  bool m_houndMode;
  bool m_commonFT8b;
  bool m_houndTXfreqJumps;
  /* CE3TSK: SuperFox receive (SuperHound, SUPERFOX_PLAN.md). m_superFox is the operator's switch and
     is remembered whatever the mode; it takes effect while Hound mode is on in FT8, which is what
     superFoxActive() says. m_superFoxTol is the receiver's search range for the sync tone either
     side of the RX frequency (ini SuperFoxTol). m_superFoxHeard holds the base calls of the Foxes
     the SuperFox receiver has decoded on this band, for the rule that a Hound calls a SuperFox only
     after decoding it. */
  bool m_superFox = false;
  bool m_superFoxApplied = false;
  int m_superFoxTol = 50;
  /* the frequency the SuperFox receiver searches around: NOT the RX box, which a dozen ordinary
     actions move (decode()). m_superFoxBase is the Fox's nominal lowest tone (ini SuperFoxFreq,
     750); m_superFoxFreq starts there whenever the mode comes into effect or the band changes and
     then follows the frequency the receiver reports. m_superFoxSlot: the period now being decoded
     is the Fox's, set by decode() for the code that handles its <DecodeFinished>. */
  int m_superFoxBase = 750;
  int m_superFoxFreq = 750;
  bool m_superFoxSlot = false;
  /* a SuperFox transmits in the even periods (00 and 30 s) and nowhere else, so a Hound has
     exactly one period to transmit in: the odd one. While S-Hound is in effect the TX minute
     button shows that and is greyed; what the operator had chosen is parked here and handed back
     on the way out. It is also what the ini file keeps - TxFirst never stores the forced value. */
  bool m_txFirstParked = false;
  bool m_txFirstParkedValid = false;
  bool m_txPeriodForcing = false;   // set by applySuperFoxMode around its own change of the period
  /* CE3TSK 2026-09-21: the RX frequency in S-Hound mode. The SuperFox receiver never reads it - decode() sends its
     own search frequency in the Fox's slot - but the Rx Frequency pane takes the lines within 10 Hz of it, and the
     odd slot's FT8 decode with Filter on keeps only +-290 Hz around it. So while the mode is in effect the box
     FOLLOWS THE FOX: greyed, and set where the receiver last decoded it (superFoxRxFollow, m_rxFoxShown); anything
     else that sets it is put back (on_RxFreqSpinBox_valueChanged). The operator's own value is parked on the way in,
     handed back on the way out, and is what the ini file keeps. */
  int m_rxParked = 1500;
  bool m_rxParkedValid = false;
  int m_rxFoxShown = 750;
  bool m_rxFoxForcing = false;
  /* the Foxes this receiver has decoded, base call -> when last (ms since the epoch): the blind-
     call rule asks for a decode that is RECENT, not for one at some point since the band was
     chosen - a Fox heard at 10:00 that has gone QRT or moved is not a Fox one may still call at
     16:00. superFoxHeardRecently () is the rule. m_superFoxSince counts the Fox's slots since the
     last decode (the search goes back to the nominal tone every other slot once two have been
     missed, see decode ()); m_superFoxDial is the dial frequency that decode was made on - a dial
     move beyond the search tolerance is a QSY to somebody else: the list and the search start over. */
  QHash<QString, qint64> m_superFoxHeard;
  static constexpr qint64 superFoxHeardValidMs = 5 * 60 * 1000;
  /* how far the DIAL may move before it is a QSY to somebody else. A figure of its own: it was
     SuperFoxTol for an evening, and SuperFoxTol is the AUDIO search width, which an operator may
     set to 5 Hz to keep the search off a carrier - 10 Hz of dial drift then emptied the list of
     Foxes decoded in every slot. 50 Hz: a Fox that moved less is still inside any search window. */
  static constexpr qint64 superFoxDialTolHz = 50;
  /* replays (File > Open, Decode remaining files) have a search frequency of their own and touch
     NOTHING of the live state: a recording is not a Fox decoded on the air just now */
  int m_superFoxFreqDisk = 750;
  int m_superFoxSince = 0;
  qint64 m_superFoxDial = 0;
  /* CE3TSK: the Fox verifier (FoxVerifier.hpp, SUPERFOX_PLAN.md milestone 2). m_foxVerify is the
     operator's switch (DXpedition menu, default on); m_showOTP (ini ShowOTP) shows the lines that
     carry the code, which are otherwise hidden; m_foxVerdict is what the Hound button shows for a
     minute after an answer (0 nothing, 1 verified, 2 invalid) and m_foxVerdictGen retires the timer
     of an older answer; m_foxTold keeps the status-bar notes to one per kind (per ten minutes). */
  FoxVerifier * m_foxVerifier = nullptr;
  /* CE3TSK 2026-09-22: "Check for updates" (UpdateChecker.hpp): the Help menu's check, the silent background
     check (m_updateTimer; ini UpdateCheck=false switches it off), and the update icon beside the Ko-fi cup that the
     background check shows when a newer version is published - its colour pulses slowly (m_updatePulse). */
  UpdateChecker * m_updateChecker = nullptr;
  QToolButton * m_updateButton = nullptr;
  QTimer m_updatePulse;                 // repaints at 12 Hz (review: an animation repainted and re-laid out the corner at 60 Hz)
  QElapsedTimer m_updatePulseClock;     // the phase of the 2.4 s breath
  qreal updatePulsePhase () const;
  QTimer m_updateTimer;
  bool m_updateCheckAuto = true;
  bool m_decodeParked = false;          // CE3TSK: S-Hound's parked FT8 recipe (parkDecodePreset)
  DecodeRecipe m_parkedRecipe {};
  int m_parkedEnsembleEffort = 0;
  bool m_parkedEarlyStart = false;
  bool m_parkedWideDxSearch = false;
  void paintUpdateIcon (qreal phase);
  void showUpdateNewer (QString const& latest, QString const& changelog, QString const& page);
  bool m_foxVerify = true;
  bool m_showOTP = false;
  int m_foxVerdict = 0;
  int m_foxVerdictGen = 0;
  QSet<QString> m_foxReplayAsked;   // questions asked about a REPLAYED line: their verdict is drawn, the live Hound button is left alone
  QHash<QString, qint64> m_foxTold;   // kind -> when said: said again after ten minutes, and forgotten once an answer has come
  bool m_spotDXsummit;
  qint32 m_FilterState;
  bool m_manualDecode;
  bool m_haltTxWritten;
  bool m_strictdirCQ;
  bool m_colorTxMsgButtons;
  bool m_txbColorSet;
  bool m_bMyCallStd;
  bool m_bHisCallStd;
  bool m_callNotif;
  bool m_gridNotif;
  bool m_countryNameTranslated;   // CE3TSK
  bool m_qsoLogged;
  bool m_logInitNeeded;
  bool m_dataFilesChanged;   // CE3TSK: the pending log init also rereads cty.dat and the LoTW list
  bool m_logBookLoaded;      // CE3TSK: enable_DXCC_entity has loaded m_logBook, and with it cty.dat
  bool m_dxCallHidden;       // CE3TSK: DX Call is green after a right-click hid the call
  bool m_wantedchkd;
  bool m_menus;
  bool m_wasSkipTx1;
  bool m_modeChanged;
  bool m_FT8WideDxCallSearch;
  bool m_multInst;
  bool m_myCallCompound;
  bool m_hisCallCompound;
  bool m_callToClipboard;
  bool m_rigOk;
  bool m_bandChanged;
  bool m_useDarkStyle;
  QString m_rigLampColour;       // CE3TSK: the last colours set through setRigLamp () and friends
  QString m_bandLabelColour;
  QString m_dxCallEntryColour;
  QString m_txStatusColour;
  QList<QPushButton *> m_bandButtons;              // CE3TSK: View > Band buttons
  QPointer<QAbstractItemModel> m_bandButtonsModel; // the list they were built from
  QPointer<QMenu> m_bandChannelsMenu;               // CE3TSK 2026-09-26: a button's right-click menu, while open
  QPointer<QMenu> m_modePresetsMenu;                // CE3TSK 2026-11-07: a mode button's, while open (modepresets.h)
  QList<QMetaObject::Connection> m_bandButtonsConnections;
  QTimer m_bandButtonsTimer;                       // one rebuild per burst of list changes
  /* CE3TSK 2026-10-20: band hopping - Tab 3 of the Tx tabs (bandhopping.h, IMPROVED_FEATURES_PLAN.md stage 1) */
  QWidget * m_hopTab {nullptr};                    // the tab
  QWidget * m_hopList {nullptr};                   // its check boxes, rebuilt with the frequency table
  QPushButton * m_hopButton {nullptr};             // Band Hopping, checked while hopping
  QComboBox * m_hopInterval {nullptr};             // every minute, or every even minute
  QList<QCheckBox *> m_hopBoxes;                   // one per offered entry, its key in the "hopKey" property
  QStringList m_hopTicked;                         // the ticked entries' keys, as the settings keep them
  QStringList m_hopOffer;                          // what the boxes offer now - rebuilt only when it changes
  QTimer m_hopTimer;                               // while hopping: the top of the minute is looked for 4 times a second
  int m_hopLastMinute {-1};                        // the UTC minute of the day of the last hop
  bool m_ownChange {false};                        // a change of the program's own runs (a hop, Settings OK, a reconnect, its
                                                   //   own halt): not the operator taking over - band_hopping::OwnChange
  int m_messageTab {0};                            // CE3TSK 2026-10-20: the Tx tab whose messages are sent - Tab 1 or Tab 2 (0, 1)
  decode_origin::Origin m_decodeOrigin;            // CE3TSK 2026-10-20: the dial and mode the decode running began on
  bool m_decodeReplay = false;                      // (TODO.md 3.-250's review) and whether it decodes a recording
  decode_origin::Origin m_allTxtHeader;            //   and of the last dial-and-mode header written to ALL.TXT
  QTimer m_dialWheelTimer;                         // CE3TSK: tuning from the dial (wheel, clicks), one QSY per burst of steps
  QElapsedTimer m_dialWheelClock;                  // since the last step or dial QSY, see dialWheelHolding ()
  QElapsedTimer m_ownBandClock;                    // CE3TSK 2026-10-15 (3.-107): since band_changed () - rigreport.h (a)
  rig_report::PendingQsy m_pendingQsy;             // CE3TSK 2026-10-15 (3.-107): a QSY the PTT held back - rigreport.h (c)
  Radio::Frequency m_dialWheelTarget {0};          // where the wheel and the clicks have taken the dial
  int m_dialWheelDelta {0};                        // wheel angle short of a whole notch (touchpads)
  bool m_lostaudio;
  bool m_lasthint;
  bool m_monitoroff;
  bool m_savedRRR;
  QString m_lang;
  QString m_lastloggedcall;
  QStringList m_contestReportSeen;   /* CE3TSK: stations we have already explained on screen */
  ContestIgnore m_contestIgnore;   /* CE3TSK: contest - stations that answered with a report, skipped for 5 min */
  /* CE3TSK 2026-09-30: likely phantom decodes (phantomdecodes.h) - judged once per decode, and the memory
     of calls heard twice with the same doubtful grid */
  phantom_decodes::Judge m_phantomDecodes;
  phantom_decodes::Settings phantomDecodeSettings ();
  QString dxccOf (QString const& call);
  phantom_decodes::Verdict windowVerdict (QString const& windowLine);   /* CE3TSK: a line read back from a window */
  bool countryUnknown (QString const& call);                    /* CE3TSK: A3, for PSK Reporter */
  /* CE3TSK: the QSO that finished most recently, and when - the state sequencer_hooks.cpp owns */
  QString m_finishedCall;
  qint64 m_finishedTime;
  deleted_log::Record m_deletedRecord;  /* CE3TSK 2026-10-12: the decodes the table deleted, on their way to the file */
  QString m_cqdir;
  /* CE3TSK 2026-10-12: the word after CQ while it is being typed (cqdirection.h). m_cqdir is the word in
     effect - the one taken from the boxes -, the two boxes hold what is typed, and the two differ until the
     typing stops. What the CQ generated last carries is m_cqWordSent (2026-10-14), and whether one was generated
     at all m_cqGenerated: the two words differ when no CQ was generated (no own call or grid yet), for a word of
     three or four letters in JT65, JT9 and T10, with a nonstandard own call - and for a word of one letter while
     it is typed: takeCqWord generates nothing for it, though the next regeneration of the messages (the CQ
     button, clearDX, the report box) puts it into the CQ (review 3.-79). */
  QTimer m_cqWordTimer;                 // runs while a typed word waits to be taken
  QLineEdit * m_cqWordBox;              // the box the word last came through: its tab acts last
  bool m_cqWordBusy;                    // one box is being brought into step with the other
  bool m_cqWordMode77;                  // the boxes were last coloured for a mode that carries a longer word
  QString m_cqWordSent;                 // CE3TSK 2026-10-14: the word in the CQ generated last (genCQMsg; cqdirection.h changesCq)
  bool m_cqGenerated;                   // CE3TSK 2026-10-14: and whether a CQ was generated at all (review 3.-72)
  QString m_lastMode;
  QString m_callsign;
  QString m_grid;
  QString m_name;
  QString m_timeFrom;
  QString m_m_prefix;
  QString m_m_continent;
  QString m_spotText;
  QDateTime m_lastloggedtime;
  enum QSOProgress
    {
      CALLING,
      REPLYING,
      REPORT,
      ROGER_REPORT,
      ROGERS,
      SIGNOFF
    };
  QSOProgress m_QSOProgress;
  QSOProgress m_transmittedQSOProgress;
  char    m_msg[100][80];

  // labels in status bar
  QLabel * tx_status_label;
  QLabel * mode_label;
  QLabel * last_tx_label;
  QLabel * txwatchdog_label;
  QProgressBar* progressBar;
  QLabel * date_label;
  QLabel * lastlogged_label;
  QLabel * qso_count_label;
  QLabel * contest_score_label;   /* CE3TSK: multipliers, points and total */

  JTDXMessageBox msgBox0;

  QFuture<void> m_wav_future;
  QFutureWatcher<void> m_wav_future_watcher;
  QFutureWatcher<QString> m_saveWAVWatcher;

  QFileSystemWatcher *fsWatcher;

  NonInheritingProcess proc_jtdxjt9;
  NonInheritingProcess p1;
  NonInheritingProcess p3;

  WSPRNet *wsprNet;
  EQSL *Eqsl;

  QTimer m_guiTimer;
  QTimer ptt1Timer;                 //StartTx delay
  QTimer ptt0Timer;                 //StopTx delay
  QTimer logQSOTimer;
  QTimer killFileTimer;
  QTimer tuneButtonTimer;
  QTimer cqButtonTimer;
  QTimer enableTxButtonTimer;
  QTimer tx73ButtonTimer;
  QTimer logClearDXTimer;
  QTimer dxbcallTxHaltedClearTimer;
  QTimer uploadTimer;
  QTimer tuneATU_Timer;
  QTimer TxAgainTimer;
  QTimer StopTuneTimer;
  QTimer minuteTimer;
  QTimer RxQSYTimer;

  QString m_path;
  QString m_baseCall;
  QString m_hisCall;
  QString m_hisGrid;
  bool m_hisGridFromCall3;   // CE3TSK 2026-10-05: the DX Grid box holds what lookup() read from CALL3.TXT - never logged
  QString m_wantedCall;
  QString m_wantedCountry;
  QString m_wantedPrefix;
  QString m_wantedGrid;
  QStringList m_wantedCallList;
  QStringList m_wantedCountryList;
  QStringList m_wantedPrefixList;
  QStringList m_wantedGridList;
  QString m_appDir;
  QString m_palette;
//  QString m_dateTime;
  QString m_mode;
  QString m_oldmode;
  QString m_modeTx;
  QString m_fnameWE; // save path without extension
  QString m_rpt;
  QString m_rptSent;
  QString m_rptRcvd;
  QString m_cmnd;
  QString m_msgSent0;
  QString m_fileToKill;
  QString m_fileToSave;
  QString m_calls;

  QSet<QString> m_pfx;
  QSet<QString> m_sfx;

  QDateTime m_dateTimeQSOOn;
  QsoHistory::Status m_status;

  QSharedMemory *mem_jtdxjt9;
  LogBook m_logBook;
  /* CE3TSK: the contest's own log. While a contest runs, worked-before, multipliers and the
     highlighting are answered from this instead of m_logBook, so a field worked in an
     earlier year does not suppress this year's multiplier. Shares m_logBook's country data. */
  LogBook m_contestLog;
  /* CE3TSK 2026-11-21 (TODO.md 3.-280): the confirmations Club Log has (clublog_qsl.adi, from the Club Log download in
     Settings > Logbooks since 3.-297), judged with m_logBook's country data; given to the two decode windows while it holds any */
  LogBook m_confirmedBook;
  bool m_confirmedInitNeeded = false;   // downloaded while monitoring: read at the next initLogIfNeeded ()
  QString m_confirmedFrom;   // CE3TSK 2026-11-22: the day from which the log's QSOs count as confirmed for now ("" none)
  QString m_contestLogFile;   // (3.-253) the contest log session's file (contestsession.h)
  QString m_contestLogSlug;   // (3.-253) the profile it is of
  bool m_contestSessionChosen = false;   // (3.-253) a session chosen in this run: the first choice is the program's start
  int m_contestSessionAsked = 0;   // (3.-253's review 1) counts the choices: a question asked for an earlier one is void
  QPointer<QMessageBox> m_contestSessionBox;   // (review 1) the question while it is open

  /* CE3TSK: the main window controls a contest takes over. These are MainWindow state rather
     than Configuration settings, so the interlock in the settings dialog does not reach them
     and they are parked here instead, persisted beside the keys they shadow. uiParkedMode is
     empty when the operator was already in FT8 or FT4, which doubles as "nothing to restore"
     - leaving the contest then keeps whichever FT mode is current. */
  struct ContestUiParked
  {
    bool autoTx = true;
    bool skipTx1 = true;    /* CE3TSK: matches the ContestUiSkipTx1 default */
    bool rrr = false;
    bool maxDistance = false;    /* CE3TSK: AutoSeq -> "Max distance instead of best SNR", forced off in a contest (the points tiers already rank by distance; the tie-break should be SNR) */
    bool rprtPriority = false;   /* its mutually exclusive partner - forcing the one clears the other, so both are parked */
    bool answerWorkedB4 = true;  /* CE3TSK 2026-11-04: AnsB4, on and greyed in a contest: a station worked before ranks last and is still answered */
    bool hideFTContest = false;  /* CE3TSK 2026-11-04: Misc > Hide FT contest messages hides CQ TEST, CQ RU and CQ FD in the decoder: off and greyed in a contest */
    QString mode = "";
  };
  ContestUiParked m_uiParked;
  bool m_uiParkedValid = false;
  void applyContestLock (bool locked);   /* CE3TSK: grey or un-grey, never forces */
  void parkContestState (QString const& mode);   // CE3TSK 2026-09-26: the contest park, shared
  void forceContestControls ();          /* CE3TSK: set them, only after parking */
  /* CE3TSK 2026-11-07 (TODO.md 3.-231): a contest that holds Skip Tx1, on (WW Digi) or off (the FT Challenge): no site hands the box back */
  bool contestHoldsSkipTx1 () const {return m_contest.forcesSkipTx1 || m_contest.forbidsSkipTx1;}

  /* declared after m_logBook so it is destroyed first: it borrows that object's country
     data, and must not outlive it. */

  QsoHistory m_qsoHistory;
  QsoHistory m_qsoHistory2;
  QString m_QSOText {""};
  unsigned m_downSampleFactor;
  QThread::Priority m_audioThreadPriority;
  bool m_bandEdited;
  bool m_splitMode;
  bool m_monitoring;
  bool m_tx_when_ready;
  bool m_transmitting;
  bool m_tune;
  bool m_txwatchdog;
  bool m_block_pwr_tooltip;
  bool m_PwrBandSetOK;
  bool m_okToPost;
  Frequency m_lastMonitoredFrequency;
  double m_toneSpacing;
  qint32 m_geometry_restored;
  qint32 m_firstDecode;
  QProgressDialog m_optimizingProgress;
  QTimer m_heartbeat;
  MessageClient * m_messageClient;
  PSK_Reporter *psk_Reporter;
  QHash<QString, QVariant> m_pwrBandTxMemory; // Remembers power level by band
  QHash<QString, QVariant> m_pwrBandTuneMemory; // Remembers power level by band for tuning
  QByteArray m_geometry;
  QSize m_geometryMinHint;   // CE3TSK: minimumSizeHint () when m_geometry was saved, see restoreMainGeometry ()
  int m_uiMinWidth {0};   // CE3TSK: MainWindow's own minimumSize width from the .ui
  /* CE3TSK: the share of the splitter the LEFT pane holds, kept across window resizes. Qt divides
     new width by its own rules - measured 41.3 % of 1000 px becoming 47.8 % at 1600 - so widening
     the window slid the bar rightwards and the operator had to drag it back. */
  double m_splitRatio {0.0};
  bool m_splitApplying {false};   // setSizes must not be read back as an operator's drag
  void keepSplitRatio ();
  void rememberSplitRatio ();
  bool m_splitLearned {false};   // the share is learnt once the window is laid out, then only a drag changes it
  /* CE3TSK 2026-10-20: View > Alternative layout (altlayout.h). Built the first time it is switched on, so the
     standard view holds nothing of it until then. Each layout keeps its own window: geometry, its minimum hint and
     the split, under the stock keys for the standard (stock JTDX shares the ini) and our own for the alternative. */
  QScopedPointer<AltLayout> m_altLayout;
  bool altLayoutShown () const;
  bool applyAlternativeLayout (bool on);
  void saveLayoutWindow (bool alt);
  void restoreLayoutWindow (bool alt, QSize const& leavingMinHint);
  qint32 m_ft8Freq[15] = {1810,1840,1908,3573,5357,7074,10136,14074,18100,21074,24915,28074,40680,50313,70154};

  //---------------------------------------------------- private functions
  void readSettings();
  void restoreMainGeometry ();   // CE3TSK
  void setDecodedTextFont (QFont const&);
  void setStopHSym();
  void setClockStyle(bool reset);
  void setAutoSeqButtonStyle(bool checked);
  void setMinButton();
  void autoStopTx(QString reason);
  /* CE3TSK: the three seams the sequencer's end-of-QSO behaviour goes through, so that what a
     finished QSO does to the transmitter, and what overrides the answer counters, is decided in
     one place each rather than at eight and three call sites. */
  void endOfQsoStopTx(QString const& reason);
  bool replyOtherOverridesCounters() const;
  bool haltTxWhenFrequencyTaken() const;
  /* CE3TSK: the sequencer's post-QSO hooks - what happens once a QSO has run its course.
     Declared here, defined in sequencer_hooks.cpp, which is the file that carries the policy. */
  bool afterQsoFinished(QString& hisCall, QString& grid, QString& rpt, int& prio, int& count,
                        bool& counters, QStringList const& statusNames);
  void beforeAutoselectPick(QString& hisCall);
  void afterAutoselectPick(bool acted, QString const& hisCall, int rx, int prio, QStringList const& statusNames);
  void onQsoAbandoned();
  void onCallPickedByHand(QString const& base_call);
  void readSequencerSettings();
  void writeHaltTxEvent(QString reason);
  void writeSettings();
  void createStatusBar();
  void msgBox(QString t);
  void genCQMsg();
  void cqWordChanged (QLineEdit * box, QString const& dir);   /* CE3TSK: the word after CQ - see the two boxes' slots */
  void showCqWord ();
  void takeCqWord (bool typed);
  void selectCqAgain (bool firstTabLast);
  void genStdMsgs(QString rpt);
  void regenerateForGrid ();             // CE3TSK 2026-10-14: the messages again after the own grid changed, the rest kept
  bool noGridToExchange (); /* CE3TSK: a contest exchanging grids selected, but no usable station grid */
  /* CE3TSK: cache the special operating activity from Configuration */
  void refreshSpecialOp (bool initial = false);
  QString m_convertPath;       /* CE3TSK: last file chosen in Convert bit depth, persisted */
  QString m_convertOutPath;    /* CE3TSK: and the directory the converted copy was last saved in */
  QValidator * m_bandValidator = nullptr;   /* CE3TSK: the live band validator, rebound with the combo */
  void bindBandCombo ();       /* CE3TSK: band selector + validator, rebound on a contest change */
  void refreshContestLog (bool reload);   /* CE3TSK: reload is required, see the body */
  void openContestLog (QString const& want, bool reload);   // (3.-253) the session's file as the contest log
  QString chooseContestSession (QString const& slug, bool atStart);   // (3.-253) contestsession.h's decision, the question asked
  QString askContestSession (QString const& slug, QString const& offered, QString const& fresh, int qsos, bool newFirst);
  void updateContestScore ();  /* CE3TSK: multipliers x points = score */
  void setAutoSeqLabel ();     /* CE3TSK: the AutoSeq button says what runs (autoseq_step::label_number ()) */
  void clearDX (QString reason);
  void contestReportAbort (QString const& call);   /* CE3TSK: he answered with a report, not a grid */
  void clearDXfields (QString reason);
  void logClearDX ();
  void countQSOs ();
  void autoFilter (bool);
  void enableTab1TXRB(bool);
  void dxbcallTxHaltedClear ();
  void lookup();
  void ba2msg(QByteArray ba, char* message);
  void msgtype(QString t, QLineEdit* tx);
  void stub();
  void statusChanged();
  void styleChanged();
  void darkStyleChanged ();   // CE3TSK
  // CE3TSK: colours that follow a state, painted again by styleChanged ()
  void setRigLamp (QString const& colour);
  void setBandLabelColour (QString const& colour);
  void setModeLabelStyle (QString const& mode);
  void setDxCallEntryColour (QString const& background);
  void setEnableTxButtonStyle ();
  // CE3TSK 2026-10-21: Wait and Reply (waitreply.h, WAIT_AND_REPLY_PLAN.md)
  bool waitReplyArmed () const;
  void waitReplyLine (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late);
  void waitReplyHold ();
  void waitReplyTimeout ();
  void waitReplyRepaint ();
  void settingsOkPause (bool begins);
  QTimer m_waitReplyTimer;        // its eight periods
  QString m_waitReplyHeld;        // the DX call the operator's Halt Tx or Stop held it for
  // CE3TSK 2026-10-21: Wait and Call (waitcall.h, WAIT_AND_CALL_PLAN.md)
  wait_call::Arm waitCallNow (QString const& band = {}) const;
  void waitCallArm ();
  wait_call::Line waitCallLineOf (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late) const;
  void waitCallAnswer (QString const& msg, unsigned lineSeconds, bool toUs, bool fromHim, bool late);
  void waitCallLine (QString const& line, unsigned lineSeconds, bool toUs, bool fromHim, bool late);
  void waitCallCounted ();
  void waitCallCheck (QString const& band = {});
  void waitCallGivenUp (QString const& why);
  void waitCallEnd (QString const& why, bool leaveTx = false);
  wait_call::Do waitCallDo (wait_call::Do const& d);
  void waitCallShow ();
  wait_call::Run m_waitCall;      // (3.-184) the state, what it was armed with, the calls made (waitcall.h)
  bool m_waitCallOwn {false};     // Enable Tx changed by it, or by Settings OK's pause while calling: not an end
  QTimer m_waitCallTimer;         // (3.-180) listening after the sixth call: to the end of the period after the next
  QLabel * waitcall_label {nullptr};   // the status bar's "Wait and Call K1ABC: ..."
  bool m_hideClearPhantoms {false};    // CE3TSK 2026-10-23: Misc > Hide clear phantom messages, as the windows hold it
  void removeOldSavedFiles ();   // CE3TSK 2026-10-23: Save > Remove saved files after 30 days (savepurge.h)
  void backUpLogs (bool atStart);   // CE3TSK 2026-12-13: File > Back up the logs at start and exit (logbackup.h)
  QString logBackupWhy (log_backup::Result const& result) const;   //   why one was not made, in the operator's language
  void logBackupNote (QStringList const& lines);                   //   its lines in ALL.TXT, without writeToALLTXT ()'s box
  void atuTune ();   // CE3TSK 2026-10-23: a right click on Tune - the radio's own antenna tuner (atutune.h)
  void swrLabel (unsigned swr);   // CE3TSK 2026-10-23: Halt Tx when SWR > 2.5 (swrguard.h) - the label and its colour
  void reservePowerColumn ();   // CE3TSK 2026-10-26: the Pwr column keeps its size with Output power (3.-211)
  void swrHalt (unsigned swr);    //   - the halt and its warning
  bool m_swrTripped {false};      //   halted for this transmission: its reading stays on the label until the next one
  bool m_swrBoxOpen {false};      //   one warning at a time
  unsigned m_swrShown {0};        //   (3.-197) the reading on the label, for a switch of style
  QElapsedTimer m_atuTuneClock;   // (3.-195) since the last right click that asked: Enable Tx is held 6 s after it
  void enableTxTip (QString const& waitCallState = {});   // (2026-10-23) Enable Tx's tooltip: the right click, the colours
  QString m_enableTxTip;               // its first line, the .ui's (translated)
  // CE3TSK 2026-10-23: sync to one station (stationsync.h, STATION_SYNC_PLAN.md)
  void stationSyncRequest ();
  void stationSyncAverageArmed (bool checked);
  void stationSyncRightClick ();
  void stationSyncCheck (QString const& band = {});
  void stationSyncLogged (QString const& call);
  void stationSyncMoment ();
  void stationSyncAverageResult (double avexdt);
  void stationSyncDo (station_sync::Do const& d);
  void stationSyncPaint ();
  station_sync::Run m_stationSync;   // the station synced to, the offsets in force and to come
  station_sync::Book m_stationHeard; // each station's newest decoded line: DT, the offset it was received under, when
  double m_decodeClockOffset {0.0};  // the clock offset the running decode's period was received under
  station_sync::PeriodOffsets m_periodOffsets;   // (the review 2026-10-23, 3) and each recent period's, for its late lines
  int m_handedPeriod {-1};           // the period (its index in the day) whose audio a decode last took
  qint64 m_clockMovedMs {0};         // (the review 2026-10-23, 5) the ms the clock jumped since the decode began
  void setHoundButtonStyle ();
  void setSpotButtonStyle ();
  void initLogIfNeeded ();
  void initConfirmedBook ();   // CE3TSK 2026-11-21 (TODO.md 3.-280)
  QStringList m_confirmedFiles;   // CE3TSK 2026-11-22: the confirmations files read last (Configuration::confirmations_files)
  LogBook m_pendingBook;          // CE3TSK 2026-11-22 (D10, D12): the log's QSOs confirmed for now, apart from the confirmations
  LogBook m_confirmedOnlyBook;    // CE3TSK 2026-12-19 (TODO.md 3.-399): the confirmed QSOs the log lacks - m_logBook asks it too
  void setTxStatusColour (QString const& colour);
  void setProgressBarStyle ();
  void applyPaneFloor ();   // CE3TSK: the right pane's floor under Narrow controls
  bool uiBuilt () const;   // CE3TSK: false until setupUi has installed the central widget
  void buildModeButtons ();   // CE3TSK: View > Mode buttons
  QVector<QPair<QPushButton *, QAction *>> m_modeButtons;   // CE3TSK 2026-09-28: in the menu's order
  // CE3TSK 2026-09-28: View > Band and mode buttons in one row
  bool bandButtonsShown () const;   // on their own row or on the one row
  void applyButtonRows ();          // the rows and the View entries, from the three settings
  void shareButtonRow ();           // each group's share of the one row
  QStringList oneRowModes () const; // CE3TSK 2026-12-04: the one row's modes, left to right (q65mode.h one_row_modes ())
  QString modeName (QAction const * action) const;   // an entry of the Mode menu by the name m_mode carries
  // CE3TSK 2026-09-26: the Mode menu's eight modes by the name m_mode carries, in one table
  struct ModeEntry {char const * name; QAction * action; void (MainWindow::*slot) ();};
  QVector<ModeEntry> const& modeTable () const;
  mutable QVector<ModeEntry> m_modeTable;             // filled by modeTable () on first use
  QAction * modeAction (QString const& mode) const;   // nullptr for a name that is no mode
  bool runModeSlot (QString const& mode);             // that mode's slot, ungated but for a mode not offered; false if none
  QActionGroup * m_modeGroup {nullptr};               // the eight; greyed while transmitting
  // CE3TSK: View > Band buttons
  void scheduleBandButtons ();
  void rebuildBandButtons ();
  void highlightBandButton ();
  void selectBandButton (Radio::Frequency frequency);
  // CE3TSK 2026-10-20: band hopping (bandhopping.h)
  void buildHopTab ();
  void rebuildHopList ();
  void hopTicksChanged ();
  void hopButtonClicked (bool checked);
  void hopTick ();                                 // m_hopTimer: a hop at the top of the minute
  void hopNow ();                                  // the next ticked entry, now
  void hopRightClick ();                           // the button's right click: hop now, if the station's state allows it
  bool backgroundFollows (QString const& mode) const;   // a background phase comes after a decode of this mode
  void stopHopping (QString const& why);           // why: shown in the status bar
  bool hopping () const;
  band_hopping::Gates hopGates () const;
  QString hopRefusalText (band_hopping::Refusal refusal) const;
  bool qsyTo (QString const& mode, Frequency f, QString const& skipped, QString const& from);   // the scheduler's QSY, and hopping's
  int messageTab () const;                         // CE3TSK 2026-10-20: Tab 1 or Tab 2, whichever was shown last
  void showBandChannels (QPushButton * button, QPoint const& at);   // CE3TSK 2026-09-26: the right click
  /* CE3TSK 2026-11-07: a mode button's right click, its decoding presets (modepresets.h); the mode's Presets submenu and the refresh of its
     ticks that its Decode menu runs as it opens, none for a mode without presets */
  struct ModePresets { QAction * mode; QMenu * presets; void (MainWindow::* refresh) (); };
  ModePresets modePresets (QAction const * mode) const;   // all three null: a mode without presets
  void showModePresets (QWidget * owner, QAction * mode, QPoint const& at);   // a mode button, or the preset lamp
  bool dialFrequencyWheel (QWheelEvent * event);   // CE3TSK
  bool dialFrequencyClick (QMouseEvent * event);   // CE3TSK 2026-09-28: clicks on the dial step it too
  qint64 dialStepAt (int x) const;                 //   the step under the pointer, see dialtuning.h
  void dialStep (qint64 hz);                       //   the wheel's and the clicks' one way to the dial
  void lookupDxCallOnQrz ();                       // CE3TSK
  void applyDialWheel ();
  bool dialWheelHolding () const;
  bool gridOK(QString g);
  bool gridRR73(QString g);
  bool reportRCVD(QStringList msg);
  bool rReportRCVD(QStringList msg);
  bool shortList(QString callsign);
  bool isAutoSeq73(QString const& text);
  void enableHoundAccess(bool b);
  bool superFoxActive () const {return m_superFox && m_houndMode && m_mode == "FT8";}   /* CE3TSK */
  /* CE3TSK: FT8 early start is an FT8-decoder option; a SuperFox ends later than an FT8 signal and
     its slot always runs to block 49. One answer for every place that asks (setStopHSym, the
     learlystart parameter, the replay lag estimate) - they disagreed once. */
  bool ft8EarlyStartInEffect () const {return m_FT8EarlyStart && !superFoxActive ();}
  /* CE3TSK: Lock Tx=Rx has no meaning under a SuperFox - the Fox's lines sit on its lowest tone and
     the Hound anywhere else - so it is out of effect while S-Hound is on. ONE answer for every
     place that consults the lock, the wide graph's own copy included (syncTxLock): guarding call
     sites one by one left the wide graph's setRxFreq -> setTxFreq -> setXIT path open, which with
     a split rig retuned the TX VFO on every Fox line. */
  bool txLockInEffect () const {return m_lockTxFreq && !superFoxActive ();}
  void syncTxLock ();
  bool superFoxHeardRecently (QString const& call, bool dialReadable) const;
  bool setTxFirst (bool first, bool syncButton);
  bool houndTxControl (bool hound, bool enableToo);
  void superFoxSearchReset ();
  void superFoxRxFollow (int hz);   /* CE3TSK: S-Hound - the RX box on the Fox */
  // Hound's TX frequency control needs a split rig off the common FT8 frequencies; a SuperFox needs none
  bool houndSplitMissing () const;
  void applySuperFoxMode ();   /* CE3TSK */
  void askFoxCode (QByteArray const& line, QString const& call, QString const& code);   /* CE3TSK */
  void foxVerification (QString const& call, QDateTime const& slotUtc, int hz, int outcome, int trouble, QString const& detail, QString const& server);   /* CE3TSK */
  void setHoundAppearance(bool hound);
  void setLastLogdLabel();
  void writeToALLTXT(QString const& text);
  bool openAllTxt (QFile& f);   // CE3TSK 2026-12-13 (3.-390): the month's ALL.TXT for every writer of it; told once when it cannot be opened
  alltxt_notice::State m_allTxtNotice;
  QLabel * alltxt_label {nullptr};   //   the status bar's "ALL.TXT" on red for as long as the file cannot be written
  void setTxMsgBtnColor();
  void resetTxMsgBtnColor();
  void transmit (double snr = 99.);
  void rigFailure (QString const& reason, QString const& detail);
  void pskSetLocal (QString const& band);          // CE3TSK 2026-10-20: the station details of that band (the antenna)
  QString m_pskLocalBand;                          //   the band PSK Reporter's station details were last set for
  void displayDialFrequency ();
  void transmitDisplay (bool);
  void processMessage(QString const& messages, qint32 position, bool alt, bool ctrl);
  void replyToUDP (QTime, qint32 snr, float delta_time, quint32 delta_frequency, QString const& mode, QString const& message_text, bool low_confidence, quint8 modifiers);
  void replayDecodes ();
  void postDecode (bool is_new, QString const& message, bool lowConfidence = false);   /* CE3TSK: lowConfidence - a likely phantom decode */
  void postWSPRDecode (bool is_new, QStringList message_parts);
  void enable_DXCC_entity ();
  void switch_mode (Mode);
  void commonActions();
  void WSPR_scheduling ();
  void setRig ();
  void WSPR_history(Frequency dialFreq, int ndecodes);
  QString WSPR_hhmm(int n);
  QString save_wave_file (QString const& name
                          , short const * data
                          , int seconds
                          , QString const& my_callsign
                          , QString const& my_grid
                          , QString const& mode
                          , Frequency frequency
                          , QString const& his_call
                          , QString const& his_grid
                          , JTDXDateTime * jtdxtime) const;
  void read_wav_file (QString const& fname);
  /* CE3TSK: convert one wav between 16 and 32 bit; oname empty = name it beside the source.
     Returns false with err set; err == EXISTS means the target was there already. */
  bool convert_wav_depth (QString const& fname, QString& oname, int& out_bits, QString& err);
  bool subProcessFailed (QProcess *, int exit_code, QProcess::ExitStatus);
  void check_decoder_identity (QString const& program);
  void subProcessError (QProcess *, QProcess::ProcessError);
  void on_the_minute ();
  void toggle_skipTx1();
};

extern int killbyname(const char* progName);
extern void getDev(int* numDevices,char hostAPI_DeviceName[][50],
                   int minChan[], int maxChan[],
                   int minSpeed[], int maxSpeed[]);
extern int next_tx_state(int pctx);

#endif // MAINWINDOW_H
