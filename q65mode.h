// -*- Mode: C++ -*-
#ifndef Q65MODE_H
#define Q65MODE_H

/* CE3TSK 2026-12-01 (Q65_PLAN.md step 1a): Q65's numbers and rules on the program's side, in one place, with a test
 * (test/harness/test_q65mode.cpp) - as modetiming.h holds the other modes' and msk144feed.h MSK144's.
 *
 * Q65 is WSJT-X's mode for weak and spread signals on 6 m and above: 85 symbols of 65 tones, a T/R period of 15, 30,
 * 60, 120 or 300 s and a tone spacing of 1, 2, 4, 8 or 16 times the symbol rate (sub-modes A to E; F at 120 s).
 * The period and the sub-mode are the OPERATOR'S choice, not the mode's - nothing here may be asked by the mode's
 * name alone where it depends on them. Its decoder is WSJT-X 3.3.0-beta11's and runs in the decoder process
 * (lib/q65/); what the program adds is when a period is handed over, with which settings, and how its lines are
 * read. The figures are WSJT-X's (widgets/mainwindow.cpp of 3.3.0-beta11: fixStop (), on_sbTR_valueChanged (),
 * switch_mode (), decode ()), each named where it stands.
 */

#include <QChar>
#include <QDateTime>
#include <QList>
#include <QMap>
#include <QString>
#include <QStringList>
#include <QTime>

namespace q65
{
  /* The mode's character on a decode line, between the frequency and the message: "=". WSJT-X prints ":" for Q65,
     which is FT4's in this program (Q65_PLAN.md section 9, decision 5). The decoder process prints the same
     character (lib/q65/decode_q65.f90, Q65_MARK). */
  inline QString mark () { return QStringLiteral ("="); }

  // the T/R periods, in seconds
  inline QList<int> periods () { return {15, 30, 60, 120, 300}; }
  inline bool valid_period (int seconds) { return periods ().contains (seconds); }
  inline int default_period () { return 30; }

  /* the widest sub-mode a period has (0 A ... 5 F): C at 15 s, D at 30 s, F at 120 s, E at 60 and 300 s - WSJT-X's
     on_sbTR_valueChanged () */
  inline int max_submode (int period)
  {
    if (15 == period) return 2;
    if (30 == period) return 3;
    if (120 == period) return 5;
    return 4;
  }
  inline int valid_submode (int submode, int period) { return submode < 0 ? 0 : submode > max_submode (period) ? max_submode (period) : submode; }
  inline QString submode_letter (int submode) { return QString {QChar {char ('A' + (submode < 0 ? 0 : submode > 5 ? 5 : submode))}}; }

  // "Q65-30A": the mode with its period and sub-mode, as WSJT-X's status bar and its ALL.TXT name it
  inline QString label (int period, int submode) { return QStringLiteral ("Q65-%1%2").arg (period).arg (submode_letter (submode)); }

