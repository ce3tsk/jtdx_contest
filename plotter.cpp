#include "plotter.h"
#include <qmath.h>
#include <QDebug>
#include <algorithm>
#include <QVector>
#include "commons.h"
#include "Radio.hpp"
#include <QFile>
#include <QTextStream>

#include "moc_plotter.cpp"

#define MAX_SCREENSIZE 2048

extern "C" {
  void flat4_(float swide[], int* iz, int* nflatten);
}
extern dec_data dec_data;

// (2026-11-15) a tooltip's text: one line as it is, several one a line and centred
/* (2026-11-24, TODO.md 3.-287, the operator: "make the call signs in the wide graph tooltips bold too") each line's call
   bold - its first word, escaped first, when it has a letter: a frequency line has none; several lines centred */
static QString tipText(QString const& calls)
{
  QStringList lines {calls.toHtmlEscaped().split('\n')};
  for(auto& l : lines) {
    int const end {l.indexOf(' ') < 0 ? int(l.size()) : int(l.indexOf(' '))};
    bool letter {false};
    for(int i = 0; i < end; ++i) letter = letter || l[i].isLetter();
    if(letter) l = "<b>" + l.left(end) + "</b>" + l.mid(end);
  }
  QString const html {lines.join("<br>")};
  return calls.contains('\n') ? "<div align=\"center\">" + html + "</div>" : html;
}

CPlotter::CPlotter(QWidget *parent) :                  //CPlotter Constructor
  QFrame {parent},
  m_jtdxtime {nullptr},
  m_bScaleOK {false},
  m_filter {false},
  m_fSpan {2000.0},
  m_plotZero {0},
  m_plotGain {0},
  m_plot2dGain {0},
  m_plot2dZero {0},
  m_nSubMode {0},
  m_Running {false},
  m_paintEventBusy {false},
  m_fftBinWidth {1500.0/2048.0},
  m_dialFreq {0.},
  m_TRperiod {15.0},
  m_sum {},
  m_replayPending {false},
  m_dBStepSize {10},
  m_FreqUnits {1},
  m_hdivs {HORZ_DIVS},
  m_line {0},
  m_fSample {12000},
  m_nsps {6912},
  m_Percent2DScreen {30},      //percent of screen used for 2D display
  m_Percent2DScreen0 {0},
  m_rxFreq {1020},
  m_txFreq {0},
  m_startFreq {0},
  m_lastMouseX {-1},
  m_lastPaintedX {-1},
  m_lastMouseY {-1}
{
  setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  setFocusPolicy(Qt::StrongFocus);
  setAttribute(Qt::WA_PaintOnScreen,false);
  setAutoFillBackground(false);
  setAttribute(Qt::WA_OpaquePaintEvent, false);
  setAttribute(Qt::WA_NoSystemBackground, true);

  // CQ calls (cqspots.h): once a second, while any are on the board, let the expired ones go
  m_cqClock.start();
  m_cqTimer.setInterval(1000);
  connect(&m_cqTimer, &QTimer::timeout, this, [this] {
    m_cqBoard.purge(m_cqClock.elapsed());
    if(m_cqBoard.empty()) m_cqTimer.stop();
    update();
  });
}

CPlotter::~CPlotter() { }                                      // Destructor

QSize CPlotter::minimumSizeHint() const
{
  return QSize(50, 50);
}

QSize CPlotter::sizeHint() const
{
  return QSize(180, 180);
}

void CPlotter::resizeEvent(QResizeEvent* )                    //resizeEvent()
{
  if(!size().isValid()) return;
  if( m_Size != size() or m_Percent2DScreen != m_Percent2DScreen0) {
    m_Size = size();
    m_w = m_Size.width();
    m_h = m_Size.height();
    m_h2 = m_Percent2DScreen*m_h/100.0;
    if(m_h2>m_h-30) m_h2=m_h-30;
    if(m_h2<1) m_h2=1;
    m_h1=m_h-m_h2;
    m_DialOverlayPixmap = QPixmap(m_Size.width(), m_h);
    m_DialOverlayPixmap.fill(Qt::transparent);
    m_HoverOverlayPixmap = QPixmap(m_Size.width(), m_h);
    m_HoverOverlayPixmap.fill(Qt::transparent);
    m_2DPixmap = QPixmap(m_Size.width(), m_h2);
    m_2DPixmap.fill(Qt::black);
    m_WaterfallPixmap = QPixmap(m_Size.width(), m_h1);
    m_OverlayPixmap = QPixmap(m_Size.width(), m_h2);
    m_OverlayPixmap.fill(Qt::black);
    m_WaterfallPixmap.fill(Qt::black);
    m_traces.clear();                       // (2026-11-15) the rows they were of are gone
    m_2DPixmap.fill(Qt::black);
    m_ScalePixmap = QPixmap(m_w,30);
    m_ScalePixmap.fill(Qt::white);
    m_Percent2DScreen0 = m_Percent2DScreen;
    m_bResized2D = true;   // CE3TSK 2026-12-01: the lower plot's background is another now (draw ())
  }
  DrawOverlay();
}

void CPlotter::paintEvent(QPaintEvent *)                                // paintEvent()
{
  if(m_paintEventBusy) return;
  m_paintEventBusy=true;
  QPainter painter(this);
  painter.drawPixmap(0,0,m_ScalePixmap);
  painter.drawPixmap(0,30,m_WaterfallPixmap);
  painter.drawPixmap(0,m_h1,m_2DPixmap);
  int x = XfromFreq(m_rxFreq);
  if (m_bars) {
    painter.drawPixmap(0,30,m_DialOverlayPixmap);
    if(m_lastMouseX >= 0 && m_lastMouseX != x){
      painter.drawPixmap(m_lastMouseX, 0, m_HoverOverlayPixmap);
    }
  }
  m_cqHits.clear();
  if(!m_cqBoard.empty()) drawCqCalls(painter);
  if(m_freq && m_lastMouseX >= 0) {
    QString freq=QString::number(int(FreqfromX(m_lastMouseX)));
    // (2026-11-15, the operator) over a CQ call's label or bracket: the call, the frequency on the line below, centred
    QString const calls {callsAt(QPoint(m_lastMouseX, m_lastMouseY))};
    QString const tip {calls.isEmpty() ? freq : tipText(calls + '\n' + freq)};
    if(m_lastMouseX != m_lastPaintedX || tip != m_lastTip) {
      QFont font = CPlotter::font ();
      int z = font.pointSize()*freq.length()+64/font.pointSize();
      QPoint pos = m_pos + QPoint(-z,-10);
      QToolTip::showText(pos,tip);
      m_lastTip = tip;
    }
  }
  m_lastPaintedX = m_lastMouseX;
  m_paintEventBusy=false;
}

