// CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): JTTY transmits - jttytransmit.h has the story.
// DERIVED FROM WSJT-X 3.3.0-beta11's widgets/mainwindow_jtty.cpp and the parts of its mainwindow.cpp that go with
// it (K1JT and the WSJT Development Group, GPL v3). The functions keep WSJT-X's order and, where they are its own,
// its comments; each names the function of WSJT-X's window it is.
#include "jttytransmit.h"

#include <algorithm>
#include <memory>
#include <QDateTime>
#include <QPlainTextEdit>
#include <QPointer>
#include <QSet>
#include <QTextCharFormat>
#include <QTextCursor>
#include <QTextDocument>
#include <QTextEdit>
#include <QTimer>
#include <QVector>

#include "JttyReceiveLine.hpp"
#include "widgets/JttyLiveEntry.hpp"
#include "widgets/JttyMacroSets.hpp"      // (step 2b) the Chat style's prefix: overPrefixDue (), withMyCallPrefix ()
#include "widgets/JttyMessages.hpp"
#include "widgets/JttyTransmitEcho.hpp"
#include "widgets/JttyTransmitHistory.hpp"
#include "widgets/JttyTransmitQueue.hpp"
#include "widgets/JttyTransmitText.hpp"
#include "widgets/JttyTxLifecycle.hpp"

namespace
{
  constexpr qint64 kSamplesPerFrame = Jtty::samplesPerFrame;
  // Lead time for queueing the next diddle; covers the enqueue round trip.
  constexpr qint64 kFillerLeadSamples = kSamplesPerFrame / 2;
  // Pause after which a trailing unterminated word is released.
  constexpr int kAutoAdvanceIdleMs = 1500;
  // Unbroken diddle frames tolerated before PTT drops on its own, about 60 s.
  // Each diddle re-arms the enqueue watchdog, so nothing else would end an over
  // the operator has walked away from until the Tx watchdog, minutes on.
  constexpr int kMaxDiddleFrames = 32;
  /* (ours, 2026-12-12) How long a transmission's first sample may take to be played, behind the Tx delay, before
     the transmission is ended: the rig is keyed from the moment the main window is asked, and until now nothing
     but the fault watchdog below - all that is queued, the Tx delay and ten seconds - ended a keyed rig that got
     no audio. Five seconds: on the test machine's audio a sound output's own start has taken up to 2.85 s (this
     machine's audio server holds a new stream back behind another's start), and the rig's answer to the PTT and
     the sequencer's delay come before it. */
  constexpr int kAudioStartAllowanceMs = 5000;

  struct PendingMessage
  {
    TxAudioQueueEpoch epoch;
    qint64 enqueueId;
    qint64 requestId;
    qint64 sampleCount;
    QString message;
    bool newSession;
  };
  struct LiveSpan           // a committed piece of the box that has not yet gone out whole
  {
    qint64 requestId;
    int start;
    int end;
    int totalFrames;
  };
}

struct JttyTransmit::impl
{
  impl (JttyTransmit * owner, QPlainTextEdit * b, QTextEdit * p, TxAudioQueue const * q)
    : self {owner}, box {b}, pane {p}, audio {q}
  {
  }

  JttyTransmit * self;
  QPointer<QPlainTextEdit> box;
  QPointer<QTextEdit> pane;
  TxAudioQueue const * audio;

  Jtty::TransmitQueue queue;                 // WSJT-X's m_jttyTransmitQueue
  JttyTxLifecycle lifecycle;                 // m_jttyTxLifecycle
  TxAudioQueueProgress progress;             // m_jttyQueueProgress
  QVector<PendingMessage> pendingMessages;   // m_pendingJttyMessages
  QVector<LiveSpan> spans;                   // m_jttyLiveEntryPending
  QSet<qint64> requestsOnAir;                // m_jttyRequestsOnAir
  int committed {0};                         // m_jttyLiveEntryCommitted
  int spansFramesSent {0};                   // m_jttyLiveEntryFramesSent
  int shownSent {0}, shownTotal {0};         // the frame count as it is to be shown
  int diddleFrames {0};
  qint64 requestId {0}, enqueueId {0};
  bool enabled {false}, isClosing {false}, armed {false}, diddling {false}, guarding {false}, feeding {false};
  bool releasing {false};                    // stopTx () has run and the PTT is not down yet
  bool sendWaiting {false};                  // Enter was pressed meanwhile: the box is sent when the PTT is down
  bool recalling {false}, monitoring {false}, lowerCase {false};
  QString lockedText, notice;
  int txFrequency {1500}, shownFrequency {1500}, txDelayMs {200};
  std::function<QString (QString const&)> expand;
  std::function<QString ()> prefixCall;      // step 2b: the Chat style's "CALL: " - the call, or nothing
  bool overPrefixed {false};                 // m_jttyOverPrefixed: this over's text already got the prefix
  QString withOverPrefix (QString const& expanded, QString const& uncommittedText, bool * added = nullptr) const;
  QTimer idleTimer, enqueueWatchdog, txWatchdog;
  QTimer audioStartWatchdog;                 // (ours) from the transmission asked of the main window to its first sample played
  Jtty::TransmitEcho echo;
  std::shared_ptr<JttyReceiveLine> echoLine;
  QDateTime echoStart;
  Jtty::TransmitHistory history;
  QFont font;
  QColor txBackground {Qt::yellow}, txForeground {Qt::black};

  QString uncommitted () const { return box ? box->toPlainText ().mid (committed) : QString {}; }
  qint64 queuedSamples () const;
  bool pendingIsOnlyFiller () const;
  void maybeCommit ();
  void maybeTopUpFiller ();
  void sendFiller ();
  bool commitPlan (bool forceFlush, int holdbackWords, bool isFinal);
  double sentFraction (qint64 request) const;
  int framesDone (qint64 request) const;
  int countFrames (QString const& prepared) const;
  void updateFrames ();
  void applyFormatting ();
  void execute (qint64 request, QString message, bool isFinal);
  void enqueueSegments (qint64 request, QVector<Jtty::TransmitSegment> segments);
  void feed ();
  void executeTones (qint64 request, QString const& message, int const tones[], int nsym, int frequency);
  void completeEnqueue (qint64 request, TxAudioQueueProgress progress, bool newSession);
  void updateDisplay (qint64 servedSamples);
  void clearSentText ();
  void endEcho ();
  void interrupt ();
  void finishDrain (JttyTxLifecycle::Drain const& drain);
  void rejectPending (Reject reason);
  void startWatchdog (int ms) { if (ms > 0) txWatchdog.start (ms); }
  void textCompleted (qint64 request);
  void textRejected (qint64 request, Reject reason);
  // (not at the program's close: the window stops the audio itself there, and has no stopTx () left to run)
  void stop (Stop why) { if (!isClosing) Q_EMIT self->stopWanted (int (why)); }
};

