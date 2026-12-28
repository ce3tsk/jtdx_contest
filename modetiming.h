// -*- Mode: C++ -*-
#ifndef MODETIMING_H
#define MODETIMING_H

/* CE3TSK 2026-09-16: the per-mode timing constants, in one place, with a test.
 *
 * These four numbers were open-coded where they were used, and FT2 was missing from three of them
 * for a whole deployment: band_changed() re-derived the T/R period with its own if/else chain and
 * fell back to 60 s, so every band change zeroed the decoder's buffer; the delay-to-half-symbol
 * factor assumed m_nsps 6912, so FT2's monitor-start delay came out half what it should be; and
 * the position inside the period was taken as tenths modulo 37, though 3.75 s is 37.5 tenths, so
 * it drifted a tenth every second period. None of that was visible to any test, because the
 * arithmetic lived inside GUI functions that need a running JTDX. It lives here now, as the
 * decode budget, label and range rules already do.
 *
 * FT8 and FT4 keep the numbers they have always had, to the digit - see delay_blocks().
 */

#include <cmath>
#include <QString>
#include "q65mode.h"   // CE3TSK 2026-12-01 (Q65_PLAN.md step 2): Q65's transmission, by the period

// the T/R period in seconds. 60 is the answer for JT9, JT65, T10 and WSPR, and the safe answer
// for a mode this does not know: it is the longest, so a guard derived from it never under-waits.
inline double tr_period_of (QString const& mode)
{
  if (mode == "FT8") return 15.0;
  if (mode == "FT4") return 7.5;
  if (mode == "FT2") return 3.75;
  /* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1a): JTTY has no periods; the program's clockwork needs one and has
     WSJT-X's, 180 s (jttymode.h period_s) */
  if (mode == "JTTY") return 180.0;
  return 60.0;
}

/* Monitoring started this many tenths of a second into the period, so the decode trigger has to
 * move by the same amount, counted in the half-symbol blocks ihsym counts. A block is nsps/2
 * samples at 12000 S/s, so a tenth of a second is 2400/nsps of them: 0.3472 at FT8's and FT4's
 * 6912, 0.6944 at FT2's 3456.
 *
 * FT8 and FT4 KEEP THE LEGACY 0.345, which is 0.6 % low. Replacing it with the exact value moves
 * their trigger by one block at delays 13, 36, 39, 42, 62, 65, 68, 85 and 88 (measured), and this
 * is a refactor: it is not the place to change when FT8 decodes. FT2 has no legacy to preserve,
 * so it gets the exact figure. The rounding rule - up above 0.49, down below - is the original's.
 */
inline int delay_blocks (int tenths, int nsps)
{
  if (tenths <= 0) return 0;
  double const per_tenth = (nsps == 3456) ? 2400.0 / 3456.0 : 0.345;
  double const f = double (tenths) * per_tenth;
  return std::fmod (f, 1.0) > 0.49 ? int (std::ceil (f)) : int (std::floor (f));
}

/* How far into the current period we are, in tenths of a second, from a millisecond clock. Every
 * T/R period divides a minute (15, 7.5, 3.75, 60 s), so it does not matter whether the caller
 * passes milliseconds of the minute or of the day. Taking the remainder in MILLISECONDS is the
 * whole point: FT2's period is 37.5 tenths, so a remainder taken in tenths cannot be right.
 */
inline int period_position_tenths (qint64 ms, double period)
{
  double const p = period * 1000.0;
  if (p <= 0.0) return 0;
  return int (std::fmod (double (ms), p) / 100.0);
}

/* The UTC clock label alternates colour once per period, so it has to be repainted at every period
 * boundary. The caller ticks with the whole second, so a mode whose period is not a whole number of
 * seconds is refreshed at the first whole second after each boundary: FT4's 7.5 s falls at 8, 23,
 * 38 and 53, and FT2's 3.75 s at 4, 8 and 12 past each quarter minute.
 */
inline bool clock_refresh_due (QString const& mode, int isecond)
{
  if (mode == "FT8") return isecond % 15 == 0;
  // CE3TSK 2026-11-17: MSK144's period is the operator's choice of 5, 10, 15 or 30 s, and every one of them begins
  // on a multiple of five seconds; the colour is taken from the period itself (setClockStyle), so a refresh inside
  // a longer period changes nothing
  if (mode == "MSK144") return isecond % 5 == 0;
  if (mode == "FT4") return isecond % 15 == 0 || isecond == 8 || isecond == 23
                         || isecond == 38 || isecond == 53;
  if (mode == "FT2") { int const s = isecond % 15; return s == 0 || s == 4 || s == 8 || s == 12; }
  // CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65's period is the operator's choice of 15, 30, 60, 120 or 300 s, and
  // every one of them begins on a multiple of fifteen seconds; the colour is the period's own (setClockStyle)
  if (mode == "Q65") return isecond % 15 == 0;
  return isecond == 0;   // the 60 s modes
}

