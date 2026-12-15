// -*- Mode: C++ -*-
#ifndef Q65CALLERSWINDOW_H
#define Q65CALLERSWINDOW_H

/* CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3; decision 35): View > Q65 Pileup callers - WSJT-X 3.3.0-beta11's Active
   Stations window in its Pileup view: the callers of the last 24 hours, as get_q3list gives them (q65pileup.h),
   sorted by frequency - "N Freq Call Grid El Age(h)" and "#" behind a caller whose last line carried the flag.
   A click on a caller works that station, as WSJT-X's (MainWindow::q65CallerWork ()); a click with Ctrl held takes
   the caller off the list. Below the list: this program's switch "Show callers whose Moon is down" (decision 35: WSJT-X leaves a
   caller out whose Moon is more than 5 degrees below his horizon - it is made for EME; a path by the ionosphere has
   no Moon), and Refresh. The window holds no list of its own: the main window hands it the rows after each decode,
   after a QSO is logged, when it is shown and when it is asked. */

#include <QStringList>
#include <QWidget>

class QCheckBox;
class QLabel;
class QListWidget;
class QListWidgetItem;
class QSettings;

class Q65CallersWindow
  : public QWidget
{
  Q_OBJECT

public:
  explicit Q65CallersWindow (QSettings * settings, QWidget * parent = nullptr);
  ~Q65CallersWindow ();

  // the rows as shown (q65pileup.h shown_row ()); inForce false: Q65 Pileup is not in force, and there is no list
  void setRows (QStringList const& rows, bool inForce);
  QStringList rows () const {return m_rows;}
  void setMoonDown (bool show);
  bool moonDown () const;
  QString statusText () const;

  Q_SIGNAL void work (QString const& call, QString const& grid);
  Q_SIGNAL void remove (QString const& call);
  Q_SIGNAL void moonDownChanged (bool show);
  Q_SIGNAL void refreshWanted ();

protected:
  void showEvent (QShowEvent *) override;
  void closeEvent (QCloseEvent *) override;

private:
  void clicked (QListWidgetItem * item);

  QSettings * m_settings;
  QLabel * m_header;
  QListWidget * m_list;
  QCheckBox * m_moonDown;
  QLabel * m_status;
  QStringList m_rows;
  bool m_inForce {false};
};

#endif