void scale_by_median(float swide[], int* iz)
{
  if(swide[0] > 1E29) return;
  std::vector<float> buf (swide, swide + *iz); std::sort(buf.begin(), buf.end());
  auto smedian=buf[*iz/2]+0.01; if(smedian <= 0.0) return;
  for (int i=0; i<*iz; ++i) swide[i] /= smedian;
}

void CPlotter::draw(float swide[], bool bScroll, bool bRed)                            //draw()
{
  int j,j0;
  float y,y2,ymin;

//  double fac = sqrt(m_binsPerPixel*m_waterfallAvg/15.0);
//  double gain = fac*pow(10.0,0.02*m_plotGain);
  double gain = pow(10.0,0.02*m_plotGain);
  double gain2d = pow(10.0,0.02*(m_plot2dGain));

//move current data down one line (must do this before attaching a QPainter object)
  if(bScroll) {
    m_WaterfallPixmap.scroll(0,1,0,0,m_w,m_h1);
    noteRow();                             // (2026-11-15) the row in the waterfall's record, then what the mouse rests on
    followTip();
  }
  QPainter painter1(&m_WaterfallPixmap);
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): the lower plot begins anew at every line of the waterfall - but not
     while it shows Q65's sync curves, which are drawn once when a decode ends (bRed) and have to stand until the
     next one. WSJT-X's rule: anew at the first draw, at a decode's end, in every other plot, and when the mode,
     the size or the Rx frequency changed. */
  if(m_bFirst2D or bRed or !m_bQ65Sync or m_mode!=m_mode0 or m_bResized2D or m_rxFreq!=m_rxFreq0) {
    m_2DPixmap = m_OverlayPixmap.copy(0,0,m_w,m_h2);
    m_bFirst2D=false;
    m_bResized2D=false;
    m_rxFreq0=m_rxFreq;
  }
  m_mode0=m_mode;
  QPainter painter2D(&m_2DPixmap);
  if(!painter2D.isActive()) return;
  QFont Font("Arial");
  Font.setPointSize(11);
  QFontMetrics metrics(Font);
  Font.setWeight(QFont::Normal);
  painter2D.setFont(Font);
  painter2D.setPen(Qt::green);

  QPoint LineBuf[MAX_SCREENSIZE];
  j=0;
  j0=int(m_startFreq/m_fftBinWidth + 0.5);
  int iz=XfromFreq(5000.0);
  /* CE3TSK 2026-10-15 (TODO 3.-92): no more columns than the buffers hold. iz follows the widget's width, and LineBuf
     above, m_sum and the caller's swide (widegraph.cpp, and flat4/scale_by_median write back into it) hold 2048. The
     Wide Graph caps its own width at 2048 (setMaximumWidth), but a window manager need not honour that - a window
     maximised or spread across two screens wider than 2048 pixels wrote past all four. The columns past 2048 stay as
     they are. The plot's own top frequency (Fmax: the decode range when it follows the waterfall, UDP's limit) keeps
     the whole width - it had followed the clamp (TODO 3.-105, the review). */
  int const izplot=iz;
  if(iz>MAX_SCREENSIZE) iz=MAX_SCREENSIZE;
  int jz=iz*m_binsPerPixel;
  /* CE3TSK: savg holds NSMAX bins. j0 is the first bin of the waterfall's start frequency, so
     with a non-zero Start the last column reaches past the end - at Start 50 Hz with 5 bins per
     pixel j0+jz is 6828 against 0..6826 - and the read lands in the next member of dec_data. */
  if(j0+jz>NSMAX) jz=NSMAX-j0;
  if(jz<0) jz=0;
  m_fMax=FreqfromX(izplot);

  if(bScroll) {
    if(m_Scale) scale_by_median(swide,&iz);
    flat4_(swide,&iz,&m_Flatten);
    if(m_Scale) scale_by_median(&dec_data.savg[j0],&jz);
    flat4_(&dec_data.savg[j0],&jz,&m_Flatten);
  }

  ymin=1.e30;
  if(swide[0]>1.e29 and swide[0]< 1.5e30) painter1.setPen(Qt::green);
  if(swide[0]>1.4e30) painter1.setPen(Qt::yellow);
  for(int i=0; i<iz; i++) {
    y=swide[i];
    if(y<ymin) ymin=y;
    int y1 = 10.0*gain*y + 10*m_plotZero +40;
    if (y1<0) y1=0;
    if (y1>254) y1=254;
    if (swide[i]<1.e29) painter1.setPen(g_ColorTbl[y1]);
    painter1.drawPoint(i,0);
  }

  float y2min=1.e30;
  float y2max=-1.e30;
  for(int i=0; i<iz; i++) {
    y=swide[i] - ymin;
    y2=0;
    if(m_bCurrent) y2 = gain2d*y + m_plot2dZero;            //Current

    if(bScroll) {
      float sum=0.0;
      int j=j0+m_binsPerPixel*i;
      for(int k=0; k<m_binsPerPixel; k++) {
        if(j<NSMAX) sum+=dec_data.savg[j];   // CE3TSK: the last column can reach past savg's end
        j++;
      }
      m_sum[i]=sum;
    }
    if(m_bCumulative) y2=gain2d*(m_sum[i]/m_binsPerPixel + m_plot2dZero);
    if(m_Flatten==0) y2 += 15;                      //### could do better! ###

    if(i==iz-1 and !m_bQ65Sync) painter2D.drawPolyline(LineBuf,j);   // CE3TSK 2026-12-01: not over Q65's sync curves
    LineBuf[j].setX(i);
    LineBuf[j].setY(int(0.9*m_h2-y2*m_h2/70.0));
    if(y2<y2min) y2min=y2;
    if(y2>y2max) y2max=y2;
    j++;
  }

  if(swide[0]>1.0e29) m_line=0;
  if(m_mode=="FT4" and m_line==34) m_line=0;
  if(m_mode=="FT2" and m_line==17) m_line=0;   // CE3TSK: half FT4's period, half the lines
  m_line++;
  if(m_timestamp!=0 || m_mode=="JT9+JT65") {
    if(m_line == 16) {
      painter1.setPen(Qt::white);
      QString t;
      if(m_TRperiod < 60.0) {
        qint64 ms = m_jtdxtime->currentMSecsSinceEpoch2() % 86400000;
        int n = fmod(0.001*ms,m_TRperiod);
        QDateTime t1=m_jtdxtime->currentDateTimeUtc2().addSecs(-n);
        t=t1.toString("hh:mm:ss") + "    " + m_rxBand;
      } else {
        t=m_jtdxtime->currentDateTimeUtc2().toString("hh:mm") + "    " + m_rxBand;
      }
      QRect rect{5, -2, m_w-10, metrics.height()};
      QRect boundingRect;
      painter1.drawText(rect, m_timestamp==2?0x0082:0x0081,t, &boundingRect);
/*QPen pen = painter1.pen();
pen.setStyle(Qt::DotLine);
painter1.setPen(pen);
painter1.drawRect(boundingRect.adjusted(0, 0, -pen.width(), -pen.width()));
pen.setStyle(Qt::DashLine);
painter1.setPen(pen);
painter1.drawRect(rect.adjusted(0, 0, -pen.width(), -pen.width())); */
    }
  }
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): Q65's sync curves, WSJT-X's drawing of them. The file's first line:
     the DT of the best sync and the lowest and highest value of the averaged curve - both nought until two periods
     are averaged, and the red curve is drawn only then. Each further line: a frequency, the averaged sync (red,
     ten pixels above), this period's (orange). */
  if(bRed and m_bQ65Sync) {
    QPoint LineBuf2[MAX_SCREENSIZE];
    QPoint LineBuf3[MAX_SCREENSIZE];
    int k=0;
    int k2=0;
    QFile f {m_redFile};
    if(f.open(QIODevice::ReadOnly | QIODevice::Text)) {
      QTextStream in {&f};
      float freq=0.,xdt=0.,smin=0.,smax=0.,sync_avg=0.,sync_current=0.;
      in >> xdt >> smin >> smax;
      if(in.status()==QTextStream::Ok) {
        for(int i=0; i<99999; i++) {
          in >> freq >> sync_avg >> sync_current;
          if(in.status()!=QTextStream::Ok or k>=MAX_SCREENSIZE or k2>=MAX_SCREENSIZE) break;
          int const x=XfromFreq(freq);
          if(sync_avg > -99.0 and (smin!=0.0 or smax != 0.0)) {
            LineBuf2[k2].setX(x);                            //Red sync curve
            LineBuf2[k2].setY(int(m_h2*(0.9 - 0.09*gain2d*gain2d*sync_avg) - m_plot2dZero - 10));
            k2++;
          }
          LineBuf3[k].setX(x);                               //Orange sync curve
          LineBuf3[k].setY(int(m_h2*(0.9 - 0.09*gain2d*gain2d*sync_current) - m_plot2dZero));
          k++;
        }
      }
      f.close();
      QPen pen0(Qt::red,2);
      painter2D.setPen(pen0);
      if(smin!=0.0 or smax != 0.0) painter2D.drawPolyline(LineBuf2,k2);
      pen0.setColor("orange");
      painter2D.setPen(pen0);
      painter2D.drawPolyline(LineBuf3,k);
      painter2D.setPen(Qt::white);
      Font.setWeight(QFont::Bold);
      painter2D.setFont(Font);
      painter2D.drawText(m_w-100,m_h2/2,QString::asprintf("DT = %6.2f",xdt));
      m_q65Curve = k;       // what was drawn, for whoever asks (the on-screen check)
      m_q65CurveAvg = k2;
    }
  }
  update();                    //trigger a new paintEvent
  m_bScaleOK=true;
}

// CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): a decode has ended - the lower plot anew, with Q65's sync curves in "Q65_Sync"
void CPlotter::drawRed(float swide[])
{
  m_q65Curve=0;
  m_q65CurveAvg=0;
  draw(swide,false,true);
}

void CPlotter::DrawOverlay()                                 //DrawOverlay()
{
  if(m_OverlayPixmap.isNull()) return;
  if(m_WaterfallPixmap.isNull()) return;
  int w = m_WaterfallPixmap.width();
  int x,y,x1,x2;
  float pixperdiv;

  double df = m_binsPerPixel*m_fftBinWidth;
  QRect rect;
  {
    QPainter painter(&m_OverlayPixmap);
    if (!painter.isActive()) painter.begin(this);
//    painter.initFrom(this);
    QLinearGradient gradient(0, 0, 0 ,m_h2);         //fill background with gradient
    gradient.setColorAt(1, Qt::black);
    gradient.setColorAt(0, Qt::darkBlue);
    painter.setBrush(gradient);
    painter.drawRect(0, 0, m_w, m_h2);
    painter.setBrush(Qt::SolidPattern);
    m_fSpan = w*df;
//  int n=m_fSpan/10;
    m_freqPerDiv=10;
    if(m_fSpan>100) m_freqPerDiv=20;
    if(m_fSpan>250) m_freqPerDiv=50;
    if(m_fSpan>500) m_freqPerDiv=100;
    if(m_fSpan>1000) m_freqPerDiv=200;
    if(m_fSpan>2500) m_freqPerDiv=500;

    pixperdiv = m_freqPerDiv/df;
    m_hdivs = w*df/m_freqPerDiv + 1.9999;

    float xx0=float(m_startFreq)/float(m_freqPerDiv);
    xx0=xx0-int(xx0);
    int x0=xx0*pixperdiv+0.5;
    for( int i=1; i<m_hdivs; i++) {                  //draw vertical grids
      x = (int)((float)i*pixperdiv ) - x0;
      if(x >= 0 and x<=m_w) {
        painter.setPen(QPen(Qt::white, 1,Qt::DotLine));
        painter.drawLine(x, 0, x , m_h2);
      }
    }

    pixperdiv = (float)m_h2 / (float)VERT_DIVS;
    painter.setPen(QPen(Qt::white, 1,Qt::DotLine));
    for( int i=1; i<VERT_DIVS; i++) {                //draw horizontal grids
      y = (int)( (float)i*pixperdiv );
      painter.drawLine(0, y, w, y);
    }
  }

  QRect rect0;
  QPainter painter0(&m_ScalePixmap);
  if (!painter0.isActive()) painter0.begin(this);
//  painter0.initFrom(this);

  //create Font to use for scales
  QFont Font("Arial");
  Font.setPointSize(12);
  QFontMetrics metrics(Font);
  Font.setWeight(QFont::Normal);
  painter0.setFont(Font);
  painter0.setPen(Radio::convert_dark("#000000",m_useDarkStyle));

  if(m_binsPerPixel < 1) m_binsPerPixel=1;
  m_hdivs = w*df/m_freqPerDiv + 0.9999;

  m_ScalePixmap.fill(Radio::convert_dark("#ffffff",m_useDarkStyle));
  painter0.drawRect(0, 0, w, 30);
  MakeFrequencyStrs();

//draw tick marks on upper scale
  pixperdiv = m_freqPerDiv/df;
  for( int i=0; i<m_hdivs; i++) {                    //major ticks
    x = (int)((m_xOffset+i)*pixperdiv );
    painter0.drawLine(x,18,x,30);
  }
  int minor=5;
  if(m_freqPerDiv==200) minor=4;
  for( int i=1; i<minor*m_hdivs; i++) {             //minor ticks
    x = i*pixperdiv/minor;
    painter0.drawLine(x,24,x,30);
  }

  //draw frequency values
  for( int i=0; i<=m_hdivs; i++) {
    x = (int)((m_xOffset+i)*pixperdiv - pixperdiv/2);
    rect0.setRect(x,0, (int)pixperdiv, 20);
    painter0.drawText(rect0, Qt::AlignHCenter|Qt::AlignVCenter,m_HDivText[i]);
  }

  float bw=signalBandwidth();

  if(m_filter==true) { //Mark Filter Freq with blue
    QPen pen4(QColor(Radio::convert_dark("#0000ff",m_useDarkStyle)), 2);
    painter0.setPen(pen4);
    if(m_mode=="FT8") {
      if(!m_houndFilter) { x1=XfromFreq(m_rxFreq-60.0); x2=XfromFreq(m_rxFreq+110.0); }
      else { x1=XfromFreq(m_rxFreq-290.0); x2=XfromFreq(m_rxFreq+340.0); }
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
    }
    else if(m_mode=="FT4") {
      x1=XfromFreq(m_rxFreq-95.0); x2=XfromFreq(m_rxFreq+179.0);
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
    }
    else if(m_mode=="FT2") {   // CE3TSK: FT2's signal is twice as wide, so its window is too
      x1=XfromFreq(m_rxFreq-190.0); x2=XfromFreq(m_rxFreq+358.0);
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
    }
    else if((m_mode=="JT65" or m_mode=="JT9+JT65") and m_modeTx=="JT65") {
      x1=XfromFreq(m_rxFreq-200.0); x2=XfromFreq(m_rxFreq+375.0);
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
      QPen pen5(QColor(255,170,127), 4); //Mark Filter show Freq with pink
      painter0.setPen(pen5);
      x1=XfromFreq(m_rxFreq-50.0); x2=XfromFreq(m_rxFreq+225.0);
      painter0.drawLine(x1,28,x2,28); painter0.drawLine(x1,26,x2,26);
    }
    else if(m_mode=="JT9") {
      x1=XfromFreq(m_rxFreq-50.0); x2=XfromFreq(m_rxFreq+65.6);
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
    }
    else if(m_mode=="T10") {
      x1=XfromFreq(m_rxFreq-80.0); x2=XfromFreq(m_rxFreq+142.4);
      painter0.drawLine(x1,23,x1,30); painter0.drawLine(x1,23,x2,23); painter0.drawLine(x2,23,x2,30);
    }
  }

  QPen pen0(Qt::green, 3);                 //Mark Rx Freq with green
  painter0.setPen(pen0);
  if(m_mode=="WSPR-2") {                   //### WSPR-15 code needed here, too ###
    x1=XfromFreq(1400); x2=XfromFreq(1600);
    painter0.drawLine(x1,29,x2,29);
  }
  QPainter overPainter(&m_DialOverlayPixmap);
  if (m_bars) {
    if (!overPainter.isActive()) overPainter.begin(this);
    overPainter.setCompositionMode(QPainter::CompositionMode_Source);
    overPainter.fillRect(0, 0, m_Size.width(), m_h, Qt::transparent);
  }
  if(m_mode.startsWith("FT") or m_mode.startsWith("JT") or m_mode=="T10" or m_mode=="Q65") {   // CE3TSK 2026-12-01: Q65 too
    x1=XfromFreq(m_rxFreq); x2=XfromFreq(m_rxFreq+bw);
    painter0.drawLine(x1,24,x1,30); painter0.drawLine(x1,28,x2,28); painter0.drawLine(x2,24,x2,30);
    if(m_mode=="Q65" || m_mode=="JTTY") {   // CE3TSK 2026-12-07 (JTTY step 1b): JTTY's F Tol the same way
      // F Tol: the decoder looks for the signal this far either side of the Rx frequency - a thin bar above the mark
      QPen penTol(Qt::green, 1);
      painter0.setPen(penTol);
      painter0.drawLine(XfromFreq(m_rxFreq-m_tol),25,XfromFreq(m_rxFreq+m_tol),25);
      painter0.setPen(pen0);
    }
    if (m_bars) {
      overPainter.setPen(Qt::green);
      overPainter.drawLine(x1,0,x1,m_h); overPainter.drawLine(x2,0,x2,m_h);
    }
  }

  if(m_mode.startsWith("FT") or m_mode.startsWith("JT") or m_mode=="T10" or m_mode.left(4)=="WSPR" or m_mode=="Q65") {   // CE3TSK 2026-12-01: Q65 too
    QPen pen1(Qt::red, 3);                   //Mark Tx freq with red
    painter0.setPen(pen1);
    x1=XfromFreq(m_txFreq); x2=XfromFreq(m_txFreq+bw);
    if(m_mode=="WSPR-2") {                  //### WSPR-15 code needed here, too
      bw=4*12000.0/8192.0;                  //WSPR
      x1=XfromFreq(m_txFreq-0.5*bw); x2=XfromFreq(m_txFreq+0.5*bw);
    }
    painter0.drawLine(x1,17,x1,21); painter0.drawLine(x1,17,x2,17); painter0.drawLine(x2,17,x2,21);
    if (m_bars) {
      overPainter.setPen(Qt::red);
      overPainter.drawLine(x1,0,x1,m_h); overPainter.drawLine(x2,0,x2,m_h);
    }
  }
  QPainter hoverPainter(&m_HoverOverlayPixmap);
  if (m_bars) {
    if (!hoverPainter.isActive()) hoverPainter.begin(this);
    int fwidth=XfromFreq(m_rxFreq+bw)-XfromFreq(m_rxFreq);
    hoverPainter.setCompositionMode(QPainter::CompositionMode_Source);
    hoverPainter.fillRect(0, 0, m_Size.width(), m_h, Qt::transparent);
    hoverPainter.setPen(QPen(Qt::white));
    hoverPainter.drawLine(0, 30, 0, m_h); // first slot, left line hover
    hoverPainter.drawLine(fwidth, 30, fwidth, m_h); // first slot, right line hover
  }

  if(m_mode=="JT9+JT65") {
    QPen pen2(Qt::blue, 3);                //Mark the JT65 | JT9 divider
    painter0.setPen(pen2);
    x1=XfromFreq(m_fMin);
    if(x1<2) x1=2;
    painter0.drawLine(x1,8,x1,28);
	if(m_topJT65 < m_fMin) {
      QPen pen6(Qt::gray, 3);                //Mark no RX area
      painter0.setPen(pen6);
      x1=XfromFreq(m_topJT65); x2=XfromFreq(m_fMin)-3;
      painter0.drawLine(x1,22,x1,28); painter0.drawLine(x1,26,x2,26); painter0.drawLine(x1,24,x2,24);
    }
  }

  if(m_mode=="JT9+JT65" || m_mode=="JT65") {
	QPen pen7(Qt::gray, 3);                //Mark top JT65 decoding frequency
    painter0.setPen(pen7);
    x1=XfromFreq(m_topJT65);
    if(x1<2) x1=2;
    if((m_mode=="JT9+JT65" && m_topJT65 != m_fMin) || m_mode=="JT65") painter0.drawLine(x1,8,x1,28);
	if(m_mode=="JT9+JT65" && m_topJT65 == m_fMin) painter0.drawLine(x1,20,x1,28);
  }
  float f_quard = 0;
  if(m_dialFreq>1.83 and m_dialFreq< 1.84) f_quard = 1.838;
  else if(m_dialFreq>3.56 and m_dialFreq< 3.57) f_quard = 3.57;
  else if(m_dialFreq>5.28 and m_dialFreq< 5.29) f_quard = 5.2886;
  else if(m_dialFreq>7.03 and m_dialFreq< 7.05) f_quard = 7.04;
  else if(m_dialFreq>10.13 and m_dialFreq< 10.15) f_quard = 10.1401;
  else if(m_dialFreq>14.09 and m_dialFreq< 14.1) f_quard = 14.097;
  else if(m_dialFreq>18.1 and m_dialFreq< 18.11) f_quard = 18.106;
  else if(m_dialFreq>21.09 and m_dialFreq< 21.1) f_quard = 21.096;
  else if(m_dialFreq>24.92 and m_dialFreq< 24.93) f_quard = 24.926;
  else if(m_dialFreq>28.12 and m_dialFreq< 28.13) f_quard = 28.126;
  else if(m_dialFreq>50.28 and m_dialFreq< 50.3) f_quard = 50.2944;
  else if(m_dialFreq>70.08 and m_dialFreq< 70.1) f_quard = 70.0924;
  if (f_quard >0) {
    float f1=1.0e6*(f_quard - m_dialFreq);
    float f2=f1+200.0;
    x1=XfromFreq(f1); x2=XfromFreq(f2);
    if(x1<=m_w and x2>=0) {
      QPen pen1(QColor(255,165,0),3);             //Mark WSPR sub-band orange
      painter0.setPen(pen1);
      painter0.drawLine(x1,9,x2,9);
    }
  }
}

