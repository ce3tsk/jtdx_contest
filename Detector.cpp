#include "Detector.hpp"
#include <QtAlgorithms>
#include <algorithm>
#include <QDebug>
#include <math.h>
#include "commons.h"
#include "blockgather.h"
#include "moc_Detector.cpp"

extern "C" {
  void   fil4_(qint16*, qint32*, qint16*, qint32*, float*);
}
extern dec_data dec_data;

Detector::Detector (unsigned frameRate, double periodLengthInSeconds,
                    JTDXDateTime * jtdxtime, unsigned downSampleFactor, QObject * parent)
  : AudioDevice (parent)
  , m_frameRate (frameRate)
  , m_period (periodLengthInSeconds)
  , m_downSampleFactor (downSampleFactor)
  , m_samplesPerFFT {max_buffer_size}
  , m_ns (999)
  , m_buffer ((downSampleFactor > 1) ?
              new short [max_buffer_size * downSampleFactor] : nullptr)
  , m_bufferPos (0)
  , m_jtdxtime {jtdxtime}
  , m_continuous {false}
  , m_jttyNotify {false}
  , m_jttyLastMs {0}
  , m_jttyGathered {0}
{
  (void)m_frameRate;            // quell compiler warning
  clear ();
}

void Detector::setBlockSize (unsigned n)
{
  // CE3TSK 2026-09-26: m_buffer holds max_buffer_size samples a block, and no mode asks for more
  m_samplesPerFFT = qBound (1u, n, static_cast<unsigned> (max_buffer_size));
}

/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the continuous feed - Detector.hpp has the story.
   A reception begins with the first block published: its sample 0 is that block's first sample, and the moment
   told with it is the clock's now less the block's length - the block has just been gathered. */
void Detector::publish (short const * samples, int count)
{
  if (!m_continuous || count <= 0) return;
  qint64 const now {m_jtdxtime->currentMSecsSinceEpoch2 ()};
  qint64 const length {qint64 (count) * 1000 / 12000};
  /* (the review of step 1) a hole: since the block before, the clock has moved on - or back - by more than three
     seconds beyond this block's own length. The reception ends here and this block begins another, with its own
     moment: no moment told after a hole is early by the hole. */
  if (m_jtty.active () && qAbs (now - m_jttyLastMs - length) > jtty_hole_ms)
    m_jttyNotify = endReception (JttyReceiveReason::InputError) || m_jttyNotify;
  if (!m_jtty.active ())
    m_jttyNotify = m_jtty.begin (now - length) || m_jttyNotify;
  m_jttyNotify = m_jtty.append (samples, count) || m_jttyNotify;
  m_jttyLastMs = now;
}

/* with no down-sampling the samples arrive in the sound card's chunks, a few hundred at a time. Published so, they
   were a mailbox event each, and the mailbox holds a thousand events: it ran over after twenty seconds of a reader
   kept from its work, not after three minutes (the review of step 1). They are gathered to a block first. */
void Detector::gather (short const * samples, int count)
{
  if (!m_continuous) return;
  int const block {qBound (1, int (m_samplesPerFFT), int (max_buffer_size))};
  while (count > 0)
    {
      if (m_jttyGathered >= block) { publish (m_jttyGather, m_jttyGathered); m_jttyGathered = 0; }   // the block's size has shrunk
      int const n {qMin (count, block - m_jttyGathered)};
      std::copy (samples, samples + n, m_jttyGather + m_jttyGathered);
      m_jttyGathered += n; samples += n; count -= n;
      if (m_jttyGathered >= block) { publish (m_jttyGather, m_jttyGathered); m_jttyGathered = 0; }
    }
}

bool Detector::endReception (JttyReceiveReason reason)
{
  m_jttyGathered = 0;   // what was gathered toward a block is the ended reception's
  if (!m_jtty.active ()) return false;
  return m_jtty.end (reason);
}

void Detector::setContinuous (bool on, quint64 context)
{
  // what is being received has changed, or is no longer wanted: the reception under way is another's
  bool notify {endReception (on ? JttyReceiveReason::FrequencyChanged : JttyReceiveReason::ModeChanged)};
  m_continuous = on;
  m_jtty.setContext (context);
  if (notify) Q_EMIT continuousAudio (m_jtty.mailbox ());
}

