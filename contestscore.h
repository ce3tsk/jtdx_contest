#ifndef CONTESTSCORE_H
#define CONTESTSCORE_H

// CE3TSK 2026-11-03 (TODO.md 3.-221, 3.-222): the contest score: multipliers x points, over the QSOs that count. What a QSO is worth
// (contest_points ()) is asked of the caller, so that a contest with other points uses the same sum. Recomputed in full rather than
// accumulated: a scan of the contest log is about a thousand geodesics, a millisecond or two at QSO rate, and the display cannot
// drift from the file the way a running total would. test_wwdigiscore holds it, through MainWindow::updateContestScore ().

#include <QList>
#include <QSet>
#include <QString>

namespace contest_score
{
  struct Qso
  {
    QString call, band, grid;
  };

  struct Score
  {
    int multipliers = 0;
    int points = 0;
    bool multiplied = true;   // (2026-11-04) false: no multipliers, the score is the sum of the points (ARRL Digi)
    // (2026-12-29) 64 bits: a point a kilometre times squares and countries on each band passes 2,147,483,647 (the DMC WW FT8)
    qint64 total () const { return multiplied ? static_cast<qint64> (points) * multipliers : points; }
  };

  // (2026-12-15, TODO.md 3.-392, the code review) a grid the score counts: a Maidenhead square in its first 4 characters, as the Cabrillo export's
  // cabrillo::is_grid () takes it. A report or a number typed into Log QSO's grid box ("R-12", "1234") is no grid, and RR73 is a roger: with a
  // point a kilometre such a "grid" scored thousands and made a square of its own (the 160m FT8), and the status bar and CLAIMED-SCORE disagreed
  inline bool is_square (QString const& grid)
  {
    QString const g = grid.left (4).toUpper ();
    return 4 == g.size () && g[0] >= 'A' && g[0] <= 'R' && g[1] >= 'A' && g[1] <= 'R' && g[2] >= '0' && g[2] <= '9' && g[3] >= '0' && g[3] <= '9' && g != "RR73";
  }

  // (2026-12-29, TODO.md 3.-445, the code review) the bands of the contest that counts a station once, the DMC WW FT8 (its rule 2: 60, 30, 17 and
  // 12 m "are not used"): a QSO on another would take the place of the station's first valid one
  inline bool is_contest_band (QString const& band)
  {
    static QSet<QString> const bands {"160m", "80m", "40m", "20m", "15m", "10m"};
    return bands.contains (band.toLower ());
  }

  // A station counts once per band, FT8 and FT4 alike: the first QSO in the log, a repeat scores nothing (the 2026 log held 20
  // of them). A QSO with no grid has no exchange: it scores nothing and takes no place from a later QSO with the grid.
  // (2026-11-07) missingGridScores: a contest where it still counts (the FT Challenge), so it is the first QSO like any other.
  // qsos: oldest first for each call (LogBook::contestQsos ()).
  // (2026-12-29) oncePerContest: once in the whole contest, whatever the band, of its bands alone (the DMC WW FT8).
  inline QList<Qso> counted (QList<Qso> const& qsos, bool missingGridScores = false, bool oncePerContest = false)
  {
    QList<Qso> c;
    QSet<QString> worked;
    for (auto const& q : qsos)
      {
        if (!is_square (q.grid) && !missingGridScores) continue;   // (3.-392's review) a square, not 4 characters of anything
        if (oncePerContest && !is_contest_band (q.band)) continue;
        QString const key = oncePerContest ? q.call.toUpper () : q.call.toUpper () + ' ' + q.band;
        if (worked.contains (key)) continue;
        worked.insert (key);
        c << q;
      }
    return c;
  }

  // pointsOf: what a QSO with this grid scores. A multiplier: each 2 character field on each band, of the QSOs that count; a QSO with
  // no grid brings none (missingGridScores: it counts, pointsOf with an empty grid says what it is worth).
  // (2026-12-15, TODO.md 3.-392) squareMultipliers: each 4 character square once in the contest is the multiplier instead (the 160m FT8)
  template <class PointsOf>
  inline Score sum (QList<Qso> const& qsos, PointsOf pointsOf, bool fieldMultipliers = true, bool missingGridScores = false, bool squareMultipliers = false)
  {
    Score s;
    s.multiplied = fieldMultipliers || squareMultipliers;
    QSet<QString> fields;
    for (auto const& q : counted (qsos, missingGridScores))
      {
        bool const hasGrid = is_square (q.grid);   // (3.-231 review) a part grid typed in the dialog is none: the contest log says ZZ00 for it; (3.-392's) so is any non-square
        s.points += pointsOf (hasGrid ? q.grid : QString {});
        if (hasGrid) fields.insert (squareMultipliers ? q.grid.left (4).toUpper () : q.grid.left (2).toUpper () + q.band);
      }
    s.multipliers = fields.size ();
    return s;
  }

  // (2026-11-04) a contest whose points and multipliers come from the call: pointsOf (Qso), multipliersOf (Qso) their keys, each once on each band
  template <class PointsOf, class MultipliersOf>
  inline Score sum_by_call (QList<Qso> const& qsos, PointsOf pointsOf, MultipliersOf multipliersOf, bool oncePerContest = false)
  {
    Score s;
    QSet<QString> multipliers;
    for (auto const& q : counted (qsos, false, oncePerContest))
      {
        s.points += pointsOf (q);
        for (auto const& key : multipliersOf (q)) multipliers.insert (key + ' ' + q.band);
      }
    s.multipliers = multipliers.size ();
    return s;
  }

  inline QString text (Score const& s)
  {
    if (!s.multiplied) return QString {"%1P"}.arg (s.points);
    return QString {"%1M x %2P = %3"}.arg (s.multipliers).arg (s.points).arg (s.total ());
  }
}

#endif