float CPlotter::signalBandwidth() const
{
  float bw=0.0;
  if(m_modeTx=="FT8") bw=7*12000.0/1920.0;
  else if(m_mode=="FT4") bw=3*12000.0/576.0;
  else if(m_mode=="FT2") bw=3*12000.0/288.0;   // CE3TSK
  else if(m_modeTx=="JT65") bw=66.0*11025.0/4096.0;
  else if(m_modeTx=="JT9") bw=9.0*12000.0/m_nsps;
  else if(m_modeTx=="T10") bw=9.0*4.0*12000.0/6912.0;
  // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1b): JTTY - four tones a symbol rate apart, 31.25 baud (384 samples a symbol):
  // from the lowest tone, which is the frequency a message is told with, to the highest - WSJT-X's mark
  else if(m_mode=="JTTY") bw=3*12000.0/384.0;
  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 1b): Q65 - 65 tones, the sub-mode's 1 to 32 times the symbol rate apart;
     the symbol is 1800, 3600, 7200, 16000 or 41472 samples by the period (WSJT-X's DrawOverlay ()) */
  else if(m_mode=="Q65") {
    int nsps=1800;
    if(m_TRperiod==30) nsps=3600;
    if(m_TRperiod==60) nsps=7200;
    if(m_TRperiod==120) nsps=16000;
    if(m_TRperiod==300) nsps=41472;
    bw=65.0*(1 << qBound(0,m_nSubMode,5))*12000.0/nsps;
  }
  return bw;
}

