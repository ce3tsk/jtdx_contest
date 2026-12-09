// -*- Mode: C++ -*-
#ifndef SOUNDOUT_H__
#define SOUNDOUT_H__

#include <QObject>
#include <QString>
#include <QAudioOutput>
#include <QAudioDeviceInfo>

class QAudioDeviceInfo;

// An instance of this sends audio data to a specified soundcard.

class SoundOutput
  : public QObject
{
  Q_OBJECT;

public:
  SoundOutput ()
    : m_framesBuffered {0}
    , m_volume {1.0}
  {
  }

  qreal attenuation () const;
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 2a): what the output may still hold when its source has given its last
     sample - its buffer - for jttytxstream.h, which tells "drained" only when that has been played too (WSJT-X's
     AudioOutputSink::unplayedBufferBytes ()) */
  int unplayedBufferBytes () const;

public Q_SLOTS:
  void setFormat (QAudioDeviceInfo const& device, unsigned channels, int frames_buffered = 0);
  void restart (QIODevice *);
  void suspend ();
  void resume ();
  void reset ();
  void stop ();
  void setAttenuation (qreal);	/* unsigned */
  void resetAttenuation ();	/* to zero */

Q_SIGNALS:
  void error (QString message) const;
  void status (QString message) const;
  /* CE3TSK 2026-12-08 (JTTY_PLAN.md 8h, the late audio starts): the device has been started for a transmission or a
     Tune - how long its own start took, in milliseconds. Ordinarily a few; in the test sandbox sometimes seconds,
     with the PTT up and nothing on the output yet. The main window files it as a debug line in ALL.TXT. */
  void started (qint64 ms) const;

private:
  int m_framesBuffered;
  bool audioError () const;

private Q_SLOTS:
  void handleStateChanged (QAudio::State);

private:
  QScopedPointer<QAudioOutput> m_stream;
  unsigned m_msBuffered;
  qreal m_volume;
};

#endif
