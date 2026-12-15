#include "q65callerswindow.h"

#include <QApplication>
#include <QCheckBox>
#include <QCloseEvent>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QShowEvent>
#include <QVBoxLayout>

#include "SettingsGroup.hpp"
#include "q65pileup.h"

// CE3TSK 2026-12-14 (Q65_PLAN.md 8h, P3): q65callerswindow.h says what the window is

namespace
{
  char const * const group {"Q65Callers"};   // the window's own group of the settings, as the Reception map's
}

Q65CallersWindow::Q65CallersWindow (QSettings * settings, QWidget * parent)
  : QWidget {parent, Qt::Window}
  , m_settings {settings}
  , m_header {new QLabel {q65_pileup::header (), this}}
  , m_list {new QListWidget {this}}
  , m_moonDown {new QCheckBox {tr ("Show callers whose Moon is down"), this}}
  , m_status {new QLabel {this}}
{
  setObjectName ("Q65CallersWindow");
  setWindowTitle (tr ("Q65 Pileup callers"));
  QFont const fixed {QFontDatabase::systemFont (QFontDatabase::FixedFont)};
  m_header->setFont (fixed);
  m_list->setFont (fixed);
  m_list->setSelectionMode (QAbstractItemView::NoSelection);
  m_list->setToolTip (tr ("Click a caller to work that station: the call and locator go to DX Call and DX Grid, with Tx 1st, Tx3 and Enable Tx. "
                          "Hold Ctrl and click to take a caller off the list. # behind a caller: the last message from that station said it copied your last transmission."));
  m_moonDown->setToolTip (tr ("WSJT-X leaves out a caller whose Moon is more than 5 degrees below the horizon: Pileup is made for EME. "
                              "For a path that is not the Moon's - 6 m by the ionosphere - show them all."));
  auto * const refresh = new QPushButton {tr ("Refresh"), this};
  auto * const below = new QHBoxLayout;
  below->addWidget (m_moonDown);
  below->addStretch ();
  below->addWidget (refresh);
  auto * const layout = new QVBoxLayout {this};
  layout->addWidget (m_header);
  layout->addWidget (m_list, 1);
  layout->addWidget (m_status);
  layout->addLayout (below);
  connect (m_list, &QListWidget::itemClicked, this, &Q65CallersWindow::clicked);
  connect (m_moonDown, &QCheckBox::toggled, this, &Q65CallersWindow::moonDownChanged);
  connect (refresh, &QPushButton::clicked, this, &Q65CallersWindow::refreshWanted);
  QByteArray geometry;
  if (m_settings) { SettingsGroup g {m_settings, group}; geometry = m_settings->value ("geometry").toByteArray (); }
  if (geometry.isEmpty () || !restoreGeometry (geometry)) resize (360, 420);
  setRows ({}, false);
}

Q65CallersWindow::~Q65CallersWindow ()
{
}

void Q65CallersWindow::setRows (QStringList const& rows, bool inForce)
{
  m_rows = rows;
  m_inForce = inForce;
  m_list->clear ();
  m_list->addItems (rows);
  m_status->setText (!inForce ? tr ("Q65 Pileup is not in force: Decode > Q65 decoding > Pileup, in Q65.")
                     : rows.isEmpty () ? tr ("No callers.") : tr ("Callers: %1").arg (rows.size ()));
}

void Q65CallersWindow::setMoonDown (bool show)
{
  m_moonDown->blockSignals (true);
  m_moonDown->setChecked (show);
  m_moonDown->blockSignals (false);
}

bool Q65CallersWindow::moonDown () const
{
  return m_moonDown->isChecked ();
}

QString Q65CallersWindow::statusText () const
{
  return m_status->text ();
}

void Q65CallersWindow::clicked (QListWidgetItem * item)
{
  if (!item || !m_inForce) return;
  QString const row {item->text ()};
  QString const call {q65_pileup::row_call (row)};
  if (call.isEmpty ()) return;
  if (QApplication::keyboardModifiers () & Qt::ControlModifier) Q_EMIT remove (call);
  else Q_EMIT work (call, q65_pileup::row_grid (row));
}

void Q65CallersWindow::showEvent (QShowEvent * e)
{
  QWidget::showEvent (e);
  Q_EMIT refreshWanted ();
}

void Q65CallersWindow::closeEvent (QCloseEvent * e)
{
  if (m_settings) { SettingsGroup g {m_settings, group}; m_settings->setValue ("geometry", saveGeometry ()); }
  QWidget::closeEvent (e);
}