/* CE3TSK 2026-10-17 (TODO.md section 7, step 1d): four more per-mode numbers, out of the GUI functions that used them -
 * readFromStdout (), guiUpdate () and process_Auto () - so that a mode missing from one of them fails a test row.
 * The values are the old ones, to the digit.
 */

/* The guard band around our Tx frequency, in Hz: a station within it is on our frequency (the sequencer's "not
 * owner of the frequency" and the QSO-finished release). A mode not listed keeps the width it had (current) - WSPR
 * has none of its own. */
inline int guard_freq_hz (QString const& modeTx, int current)
{
  if (modeTx == "FT8") return 51;
  if (modeTx == "FT4") return 84;
  if (modeTx == "FT2") return 168;   // 4 tones at 41.667 Hz, twice FT4's width
  if (modeTx == "MSK144") return 500;   // (2026-11-17) every station is around 1500 Hz in this mode: F Tol's widest
  if (modeTx == "JT65") return 176;
  if (modeTx == "JT9") return 16;
  if (modeTx == "T10") return 67;
  return current;
}

/* How long a transmission lasts, in seconds from the period's start, before any CW ID: by the Tx mode, WSPR-2 by the
 * mode; 0 for anything else. (2026-11-17, MSK144_PLAN.md step 2) MSK144's is the period's, which is the operator's:
 * a quarter second less (WSJT-X's tx_duration (): trPeriod-0.25) - the modulator itself ends at half a second less
 * (txstart.h). With no period given it has none. */
inline double tx_duration_s (QString const& modeTx, QString const& mode, double trPeriod = 0.0)
{
  if (modeTx == "MSK144") return trPeriod > 0.25 ? trPeriod - 0.25 : 0.0;
  // CE3TSK 2026-12-01 (Q65_PLAN.md step 2): Q65's too is the period's - its start delay and 85 symbols (q65mode.h)
  if (modeTx == "Q65") return q65::valid_period (int (trPeriod)) ? q65::tx_duration_s (int (trPeriod)) : 0.0;
  if (modeTx == "FT8") return 13.64;               // 1.0 + 79*1920/12000.0
  if (modeTx == "FT4") return 6.04;                // 1.0 + 105*576/12000.0
  if (modeTx == "FT2") return 3.02;                // 0.5 + 105*288/12000.0: 2.52 s of signal in a 3.75 s period, so the margin is half a second, not FT4's whole one
  if (modeTx == "JT65") return 47.81142857142857;  // 1.0 + 126*4096/11025.0
  if (modeTx == "JT9") return 49.96;               // 1.0 + 85.0*m_nsps/12000.0
  if (modeTx == "T10") return 49.96;
  if (mode == "WSPR-2") return 112.592;            // 2.0 + 162*8192/12000.0
  return 0.0;
}

/* The blank line between periods carries the band's name only when more than this many seconds have passed since
 * the band changed - about one period. */
inline int band_label_after_s (QString const& mode)
{
  if (mode == "FT8") return 14;
  if (mode == "FT4") return 6;
  if (mode == "FT2") return 3;
  if (mode == "MSK144") return 14;   // CE3TSK 2026-11-17: its period is the operator's, 5 to 30 s; FT8's figure
  if (mode == "Q65") return 14;      // CE3TSK 2026-12-01: its period is the operator's, 15 to 300 s; the shortest's
  return 50;
}

/* The guards against logging the same QSO twice, in ms, as a number of periods: guiUpdate ()'s after our 73 (2 - its
 * comment there said 4) and process_Auto ()'s for a Hound at RRR73 (7). int () cuts FT4's 7.5 s to 7 and FT2's
 * 3.75 s to 3, as the original arithmetic always did (found on the way, TODO.md section 7: kept, not changed).
 * Neither cut ever shows: guiUpdate ()'s guard never decides - it is asked inside "if (m_sentFirst73)", which already
 * requires the last call logged to be another one - and Hound is FT8 only, whose 15 s int () leaves whole
 * (TODO.md 3.-124 item 9, 3.-126 E). */
