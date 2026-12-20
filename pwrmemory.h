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
// 3.-346 (2026-12-03) left such an entry out: the band took the level the slider had. 3.-401 (2026-12-20, the operator:
// "let's be compatible to how it behaved earlier") holds it to the range as the slider did: above it the full level,
// below it or no number the lowest - and the number written at the close is the one held (held ()).
//
// Test: test/harness/test_pwrmemory.cpp; in the running program tools/ui-check/txlevel.sh, cases 7 and 8;
// test/pwrmemory_wiring.sh.
#ifndef PWRMEMORY_H_
#define PWRMEMORY_H_

#include <QHash>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <limits>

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

  /* CE3TSK 2026-12-20 (TODO.md 3.-401, the operator: "let's be compatible to how it behaved earlier"): a level the slider
     cannot hold, as inherited JTDX's setValue (entry.toInt ()) left the slider: above the range its top - the FULL
     level -, below it, or no number at all, its bottom. 3.-346 left such an entry out instead, and the band took the
     stored level: OA4DOS's IC-7300 keyed with nothing to send in Tune on rc14 where rc10 and rc13 sent at full level
     with the slider at the top (TODO.md 3.-400). The operator, on the review of 3.-401: "the goal is to avoid no
     transmission in cases where legacy transmits, and if the stored value is huge, then it should be full level". So:
     never lower than legacy's level (toInt () and the slider's range), wherever legacy sent anything; a number from the
     top of the range up - an infinity among them - and one toInt () cannot hold (beyond 32 bits: legacy folded it into
     them, -4294966846 into 450), the full level; a number below the range, 0, the bottom, as legacy; no number at all
     (not-a-number among them), 0, as legacy; a number written with a point or an exponent, rounded - legacy's toInt ()
     read such a text as no number, 0 (it sent nothing; this sends). test_pwrmemory compares every case with legacy. */
  inline int held_level (QVariant const& level)
  {
    bool ok {false};
    double const x {level.toDouble (&ok)};
    if (!ok || x != x) return lowest;                                    // no number, not-a-number
    if (x >= highest || x < double (std::numeric_limits<int>::min ())) return highest;   // huge: the full level
    if (x <= lowest) return lowest;
    return int (x + 0.5);
  }

  // a memory as it was read, each entry the slider cannot hold held to its range (held_level ()) and every other as it
  // was; the names of the ones held, when asked for
  inline QVariantHash held (QVariantHash const& stored, QStringList * changed = nullptr)
  {
    QVariantHash kept {stored};
    for (auto entry = kept.begin (); entry != kept.end (); ++entry)
      if (!level_ok (entry.value ()))
        {
          if (changed) changed->append (entry.key ());
          entry.value () = held_level (entry.value ());
        }
    return kept;
  }
}

#endif