qint64 JttyTransmit::samplesPerFrame () { return kSamplesPerFrame; }
int JttyTransmit::maxDiddleFrames () { return kMaxDiddleFrames; }
int JttyTransmit::idleFlushMs () { return kAutoAdvanceIdleMs; }
QString JttyTransmit::diddleText () { return Jtty::jttyFillerText; }
int JttyTransmit::audioStartAllowanceMs () { return kAudioStartAllowanceMs; }

JttyTransmit::JttyTransmit (QPlainTextEdit * box, QTextEdit * pane, TxAudioQueue const * queue, QObject * parent)
  : QObject {parent}
  , m_ {new impl {this, box, pane, queue}}
{
  m_->idleTimer.setSingleShot (true);
  m_->enqueueWatchdog.setSingleShot (true);
  m_->txWatchdog.setSingleShot (true);
  m_->audioStartWatchdog.setSingleShot (true);
  connect (&m_->audioStartWatchdog, &QTimer::timeout, this, &JttyTransmit::audioStartTimedOut);
  connect (&m_->idleTimer, &QTimer::timeout, this, &JttyTransmit::idleFlush);
  connect (&m_->enqueueWatchdog, &QTimer::timeout, this, &JttyTransmit::enqueueTimedOut);
  connect (&m_->txWatchdog, &QTimer::timeout, this, &JttyTransmit::watchdogFired);
  if (box) connect (box, &QPlainTextEdit::textChanged, this, &JttyTransmit::boxChanged);
}

JttyTransmit::~JttyTransmit () { delete m_; }

void JttyTransmit::setEnabled (bool on)
{
  m_->enabled = on;
  if (!on) {
    // the mode is left: nothing of it stays switched on for the next time (a stale "on" made the next F9 an "off")
    m_->armed = false;
    m_->sendWaiting = false;
    m_->idleTimer.stop ();
  }
  m_->updateFrames ();
}
void JttyTransmit::setLowerCase (bool on) { m_->lowerCase = on; }
void JttyTransmit::setTxFrequency (int audioHz) { m_->txFrequency = audioHz; }
void JttyTransmit::setShownFrequency (int hz) { m_->shownFrequency = hz; }
void JttyTransmit::setTxDelayMs (int ms) { m_->txDelayMs = ms; }
void JttyTransmit::setEchoStyle (QFont const& font, QColor const& background, QColor const& foreground)
{
  m_->font = font; m_->txBackground = background; m_->txForeground = foreground;
}
void JttyTransmit::setMonitoring (bool on) { if (on != m_->monitoring) { m_->monitoring = on; Q_EMIT changed (); } }
void JttyTransmit::setExpander (std::function<QString (QString const&)> expand) { m_->expand = std::move (expand); }
void JttyTransmit::setOverPrefix (std::function<QString ()> call) { m_->prefixCall = std::move (call); }
QString JttyTransmit::uncommittedText () const { return m_->uncommitted (); }

// Chat: the first text of an over gets "MYCALL: " in front unless all that is
// typed so far (uncommitted) already names the station. "First text of the
// over" is that nothing of the box is committed or pending and no slice has
// been prefixed yet (overPrefixed, cleared by PTT on and by clearing the
// box); whether the transmitter is already keyed with diddle does not matter.
// The flag only counts while PTT is armed: Enter/Send while not armed is an
// over of its own. The one place that decides, used by the commit and by the
// frame estimate so the two cannot drift apart. (WSJT-X's withJttyOverPrefix ();
// "the prefix is on in the Chat style" is the caller's: it gives no call otherwise.)
QString JttyTransmit::impl::withOverPrefix (QString const& expanded, QString const& uncommittedText, bool * added) const
{
  if (added) *added = false;
  QString const call {prefixCall ? prefixCall () : QString {}};
  if (call.isEmpty ()) return expanded;
  if (Jtty::overPrefixDue (true, true, committed, spans.isEmpty (), overPrefixed, armed,
                           Jtty::textHasCall (expand ? expand (uncommittedText) : uncommittedText, call))) {
    auto const prefixed = Jtty::withMyCallPrefix (expanded, call);
    if (added) *added = prefixed != expanded;
    return prefixed;
  }
  return expanded;
}

bool JttyTransmit::armed () const { return m_->armed; }
bool JttyTransmit::active () const { return m_->lifecycle.active (); }
TxAudioQueueEpoch JttyTransmit::epoch () const { return m_->lifecycle.epoch (); }
QString JttyTransmit::notice () const { return m_->notice; }
QString JttyTransmit::pendingText () const { return m_->queue.pendingText (m_->progress.served_samples); }
int JttyTransmit::segmentsLeft () const { return m_->queue.remainingSegments (m_->progress.served_samples); }
int JttyTransmit::framesSent () const { return m_->shownSent; }
int JttyTransmit::framesTotal () const { return m_->shownTotal; }
int JttyTransmit::committedLength () const { return m_->committed; }

// WSJT-X's updateJttyPttStateLabel (), the state without the label
JttyTransmit::Lamp JttyTransmit::lamp () const
{
  if (!m_->enabled) return LampOff;
  if (m_->armed) return m_->diddling ? LampDiddle : LampTx;
  // PTT is off (or a one-shot send) and queued text is still going out.
  if (m_->lifecycle.active ()) return LampTxToRx;
  return m_->monitoring ? LampRx : LampOff;
}