/* The CQ calls (cqspots.h), painted over the waterfall's bottom edge - the lines of the waterfall that are
   about to scroll off - and not into the waterfall, which moves a line down at every update. Each call stands
   over its signal: a bracket as wide as the signal on the bottom line, the call in yellow in a label above it. Where
   signals lie close together the labels go in rows above one another, joined to their brackets by a thin line.
   A call for which no row is left keeps its bracket, and the top right corner counts them: "+3". */
void CPlotter::drawCqCalls(QPainter& painter)
{
  qint64 const now {m_cqClock.elapsed()};
  auto const items = m_cqBoard.active(now, &m_cqNow);   // (3.-250's review) only the calls of the air shown now
  if(items.empty()) return;
  QFont font("Arial");
  font.setPointSize(8);                     // small: the narrower the labels, the more of them fit
  QFontMetrics const metrics(font);
  int const rowH {metrics.height() + 2};
  int const visible {m_h1 - 30};            // the waterfall as it is seen: under the scale, above the spectrum
  if(visible < rowH + 8) return;
  int const rows {std::max(1, std::min(cq_spots::max_rows, visible / 2 / rowH))};   // at most half of it
  int const base {m_h1 - 3};                // the line the brackets stand on
  qint64 const duration {static_cast<qint64>(m_cqBoard.duration_s()) * 1000};
  float const bw {signalBandwidth()};

  struct Shown {int x1; int x2; int alpha; QString text;};
  std::vector<Shown> shown;
  std::vector<cq_spots::Box> boxes;
  for(auto const& item : items) {
    if(item.freq + bw < m_startFreq || item.freq > m_startFreq + m_fSpan) continue;   // off the plot
    Shown s;
    s.x1 = XfromFreq(item.freq);
    s.x2 = XfromFreq(item.freq + bw);
    s.alpha = cq_spots::fade(item.age, duration);
    s.text = QString::fromStdString(item.call);
    shown.push_back(s);
    cq_spots::Box b;
    b.centre = (s.x1 + s.x2) / 2;
    b.width = metrics.boundingRect(s.text).width() + 4;
    boxes.push_back(b);
  }
  if(shown.empty()) return;
  auto const placed = cq_spots::stack(boxes, m_w, rows, 2);

  painter.save();
  painter.setFont(font);
  for(std::size_t i=0; i<shown.size(); i++) {                    //brackets, and the lines up to labels in upper rows
    painter.setPen(QPen(QColor(255,220,0,shown[i].alpha), 1));
    painter.drawLine(shown[i].x1, base, shown[i].x2, base);
    painter.drawLine(shown[i].x1, base-3, shown[i].x1, base);
    painter.drawLine(shown[i].x2, base-3, shown[i].x2, base);
    if(placed[i].row > 0) painter.drawLine(boxes[i].centre, base-3, boxes[i].centre, base-4-placed[i].row*rowH);
    // (2026-11-15) the bracket a little taller than drawn, for the mouse: its line and ticks, 2 px more each way
    m_cqHits.push_back({QRect(QPoint(shown[i].x1-2, base-5), QPoint(shown[i].x2+2, base+1)), shown[i].text, false});
  }
  int hidden {0};
  for(std::size_t i=0; i<shown.size(); i++) {                    //the labels, over the lines
    if(placed[i].row < 0) {hidden++; continue;}
    int const bottom {base - 4 - placed[i].row*rowH};
    QRect const r {placed[i].left, bottom-(rowH-2), boxes[i].width, rowH-2};
    painter.fillRect(r, QColor(0,0,0,shown[i].alpha*170/255));
    m_cqHits.push_back({r, shown[i].text, true});
    painter.setPen(QColor(255,220,0,shown[i].alpha));   // yellow, as its bracket: easier to see (the operator 2026-11-15)
    painter.drawText(r, Qt::AlignCenter, shown[i].text);
  }
  if(hidden > 0) {                                               //calls with no room: a count, top right of the waterfall
    QString const more {QString("+%1").arg(hidden)};
    QRect const r {m_w - metrics.boundingRect(more).width() - 10, 32, metrics.boundingRect(more).width() + 6, rowH-2};
    painter.fillRect(r, QColor(0,0,0,170));
    painter.setPen(QColor(255,220,0));
    painter.drawText(r, Qt::AlignCenter, more);
  }
  painter.restore();
}