  /* CE3TSK 2026-12-04 (the operator: "first use the default and then later remember the last used settings"): THE
     PERIOD AND THE SUB-MODE BY BAND. The two belong to the path, and the path to the band: ionospheric scatter on
     6 m, tropospheric scatter and EME above it, rain scatter and EME on the microwaves. So each band has the pair
     it begins with, and after that the pair last picked on it ([Common] Q65BandModes).

     What a band begins with (the operator's choice): 6 m - Q65-30A; 2 m to 23 cm - Q65-60C; 13 cm and up -
     Q65-60D; every other band - HF, 8 m, 4 m, a frequency in no band - the mode's own beginning, 30 s and A.
     `band` is the band's name as the program writes it (Bands.cpp). */
  struct BandMode
  {
    int period;
    int submode;
  };
  inline BandMode band_default (QString const& band)
  {
    static QStringList const sixty_c {"2m", "1.25m", "70cm", "33cm", "23cm"};
    static QStringList const sixty_d {"13cm", "9cm", "6cm", "3cm", "1.25cm", "6mm", "4mm", "2.5mm", "2mm", "1mm"};
    if (sixty_c.contains (band)) return {60, 2};
    if (sixty_d.contains (band)) return {60, 3};
    return {default_period (), 0};
  }
  // a pair as one word, the label's tail - "60C"; nothing for a pair the mode has not
  inline QString band_mode_word (int period, int submode)
  {
    return valid_period (period) && submode >= 0 && submode <= max_submode (period)
      ? QString::number (period) + submode_letter (submode) : QString {};
  }
  // the word's pair; false for a word that is none - no period of the mode's, a letter the period has not
  inline bool band_mode_of_word (QString const& word, BandMode * pair)
  {
    if (word.size () < 2) return false;
    bool ok {false};
    int const period {word.left (word.size () - 1).toInt (&ok)};
    int const submode {word.at (word.size () - 1).unicode () - 'A'};
    if (!ok || band_mode_word (period, submode) != word) return false;
    if (pair) *pair = BandMode {period, submode};
    return true;
  }
  /* the memory as the settings file holds it - "6m:30A 2m:60C", a band and its word, blanks between - and as the
     program keeps it; an entry that is no band with a pair of the mode's is left out, the later of two for one
     band stands */
  inline QMap<QString, QString> band_memory (QString const& stored)
  {
    QMap<QString, QString> memory;
    for (auto const& entry : stored.simplified ().split (' '))
      {
        int const at {entry.lastIndexOf (':')};
        if (at < 1) continue;
        if (band_mode_of_word (entry.mid (at + 1), nullptr)) memory.insert (entry.left (at), entry.mid (at + 1));
      }
    return memory;
  }
  inline QString band_memory_text (QMap<QString, QString> const& memory)
  {
    QStringList entries;
    for (auto entry = memory.constBegin (); entry != memory.constEnd (); ++entry) entries << entry.key () + ':' + entry.value ();
    return entries.join (' ');
  }
  // the band's pair: what was last picked on it, else what it begins with
  inline BandMode band_mode (QMap<QString, QString> const& memory, QString const& band)
  {
    BandMode pair {band_default (band)};
    band_mode_of_word (memory.value (band), &pair);
    return pair;
  }

  // F Tol's values in Hz (WSJT-X's switch_mode ()), and where it begins
  inline QList<int> ftols () { return {1, 2, 5, 10, 20, 50, 100, 150, 200, 250, 300, 350, 400, 450, 500, 600, 700, 800, 900, 1000}; }
  inline int default_ftol () { return 50; }
  inline int valid_ftol (int hz) { return ftols ().contains (hz) ? hz : default_ftol (); }

  // Max Drift, in units of the symbol rate a period: 0 to 50 in steps of 5 (WSJT-X's spin box)
  inline QList<int> max_drifts () { return {0, 5, 10, 15, 20, 25, 30, 35, 40, 45, 50}; }
  inline int valid_max_drift (int n) { return max_drifts ().contains (n) ? n : 0; }

  // the decoder's depth: 1 Fast, 2 Normal, 3 Deep; Deep to begin with (WSJT-X's NDepth)
  inline int valid_depth (int n) { return n < 1 || n > 3 ? 3 : n; }

  /* CE3TSK 2026-12-03: Decode > Q65 decoding > Threads - how many threads the decoder's fine search runs on: 0 Auto,
     1 to max_threads. [Common] Q65threads. The fine search is what the decoder makes when a signal is not read at
     once - the weak ones - one pass after the other in WSJT-X; this program's decoder makes the passes of a signal,
     and the signals of a period, side by side (lib/q65/q65_side.f90). What is decoded is the same at any count; the
     time is not. Auto is the machine's processors up to eight and beyond that half of them; 1 is WSJT-X's one after the
     other. What is stored and is no count is Auto. */
  constexpr int max_threads = 24;   // (2026-12-27) as FT8's menu; it was eight
  inline int threads_setting (int stored) { return stored >= 0 && stored <= max_threads ? stored : 0; }
  /* CE3TSK 2026-12-27 (Q65_PLAN.md 8x): the decoder's additions (lib/q65/q65_additions.f90 says what each is and has
     the same numbers), as the file mode's add= sums them. [Common] Q65Additions holds such a sum. Three are not a
     preset's and not the key's: D (8) is the threads', P (512) and Q (1024) are Pileup's - the decoder's host sets them.
     A stored sum with a bit that is none of the rest is not understood and switches nothing on. */
  enum Addition {add_B = 1, add_A = 2, add_C = 4, add_E = 16, add_M2 = 32, add_M1 = 64, add_M5 = 128, add_H = 256,
                 add_W = 2048, add_T = 4096, add_K = 8192, add_X = 16384, add_N = 32768};
  constexpr int add_all = add_B | add_A | add_C | add_E | add_M2 | add_M1 | add_M5 | add_H | add_W | add_T | add_K | add_X | add_N;
  inline int additions_setting (int stored) { return (stored & ~add_all) ? 0 : stored; }

