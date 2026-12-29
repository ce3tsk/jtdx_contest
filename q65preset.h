// -*- Mode: C++ -*-
#ifndef Q65PRESET_H
#define Q65PRESET_H

/* CE3TSK 2026-12-27 (Q65_PLAN.md 8x; the operator: "let's enable Q65 mode by default, and additionally let's create
 * presets for it"): Q65's decoding presets - Decode > Q65 decoding > Presets, the right click on the Q65 mode button,
 * the preset lamp. MSK144's way (msk144preset.h):
 *
 * A preset is a set of this program's additions to WSJT-X's decoder (q65mode.h, q65::Addition) and nothing else: the
 * period, the sub-mode, F Tol, Max Drift, averaging and the threads stay the operator's - and the depth (Fast, Normal,
 * Deep) with the default preset; with any other it is Deep (q65_depth_in_force ()). Each is the one
 * below it and more, ranked on the recordings received (Q65_PLAN.md 8x, by path):
 *
 *   default             none - WSJT-X's decoder
 *   best value          full passband + more signals                                     W N
 *   best medium effort  ... + second look for drifting signals                           + C    the recommended one
 *   high results        ... + spread signals + late starts                               + T H
 *   most results        ... + list decode for every signal + subtraction + finer search  + B E M2
 *
 * Not in any: M1, which lost a line on the aurora; X and K, which act on a CQ with a word alone, X with phantoms
 * beside M2; A and M5, which add old messages. The menu names the presets and, in each tooltip, their additions by
 * their short names - never by the letters above, which are this program's own shorthand (the operator, 2026-12-18,
 * for MSK144). Which preset is in force is read back from the additions (q65_preset_of): a sum that is none of the
 * five is Custom, and nothing is ticked. [Common] Q65Additions is the one place the additions are kept.
 */

#include "q65mode.h"   // q65::Addition

enum class Q65Preset { Default, BestValue, Recommended, High, Most, Custom };

// the additions a preset switches on, as the sum the decoder's add= takes
inline int q65_preset_additions (Q65Preset p)
{
  int const value {q65::add_W | q65::add_N};
  int const recommended {value | q65::add_C};
  int const high {recommended | q65::add_T | q65::add_H};
  switch (p)
    {
    case Q65Preset::BestValue:   return value;
    case Q65Preset::Recommended: return recommended;
    case Q65Preset::High:        return high;
    case Q65Preset::Most:        return high | q65::add_B | q65::add_E | q65::add_M2;
    default:                     return 0;
    }
}

/* the preset a station starts with, MSK144's rule of 2026-12-18: where [Common] Q65Additions is not there the additions
   are this preset's. So the key is kept only where it says something else (MainWindow::writeSettings, iniOnly), and
   none - the default preset - is kept as 0: taken out of the ini, it would come back as this one. */
inline Q65Preset q65_start_preset () { return Q65Preset::Recommended; }

// which preset a sum of additions is - Custom when it is none of the five
inline Q65Preset q65_preset_of (int additions)
{
  for (auto p : {Q65Preset::Default, Q65Preset::BestValue, Q65Preset::Recommended, Q65Preset::High, Q65Preset::Most})
    if (additions == q65_preset_additions (p)) return p;
  return Q65Preset::Custom;
}

/* CE3TSK 2026-12-29 (the operator: "it can only be changed from deep when default preset is selected"): the depth a decode
   is asked for. Fast and Normal are WSJT-X's own levels of effort, a choice for its decoder - the default preset -; the
   others were ranked at Deep, and are decoded at Deep whatever was picked before. The pick is kept and is in force again
   with the default preset. Custom - additions set in the ini by hand - is not the default preset. */
inline bool q65_depth_is_free (int additions) { return Q65Preset::Default == q65_preset_of (additions); }
inline int q65_depth_in_force (int additions, int depth) { return q65_depth_is_free (additions) ? depth : 3; }

// the lamp's letter, "Preset R" as in the other modes: MSK144's letters for the same names
inline char q65_preset_letter (Q65Preset p)
{
  switch (p)
    {
    case Q65Preset::Default:     return 'D';
    case Q65Preset::BestValue:   return 'V';
    case Q65Preset::Recommended: return 'R';
    case Q65Preset::High:        return 'H';
    case Q65Preset::Most:        return 'O';
    default:                     return 'C';
    }
}

// the menu dot and the lamp's colour: MSK144's for the same names; default and Custom have none
inline char const* q65_preset_colour (Q65Preset p)
{
  switch (p)
    {
    case Q65Preset::BestValue:   return "#f57c00";   // orange
    case Q65Preset::Recommended: return "#3cb043";   // green
    case Q65Preset::High:        return "#2f6fd6";   // blue
    case Q65Preset::Most:        return "#8e44ad";   // purple
    default:                     return nullptr;
    }
}

#endif