/* (2026-11-15, the operator: "show also the CQ call ... as a tooltip when the mouse is over the text") the call(s) the
   last paint drew at p: a label's own call, else every call whose bracket is there - calls heard on one signal share it,
   and a call with no row left shows nowhere else - one a line, in the order drawn; "" over anything else. */
QString CPlotter::cqCallsAt(QPoint const& p, QRect* area) const
{
  for(auto const& h : m_cqHits)
    if(h.label && h.area.contains(p)) {
      if(area) *area = h.area;
      return h.call;
    }
  QStringList calls;
  QRect all;
  for(auto const& h : m_cqHits)
    if(!h.label && h.area.contains(p) && !calls.contains(h.call)) {
      calls << h.call;
      all = all.united(h.area);
    }
  if(area) *area = all;
  return calls.join('\n');
}

// (2026-11-15) the mouse resting on a CQ call's label or bracket, or on a signal's trace (callsAt ()): what is there as a
// tooltip, centred when there are several lines. With the frequency under the mouse shown (m_freq) the paint shows it
// instead - the calls above the frequency.
bool CPlotter::event(QEvent* e)
{
  if(e->type() == QEvent::ToolTip) {
    if(m_freq) return true;
    auto const help = static_cast<QHelpEvent*>(e);
    QRect area;
    QString const calls {callsAt(help->pos(), &area)};
    if(calls.isEmpty()) {
      m_traceTip.clear();
      QToolTip::hideText();
      e->ignore();
    } else {
      m_traceTipAt = help->pos();
      m_traceTip = tipText(calls);
      QToolTip::showText(help->globalPos(), m_traceTip, this, area);
    }
    return true;
  }
  return QFrame::event(e);
}

/* (2026-11-15, the operator: "show the decoded call signs in the waterfall itself ... putting the mouse atop a trace and
   it shows in the tooltip which signals are there", each line "K1ABC -12", the call signs of the Band Activity window)
   tracespots.h has the rules. Each row is noted as it is drawn, with its scale and the air shown (m_cqNow, as for the CQ
   calls). Live, its period is the clock's - the second of the UTC day its decoded lines carry (TODO.md 3.-259's review:
   not the waterfall's period line, which is not drawn when Monitor comes on in the middle of a period, so those rows had
   joined the period before it); a recording's first row begins the recording's period (beginReplay ()); a row of
   another air begins a new part of its period. */
