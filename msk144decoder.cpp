// CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): see msk144decoder.h
#include "msk144decoder.h"

#include <cstring>
#include <QElapsedTimer>
#include <QThread>

#include "msk144feed.h"
#include "wsjtx_config.h"

#include "moc_msk144decoder.cpp"

extern "C" {
  // lib/msk144/msk144_window.f90
  void msk144_window_ (short id2[], int * nutc, float * tsec, int * ntol, int * nrxfreq, int * ndepth,
                       char const * mycall, char const * hiscall, bool * bshmsg, bool * btrain, double pcoeffs[],
                       bool * bswl, char const * datadir, char * line,
                       fortran_charlen_t, fortran_charlen_t, fortran_charlen_t, fortran_charlen_t);
  void msk144_in_program_ ();
  // lib/msk144/msk144_extra.f90 (2026-11-29, MSK144_PLAN.md step 3)
  void msk144_extra_set_ (int * non, int * nqso);
  // lib/msk144/msk144_threads.f90 (2026-11-30, MSK144_PLAN.md 5f)
  void msk144_threads_set_ (int * n);
  void msk144_extra_forget_ ();
  // (2026-12-16, MSK144_PLAN.md 23m) one of D's windows, in the period itself
  void msk144_second_window_ (short id2[], int * nutc, float * tsec, int * ntol, int * nrxfreq, int * ndepth,
                              char const * mycall, char const * hiscall, char * line,
                              fortran_charlen_t, fortran_charlen_t, fortran_charlen_t);
}

Msk144Decoder::Msk144Decoder (QString const& data_dir, QObject * parent)
  : QObject {parent}
  , m_run {0}
  , m_dataDir {data_dir.toLocal8Bit ()}
  , m_lines {0}
  , m_linesRun {0}
  , m_extraRun {-1}
  , m_started {false}
  /* (the review 3.-270, P1 and P12) for the tests alone: every window takes this many milliseconds more, as on a
     machine too slow for the mode - the period's last lines and its end then come back after the next period has
     begun, after a transmission's start (tools/ui-check/msk144qso.sh). Not set: nothing. */
  , m_testLagMs {qBound (0, qEnvironmentVariableIntValue ("JTDX_TEST_MSK144_LAG_MS"), 2000)}
  , m_prevRun {-1}
  , m_prevUtc {-1}
  , m_prevK {-1}
{
}

void Msk144Decoder::decode (Msk144Window const& w)
{
  if (w.run != m_run.load ()) return;   // of a run that has ended: the mode, the band or the source has changed
  /* (the review 3.-270 P7) a run that ended before its period did left its lines counted: they are not the next
     period's (Save decoded kept a period that gave no line) */
  if (w.run != m_linesRun) { m_lines = 0; m_linesRun = w.run; }

  Msk144Window of {w};
  of.samples.clear ();

  if (w.samples.isEmpty ())             // the period's end: every window before it has been decoded
    {
      Q_EMIT periodEnd (of, m_lines);
      m_lines = 0;
      return;
    }
  if (w.samples.size () != msk144::window) return;

  if (!m_started)
    {
      msk144_in_program_ ();            // this process keeps none of jtdxjt9's files
      m_started = true;
    }

  QElapsedTimer timer;
  timer.start ();

  // mskrtd is given its own copy to scale; the calls blank padded to twelve characters, as it reads them
  QVector<qint16> id2 {w.samples};
  int nutc {w.utc};
  float tsec {msk144::window_time (w.k) + w.lateStart};
  int ntol {w.ftol};
  int nrxfreq {w.rxFreq};
  int ndepth {w.depth};
  QByteArray const mycall {w.myCall.toLatin1 ().leftJustified (12, ' ', true)};
  QByteArray const hiscall {w.hisCall.toLatin1 ().leftJustified (12, ' ', true)};
  bool bshmsg {w.shMsgs};
  bool btrain {false};                  // no phase measurement in this program (MSK144_PLAN.md decision 10)
  double pcoeffs[5] = {0., 0., 0., 0., 0.};
  bool bswl {w.swl};
  char line[80];
  line[0] = 0;

  setAdditions (w);                     // (2026-11-29) what this program adds to WSJT-X's decoder, for this window
  msk144_window_ (id2.data (), &nutc, &tsec, &ntol, &nrxfreq, &ndepth, mycall.constData (), hiscall.constData (),
                  &bshmsg, &btrain, pcoeffs, &bswl, m_dataDir.constData (), line,
                  static_cast<fortran_charlen_t> (12), static_cast<fortran_charlen_t> (12),
                  static_cast<fortran_charlen_t> (m_dataDir.size ()), static_cast<fortran_charlen_t> (sizeof line));
  if (m_testLagMs > 0) QThread::msleep (m_testLagMs);

  if (line[0])
    {
      // the line ends at its NUL (mskrtd writes one after the message); never past the buffer
      int n {0};
      while (n < int (sizeof line) && line[n]) ++n;
      ++m_lines;
      Q_EMIT decoded (QString::fromLatin1 (line, n), of);
    }
  secondWindow (w, of);                 // (2026-12-16) D's window that ends in this one, after it
  Q_EMIT windowDone (w.run, int (timer.elapsed ()));
}

