// -*- Mode: C++ -*-
#ifndef JTTYTXSTREAM_H__
#define JTTYTXSTREAM_H__

/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): JTTY's transmit audio - DERIVED FROM WSJT-X 3.3.0-beta11's
 * Modulator/JttyTxStream.hpp and .cpp (K1JT and the WSJT Development Group, GPL v3).
 *
 * JTTY has no periods: a transmission is as long as the operator keeps it, and what is sent is made while it goes
 * out. So the sound output does not play the Modulator in the mode, which makes one period's tones from a table;
 * it plays this device, which hands on samples from a queue that the main window's side fills as text is committed
 * (WSJT-X's Audio/TxAudioQueue.hpp, as it is: 60 s of 48 kHz samples; an "epoch" numbers a transmission, and
 * samples of a cancelled one that arrive late are refused). With nothing queued it gives silence.
 *
 * It lives in the audio thread, beside the Modulator. readData () - the sound card's pull - only serves samples and
 * notes when the queue has run dry; "drained" and the progress are told by a timer outside that pull, 25 ms.
 *
 * What is not WSJT-X's: its transmit evidence and its output-sink class are not in this program - the device is
 * started with the epoch and the channel alone, on this program's SoundOutput.
 */
#include <atomic>
#include <memory>
#include <QByteArray>
#include <QPointer>
#include <QTimer>

#include "AudioDevice.hpp"
#include "Audio/TxAudioQueue.hpp"

class SoundOutput;

class JttyTxStream
  : public AudioDevice
{
  Q_OBJECT;

public:
  explicit JttyTxStream (std::shared_ptr<TxAudioQueue> queue, QObject * parent = nullptr);

  bool isActive () const {return m_active;}

  // played from now on, if the queue is this transmission's (the epoch) - else nothing is started
  Q_SLOT void start (TxAudioQueueEpoch epoch, SoundOutput * stream, AudioDevice::Channel channel);
  Q_SLOT void stop ();
  // stop, and the queue emptied under a new epoch: what was queued for the old one, and what still arrives, is gone
  Q_SLOT void clearQueue (TxAudioQueueEpoch epoch);
  // from the main window's thread: room is reserved before the samples are posted to the audio thread
  void queuePcm (QByteArray const& samples, TxAudioQueueEpoch epoch, qint64 enqueueId);
  Q_SLOT void enqueuePcm (QByteArray const& samples, TxAudioQueueEpoch epoch, qint64 enqueueId);

  Q_SIGNAL void started (TxAudioQueueEpoch epoch);
  Q_SIGNAL void drained (TxAudioQueueDrainState drain);
  Q_SIGNAL void progress (TxAudioQueueProgress progress);
  Q_SIGNAL void stopped ();
  Q_SIGNAL void enqueueAccepted (qint64 enqueueId, qint64 sampleCount, TxAudioQueueProgress progress);
  Q_SIGNAL void enqueueFailed (TxAudioQueueEpoch epoch, qint64 enqueueId, TxAudioQueueEnqueueFailure failure);

protected:
  qint64 readData (char * data, qint64 maxSize) override;
  qint64 writeData (char const * /* data */, qint64 /* maxSize */) override
  {
    return -1;                  // we don't consume data
  }

private:
  struct PendingEnqueues;
  std::shared_ptr<PendingEnqueues> m_pendingEnqueues;
  Q_SLOT void pollDrain ();

  /* kept for as long as this lives: the main window has the other hold, and at the program's end an audio thread
     that would not finish is left to itself with this object in it (thread_shutdown.hpp) - not with a queue that
     has gone with the window (the review of step 2a; WSJT-X keeps its queue on the heap for the same reason) */
  std::shared_ptr<TxAudioQueue> m_owned;
  TxAudioQueue& m_queue;
  std::atomic<qint64> m_drainGuard;

  QPointer<SoundOutput> m_stream;
  QTimer * m_drainTimer;
  std::atomic<bool> m_active;
  TxAudioQueueProgress m_lastProgress;
};

#endif