void Detector::endContinuous (int reason)
{
  if (endReception (static_cast<JttyReceiveReason> (reason))) Q_EMIT continuousAudio (m_jtty.mailbox ());
}

void Detector::close ()
{
  // the input is closed (another device, the program's end): no reception goes on across it
  if (endReception (JttyReceiveReason::SourceChanged)) Q_EMIT continuousAudio (m_jtty.mailbox ());
  AudioDevice::close ();
}

bool Detector::reset ()
{
  /* CE3TSK 2026-12-07 (JTTY step 1a): the input is resumed after a pause (SoundInput::resume ()): what arrives
     now does not follow what arrived before it. The main window ends a reception when it pauses the input; this
     ends one that audio still on its way began after that. */
  if (endReception (JttyReceiveReason::MonitorStopped)) Q_EMIT continuousAudio (m_jtty.mailbox ());
  clear ();
  // don't call base call reset because it calls seek(0) which causes
  // a warning
  return isOpen ();
}

void Detector::clear ()
{
  // set index to roughly where we are in time (1ms resolution)
  // qint64 now (QDateTime::currentMSecsSinceEpoch ());
  // unsigned msInPeriod ((now % 86400000LL) % (m_period * 1000));
  // dec_data.params.kin = qMin ((msInPeriod * m_frameRate) / 1000, static_cast<unsigned> (sizeof (dec_data.d2) / sizeof (dec_data.d2[0])));
  dec_data.params.kin = 0;
  m_bufferPos = 0;

  // fill buffer with zeros (G4WJS commented out because it might cause decoder hangs)
  // qFill (dec_data.d2, dec_data.d2 + sizeof (dec_data.d2) / sizeof (dec_data.d2[0]), 0);
}

/* CE3TSK 2026-09-26: the body of the block-full branch of writeData, taken out as it was so the
   blocks handed on after a shrink go through the same code (blockgather.h) */
void Detector::processBlock (short * frames)
{
  qint32 framesToProcess (m_samplesPerFFT * m_downSampleFactor);
  qint32 framesAfterDownSample (m_samplesPerFFT);
  if(m_downSampleFactor > 1 && dec_data.params.kin>=0 &&
     dec_data.params.kin < (NTMAX*12000 - framesAfterDownSample)) {
    fil4_(frames, &framesToProcess, &dec_data.d2[dec_data.params.kin],
          &framesAfterDownSample, &dec_data.dd2[dec_data.params.kin]);
    publish (&dec_data.d2[dec_data.params.kin], framesAfterDownSample);   // CE3TSK 2026-12-07 (JTTY): the same samples, to the mailbox
    dec_data.params.kin += framesAfterDownSample;
  }
  else if (m_downSampleFactor > 1 && m_continuous) {
    /* CE3TSK 2026-12-07 (JTTY step 1a): no room in the period's buffer - the block was passed over, and is still,
       for the period. JTTY's audio goes on: the filter is run all the same (once a block, as ever: it keeps its
       state from one block to the next) into a buffer of this call's own. */
    short out[max_buffer_size];
    float outf[max_buffer_size];
    fil4_(frames, &framesToProcess, out, &framesAfterDownSample, outf);
    publish (out, framesAfterDownSample);
  }
  Q_EMIT framesWritten (dec_data.params.kin);
}