// The one PTT control. Off stops gracefully; Esc aborts.
// finalOver: this call both opens and closes the over, so the text committed
// here carries EOM. Nothing is left for a following PTT-off to mark final.
// (WSJT-X's setJttyPttEnabled ())
void JttyTransmit::setPtt (bool on, bool finalOver)
{
  if (!m_->enabled || m_->isClosing || on == m_->armed) return;

  /* (ours) stopTx () has run and the PTT is not down yet: nothing can be queued now - WSJT-X refuses the piece and
     leaves the transmitter "on" with nothing behind it. Here what is asked for waits, and begins when the PTT is
     down (released ()). */
  if (m_->releasing) {
    /* (step 2b) turned on and off again meanwhile - F9 twice, a macro that keys and ends its over, F9 and then
       Enter: what stands in the box is sent once when the PTT is down, as turning the transmitter off sends it */
    if (!on) m_->sendWaiting = true;
    /* (the review of step 2b) turned on: a new over, as below - it may get the MyCall prefix, whatever the over
       before it had (an over sent with Enter, and F9 behind it before the PTT was down, went out with none) */
    if (on) m_->overPrefixed = false;
    m_->armed = on;
    Q_EMIT changed ();
    return;
  }

  if (on) {
    m_->armed = true;
    m_->overPrefixed = false;   // a new over: it may get the MyCall prefix
    m_->diddling = false;   // stale from the previous session's last filler
    m_->diddleFrames = 0;
    // Nothing committable (empty box or half-typed word): key with diddle.
    if (!m_->commitPlan (/*forceFlush=*/false, /*holdbackWords=*/0, /*isFinal=*/finalOver)) {
      m_->sendFiller ();
    }
  } else {
    // Disarm first so finishDrain stops topping up with filler.
    m_->armed = false;
    m_->idleTimer.stop ();
    m_->commitPlan (/*forceFlush=*/true, /*holdbackWords=*/0, /*isFinal=*/true);
    // Only filler left: nothing to be graceful about, so stop now.
    if (m_->pendingIsOnlyFiller ()) m_->stop (Cancelled);
  }
  Q_EMIT changed ();
}

// Commits the next slice once the backlog falls below one frame. (maybeCommitJttyLiveEntry ())
void JttyTransmit::impl::maybeCommit ()
{
  if (!enabled || !armed || guarding) return;
  if (uncommitted ().trimmed ().isEmpty ()) return;
  if (!Jtty::shouldCommitForQueueDepth (queuedSamples ())) return;
  commitPlan (/*forceFlush=*/false, /*holdbackWords=*/0, /*isFinal=*/false);
}

// Filler owns no live-entry span, so cancelling it can't unlock committed text. (jttyPendingIsOnlyFiller ())
bool JttyTransmit::impl::pendingIsOnlyFiller () const
{
  // Text that has played but not yet completed still owns a span; aborting now
  // would reject it and un-commit text that was actually sent.
  if (!spans.isEmpty ()) return false;
  for (auto const& request : queue.requests ()) {
    for (auto const& segment : request.segments) {
      if (segment.endSample && segment.endSample <= progress.served_samples) continue;
      if (!Jtty::isJttyFillerText (segment.text)) return false;
    }
  }
  return true;
}

// Queues the next diddle before the current one drains; waiting for the drain
// callback leaves the backend dry for the enqueue round trip, gapping the tone. (maybeTopUpJttyFiller ())
void JttyTransmit::impl::maybeTopUpFiller ()
{
  if (!enabled || !armed) return;
  if (!lifecycle.active ()) return;
  // More than the playing segment left: text or an earlier top-up is waiting.
  if (queue.remainingSegments (progress.served_samples) > 1) return;
  if (queuedSamples () > kFillerLeadSamples) return;
  if (diddleFrames >= kMaxDiddleFrames) {
    Q_EMIT self->status (JttyTransmit::tr ("PTT dropped: JTTY was sending diddle with nothing "
                                          "to transmit. Press F9 to go back on the air."));
    self->setPtt (false);
    return;
  }
  sendFiller ();
}

// Backlog still to play; prefers the queue's own figure. (jttyQueuedSamples ())
qint64 JttyTransmit::impl::queuedSamples () const
{
  if (lifecycle.active () && audio) return audio->progress ().queued_samples;
  return progress.queued_samples;
}

// The box has changed: an edit that reached into the locked part is undone (guardJttyLiveEntryLock ()); then,
// commit now if the queue is low, else restart the trailing-word pause timer (autoAdvanceJttyLiveEntry ()).
void JttyTransmit::boxChanged ()
{
  if (!m_->box) return;
  if (!m_->guarding && m_->enabled && m_->committed > 0
      && m_->box->toPlainText ().left (m_->committed) != m_->lockedText) {
    m_->guarding = true;
    m_->box->undo ();
    m_->guarding = false;
  }
  if (!m_->recalling) m_->history.endRecall ();
  if (m_->enabled && m_->armed && !m_->guarding) {
    if (m_->uncommitted ().trimmed ().isEmpty ()) {
      m_->idleTimer.stop ();
    } else {
      m_->maybeCommit ();
      m_->idleTimer.start (kAutoAdvanceIdleMs);
    }
  }
  if (!m_->guarding) m_->updateFrames ();
}

// A pause means no keystroke is coming to finish the trailing word. (idleFlushJttyLiveEntry ())
void JttyTransmit::idleFlush ()
{
  if (!m_->enabled || !m_->armed || m_->guarding) return;
  m_->commitPlan (/*forceFlush=*/true, /*holdbackWords=*/0, /*isFinal=*/false);
}

// Enter, or the Send button (commitJttyLiveEntry ())
void JttyTransmit::send ()
{
  if (!m_->enabled || m_->isClosing) return;
  if (!m_->armed) {
    /* (ours, as setPtt ()'s) the PTT of the transmission before is still on its way down: nothing can be queued
       now - the box was handed over, refused and opened again without a word. It is sent when the PTT is down
       (released ()), as WSJT-X feeds what waits from its stopTx2 (). */
    if (m_->releasing) {
      m_->sendWaiting = true;
      Q_EMIT changed ();
      return;
    }
    // Nothing streaming: send the box once.
    m_->idleTimer.stop ();
    m_->commitPlan (/*forceFlush=*/true, /*holdbackWords=*/0, /*isFinal=*/true);
    return;
  }
  setPtt (false);
}

void JttyTransmit::impl::sendFiller ()      // sendJttyFillerPadding ()
{
  qint64 const request = ++requestId;
  ++diddleFrames;
  execute (request, Jtty::jttyFillerText, /*isFinal=*/false);
}

