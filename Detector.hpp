// This source code file was last time modified by Igor UA3DJY on 20190927
// All changes are shown in the patch file coming together with the full JTDX source code.

#ifndef DETECTOR_HPP__
#define DETECTOR_HPP__

#include "AudioDevice.hpp"
#include "JTDXDateTime.h"
#include "JttyReceiveAudio.hpp"   // CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): WSJT-X's mailbox for audio without periods

#include <QScopedArrayPointer>

//
// output device that distributes data in predefined chunks via a signal
//
// the underlying device for this abstraction is just the buffer that
// stores samples throughout a receiving period
//
class Detector : public AudioDevice
{
  Q_OBJECT;

public:
  //
  // if the data buffer were not global storage and fixed size then we
  // might want maximum size passed as constructor arguments
  //
  // we down sample by a factor of 4
  //
  // the samplesPerFFT argument is the number after down sampling
  //
  Detector (unsigned frameRate, double periodLengthInSeconds, JTDXDateTime * jtdxtime, unsigned downSampleFactor = 4, QObject * parent = 0);

  void setPeriod(double p) {m_period=p;}
  bool reset () override;

  Q_SIGNAL void framesWritten (qint64) const;
  Q_SLOT void setBlockSize (unsigned);

  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY's audio. JTTY has no periods: its receiver wants every 12 kHz
     sample, numbered without a break (jttyreceiver.h). While "continuous" is on, each down-sampled block goes -
     beside the period's buffer, which the waterfall goes on reading - into WSJT-X's mailbox (JttyReceiveAudio.hpp)
     as part of a RECEPTION: begun with the first audio that arrives, ended when the main window says so (Monitor
     off, our transmission, another band, another mode), when the input is resumed after a pause or is closed, and
     begun anew with the next audio. A reception carries the number the main window gave what it is receiving
     (the context: the dial, the moment). The block being gathered at a period's turn is then KEPT - the one
     place where this class threw samples away between two periods - and the audio goes on when the period's
     buffer is full. A HOLE in the audio - the computer asleep, the stream stalled, the clock set - is told by
     nothing here: so the clock is read at each block, and when it has moved on - or back - by more than three
     seconds beyond the block's own length since the block before, the reception ends and this block begins
     another, with its own moment (the review of step 1). A sound card's clock that runs a little fast or slow
     is not judged by this, as it is not in WSJT-X. With no down-sampling the samples come in the sound card's
     chunks and are gathered to a block before they are published. All of it in the audio thread: the slots are
     reached through queued connections. */
  Q_SLOT void setContinuous (bool on, quint64 context);
  Q_SLOT void endContinuous (int reason);      // a JttyReceiveReason: the reception under way ends here
  Q_SIGNAL void continuousAudio (JttyReceiveMailboxPtr) const;   // something was published and the reader is not yet told
  void close () override;

protected:
  qint64 readData (char * /* data */, qint64 /* maxSize */) override
  {
    return -1;			// we don't produce data
  }

  qint64 writeData (char const * data, qint64 maxSize) override;

private:
  void clear ();		// discard buffer contents
  void processBlock (short * frames);   // CE3TSK: down-sample one block into d2 and announce it

  unsigned m_frameRate;
  double m_period;
  unsigned m_downSampleFactor;
  qint32 m_samplesPerFFT;	// after any down sampling
  qint32 m_ns;
  static size_t const max_buffer_size {7 * 512};
  QScopedArrayPointer<short> m_buffer; // de-interleaved sample buffer
  // big enough for all the
  // samples for one increment of
  // data (a signals worth) at
  // the input sample rate
  unsigned m_bufferPos;
  JTDXDateTime * m_jtdxtime;
  // CE3TSK 2026-12-07 (JTTY step 1a): the continuous feed - audio thread only
  void publish (short const * samples, int count);   // into the mailbox, the reception begun first if none is
  void gather (short const * samples, int count);    // with no down-sampling: to a block, then published
  bool endReception (JttyReceiveReason reason);
  enum {jtty_hole_ms = 3000};   // two blocks further apart by the clock than this, beyond a block's length: a hole
  JttyReceivePublisher m_jtty;
  bool m_continuous;
  bool m_jttyNotify;     // the mailbox's reader is to be told (at the end of writeData, once)
  qint64 m_jttyLastMs;   // the clock at the block published last
  short m_jttyGather[max_buffer_size];
  int m_jttyGathered;
};

#endif
