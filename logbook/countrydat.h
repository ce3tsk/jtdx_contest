// This source code file was last time modified by Arvo ES1JA on January 5th, 2019
// All changes are shown in the patch file coming together with the full JTDX source code.
// Changed since for JTDX_contest by Tihomir Sokcevic CE3TSK; those changes are marked CE3TSK.

/*
 * Reads cty.dat file
 * Establishes a map between prefixes and their country names
 * VK3ACF July 2013
 */


#ifndef __COUNTRYDAT_H
#define __COUNTRYDAT_H

#include <QCoreApplication>
#include <QString>
#include <QStringList>
#include <QHash>
#include <QDate>
#include <QByteArray>
#include <QDir>
#include "licensestates.h"   /* CE3TSK 2026-10-03 */
#include "contestmembers.h"   /* CE3TSK 2026-11-04 */
#include "dmcmembers.h"       /* CE3TSK 2026-12-29 */

class CountryDat
{
public:
  /* CE3TSK: the country names follow the UI language only when asked to (Settings > General >
     Translate DXCC names); otherwise the English source text is used in every language. Still
     spelled tr() so lupdate keeps collecting every name into the CountryDat context. */
  inline QString tr(const char *sourceText, const char *disambiguation = Q_NULLPTR, int n = -1) const \
        { return _translated ? QCoreApplication::translate("CountryDat", sourceText, disambiguation, n) : QString::fromUtf8(sourceText); }
  void init(const QString filename,const QString filename2,bool translated = false);
  void load();
  QString find(const QString prefix); // return country name or ""
  /* CE3TSK 2026-12-29 (TODO.md 3.-445, the code review): the DXCC entity of an answer of find (). cty.dat also lists six regions other contests
     count apart, their prefix marked "*" - Sicily, African Italy, European Turkey, Shetland, Bear Island, the Vienna centre: the
     DXCC entity they belong to is answered for them, any other answer as it is. For the contest that counts DXCC countries, the DMC WW FT8 */
  QString dxcc (QString const& country);
  bool loaded () const {return !_data.isEmpty ();}   // CE3TSK: cty.dat was read - see MainWindow::countryUnknown
  /* CE3TSK 2026-11-16 (TODO.md 3.-260, stage 4): an entity's name as the decode windows write it - cty.dat's own
     shortened ("Spratly Is.") and, when Settings says so, in the program's language - for the Reception map */
  QString displayName (QString const& ctyName) const {return _name.value (ctyName, ctyName);}
  QString find2(const QString call); // return lotw date or ""

  /* CE3TSK: the version a cty.dat or LoTW user activity file carries - cty.dat's =VERyyyymmdd
     entry, the newest upload date in the LoTW file - or an invalid date when the content is not
     such a file. Used to refuse a download that is not the file asked for, and to compare a
     downloaded copy with the one bundled with this release. */
  static QDate ctyVersion (QByteArray const& content);
  static QDate lotwVersion (QByteArray const& content);
  /* CE3TSK: the copy of fileName to read. The one in dataDir wins, as it always has, unless both
     copies carry a version and the bundled one (":/fileName") is newer - so an installer shipping
     newer data is never shadowed by an old download. version receives the chosen copy's. */
  static QString fileToUse (QDir const& dataDir, QString const& fileName,
                            QDate (* versionOf) (QByteArray const&), QDate * version = nullptr);
  /* CE3TSK 2026-10-03: the state of a US call's licence, the second layer of Worked All States (licensestates.h) - read
     beside cty.dat by LogBook::init, and copied with this object as the rest is (the array is shared, not copied) */
  void loadLicenses (QString const& filename) {_licenses.load (filename);}
  QString licenseState (QString const& call) const {return _licenses.state (call);}
  int licenseCount () const {return _licenses.size ();}
  /* CE3TSK 2026-11-04: the YBDXPI members, loaded beside the licences */
  void loadMembers (QString const& filename) {_members.load (filename);}
  bool isMember (QString const& call) const {return _members.contains (call);}
  int memberCount () const {return _members.size ();}
  /* CE3TSK 2026-12-29 (TODO.md 3.-445): the Digital Modes Club's members, the same way */
  void loadDmcMembers (QString const& filename) {_dmcMembers.load (filename);}
  void loadDmcStations (QString const& filename) {_dmcStations.loadStations (filename);}   // (2026-12-29, TODO.md 3.-446) and its stations: members too, whether or not that list has them
  bool isDmcStation (QString const& call) const {return _dmcStations.contains (call);}
  bool isDmcMember (QString const& call) const {return _dmcMembers.contains (call) || _dmcStations.contains (call);}
  int dmcMemberCount () const {return _dmcMembers.size ();}
  int dmcStationCount () const {return _dmcStations.size ();}
   
private:
  QString _extractName(const QString line);
  QString _extractMasterPrefix(const QString line);
  QString _extractContinent(const QString line);
  QString _extractCQZ(const QString line);
  QString _extractITUZ(const QString line);
  QString _removeBrackets(QString &line, const QString a, const QString b);
  QStringList _extractPrefix(QString &line, bool &more);

  QString _filename,_filename2;
  QHash<QString, QString> _data;
  QHash<QString, QString> _data2;
  QHash<QString, QString> _name;
  bool _translated = false;   /* CE3TSK: see tr() */
  LicenseStates _licenses;    /* CE3TSK 2026-10-03: see licenseState () */
  ContestMembers _members;
  DmcMembers _dmcMembers, _dmcStations;
};

#endif
