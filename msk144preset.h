// -*- Mode: C++ -*-
#ifndef MSK144PRESET_H
#define MSK144PRESET_H

/* CE3TSK 2026-12-18 (MSK144_PLAN.md section 24; the operator: "let's add presets for MSK144 similar to FT8 for the
 * meaningful rungs"): MSK144's decoding presets - Decode > MSK144 decoding > Presets, the right click on the MSK144
 * mode button, the preset lamp.
 *
 * A preset is a set of this program's additions to WSJT-X's decoder (msk144feed.h, msk144::Addition) and nothing
 * else: F Tol, Sh and the threads stay the operator's - and the depth (Fast, Normal, Deep) with the default preset;
 * with any other it is Deep (msk144_depth_in_force ()). The six are the rungs the HamSCI Meteor Scatter
 * QSO Party recordings ranked (MSK144_PLAN.md sections 22 and 23k), each the one below it and one addition more:
 *
 *   default             none - WSJT-X's decoder
 *   best value          OSD
 *   best medium effort  OSD + second look                                    the recommended one
 *   high results        OSD + second look + a priori
 *   higher results      OSD + second look + a priori + more candidates
 *   most results        all six (+ known messages + pings added)
 *
 * The menu names the presets and, in each tooltip, their additions by their short names - never by the letters of
 * the ini key [Common] MSK144Additions, which are this program's own shorthand (the operator, 2026-12-18). Which
 * preset is in force is read back from the additions (msk144_preset_of), as FT2's tier is from its recipe: an ini
 * key that is none of the six is Custom, and nothing is ticked. The key stays the one place the additions are kept.
 */

#include "msk144feed.h"   // msk144::Addition

enum class MSK144Preset { Default, BestValue, Recommended, High, Higher, Most, Custom };

// the additions a preset switches on, as the sum msk144::additions_mask () gives
inline int msk144_preset_additions (MSK144Preset p)
{
  switch (p)
    {
    case MSK144Preset::Default:     return 0;
    case MSK144Preset::BestValue:   return msk144::add_B;
    case MSK144Preset::Recommended: return msk144::add_B | msk144::add_D;
    case MSK144Preset::High:        return msk144::add_B | msk144::add_D | msk144::add_A;
    case MSK144Preset::Higher:      return msk144::add_B | msk144::add_D | msk144::add_A | msk144::add_F;
    case MSK144Preset::Most:        return msk144::add_all;
    default:                        return 0;
    }
}

/* the preset a station starts with (2026-12-18; the operator: "For 2. The preset a station starts with use best medium
   effort"): where [Common] MSK144Additions is not there - a new installation, or one that never picked - the additions
   are this preset's. So the key is kept only where it says something else (MainWindow::writeSettings, iniOnly), and
   none - the default preset - is kept as an EMPTY key: taken out of the ini, it would come back as this one. A key
   that cannot be read still switches nothing on (2026-11-29). */
inline MSK144Preset msk144_start_preset () { return MSK144Preset::Recommended; }

// which preset a sum of additions is - Custom when it is none of the six
inline MSK144Preset msk144_preset_of (int additions)
{
  for (auto p : {MSK144Preset::Default, MSK144Preset::BestValue, MSK144Preset::Recommended, MSK144Preset::High,
                 MSK144Preset::Higher, MSK144Preset::Most})
    if ((additions & msk144::add_all) == msk144_preset_additions (p)) return p;
  return MSK144Preset::Custom;
}

/* CE3TSK 2026-12-29 (the operator, Q65's rule "for MSK144 too"): the depth a window is decoded at - the one picked with
   the default preset, WSJT-X's decoder; Deep, where the others were ranked, with any other and with Custom. The pick is
   kept and is in force again with the default preset (q65preset.h). */
inline bool msk144_depth_is_free (int additions) { return MSK144Preset::Default == msk144_preset_of (additions); }
inline int msk144_depth_in_force (int additions, int depth) { return msk144_depth_is_free (additions) ? depth : 3; }

/* the lamp's letter, "Preset R" as in FT8, FT4 and FT2: D default (FT2's), V best value and R recommended (FT8's), H
   high results, X higher results, O most results (FT8's) - letters of the preset names, none of the additions' */
inline char msk144_preset_letter (MSK144Preset p)
{
  switch (p)
    {
    case MSK144Preset::Default:     return 'D';
    case MSK144Preset::BestValue:   return 'V';
    case MSK144Preset::Recommended: return 'R';
    case MSK144Preset::High:        return 'H';
    case MSK144Preset::Higher:      return 'X';
    case MSK144Preset::Most:        return 'O';
    default:                        return 'C';
    }
}

/* the menu dot and the lamp's colour, FT8's table read across (decodepreset.h preset_colour): orange best value,
   green the recommended one in every mode, blue the best results, red the effort without a ceiling, purple the most
   results. Default has none, as FT8's default; Custom none, as in every mode - the lamp then wears its plain box. */
inline char const* msk144_preset_colour (MSK144Preset p)
{
  switch (p)
    {
    case MSK144Preset::BestValue:   return "#f57c00";   // orange
    case MSK144Preset::Recommended: return "#3cb043";   // green
    case MSK144Preset::High:        return "#2f6fd6";   // blue
    case MSK144Preset::Higher:      return "#d32f2f";   // red
    case MSK144Preset::Most:        return "#8e44ad";   // purple
    default:                        return nullptr;
    }
}

// the key's text the start preset stands for - what the ini is read with where the key is not there ("BD")
inline QString msk144_start_letters () { return msk144::additions_letters (msk144_preset_additions (msk144_start_preset ())); }

#endif