inline int relog_guard_ms (double period, int periods)
{
  return int (period) * periods * 1000;
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 1a): the modes whose periods are shorter than a minute - FT8, FT4, FT2 and
 * MSK144 - time their decode lines to the second: "hhmmss", six digits, where JT65, JT9 and T10 write "hhmm". The
 * line's columns follow from it (the message begins two columns further right), and so does the time on the line
 * between two periods. It was `mode.startsWith ("FT")` wherever it was asked, which MSK144 is not. */
/* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): and Q65 - at every period, the five-minute one too: its lines in this
 * program carry the period's start as hhmmss (lib/q65/decode_q65.f90; WSJT-X writes hhmm from 60 s on). */
inline bool lines_have_seconds (QString const& mode)
{
  return mode.startsWith ("FT") || mode == "MSK144" || mode == "Q65";
}

/* CE3TSK 2026-11-19 (TODO.md 3.-275, the operator's "as recommended" on the review 3.-274's P1): the same question
 * asked of a LINE - of the character that stands for its mode between the frequency and the message, as the decoders
 * print it and DisplayText::displayTransmittedText () writes it: "~" FT8, ":" FT4, ";" FT2 and "&" MSK144 have
 * seconds; "#" JT65, "@" JT9 and "+" T10 have none. A UDP Reply names its line by that character (replyToUDP ()):
 * asked this way a line left in Band Activity from a mode of the other kind than the one the program is in now is
 * still found. test_qsoanswer walks every mode the program has and holds the two rules to each other. */
// CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): "=" is Q65's (q65mode.h), with seconds
inline bool mark_has_seconds (QString const& mark)
{
  return mark == "~" || mark == ":" || mark == ";" || mark == "&" || mark == "=";
}

/* CE3TSK 2026-11-17 (MSK144_PLAN.md step 2): the modes whose messages are the 77-bit ones - FT8, FT4, FT2 and MSK144.
 * A call with a prefix or a suffix goes whole or as a hash in angle brackets, RR73 is a message of its own, a CQ takes
 * a word of up to four letters, the Tx fields are checked by the 77-bit packer, AutoSeq is the rule. JT65, JT9 and
 * T10 pack 72 bits. The same list as lines_have_seconds () today, asked for another reason. */
// CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65's messages are the same 77 bits
inline bool messages_77bit (QString const& mode)
{
  return mode.startsWith ("FT") || mode == "MSK144" || mode == "Q65";
}

/* CE3TSK 2026-11-19 (TODO.md 3.-277, the operator: "let's temporarily disable msk144 mode for the release, i.e. grey
 * the menu entry and its mode button"): MSK144 is in the program and not released yet - it has not been on the air.
 * A mode is OFFERED when it can be entered at all: every mode but MSK144 always, MSK144 only where the profile's ini
 * says [Common] MSK144Enabled=true (a key with no control in the GUI, off when it is not there). Not offered, the
 * Mode menu's entry and the mode row's button are greyed and the name is one the program does not have: a stored or
 * parked "MSK144" starts in FT8, a schedule's entry is skipped. Everything asks this one question
 * (MainWindow::modeOffered ()); with the key on the program is the one it was before the key.
 * (2026-12-17, the operator: "let's enable MSK144 by default, i.e. remove the grey out so that it can run without any
 * ini setting") The key is ON when it is not there now (MainWindow::readSettings ()): MSK144 is offered in every
 * profile but one whose ini says [Common] MSK144Enabled=false. The rule here is the same. */
/* CE3TSK 2026-12-01 (Q65_PLAN.md step 1, decision 10): Q65 the same way, behind [Common] Q65Enabled - the mode is
 * being built and has not been on the air. (2026-12-27, the operator: "let's enable Q65 mode by default") The key is ON
 * when it is not there, as MSK144's: only a profile whose ini says [Common] Q65Enabled=false has the mode greyed. */
/* CE3TSK 2026-12-07 (JTTY_PLAN.md step 1, decision 13): JTTY the same way, behind [Common] JTTYEnabled - WSJT-X has
 * not released the mode, and it is being built here. Asked without the key, the mode is not offered. */
inline bool mode_offered (QString const& mode, bool msk144Enabled, bool q65Enabled, bool jttyEnabled = false)
{
  return (mode != "MSK144" || msk144Enabled) && (mode != "Q65" || q65Enabled) && (mode != "JTTY" || jttyEnabled);
}
#endif
