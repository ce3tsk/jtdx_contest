// -*- Mode: C++ -*-
#ifndef JTTYLINES_H
#define JTTYLINES_H
/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY's lines in the two windows - Band Activity and Rx Frequency.
 *
 * A JTTY message is not a line that arrives whole: the receiver says of each message what it has read SO FAR,
 * again and again, until the message is complete, has expired or reception has ended (jttyreceiver.h). So a
 * message has ONE line in a window, written when the message is first heard and rewritten in its place as it
 * grows - the lines of every other mode here are appended and never touched again.
 *
 * DERIVED FROM WSJT-X 3.3.0-beta11's JttyReceiveResultController.cpp (apply ()), with WSJT-X's own line object
 * (JttyReceiveLine.hpp, as it is) doing the writing:
 *
 *   - Band Activity shows every message, the lines of one reception in the order their messages began;
 *   - the Rx Frequency window shows the messages within F Tol of the Rx frequency (the plan's decision 6) - a
 *     message once shown there stays, whatever its frequency does afterwards (WSJT-X's rule);
 *   - a line is "hhmmss  freq  dB  text", WSJT-X's (Jtty::formatJttyDecodeLine): the moment the message began,
 *     its audio frequency, the level, the text with the filler blocks taken out (Jtty::stripJttyFillerText) and
 *     wrapped at 40 characters;
 *   - when a message has ended - complete, expired, reception ended - its line is handed on for ALL.TXT, once;
 *   - a message that ended COMPLETE in live reception, of the form "CQ call ...", "DE call ..." or "call call
 *     ...", with a standard call that is not ours, is handed on as a spot, with the grid when one follows - and,
 *     this program's own, only a sender that has the whole form of a call (spottableCall ()).
 *
 * Not taken from WSJT-X's controller: the echo to N1MM Logger+ (decision 11), the review of kept audio and the
 * note of what was decoded for its recorder (step 4), the level kept by word for a report (step 2).
 *
 * This header is read by the program's own files, built as gnu++11; the body is built as gnu++17 in the library
 * wsjt_jtty, in the main window's thread.
 */
#include <QObject>
#include <QDateTime>
#include <QFont>
#include <QString>
#include "jttyreceiver.h"

class QTextBlock;
class QTextDocument;
class QTextEdit;

// what the main window knows a reception by
struct JttyReception
{
  quint64 group;         // its lines stand together in Band Activity, in the order their messages began
  QDateTime anchor;      // the moment of its sample 0, UTC
  qint64 dialHz;         // the dial it was received on
  QString myCall;
  bool file;             // a recording's walk: nothing of it is spotted
  bool current;          // the reception under way, with the mode on: the Rx frequency and F Tol as they stand NOW
  float center;          //   else as they stood when it began
  float tolerance;
};

class JttyLines final
  : public QObject
{
  Q_OBJECT
public:
  JttyLines (QTextEdit * all, QTextEdit * qso, QObject * parent = nullptr);
  ~JttyLines ();

  void setFont (QFont const&);                                // the windows' content font
  void setLowerCase (bool);                                   // WSJT-X's "Lower case"
  void setSelection (float centerHz, float toleranceHz);      // the Rx frequency and F Tol as they stand
  void setSpotting (bool);                                    // spots are wanted (PSK Reporter is on)

  void apply (JttyUpdates const&, JttyReception const&);
  void forgetFile ();     // a recording begins: the lines of the one before are no longer rewritten
  void refresh ();        // the font or "Lower case" has changed: every line of ours is written again

  // WSJT-X's rules, for the tests: a call of the standard form, and a grid as a decode shows it (not RR73)
  static bool standardCall (QString const&);
  static bool decodedGrid (QString const&);
  /* (the review of step 1) WSJT-X's rule takes the second word of "call call ..." for the sender, and its form of a
     standard call lets through what is no call - the "3A" of a Field Day exchange, the "5NN" of a report, "9A".
     This program's own, beside WSJT-X's rule: a sender is spotted only when it has the whole form of a call - a
     prefix, a digit, and a letter behind it. */
  static bool spottableCall (QString const&);

  /* JTTY's lines stand in the same windows as the other modes' decode lines and are no decode lines: what reads
     the windows as decodes - a double click, the UDP Replay of Band Activity - passes over them (the review of
     step 1: a JTTY line went out over UDP as a decode with its frequency for the report, and a double click on
     one set the Rx frequency to 0). A block of text is one of JTTY's when it carries user data: WSJT-X's line
     object tags every block it writes, and nothing else in this program gives a block any. */
  static bool isLine (QTextBlock const&);
  /* (step 2c) a double click on one of JTTY's lines: the word at a place in the line - WSJT-X's rule: what stands
     between spaces there, chat punctuation taken off its ends; nothing in front of the message (ours: the time,
     the frequency and the SNR are nobody's call) - and the SNR written on the message's first line, -10 where
     none is (a line of our own). */
  static QString wordAt (QTextBlock const&, int position);
  static int snrOf (QTextBlock const&);
  // the document's text as QTextDocument::toPlainText () gives it - without JTTY's lines
  static QString plainTextWithout (QTextDocument const&);

  // a message has ended: its line for ALL.TXT ("freq dB  text"), the moment it began, the dial
  Q_SIGNAL void ended (QString const& line, QDateTime const& began, qint64 dialHz, bool file, int terminal) const;
  // a completed CQ / DE / call-call line of a standard call that is not ours
  Q_SIGNAL void spot (QString const& call, QString const& grid, qint64 frequencyHz, int snr, QDateTime const& began) const;

private:
  struct impl;
  impl * m_;
};

#endif