// commitJttyLiveEntryPlan ()
bool JttyTransmit::impl::commitPlan (bool forceFlush, int holdbackWords, bool isFinal)
{
  if (!box) return false;
  auto const plan = Jtty::planIncrementalCommit (uncommitted (), forceFlush, holdbackWords);
  if (plan.text.trimmed ().isEmpty ()) return false;

  QString expanded = expand ? expand (plan.text) : plan.text;
  bool prefixAdded = false;
  expanded = withOverPrefix (expanded, uncommitted (), &prefixAdded);
  if (prefixAdded) overPrefixed = true;
  if (lowerCase) expanded = expanded.toLower ();
  expanded = Jtty::prepareTransmitText (expanded).text;

  guarding = true;
  QTextCursor replace (box->document ());
  replace.setPosition (committed);
  replace.setPosition (committed + plan.length, QTextCursor::KeepAnchor);
  replace.insertText (expanded);
  qint64 const request = ++requestId;
  diddleFrames = 0;   // real text: the unbroken diddle run ends here
  spans.append ({request, committed, committed + int (expanded.size ()), 0});
  committed += expanded.size ();
  applyFormatting ();
  guarding = false;

  execute (request, expanded, isFinal);

  for (auto& span : spans) {
    if (span.requestId != request) continue;
    for (auto const& queued : queue.requests ()) {
      if (queued.id != request) continue;
      for (auto const& segment : queued.segments) {
        span.totalFrames += segment.tones.size () / 59;
      }
      break;
    }
    break;
  }
  updateFrames ();
  return true;
}

// Esc: clears the whole box, cancelling Tx. (clearJttyLiveEntry ())
void JttyTransmit::escape ()
{
  if (!m_->enabled) return;
  m_->idleTimer.stop ();
  if (m_->lifecycle.active () || !m_->queue.empty ()) {
    m_->stop (Cancelled);      // the main window's stopTx () comes back through stopped ()
  }
  m_->spans.clear ();
  m_->committed = 0;
  m_->spansFramesSent = 0;
  m_->armed = false;
  m_->sendWaiting = false;
  m_->overPrefixed = false;
  m_->diddling = false;
  m_->lockedText.clear ();
  if (m_->box) {
    m_->guarding = true;
    m_->box->clear ();
    m_->box->setCurrentCharFormat (QTextCharFormat {});
    m_->guarding = false;
  }
  m_->updateFrames ();
  Q_EMIT changed ();
}

// Inserts text at the cursor like ordinary typing, redirecting to the end first if the cursor (or its selection)
// reaches into the locked prefix. (insertJttyLiveEntryText ())
void JttyTransmit::insert (QString const& text)
{
  if (!m_->enabled || !m_->box) return;
  QTextCursor cursor = m_->box->textCursor ();
  if (qMin (cursor.position (), cursor.anchor ()) < m_->committed) {
    cursor.movePosition (QTextCursor::End);
  }
  cursor.insertText (text);
  m_->box->setTextCursor (cursor);
}

// A macro's text: at the end of the box, wherever the cursor is. (appendJttyTxBoxText ())
void JttyTransmit::append (QString const& text)
{
  if (!m_->enabled || !m_->box) return;
  QTextCursor cursor = m_->box->textCursor ();
  cursor.movePosition (QTextCursor::End);
  cursor.insertText (text, QTextCharFormat {});
  m_->box->setTextCursor (cursor);
  m_->box->ensureCursorVisible ();
}

// Only unsent text can be deleted; the committed prefix is locked. (backspaceJttyTxBox ())
void JttyTransmit::backspace ()
{
  if (!m_->enabled || !m_->box) return;
  if (m_->box->document ()->characterCount () - 1 <= m_->committed) return;
  QTextCursor cursor = m_->box->textCursor ();
  cursor.movePosition (QTextCursor::End);
  cursor.deletePreviousChar ();
  m_->box->setTextCursor (cursor);
}

// Fraction (0..1) of a pending commit that should show as sent, stepping one JTTY frame at a time using the
// packer's own frame boundaries (segment.frameCharStarts). (jttyRequestSentFraction ())
double JttyTransmit::impl::sentFraction (qint64 request) const
{
  for (auto const& queued : queue.requests ()) {
    if (queued.id != request) continue;
    int totalChars = 0;
    double doneChars = 0.0;
    for (auto const& segment : queued.segments) {
      int const chars = segment.text.size ();
      totalChars += chars;
      int const nframes = segment.tones.size () / 59;
      if (nframes <= 0 || chars <= 0 || !segment.endSample) continue;
      if (progress.served_samples >= segment.endSample) {
        doneChars += chars;
        continue;
      }
      qint64 const startSample = segment.endSample - segment.sampleCount ();
      qint64 const elapsed = progress.served_samples - startSample;
      if (elapsed <= 0) continue;
      int const done = int (qMin (qint64 (nframes), elapsed / kSamplesPerFrame));
      if (done <= 0) continue;
      if (segment.frameCharStarts.size () == nframes) {
        doneChars += done < nframes ? segment.frameCharStarts.at (done) : chars;
      } else {
        doneChars += chars * (double (done) / nframes);
      }
    }
    return totalChars > 0 ? doneChars / totalChars : 0.0;
  }
  return 0.0;
}

// Same elapsed-sample accounting, as a frame count. (jttyRequestFramesDone ())
int JttyTransmit::impl::framesDone (qint64 request) const
{
  for (auto const& queued : queue.requests ()) {
    if (queued.id != request) continue;
    int done = 0;
    for (auto const& segment : queued.segments) {
      int const nframes = segment.tones.size () / 59;
      if (nframes <= 0 || !segment.endSample) continue;
      if (progress.served_samples >= segment.endSample) {
        done += nframes;
        continue;
      }
      qint64 const startSample = segment.endSample - segment.sampleCount ();
      qint64 const elapsed = progress.served_samples - startSample;
      if (elapsed <= 0) continue;
      done += int (qMin (qint64 (nframes), elapsed / kSamplesPerFrame));
    }
    return done;
  }
  return 0;
}

// Dry-run of execute ()'s segmentation, without enqueuing, to preview an uncommitted message's frame count.
// (countJttyTransmitFrames ())
int JttyTransmit::impl::countFrames (QString const& prepared) const
{
  auto const encoded = Jtty::encodeTransmitText (prepared, Jtty::NativeExchangeProfile::None, true);
  if (encoded.status != Jtty::TransmitTextStatus::Encoded) return 0;
  int total = 0;
  for (auto const& segment : encoded.segments) {
    total += segment.transmit.tones.size () / Jtty::transmitFrameSymbols;
  }
  return total;
}

