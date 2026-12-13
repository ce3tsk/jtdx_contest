#ifndef INSTANCE_WAIT_HPP_
#define INSTANCE_WAIT_HPP_

// CE3TSK 2026-12-06 (TODO.md 3.-368): a start waits for an instance that is still closing.
//
// main ()'s instance lock is held until the program's end, and the end may rightly take seconds after the window
// is gone: thread_shutdown.hpp waits for the rig's shutdown - PTT off, the split restored, the rig closed - up to
// rig_msecs, and for the audio thread, the MSK144 thread and (2026-12-07) JTTY's up to audio_msecs each. A start in
// that time found the lock
// held and asked at once "Another instance may be running, try to remove stale lock file?" - of a lock that is not
// stale, and that no answer removes while its owner lives (reported by JQ3GAP on rc13 for Windows 11: the window
// gone, jtdx.exe still in Task Manager, the question at the next start). So the start now tries for as long as a
// close may take, shows after a moment that it is waiting and for what, and asks only when the lock is still held
// at the end of that time - or when the operator does not want to wait.
//
// The note's text is English and not tr (): the lock is taken before the settings file is opened, and the language
// is in the settings file. The question that may follow is English for the same reason.

#include <memory>

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QLockFile>
#include <QProgressDialog>
#include <QString>
#include <QThread>

#include "thread_shutdown.hpp"

namespace instance_wait
{
  // How long a start waits before it asks: as long as a close waits for its worker threads with each of them at
  // its limit - the rig thread, the audio thread, the MSK144 thread and the JTTY thread (thread_shutdown.hpp) - and
  // a margin for
  // what is done around them. Not counted, because each needs something still running at the close and comes on
  // top of a rig at its limit: a web fetch in flight on Windows whose handle does not let go (WinHttpFetch.cpp,
  // 10 s each), a TQSL test (Configuration.cpp) and a LoTW upload (qsoupload.cpp) still running (3 s each). A
  // close that long meets the old question, as every close did before.
  // Nor the log backup's looks at a log that another program is writing just then (logbackup.cpp, 2026-12-13:
  // three waits of half a second a log at the most): they are made in closeEvent (), with the window still up
  // and before any thread is asked to end - as the wait for jtdxjt9 there is.
  constexpr int margin_msecs {5000};
  constexpr int limit_msecs {static_cast<int> (thread_shutdown::rig_msecs + 3 * thread_shutdown::audio_msecs) + margin_msecs};
  // One try's length. QLockFile sleeps inside it, and the note's button is read after it.
  constexpr int step_msecs {100};
  // Nothing is shown for a wait shorter than this: a close's last moment, a restart by a script.
  constexpr int quiet_msecs {1000};
  // A try that fails for another reason than a lock held by another is final when it has stayed so for this long.
  constexpr int fault_msecs {1000};

  enum class Outcome
  {
    locked,                     // the lock is ours
    held,                       // still another's at the end of the time
    declined,                   // still another's, and the operator does not want to wait
    failed                      // the lock file cannot be had at all - nothing to wait for
  };

  // Take the lock, trying for up to limit. lock: tryLock (msecs) and error () as QLockFile has them. elapsed ():
  // the milliseconds since the wait began. note (waited): called after every try that found the lock held, from
  // quiet on - it shows the wait, and returns false once the operator does not want to wait. rest (msecs): a pause
  // of that length.
  //
  // A try that fails for another reason than a lock held - the lock file may not be written, cannot be made - is
  // final at the first try: there is nothing to wait for, and the start ends as it always did. Once the lock has
  // been seen held it is final only when it stays so for fault_msecs: the old code tried once, this one tries
  // across the very moment the other instance lets its lock file go, and what a system reports of a file in that
  // moment is not ours to rely on (Windows: a file whose removal is pending). QLockFile comes back from such a try
  // at once, so the wait rests a step before the next. Held and declined are told only after a try that found the
  // lock held - the caller asks its question on that error.
  template<typename Lock, typename Elapsed, typename Note, typename Rest>
  Outcome take (Lock& lock, Elapsed&& elapsed, Note&& note, Rest&& rest
                , int limit = limit_msecs, int step = step_msecs, int quiet = quiet_msecs)
  {
    bool seen_held {false};
    int fault_since {-1};
    for (;;)
      {
        if (lock.tryLock (step)) return Outcome::locked;
        auto const waited = elapsed ();
        if (QLockFile::LockFailedError != lock.error ())
          {
            if (!seen_held) return Outcome::failed;
            if (fault_since < 0) fault_since = waited;
            if (waited - fault_since >= fault_msecs) return Outcome::failed;
            rest (step);
            continue;
          }
        seen_held = true;
        fault_since = -1;
        if (waited >= limit) return Outcome::held;
        if (waited >= quiet && !note (waited)) return Outcome::declined;
      }
  }

  inline QString note_text ()
  {
    return QStringLiteral ("Another instance is running or still closing.\nWaiting for it to finish ...");
  }

  inline QString note_button ()
  {
    return QStringLiteral ("Cancel");
  }

  // The note a wait shows: what is waited for, how far the wait has come, and a button for the operator who does
  // not want to wait. Nothing is on screen before its first call; it is gone with the object.
  class Note final
  {
  public:
    explicit Note (QString const& title, int limit = limit_msecs)
      : title_ {title}
      , limit_ {limit}
    {
    }

    // Show the wait as it stands. False once the note is no longer up: its button, its window's close and Escape
    // each take it down.
    bool operator () (int waited)
    {
      if (!box_)
        {
          box_.reset (new QProgressDialog {note_text (), note_button (), 0, limit_});
          box_->setWindowTitle (title_);
          box_->setAutoReset (false);   // a full bar stays a full bar: the caller ends the wait, not the bar
          box_->show ();                // at once - QProgressDialog's own guess of when to appear is not used
        }
      else if (!box_->isVisible ())
        {
          return false;                 // and it is not shown again
        }
      box_->setValue (qMin (waited, limit_));
      QCoreApplication::processEvents ();
      return box_->isVisible ();
    }

    QProgressDialog const * box () const {return box_.get ();}

  private:
    QString title_;
    int limit_;
    std::unique_ptr<QProgressDialog> box_;
  };

  // The wait as the program's start does it: the lock tried for up to limit on the clock, the note up from quiet
  // on under the given title and gone at the return.
  template<typename Lock>
  Outcome wait_for (Lock& lock, QString const& title
                    , int limit = limit_msecs, int step = step_msecs, int quiet = quiet_msecs)
  {
    QElapsedTimer clock;
    clock.start ();
    Note note {title, limit};
    return take (lock, [&clock] {return static_cast<int> (clock.elapsed ());}, note
                 , [] (int msecs) {QThread::msleep (static_cast<unsigned long> (msecs));}, limit, step, quiet);
  }
}

#endif
