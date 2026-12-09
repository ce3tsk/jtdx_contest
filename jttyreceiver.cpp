// CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the JTTY receiver's thread object - jttyreceiver.h has the story.
// Built as gnu++17 (the library wsjt_jtty): it reads WSJT-X's JttyDecoder.hpp and JttyReceiveHistory.hpp.
#include "jttyreceiver.h"

#include <algorithm>
#include <deque>

#include "JttyDecoder.hpp"
#include "JttyReceiveHistory.hpp"
#include "JttyReceiveTiming.hpp"

namespace
{
  // WSJT-X's (widgets/mainwindow_jtty_receive.cpp): a step is a quarter of a frame, a step's window a frame and a quarter
  constexpr qint64 stepSamples = Jtty::receiveFrameSamples / 4;
  constexpr qint64 windowSamples = Jtty::receiveFrameSamples + stepSamples;
  constexpr int fileBlock = 3456;   // the block a recording is walked in: WSJT-X's in JTTY (its FFT's, 6912 / 2)

  QVector<JttyUpdate> plain (QVector<Jtty::ReceiveUpdate> const& updates)
  {
    QVector<JttyUpdate> result;
    result.reserve (updates.size ());
    for (auto const& u : updates)
      result.push_back (JttyUpdate {u.messageId, u.frequency, u.text, u.startSeconds, u.latestSeconds,
                                    static_cast<int> (u.terminal), u.snr});
    return result;
  }
}

struct JttyReceiver::impl
{
  Jtty::Decoder live, disk;
  Jtty::ReceiveHistory history;
  std::deque<JttyReceiveMailboxPtr> mailboxes;
  JttyReceiveMailboxPtr liveMailbox;
  bool active {false};
  bool pumping {false};
  quint64 session {0};
  quint64 context {0};
  qint64 anchorUtcMs {0};
  std::atomic<int> low {200};
  std::atomic<int> high {2800};
  std::atomic<float> center {1500.0f};
  std::atomic<float> tolerance {20.0f};
};

JttyReceiver::JttyReceiver (QObject * parent)
  : QObject {parent}
  , m_ {new impl}
  , m_fileRun {0}
  , m_stop {false}
{
  qRegisterMetaType<JttyUpdates> ("JttyUpdates");
  qRegisterMetaType<JttyReceiveMailboxPtr> ("JttyReceiveMailboxPtr");
  qRegisterMetaType<QVector<qint16> > ("QVector<qint16>");
}

JttyReceiver::~JttyReceiver ()
{
  delete m_;
}

bool JttyReceiver::valid () const
{
  return m_->live.valid () && m_->disk.valid ();
}

void JttyReceiver::setSearch (int lowHz, int highHz, float centerHz, float toleranceHz)
{
  m_->low.store (lowHz); m_->high.store (highHz);
  m_->center.store (centerHz); m_->tolerance.store (toleranceHz);
}

// WSJT-X's finishJttyReception (): the end is told, and what the receiver says then is handed on
void JttyReceiver::finish ()
{
  if (!m_->active) return;
  m_->live.end ();
  auto const updates = plain (m_->live.takeUpdates ());
  if (!updates.isEmpty ()) Q_EMIT said (JttyUpdates {m_->session, m_->context, m_->anchorUtcMs, false, updates});
  m_->active = false;
  m_->liveMailbox.reset ();
  Q_EMIT ended (m_->session);
}

void JttyReceiver::audio (JttyReceiveMailboxPtr mailbox)
{
  if (!mailbox || !valid ()) return;
  if (std::find (m_->mailboxes.begin (), m_->mailboxes.end (), mailbox) == m_->mailboxes.end ())
    m_->mailboxes.push_back (std::move (mailbox));
  pump ();
}

/* WSJT-X's pumpJttyReceive (), without its budget of 12 ms - this thread has nothing else to do - and without what
   is its window's own (the recording, the spectrum, the review jobs): while a step's window lies in what has
   arrived, one step; else the next event of the mailbox. */
