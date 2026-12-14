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
   MainWindow::openAllTxt () is the one place that opens the file for the writers and asks this. */

#ifndef ALLTXTNOTICE_H
#define ALLTXTNOTICE_H

namespace alltxt_notice
{
  // what the writers have met: failing from the first open that did not work until the next that does
  struct State
  {
    bool failing {false};
  };

  // an open's outcome told: true when the operator is to be told - at the first failure of a run alone
  inline bool tell (State& state, bool opened)
  {
    if (opened)
      {
        state.failing = false;
        return false;
      }
    if (state.failing) return false;
    state.failing = true;
    return true;
  }
}

#endif
