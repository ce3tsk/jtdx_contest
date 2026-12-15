#ifndef CONTESTMODE_H
#define CONTESTMODE_H

// CE3TSK 2026-09-26: the modes a contest allows, in one place.
//
// A running contest (WW Digi, ARRL Digi) is worked in FT8 and FT4 only, the YBDXPI one in FT8 alone (ft8Only), and since 2026-12-15 the
// 160m FT8 one in FT8 alone and the FT4 Field Day in FT4 alone (ft4Only, the last argument everywhere, so every older call is unchanged). Two things follow from
// that and used to spell it out separately: entering the contest parks any other mode and forces
// FT8, and while it runs the Mode menu greys every other mode. The greying listed its modes by
// hand and FT2, which came later, was left live - one click put the station in FT2 mid-contest
// with nothing parked to undo it. Both now ask the same function, and test_uilock tests it
// rather than a copy of it.

#include <QString>

inline bool contest_allows_mode (QString const& mode, bool ft8Only = false, bool ft4Only = false)
{
  return (mode == "FT8" && !ft4Only) || (mode == "FT4" && !ft8Only);
}

// (2026-12-15, TODO.md 3.-392) the mode a contest is entered in when the current one is refused: FT8, FT4 where FT8 is refused
inline QString contest_entry_mode (bool ft4Only = false)
{
  return ft4Only ? QString {"FT4"} : QString {"FT8"};
}

// CE3TSK 2026-11-19 (TODO.md 3.-277): whether an entry of the Mode menu can be picked - a mode that is offered
// (modetiming.h mode_offered (): MSK144 only where it is switched on) and, while a contest runs, one it allows. The
// mode row's buttons follow their entries.
inline bool mode_entry_enabled (QString const& mode, bool contestLocked, bool ft8Only, bool offered, bool ft4Only = false)
{
  return offered && (!contestLocked || contest_allows_mode (mode, ft8Only, ft4Only));
}

// the mode to park on entering a contest: nothing when the contest allows the current one (the
// empty string then means "nothing to restore", and leaving keeps whichever FT mode is current)
inline QString contest_parked_mode (QString const& mode, bool ft8Only = false, bool ft4Only = false)
{
  return contest_allows_mode (mode, ft8Only, ft4Only) ? QString {} : mode;
}

// (TODO.md 3.-232) from one contest directly to another: what is parked stays, and a mode the new one refuses joins it, or leaving
// would not give it back (WW Digi in FT4, nothing parked, to the contest in FT8 alone, then None; the 160m FT8 in FT8 to the FT4 Field Day)
inline QString contest_parked_on_switch (QString const& parked, QString const& mode, bool ft8Only = false, bool ft4Only = false)
{
  return parked.isEmpty () ? contest_parked_mode (mode, ft8Only, ft4Only) : parked;
}

// the mode to be in on leaving: the parked one, or - nothing parked - the one the contest ended in
inline QString contest_mode_on_leaving (QString const& parked, QString const& current)
{
  return parked.isEmpty () ? current : parked;
}

#endif
