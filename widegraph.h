// -*- Mode: C++ -*-
#ifndef WIDEGRAPH_H
#define WIDEGRAPH_H
#include <QDialog>
#include <QScopedPointer>
#include <QDir>
#include "WFPalette.hpp"
#include "JTDXDateTime.h"
#define MAX_SCREENSIZE 2048

namespace Ui {
  class WideGraph;
}

class QSettings;
class Configuration;

class WideGraph : public QDialog
{
  Q_OBJECT

public:
  explicit WideGraph(QSettings *, JTDXDateTime * jtdxtime, QWidget *parent = 0);
  ~WideGraph ();

  void   dataSink2(float s[], float df3, int ihsym, int ndiskdata);
  void   setRxFreq(int n);
  int    rxFreq();
  int    nStartFreq();
  int    Fmin();
  int    Fmax();
  int    FmaxNow();   // CE3TSK 2026-12-07 (JTTY step 1): as Fmax (), by the plot's geometry as it stands
  int    fSpan();
  void   saveSettings();
  void   setRxRange(int fMin);
  void   setFsample(int n);
  void   setPeriod(double trperiod, int nsps);
  void   setTxFreq(int n);
  void   setMode(QString mode);
  void   setTopJT65(int n);
  void   setModeTx(QString modeTx);
  void   setLockTxFreq(bool b);
  void   setFilter(bool b);
  void   setHoundFilter(bool b);
  void	 setDarkStyle(bool b);
  bool   scale();
  bool   flatten();
  void   setTol(int n);
  void   setSubMode(int n);                    // CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): Q65's sub-mode
  void   setRedFile(QString const& name);      //   the file of Q65's sync curves
  void   drawRed();                            //   a decode has ended: the lower plot anew
  int    q65CurvePoints(bool averaged) const;  //   the points of the curve last drawn - this period's, or the averaged one
  void   setRxBand(QString band);
  void   setWSPRtransmitted();
  // CQ calls on the waterfall (cqspots.h): a station calling CQ, decoded on audio frequency freq (Hz) on the air of
  // dial (Hz), mode and replay (a recording); the air the waterfall shows now; and whether "CQ calls" is on at all
  void   addCqCall(QString const& call, int freq, qint64 dial, QString const& mode, bool replay);
  void   setCqOrigin(qint64 dial, QString const& mode, bool replay);
  bool   cqCallsOn() const;
  // (2026-11-15) a line the Band Activity window shows, with its period's time and air: named over its trace (tracespots.h);
  // a recording about to be drawn
  void   addDecode(QString const& message, int snr, int freq, int time_s, qint64 dial, QString const& mode, bool replay);
  void   beginReplay();

signals:
  void freezeDecode2(int n);
  void f11f12(int n);
  void setXIT2(int n);
  void setFreq3(int rxFreq, int txFreq);
  void setRxFreq3(int rxFreq);
  void filter_on3();
  void toggle_filter3();
  void esc_key();

public slots:
  void wideFreezeDecode(int n);
  void setFreq2(int rxFreq, int txFreq);
  void setRxFreq2(int rxFreq);
  void filter_on2();
  void toggle_filter2();
  void setDialFreq(double d);

protected:
  bool eventFilter (QObject * object, QEvent * event) override;   // CE3TSK: keeps Controls above the scale line
  void showEvent (QShowEvent *) override;   // CE3TSK: see restoreSavedGeometry ()
  virtual void keyPressEvent( QKeyEvent *e );
  void closeEvent (QCloseEvent *);

private slots:
  void on_waterfallAvgSpinBox_valueChanged(int arg1);
  void on_bppSpinBox_valueChanged(int arg1);
  void on_spec2dComboBox_currentIndexChanged(int n);
  void on_fSplitSpinBox_valueChanged(int n);
  void on_fStartSpinBox_valueChanged(int n);
  void on_paletteComboBox_activated (int index);   // CE3TSK 2026-12-12: a row is known by its kind and name, not by its text
  void on_timestampComboBox_currentIndexChanged(int n);
  void on_cbScale_toggled(bool b);
  void on_cbFlatten_toggled(bool b);
  void on_cbControls_toggled(bool b);
  void on_cbBars_toggled(bool b);
  void on_cbFreq_toggled(bool b);
  void on_cqCallsSpinBox_valueChanged(int n);
  void on_adjust_palette_push_button_clicked (bool);
  void on_gainSlider_valueChanged(int value);
  void on_zeroSlider_valueChanged(int value);
  void on_gain2dSlider_valueChanged(int value);
  void on_zero2dSlider_valueChanged(int value);
  void on_sbPercent2dPlot_valueChanged(int n);

private:
  /* CE3TSK 2026-09-26: the geometry the operator left, applied once the layout has settled.
     See restoreSavedGeometry () in widegraph.cpp for why it cannot be done in the constructor. */
  void restoreSavedGeometry ();
  QByteArray m_savedGeometry;
  QSize m_savedMinHint;
  bool m_hadSavedGeometry {false};   // no geometry ever saved: the layout's own hint decides
  bool m_geometryQueued {false};      // the deferred restore has been asked for
  bool m_geometryRestored {false};    // ... and has run: only then may the geometry be saved

  bool   readPalette();
  // CE3TSK 2026-12-12 (palettepresets.h): the selector's list, and the Documents folder
  void   fillPalettes ();
  QString paletteDocuments () const;
  static bool opensList (QEvent * event);   // CE3TSK 2026-12-19: a press that opens the selector's list

  QScopedPointer<Ui::WideGraph> ui;

  QSettings * m_settings;
  QDir m_palettes_path;
  WFPalette m_userPalette;
  // CE3TSK 2026-12-12: a palette file of the Documents folder chosen in the selector (its name; empty: none -
  // m_waterfallPalette says what is in use), the folder the palette dialog's Import... starts in (empty: the
  // Documents folder), the selector's own tool tip, and the style - for the colours of its rows
  QString m_paletteFile;
  QString m_paletteImportDir;
  QString m_paletteTip;
  bool m_useDarkStyle {false};
  // CE3TSK 2026-12-19: the selector's list has been opened - from then on fillPalettes () reads the Documents folder
  bool m_documentsListed {false};

  double m_tr0;
  double m_TRperiod;

  qint32 m_waterfallAvg;
  qint32 m_nsps;
  qint32 m_fMin;
  qint32 m_fMax;
  qint32 m_nSubMode;
  qint32 m_Percent2DScreen;
  qint32 m_topJT65;
  qint32 m_timestamp;

  bool	 m_bars;
  bool	 m_freq;
  bool   m_lockTxFreq;
  bool   m_filter;
  bool   m_bScale;
  bool   m_bFlatten;
  bool   m_bHaveTransmitted;    //Set true at end of a WSPR transmission
  JTDXDateTime * m_jtdxtime;

  QString m_mode;
  QString m_modeTx;
  QString m_waterfallPalette;
};

#endif // WIDEGRAPH_H
