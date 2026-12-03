// CE3TSK 2026-12-03 (TODO.md 3.-346): the levels remembered per band, as they come out of the settings file.
//
// "Tx power memory by band" and "Tune power memory by band" (Settings > General) keep the Pwr slider's value under
// a band's name and the mode - [Common] pwrBandTxMemory and pwrBandTuneMemory, a hash each. The slider holds 0 to
// 450: 450 is the program's full audio level, each step a tenth of a dB below it.
//
// The one level that is not per band, [Common] OutAttenuation, has always been checked when it is read (a value
// outside 0 to 450 is not taken). The two memories were not: an entry went to the slider as it stood, and the
// slider takes a number it cannot hold for its nearest end - anything above 450 for 450. So an entry that a
// damaged or hand-made settings file held too high was the FULL level on that band, on the air and in Tune, with
// nothing said; one too low, or no number at all, was the lowest.
//
// Now an entry whose level the slider cannot hold is not an entry: the memories are read through usable (), which
// leaves it out. The band is then a band with nothing remembered - it takes the level the slider has, and that is
// remembered for it - and the settings file is written without the entry at the program's close.
//
// Test: test/harness/test_pwrmemory.cpp; in the running program tools/ui-check/txlevel.sh, cases 7 and 8;
// test/pwrmemory_wiring.sh.
#ifndef PWRMEMORY_H_
#define PWRMEMORY_H_

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>

namespace pwrmemory
{
  // the Pwr slider's range (mainwindow.ui, outAttenuation)
  constexpr int lowest {0};      // 45 dB under the full level
  constexpr int highest {450};   // the full level

  // a level the slider can hold: a whole number inside its range. The program writes whole numbers; a text that is
  // a whole number counts as one, and a number with a fraction is held to the same range before it is rounded.
  inline bool level_ok (QVariant const& level)
  {
    bool ok {false};
    if (QVariant::Double == level.type ())
      {
        double const x {level.toDouble (&ok)};
        return ok && x >= lowest && x <= highest;   // (not a number: neither comparison holds)
      }
    qlonglong const n {level.toLongLong (&ok)};      // (not toInt (): that folds a number beyond 32 bits back into them)
    return ok && n >= lowest && n <= highest;
  }

  // a memory as it was read, without the entries whose level the slider cannot hold; their names, when asked for
  inline QVariantHash usable (QVariantHash const& stored, QStringList * left_out = nullptr)
  {
    QVariantHash kept;
    for (auto entry = stored.constBegin (); entry != stored.constEnd (); ++entry)
      {
        if (level_ok (entry.value ())) kept.insert (entry.key (), entry.value ());
        else if (left_out) left_out->append (entry.key ());
      }
    return kept;
  }
}

#endif