void JttyReceiver::pump ()
{
  if (m_->pumping) return;
  m_->pumping = true;
  for (;;)
    {
      if (m_stop.load ()) break;   // the program is closing
      if (m_->active)
        {
          auto const end = m_->history.end (m_->session);
          auto const search = m_->live.nextSearchSample ();
          if (search + windowSamples <= end)
            {
              auto const first = m_->live.nextRequiredSample ();
              auto pcm = m_->history.snapshot (m_->session, first, search + windowSamples);
              int const processed = pcm.empty () ? -2
                : m_->live.process (pcm.data (), int (pcm.size ()), first, search + windowSamples, 1,
                                    m_->low.load (), m_->high.load (), m_->center.load (), m_->tolerance.load ());
              if (processed < 0)
                {
                  // the audio the receiver needs is no longer kept: the reception ends, the next begins with the next audio
                  finish ();
                  Q_EMIT lost (true);
                }
              else
                {
                  auto const updates = plain (m_->live.takeUpdates ());
                  if (!updates.isEmpty ())
                    Q_EMIT said (JttyUpdates {m_->session, m_->context, m_->anchorUtcMs, false, updates});
                }
              /* a step was taken - or none, and the receiver has moved on: it has gone through the signals it
                 took out of the audio (its looks back, each a call of its own) and stands at the next window,
                 which the audio handed over did not reach. Asked again at once, where WSJT-X's window waits
                 for the next block of audio: the calls and their order are the same, and a backlog - a slow
                 moment, a long block - is worked off before a reception's end is told, as a file's walk does. */
              if (processed > 0 || (processed == 0 && m_->live.nextSearchSample () != search)) continue;
            }
        }
      if (m_->mailboxes.empty ()) break;
      auto const source = m_->mailboxes.front ();
      JttyReceiveEvent event;
      if (!source->take (event)) { m_->mailboxes.pop_front (); continue; }
      if (event.kind == JttyReceiveEvent::Kind::Begin)
        {
          finish ();
          m_->session = event.session;
          m_->context = event.context;
          m_->anchorUtcMs = event.anchorUtcMs;
          m_->liveMailbox = source;
          m_->live.begin (qint64 (event.session), 0, event.firstSample);
          m_->active = true;
          Q_EMIT began (m_->session, m_->context, m_->anchorUtcMs);
        }
      else if (event.kind == JttyReceiveEvent::Kind::Samples && m_->active && event.session == m_->session)
        {
          if (!m_->history.append (event.session, event.firstSample, event.samples.data (), int (event.samples.size ())))
            {
              finish ();
              Q_EMIT lost (true);
            }
        }
      else if (event.kind == JttyReceiveEvent::Kind::End || event.kind == JttyReceiveEvent::Kind::Gap)
        {
          // an overflow can have thrown away a reception's begin and end: a gap ends its mailbox's reception
          if (event.kind == JttyReceiveEvent::Kind::Gap ? m_->liveMailbox == source : event.session == m_->session)
            finish ();
          if (event.kind == JttyReceiveEvent::Kind::Gap) Q_EMIT lost (false);   // the publisher has begun another reception itself
        }
    }
  m_->pumping = false;
}

/* a recording: WSJT-X's walk of a file (its jttyDiskDataSink () and finishJttyDisk ()) - begun at sample 0, after
   every block the whole recording so far with every step, the end told. lib/jtty/jttyrx.f90 walks so too. */
void JttyReceiver::file (QVector<qint16> const& samples, quint64 run, quint64 context, qint64 anchorUtcMs)
{
  if (!valid () || run != m_fileRun.load ()) { Q_EMIT fileDone (run, 0); return; }
  int lines = 0;
  auto say = [&] {
    auto const updates = plain (m_->disk.takeUpdates ());
    lines += updates.size ();
    if (!updates.isEmpty ()) Q_EMIT said (JttyUpdates {run, context, anchorUtcMs, true, updates});
  };
  // where to look is the walk's, as it stood when the recording was handed over (WSJT-X's beginJttyDisk ())
  int const low {m_->low.load ()}, high {m_->high.load ()};
  float const center {m_->center.load ()}, tolerance {m_->tolerance.load ()};
  m_->disk.begin (qint64 (run), 0, 0);
  int k = 0;
  bool whole = true;
  while (k < samples.size ())
    {
      if (run != m_fileRun.load () || m_stop.load ()) { whole = false; break; }
      k = std::min (k + fileBlock, int (samples.size ()));
      m_->disk.process (samples.constData (), k, 0, k, 0x7fffffff, low, high, center, tolerance);
      say ();
    }
  m_->disk.end ();
  if (whole) say (); else m_->disk.takeUpdates ();
  Q_EMIT fileDone (run, lines);
}
