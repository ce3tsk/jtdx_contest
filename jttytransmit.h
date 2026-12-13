// -*- Mode: C++ -*-
#ifndef JTTYTRANSMIT_H__
#define JTTYTRANSMIT_H__

/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): JTTY transmits - the side of it that is the main window's thread.
 * DERIVED FROM WSJT-X 3.3.0-beta11's widgets/mainwindow_jtty.cpp (K1JT and the WSJT Development Group, GPL v3):
 * what its window does in some forty functions of its own is one object here, so that it can be driven without a
 * window (test/harness/test_jttytransmit) and so that the main window, which is gnu++11, need not read WSJT-X's
 * C++17 headers - this header is valid in both, as jttyreceiver.h and jttylines.h are.
 *
 * JTTY has no periods. The operator turns the transmitter on (F9) and it stays on until he turns it off; what he
 * has typed into the Tx box goes out as he types, a frame of 1.888 s at a time, and while there is nothing to send
 * "diddle" frames fill the gap - no more than 32 in a row, about a minute, then the transmitter is dropped. Turned
 * off, what is left goes out with the end-of-message mark and the transmitter drops when the audio has run out.
 * Esc cancels everything at once.
 *
 *   the Tx box      what is typed. The part already handed to the transmitter is LOCKED (an edit that reaches into
 *                   it is undone) and shown grey while it waits and in the transmit colours when it has gone out. A
 *                   word still being typed is held back a second and a half.
 *   requests        each piece committed is a request: its text is made into frames by WSJT-X's packer
 *                   (lib/jtty), the frames into 48 kHz samples (gen_jttywave), the samples go to the audio thread's
 *                   queue (jttytxstream.h) - one segment at a time, and the next when the queue has taken the one
 *                   before. A cancelled transmission's late samples are refused by the queue's number (its "epoch").
 *   the life cycle  WSJT-X's JttyTxLifecycle: nothing - waiting for the queue's first answer - transmitting -
 *                   stopping. Two watchdogs: the queue's answer (10 s), and the whole of what is queued plus the
 *                   Tx delay plus 10 s. And one of ours (2026-12-12): the audio's START - a transmission asked of
 *                   the main window whose first sample has not been played the Tx delay and 5 s later is ended
 *                   (NotStarted) with a word. A rig that is keyed and gets no audio - the PTT's answer that never
 *                   comes, a sound output that does not start - was ended by the second watchdog alone: twelve
 *                   seconds for one frame, seventy for a box of a minute.
 *   the echo        our own text in the Rx Frequency window, ONE line an over that grows a frame at a time as the
 *                   audio goes out - never ahead of it: Esc must not leave text on the screen that was not sent.
 *
 * What it asks of the main window, by signal: the stream cleared and fed; a transmission begun - the PTT is raised
 * by the program's own sequence, with the program's own refusals in front of it, and the stream is started where
 * the Modulator would be; and stopTx (). What the main window tells it: stopTx () has run (stopped (), whoever
 * asked for it - Halt Tx, the Tx watchdog, the SWR halt, this object itself), the PTT is down (released ()), and
 * the stream's four answers.
 *
 * Not taken from WSJT-X in step 2a: the macros and the function keys (2b), the contest fields (2c), TCI audio as a
 * second way out (decision 12), N1MM Logger+ and MMTTY (decision 11), its "transmit evidence".
 *
 * Step 2b (jttymacros.h has the macros and the keys; this object keeps what is the Tx box's and the over's): what is
 * typed is expanded when it is committed (setExpander: "%M" typed in the box is our call on the air); in the Chat
 * style the first text of an over gets "CALL: " in front unless what is typed names the station (setOverPrefix -
 * WSJT-X's withJttyOverPrefix ()); a macro's text is appended at the box's END, wherever the cursor is (append ());
 * a key typed while the keyboard is elsewhere takes the last unsent character off (backspace ()).
 */
#include <functional>
#include <QByteArray>
#include <QColor>
#include <QFont>
#include <QObject>
#include <QString>

#include "Audio/TxAudioQueue.hpp"

class QPlainTextEdit;
class QTextEdit;

class JttyTransmit final
  : public QObject
{
  Q_OBJECT

public:
  // what the lamp says
  enum Lamp {LampOff, LampRx, LampTx, LampDiddle, LampTxToRx};
  // why a piece of text was not sent (WSJT-X's JttyTxRejectReason, in its order)
  enum Reject {Empty, EncodingFailed, QueueFull, BackendRejected, Aborted, NotAvailable, BackendTimedOut};
  // why stopTx () is asked for
  enum Stop {Finished, Cancelled, Failed, TimedOut, NotStarted};

  // WSJT-X's numbers
  static qint64 samplesPerFrame ();   // one frame at 48 kHz: 59 symbols of 1536 samples
  static int maxDiddleFrames ();      // 32: about a minute of diddle, then the transmitter is dropped
  static int idleFlushMs ();          // 1500: a word still being typed is released after this pause
  static QString diddleText ();       // what a diddle frame is made of
  static int audioStartAllowanceMs ();   // (ours) 5000: behind the Tx delay, for the first sample to be played

  // box: the Tx message box; pane: the window our own text is echoed in (Rx Frequency); queue: the audio queue the
  // stream plays, asked for its backlog (may be null: the last progress told is used)
  JttyTransmit (QPlainTextEdit * box, QTextEdit * pane, TxAudioQueue const * queue = nullptr, QObject * parent = nullptr);
  ~JttyTransmit ();

  // as the main window has them
  void setEnabled (bool on);            // the mode is JTTY and may transmit; off, everything asked is refused
  void setLowerCase (bool on);
  void setTxFrequency (int audioHz);    // of the tones as they leave the sound card
  void setShownFrequency (int hz);      // of the echo line: the Tx frequency box
  void setTxDelayMs (int ms);           // for the watchdog's allowance
  void setEchoStyle (QFont const& font, QColor const& background, QColor const& foreground);
  void setMonitoring (bool on);         // for the lamp
  void setExpander (std::function<QString (QString const&)> expand);   // step 2b: the tokens of typed text, at the commit
  // step 2b, the Chat style: gives the call an over's first text is prefixed with ("CALL: "), or nothing when the
  // prefix is off
  void setOverPrefix (std::function<QString ()> call);

  bool armed () const;                  // the operator has the transmitter on
  bool active () const;                 // a transmission is being started, is under way or is stopping
  TxAudioQueueEpoch epoch () const;     // the transmission's number, for the stream's start
  Lamp lamp () const;
  QString notice () const;              // the last word on the queue, for a tooltip
  QString pendingText () const;         // what is still to go out
  int segmentsLeft () const;
  int framesSent () const;              // of what is in the box
  int framesTotal () const;
  int committedLength () const;         // the locked part of the box, in characters
  QString uncommittedText () const;     // what is typed and not handed over yet

  // the operator
  Q_SLOT void setPtt (bool on, bool finalOver = false);   // F9
  Q_SLOT void send ();                                    // Enter: the box once, or the end of the over
  Q_SLOT void escape ();                                  // Esc: cancelled, the box cleared
  Q_SLOT void recall (int step);                          // Ctrl+Up (-1), Ctrl+Down (+1): an earlier over into the box
  Q_SLOT void insert (QString const& text);               // as if typed, behind the locked part
  Q_SLOT void append (QString const& text);               // at the box's end, wherever the cursor is (a macro's text)
  Q_SLOT void backspace ();                               // the last unsent character taken off

  // the main window's sequencing
  void stopped ();     // stopTx () has run: what is queued is cancelled, the life cycle ends
  void released ();    // the PTT is down: the next transmission may begin
  void cancelWaiting ();   // Halt Tx with nothing transmitting: what waits for the PTT to come down is dropped
  void closing ();     // the program ends: nothing more is accepted

  // the stream's answers
  Q_SLOT void enqueueAccepted (qint64 enqueueId, qint64 sampleCount, TxAudioQueueProgress progress);
  Q_SLOT void enqueueFailed (TxAudioQueueEpoch epoch, qint64 enqueueId, TxAudioQueueEnqueueFailure failure);
  Q_SLOT void progress (TxAudioQueueProgress progress);
  Q_SLOT void drained (TxAudioQueueDrainState drain);

  // to the stream (the second through a direct connection: it reserves room in the caller's thread)
  Q_SIGNAL void clearStream (TxAudioQueueEpoch epoch);
  Q_SIGNAL void enqueue (QByteArray const& samples, TxAudioQueueEpoch epoch, qint64 enqueueId);
  // to the main window
  Q_SIGNAL void transmitWanted ();                  // a transmission begins: PTT, and then the stream
  Q_SIGNAL void stopWanted (int why);               // stopTx ()
  Q_SIGNAL void changed ();                         // the lamp, the counts, the notice
  Q_SIGNAL void said (QString const& text);         // a piece has gone out whole: the message being sent
  Q_SIGNAL void over (QString const& text);         // an over has ended: its text, once - ALL.TXT
  Q_SIGNAL void status (QString const& text);       // a word for the status bar
  // for the tests, and step 2b's keys: a request's fate
  Q_SIGNAL void accepted (qint64 requestId);
  Q_SIGNAL void rejected (qint64 requestId, int reason);
  Q_SIGNAL void completed (qint64 requestId);

private:
  struct impl;
  impl * m_;
  Q_SLOT void boxChanged ();
  Q_SLOT void idleFlush ();
  Q_SLOT void enqueueTimedOut ();
  Q_SLOT void watchdogFired ();
  Q_SLOT void audioStartTimedOut ();
};

#endif