// The frame count as it is to be shown: drained history plus pending commits' exact/live-progress totals, plus a
// dry-run estimate for the uncommitted tail. (updateJttyLiveEntryFrameLabel ())
void JttyTransmit::impl::updateFrames ()
{
  int sent = 0, total = 0;
  if (enabled) {
    sent = spansFramesSent;
    int committedFrames = spansFramesSent;
    for (auto const& span : spans) {
      committedFrames += span.totalFrames;
      sent += framesDone (span.requestId);
    }
    int uncommittedFrames = 0;
    QString const tail = uncommitted ();
    if (!tail.trimmed ().isEmpty ()) {
      QString probe = expand ? expand (tail) : tail;
      probe = withOverPrefix (probe, tail);
      if (lowerCase) probe = probe.toLower ();
      probe = Jtty::prepareTransmitText (probe).text;
      uncommittedFrames = countFrames (probe);
    }
    total = committedFrames + uncommittedFrames;
  }
  if (sent != shownSent || total != shownTotal) {
    shownSent = sent; shownTotal = total;
    Q_EMIT self->changed ();
  }
}

// applyJttyLiveEntryFormatting ()
void JttyTransmit::impl::applyFormatting ()
{
  if (!box) return;
  auto * document = box->document ();
  QTextCursor all (document);
  all.select (QTextCursor::Document);
  all.setCharFormat (QTextCharFormat {});

  // "Sent" uses the same Tx colours as an echoed Tx line in the Rx Frequency window, distinct from plain-grey "queued."
  QTextCharFormat sentFormat;
  sentFormat.setBackground (txBackground);
  sentFormat.setForeground (txForeground);
  QTextCharFormat queuedFormat;
  queuedFormat.setForeground (QColor (Qt::gray));

  auto paintSent = [&] (int from, int to) {
    if (to <= from) return;
    QTextCursor cursor (document);
    cursor.setPosition (from);
    cursor.setPosition (to, QTextCursor::KeepAnchor);
    cursor.setCharFormat (sentFormat);
  };

  int paintedTo = 0;
  for (auto const& span : spans) {
    paintSent (paintedTo, span.start);
    double const fraction = sentFraction (span.requestId);
    int const split = span.start + qBound (0, qRound ((span.end - span.start) * fraction), span.end - span.start);
    paintSent (span.start, split);
    if (span.end > split) {
      QTextCursor queued (document);
      queued.setPosition (split);
      queued.setPosition (span.end, QTextCursor::KeepAnchor);
      queued.setCharFormat (queuedFormat);
    }
    paintedTo = span.end;
  }
  paintSent (paintedTo, committed);

  lockedText = box->toPlainText ().left (committed);
  box->setCurrentCharFormat (QTextCharFormat {});
}

// execute_jtty_tx ()
void JttyTransmit::impl::execute (qint64 request, QString message, bool isFinal)
{
  if (lowerCase) message = message.toLower ();
  auto encoded = Jtty::encodeTransmitText (message, Jtty::NativeExchangeProfile::None, isFinal);
  switch (encoded.status) {
  case Jtty::TransmitTextStatus::Empty:
    textRejected (request, Empty);
    return;
  case Jtty::TransmitTextStatus::EncodingFailed:
    Q_EMIT self->status (JttyTransmit::tr ("JTTY text not sent: a line does not fit in one message once encoded; shorten it and send again"));
    textRejected (request, EncodingFailed);
    return;
  case Jtty::TransmitTextStatus::Encoded:
    break;
  }

  QVector<Jtty::TransmitSegment> segments;
  segments.reserve (encoded.segments.size ());
  for (auto& segment : encoded.segments) {
    segment.transmit.frequency = shownFrequency;
    segments.append (std::move (segment.transmit));
  }
  notice = encoded.substituted
    ? JttyTransmit::tr ("Unsupported characters were replaced.")
    : QString {};
  enqueueSegments (request, std::move (segments));
}

// enqueueJttySegments ()
void JttyTransmit::impl::enqueueSegments (qint64 request, QVector<Jtty::TransmitSegment> segments)
{
  if (!enabled || isClosing || releasing || segments.isEmpty ()) {
    textRejected (request, NotAvailable);
    return;
  }
  queue.append (request, std::move (segments));
  Q_EMIT self->changed ();
  feed ();
}

// One segment at a time goes to the audio thread, the next when the queue has taken the one before.
// (feedJttyTransmitQueue ())
void JttyTransmit::impl::feed ()
{
  if (feeding || isClosing || !enabled || releasing || lifecycle.hasPending ()) return;
  auto const next = queue.nextSegment ();
  if (!next) return;

  auto current = progress;
  if (lifecycle.active () && audio) current = audio->progress ();
  if (lifecycle.active ()
      && (current.epoch != lifecycle.epoch ()
          || current.queued_samples + next->sampleCount () > TxAudioQueue::defaultCapacity ())) return;
  if (next->sampleCount () > TxAudioQueue::defaultCapacity ()) {
    auto const cancelled = queue.cancel ();
    for (auto id : cancelled) {
      textRejected (id, QueueFull);
    }
    notice = JttyTransmit::tr ("A JTTY segment exceeds the audio queue capacity.");
    Q_EMIT self->changed ();
    return;
  }

  feeding = true;
  executeTones (queue.nextRequestId (), next->text, next->tones.constData (), next->tones.size (), next->frequency);
  feeding = false;
}

// execute_jtty_tones ()
void JttyTransmit::impl::executeTones (qint64 request, QString const& message, int const tones[], int nsym, int /* frequency */)
{
  if (releasing) {
    textRejected (request, NotAvailable);
    return;
  }
  auto const samples = Jtty::renderTransmitTones (tones, nsym, 48000, float (txFrequency));
  if (samples.isEmpty ()) {
    textRejected (request, EncodingFailed);
    return;
  }
  if (samples.size () > TxAudioQueue::defaultCapacity ()) {
    textRejected (request, QueueFull);
    return;
  }

  bool const newSession = !lifecycle.active ();
  if (newSession) {
    auto const epoch = lifecycle.begin (JttyTxLifecycle::Backend::Local);
    if (!epoch.isValid ()) {
      textRejected (request, NotAvailable);
      return;
    }
    Q_EMIT self->clearStream (epoch);
    progress = TxAudioQueueProgress {};
    progress.epoch = epoch;
    endEcho ();
  }

  QByteArray bytes (reinterpret_cast<char const *> (samples.constData ()), samples.size () * int (sizeof (qint16)));
  auto const epoch = lifecycle.epoch ();
  qint64 const enqueue = ++enqueueId;
  bool const firstPending = !lifecycle.hasPending ();
  if (!lifecycle.addPending (enqueue, request)) {
    textRejected (request, Aborted);
    return;
  }
  pendingMessages.append (PendingMessage {epoch, enqueue, request, qint64 (samples.size ()), message, newSession});
  txWatchdog.stop ();
  if (firstPending) {
    enqueueWatchdog.start (int (lifecycle.preacceptanceTimeout ().count ()));
  }
  Q_EMIT self->enqueue (bytes, epoch, enqueue);
}

