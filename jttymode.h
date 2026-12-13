// -*- Mode: C++ -*-
#ifndef JTTYMODE_H
#define JTTYMODE_H
/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY on the program's side - the mode's numbers and small rules, in one
 * place and with a test (test/harness/test_jttymode.cpp).
 *
 * JTTY is WSJT-X's keyboard mode: no periods, frames of 1.888 s, the receiver reading every signal in the passband
 * all the time (jttyreceiver.h) and each message shown as it grows (jttylines.h). The numbers here are WSJT-X
 * 3.3.0-beta11's (widgets/mainwindow_modes.cpp, its JTTY mode slot; widgets/mainwindow_settings.cpp), named where
 * they are taken. What is this program's own says so.
 */
#include <QDateTime>
#include <QString>
#include <QVector>

namespace jtty
{
  /* The program's clockwork counts in periods - the Detector's buffer, the waterfall's time marks, the clock - and
     JTTY has none. WSJT-X gives the mode 180 s for it ("legacy timed interfaces; JTTY receive uses sample
     coordinates"), and a recording opened in the mode is read that far. */
  constexpr int period_s = 180;
  // the waterfall's spectra are of 6912 samples; the Detector's block is half of that, 3456 - FT8's, and WSJT-X's here
  constexpr int nsps = 6912;
  // the blocks of a period: where a recording's waterfall ends (WSJT-X's m_hsymStop in the mode)
  constexpr int hsym_stop = 620;

  // F Tol: a message within it of the Rx frequency is shown in the Rx Frequency window, and tuned finely
  constexpr int default_ftol = 20;
  inline QVector<int> ftols ()
  {
    return QVector<int> {2, 5, 10, 20, 50, 100, 150, 200, 250, 300, 350, 400, 450, 500};
  }
  inline int valid_ftol (int hz)
  {
    return ftols ().contains (hz) ? hz : default_ftol;
  }

  /* (2026-12-12; JTTY_PLAN.md 8f, open point 2 (c) - the operator: "please do as recommended") A rig in split: the
     500 Hz step of the Tx frequency that the rig's Tx dial takes - the split - is chosen when a transmission
     begins, and in a JTTY transmission it STAYS as chosen until the transmission has ended. JTTY's tones are made
     when text is committed, for the audio frequency of that step, and wait in a queue - a frame or two of text
     typed as it goes, all of a box that was sent with Enter. A Tx frequency moved across a step in the middle of
     an over ("Allow Tx frequency changes while transmitting") moved the rig's Tx dial at once, and what was queued
     went out beside both frequencies. With the split held the queued part stays where it was sent, what is
     committed from then on goes where it was asked - its audio that much outside the step's 1500 to 2000 Hz -, and
     the next transmission chooses the split anew. The other modes' tones are made as they are played and follow
     the dial; Tune in the mode is one of them. (WSJT-X moves the dial.)
       transmitting      the window's mark of a transmission (set when the PTT is raised, behind the choice)
       jttyTransmission  JTTY's transmit object has a transmission under way */
  inline bool split_stays (bool transmitting, bool jttyTransmission)
  {
    return transmitting && jttyTransmission;
  }

  /* A message that has ended, in ALL.TXT - this program's: the date and the moment the message BEGAN, as every
     decode line here begins with its period's, and behind them WSJT-X's line as its window shows it, "freq dB
     text" (Jtty::formatJttyDecodeLine). There is no DT and no mark for the mode: the header line above names it. */
  inline QString all_txt_line (QDateTime const& began, QString const& line)
  {
    return began.toUTC ().toString ("yyyyMMdd_hhmmss") + "  " + line;
  }

  /* The moment a recording begins, from its name: "yyMMdd_hhmmss" (this program's and WSJT-X's recordings of the
     modes with seconds) or "yyMMdd_hhmm"; WSJT-X's JTTY recordings carry milliseconds behind it,
     "yyMMdd_hhmmss_zzz". No such name: no moment, and the lines carry no time. */
  inline QDateTime recording_start (QString const& path)
  {
    QString name {path.mid (path.lastIndexOf ('/') + 1)};
    int const dot {name.lastIndexOf ('.')};
    if (dot > 0) name.truncate (dot);
    // read by hand, as UTC: QDateTime::fromString reads local time, and a local time that a clock change skips is none
    auto digits = [&name] (int at, int n) {
      if (name.size () < at + n) return -1;
      int v {0};
      for (int i = at; i < at + n; ++i)
        {
          ushort const c {name.at (i).unicode ()};
          if (c < '0' || c > '9') return -1;
          v = 10 * v + (c - '0');
        }
      return v;
    };
    if (name.size () < 11 || name.at (6) != '_') return QDateTime {};
    int const yy {digits (0, 2)}, mo {digits (2, 2)}, dd {digits (4, 2)}, hh {digits (7, 2)}, mi {digits (9, 2)};
    if (yy < 0 || mo < 0 || dd < 0 || hh < 0 || mi < 0) return QDateTime {};
    int const ss {digits (11, 2)};
    int const ms {ss >= 0 && name.size () >= 17 && name.at (13) == '_' ? digits (14, 3) : -1};
    QDate const date {2000 + yy, mo, dd};
    QTime const time {hh, mi, ss < 0 ? 0 : ss, ms < 0 ? 0 : ms};
    if (!date.isValid () || !time.isValid ()) return QDateTime {};
    return QDateTime {date, time, Qt::UTC};
  }

  // why a reception ends, as the Detector is told it: WSJT-X's JttyReceiveReason by its number (JttyReceiveAudio.hpp)
  constexpr int reason_monitor_stopped = 1;
  constexpr int reason_input_error = 4;
  constexpr int reason_transmission = 6;
  constexpr int reason_replay = 8;
}

#endif