void CPlotter::noteRow()
{
  m_traces.row(trace_spots::Scale {double(m_startFreq), m_binsPerPixel*m_fftBinWidth});
  bool const replayStart {m_replayPending && m_cqNow.replay};   // a recording that drew no row leaves nothing pending
  m_replayPending = false;
  if(replayStart) m_traces.begin_period(0, m_cqNow, signalBandwidth());
  else if(m_cqNow.replay) m_traces.air(m_cqNow, signalBandwidth());
  else {
    qint64 const ms {(m_jtdxtime ? m_jtdxtime->currentMSecsSinceEpoch2() : QDateTime::currentMSecsSinceEpoch()) % 86400000};
    double const into {m_TRperiod > 0. ? fmod(double(ms), 1000.*m_TRperiod) : 0.};   // ms into the period
    m_traces.live(int((ms - into)/1000.), m_cqNow, signalBandwidth());
  }
  m_traces.keep(m_h1);
}

// the waterfall moved a row down under the resting mouse's tooltip: it names what is there now, or goes
void CPlotter::followTip()
{
  if(m_traceTip.isEmpty()) return;
  if(!QToolTip::isVisible() || QToolTip::text() != m_traceTip) {   // gone by itself, or another's now
    m_traceTip.clear();
    return;
  }
  QRect area;
  QString const calls {callsAt(m_traceTipAt, &area)};
  QString const tip {calls.isEmpty() ? QString() : tipText(calls)};
  if(tip == m_traceTip) return;
  m_traceTip = tip;
  if(tip.isEmpty()) QToolTip::hideText();
  else QToolTip::showText(mapToGlobal(m_traceTipAt), tip, this, area);
}

// the signals whose trace is at p in the waterfall as it is seen (under the scale, above the spectrum), one a line
QString CPlotter::tracesAt(QPoint const& p, QRect* area) const
{
  if(p.y() < 30 || p.y() >= m_h1) return QString();
  auto const hit = m_traces.at(p.y() - 30, p.x());
  if(hit.found.empty()) return QString();
  QStringList lines;
  for(auto const& s : hit.found) lines << QString::fromStdString(trace_spots::label(s));
  // where the tooltip stays up: the trace's columns, the whole waterfall down - its rows move down under a resting mouse
  // (TODO.md 3.-259's review: the period's rows as they were when it was shown hid it once the mouse followed them); a
  // move onto another period asks again (QEvent::ToolTip) and gets what is there
  if(area) *area = QRect(QPoint(hit.left_px, 30), QPoint(hit.right_px, m_h1 - 1));
  return lines.join('\n');
}

QString CPlotter::callsAt(QPoint const& p, QRect* area) const
{
  QString const calls {cqCallsAt(p, area)};
  return calls.isEmpty() ? tracesAt(p, area) : calls;
}

void CPlotter::addDecode(QString const& message, int snr, int freq, int time_s, qint64 dial, QString const& mode, bool replay)
{
  std::string const call {trace_spots::sender(message.toStdString())};
  if(!call.empty()) m_traces.add(time_s, cq_spots::Origin {dial, mode.toStdString(), replay}, call, snr, freq);
}

void CPlotter::beginReplay() { m_replayPending = true; }

void CPlotter::setCqDuration(int seconds)
{
  m_cqBoard.set_duration_s(seconds);
  if(m_cqBoard.empty()) m_cqTimer.stop();
  update();
}

void CPlotter::addCqCall(QString const& call, int freq, qint64 dial, QString const& mode, bool replay)
{
  if(m_cqBoard.duration_s() <= 0) return;
  m_cqBoard.add(call.toStdString(), freq, m_cqClock.elapsed(), cq_spots::Origin {dial, mode.toStdString(), replay});
  if(!m_cqBoard.empty() && !m_cqTimer.isActive()) m_cqTimer.start();
  update();
}

void CPlotter::clearCqCalls()
{
  if(m_cqBoard.empty()) return;
  m_cqBoard.clear();
  m_cqTimer.stop();
  update();
}

void CPlotter::MakeFrequencyStrs()                       //MakeFrequencyStrs
{
  int f=(m_startFreq+m_freqPerDiv-1)/m_freqPerDiv;
  f*=m_freqPerDiv;
  m_xOffset=float(f-m_startFreq)/m_freqPerDiv;
  for(int i=0; i<=m_hdivs; i++) {
    m_HDivText[i].setNum(f);
    f+=m_freqPerDiv;
  }
}

int CPlotter::XfromFreq(float f)
{
  int x = int(m_w * (f - m_startFreq)/m_fSpan + 0.5);
  if(x<0 ) return 0;
  if(x>m_w) return m_w;
  return x;
}

float CPlotter::FreqfromX(int x)                               //FreqfromX()
{
  return float(m_startFreq + x*m_binsPerPixel*m_fftBinWidth);
}

void CPlotter::setFilter (bool b)        //set filter lines
{
  m_filter=b;
  DrawOverlay(); 
  update();                              //trigger a new paintEvent}	
}

void CPlotter::setHoundFilter (bool b)     //set wide filter lines for Hound mode
{
  m_houndFilter=b;
  if(m_filter) { DrawOverlay(); update(); }
}  

void CPlotter::setDarkStyle (bool b)     //set wide filter lines for Hound mode
{
  m_useDarkStyle=b;
  DrawOverlay();
  update();
}  

void CPlotter::SetRunningState(bool running) { m_Running = running; }
void CPlotter::setPlotZero(int plotZero) { m_plotZero=plotZero; }
int CPlotter::plotZero() { return m_plotZero; }
void CPlotter::setPlotGain(int plotGain) { m_plotGain=plotGain; }
int CPlotter::plotGain() { return m_plotGain; }
int CPlotter::plot2dGain() { return m_plot2dGain; }
void CPlotter::setPlot2dGain(int n) { m_plot2dGain=n; update(); }
int CPlotter::plot2dZero() { return m_plot2dZero; }
void CPlotter::setPlot2dZero(int plot2dZero) { m_plot2dZero=plot2dZero; }
void CPlotter::setStartFreq(int f) { m_startFreq=f; resizeEvent(NULL); update(); }
int CPlotter::startFreq() { return m_startFreq; }
int CPlotter::plotWidth() { return m_WaterfallPixmap.width(); }
void CPlotter::UpdateOverlay() { DrawOverlay(); }
void CPlotter::setDataFromDisk(bool b) { m_dataFromDisk=b; }
void CPlotter::setRxRange(int fMin) { m_fMin=fMin; }

void CPlotter::setBinsPerPixel(int n)
{
  m_binsPerPixel = n;
  DrawOverlay();                         //Redraw scales and ticks
  update();                              //trigger a new paintEvent}
}

