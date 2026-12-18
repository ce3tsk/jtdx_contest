// -*- Mode: C++ -*-
/* CE3TSK 2026-11-05 (TODO.md 3.-235): File > Export Cabrillo log...: a contest's log as the file its sponsors ask for. The rules are in contestcabrillo.h;
   this is the window over them. It reads the contest's ADIF and writes one file and its own settings, nothing else. Not modal: Halt Tx, Stop and Enable Tx stay
   within reach, as the sequencer runs on behind it. Also with contest mode off, because the logs are due after the contest.

   Part of JTDX_CONTEST.  Copyright (C) 2026 Tihomir Sokcevic CE3TSK.  This program is free software: you may
   redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software
   Foundation, either version 3 or (at your option) any later version. It is distributed WITHOUT ANY WARRANTY. */
#ifndef EXPORTCABRILLO_H
#define EXPORTCABRILLO_H

#include <QByteArray>
#include <QDialog>
#include <QDir>
#include <QList>
#include <QString>
#include "Configuration.hpp"
#include "contestcabrillo.h"

class CountryDat;
class QComboBox;
class QDialogButtonBox;
class QEvent;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QSettings;

class ExportCabrillo final
  : public QDialog
{
  Q_OBJECT

public:
  // runningLog: the contest log session's file MainWindow has open (TODO.md 3.-253), listed first; empty outside a contest
  ExportCabrillo (QSettings *, Configuration const *, CountryDat *, QString const& runningLog, QWidget * parent = nullptr);
  ~ExportCabrillo ();

  QString fileText () const;   // what Save writes
  bool locationMissing () const;   // (2026-12-15) LOCATION wanted and not given
  QString summary () const;    // what is saved, what is left out and why
  QString suggestedName () const;
  bool saveTo (QString const& path);   // whole or not at all; says how it went in the summary
  void setRunningLog (QString const&);   // (3.-253's review 5) another session open in MainWindow: listed again, that one first

protected:
  bool event (QEvent *) override;

private:
  struct LogFile
  {
    Configuration::SpecialOperatingActivity activity;
    QString slug, path;
    QString period;   // (2026-11-13) its name's "2026-11", or "2026" for a log named before the month was in it
    QByteArray bytes;
    cabrillo::Log log;
    QString readError;
  };

  QList<LogFile> listed () const;   // every contest log here, not read
  void findLogs ();
  void relist ();
  void readLog (LogFile&) const;
  void reload ();
  QString logLabel (LogFile const&) const;
  QString defaultLocation (LogFile const&) const;
  void showLog (int index);
  void showContestFields (LogFile const&);
  void keepClass ();   // (2026-12-18, TODO.md 3.-398) the operator, power and overlay one of the contest's categories
  void storeContestFields () const;
  void storePersonFields () const;
  void updateSelection ();
  void updateFile ();
  void edited ();
  void save ();

  QSettings * settings_;
  Configuration const * configuration_;
  CountryDat * countries_;
  QDir dataDir_;
  QString runningLog_;   // (3.-253) the contest log session MainWindow has open
  QList<LogFile> logs_;
  int shown_ {-1};
  bool loading_ {false};
  bool noClaim_ {false};
  QString previousCall_;
  QString note_;
  cabrillo::Selection selection_;

  QComboBox * logBox_;
  QLineEdit * contest_;
  QComboBox * call_;
  QLineEdit * location_;
  QComboBox * categoryOperator_;
  QComboBox * categoryAssisted_;
  QComboBox * categoryBand_;
  QComboBox * categoryPower_;
  QComboBox * categoryTransmitter_;
  QComboBox * categoryStation_;
  QComboBox * categoryOverlay_;   // CE3TSK 2026-11-07
  QComboBox * categoryTime_;      // CE3TSK 2026-12-15 (TODO.md 3.-392)
  QLineEdit * claimed_;
  QLineEdit * operators_;
  QLineEdit * name_;
  QLineEdit * address1_;
  QLineEdit * address2_;
  QLineEdit * email_;
  QLineEdit * club_;
  QLineEdit * soapbox_;
  QLabel * summary_;
  QPlainTextEdit * preview_;
  QDialogButtonBox * buttons_;
};

#endif