qint64 Detector::writeData (char const * data, qint64 maxSize)
{
  static unsigned mstr0=999999;
  qint64 ms0 = m_jtdxtime -> currentMSecsSinceEpoch2() % 86400000;
  unsigned mstr = ms0 % int(1000.0*m_period); // ms into the nominal Tx start time
  if(mstr < mstr0) {              //When mstr has wrapped around to 0, restart the buffer
    dec_data.params.kin = 0;
    /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): the block being gathered is thrown away here - up to a block's
       length of audio at every period's turn, which no mode with periods misses. JTTY has none and would: with
       the continuous feed on the block is kept and goes, when it is full, to the head of the new period's buffer
       and into the mailbox. (With no down-sampling the samples are in the period's buffer already and what is
       kept is the count toward the next announcement.) */
    if (!m_continuous) m_bufferPos = 0;
//    printf("%s(%0.1f) reset buffer mstr:%d mstr0:%d maxSize:%lld\n",m_jtdxtime->currentDateTimeUtc2().toString("hh:mm:ss.zzz").toStdString().c_str(),m_jtdxtime->GetOffset(),mstr,mstr0,maxSize);
  }
  mstr0=mstr;

  // no torn frames
  Q_ASSERT (!(maxSize % static_cast<qint64> (bytesPerFrame ())));
  // these are in terms of input frames (not down sampled)
  size_t framesAcceptable ((sizeof (dec_data.d2) /
                            sizeof (dec_data.d2[0]) - dec_data.params.kin) * m_downSampleFactor);
  size_t framesAccepted (qMin (static_cast<size_t> (maxSize /
                                                    bytesPerFrame ()), framesAcceptable));
  /* CE3TSK 2026-12-07 (JTTY step 1a): with the continuous feed on and down-sampling, every frame is taken - what
     finds no room in the period's buffer still goes to the mailbox (processBlock ()) */
  if (m_continuous && m_downSampleFactor > 1) framesAccepted = static_cast<size_t> (maxSize / bytesPerFrame ());

  if (framesAccepted < static_cast<size_t> (maxSize / bytesPerFrame ())) {
    qDebug () << "dropped " << maxSize / bytesPerFrame () - framesAccepted
                << " frames of data on the floor!"
                << dec_data.params.kin << mstr;
    }

    for (unsigned remaining = framesAccepted; remaining; ) {
      /* CE3TSK 2026-09-26: the block can SHRINK under a part-filled buffer (a switch into FT2),
         and the unsigned "block - m_bufferPos" below then wrapped - the audio was stored past the
         end of m_buffer until the period wrapped, and production crashed on it. The whole blocks
         of the new size already gathered go out first; blockgather.h has the story. With no
         down-sampling the frames are in d2 already, so the overdue block is announced and the
         frames past it are kept in the count. */
      size_t const block {static_cast<size_t> (m_samplesPerFFT) * m_downSampleFactor};
      if (m_bufferPos > block) {
        if (m_downSampleFactor > 1)
          m_bufferPos = JTDX::rebase_blocks (&m_buffer[0], m_bufferPos, block,
                                             [this] (short * frames) { processBlock (frames); });
        else {
          Q_EMIT framesWritten (dec_data.params.kin);   // the overdue block, once
          m_bufferPos %= block;   // review: what is past the last whole block counts toward the next
        }
      }
      size_t numFramesProcessed (qMin (block - m_bufferPos, static_cast<size_t> (remaining)));

      if(m_downSampleFactor > 1) {
        store (&data[(framesAccepted - remaining) * bytesPerFrame ()],
               numFramesProcessed, &m_buffer[m_bufferPos]);
        m_bufferPos += numFramesProcessed;

        if(m_bufferPos==block) {
          processBlock (&m_buffer[0]);
          m_bufferPos = 0;
        }

      } else {
        store (&data[(framesAccepted - remaining) * bytesPerFrame ()],
               numFramesProcessed, &dec_data.d2[dec_data.params.kin]);
        gather (&dec_data.d2[dec_data.params.kin], int (numFramesProcessed));   // CE3TSK 2026-12-07 (JTTY): as they are stored
        m_bufferPos += numFramesProcessed;
        dec_data.params.kin += numFramesProcessed;
        if (m_bufferPos == static_cast<unsigned> (m_samplesPerFFT)) {
          Q_EMIT framesWritten (dec_data.params.kin);
          m_bufferPos = 0;
        }
      }
      remaining -= numFramesProcessed;
    }
  /* CE3TSK 2026-12-07 (JTTY step 1a): with no down-sampling, the frames that found no room in the period's buffer
     - dropped for the period, as ever - go to the mailbox through a buffer of this call's own */
  if (m_continuous && m_downSampleFactor <= 1)
    {
      short out[max_buffer_size];
      for (size_t at = framesAccepted; at < static_cast<size_t> (maxSize / bytesPerFrame ()); )
        {
          size_t const n {qMin (static_cast<size_t> (max_buffer_size), static_cast<size_t> (maxSize / bytesPerFrame ()) - at)};
          store (&data[at * bytesPerFrame ()], n, out);
          gather (out, int (n));
          at += n;
        }
    }
  if (m_jttyNotify)
    {
      m_jttyNotify = false;
      Q_EMIT continuousAudio (m_jtty.mailbox ());
    }
  return maxSize;    // we drop any data past the end of the buffer on
  // the floor until the next period starts
}