// completeJttyTxEnqueue ()
void JttyTransmit::impl::completeEnqueue (qint64 request, TxAudioQueueProgress accepted, bool newSession)
{
  bool const firstSegment = queue.commitNext (accepted.total_samples);
  progress = accepted;
  updateDisplay (accepted.served_samples);
  Q_EMIT self->changed ();
  if (firstSegment) {
    Q_EMIT self->accepted (request);
  }

  // Fault-detector watchdog: generous margin over all audio still to play (the
  // whole queued session, not just this message). The happy path completes via
  // the backend drain signal well before this fires.
  if (!lifecycle.hasPending ()) {
    startWatchdog (int (accepted.queued_samples / 48) + txDelayMs + 10000);
  }

  // Only a new session starts transmit; a message appended to an already-active
  // session chains gaplessly via the enqueue above.
  if (newSession) {
    /* (ours) the audio's start is watched from here - BEFORE the main window is asked: it may refuse within the
       call, and its stopped () ends the watch. Begun behind the call, the watch of a refused transmission would
       be left running, and would end the next one if it fell due before that one's first answer from the queue. */
    audioStartWatchdog.start (qMax (0, txDelayMs) + kAudioStartAllowanceMs);
    Q_EMIT self->transmitWanted ();
  }
  feed ();
}

// onJttyBackendProgress ()
void JttyTransmit::progress (TxAudioQueueProgress progress)
{
  if (!m_->lifecycle.active ()
      || progress.epoch != m_->lifecycle.epoch ()
      || progress.served_samples < m_->progress.served_samples
      || progress.total_samples != m_->lifecycle.committedTotal ()) return;
  m_->progress = progress;
  m_->updateDisplay (progress.served_samples);
  // Release the next slice first, so text goes out instead of diddle.
  m_->maybeCommit ();
  m_->maybeTopUpFiller ();
  m_->feed ();
  if (m_->enabled && !m_->spans.isEmpty ()) {
    m_->guarding = true;
    m_->applyFormatting ();
    m_->guarding = false;
    m_->updateFrames ();
  }
  Q_EMIT changed ();
}

// updateJttyTransmitDisplay ()
void JttyTransmit::impl::updateDisplay (qint64 servedSamples)
{
  // The lamp follows what is playing; the echo, what has been sent.
  for (auto const& request : queue.requests ()) {
    for (auto const& segment : request.segments) {
      if (segment.endSample && segment.endSample > servedSamples
          && segment.endSample - segment.sampleCount () < servedSamples) {
        diddling = Jtty::isJttyFillerText (segment.text);
      }
    }
  }

  // Echoed a frame at a time, as the far end decodes it, into one growing
  // line per over; echoing ahead of the audio would show text Esc never sent.
  auto const update = echo.update (queue.requests (), servedSamples,
                                   [] (QString const& text) { return Jtty::isJttyFillerText (text); });
  for (auto const& text : update.completedSegments) {
    Q_EMIT self->said (text);
  }
  if (!update.grew || echo.isEmpty () || !pane) return;
  if (!echoLine) {
    echoLine = std::make_shared<JttyReceiveLine> ();
    echoStart = QDateTime::currentDateTimeUtc ();
  }
  JttyReceiveLine::Presentation const presentation {
    0, echo.firstRequestId (), echoStart, 0.0, echo.frequency (), echo.text (), -10, true, txBackground, txForeground};
  JttyReceiveLine::Options const options {lowerCase};
  auto const cursor = echoLine->render (*pane->document (), presentation, options, font);
  if (!cursor.isNull ()) {
    pane->setTextCursor (cursor);
    pane->ensureCursorVisible ();
  }
}

// Ctrl+Up / Ctrl+Down: replace the unsent part of the Tx box with an earlier
// over, ready to edit or send again. (recallJttyTransmission ())
void JttyTransmit::recall (int step)
{
  if (!m_->enabled || !m_->box) return;
  int const unsentFrom = m_->committed;
  QString const draft = m_->box->toPlainText ().mid (unsentFrom);
  QString text;
  if (!m_->history.recall (step, draft, &text)) return;
  m_->recalling = true;
  QTextCursor cursor = m_->box->textCursor ();
  cursor.setPosition (unsentFrom);
  cursor.movePosition (QTextCursor::End, QTextCursor::KeepAnchor);
  cursor.insertText (text, QTextCharFormat {});
  m_->box->setTextCursor (cursor);
  m_->box->ensureCursorVisible ();
  m_->recalling = false;
}

// PTT has dropped: the over is echoed in the Rx Frequency window and Ctrl+Up
// recalls it, so its text leaves the Tx box. Unsent type-ahead stays. (clearJttySentText ())
void JttyTransmit::impl::clearSentText ()
{
  if (!enabled || !box) return;
  int const cut = spans.isEmpty () ? committed : spans.constFirst ().start;
  if (cut <= 0) return;
  guarding = true;
  QTextCursor cursor (box->document ());
  cursor.setPosition (cut, QTextCursor::KeepAnchor);
  cursor.removeSelectedText ();
  for (auto& span : spans) {
    span.start -= cut;
    span.end -= cut;
  }
  committed -= cut;
  if (spans.isEmpty ()) spansFramesSent = 0;
  applyFormatting ();
  // The lock guard reverts bad edits with undo(), so the removal mustn't be undoable.
  box->document ()->clearUndoRedoStacks ();
  guarding = false;
  updateFrames ();
}

