#ifndef STATUSLAMP_H
#define STATUSLAMP_H

/* CE3TSK 2026-11-25 (TODO.md 3.-300, the operator: "let's put status lamps and tooltips that show on the Settings > Logbooks
   tab for the individual services, e.g. to visualize if the send of logged QSOs is working (Success: green) or not (Error:
   red) or nothing happened (grey), and the same thing for the Download LoTW confirmations aspect"): a round lamp drawn into
   a QLabel - green, red or grey - with the tooltip of the line it heads. Its state is kept in the property "lamp" (0 grey,
   1 green, 2 red): what a test reads, the colours being the drawing's.
   CE3TSK 2026-11-28 (TODO.md 3.-305, the operator: "let's make the background button of the LoTW TQSL Test button be green if
   everything is OK and red if there is an error, while orange could be reserved for warning (in case something like that is
   needed). Grey is basically for the untested case."): Warn (3, orange), and paint () - a button in a lamp's colour. */

#include <QColor>
#include <QLabel>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QPushButton>
#include <QString>

namespace status_lamp
{
  enum State {Idle = 0, Good = 1, Bad = 2, Warn = 3};   // (3.-305) Warn: orange

  inline QColor colour (State state)
  {
    if (Warn == state) return QColor {0xf3, 0x9c, 0x12};   // (3.-305)
    return Good == state ? QColor {0x2e, 0xb8, 0x4b} : Bad == state ? QColor {0xe0, 0x3c, 0x31} : QColor {0x8c, 0x8c, 0x8c};
  }

  inline void show (QLabel * lamp, State state, QString const& tip)
  {
    if (!lamp) return;
    int const size {12};
    qreal const dpr {lamp->devicePixelRatioF ()};
    QPixmap pixmap {QSize {size, size} * dpr};
    pixmap.setDevicePixelRatio (dpr);
    pixmap.fill (Qt::transparent);
    {
      QPainter p {&pixmap};
      p.setRenderHint (QPainter::Antialiasing);
      p.setPen (QPen {colour (state).darker (140), 1});
      p.setBrush (colour (state));
      p.drawEllipse (QRectF {1, 1, size - 2.0, size - 2.0});
    }
    lamp->setPixmap (pixmap);
    lamp->setFixedSize (size, size);
    lamp->setProperty ("lamp", int (state));
    lamp->setToolTip (tip);
  }

  /* (3.-305) a button in a lamp's colour: its background, its text black (4.8:1 on the red, 8:1 on the green, 9.5:1 on the
     orange); grey (Idle) the button as its style draws every other one. Only the colours are set - the style's shape,
     size, frame and default ring stay (Fusion shades the colour as it shades its grey; the dark style fills it). The state
     in the property "lamp", as a lamp's: what a test reads. (The review) a pressed shade of its own: a widget's sheet
     outranks the dark style's :pressed, which left a pressed coloured button unchanged. No :hover rule: one takes Fusion's
     own hover shading away, and a style sheet's hover could not be seen at all here (offscreen, Xvfb). */
  inline void paint (QPushButton * button, State state, QString const& tip)
  {
    if (!button) return;
    button->setStyleSheet (Idle == state ? QString {}
                           : QString {"QPushButton {background-color: %1; color: black;} QPushButton:pressed {background-color: %2;}"}
                             .arg (colour (state).name (), colour (state).darker (125).name ()));
    button->setProperty ("lamp", int (state));
    button->setToolTip (tip);
  }
}

#endif