  /* the setting in the words of the decoder's file mode, for the request's line in ALL.TXT ("jtdxjt9 --q65" with
     these options prints the lines the decode gave): nothing for one thread. (2026-12-14) In Q65 Pileup the decoder
     makes additions P and Q too (lib/q65/q65_program.f90): 512 and 1024 more. (2026-12-27) The fast routines are on
     in the file mode as in the program: named only where the settings file has them off. (2026-12-27) And the
     preset's additions (additions_setting (), q65preset.h), in the one sum */
  inline QString threads_keys (int threads, bool pileup = false, bool fast = true, int additions = 0)
  {
    if (!fast) return threads_keys (threads, pileup, true, additions) + QStringLiteral (",fast=0");
    int const n {threads_setting (threads)};
    int const p {(pileup ? 512 + 1024 : 0) + additions};
    if (1 == n) return p ? QStringLiteral (",add=%1").arg (p) : QString {};
    return QStringLiteral (",add=%1,threads=%2").arg (8 + p).arg (n);
  }

  /* The block of the period's audio at whose end the period is decoded. The audio comes in blocks of 3456 samples
     (0.288 s) in this mode, as in FT8, and the period is handed to the decoder at the end of block number
     hsym_stop - 13.8 s into 15, 27.6 into 30 (28.8 with "Decode after EME delay", which waits for a signal up to
     2.5 s late), 56.4 into 60, 117.5 into 120 and 296.6 into 300. WSJT-X's fixStop (). There is no earlier decode
     in this mode. */
  inline int hsym_stop (int period, bool emeDelay)
  {
    if (30 == period) return emeDelay ? 100 : 96;
    if (60 == period) return 196;
    if (120 == period) return 408;
    if (300 == period) return 1030;
    return 48;
  }

  /* CE3TSK 2026-12-01 (Q65_PLAN.md step 2): THE TRANSMISSION, WSJT-X 3.3.0-beta11's numbers (widgets/mainwindow.cpp
     transmit (), Modulator.cpp, helper_functions.cpp). 85 symbols of one tone each; a symbol is 1800, 3600, 7200,
     16000 or 41472 samples at 12000 a second by the period; the 65 tones stand the sub-mode's 1, 2, 4, 8, 16 or 32
     symbol rates apart, the lowest - the sync tone - at the Tx frequency. The first symbol goes out half a second
     into a period of 15 or 30 s and a whole second into the longer ones. */
  inline int symbols () { return 85; }
  inline int nsps (int period)
  {
    if (30 == period) return 3600;
    if (60 == period) return 7200;
    if (120 == period) return 16000;
    if (300 == period) return 41472;
    return 1800;
  }
  inline double tone_spacing_hz (int period, int submode) { return (1 << (submode < 0 ? 0 : submode > 5 ? 5 : submode)) * 12000.0 / nsps (period); }
  // the signal's width: 65 tones
  inline double bandwidth_hz (int period, int submode) { return 65.0 * tone_spacing_hz (period, submode); }
  inline double tx_delay_s (int period) { return nsps (period) <= 3600 ? 0.5 : 1.0; }
  // how long a transmission lasts from its period's start: 13.25, 26, 52, 114.33 and 294.76 s
  inline double tx_duration_s (int period) { return tx_delay_s (period) + symbols () * nsps (period) / 12000.0; }
  /* the guard band around our Tx frequency (modetiming.h guard_freq_hz, the other modes' figures are their
     signals' widths too): a station within it is on our frequency */
  inline int guard_hz (int period, int submode) { return int (bandwidth_hz (period, submode) + 0.999); }

