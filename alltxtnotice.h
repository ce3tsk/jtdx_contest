// -*- Mode: C++ -*-
/* CE3TSK 2026-12-13 (TODO.md 3.-390): ALL.TXT cannot be written - said once, and the program goes on.

   JTDX's writers of ALL.TXT - the decoded lines, the Tx lines, the band and mode line, Halt Tx, the debug lines - each
   opened a box of its own, "File Open Error", whenever the file could not be opened for appending: the decoded lines'
   writer once a LINE, from inside the loop that reads the decoder's output. A data folder that is read-only, a
   file another program holds (Windows), and the station met a box at every decode - seen on screen: some thirty for
   one replayed period of ten messages, standing one on another.

   The rule, here so that test_alltxtnotice can hold it: the operator is told at the FIRST failure of a run of
   failures, and not again until a write has worked in between - then a new failure is a new word. The writers go
   on trying at every line; what cannot be written is not written, and nothing else of the program waits for it.
   MainWindow::openAllTxt () is the one place that opens the file for the writers and asks this.

   Two things the review of the change found, both the cost of "once":
   - a file that fails, works and fails again (a sync client or a virus scanner holding it for a moment after each
     line) began a new run each time, and each run's box came up on the one before it - nobody at the station, and
     the boxes stood one on another again. So: no box while one is queued or stands open (`shown`); the operator
     has the word before them.
   - the one box can be answered unread - it takes the keyboard, and a key already under way closes it. So the
     state is also a lasting sign: for as long as `failing` holds, the status bar shows the file's name on red
     (MainWindow::openAllTxt () switches it). */

#ifndef ALLTXTNOTICE_H
#define ALLTXTNOTICE_H

namespace alltxt_notice
{
  // what the writers have met: failing from the first open that did not work until the next that does (the status
  // bar's sign is this); shown while a box that says so is queued or stands open
  struct State
  {
    bool failing {false};
    bool shown {false};
  };

  // an open's outcome told: true when a box is to be opened - at the first failure of a run, unless one stands open
  inline bool tell (State& state, bool opened)
  {
    if (opened)
      {
        state.failing = false;
        return false;
      }
    if (state.failing) return false;
    state.failing = true;
    if (state.shown) return false;
    state.shown = true;
    return true;
  }

  // the box has been answered: the next run of failures may open one again
  inline void answered (State& state) { state.shown = false; }
}

#endif