// PTT has dropped: the over is complete, and ALL.TXT gets it as one line. (endJttyTxEcho ())
void JttyTransmit::impl::endEcho ()
{
  if (!echo.isEmpty ()) {
    QString const text {echo.text ()};
    history.add (text);
    Q_EMIT self->over (text);
  }
  echo.reset ();
  echoLine.reset ();
}

// stopTx () has run. WSJT-X's stopTx (), its JTTY part: the life cycle is told, what is queued is cancelled
// (interruptJttyTx ()), the watchdogs stop.
void JttyTransmit::stopped ()
{
  /* (ours) whoever stopped it, and a start the main window refused: a watch left running would fall due in the
     next transmission - before its first answer from the queue, with nothing played yet - and end that one */
  m_->audioStartWatchdog.stop ();
  auto const stop = m_->lifecycle.beginStop ();
  if (stop) {
    m_->releasing = true;
    m_->interrupt ();
    m_->txWatchdog.stop ();
    m_->enqueueWatchdog.stop ();
    m_->lifecycle.markBackendStopRouted (*stop);
    m_->lifecycle.reset ();
    m_->pendingMessages.clear ();
  } else if (!m_->queue.empty ()) {
    auto const cancelled = m_->queue.cancel ();
    for (auto request : cancelled) {
      m_->textRejected (request, Aborted);
    }
    m_->notice = tr ("JTTY transmission cancelled; some text may already have transmitted.");
  }
  m_->armed = false;
  m_->sendWaiting = false;
  m_->idleTimer.stop ();
  m_->diddling = false;
  m_->releasing = true;      // until the PTT is down, whoever stopped it
  Q_EMIT changed ();
}

// the PTT is down: the next transmission may begin
void JttyTransmit::released ()
{
  if (!m_->releasing) return;
  m_->releasing = false;
  bool const send {m_->sendWaiting};
  m_->sendWaiting = false;
  if (m_->armed && m_->enabled && !m_->isClosing && !m_->lifecycle.active ()) {
    // turned on while the PTT was on its way down: it begins now, as setPtt (true) begins it
    m_->diddling = false;
    m_->diddleFrames = 0;
    if (!m_->commitPlan (/*forceFlush=*/false, /*holdbackWords=*/0, /*isFinal=*/false)) {
      m_->sendFiller ();
    }
  } else if (send && m_->enabled && !m_->isClosing && !m_->lifecycle.active ()) {
    // Enter was pressed meanwhile: the box is sent once, as send () sends it
    m_->idleTimer.stop ();
    m_->commitPlan (/*forceFlush=*/true, /*holdbackWords=*/0, /*isFinal=*/true);
  }
  Q_EMIT changed ();
}

// Halt Tx while nothing is being transmitted: a transmitter turned on, or a box sent, behind an over's end waits
// for the PTT to come down - and is dropped (the review of step 2a: nothing told the object, and it transmitted)
void JttyTransmit::cancelWaiting ()
{
  if (!m_->releasing || !(m_->armed || m_->sendWaiting)) return;
  m_->armed = false;
  m_->sendWaiting = false;
  Q_EMIT changed ();
}

void JttyTransmit::closing ()
{
  m_->isClosing = true;
  m_->idleTimer.stop ();
  m_->enqueueWatchdog.stop ();   // (the review) nor does a watchdog of a transmission cut by the close fire behind it
  m_->txWatchdog.stop ();
  m_->audioStartWatchdog.stop ();
}

// interruptJttyTx ()
void JttyTransmit::impl::interrupt ()
{
  // Cleared before the early return: PTT can be on with nothing committed.
  armed = false;
  idleTimer.stop ();

  auto const stop = lifecycle.stopContext ();
  if (!stop) {
    return;
  }

  auto const served = audio ? audio->progress ().served_samples : progress.served_samples;
  updateDisplay (served);
  // Noted while the queue still holds its segments; cancel() empties it below.
  requestsOnAir = queue.requestsOnAir (served);
  endEcho ();
  rejectPending (Aborted);
  auto const cancelled = queue.cancel ();
  for (auto request : cancelled) {
    bool const awaitingBackend = std::any_of (
      pendingMessages.cbegin (), pendingMessages.cend (),
      [request] (PendingMessage const& pending) {
        return pending.requestId == request;
      });
    if (!awaitingBackend) {
      textRejected (request, Aborted);
    }
  }
  requestsOnAir.clear ();
  notice = JttyTransmit::tr ("JTTY transmission cancelled; some text may already have transmitted.");
  lifecycle.failAll ();
  pendingMessages.clear ();
  enqueueWatchdog.stop ();
  auto const resetEpoch = TxAudioQueueEpoch {stop->epoch.value () + 1};
  Q_EMIT self->clearStream (resetEpoch);
}

// onJttyBackendDrained ()
void JttyTransmit::drained (TxAudioQueueDrainState drain)
{
  m_->feed ();
  if (m_->lifecycle.hasPending () || m_->queue.hasUncommitted ()) return;
  auto const ready = m_->lifecycle.observeDrain (drain.epoch, drain.total_at_drain);
  if (ready) m_->finishDrain (*ready);
}

// finishJttyDrain ()
void JttyTransmit::impl::finishDrain (JttyTxLifecycle::Drain const& drain)
{
  updateDisplay (drain.total);
  auto const done = queue.complete (drain.total);
  for (auto request : done) {
    textCompleted (request);
  }
  if (!queue.empty ()) {
    feed ();
    Q_EMIT self->changed ();
    return;
  }
  // Still armed: top up with more filler instead of dropping PTT, keeping the same transmission going rather than
  // ending it and re-keying whenever real content arrives.
  if (enabled && armed) {
    // Typed text beats diddle when the queue is empty.
    maybeCommit ();
    if (!queue.empty ()) {
      feed ();
    } else {
      sendFiller ();
    }
    Q_EMIT self->changed ();
    return;
  }
  endEcho ();
  clearSentText ();
  stop (Finished);
  // behind stopTx (), as WSJT-X has it: its interrupt writes "cancelled" over what stood there (the review of step 2a)
  notice = JttyTransmit::tr ("JTTY transmission complete.");
  Q_EMIT self->changed ();
}