int CPlotter::binsPerPixel() { return m_binsPerPixel; }
void CPlotter::setWaterfallAvg(int n) { m_waterfallAvg = n; }

void CPlotter::setRxFreq (int x)                               //setRxFreq
{
  m_rxFreq = x;         // x is freq in Hz
  DrawOverlay();
  update();
}

int CPlotter::rxFreq() { return m_rxFreq; }                      //rxFreq

void CPlotter::leaveEvent(QEvent *event)
{
    m_lastMouseX = -1;
    m_lastPaintedX = -1;
    m_lastMouseY = -1;
    m_lastTip.clear();
    m_traceTip.clear();
    event->ignore();
}

void CPlotter::mouseMoveEvent (QMouseEvent * event)
{
    int x = event->x();
    if(x < 0) x = 0;
    if(x>m_Size.width()) x = m_Size.width();
    if(m_freq) m_pos = event->globalPos();
    m_lastMouseX = x;
    m_lastMouseY = event->y();
    update();

    event->ignore();
}

void CPlotter::mousePressEvent(QMouseEvent *event)             //mousePressEvent
{
  int x=event->x();
  int freq = m_rxFreq;
  if(x<0) x=0;
  if(x>m_Size.width()) x=m_Size.width();
  bool alt = (event->modifiers() & Qt::AltModifier);
  bool ctrl = (event->modifiers() & Qt::ControlModifier);
  bool rightbutton = (event->button() & Qt::RightButton);
  bool leftbutton = (event->button() & Qt::LeftButton);
  if(!rightbutton or (rightbutton and m_lockTxFreq)) freq = int(FreqfromX(x)+0.5);
  int tx_freq = m_txFreq;
  if (ctrl or m_lockTxFreq) tx_freq = freq;
  if (rightbutton and !m_lockTxFreq) tx_freq = int(FreqfromX(x)+0.5);
  emit setFreq1 (freq, tx_freq);
  if (leftbutton and !m_lockTxFreq) emit setRxFreq1 (freq);
  if (alt and leftbutton) emit filter_on1 ();
  int n=1;
  if(ctrl) n+=100;
  emit freezeDecode1(n);
}

void CPlotter::keyPressEvent( QKeyEvent *e ) //keyPressEvent
{
  switch(e->key())
    {
    case Qt::Key_Z:
      if(e->modifiers() & Qt::AltModifier) {
        emit toggle_filter1 ();
        return;
      }
      break;
    }
  QFrame::keyPressEvent (e);
}

void CPlotter::mouseDoubleClickEvent(QMouseEvent *event)          //mouse2click
{
  bool ctrl = (event->modifiers() & Qt::ControlModifier);
  int n=2;
  if(ctrl) n+=100;
  emit freezeDecode1(n);
}

void CPlotter::setNsps(double trperiod, int nsps)                    //setNsps
{
  m_TRperiod=trperiod;
  m_nsps=nsps;
  m_fftBinWidth=1500.0/2048.0;
  if(m_nsps==15360)  m_fftBinWidth=1500.0/2048.0;
  if(m_nsps==40960)  m_fftBinWidth=1500.0/6144.0;
  if(m_nsps==82944)  m_fftBinWidth=1500.0/12288.0;
  if(m_nsps==252000) m_fftBinWidth=1500.0/32768.0;
  DrawOverlay();                         //Redraw scales and ticks
  update();                              //trigger a new paintEvent}
}

void CPlotter::setBars(bool b)
{
  setMouseTracking(b || m_freq);
  m_bars=b;
  DrawOverlay();
  update();
}

void CPlotter::showFreq(bool b)
{
  setMouseTracking(b || m_bars);
  m_freq=b;
}

void CPlotter::setTxFreq(int n) { m_txFreq=n; DrawOverlay(); update(); }
void CPlotter::setMode(QString mode) { m_mode=mode; m_cqNow.mode=mode.toStdString(); update(); }   // the CQ calls of another mode are not shown
void CPlotter::setCqOrigin(qint64 dial, QString const& mode, bool replay)
{
  // (3.-250's review) the air the waterfall shows now, from the program's side: each decode's start (its dial even when
  // the dial was reported with the PTT up and setDialFreq () never came), a recording opened, Monitor back on
  m_cqNow = cq_spots::Origin {dial, mode.toStdString(), replay};
  update();
}
void CPlotter::setTopJT65(int n) { m_topJT65=n; }
void CPlotter::setModeTx(QString modeTx) { m_modeTx=modeTx; }
int CPlotter::Fmax() { return m_fMax; }
/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, its review): Fmax () is what the last draw found - nothing before the
   first, and the Wide Graph draws only every N Avg-th block. JTTY's receiver is told the waterfall's range when a
   recording is handed over and at every block of audio, drawn or not: the same figure by the same rule, from the
   width, the start frequency and the bins a pixel as they stand. Before the plot has had a size nothing is
   on the screen to follow: 5000, the whole of what is received. */
int CPlotter::fmaxNow()
{
  if (!m_Size.isValid () || m_Size.width () <= 0 || m_fSpan <= 0.0) return 5000;
  return int (FreqfromX (XfromFreq (5000.0)));
}
void CPlotter::setDialFreq(double d)
{
  // the CQ calls stand over audio frequencies: shown only while the dial is within 50 Hz of the one each was heard on
  // (cqspots.h) - measured from its own dial, so a dial turned in small steps cannot carry them off their signals
  m_cqNow.dial = qRound64(d * 1.e6);
  m_dialFreq=d; DrawOverlay(); update();
}
void CPlotter::setRxBand(QString band) { m_rxBand=band; }
void CPlotter::setTimestamp(int n) { m_timestamp=n; }
void CPlotter::setScale(bool b) { m_Scale=b; }
void CPlotter::setFlatten(bool b) { m_Flatten=0; if(b) m_Flatten=1; }
void CPlotter::setTol(int n) { m_tol=n; DrawOverlay(); }
void CPlotter::setSubMode(int n) { m_nSubMode=n; DrawOverlay(); update(); }   // CE3TSK 2026-12-01: Q65's, the signal's width with it
void CPlotter::setColours(QVector<QColor> const& cl) { g_ColorTbl = cl; }
void CPlotter::SetPercent2DScreen(int percent) { m_Percent2DScreen=percent; resizeEvent(NULL); update(); }