  /* The time the decoder is told for a period received just now: the period's start, hhmmss - at EVERY period
     (WSJT-X's decode (): "nutc*100 + second" for Q65, whatever the period). The even and the odd periods of a
     sequence are told apart by it. */
  inline int period_utc (QDateTime const& nowUtc, int period)
  {
    int const p {period > 0 ? period : 60};
    int const s {nowUtc.time ().msecsSinceStartOfDay () / 1000};
    int const start {s - s % p};
    return 10000 * (start / 3600) + 100 * ((start / 60) % 60) + start % 60;
  }

  /* The name of the period's recording (Save): the period's start, yyMMdd_hhmmss below a minute and yyMMdd_hhmm
     from a minute on - WSJT-X's names, which its decoder and this program's file mode read the time from. The
     period that ends now began less than a period ago. */
  inline QString recording_name (QDateTime const& nowUtc, int period)
  {
    int const p {period > 0 ? period : 60};
    qint64 const s {nowUtc.toSecsSinceEpoch ()};
    QDateTime const start {QDateTime::fromSecsSinceEpoch (s - s % p, Qt::UTC)};
    return start.toString (p < 60 ? "yyMMdd_hhmmss" : "yyMMdd_hhmm");
  }

  /* A decode line of the decoder process, as this program's windows read one (lib/q65/decode_q65.f90):
         hhmmss snr  dt freq = message                   M qXN#
     the mark M in the column every mode's mark stands in (49, counted from 0), and WSJT-X's flags behind a blank:
     "q" and how the message was decoded (0 the signal alone ... 5), the count of averaged periods when two or more,
     "#" for the spare 78th bit. flags () gives them, or nothing for a line that is not Q65's. */
  inline bool is_line (QString const& line) { return line.mid (21, 1) == mark (); }
  inline QString flags (QString const& line)
  {
    if (!is_line (line)) return QString {};
    QString const f {line.mid (51, 4).trimmed ()};
    return f.startsWith ('q') ? f : QString {};
  }
  // how many periods the decode is the average of (1: this period alone)
  inline int averaged (QString const& line)
  {
    QString const f {flags (line)};
    if (f.size () < 3) return 1;
    QChar const c {f.at (2)};
    if (c == '*') return 10;          // WSJT-X prints ten and more as "*"
    return c.isDigit () ? qMax (1, c.digitValue ()) : 1;
  }

  /* The line that ends a decode carries, behind this program's four fields, "<q65avg>": 1000 x the even periods +
     the odd periods that are in the decoder's averages - the two counts beside Clear Avg. -1 when the line has no
     such field. */
  inline int averages_of (QString const& finishedLine)
  {
    int const i {finishedLine.indexOf ("<q65avg>")};
    if (i < 0) return -1;
    bool ok {false};
    int const n {finishedLine.mid (i + 8, 9).trimmed ().toInt (&ok)};
    return ok && n >= 0 ? n : -1;
  }
  inline int decodes_of (QString const& finishedLine)
  {
    int const i {finishedLine.indexOf ("<q65dec>")};
    if (i < 0) return -1;
    bool ok {false};
    int const n {finishedLine.mid (i + 8, 5).trimmed ().toInt (&ok)};
    return ok && n >= 0 ? n : -1;
  }

  /* CE3TSK 2026-12-04, the operator: "Let's add the Q65 mode button inbetween FT2 and JT65 buttons to 'Band and
     mode buttons in a row'". The one row has the Mode menu's first four modes - FT8, FT4, FT2 and JT65, the
     operator's choice of 2026-09-28 - and Q65, the ninth of the menu, before the last of them. Only where the mode
     is offered ([Common] Q65Enabled): on a row of the few modes that matter a button that cannot be pressed has no
     place - the Mode buttons row, which is the whole menu, has it greyed. menu: the menu's modes by their names, in
     its order; the result: the row's modes, left to right. */
  constexpr int one_row_menu_modes = 4;
  inline QStringList one_row_modes (QStringList const& menu, bool offered)
  {
    QStringList row (menu.mid (0, one_row_menu_modes));
    QString const name {QStringLiteral ("Q65")};
    if (offered && menu.contains (name) && !row.contains (name)) row.insert (qMax (0, row.size () - 1), name);
    return row;
  }
}

#endif
