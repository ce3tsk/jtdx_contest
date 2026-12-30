// This source code file was last time modified by Arvo ES1JA on January 5th, 2019
// All changes are shown in the patch file coming together with the full JTDX source code.
// Changed since for JTDX_contest by Tihomir Sokcevic CE3TSK; those changes are marked CE3TSK.

#include "logbook.h"
#include "../usstates.h"   /* CE3TSK */
#include <QDebug>
#include <QFontMetrics>
#include <QStandardPaths>
#include <QDir>
#include <iostream>

namespace
{
  auto countryFileName = "cty.dat";
  auto lotwFileName = "lotw-user-activity.csv";
  auto licenseFileName = "us-license-states.txt";   /* CE3TSK 2026-10-03 */
}

CountryDat* LogBook::countryData () { return _shared ? _shared : &_countries; }
QList<contest_score::Qso> LogBook::contestQsos () { return _log.contestQsos (); }   /* CE3TSK */

void LogBook::init(const QString mycall,const QString mygrid,const QString mydate,
                   QString const& logFileName, CountryDat* sharedCountries,
                   bool translatedCountryNames)
{
  _shared = sharedCountries;   /* CE3TSK */
  QDir dataPath {QStandardPaths::writableLocation (QStandardPaths::DataLocation)};
  /* CE3TSK: only parse cty.dat when this logbook owns its country data. The copy in the data
     directory is read unless the one bundled with this release is newer (CountryDat::fileToUse),
     so a newer installer is never shadowed by an old download. */
  if (!_shared)
    {
      auto const countryDataFilename = CountryDat::fileToUse (dataPath, countryFileName, &CountryDat::ctyVersion);
      auto const lotwDataFilename = CountryDat::fileToUse (dataPath, lotwFileName, &CountryDat::lotwVersion);
      _countries.init(countryDataFilename,lotwDataFilename,translatedCountryNames);
      _countries.load();
      /* CE3TSK 2026-10-03: the licence states, before the log - its worked-state index reads them */
      _countries.loadLicenses (CountryDat::fileToUse (dataPath, licenseFileName, &LicenseStates::version));
      /* CE3TSK 2026-11-04: the YBDXPI members: the one in the data directory if there is one, else the bundled one */
      _countries.loadMembers (CountryDat::fileToUse (dataPath, QStringLiteral ("ybdxpi.txt"), &ContestMembers::version));
      /* CE3TSK 2026-12-29 (TODO.md 3.-445): the Digital Modes Club's, the newer of the downloaded and the bundled list */
      _countries.loadDmcMembers (CountryDat::fileToUse (dataPath, QStringLiteral ("dmc-members.txt"), &DmcMembers::version));
      _countries.loadDmcStations (CountryDat::fileToUse (dataPath, QStringLiteral ("dmc-stations.txt"), &DmcMembers::stationsVersion));   // (2026-12-29, TODO.md 3.-446)
    }

  /* CE3TSK 2026-11-22 (TODO.md 3.-280): no name, no file - an empty book (the windows' confirmations when no source's file
     is what the saved token or key fetched) */
  _log.init(logFileName.isEmpty () ? QString {} : dataPath.absoluteFilePath (logFileName), countryData ());
  _log.load(mycall,mygrid,mydate);

  /*
    int QSOcount = _log.getCount();
    int count = _worked.getWorkedCount();
    qDebug() << QSOcount << "QSOs and" << count << "countries worked in file" << logFilename;
  */

  //    QString call = "ok1ct";
  //    QString countryName;
  //    bool callWorkedBefore,countryWorkedBefore;
  //    match(/*in*/call, /*out*/ countryName,callWorkedBefore,countryWorkedBefore);
  //    qDebug() << countryName;

}

