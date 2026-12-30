// -*- Mode: C++ -*-
/* CE3TSK 2026-12-29 (TODO.md 3.-445, DMC_WW_FT8_SUPPORT.md): the Digital Modes Club's member list, for the DMC WW FT8 contest: a QSO
   with a member adds 50 points. dmc-members.txt from https://digitalmodes.club/dmc-members.txt, which the club writes from its member
   register: "#Version YYYYMMDD" first, then a call a line, CRLF. Bundled with each release and downloaded from Settings > General > Data
   files; the newer of the two is read (CountryDat::fileToUse).

   "Portable callsigns are compared by the home call, so DL/LZ3HI/P counts as LZ3HI" (the organiser, 2026-12-29): home_call (), not
   Radio::base_callsign (), which cuts at the first slash alone and leaves LZ3HI/P there.

   The list is some 10,000 calls people typed in: a line that is no call is passed over, not the whole list for it - but a file with no
   version line, with few calls or with more than one odd line in a hundred is not the list, and the bundled one stands in.

   (2026-12-29, TODO.md 3.-446) The club's stations, https://digitalmodes.club/dmc-stations.txt, the same format and the same class: each is
   a multiplier of its own on every band ("not every call ending in DMC counts", the organiser), and brings the member's 50 points. A short
   list, so stationsVersion () asks for one call at least, and passes over one odd line in ten.

   Part of JTDX_CONTEST.  Copyright (C) 2026 Tihomir Sokcevic CE3TSK.  This program is free software: you may
   redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software
   Foundation, either version 3 or (at your option) any later version. It is distributed WITHOUT ANY WARRANTY. */
#ifndef JTDX_DMCMEMBERS_H
#define JTDX_DMCMEMBERS_H

#include <QByteArray>
#include <QDate>
#include <QDebug>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include "contestmembers.h"   // looksLikeCall ()

class DmcMembers
{
public:
  static int const minimum_members = 1000;   // fewer: a cut or a wrong file

  /* the call without what is signed before and after it: the part between slashes most like a whole call - with a digit inside and two letters
     or more after it (W1AW, not the VP2E of W1AW/VP2E), then one letter (M2B), then any with a letter and a digit; of two alike the longer,
     then the later (as Radio::base_callsign () takes it). P, MM, QRP, a district's 7 are like none (the code review: M2B/QRP was QRP) */
  static QString home_call (QString const& call)
  {
    static QRegularExpression const suffix2 {"^[A-Z0-9]+[0-9][A-Z]{2,}$"}, suffix1 {"^[A-Z0-9]+[0-9][A-Z]$"};
    auto const likeness = [] (QString const& p) {
      return suffix2.match (p).hasMatch () ? 3 : suffix1.match (p).hasMatch () ? 2 : ContestMembers::looksLikeCall (p.toLatin1 ()) ? 1 : 0;
    };
    QString home;
    int best = -1;
    for (auto const& part : call.trimmed ().toUpper ().split ('/'))
      {
        int const l = likeness (part);
        if (l > best || (l == best && part.size () >= home.size ())) {best = l; home = part;}
      }
    return home;
  }

  // the date of the list's version line, or an invalid one when the content is not the list; members: its calls
  static QDate read (QByteArray const& content, QSet<QString> * members = nullptr, bool stations = false)
  {
    QSet<QString> calls;
    QDate version;
    bool first = true;
    int good = 0, odd = 0;
    for (auto const& raw : content.split ('\n'))
      {
        QByteArray line = raw.trimmed ();
        if (first && line.startsWith ("\xEF\xBB\xBF")) line = line.mid (3);   // an editor's byte order mark
        if (line.isEmpty ()) continue;
        if (first)
          {
            first = false;
            version = version_of_line (line);
            if (!version.isValid ()) return QDate {};
            continue;
          }
        if (line.startsWith ('#')) continue;
        if (ContestMembers::looksLikeCall (line)) {++good; calls.insert (home_call (QString::fromLatin1 (line)));}
        else ++odd;
      }
    if (stations ? good < 1 || odd * 10 > good : good < minimum_members || odd * 100 > good) return QDate {};
    if (members) *members = calls;
    return version;
  }
  static QDate version (QByteArray const& content) {return read (content);}
  static QDate stationsVersion (QByteArray const& content) {return read (content, nullptr, true);}

  void load (QString const& filename, QString const& bundled = QStringLiteral (":/dmc-members.txt"), bool stations = false)
  {
    _members.clear ();
    QFile f {filename};
    if (f.open (QIODevice::ReadOnly) && read (f.readAll (), &_members, stations).isValid ()) return;
    qWarning () << "the DMC list" << filename << "is not the list, using the bundled one";
    QFile b {bundled};
    if (b.open (QIODevice::ReadOnly)) read (b.readAll (), &_members, stations);
  }
  void loadStations (QString const& filename) {load (filename, QStringLiteral (":/dmc-stations.txt"), true);}
  bool contains (QString const& call) const {return _members.contains (home_call (call));}
  int size () const {return _members.size ();}

private:
  // "#Version 20261229". The date from its digits: a format parse fails on a summer-time start day in some Qt versions (countrydat.cpp)
  static QDate version_of_line (QByteArray const& line)
  {
    QByteArray const word {"#version"};
    if (!line.toLower ().startsWith (word)) return QDate {};
    QByteArray const d = line.mid (word.size ()).trimmed ();
    if (d.size () != 8) return QDate {};
    for (char const c : d) if (c < '0' || c > '9') return QDate {};
    return QDate {d.mid (0, 4).toInt (), d.mid (4, 2).toInt (), d.mid (6, 2).toInt ()};
  }
  QSet<QString> _members;   // implicitly shared, as ContestMembers'
};

#endif
