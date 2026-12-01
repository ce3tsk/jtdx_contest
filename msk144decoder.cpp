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
  void msk144_second_ (short id2[], int * npts, int * nutc, int * ntol, int * nrxfreq, int * ndepth,
                       char const * mycall, char const * hiscall, int * nwatch, int * nwatch0, float * tlate,
                       int * nmax, char * lines, int * nlines,
                       fortran_charlen_t, fortran_charlen_t, fortran_charlen_t);
}

// the second look reads the watch while the main window's thread counts it on: one int, as Fortran declares it
static_assert (sizeof (std::atomic<int>) == sizeof (int), "std::atomic<int> is read by Fortran as an integer");

Msk144Decoder::Msk144Decoder (QString const& data_dir, QObject * parent)
  : QObject {parent}
  , m_run {0}
  , m_watch {0}
  , m_dataDir {data_dir.toLocal8Bit ()}
  , m_lines {0}
  , m_linesRun {0}
  , m_extraRun {-1}
  , m_started {false}
  /* (the review 3.-270, P1 and P12) for the tests alone: every window takes this many milliseconds more, as on a
     machine too slow for the mode - the period's last lines and its end then come back after the next period has
     begun, after a transmission's start (tools/ui-check/msk144qso.sh). Not set: nothing. */
  , m_testLagMs {qBound (0, qEnvironmentVariableIntValue ("JTDX_TEST_MSK144_LAG_MS"), 2000)}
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

  if (w.second) { secondLook (w); return; }   // (2026-11-29) a whole period, once more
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
  Q_EMIT windowDone (w.run, int (timer.elapsed ()));
}

/* CE3TSK 2026-11-29 (MSK144_PLAN.md step 3): the additions that are switched on, and what we are sending - told to the
   decoder before every window and before a second look (lib/msk144/msk144_extra.f90). None: that file does nothing. */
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
     Threads, 0 Auto: as the additions, told before every window and before a second look */
  int threads {msk144::threads_setting (w.threads)};
  msk144_threads_set_ (&threads);
}

/* CE3TSK 2026-11-29 (MSK144_PLAN.md step 3, addition D): the second look - a period that is over, whole, through
   msk144_second: windows a quarter of a window off the first look's, a wider search, and only what the period has not
   given yet. Each line comes back as a line of that period, marked as the second look's (of.second; the decoder
   writes '|' behind the message). It counts for nothing else: the period's end has been told, with its lines. The
   look ends when audio arrives again (receiving ()), and does not begin when it already has. */
void Msk144Decoder::secondLook (Msk144Window const& w)
{
  if (!m_started || w.samples.size () < msk144::window + msk144::window / 4) return;
  if (w.secondWatch != m_watch.load ()) return;

  Msk144Window of {w};
  of.samples.clear ();
  QElapsedTimer timer;
  timer.start ();
  QVector<qint16> id2 {w.samples};
  int npts {id2.size ()};
  int nutc {w.utc};
  int ntol {w.ftol};
  int nrxfreq {w.rxFreq};
  int ndepth {w.depth};
  // the two calls blank padded to twelve characters, as for a window
  QByteArray const mine {w.myCall.toLatin1 ().leftJustified (12, ' ', true)};
  QByteArray const his {w.hisCall.toLatin1 ().leftJustified (12, ' ', true)};
  int watch0 {w.secondWatch};
  float tlate {w.lateStart};
  enum {max_lines = 20, line_size = 80};
  int nmax {max_lines};
  int nlines {0};
  char lines[max_lines * line_size];
  memset (lines, 0, sizeof lines);

  setAdditions (w);
  msk144_second_ (id2.data (), &npts, &nutc, &ntol, &nrxfreq, &ndepth, mine.constData (), his.constData (),
                  reinterpret_cast<int *> (&m_watch), &watch0, &tlate, &nmax, lines, &nlines,
                  static_cast<fortran_charlen_t> (12), static_cast<fortran_charlen_t> (12),
                  static_cast<fortran_charlen_t> (line_size));
  for (int i = 0; i < qBound (0, nlines, int (max_lines)); ++i)
    {
      char const * const line {lines + i * line_size};
      int n {0};
      while (n < line_size && line[n]) ++n;
      if (n > 0) Q_EMIT decoded (QString::fromLatin1 (line, n), of);
    }
  Q_EMIT secondLookDone (of, qBound (0, nlines, int (max_lines)), int (timer.elapsed ()));
}