/* CE3TSK 2026-12-16 (MSK144_PLAN.md 23m; the operator: "D becomes in-period", D's lines "like the period's lines",
   "keep '|'"): addition D in the period itself. D's window begins a quarter of a window after the window before this
   one and ends in this one - so it is decoded now, after this window: what the first look reads in it is told by
   then, and D looks behind those stations (lib/msk144/msk144_extra.f90, msk144_second_window; the file mode does the
   same, decode_msk144.f90). Only between two windows of one period, the one before one block back: none after a
   period's last window, none across a window that was passed over (silent) or a new run. Its line is a line of the
   period like any other - it counts for Save decoded and goes to the sequencer - and carries D's mark '|'. Until
   2026-12-16 D looked at the whole period once more when our transmission began (secondLook, msk144_second): the
   same messages in every one of 4,507 test periods (runs/decision_dlive2_20261216), and none while only listening.
   (2026-12-17, MSK144_PLAN.md 23n R1) The two windows are not asked for the same late start: mskPost () works it out
   anew for every window from the clock, and it moves by a millisecond or two from one window to the next - asked to
   the bit, as at first, a period whose audio began late (Monitor on inside it, a band change, after Tune or a halted
   Tx) got no D window at all. A new count of the feed is told by k: it begins at one window, never one block on. */
void Msk144Decoder::secondWindow (Msk144Window const& w, Msk144Window const& of)
{
  bool const due {(w.additions & msk144::add_D) && m_prevRun == w.run && m_prevUtc == w.utc
                  && m_prevK + msk144::block == w.k && m_prevHead.size () == msk144::window / 4};
  if (due)
    {
      QVector<qint16> id2 (msk144::window);
      std::copy (m_prevHead.begin (), m_prevHead.end (), id2.begin ());
      std::copy (w.samples.begin (), w.samples.begin () + (msk144::window - msk144::window / 4),
                 id2.begin () + msk144::window / 4);
      int nutc {w.utc};
      float tsec {msk144::window_time (m_prevK) + float (msk144::window / 4) / 12000.0f + w.lateStart};
      int ntol {w.ftol};
      int nrxfreq {w.rxFreq};
      int ndepth {w.depth};
      QByteArray const mycall {w.myCall.toLatin1 ().leftJustified (12, ' ', true)};
      QByteArray const hiscall {w.hisCall.toLatin1 ().leftJustified (12, ' ', true)};
      char line[80];
      line[0] = 0;
      msk144_second_window_ (id2.data (), &nutc, &tsec, &ntol, &nrxfreq, &ndepth, mycall.constData (),
                             hiscall.constData (), line, static_cast<fortran_charlen_t> (12),
                             static_cast<fortran_charlen_t> (12), static_cast<fortran_charlen_t> (sizeof line));
      if (line[0])
        {
          int n {0};
          while (n < int (sizeof line) && line[n]) ++n;
          ++m_lines;
          Q_EMIT decoded (QString::fromLatin1 (line, n), of);
        }
    }
  // this window, for D's window that will end in the next: its samples from a quarter of a window to a half
  m_prevRun = w.run;
  m_prevUtc = w.utc;
  m_prevK = w.k;
  m_prevHead = w.samples.mid (msk144::window / 4, msk144::window / 4);
}

/* CE3TSK 2026-11-29 (MSK144_PLAN.md step 3): the additions that are switched on, and what we are sending - told to the
   decoder before every window (lib/msk144/msk144_extra.f90; D's window follows its window, 2026-12-16). None: that
   file does nothing. */
void Msk144Decoder::setAdditions (Msk144Window const& w)
{
  /* a new run - the band, the mode, the T/R period, Monitor, a recording: what the additions remember (the messages
     of the last periods with their frequencies, the frames kept for adding, the noise level) is of what was received
     before, and is let go. Our own transmission begins no new run. */
  if (w.run != m_extraRun) { msk144_extra_forget_ (); m_extraRun = w.run; }
  int add {w.additions & msk144::add_all};
  int qso {w.qso};
  msk144_extra_set_ (&add, &qso);
  /* (2026-11-30, MSK144_PLAN.md 5f) and how many threads the frequency searches run on - Decode > MSK144 decoding >
     Threads, 0 Auto: as the additions, told before every window */
  int threads {msk144::threads_setting (w.threads)};
  msk144_threads_set_ (&threads);
}