// onJttyBackendEnqueueAccepted ()
void JttyTransmit::enqueueAccepted (qint64 enqueueId, qint64 sampleCount, TxAudioQueueProgress progress)
{
  Q_UNUSED (sampleCount);
  for (int i = 0; i < m_->pendingMessages.size (); ++i) {
    auto const pending = m_->pendingMessages.at (i);
    if (pending.epoch != progress.epoch || pending.enqueueId != enqueueId) {
      continue;
    }

    auto const previousTotal = m_->lifecycle.committedTotal ();
    auto const resolved = m_->lifecycle.accept (progress.epoch, enqueueId, progress);
    if (!resolved.pending) return;
    m_->pendingMessages.remove (i);
    if (!m_->lifecycle.hasPending ()) m_->enqueueWatchdog.stop ();
    bool const startsSession = pending.newSession || previousTotal <= 0;
    m_->completeEnqueue (pending.requestId, progress, startsSession);
    if (resolved.drain) m_->finishDrain (*resolved.drain);
    return;
  }
}

// onJttyBackendEnqueueFailed ()
void JttyTransmit::enqueueFailed (TxAudioQueueEpoch epoch, qint64 enqueueId, TxAudioQueueEnqueueFailure failure)
{
  for (int i = 0; i < m_->pendingMessages.size (); ++i) {
    auto const pending = m_->pendingMessages.at (i);
    if (pending.epoch != epoch || pending.enqueueId != enqueueId) {
      continue;
    }
    auto const resolved = m_->lifecycle.fail (epoch, enqueueId);
    if (!resolved.pending) return;
    m_->pendingMessages.remove (i);
    if (!m_->lifecycle.hasPending ()) m_->enqueueWatchdog.stop ();
    Reject reason {BackendRejected};
    switch (failure) {
    case TxAudioQueueEnqueueFailure::Capacity:
      reason = QueueFull;
      break;
    case TxAudioQueueEnqueueFailure::BackendUnavailable:
      reason = NotAvailable;
      break;
    case TxAudioQueueEnqueueFailure::StaleEpoch:
      reason = Aborted;
      break;
    case TxAudioQueueEnqueueFailure::None:
      break;
    }
    m_->textRejected (pending.requestId, reason);
    auto const cancelled = m_->queue.cancel ();
    for (auto request : cancelled) {
      if (request != pending.requestId) {
        m_->textRejected (request, Aborted);
      }
    }
    m_->notice = tr ("The audio backend rejected a JTTY segment.");
    Q_EMIT changed ();
    if (resolved.drain) {
      m_->finishDrain (*resolved.drain);
    } else if (!m_->lifecycle.hasPending () && m_->lifecycle.committedTotal () <= 0) {
      m_->stop (Failed);
    } else if (!m_->lifecycle.hasPending ()) {
      auto current = m_->lifecycle.progress ();
      if (m_->audio) current = m_->audio->progress ();
      m_->startWatchdog (int (current.queued_samples / 48) + m_->txDelayMs + 10000);
    }
    return;
  }
}

void JttyTransmit::impl::rejectPending (Reject reason)      // rejectPendingJttyMessages ()
{
  for (auto const& pending : pendingMessages) {
    textRejected (pending.requestId, reason);
  }
}

// handleJttyEnqueueTimeout ()
void JttyTransmit::enqueueTimedOut ()
{
  if (!m_->lifecycle.hasPending ()) return;

  QVector<qint64> timedOut;
  for (auto const& pending : m_->pendingMessages) {
    if (!timedOut.contains (pending.requestId)) {
      timedOut.append (pending.requestId);
    }
  }
  m_->rejectPending (BackendTimedOut);
  auto const cancelled = m_->queue.cancel ();
  for (auto request : cancelled) {
    if (!timedOut.contains (request)) {
      m_->textRejected (request, Aborted);
    }
  }
  m_->notice = tr ("The JTTY audio backend timed out.");
  m_->lifecycle.failAll ();
  m_->pendingMessages.clear ();
  m_->stop (TimedOut);
}

// handleJttyTxWatchdog ()
void JttyTransmit::watchdogFired ()
{
  if (!m_->lifecycle.active ()) {
    return;
  }
  m_->stop (TimedOut);
}

/* (ours, 2026-12-12; JTTY_PLAN.md 8f, open point 3 - the operator: "please do as recommended") The main window was
   asked for a transmission - the rig is keyed - and the Tx delay and five seconds later not one sample of it has
   been played: the PTT's answer never came, or the sound output did not start. The transmission is ended, with a
   word in the status bar and in the PTT button's tool tip, instead of a keyed rig and silence until the fault
   watchdog (twelve seconds for a frame, seventy for a box of a minute). An audio that began late - a sample
   played by then - is none of this watch's: the transmission goes on. */
void JttyTransmit::audioStartTimedOut ()
{
  if (!m_->lifecycle.active ()) return;
  // the queue's own figure, as interrupt () asks it: what the stream's timer last told may be 25 ms old
  auto const served = m_->audio ? m_->audio->progress ().served_samples : m_->progress.served_samples;
  if (served > 0) return;
  m_->stop (NotStarted);
  // behind stopTx (), whose interrupt writes "cancelled" over what stands there (as finishDrain () has its word)
  m_->notice = tr ("PTT dropped: the audio of the JTTY transmission did not start.");
  Q_EMIT status (m_->notice);
  Q_EMIT changed ();
}

// a request's text has gone out whole: its span leaves the list (the window's jttyTextCompleted handler)
void JttyTransmit::impl::textCompleted (qint64 request)
{
  for (int i = 0; i < spans.size (); ++i) {
    if (spans[i].requestId == request) {
      spansFramesSent += spans[i].totalFrames;
      spans.remove (i);
      guarding = true;
      applyFormatting ();
      guarding = false;
      updateFrames ();
      break;
    }
  }
  Q_EMIT self->completed (request);
}

// a request was not sent (the window's jttyTextRejected handler)
void JttyTransmit::impl::textRejected (qint64 request, Reject reason)
{
  for (int i = 0; i < spans.size (); ++i) {
    if (spans[i].requestId != request) continue;
    auto const entry = spans[i];
    bool const heardOnAir = requestsOnAir.contains (request);
    spans.remove (i);
    // Audio already played: leave it committed, or the next over repeats it.
    if (heardOnAir) break;
    // Only the most recently committed span can be cleanly reopened for editing.
    if (entry.end == committed) {
      guarding = true;
      committed = entry.start;
      applyFormatting ();
      guarding = false;
    }
    break;
  }
  Q_EMIT self->rejected (request, int (reason));
}
