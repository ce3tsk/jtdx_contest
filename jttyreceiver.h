// -*- Mode: C++ -*-
#ifndef JTTYRECEIVER_H
#define JTTYRECEIVER_H
/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the JTTY receiver of the running program - WSJT-X 3.3.0-beta11's
 * receiver (lib/jtty, behind JttyDecoder.hpp), in a thread of its own.
 *
 * JTTY has no periods. The receiver is handed the audio as it arrives, without a break, and says of every signal
 * in the passband what it has read so far: a message GROWS frame by frame until it is complete, has expired or
 * reception has ended. WSJT-X runs the receiver in the thread that paints its window, in slices of 12 ms. Here
 * it is this object's, which lives in a thread of its own (the plan's decision 3, as MSK144's decoder):
 *
 *   - the Detector publishes each block of 12 kHz samples into WSJT-X's mailbox (JttyReceiveAudio.hpp: a
 *     reception begins, samples, a reception ends, or a gap) and says so - audio ();
 *   - this object takes the events in their order, keeps the last 180 s (JttyReceiveHistory.hpp) and asks the
 *     receiver for ONE step at a time, a quarter of a frame, whenever a step's window lies wholly in what has
 *     arrived - WSJT-X's own walk of live audio (pumpJttyReceive ()), statement for statement;
 *   - what the receiver says after each step goes to the main window - said ().
 *
 * A recording (File > Open) is walked as WSJT-X's window walks a file - file (): begun at sample 0, the whole
 * recording so far after every block of 3456 samples, with every step, and the end told. That is the walk of
 * lib/jtty/jttyrx.f90, the instrument, and it gives the instrument's lines.
 *
 * The receiver's contexts share their scratch memory: every call into lib/jtty is made in this object's thread
 * and nowhere else in the program.
 *
 * This header is read by the program's own files, which are built as gnu++11: it names nothing of WSJT-X's C++
 * that needs more (JttyReceiveAudio.hpp is valid in both). The body is built as gnu++17, in the library
 * wsjt_jtty (the plan's decision 4 d).
 */
#include <QObject>
#include <QString>
#include <QVector>
#include <QMetaType>
#include <atomic>
#include "JttyReceiveAudio.hpp"

// one thing the receiver said of one message (Jtty::ReceiveUpdate, as plain values)
struct JttyUpdate
{
  qint64 messageId;
  float frequency;         // Hz, audio
  QString text;            // the message so far
  double startSeconds;     // its first frame's start, s from the reception's sample 0
  double latestSeconds;    // its newest frame's start
  int terminal;            // 0 growing, 1 complete, 2 expired, 3 reception ended
  int snr;                 // dB
};

// what the receiver said after one step (or one block of a recording), and of which reception
struct JttyUpdates
{
  quint64 session;         // the reception: the publisher's number, or the number a recording was handed over with
  quint64 context;         // what the main window knows the reception by (the dial, the moment): its number
  qint64 anchorUtcMs;      // the moment of the reception's sample 0, ms since the epoch
  bool file;               // a recording's walk
  QVector<JttyUpdate> updates;
};
Q_DECLARE_METATYPE (JttyUpdates)

class JttyReceiver final
  : public QObject
{
  Q_OBJECT
public:
  explicit JttyReceiver (QObject * parent = nullptr);
  ~JttyReceiver ();

  // false: the receiver gave no decoder (it has eight at most)
  bool valid () const;

  /* from the main window's thread: where the next steps look - the waterfall's range, the Rx frequency and F Tol
     (a signal within the tolerance of the Rx frequency is tuned finely) */
  void setSearch (int lowHz, int highHz, float centerHz, float toleranceHz);

  /* from the main window's thread: from now on a recording's walk of an older number stops at its next block,
     and what is still waiting of it is passed over */
  void setFileRun (quint64 run) {m_fileRun.store (run);}

  /* from the main window's thread, at the program's close: what is still waiting is not worked through - audio
     that queued behind a recording's walk, a recording - and the thread is free for its end at once */
  void stop () {m_stop.store (true);}

  // in this object's thread, one at a time:
  Q_SLOT void audio (JttyReceiveMailboxPtr);   // the Detector has published into this mailbox
  Q_SLOT void file (QVector<qint16> const& samples, quint64 run, quint64 context, qint64 anchorUtcMs);

  Q_SIGNAL void began (quint64 session, quint64 context, qint64 anchorUtcMs) const;
  Q_SIGNAL void said (JttyUpdates const&) const;
  Q_SIGNAL void ended (quint64 session) const;
  /* the audio a step needed was no longer there, a block did not follow the one before it, or the mailbox ran
     over: the reception was ended. restart: the Detector still holds the reception as under way and is to end
     it, so that the next audio begins another; not when the mailbox ran over - its publisher has begun another
     already (the review of step 1: told to end "the" reception then, the Detector cut the new one) */
  Q_SIGNAL void lost (bool restart) const;
  Q_SIGNAL void fileDone (quint64 run, int lines) const;

private:
  void pump ();
  void finish ();
  struct impl;
  impl * m_;
  std::atomic<quint64> m_fileRun;
  std::atomic<bool> m_stop;
};

#endif
