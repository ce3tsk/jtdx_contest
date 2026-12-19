#include "widegraph.h"
#include <QApplication>
#include <QTimer>   /* CE3TSK: the queued geometry restore */
#include "geometryrestore.h"   /* CE3TSK 2026-09-26: the restore rule, shared */
#include <QSettings>
#include <QSignalBlocker>
#include <QStandardPaths>   /* CE3TSK 2026-12-12: the Documents folder, for the palette selector */
#include <qmath.h>
#include "palettepresets.h"
#include "paletterows.h"
#include "Radio.hpp"
#include "ui_widegraph.h"
#include "commons.h"
#include "Configuration.hpp"
#include "tooltip_wrap.hpp"   /* CE3TSK */
#include "moc_widegraph.cpp"
#include "JTDXMessageBox.hpp"
static float swide[MAX_SCREENSIZE];

namespace
{
  auto user_defined = QObject::tr ("User Defined");
}

WideGraph::WideGraph(QSettings * settings, JTDXDateTime * jtdxtime, QWidget *parent) :
  QDialog(parent),
  ui(new Ui::WideGraph),
  m_settings (settings),
  m_palettes_path {":/Palettes"},
  m_tr0 {0.0},
  m_lockTxFreq {false},
  m_filter {false},
  m_jtdxtime {jtdxtime}
{
  ui->setupUi(this);
  wrap_tooltips (this);   /* CE3TSK: as in MainWindow - Qt leaves plain tooltips unwrapped */

  setWindowTitle (QApplication::applicationName () + " - " + tr ("Wide Graph"));
  setWindowFlags (Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
  // (2026-11-15) tooltips also while another window is the active one: Qt shows a resting mouse's tooltip only in the
  // active window, and the waterfall is looked at with the main window active - a CQ call's tooltip (plotter.cpp) would
  // show only after a click into the Wide Graph
  setAttribute (Qt::WA_AlwaysShowToolTips);
  setMaximumWidth (MAX_SCREENSIZE);
  setMaximumHeight (880);

  ui->widePlot->m_jtdxtime = m_jtdxtime;
  ui->widePlot->setCursor(Qt::CrossCursor);
  ui->widePlot->setMaximumHeight(800);
  ui->widePlot->setCurrent(false);
  ui->cbControls->setCursor(Qt::ArrowCursor);
  ui->cbControls->installEventFilter (this);   // CE3TSK: see eventFilter ()
  ui->cbBars->setCursor(Qt::ArrowCursor);

  connect(ui->widePlot, SIGNAL(freezeDecode1(int)),this,
          SLOT(wideFreezeDecode(int)));

  connect(ui->widePlot, SIGNAL(setFreq1(int,int)),this,
          SLOT(setFreq2(int,int)));

  connect(ui->widePlot, SIGNAL(setRxFreq1(int)),this,
          SLOT(setRxFreq2(int)));

  connect(ui->widePlot, SIGNAL(filter_on1()),this,
          SLOT(filter_on2()));

  connect(ui->widePlot, SIGNAL(toggle_filter1()),this,
          SLOT(toggle_filter2()));

  //Restore user's settings
  m_settings->beginGroup("WideGraph");
  /* CE3TSK 2026-09-26: the size the operator left is applied here AND, properly, on the first
     show - see restoreSavedGeometry (). See UI_DARK_STYLE.md. */
  m_savedGeometry = m_settings->value ("geometry").toByteArray ();
  m_savedMinHint = m_settings->value ("geometryMinHint").toSize ();
  /* 2026-09-26: a geometry Qt refuses (either screen more than 25 % wider than the other -
     geometryrestore.h) counts as none: the window then opens as a fresh profile does, instead of at
     the .ui's 834x520 (measured). Only restored here - the growth rule waits for the settled layout,
     in restoreSavedGeometry (), because the minimum is transiently large during construction. */
  m_hadSavedGeometry = JTDX::restore_grown_geometry (this, m_savedGeometry, QSize {});   // as saved, and a refusal logged
  /* Nothing has ever been saved - a fresh profile: open at what the layout asks for, exactly as
     this window always did. Only a size the OPERATOR chose is worth defending against the layout,
     and that one is applied after the first show, in restoreSavedGeometry (). */
  if (!m_hadSavedGeometry) resize (size ().expandedTo (sizeHint ()));

  if(m_settings->value("PlotZero").toInt()>=-50 && m_settings->value("PlotZero").toInt()<=50)
    ui->widePlot->setPlotZero(m_settings->value("PlotZero", 0).toInt());
  else ui->widePlot->setPlotZero(0);

  if(m_settings->value("PlotGain").toInt()>=-50 && m_settings->value("PlotGain").toInt()<=50)
    ui->widePlot->setPlotGain(m_settings->value("PlotGain", 0).toInt());
  else ui->widePlot->setPlotGain(0);

  if(m_settings->value("Plot2dGain").toInt()>=-50 && m_settings->value("Plot2dGain").toInt()<=50)
    ui->widePlot->setPlot2dGain(m_settings->value("Plot2dGain", 0).toInt());
  else ui->widePlot->setPlot2dGain(0);

  if(m_settings->value("Plot2dZero").toInt()>=-50 && m_settings->value("Plot2dZero").toInt()<=50)
    ui->widePlot->setPlot2dZero(m_settings->value("Plot2dZero", 0).toInt());
  else ui->widePlot->setPlot2dZero(0);

  ui->zeroSlider->setValue(ui->widePlot->plotZero());
  ui->gainSlider->setValue(ui->widePlot->plotGain());
  ui->gain2dSlider->setValue(ui->widePlot->plot2dGain());
  ui->zero2dSlider->setValue(ui->widePlot->plot2dZero());

  ui->gainWFLabel->setText("Gain " + QString::number(ui->gainSlider->value()));
  ui->zeroWFLabel->setText("Zero " + QString::number(ui->zeroSlider->value()));
  ui->gainSpecLabel->setText("Gain " + QString::number(ui->gain2dSlider->value()));
  ui->zeroSpecLabel->setText("Zero " + QString::number(ui->zero2dSlider->value()));

  int n = m_settings->value("BinsPerPixel",5).toInt(); if(!(n>=1 && n<=100)) n=5;

  m_timestamp = 1; int itstamp=m_settings->value("Timestamp",1).toInt();
  QString ststamp=m_settings->value("Timestamp","1").toString();
  if(ststamp == "0" || ststamp == "1" || ststamp == "2") m_timestamp = itstamp; 
  ui->timestampComboBox->setCurrentIndex(m_timestamp); ui->widePlot->setTimestamp(m_timestamp);

  m_bars=m_settings->value("Bars",true).toBool();
  ui->cbBars->setChecked(m_bars);
  ui->widePlot->setBars(m_bars);
  
  m_freq=m_settings->value("Freq",false).toBool();
  ui->cbFreq->setChecked(m_freq);
  ui->widePlot->showFreq(m_freq);

  /* CQ calls at the bottom of the waterfall (cqspots.h, Michael DO3BOX): seconds, 0 = off; 30 the default (TODO.md 3.-250,
     the operator: on by default) and what a value out of the spin box's range, or no number at all, falls back to */
  bool cqCallsRead {false};
  int cqCalls=m_settings->value("CqCalls",30).toInt(&cqCallsRead); if(!cqCallsRead || !(cqCalls>=0 && cqCalls<=600)) cqCalls=30;
  ui->cqCallsSpinBox->setValue(cqCalls);
  ui->widePlot->setCqDuration(cqCalls);   // the spin box signals only a change from its default

  m_bScale=m_settings->value("Scale",true).toBool();
  ui->cbScale->setChecked(m_bScale);
  ui->widePlot->setScale(m_bScale);

  m_bFlatten=m_settings->value("Flatten",false).toBool();
  ui->cbFlatten->setChecked(m_bFlatten);
  ui->widePlot->setFlatten(m_bFlatten);

  if(m_settings->value("PlotWidth").toInt()>=636 && m_settings->value("PlotWidth").toInt()<=4096)
    ui->widePlot->setBreadth(m_settings->value("PlotWidth",1000).toInt());
  else ui->widePlot->setBreadth(1000);

  ui->bppSpinBox->setValue(n);

  m_Percent2DScreen=m_settings->value("Percent2D",30).toInt();
  if(!(m_Percent2DScreen>=0 && m_Percent2DScreen<=100)) m_Percent2DScreen =30;
  ui->sbPercent2dPlot->setValue(m_Percent2DScreen);

  m_waterfallAvg = m_settings->value("WaterfallAvg",1).toInt();
  if(!(m_waterfallAvg>=1 && m_waterfallAvg<=50)) m_waterfallAvg=1;
  ui->waterfallAvgSpinBox->setValue(m_waterfallAvg); ui->widePlot->setWaterfallAvg(m_waterfallAvg);

  ui->widePlot->setCurrent(m_settings->value("Current",true).toBool());
  ui->widePlot->setCumulative(m_settings->value("Cumulative",false).toBool());
  ui->widePlot->setQ65Sync(m_settings->value("Q65_Sync",false).toBool());   // CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): WSJT-X's key
  if(ui->widePlot->current()) ui->spec2dComboBox->setCurrentIndex(0);
  if(ui->widePlot->cumulative()) ui->spec2dComboBox->setCurrentIndex(1);
  if(ui->widePlot->q65Sync()) ui->spec2dComboBox->setCurrentIndex(2);

  int nbpp=m_settings->value("BinsPerPixel",5).toInt(); if(!(nbpp>=1 && nbpp<=100)) nbpp=5;
  ui->widePlot->setBinsPerPixel(nbpp);

  if(m_settings->value("StartFreq",50).toInt()>=0 && m_settings->value("StartFreq",50).toInt()<=4900) {
    ui->widePlot->setStartFreq(m_settings->value("StartFreq",50).toInt());
    ui->fStartSpinBox->setValue(ui->widePlot->startFreq());
  }
  else {
    ui->widePlot->setStartFreq(50);
    ui->fStartSpinBox->setValue(50);
  }

  // CE3TSK 2026-12-12: the palette is kept by its name; one that was renamed is read under its name of today
  // (palettepresets.h: "Alternative" is "YO2MAX")
  m_waterfallPalette = palette_presets::stored (m_settings->value ("WaterfallPalette", "Default").toString ());
  m_userPalette = WFPalette {m_settings->value("UserPalette").value<WFPalette::Colours> ()};
  // CE3TSK 2026-12-12: a palette file of the Documents folder that was chosen (a key of its own - a version before
  // this one reads WaterfallPalette alone and comes up with the palette chosen before the file), and Import's folder
  m_paletteFile = m_settings->value ("WaterfallPaletteFile", QString {}).toString ();
  m_paletteImportDir = m_settings->value ("PaletteImportDir", QString {}).toString ();

  int m_fMin = m_settings->value ("Fmin", 2400).toInt (); if(!(m_fMin>=0 && m_fMin<=5000)) m_fMin=2400;
  ui->fSplitSpinBox->setValue (m_fMin);
  setRxRange (m_fMin);
  ui->controls_widget->setVisible(!m_settings->value("HideControls",false).toBool());
  ui->cbControls->setChecked(!m_settings->value("HideControls",false).toBool());

  m_settings->endGroup();

  saveSettings ();		// update config with defaults

  // CE3TSK 2026-12-12: the selector's list (fillPalettes ()); read anew when the selector is clicked. Its rows are
  // drawn by a delegate under which they keep their colours in the dark style, and their height (paletterows.h)
  m_paletteTip = ui->paletteComboBox->toolTip ();
  ui->paletteComboBox->setItemDelegate (new PaletteRowDelegate {ui->paletteComboBox});
  ui->paletteComboBox->installEventFilter (this);
  fillPalettes ();
  readPalette ();
  m_bHaveTransmitted=false;
}

WideGraph::~WideGraph ()
{
}

/* CE3TSK 2026-09-26: the operator's own size, restored where it sticks.
   The waterfall reopened bigger than it was left, and the constructor is the wrong place to fix
   that: while WideGraph is being built the controls row is still part of the layout (it is hidden
   a few lines later when Controls is off), so minimumSizeHint () is transiently large - measured
   863x185 against 200x100 once the layout has settled - and Qt widens the window to that transient
   minimum when it is shown. The old code made it worse by clamping to sizeHint (), the PREFERRED
   size (915x265 here), so a waterfall dragged short came back tall every time.
   So the saved geometry is applied AGAIN, queued after the first show, when the layout has settled
   and nothing will stretch it back. With no saved geometry at all - a fresh profile - the layout's
   own sizeHint () still decides, as it always did; a size the operator chose prevails over it. The growth rule is the main window's (restoreMainGeometry,
   2026-09-15): grow only by as much as the layout's minimum has RISEN since the geometry was saved
   - which is what a larger application font does - and never past that minimum. Since 2026-09-26
   it is one function for the three windows, geometryrestore.h. */
void WideGraph::showEvent (QShowEvent * e)
{
  QDialog::showEvent (e);
  if (!m_geometryQueued)
    {
      m_geometryQueued = true;   // once per run, even if the operator closes and reopens it -
      QTimer::singleShot (0, this, [this] { restoreSavedGeometry (); });   // a size set during
    }                                        // the session must not be undone by a second show
}

void WideGraph::restoreSavedGeometry ()
{
  /* From here the window is what the operator will see, so saveSettings () may write it back. This
     is set even for a fresh profile, or the size chosen in the very first session would never be
     saved at all. */
  m_geometryRestored = true;
  if (!m_hadSavedGeometry) return;   // none saved, or refused: the constructor's sizeHint stands
  JTDX::restore_grown_geometry (this, m_savedGeometry, m_savedMinHint);   // geometryrestore.h
}

void WideGraph::closeEvent (QCloseEvent * e)
{
  saveSettings ();
  QDialog::closeEvent (e);
}

void WideGraph::saveSettings()                                           //saveSettings
{
  m_settings->beginGroup ("WideGraph");
  /* CE3TSK 2026-09-26: the geometry only once the window has really been through a show. The
     constructor calls this to write the defaults out, and at that moment the window still has the
     size the layout wanted DURING construction - writing it here threw away the size the operator
     had left, before restoreSavedGeometry () ever ran. */
  if (m_geometryRestored)
    {
      m_settings->setValue ("geometry", saveGeometry ());
      m_settings->setValue ("geometryMinHint", minimumSizeHint ());
    }
  m_settings->setValue ("PlotZero", ui->widePlot->plotZero());
  m_settings->setValue ("PlotGain", ui->widePlot->plotGain());
  m_settings->setValue ("Plot2dGain", ui->widePlot->plot2dGain());
  m_settings->setValue ("Plot2dZero", ui->widePlot->plot2dZero());
  m_settings->setValue ("PlotWidth", ui->widePlot->plotWidth ());
  m_settings->setValue ("BinsPerPixel", ui->bppSpinBox->value ());
  m_settings->setValue ("Percent2D",m_Percent2DScreen);
  m_settings->setValue ("WaterfallAvg", ui->waterfallAvgSpinBox->value ());
  m_settings->setValue ("Current", ui->widePlot->current());
  m_settings->setValue ("Cumulative", ui->widePlot->cumulative());
  m_settings->setValue ("Q65_Sync", ui->widePlot->q65Sync());
  m_settings->setValue ("BinsPerPixel", ui->widePlot->binsPerPixel ());
  m_settings->setValue ("StartFreq", ui->widePlot->startFreq ());
  m_settings->setValue ("WaterfallPalette", m_waterfallPalette);
  m_settings->setValue ("UserPalette", QVariant::fromValue (m_userPalette.colours ()));
  m_settings->setValue ("WaterfallPaletteFile", m_paletteFile);      // CE3TSK 2026-12-12: empty - no file is in use
  m_settings->setValue ("PaletteImportDir", m_paletteImportDir);     //                    empty - the Documents folder
  m_settings->setValue ("Fmin", m_fMin);
  m_settings->setValue ("Timestamp",m_timestamp);
  m_settings->setValue ("Scale",m_bScale);
  m_settings->setValue ("Flatten",m_bFlatten);
  m_settings->setValue ("HideControls", ui->controls_widget->isHidden ());
  m_settings->setValue ("Bars", m_bars);
  m_settings->setValue ("Freq", m_freq);
  m_settings->setValue ("CqCalls", ui->cqCallsSpinBox->value ());
  m_settings->endGroup ();
}

void WideGraph::dataSink2(float s[], float df3, int ihsym, int ndiskdata)  //dataSink2
{
  static float splot[NSMAX];
  int nbpp = ui->widePlot->binsPerPixel();
  static int n=0;

  //Average spectra over specified number, m_waterfallAvg
  if (n==0) {
    for (int i=0; i<NSMAX; i++)
      splot[i]=s[i];
  } else {
    for (int i=0; i<NSMAX; i++)
      splot[i] += s[i];
  }
  n++;

  if (n>=m_waterfallAvg) {
    for (int i=0; i<NSMAX; i++)
        splot[i] /= n;                       //Normalize the average
    n=0;
    int i=int(ui->widePlot->startFreq()/df3 + 0.5);
    /* CE3TSK: the columns begin at the waterfall's start frequency, so only the span that is
       left is summed - 5000/(nbpp*df3) counted the whole range from a shifted start and walked i
       past splot[NSMAX] once the start was not zero and a pixel took four bins or more (66 floats
       past the end at Start 50 Hz with 5 bins/pixel). Rounded, not truncated, and the count is
       NOT shortened for the array bound: CPlotter::draw () paints XfromFreq (5000.0) columns,
       which is this same rounded quotient, and any column left unwritten keeps what the previous
       cycle put there - including a retained 1e30 transmit flag, which then poisons the median
       and the flatten fit for the whole row. So every column is written and the last one simply
       sums the bins that exist. */
    int jz=(5000.0 - ui->widePlot->startFreq())/(nbpp*df3) + 0.5;
		if(jz>MAX_SCREENSIZE) jz=MAX_SCREENSIZE;
    if(jz<0) jz=0;
    for (int j=0; j<jz; j++) {
      float sum=0;
      for (int k=0; k<nbpp; k++) {
        if(i<NSMAX) sum += splot[i];
        i++;
      }
      swide[j]=sum;
    }

// Time according to this computer
    qint64 ms = m_jtdxtime->currentMSecsSinceEpoch2() % 86400000;
    double tr = fmod(0.001*ms,m_TRperiod);
    if((ndiskdata && ihsym <= m_waterfallAvg) || (!ndiskdata && tr<m_tr0)) {
      float flagValue=1.0e30;
      if(m_bHaveTransmitted) flagValue=2.0e30;
      for (int i=0; i<2048; i++) {
        swide[i] = flagValue;
      }
      m_bHaveTransmitted=false;
    }
    m_tr0=tr;
    ui->widePlot->draw(swide,true);
  }
}

void WideGraph::on_bppSpinBox_valueChanged(int n)                            //bpp
{
  ui->widePlot->setBinsPerPixel(n);
}

void WideGraph::on_waterfallAvgSpinBox_valueChanged(int n)                  //Navg
{
  m_waterfallAvg = n;
  ui->widePlot->setWaterfallAvg(n);
}

void WideGraph::keyPressEvent(QKeyEvent *e)                                 //F11, F12
{  
  switch(e->key())
  {
  int n;
  case Qt::Key_F11:
    n=11;
    if(e->modifiers() & Qt::ControlModifier) n+=100;
    emit f11f12(n);
    break;
  case Qt::Key_F12:
    n=12;
    if(e->modifiers() & Qt::ControlModifier) n+=100;
    emit f11f12(n);
    break;
  case Qt::Key_Z:
    if(e->modifiers() & Qt::AltModifier) {
      emit toggle_filter3 ();
      return;
    }
    break;
  case Qt::Key_Escape:
    emit esc_key ();
    break;
  default:
    QDialog::keyPressEvent (e);
  }
}

void WideGraph::setRxFreq(int n)                                           //setRxFreq
{
  ui->widePlot->setRxFreq(n);
  ui->widePlot->draw(swide,false);
  if(m_lockTxFreq) setTxFreq(n);
}

int WideGraph::rxFreq()                                                   //rxFreq
{
  return ui->widePlot->rxFreq();
}

int WideGraph::nStartFreq()                                             //nStartFreq
{
  return ui->widePlot->startFreq();
}

void WideGraph::wideFreezeDecode(int n)                              //wideFreezeDecode
{
  emit freezeDecode2(n);
}

void WideGraph::setRxRange(int fMin)                                //setRxRange
{
  ui->widePlot->setRxRange(fMin);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

int WideGraph::Fmin()                                              //Fmin
{
  return m_fMin;
}

int WideGraph::Fmax()                                              //Fmax
{
  int n=ui->widePlot->Fmax();
  if(n>5000) n=5000;
  return n;
}

int WideGraph::FmaxNow()   // CE3TSK 2026-12-07 (JTTY step 1): plotter.cpp fmaxNow ()
{
  int n=ui->widePlot->fmaxNow();
  if(n>5000) n=5000;
  return n;
}

int WideGraph::fSpan()
{
  return ui->widePlot->fSpan ();
}

void WideGraph::setPeriod(double trperiod, int nsps)                  //SetPeriod
{
  m_TRperiod=trperiod;
  m_nsps=nsps;
  ui->widePlot->setNsps(trperiod, nsps);
}

void WideGraph::setTxFreq(int n)                                   //setTxFreq
{
  emit setXIT2(n);
  ui->widePlot->setTxFreq(n);
}

void WideGraph::setMode(QString mode)                              //setMode
{
  m_mode=mode;
  ui->fSplitSpinBox->setVisible(m_mode=="JT9+JT65");
  ui->labTime->setVisible(m_mode!="JT9+JT65"); ui->timestampComboBox->setVisible(m_mode!="JT9+JT65");
  ui->widePlot->setMode(mode);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::setTopJT65(int n)                              //set top JT65 RX freq
{
  m_topJT65=n;
  ui->widePlot->setTopJT65(n);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::setModeTx(QString modeTx)                          //setModeTx
{
  m_modeTx=modeTx;
  ui->widePlot->setModeTx(modeTx);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}
                                                        //Current-Cumulative-Yellow
void WideGraph::on_spec2dComboBox_currentIndexChanged(int n)
{
  ui->widePlot->setCurrent(false);
  ui->widePlot->setCumulative(false);
  ui->widePlot->setQ65Sync(false);
  if(n==0) ui->widePlot->setCurrent(true);
  if(n==1) ui->widePlot->setCumulative(true);
  if(n==2) ui->widePlot->setQ65Sync(true);   // CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): the two sync curves of Q65's last decode
  if(ui->widePlot->m_bScaleOK) ui->widePlot->draw(swide,false,n==2);
}

void WideGraph::on_fSplitSpinBox_valueChanged(int n)              //fSplit
{
  m_fMin=n;
  setRxRange(m_fMin);
}

void WideGraph::setLockTxFreq(bool b)                             //LockTxFreq
{
  m_lockTxFreq=b;
  ui->widePlot->setLockTxFreq(b);
}

void WideGraph::setFilter(bool b)                             //Filter
{
  m_filter=b;
  ui->widePlot->setFilter(b);
}

void WideGraph::setHoundFilter(bool b)
{
  ui->widePlot->setHoundFilter(b);
}

/* CE3TSK: the Controls check box floats over the plotter's 30 px frequency scale at a fixed position
   from the .ui, its bottom at y 27. Fitting widget size limits to the size hint - at startup and on
   a style or font change - makes it taller, and growing downwards it covered the scale's separator
   line. Keep its bottom where the .ui put it, whatever its height. */
bool WideGraph::eventFilter (QObject * object, QEvent * event)
{
  if (object == ui->cbControls && QEvent::Resize == event->type ())
    {
      int const y {qMax (0, 27 - ui->cbControls->height ())};
      if (ui->cbControls->y () != y) ui->cbControls->move (ui->cbControls->x (), y);
    }
  // CE3TSK 2026-12-12: the selector clicked - its list is read anew: the Documents folder's palette files as they are now.
  // 2026-12-19: or opened from the keyboard, by the keys QComboBox opens its list with (F4, Space, Alt+Down); and only
  // from the first time the list is opened on is the Documents folder read at all (fillPalettes ())
  if (object == ui->paletteComboBox && opensList (event))
    {
      m_documentsListed = true;
      fillPalettes ();
    }
  return QDialog::eventFilter (object, event);
}

bool WideGraph::opensList (QEvent * event)
{
  if (QEvent::MouseButtonPress == event->type ()) return true;
  if (QEvent::KeyPress != event->type ()) return false;
  auto const * const key = static_cast<QKeyEvent *> (event);
  switch (key->key ())
    {
    case Qt::Key_F4: return !key->modifiers ();
    case Qt::Key_Space: return true;
    case Qt::Key_Down: return key->modifiers ().testFlag (Qt::AltModifier);
    default: return false;
    }
}

void WideGraph::setDarkStyle(bool b)
{
  m_useDarkStyle = b;   // CE3TSK 2026-12-12: the selector's rows have their colours by the style
  fillPalettes ();
  ui->widePlot->setDarkStyle(b);
}

/* CE3TSK 2026-12-12 (the operator's idea; palettepresets.h has the rules): the palette selector's list.
   "Default" first, on green - with a tool tip that says it is kept inside the program, and that
   palette files exported to the Documents folder appear in the list; the other palettes kept inside the program
   by name as they were, YO2MAX's among them; then the palette files of the Documents folder - those that read so -
   on another colour, with a tool tip that says where they are; "User Defined" last. A row is known by its kind and
   its name (the item's data), never by its text. The row of the palette in use is shown, and it is the one row
   in bold (the operator, 2026-12-13; "Default" was bold whatever was in use): in the open list the row under the
   pointer is drawn as the chosen one, so nothing else there says which palette the waterfall has. A file that was
   chosen and is gone, or is no palette any more, gives way to what was chosen before it. */
void WideGraph::fillPalettes ()
{
  auto * const box = ui->paletteComboBox;
  QString const documents {paletteDocuments ()};
  QBrush const green {QColor {Radio::convert_dark ("#c4ffc4", m_useDarkStyle)}}, cream {QColor {Radio::convert_dark ("#fdedc5", m_useDarkStyle)}};
  QString const lead_tip {wrap_tooltip (tr ("A palette saved inside the program.") + "\n"
                                        + tr ("Palette files (*.pal) exported to %1 appear in this list.").arg (QDir::toNativeSeparators (documents)))};
  QString const file_tip {wrap_tooltip (tr ("A palette file (*.pal) in %1.").arg (QDir::toNativeSeparators (documents)))};
  QFont bold {box->font ()};
  bold.setBold (true);
  auto add = [box] (QString const& text, int kind, QString const& name) {
    box->addItem (text);
    box->setItemData (box->count () - 1, kind, Qt::UserRole);
    box->setItemData (box->count () - 1, name, Qt::UserRole + 1);
  };
  // the row of the palette in use, by its name - a file's ends ".pal", which no other row's does; none: -1
  auto inUse = [this, box] {
    return box->findData (m_paletteFile.isEmpty () ? m_waterfallPalette : m_paletteFile, Qt::UserRole + 1);
  };
  bool gone {false};
  {
    QSignalBlocker const quiet {box};
    box->clear ();
    QStringList names;
    for (auto const& file : m_palettes_path.entryList (QDir::NoDotAndDotDot | QDir::System | QDir::Hidden | QDir::AllDirs | QDir::Files, QDir::DirsFirst))
      names << file.left (file.length () - 4);
    QStringList taken {user_defined};
    for (auto const& name : palette_presets::ordered (names))
      {
        add (name, palette_presets::BuiltIn, name);
        taken << name;
        if (!palette_presets::leads (name)) continue;
        box->setItemData (box->count () - 1, green, Qt::BackgroundRole);
        box->setItemData (box->count () - 1, lead_tip, Qt::ToolTipRole);
      }
    /* CE3TSK 2026-12-19: the Documents folder is read only once the list has been opened (m_documentsListed). On
       macOS the first read of that folder by a build asks the operator's leave ("JTDX_contest would like to access
       files in your Documents folder") and waits for the answer - read here while the window was being built, it
       held the start of the program behind that question, before any window, with every new build (rc14 in the
       macOS 15 test machine: the window never came, the decoder never started). Until the list is opened the one
       palette file in use, if one is, is the folder's only file listed - it is read anyway, for the waterfall's
       colours - so that it keeps its row and stays chosen. */
    QStringList const shown {m_documentsListed ? palette_presets::files (documents)
                             : m_paletteFile.isEmpty () ? QStringList {} : QStringList {m_paletteFile}};
    for (auto const& file : shown)
      {
        try
          {
            if (WFPalette {QDir {documents}.absoluteFilePath (file)}.colours ().isEmpty ()) continue;
          }
        catch (std::exception const&)
          {
            continue;             // something else's ".pal": not listed
          }
        QString const text {palette_presets::entry (file, taken)};
        taken << text;
        add (text, palette_presets::File, file);
        box->setItemData (box->count () - 1, cream, Qt::BackgroundRole);
        box->setItemData (box->count () - 1, file_tip, Qt::ToolTipRole);
      }
    add (user_defined, palette_presets::User, user_defined);
    int row {inUse ()};
    if (row < 0 && !m_paletteFile.isEmpty ())
      {
        m_paletteFile.clear ();   // the file that was chosen is gone, or is no palette any more
        gone = true;
        row = inUse ();
      }
    if (row < 0)
      {
        m_waterfallPalette = "Default";
        row = inUse ();
      }
    box->setCurrentIndex (row);
    box->setItemData (row, bold, Qt::FontRole);   // the palette in use, whatever kind of row it is - and no other
    // the selector's own tool tip, and under it the tip of the row it shows
    QString const tip {box->itemData (row, Qt::ToolTipRole).toString ()};
    box->setToolTip (tip.isEmpty () ? m_paletteTip : m_paletteTip + "\n" + tip);
  }
  if (gone) readPalette ();
}

QString WideGraph::paletteDocuments () const
{
  return QStandardPaths::writableLocation (QStandardPaths::DocumentsLocation);
}

void WideGraph::setFreq2(int rxFreq, int txFreq)                  //setFreq2
{
  emit setFreq3(rxFreq,txFreq);
}

void WideGraph::setRxFreq2(int rxFreq)                  //setRxFreq2 no lock Tx=RX
{
  emit setRxFreq3(rxFreq);
}

void WideGraph::filter_on2()                  //filter_on2
{
  emit filter_on3();
}

void WideGraph::toggle_filter2()              //toggle_filter2
{
  emit toggle_filter3();
}

void WideGraph::setDialFreq(double d)                             //setDialFreq
{
  ui->widePlot->setDialFreq(d);
}

void WideGraph::setRxBand(QString band)
{
  ui->widePlot->setRxBand(band);
}


void WideGraph::on_fStartSpinBox_valueChanged(int n)             //fStart
{
  ui->widePlot->setStartFreq(n);
}

bool WideGraph::readPalette ()                                   //readPalette
{
  try
    {
      if (!m_paletteFile.isEmpty ())   // CE3TSK 2026-12-12: a palette file of the Documents folder
        {
          ui->widePlot->setColours (WFPalette {QDir {paletteDocuments ()}.absoluteFilePath (m_paletteFile)}.interpolate ());
        }
      else if (user_defined == m_waterfallPalette)
        {
          ui->widePlot->setColours (WFPalette {m_userPalette}.interpolate ());
        }
      else
        {
          ui->widePlot->setColours (WFPalette {m_palettes_path.absoluteFilePath (m_waterfallPalette + ".pal")}.interpolate());
        }
    }
  catch (std::exception const& e)
    {
      JTDXMessageBox::critical_message (this, "WideGraph", e.what());
      return false;
    }
  return true;
}

/* CE3TSK 2026-12-12: a row chosen - by its kind and name. A palette file: the waterfall takes it at once, as any
   palette, and its name is kept; one that is gone or is no palette any more since the list was read is said
   (readPalette ()), what was in use stays in use, and the list is read anew. */
void WideGraph::on_paletteComboBox_activated (int index)    //palette selector
{
  QString const file {m_paletteFile}, palette {m_waterfallPalette};
  QString const name {ui->paletteComboBox->itemData (index, Qt::UserRole + 1).toString ()};
  if (palette_presets::File == ui->paletteComboBox->itemData (index, Qt::UserRole).toInt ()) m_paletteFile = name;
  else
    {
      m_paletteFile.clear ();
      m_waterfallPalette = name;
    }
  if (!readPalette ())
    {
      m_paletteFile = file;
      m_waterfallPalette = palette;
    }
  fillPalettes ();
}

void WideGraph::on_timestampComboBox_currentIndexChanged(int n)
{
  m_timestamp = n;
  ui->widePlot->setTimestamp(n);
}

void WideGraph::on_cbScale_toggled(bool b)
{
  m_bScale=b;
  ui->widePlot->setScale(m_bScale);
}

void WideGraph::on_cbFlatten_toggled(bool b)
{
  m_bFlatten=b;
  ui->widePlot->setFlatten(m_bFlatten);
}

void WideGraph::on_cbControls_toggled(bool b)
{
  ui->controls_widget->setVisible(b);
}

void WideGraph::on_cbBars_toggled(bool b)
{
  m_bars = b;
  ui->widePlot->setBars(m_bars);
}

void WideGraph::on_cbFreq_toggled(bool b)
{
  m_freq = b;
  ui->widePlot->showFreq(m_freq);
}

void WideGraph::on_cqCallsSpinBox_valueChanged(int n)            //CQ calls: seconds on the waterfall
{
  ui->widePlot->setCqDuration(n);
}

void WideGraph::addCqCall(QString const& call, int freq, qint64 dial, QString const& mode, bool replay)
{
  /* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): the waterfall does not run in MSK144 - that mode's picture is the Fast
     Graph's (step 1b) - so a call or a trace's name drawn here would stand on the picture of something else */
  if (mode == "MSK144") return;
  ui->widePlot->addCqCall(call, freq, dial, mode, replay);
}

void WideGraph::setCqOrigin(qint64 dial, QString const& mode, bool replay)
{
  ui->widePlot->setCqOrigin(dial, mode, replay);
}

bool WideGraph::cqCallsOn() const
{
  return ui->widePlot->cqDuration() > 0;
}

void WideGraph::addDecode(QString const& message, int snr, int freq, int time_s, qint64 dial, QString const& mode, bool replay)
{
  if (mode == "MSK144") return;   // CE3TSK 2026-11-17: see addCqCall ()
  ui->widePlot->addDecode(message, snr, freq, time_s, dial, mode, replay);
}

void WideGraph::beginReplay()
{
  ui->widePlot->beginReplay();
}

void WideGraph::on_adjust_palette_push_button_clicked (bool)   //Adjust Palette
{
  try
    {
      /* CE3TSK 2026-12-12 (the operator's idea; palettepresets.h, WFPalette.hpp). The dialog works on a COPY of the
         palette in use: the selector's palette was written over the user's own before the dialog opened, so
         Cancel left "User Defined" with the selector's colours. Its Export... starts in the Documents folder, and
         what is exported there is in the selector when the dialog has closed; its Import... starts there too
         until the operator has imported from another folder, which is kept in the settings from the moment a file
         is chosen - whatever becomes of the dialog. */
      WFPalette candidate {!m_paletteFile.isEmpty () ? WFPalette {QDir {paletteDocuments ()}.absoluteFilePath (m_paletteFile)}
                           : user_defined != m_waterfallPalette ? WFPalette {m_palettes_path.absoluteFilePath (m_waterfallPalette + ".pal")}
                           : m_userPalette};
      WFPalette::Design context;
      context.documents = paletteDocuments ();
      context.import_directory = m_paletteImportDir;
      context.failed = [] (QWidget * parent, QString const& title, QString const& text) {
        JTDXMessageBox::critical_message (parent, title, text);
      };
      bool const accepted {candidate.design (&context)};
      if (context.import_directory != m_paletteImportDir)
        {
          m_paletteImportDir = context.import_directory;
          m_settings->beginGroup ("WideGraph");
          m_settings->setValue ("PaletteImportDir", m_paletteImportDir);
          m_settings->endGroup ();
        }
      if (accepted)
        {
          m_userPalette = candidate;
          m_paletteFile.clear ();
          m_waterfallPalette = user_defined;
        }
      fillPalettes ();
      if (accepted) readPalette ();
    }
  catch (std::exception const& e)
    {
      JTDXMessageBox::critical_message (this, "WideGraph",e.what());
    }
}

bool WideGraph::scale()                                              //Flatten
{
  return m_bScale;
}

bool WideGraph::flatten()                                              //Flatten
{
  return m_bFlatten;
}

void WideGraph::on_gainSlider_valueChanged(int value)                 //Gain
{
  ui->widePlot->setPlotGain(value);
  ui->gainWFLabel->setText("Gain " + QString::number(value));
}

void WideGraph::on_zeroSlider_valueChanged(int value)                 //Zero
{
  ui->widePlot->setPlotZero(value);
  ui->zeroWFLabel->setText("Zero " + QString::number(value));
}

void WideGraph::on_gain2dSlider_valueChanged(int value)               //Gain2
{
  ui->widePlot->setPlot2dGain(value);
  if(ui->widePlot->m_bScaleOK) ui->widePlot->draw(swide,false);
  ui->gainSpecLabel->setText("Gain " + QString::number(value));
}

void WideGraph::on_zero2dSlider_valueChanged(int value)               //Zero2
{
  ui->widePlot->setPlot2dZero(value);
  if(ui->widePlot->m_bScaleOK) ui->widePlot->draw(swide,false);
  ui->zeroSpecLabel->setText("Zero " + QString::number(value));
}

// CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): Q65 on the Wide Graph (plotter.h)
void WideGraph::setSubMode(int n) { ui->widePlot->setSubMode(n); }
void WideGraph::setRedFile(QString const& name) { ui->widePlot->setRedFile(name); }
void WideGraph::drawRed() { if(ui->widePlot->m_bScaleOK) ui->widePlot->drawRed(swide); }
int WideGraph::q65CurvePoints(bool averaged) const { return averaged ? ui->widePlot->m_q65CurveAvg : ui->widePlot->m_q65Curve; }

void WideGraph::setTol(int n)                                         //setTol
{
  ui->widePlot->setTol(n);
  ui->widePlot->DrawOverlay();
  ui->widePlot->update();
}

void WideGraph::setWSPRtransmitted()
{
  m_bHaveTransmitted=true;
}

void WideGraph::on_sbPercent2dPlot_valueChanged(int n)
{
  m_Percent2DScreen=n;
  ui->widePlot->SetPercent2DScreen(n);
}