void LogBook::matchCQZ(/*in*/const QString call,
                    /*out*/ QString &countryName,
                    bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode)
{
    if (!call.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
//        printf("logbook matchCQZ %s|%s|%s|%s\n",call.toStdString().c_str(),countryName.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str());
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
        if (!countryName.isEmpty () && countryName.left(5) != "  ,?,") { //  is there, do checks
            QStringList items = countryName.split(',');
            WorkedBefore = _log.matchCqz(items[3], "", "");
            if (!WorkedBefore) {
                WorkedBeforeBandMode = false;
            } else if (!band.isEmpty () || !mode.isEmpty ()) {
                WorkedBeforeBandMode = _log.matchCqz(items[3], band, mode);   
            }
        } else {
            WorkedBefore = true;
            WorkedBeforeBandMode = true;
        }
        
//        printf("logbook resultCQZ %s|%s|%s -> %s %s %s\n",call.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str(),
//        (WorkedBefore) ? "true" : "false",(WorkedBeforeBandMode) ? "true" : "false",countryName.toStdString().c_str());
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

void LogBook::matchITUZ(/*in*/const QString call,
                    /*out*/ QString &countryName,
                    bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode)
{
    if (!call.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
//        printf("logbook matchITUZ %s|%s|%s|%s\n",call.toStdString().c_str(),countryName.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str());
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
        if (!countryName.isEmpty () && countryName.left(5) != "  ,?,") { //  is there, do checks
            QStringList items = countryName.split(',');
            WorkedBefore = _log.matchItuz(items[4], "", "");
            if (!WorkedBefore) {
                WorkedBeforeBandMode = false;
            } else if (!band.isEmpty () || !mode.isEmpty ()) {
                WorkedBeforeBandMode = _log.matchItuz(items[4], band, mode);   
            }
        } else {
            WorkedBefore = true;
            WorkedBeforeBandMode = true;
        }
        
//        printf("logbook resultITUZ %s|%s|%s -> %s %s %s\n",call.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str(),
//        (WorkedBefore) ? "true" : "false",(WorkedBeforeBandMode) ? "true" : "false",countryName.toStdString().c_str());
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

void LogBook::matchDXCC(/*in*/const QString call,
                    /*out*/ QString &countryName,
                    bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode)
{
    if (!call.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
        if (!countryName.isEmpty () && countryName.left(5) != "  ,?,") { //  is there, do checks
            QStringList items = countedCountry (countryName).split(',');   /* CE3TSK 2026-12-29: Sicily is Italy in the DMC WW FT8; countryName stays */
            QString country = items[0]+','+items[1]+','+items[2];
            WorkedBefore = _log.matchCountry(country, "", "");
            if (!WorkedBefore) {
                WorkedBeforeBandMode = false;
            } else if (!band.isEmpty () || !mode.isEmpty ()) {
                WorkedBeforeBandMode = _log.matchCountry(country, band, mode);   
            }
        } else {
            WorkedBefore = true;
            WorkedBeforeBandMode = true;
        }
        
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

void LogBook::matchGrid(/*in*/const QString gridsquare,
                    /*out*/ bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode,
                    bool fieldOnly)
{
    if (!gridsquare.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
        /* CE3TSK: WW Digi contest - the multiplier is the 2 character field, so the worked
           before question is asked of the field index rather than the square index. */
        QString const key = fieldOnly ? gridsquare.left(2) : gridsquare.left(4);
        WorkedBefore = fieldOnly ? _log.matchField(key, "", "") : _log.matchGrid(key, "", "");
        if (!WorkedBefore) {
            WorkedBeforeBandMode = false;
        } else if (!band.isEmpty () || !mode.isEmpty ()) {
            WorkedBeforeBandMode = fieldOnly ? _log.matchField(key, band, mode)
                                             : _log.matchGrid(key, band, mode);
        }
        
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

/* CE3TSK 2026-10-03: Worked All States - see logbook.h */
QString LogBook::matchState(QString const& masterPrefix, QString const& call, QString const& grid, bool &WorkedBefore,
                            bool &WorkedBeforeBand, double dialFreq, QString const& mode)
{
    QString const state = us_states::clearState (masterPrefix, grid, countries ().licenseState (call));
    if (state.isEmpty ()) {
        WorkedBefore = WorkedBeforeBand = true;   // no state to count: nothing to mark
        return state;
    }
    QString const band = ADIF::bandFromFrequency (dialFreq / 1.e6);
    WorkedBefore = _log.matchState (state);
    WorkedBeforeBand = WorkedBefore && _log.matchState (state, band, mode);   // neither band nor mode: the all answer, WorkedBefore
    return state;
}

void LogBook::matchPX(/*in*/const QString call,
                    /*out*/ QString &countryName,
                    bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode)
{
    if (!call.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
//        printf("logbook matchPX %s|%s|%s|%s\n",call.toStdString().c_str(),countryName.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str());
        WorkedBefore = _log.matchPx(call, "", "");
        if (!WorkedBefore) {
            WorkedBeforeBandMode = false;
        } else if (!band.isEmpty () || !mode.isEmpty ()) {
            WorkedBeforeBandMode = _log.matchPx(call, band, mode);
        }
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
        
//        printf("logbook resultPX %s|%s|%s -> %s %s %s\n",call.toStdString().c_str(),band.toStdString().c_str(),mode.toStdString().c_str(),
//        (WorkedBefore) ? "true" : "false",(WorkedBeforeBandMode) ? "true" : "false",countryName.toStdString().c_str());
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

void LogBook::matchCall(/*in*/const QString call,
                    /*out*/ QString &countryName,
                    bool &WorkedBefore,
                    bool &WorkedBeforeBandMode,
                    /*in*/ double dialFreq,
                    const QString mode)
{
    if (!call.isEmpty ()) {
        QString band = ADIF::bandFromFrequency(dialFreq / 1.e6);
        WorkedBefore = _log.match(call, "", "");
        if (!WorkedBefore) {
            WorkedBeforeBandMode = false;
        } else if (!band.isEmpty () || !mode.isEmpty ()) {
            WorkedBeforeBandMode = _log.match(call, band, mode);
        }
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
        
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }
}

void LogBook::getDXCC(/*in*/const QString call,
                    /*out*/ QString &countryName)
{
    if (!call.isEmpty ()) {
//        printf("logbook getDXCC %s|%s\n",call.toStdString().c_str(),countryName.toStdString().c_str());
        if (countryName.isEmpty ()) {
            countryName = countries().find(call);
        }
//        printf("logbook resultgetDXCC %s -> %s\n",call.toStdString().c_str(),countryName.toStdString().c_str());
        // qDebug() << "Logbook:" << call << ":" << countryName << "Cty B4:" << countryWorkedBefore << "call B4:" << callWorkedBefore << "Freq B4:" << dialFreq << "Band B4:" << band << "Mode B4:" << mode;
    }  else countryName = "  ,?,where?,,";
}

void LogBook::getLOTW(/*in*/const QString call,
                    /*out*/ QString &lotw)
{
    if (!call.isEmpty ()) {
        lotw = countries().find2(call);
//        printf("logbook resultgetLOTW %s -> %s\n",call.toStdString().c_str(),lotw.toStdString().c_str());
    }
}

void LogBook::addAsWorked(const QString call, const QString band, const QString mode, const QString date, const QString gridsquare, const QString name)
{
    //qDebug() << "adding " << call << " as worked";
    _log.add(call,band,mode,date,gridsquare,name);
}

bool LogBook::getData(const QString call, QString &gridsquare, QString &name)
{
    return _log.getData(call,gridsquare,name);
}

QString LogBook::takePending (LogBook& confirmations, LogBook& log)   /* CE3TSK 2026-11-22: see logbook.h */
{
    QString const from {confirmations._log.newestDate ()};
    if (!from.isEmpty ()) _log.addFrom (log._log, from);
    return from;
}

int LogBook::addAll (LogBook& other)   /* CE3TSK 2026-11-22: see logbook.h */
{
    return _log.addFrom (other._log, QString {});
}

int LogBook::takeMissing (LogBook& confirmations, LogBook& log)   /* CE3TSK 2026-12-19: see logbook.h */
{
    return _log.addMissing (confirmations._log, log._log);
}

void LogBook::alsoWorked (LogBook* also)   /* CE3TSK 2026-12-19: see logbook.h */
{
    _log.alsoWorked (also ? &also->_log : nullptr);
}

int LogBook::get_qso_count(const QString mod)
{
    return _log.getCount(mod);
}
